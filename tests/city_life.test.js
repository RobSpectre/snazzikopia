import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { createWorld } from '../src/world.js'
import { finish } from '../src/world/surfaces.js'
import { bounds, placed } from '../src/props.js'

const world=createWorld()
const read=path=>readFileSync(new URL('../'+path,import.meta.url),'utf8')
const numbers=text=>[...text.matchAll(/-?\d*\.?\d+/g)].map(m=>+m[0])
const shader=read('tools/shade_city.py'), tracks=read('Source/Snazzikopia/SnazTracks.h'), drawn=read('Source/Snazzikopia/SnazTracks.cpp')

test('Every little bulb can twinkle and nothing else does',()=>{
  const small=b=>b.glow&&b.shape&&Math.max(b.w,b.h,b.d)<.39&&Math.max(b.w,b.h,b.d)<Math.min(b.w,b.h,b.d)*1.65
  const bulbs=world.boxes.filter(b=>['bulb','chase'].includes(b.finish))
  assert.ok(bulbs.length>1000)
  for(const b of bulbs) {
    assert.ok(small(b),'a bulb is small, round and lit')
    assert.equal(finish(b),b.finish==='bulb'?14:16)
  }
  // Six marquees chase, with 27 lamps each.
  assert.equal(bulbs.filter(b=>b.finish==='chase').length,6*27)
})

test('Every finish in the city has its own branch in the shader',()=>{
  const used=new Set(world.boxes.filter(b=>!b.hidden).map(finish))
  for(const id of used) assert.ok(id<=16,'finish '+id)
  assert.ok(shader.indexOf('Id>13.5')>0 && shader.indexOf('Id>13.5')<shader.indexOf('Id>12.5'),'bulbs and water come before the turf')
})

test('The lights on the water start at real quays',()=>{
  const [,count,list]=shader.match(/Quay\[(\d+)\]=\{(.*)\}/)
  const quays=[...list.matchAll(/float4\(([^)]*)\)/g)].map(m=>numbers(m[1]))
  assert.equal(quays.length,+count)
  for(const [south,west,north,east] of quays) {
    // North and east in centimetres, as a corner to corner box.
    assert.ok(world.land.some(r=>[-100*(r.z+r.d/2),100*(r.x-r.w/2),-100*(r.z-r.d/2),100*(r.x+r.w/2)]
      .every((v,i)=>Math.abs(v-[south,west,north,east][i])<=1)),'quay '+[south,west,north,east])
  }
})

test('Prints only land on snow, sand and the paving at home',()=>{
  const areas=[...tracks.split('Hard[]={')[1].split('};')[0].matchAll(/\{([^{}]*)\}/g)].map(m=>numbers(m[1]))
  assert.ok(areas.length>=20)
  const hard=(x,z)=>areas.some(([w,e,n,s])=>x>w&&x<e&&z>n&&z<s)
  const land=(x,z)=>world.land.some(r=>Math.abs(x-r.x)<r.w/2&&Math.abs(z-r.z)<r.d/2)
  // The biggest flat things on the ground, in drawing order.
  const ground=world.boxes.filter(b=>!b.sky&&!b.hidden&&!b.group&&!b.shape&&!b.ry&&b.w>.9&&b.d>.9&&Math.abs(b.y+b.h/2)<.09)
  const top=(x,z)=>ground.filter(b=>Math.abs(x-b.x)<b.w/2&&Math.abs(z-b.z)<b.d/2).reduce((a,b)=>!a||b.y+b.h/2>=a.y+a.h/2?b:a,null)
  const soft=new Set(['#d4e3f1','#f2f5ff','#deebf6','#c4d5e2','#f2ce9e', // snow and sand
    '#d6deee','#c9d5ea','#dbe4f5','#ccd7ea','#d3e0f2','#879aba','#9daec8','#afbed6','#afbed8','#b5c9db']) // swept flagstones
  let checked=0
  for(let x=-77.63;x<155;x+=.71) for(let z=-89.41;z<71;z+=.83) {
    if(!land(x,z)||hard(x,z)) continue
    const under=top(x,z)
    assert.ok(under&&soft.has(under.color),`${under?.color} at ${x.toFixed(1)}, ${z.toFixed(1)}`)
    checked++
  }
  assert.ok(checked>5000)
})

test('Trails and snow angels lie on open ground',()=>{
  const solids=world.boxes.filter(b=>b.solid&&b.y-b.h/2<.5&&b.y+b.h/2>0)
  const clear=(x,z,r)=>solids.every(b=>Math.hypot(Math.max(0,Math.abs(x-b.x)-b.w/2),Math.max(0,Math.abs(z-b.z)-b.d/2))>=r)
  const angels=[...drawn.matchAll(/Angel\((-?[\d.]+),(-?[\d.]+),/g)].map(m=>[+m[1],+m[2]])
  assert.equal(angels.length,4)
  for(const [x,z] of angels) assert.ok(clear(x,z,.75),`angel at ${x}, ${z}`)
  const trails=[...tracks.split('Trails[]={')[1].split('};')[0].matchAll(/ETrack::\w+,([^{}]*)\}/g)].map(m=>numbers(m[1]))
  assert.ok(trails.length>=12)
  for(const [x,z,u,v] of trails) for(let i=0;i<=20;i++)
    assert.ok(clear(x+(u-x)*i/20,z+(v-z)*i/20,.12),`trail ${x}, ${z} step ${i}`)
})

