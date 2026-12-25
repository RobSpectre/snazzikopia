import test from 'node:test'
import assert from 'node:assert/strict'
import {monster, band} from '../src/snazzimon.js'
import {snake,mammal} from '../src/pets.js'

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

test('Spookerton speaks with a hinged jaw that hides his two fangs while it is shut',()=>{
  const spook=snake(), jaw=get(spook,'jaw'), chin=jaw.parts[0]
  assert.equal(jaw.parent,'head')
  const front=chin.z+chin.d/2
  // The hinge is well behind the lips, so the front opens the furthest.
  assert.ok(front-jaw.z>.18 && jaw.z>get(spook,'head').z)
  const fangs=get(spook,'head').parts.filter(p=>p.color==='#fffaf0' && p.shape==='lock')
  assert.equal(fangs.length,2)
  assert.ok((fangs[0].x-jaw.x)*(fangs[1].x-jaw.x)<0)
  for(const f of fangs) {
    // Inside the chin at every height below the lip, and clear of its rim
    // once the jaw has turned by the 9 degrees of an ordinary syllable.
    const tip=f.y-f.w/2
    assert.ok(((f.x-chin.x)/(chin.w/2))**2+((f.z+.008-chin.z)/(chin.d/2))**2+((tip-chin.y)/(chin.h/2))**2<1)
    assert.ok(tip>jaw.y-(f.z-jaw.z)*Math.sin(9*Math.PI/180))
  }
})

test('Ada raises two arched brows that hang on her head, clear of both eyes',()=>{
  const ada=mammal('ada','coney',0,0), brow=get(ada,'brow'), lids=get(ada,'lids')
  assert.equal(brow.parent,'head')
  assert.deepEqual(pos(brow),pos(lids))
  assert.ok(!get(ada,'head').parts.some(p=>p.color===brow.parts[0].color),'One pair of brows')
  for(const s of [-1,1]) {
    const side=brow.parts.filter(p=>p.x*s>0), eye=get(ada,'head').parts.find(p=>p.cut && p.x*s>.1)
    assert.ok(side.length>=4 && eye)
    const top=Math.max(...side.map(p=>p.y))
    assert.ok(side.every(p=>p.y-p.h/2>eye.y+eye.h/2-.01))
    // Arched, with neither end pulled down into a scowl.
    assert.ok(top>side.filter(p=>p.shape==='lock')[0].y)
  }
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
