import test from 'node:test'
import assert from 'node:assert/strict'
import {existsSync,readFileSync} from 'node:fs'
import {figure} from '../src/figure.js'
import {gaze} from '../src/creature.js'
import {mammal} from '../src/pets.js'
import {company} from '../src/cast.js'
import {createWorld} from '../src/world.js'
import {bends,castFile,fingerprint,readCast,sculptCast,sculptRig} from '../src/sculpt/index.js'
import {plan,triangles} from '../src/sculpt/plan.js'
import {compile,distance} from '../src/sculpt/shapes.js'
import {shell} from '../src/sculpt/shells.js'

// A little of everything: blends, a carved mouth, both kinds of paint, combed
// tufts, a layered eye, thin wire, studs and a second joint that rests on it.
function sampler() {
  const rig=figure('sampler','home',3,-2,1,.4)
  const {b,bone,style}=rig
  b(0,.3,0,.34,.44,.3,'#fff8e6')
  b(.02,.2,.05,.3,.24,.3,'#d57b39',false,.3,.2,'soft')
  bone('head',0,.5,0,{parent:'core'})
  style({fuzz:1,detail:'fur',clump:.012,flow:[0,-.6,-1]})
  b(0,.7,0,.46,.42,.4,'#211c2b')
  b(.15,.93,0,.3,.13,.1,'#d57b39',false,1.1,0,'lock')
  style(null)
  b(0,.62,.2,.16,.06,.12,'#5a1a2a',false,0,0,'oval',{cut:true,k:.008})
  b(-.12,.68,.18,.1,.08,.1,'#ff8899',false,0,0,'oval',{paint:true,feather:.03})
  b(.12,.8,.12,.12,.1,.12,'#fffbee',false,0,0,'oval',{paint:true})
  gaze(b,.09,.72,.17,.12,.13,'#296f64','#b9f9a6',.2)
  b(-.2,.7,0,.02,.3,.3,'#8899aa',false,0,.1,'tube',{skin:null,detail:'metal'})
  b(0,.9,.1,.2,.008,.008,'#ffffff',false,.2,.3,'lock')
  b(.1,.5,.1,.08,.05,.06,'#446688',false,.2,.3,'box')
  return rig.actor
}
const sample=sculptRig(sampler())
const count=joint=>joint.lods.map(l=>l.idx.length/3)

function check(label,{pos,nrm,rgba,attr,flow,idx}) {
  const n=pos.length/3, edges=new Map()
  assert.ok(idx.length>0&&idx.length%3===0,label)
  assert.ok(pos.every(Number.isFinite)&&idx.every(i=>i<n),label)
  for(const a of [nrm,rgba,attr,flow])assert.equal(a.length,4*n,label)
  for(let i=0;i<n;i++) for(const a of [nrm,flow]) {
    const l=Math.hypot(a[4*i],a[4*i+1],a[4*i+2])
    assert.ok(l>120&&l<134&&!a[4*i+3],`${label} direction ${l}`)
  }
  // Paint seams repeat a position. Weld them, then every edge has its twin.
  const names=new Map(), at=Array.from({length:n},(_,i)=>{
    const key=pos.subarray(3*i,3*i+3).join()
    if(!names.has(key))names.set(key,names.size)
    return names.get(key)
  })
  let volume=0, backwards=0
  for(let t=0;t<idx.length;t+=3) {
    const [a,b,c]=idx.subarray(t,t+3), P=[a,b,c].map(i=>pos.subarray(3*i,3*i+3))
    for(const [i,j] of [[a,b],[b,c],[c,a]]) {
      const key=at[i]*4194304+at[j]
      edges.set(key,(edges.get(key)||0)+1)
    }
    const u=[0,1,2].map(k=>P[1][k]-P[0][k]), v=[0,1,2].map(k=>P[2][k]-P[0][k])
    // Unreal's front faces wind the other way round.
    const f=[u[2]*v[1]-u[1]*v[2],u[0]*v[2]-u[2]*v[0],u[1]*v[0]-u[0]*v[1]]
    volume+=(f[0]*P[0][0]+f[1]*P[0][1]+f[2]*P[0][2])/6
    const m=[0,1,2].map(k=>nrm[4*a+k]+nrm[4*b+k]+nrm[4*c+k])
    if(f[0]*m[0]+f[1]*m[1]+f[2]*m[2]<0)backwards++
  }
  let open=0
  for(const [key,n] of edges) {
    const a=Math.floor(key/4194304), b=key%4194304
    if(a!==b&&edges.get(b*4194304+a)!==n)open++
  }
  assert.equal(open,0,label+' has open edges')
  assert.ok(volume>0,label+' is inside out')
  assert.ok(backwards<=idx.length/3*.01,`${label} has ${backwards} faces against their normals`)
}

