import test from 'node:test'
import assert from 'node:assert/strict'
import {monster, band} from '../src/snazzimon.js'
import {snake} from '../src/pets.js'

const heads = {
  bowery:['rave',.946], magic:['abra',1.257], jim:['beetel',1.221],
  shed:['basq',1.178], picnic:['boaty',.968], firehouse:['doc',1.154]
}
const friends = Object.keys(heads).map(id=>monster({id,x:0,z:0}))
const pos = ({x,y,z})=>[x,y,z]
const get = (rig,id)=>rig.joints.find(j=>j.id===id)
const dist = (a,b)=>Math.hypot(a.x-b.x,a.y-b.y,a.z-b.z)

function checkPortrait(rig) {
  const head=get(rig,'head')
  assert.ok(head.parts.some(p=>p.shape==='lock'),rig.id)
  // Each eye carries a pair of reflections, including in the stage ensembles.
  for(const side of [-1,1]) {
    const glints=head.parts.filter(p=>p.glow && p.shape==='oval' &&
      p.z>head.z && (p.x-head.x)*side>0 && ['#fff8e6','#f9faff'].includes(p.color))
    assert.ok(glints.length>=2,rig.id+' missing iris reflections')
  }
  for(const joint of rig.joints) {
    assert.ok(joint.parts.length)
    for(const p of joint.parts) {
      assert.ok([...pos(p),p.ry,p.rz].every(Number.isFinite))
      assert.ok([p.w,p.h,p.d].every(v=>Number.isFinite(v) && v>0))
      assert.match(p.color,/^#[0-9a-f]{6}$/i)
    }
  }
}

test('All six encounter portraits retain their animation pivots and pose bindings',()=>{
  for(const rig of friends) {
    const [id,height]=heads[rig.stop]
    assert.equal(rig.id,id)
    assert.deepEqual(pos(get(rig,'head')),[0,height,0])
    for(const limb of ['core','armL','armR','left','right']) assert.ok(get(rig,limb))
    checkPortrait(rig)
  }
})

test('Static sweep joints are continuous and have enough bend radius to avoid folded triangles',()=>{
  const wagging=friends.filter(m=>['rave','abra','beetel','doc'].includes(m.id))
  assert.equal(wagging.length,4)
  for(const rig of [...wagging,snake()]) {
    const coils=rig.id==='spook'
    const joint=get(rig,coils?'coil':'tail')
    const samples=joint.parts
    if(!coils) {
      assert.deepEqual(pos(get(rig,'tailTrim')),pos(joint))
      assert.deepEqual(pos(samples[0]),pos(joint))
    }
    assert.ok(samples.length>12)
    assert.ok((coils?samples[0]:samples.at(-1)).h<=.004)
    for (const [i,p] of samples.entries()) {
      assert.ok(p.shape==='tube'||p.shape==='oval')
      assert.equal(p.h,p.d)
      if(!i)continue
      const a=samples[i-1],b=samples[i+1],before=dist(p,a)
      assert.ok(before>1e-5 && before<=.02,rig.id+' sample spacing '+i)
      if(!b)continue
      const after=dist(b,p)
      const delta=['x','y','z'].map(k=>(b[k]-p[k])/after-(p[k]-a[k])/before)
      const curvature=2*Math.hypot(...delta)/(before+after)
      assert.ok(curvature*p.h/2<1,rig.id+' bent tighter than its radius at '+i)
    }
  }
})

test('Spookerton keeps the story unlock, head and flick pivots, and one banded coil',()=>{
  const spook=snake()
  assert.equal(spook.stop,'golf')
  assert.equal(spook.unlock,8)
  assert.deepEqual(pos(get(spook,'head')),[.18,.872,0])
  assert.deepEqual(pos(get(spook,'tongue')),[.18,.947,.36])
  const path=get(spook,'coil').parts
  assert.ok(dist(path.at(-1),get(spook,'head'))<path.at(-1).h/2)
  assert.ok(path.every(p=>p.y>=p.h/2-.001))
  assert.ok(path.filter((p,i)=>i && path[i-1].color!==p.color).length>20)
  checkPortrait(spook)
})

test('All six venues retain distinct lead, drummer and rhythm portraits and animated props',()=>{
  const silhouettes=new Set()
  for(const id of ['irving','bowery','townhall','lpr','terminal5','carnegie']) {
    for(const wing of [-1,0,1]) {
      const rig=band({id,stage:{x:0,y:0,z:0}},wing)
      checkPortrait(rig)
      for(const limb of ['armL','armR',wing?'guitar':'kit']) assert.ok(get(rig,limb))
      const head=get(rig,'head')
      silhouettes.add(JSON.stringify(head.parts.map(p=>[...pos(p),p.w,p.h,p.d,p.ry,p.rz])))
    }
  }
  assert.equal(silhouettes.size,18)
})
