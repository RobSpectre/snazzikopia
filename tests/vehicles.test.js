import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {fileURLToPath} from 'node:url'
import {castFile,readCast,sculptCast} from '../src/sculpt/index.js'
import {axles,sizes,vehicleMeshes,vehicleRigs} from '../src/vehicles.js'

const source=readFileSync(new URL('../Source/Snazzikopia/SnazStreetVehicles.cpp',import.meta.url),'utf8')
const street=readFileSync(new URL('../Source/Snazzikopia/SnazStreet.cpp',import.meta.url),'utf8')
const map=readFileSync(new URL('../Source/Snazzikopia/SnazStreetMap.h',import.meta.url),'utf8')
const karts=readFileSync(new URL('../Source/Snazzikopia/SnazShopKarts.h',import.meta.url),'utf8')
const kinds=['sedan','suv','hatch','limo','police','bus','prius','amg','combine']
const rigs=vehicleRigs(), painted=kinds.slice(0,4)
// Shares the bake's cache, so this only sculpts what has changed since.
const cache=fileURLToPath(new URL('../Dist/sculpt-cache',import.meta.url))
const cooked=new Map((await sculptCast(rigs,{cache})).map((made,i)=>[rigs[i].mesh,vehicleMeshes(rigs[i],made.joints)]))
const cook=rig=>cooked.get(rig.mesh)
const body=kind=>rigs.find(r=>r.mesh.startsWith('car/'+kind)&&!r.mesh.endsWith('wheel'))
function bounds(pos) {
  const lo=[1e9,1e9,1e9], hi=[-1e9,-1e9,-1e9]
  pos.forEach((v,i)=>{lo[i%3]=Math.min(lo[i%3],v); hi[i%3]=Math.max(hi[i%3],v)})
  return {lo,hi}
}