test('Crisp shells follow the authored outlines exactly',()=>{
  for(const shape of ['box','oval','tube','soft','cone','lock']) {
    const s=compile({x:.1,y:.2,z:.3,w:.3,h:.1,d:.16,rz:.5,ry:-.8,shape})
    for(const lod of [0,1,2]) {
      const {p,n}=shell(s,lod)
      for(let i=0;i<p.length;i+=3) {
        assert.ok(Math.abs(distance(s,p[i],p[i+1],p[i+2]))<.009,shape)
        assert.ok(distance(s,p[i]+.02*n[i],p[i+1]+.02*n[i+1],p[i+2]+.02*n[i+2])>.004,shape+' normal')
      }
    }
  }
})

test('Sculpted skins are closed, face outwards and get lighter with distance',()=>{
  const rigs=[['sampler',sample],['fleur',sculptRig(mammal('fleur','home',0,0))]]
  for(const [name,{joints}] of rigs) for(const j of joints) {
    j.lods.forEach((lod,i)=>check(`${name} ${j.id} LOD${i}`,lod))
    const [a,b,c]=count(j)
    assert.ok(a>b&&b>c,`${name} ${j.id} ${a} ${b} ${c}`)
  }
})

test('Whole characters stay inside their triangle budgets',()=>{
  const fleur=mammal('fleur','home',0,0), limit=triangles(fleur)
  for(const [level,share] of [1,.4,.12].entries()) {
    const total=sculptRig(fleur).joints.filter(j=>!bends(fleur,j)).reduce((n,j)=>n+count(j)[level],0)
    assert.ok(total<=limit*share*1.05,`LOD${level} uses ${total}`)
    if(!level)assert.ok(total>limit*.6,'the budget is worth spending')
  }
})

test('Paint, glow, surface and shade reach the vertices',()=>{
  const {rgba,attr}=sample.joints.find(j=>j.id==='head').lods[0]
  const colors=new Set(), details=new Set()
  let glow=0, shaded=0, blush=0
  for(let i=0;i<rgba.length;i+=4) {
    colors.add([rgba[i],rgba[i+1],rgba[i+2]].join())
    details.add(attr[i+3])
    glow=Math.max(glow,attr[i])
    if(rgba[i+3]<200)shaded++
    if(rgba[i]>0x40&&rgba[i]<0xe0&&rgba[i+1]<0x80&&rgba[i+2]>0x30)blush++
  }
  for(const c of ['33,28,43','255,251,238','90,26,42','213,123,57'])assert.ok(colors.has(c),c)
  assert.deepEqual([...details].sort(),[0,1,5,6])
  assert.equal(glow,166)
  assert.ok(shaded>20&&blush>4)
})

test('Joints keep their pivots and parents, and options are checked',()=>{
  const {pos,parent}=sample.joints.find(j=>j.id==='head')
  assert.deepEqual(pos,[-0,0,50])
  assert.equal(parent,'core')
  const {b,style}=figure('x','home',0,0)
  assert.throws(()=>style({smooth:1}),/Unknown sculpting option/)
  assert.throws(()=>b(0,0,0,1,1,1,'#ffffff',false,0,0,'oval',{colour:1}),/Unknown sculpting option/)
  // Nothing about where a figure stands may change how it is sculpted.
  assert.deepEqual(plan(sampler()),plan({...sampler(),x:9,yaw:2}))
})