test('Every band has a neutral light in front and its neon behind',()=>{
  for(const {stage,id} of world.places.filter(p=>p.stage)) {
    const near=world.lights.filter(l=>Math.abs(l.x-stage.x)<3&&Math.abs(l.z-stage.z)<2.5)
    assert.equal(near.length,2,id)
    const [front,back]=near.sort((a,b)=>b.z-a.z)
    const [r,g,b]=[1,3,5].map(i=>parseInt(front.color.slice(i,i+2),16))
    assert.ok(front.z>stage.z+1&&back.z<stage.z,id)
    // A warm white would be turned into amber street light by SnazLook.cpp.
    assert.ok(b>=g&&Math.min(r,g,b)>220,id)
  }
})

const ground=p=>p.y-p.h/2<1.6&&p.y+p.h/2>.05
const apart=(b,x,z)=>Math.hypot(Math.max(0,Math.abs(x-b.x)-b.w/2),Math.max(0,Math.abs(z-b.z)-b.d/2))
const dry=(x,z)=>world.land.some(r=>Math.abs(x-r.x)<r.w/2&&Math.abs(z-r.z)<r.d/2)
const hulls=world.boxes.filter(b=>b.solid&&ground(b))
const banks=world.props.filter(p=>/^prop\/bank/.test(p.mesh))

test('The rink fits between the brick tower and the avenue, with a gate to the south',()=>{
  const {center:[x,z],half:[wide,deep],skaters}=world.rink
  assert.ok(wide<=6.5&&deep<=4)
  const inside=(u,v,k=1)=>((u-x)/(k*wide))**2+((v-z)/(k*deep))**2<=1
  for(const b of hulls)for(let i=0;i<48;i++) {
    const a=i*Math.PI/24
    assert.ok(apart(b,x+wide*Math.cos(a),z+deep*Math.sin(a))>.2,`something solid at the edge, ${b.x}, ${b.z}`)
  }
  assert.ok(!hulls.some(b=>inside(b.x,b.z)),'the ice is clear')
  // Snow all the way round, but nobody has to climb over it.
  const rim=banks.filter(p=>inside(p.x,p.z,1.15))
  assert.ok(rim.length>=14&&rim.every(p=>!inside(p.x,p.z,.97)))
  assert.ok(rim.flatMap(placed).map(bounds).every(p=>apart(p,x,z+deep)>1),'the gate is two metres wide')
  assert.ok(world.places.every(p=>!inside(p.x,p.z,1.3)))
  // Nobody shares a lane, even on the short sides.
  const need={'prop/ice-machine':.55,'prop/skater-hen':.3,'prop/skater-mole':.25,'prop/skater-moose':.3}
  const lanes=skaters.map(s=>({at:s.ring*deep,half:need[s.mesh]})).sort((a,b)=>b.at-a.at)
  assert.equal(lanes.length,4)
  assert.ok(lanes[0].at+lanes[0].half<deep-.2)
  for(let i=1;i<lanes.length;i++)assert.ok(lanes[i-1].at-lanes[i-1].half>=lanes[i].at+lanes[i].half-.001,'lane '+i)
})

test('Snowbanks are low, few and out of everybody’s way',()=>{
  assert.ok(banks.length>=50&&banks.length<=70,banks.length+' banks')
  const lot={x:36,z:-12,w:19,d:15} // with its approach from the west
  for(const p of banks) {
    const name=`bank at ${p.x.toFixed(1)}, ${p.z.toFixed(1)}`, parts=placed(p).map(bounds)
    // Lower than 40 cm they are instanced and never need cutting away.
    assert.ok(Math.max(...parts.map(b=>b.y+b.h/2))<.4,name)
    assert.ok(p.x>-35&&p.x<35&&p.z>-72&&p.z<21,name+' is in Manhattan')
    assert.ok(world.places.every(q=>parts.every(b=>apart(b,q.x,q.z)>2)),name+' blocks a stop')
    assert.ok(parts.every(b=>Math.abs(b.x-lot.x)>(b.w+lot.w)/2+.5||Math.abs(b.z-lot.z)>(b.d+lot.d)/2+.5),name+' is by the lot')
    for(const [road,from,to] of [[14,-33.5,33.5],[-18,-33.5,30.4],[-36,-33.5,33.5]])
      assert.ok(p.x<from||p.x>to||Math.abs(p.z-road)>2.45,name+' is in the road')
    for(const road of [2,-18])assert.ok(p.z<-46||p.z>-10||Math.abs(p.x-road)>2.45,name+' is in the avenue')
    for(const [i,q] of world.marathon.entries()) if(i) {
      const r=world.marathon[i-1], u=q.x-r.x, v=q.z-r.z
      const at=Math.max(0,Math.min(1,((p.x-r.x)*u+(p.z-r.z)*v)/(u*u+v*v)))
      assert.ok(parts.every(b=>apart(b,r.x+at*u,r.z+at*v)>1.2),name+' is on the marathon')
    }
  }
})

