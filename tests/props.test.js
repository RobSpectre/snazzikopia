import test from 'node:test'
import assert from 'node:assert/strict'
import {createWorld} from '../src/world.js'
import {makeKit} from '../src/world/kit.js'
import {actors} from '../src/actors.js'
import {puppet} from '../src/forms.js'
import {bounds,placed,propRigs,scenery} from '../src/props.js'
import {sculptRig} from '../src/sculpt/index.js'

const world=createWorld(), shelf=propRigs()
const near=(a,b,r=.01)=>assert.ok(Math.abs(a-b)<r,a+' should be '+b)
function build(use) {
  const w={boxes:[],signs:[],lights:[],props:[]}
  use(makeKit(w))
  return w
}
const outline=mesh=>placed({mesh,x:0,z:0}).map(bounds)
const top=parts=>Math.max(...parts.map(p=>p.y+p.h/2))

test('Each prop is one budgeted mesh, modelled at the origin and standing on the ground',()=>{
  assert.equal(new Set(shelf.map(r=>r.id)).size,shelf.length)
  for(const rig of shelf) {
    assert.match(rig.id,/^prop\/[a-z-]+$/)
    assert.equal(rig.joints.length,1,rig.id)
    assert.deepEqual([rig.x,rig.y||0,rig.z],[0,0,0],rig.id)
    assert.ok(rig.budget>=500&&rig.budget<=(rig.id==='prop/tree-festive'?9000:4000),rig.id)
    const parts=outline(rig.id), low=Math.min(...parts.map(p=>p.y-p.h/2))
    // Wreaths hang from their middle. An awning brings its kiosk's painted
    // front, and the canvas in front of that has to clear heads.
    if(rig.id==='prop/wreath')assert.ok(low<0&&top(parts)>0,rig.id)
    else if(/awning/.test(rig.id))assert.ok(parts.every(p=>p.z+p.d/2<.95||p.y-p.h/2>1.9),rig.id+' clears heads')
    else assert.ok(low<.03&&low>-.5,rig.id+' at '+low)
  }
})

test('Furniture keeps the old collision hulls, which are never drawn as boxes',()=>{
  const hulls=[
    [k=>k.lamp(0,0,3.5),[.15,3.5,.15]], [k=>k.lamp(0,0,3.5,true),[.15,3.5,.15]],
    [k=>k.gift(0,0,.5),[.5,.43,.5]], [k=>k.tree(0,0,4),[.52,1.28,.52]],
    [k=>k.tree(0,0,4.7,true),[.611,1.504,.611]], [k=>k.bench(0,0),[2.28,.14,.66]],
    [k=>k.snowman(0,0),[1,1,1]], [k=>k.kiosk(0,0,'HAM','#cc3448'),[3.35,1.08,1.72]],
    [k=>k.cab(0,0),[3.56,.72,1.62]]]
  for(const [use,size] of hulls) {
    const {boxes,props}=build(use)
    assert.equal(boxes.length,1)
    assert.ok(boxes[0].solid&&boxes[0].hidden)
    ;['w','h','d'].forEach((key,i)=>near(boxes[0][key],size[i]))
    assert.ok(props.length)
  }
  assert.ok(world.boxes.filter(b=>b.hidden).every(b=>b.solid&&!b.ry&&!b.rz))
  // A wreath or an awning has nothing to bump into.
  assert.equal(build(k=>k.wreath(0,2,0,.7)).boxes.length,0)
})

test('Only trees draw on the shared random sequence, once each, as they always have',()=>{
  const after=use=>{let n; build(k=>{use(k); n=k.rand()}); return n}
  const none=after(()=>{}), once=after(k=>k.rand())
  assert.equal(after(k=>{
    k.lamp(0,0); k.lamp(1,0,3,true); k.gift(2,0); k.bench(3,0); k.snowman(4,0); k.cab(5,0)
    k.kiosk(6,0,'PIE','#cc3448'); k.wreath(7,1,0,.6); k.hydrant(8,0); k.trash(9,0); k.mailbox(10,0); k.drift(11,0); k.pigeons(12,0)
  }),none)
  assert.equal(after(k=>k.tree(0,0,4)),once)
  assert.equal(after(k=>k.tree(0,0,5,true)),once)
})