test('Sculpting is repeatable, on the main thread and in the pool',async()=>{
  assert.deepEqual(sculptRig(sampler()),sample)
  const [pooled]=await sculptCast([sampler()])
  assert.deepEqual(pooled.joints,sample.joints)
})

test('The cast file survives a round trip and is aligned',()=>{
  const meshes=sample.joints.map(j=>({id:'sampler/'+j.id,lods:j.lods}))
  const bytes=castFile(meshes), read=readCast(bytes)
  assert.equal(bytes.toString('latin1',0,4),'SNZC')
  assert.equal(bytes.readUInt32LE(4),1)
  assert.equal(bytes.readUInt32LE(8)%4,0)
  assert.deepEqual(read.map(({id,lods})=>({id,lods})),meshes)
  for(const m of read) for(let i=0;i<m.lods[0].pos.length;i++) {
    const v=m.lods[0].pos[i], a=i%3
    assert.ok(v>=m.min[a]-.001&&v<=m.max[a]+.001,m.id)
  }
  assert.throws(()=>castFile([meshes[0],meshes[0]]),/share the id/)
  // A respray repeats the triangles and a twin repeats everything.
  const [{lods}]=meshes, red=lods.map(l=>({...l,rgba:l.rgba.map(v=>255-v)}))
  const family=[{id:'a',lods},{id:'twin',lods},{id:'red',lods:red}], file=castFile(family)
  assert.deepEqual(readCast(file).map(({id,lods})=>({id,lods})),family)
  const rows=JSON.parse(file.toString('utf8',12,12+file.readUInt32LE(8))).meshes
  assert.deepEqual(rows[1].lods,rows[0].lods)
  rows[2].lods.forEach((l,i)=>assert.ok(l.io===rows[0].lods[i].io&&l.vo!==rows[0].lods[i].vo))
})

test('The baked cast has a mesh for every reference in the city',()=>{
  const file=new URL('../Content/Data/Cast.bin',import.meta.url)
  assert.ok(existsSync(file),'Run node tools/bake.mjs')
  const bytes=readFileSync(file), n=bytes.readUInt32LE(8)
  const {source,meshes}=JSON.parse(bytes.toString('utf8',12,12+n)), ids=new Set(meshes.map(m=>m.id))
  const {crew,cast}=company(createWorld())
  assert.equal(source,fingerprint(cast),'Someone was edited after the last bake. Run node tools/bake.mjs')
  const city=JSON.parse(readFileSync(new URL('../Content/Data/City.json',import.meta.url)))
  const joints=[...city.rigs,...city.walkers||[],...city.partner?[city.partner]:[]].flatMap(r=>r.joints)
  for(const j of joints)assert.ok(j.mesh?ids.has(j.mesh)&&!j.parts.length:j.parts.length,j.id)
  for(const p of city.props||[])assert.ok(ids.has(p.mesh),p.mesh)
  // Three levels of every mesh. A package compresses this to about half.
  assert.ok(bytes.length<48*2**20,(bytes.length/2**20).toFixed(1)+' MB')
  const size=new Map(meshes.map(m=>[m.id,m.lods[0].i/3]))
  for(const [i,rig] of city.rigs.entries()) {
    const total=rig.joints.reduce((sum,j)=>sum+(size.get(j.mesh)||0),0)
    assert.ok(total<=1.05*triangles(crew[i]),`${rig.id} ${rig.stop} has ${total} triangles`)
  }
  for(const {id,lods} of meshes) {
    assert.equal(lods.length,3,id)
    for(const l of lods) {
      assert.ok(l.vo%4===0&&l.io%4===0&&12+n+Math.max(l.vo+28*l.v,l.io+4*l.i)<=bytes.length,id)
    }
  }
})