test('Twelve gulls and one sandwich, and no bird is furniture',()=>{
  const gulls=world.flocks.filter(f=>f.kind==='gull'), pigeons=world.flocks.filter(f=>f.kind==='pigeon')
  assert.equal(gulls.length,1)
  assert.deepEqual([gulls[0].points.length,gulls[0].home,gulls[0].target],[12,[33,58],[27.4,57]])
  assert.ok(Math.abs(gulls[0].points[0][0]-26.6)<1e-9&&Math.abs(gulls[0].points[0][2]-56.48)<1e-9)
  const lunch=world.props.filter(p=>p.mesh==='prop/sandwich')
  assert.deepEqual(lunch.map(p=>[p.x,p.z]),[[27.4,57]])
  assert.deepEqual(pigeons.map(f=>f.points.length),[5,4,5,3])
  assert.ok(!world.props.some(p=>/pigeon|gull/.test(p.mesh)))
  for(const f of world.flocks) {
    assert.deepEqual([f.poses,f.turns,f.scales].map(l=>l.length),Array(3).fill(f.points.length))
    for(const [i,[x,,z]] of f.points.entries()) {
      assert.ok(dry(x,z)&&hulls.every(b=>apart(b,x,z)>.12),`${f.kind} at ${x.toFixed(2)}, ${z.toFixed(2)}`)
      assert.ok(f.points.every(([u,,v],j)=>j===i||Math.hypot(u-x,v-z)>.2),'nobody stands on anybody')
    }
  }
})

test('No lamp hangs over the building lot, and none beside it is warm enough to turn a wall orange',()=>{
  const x=38, z=-12
  for(const l of world.lights) {
    const gap=Math.hypot(Math.max(0,Math.abs(l.x-x)-7.5),Math.max(0,Math.abs(l.z-z)-7.5))
    if(gap>3)continue
    assert.ok(gap>1.2,'a lamp over the lot')
    const [r,g,b]=[1,3,5].map(i=>parseInt(l.color.slice(i,i+2),16))
    // SnazLook.cpp turns red over green over blue into amber.
    if(gap<2.2)assert.ok(!(r>=g&&g>b),`${l.color} at ${l.x}, ${l.z}`)
  }
})

test('The boards of the Cyclone steps lie on their risers',()=>{
  const steps=world.boxes.filter(b=>b.z===22&&b.x>158&&b.x<160&&b.y+b.h/2<.9)
  const boards=steps.filter(b=>!b.solid&&b.h===.07), risers=steps.filter(b=>b.solid)
  assert.deepEqual([boards.length,risers.length],[4,4])
  for(const b of boards)assert.ok(risers.every(r=>Math.abs(b.y+b.h/2-r.y-r.h/2)>.01))
})

test('Abracodex can be seen from the camera, whatever the street is called',()=>{
  const {x,z}=world.places.find(p=>p.id==='magic'), slope=Math.tan(37*Math.PI/180)*Math.SQRT2
  const sign=world.signs.find(s=>s.text==='ESSEX ST')
  for(const at of [[x,z],[x+1.16,z-.27]])for(const y of [.3,1,1.6]) {
    // The camera looks from the southeast, down 37 degrees.
    const t=(sign.z-at[1])
    const hitX=at[0]+t, hitY=y+t*slope
    assert.ok(Math.abs(hitX-sign.x)>sign.w/2+.2||Math.abs(hitY-sign.y)>sign.h/2+.2)
  }
})

test('The backs of the walk-ups are only paint: nothing solid, nothing in the bridge',()=>{
  // Everything villageBacks.js hangs behind the masonry or on its two ends.
  const behind=world.boxes.filter(b=>b.x>30&&b.x<46.6&&b.y>.3&&b.z<-23.6&&b.z>-24.1&&b.color!=='#bba15e')
  assert.ok(behind.length>100)
  for(const b of behind) {
    assert.ok(!b.solid,`${b.x.toFixed(1)}, ${b.y.toFixed(1)}`)
    assert.ok(b.z-b.d/2>-24.3,'clear of the railing of the Queensboro Bridge')
  }
  assert.ok(world.boxes.every(b=>!b.overhang||(b.y>.6&&b.z<-19.8)),'the walk-ups stay north of the lot')
})