test('Every placement names a prop on the shelf and Tribeca has the only festive tree',()=>{
  const names=new Set(shelf.map(r=>r.id))
  for(const p of world.props)assert.ok(names.has(p.mesh),p.mesh)
  const [tree,...others]=world.props.filter(p=>p.mesh==='prop/tree-festive')
  assert.equal(others.length,0)
  assert.ok(Math.hypot(tree.x-world.places[0].x,tree.z-world.places[0].z)<12)
  // The star stands clear of the snow on the highest tier.
  const lit=outline('prop/tree-festive').filter(p=>p.glow&&p.y>4.5)
  assert.ok(lit.length>=5&&top(lit)>=top(outline('prop/tree-festive'))-.001)
  assert.equal(world.signs.filter(s=>s.text==='TAXI').length,world.props.filter(p=>p.mesh==='prop/taxi').length)
})

test('Offline renders see the furniture and open eyes, not hulls, cutters or paint',()=>{
  const drawn=scenery(world)
  assert.ok(!drawn.some(p=>p.hidden||p.cut||p.paint))
  assert.equal(new Set(drawn.map(p=>p.mesh).filter(Boolean)).size,new Set(world.props.map(p=>p.mesh)).size)
  for(const actor of actors(world)) {
    const joints=puppet(actor), count=j=>j.parts.filter(p=>!p.cut&&!p.paint).length
    assert.ok(joints.every(j=>!/^(lids|mood)/.test(j.id)&&j.parent!=='head'),actor.id)
    assert.equal(joints.reduce((n,j)=>n+j.parts.length,0),
      actor.joints.filter(j=>!/^(lids|mood)/.test(j.id)).reduce((n,j)=>n+count(j),0),actor.id)
  }
})

test('Placed parts turn and scale with their prop, and bounds follow round outlines',()=>{
  const [a]=placed({mesh:'prop/taxi',x:0,z:0}), [b]=placed({mesh:'prop/taxi',x:3,y:1,z:-2,ry:Math.PI/2,scale:2})
  near(b.x,3+2*a.z,1e-9); near(b.y,1+2*a.y,1e-9); near(b.z,-2-2*a.x,1e-9); near(b.w,2*a.w,1e-9)
  const part={x:0,y:0,z:0,w:2,h:1,d:1,rz:Math.PI/4}
  near(bounds({...part,shape:'box'}).w,1.5*Math.SQRT2,1e-9)
  near(bounds({...part,shape:'oval'}).w,Math.hypot(2,1)/Math.SQRT2,1e-9)
  const cone=bounds({...part,rz:Math.PI/2,shape:'cone'})
  near(cone.w,1,1e-9); near(cone.h,2,1e-9)
  // The pointed end of a lock is no wider than its tip.
  const lock=bounds({...part,rz:0,shape:'lock'})
  near(lock.w,2,1e-9); assert.ok(lock.d<=1.0001&&lock.y>0)
})

test('Distant levels keep the silhouette of tall props and the smallest birds',()=>{
  for(const id of ['tree-moss','lamp','pigeon-peck']) {
    const [joint]=sculptRig(shelf.find(r=>r.id==='prop/'+id)).joints
    const size=joint.lods.map(({pos})=>[0,1,2].map(k=>{
      let lo=1/0, hi=-1/0
      for(let i=k;i<pos.length;i+=3){lo=Math.min(lo,pos[i]); hi=Math.max(hi,pos[i])}
      return hi-lo
    }))
    const count=joint.lods.map(l=>l.idx.length/3)
    assert.ok(count[0]>count[1]&&count[1]>count[2]&&count[2]>30,id+' '+count)
    for(const k of [0,1,2])assert.ok(Math.abs(size[2][k]/size[0][k]-1)<.16,id+' axis '+k+' '+size[0][k]+' to '+size[2][k])
  }
})