test('Every vehicle, paint and wheel the street and shop ask for has one mesh', () => {
  const ids=rigs.flatMap(r=>[r.mesh,...(r.coats||[]).map(c=>c.mesh)])
  assert.equal(new Set(ids).size,ids.length)
  // Deal the fleet the way FSnazStreetState::Populate() does.
  const list=name=>street.match(new RegExp(name+'\\[\\]=\\{([^}]*)\\}'))[1].split(',')
  const counts=list('Counts').map(Number), types=list('Types').map(s=>s.toLowerCase())
  assert.ok(street.includes('Car.Kind=(I==5 && J==1)?Bus:Types[(I*3+J)%std::size(Types)];'))
  assert.ok(street.includes('Car.Paint=(I*5+J+5)%6;'))
  assert.ok(street.includes('Car.Kind=Fleet.Num()%2?Sedan:Hatch;')&&street.includes('Car.Paint=(Fleet.Num()+2)%6;'))
  const asked=new Set(['prop/m14-pole',...kinds.map(k=>`car/${k}-wheel`),...kinds.slice(4).map(k=>`car/${k}-0`)])
  let fleet=0
  const deal=(kind,paint)=>asked.add(`car/${kind}-${kinds.indexOf(kind)<4?paint%6:0}`)
  counts.forEach((n,i)=>{for(let j=0;j<n;j++,fleet++)deal(i===5&&j===1?'bus':types[(i*3+j)%types.length],i*5+j+5)})
  const stalls=map.match(/Stall Parking\[\] = \{([\s\S]*?)\n    \};/)[1].match(/\{\{/g).length
  for(let i=0;i<stalls;i++) {fleet++; deal(fleet%2?'sedan':'hatch',fleet+2)}
  assert.deepEqual([...asked].filter(id=>!ids.includes(id)),[])
  // MeshId() and WheelId() spell their names from this list, in EKind order.
  const stems=source.match(/Stems\[\]=\{([^}]*)\}/)[1].match(/"\w+"/g).map(s=>s.slice(1,-1))
  assert.deepEqual(stems,kinds)
})

test('Axles, tyres and sizes match the native driving code', () => {
  const fleet=[...source.matchAll(/\{(?:TEXT\("[^"]+"\)|nullptr),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+)\}/g)].map(m=>m.slice(1).map(Number))
  assert.equal(fleet.length,kinds.length)
  kinds.forEach((kind,i)=>{
    const [length,width,height,half,tire]=fleet[i]
    assert.deepEqual(sizes[kind],[length,width,height],kind)
    if(i<6)assert.deepEqual(axles[kind],[[half,-1],[half,1],[-half,-1],[-half,1]].map(([a,s])=>[a,s*(width/2-20),tire]),kind)
  })
  assert.match(karts,/Index == 0 \? 17\. : Index == 1 \? 18\. : 23\./)
  assert.match(karts,/Index == 0 \? 52\. : Index == 1 \? 57\. : 38\./)
  assert.match(karts,/\(Index == 2 \? 9\. : 0\.\)/)
  assert.match(karts,/\(Index == 2 \? 46\. : 47\.\)/)
  assert.deepEqual(axles.prius[1],[52,47,17])
  assert.deepEqual(axles.amg[2],[-57,-47,18])
  assert.deepEqual(axles.combine,[[29,-46,23],[29,46,23],[-47,-46,23],[-47,46,23]])
})

test('Bodies fill the size collision expects and stay inside the triangle budget', () => {
  for(const kind of kinds) {
    const [shell]=cook(body(kind)), {lo,hi}=bounds(shell.lods[0].pos), [length,width,height]=sizes[kind]
    // Bumpers and snow may cross the box by a few centimetres. Never more.
    assert.ok(hi[0]<=length/2+11&&lo[0]>=-length/2-11,`${kind} length ${lo[0]} ${hi[0]}`)
    assert.ok(hi[1]<=width/2+8&&lo[1]>=-width/2-8,`${kind} width ${lo[1]} ${hi[1]}`)
    assert.ok(hi[0]-lo[0]>length*.9&&hi[1]-lo[1]>width*.85,`${kind} is too small`)
    assert.ok(hi[2]<=height+5&&hi[2]>height*.85&&lo[2]>2,`${kind} height ${lo[2]} ${hi[2]}`)
    const triangles=shell.lods.map(l=>l.idx.length/3)
    assert.ok(triangles[0]<=5300&&triangles[0]>triangles[1]&&triangles[1]>triangles[2],`${kind} ${triangles}`)
  }
})

test('Wheels are centred, round and roll at the native radius', () => {
  for(const kind of kinds) {
    const [wheel]=cook(rigs.find(r=>r.mesh===`car/${kind}-wheel`)), R=axles[kind][0][2]
    for(const [n,lod] of wheel.lods.entries()) {
      let reach=0
      for(let i=0;i<lod.pos.length;i+=3)reach=Math.max(reach,Math.hypot(lod.pos[i],lod.pos[i+2]))
      assert.ok(Math.abs(reach-R)<3.2,`${kind} level ${n} rolls at ${reach}, not ${R}`)
    }
    const {lo,hi}=bounds(wheel.lods[0].pos)
    assert.ok(Math.abs(lo[1]+hi[1])<.01,`${kind} is lopsided`)
    assert.ok(wheel.lods[0].idx.length/3<=(kind==='combine'?1200:900))
  }
})

test('A respray changes colour and nothing else', () => {
  for(const kind of painted) {
    const [first,...rest]=cook(body(kind)), seen=new Set([Buffer.from(first.lods[0].rgba).toString('base64')])
    assert.ok(rest.length>0)
    for(const coat of rest) {
      for(const [n,lod] of coat.lods.entries())
        for(const field of ['pos','nrm','attr','idx','flow'])assert.deepEqual(lod[field],first.lods[n][field])
      const rgba=coat.lods[0].rgba, before=first.lods[0].rgba
      seen.add(Buffer.from(rgba).toString('base64'))
      for(let i=3;i<rgba.length;i+=4)assert.equal(rgba[i],before[i])
    }
    assert.equal(seen.size,rest.length+1)
  }
})

test('Open karts leave the driver her seat, her legs and her braid', () => {
  // Hips at 47 cm. Nothing solid may rise through the lap or the torso.
  for(const kind of kinds.slice(6)) {
    const {pos}=cook(body(kind))[0].lods[0]
    for(let i=0;i<pos.length;i+=3) {
      const [a,s,u]=pos.slice(i,i+3)
      if(Math.abs(s)<20&&a>-14&&a<20)assert.ok(u<46,`${kind} has something in her lap at ${a} ${s} ${u}`)
    }
  }
})

test('Vehicle meshes survive the trip through Cast.bin', () => {
  const made=[...cook(body('hatch')),...cook(rigs.find(r=>r.mesh==='prop/m14-pole'))]
  const back=readCast(castFile(made))
  assert.deepEqual(back.map(m=>m.id),made.map(m=>m.id))
  for(const lod of made.flatMap(m=>m.lods)) {
    assert.ok(lod.pos.every(Number.isFinite))
    assert.ok(lod.idx.every(i=>i<lod.pos.length/3))
    assert.equal(lod.rgba.length/4,lod.pos.length/3)
  }
})
