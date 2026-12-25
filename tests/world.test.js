import test from 'node:test'
import assert from 'node:assert/strict'
import { createWorld } from '../src/world.js'
import { actors } from '../src/actors.js'
import { bounds, placed } from '../src/props.js'

const world = createWorld()
const props = world.props.flatMap(placed).map(bounds)
const {places, boxes, land, groups, lights, signs, golf, marathon} = world
const get = id => places.find(p=>p.id===id)
const solids = boxes.filter(b=>b.solid && b.y-b.h/2<1.66 && b.y+b.h/2>0)
const onLand = (x,z) => land.some(r=>Math.abs(x-r.x)<=r.w/2&&Math.abs(z-r.z)<=r.d/2)
function clear(x,z,r=.3) {
  return onLand(x,z)&&!solids.some(b=>{
    const dx=Math.max(0,Math.abs(x-b.x)-b.w/2), dz=Math.max(0,Math.abs(z-b.z)-b.d/2)
    return dx*dx+dz*dz<r*r
  })
}

test('City is deterministic with valid dimensions and lights', ()=>{
  assert.deepEqual(world,createWorld())
  assert.ok(boxes.length<60000)
  for(const b of [...boxes,...signs]) {
    assert.ok([b.x,b.y,b.z,b.w,b.h,b.ry??0,b.rz??0].every(Number.isFinite))
    assert.ok(b.w>0 && b.h>0)
    assert.match(b.color,/^#[a-f\d]{6}$/i)
    if(b.text) assert.match(b.bg,/^#[a-f\d]{6}$/i)
    else assert.ok(b.d>0 && Number.isFinite(b.d))
    if(b.solid) assert.ok(!b.ry&&!b.rz,'Collision hulls must be axis aligned.')
  }
  for(const p of world.props) {
    assert.ok([p.x,p.y,p.z,p.ry].every(Number.isFinite) && p.scale>.2 && p.scale<2.1,p.mesh)
  }
  for(const l of lights) {
    assert.ok(l.radius>0)
    assert.match(l.color,/^#[a-f\d]{6}$/i)
  }
})

test('All date locations have a clear arrival, companion space and default camera',()=>{
  const ids=['home','brandy','coney','golf','marathon','park','irving','townhall','bowery','lpr','terminal5','carnegie','magic','jim','shed','picnic','firehouse','cyclone','sideshow','luna']
  assert.deepEqual(places.map(p=>p.id),[...ids,'lot'])
  for(const {x,z,id} of places) {
    assert.ok(clear(x,z,2),id)
    assert.ok(clear(x+1,z),id+' NPC')
    // Project a ray from the player's face towards the starting camera.
    // Exclude trim smaller than a face, and allow a small margin at each edge.
    const slope=Math.tan(37*Math.PI/180)*Math.SQRT2
    for(const b of [...boxes,...props]) {
      if(b.w<.11||b.d<.11||b.h<.2) continue
      const first=Math.max(0,b.x-x-b.w/2,b.z-z-b.d/2,(b.y-b.h/2-1.25)/slope)
      const last=Math.min(b.x-x+b.w/2,b.z-z+b.d/2,(b.y+b.h/2-1.25)/slope)
      assert.ok(first>=last-.001,id+' camera')
    }
  }
  for (const actor of actors(world)) {
    if (actor.y === 0) assert.ok(clear(actor.x,actor.z),actor.id)
  }
})

test('Every fast travel stop is also reachable on foot from Tribeca',()=>{
  const seen=new Set(),open=[[get('home').x,get('home').z]]
  for(const [x,z] of open) {
    const key=x+','+z
    if(seen.has(key)||!clear(x,z))continue
    seen.add(key)
    open.push([x+1,z],[x-1,z],[x,z+1],[x,z-1])
  }
  for(const p of places) assert.ok(seen.has(Math.round(p.x)+','+Math.round(p.z)),p.name)
})

test('The six band stages have stable floors and the right bills',()=>{
  const acts=places.filter(p=>p.act)
  assert.equal(acts.length,6)
  for(const {stage:p,act} of acts) {
    assert.ok(signs.some(s=>s.text===act))
    assert.ok(solids.some(b=>Math.abs(b.y+b.h/2-p.y)<.001 &&
      Math.abs(b.x-p.x)+3<=b.w/2 && Math.abs(b.z-p.z)+1<=b.d/2))
  }
})

test('Each Wonder Wheel cabin stays upright as the wheel turns',()=>{
  const wheel=groups.find(g=>g.id==='wheel')
  assert.ok(wheel.speed)
  const platform=solids.find(b=>b.x===wheel.x && b.z===wheel.z && b.w>16)
  assert.ok(platform)
  const cars=groups.filter(g=>g.parent===wheel.id)
  assert.equal(cars.length,24)
  for(const car of cars) {
    assert.equal(car.speed,-wheel.speed)
    assert.equal(car.axis,wheel.axis)
    const parts=boxes.filter(b=>b.group===car.id)
    assert.ok(parts.length)
    const radius=Math.hypot(wheel.x-car.x,wheel.y-car.y)
    const drop=Math.max(...parts.map(b=>car.y-b.y+b.h/2))
    assert.ok(wheel.y-radius-drop>platform.y+platform.h/2,car.id+' platform clearance')
  }
  for(const b of boxes) if(b.group) assert.ok(groups.some(g=>g.id===b.group))
})

test('The marathon course stays on connected land with two metres of clearance',()=>{
  assert.equal(marathon[0].x,get('marathon').x)
  assert.equal(marathon[0].z,get('marathon').z)
  assert.equal(marathon.at(-1).x,get('park').x)
  assert.equal(marathon.at(-1).z,get('park').z)
  assert.deepEqual(marathon.map(p=>p.name).filter(n=>['Staten Island','Brooklyn','Queens','Manhattan','The Bronx'].includes(n)),
    ['Staten Island','Brooklyn','Queens','Manhattan','The Bronx'])
  for(let i=1;i<marathon.length;i++) {
    const start=marathon[i-1],end=marathon[i]
    const steps=Math.ceil(Math.hypot(end.x-start.x,end.z-start.z)*8)
    for(let k=0;k<=steps;k++) {
      const x=start.x+(end.x-start.x)*k/steps,z=start.z+(end.z-start.z)*k/steps
      assert.ok(clear(x,z,2),start.name+' to '+end.name)
      for(const offset of [-2,2]) assert.ok(onLand(x+offset,z)&&onLand(x,z+offset))
    }
  }
})

test('Only the gameplay system places obstacles on the putting green',()=>{
  for(const b of solids) assert.ok(Math.abs(b.x-golf.x)>=(golf.w+b.w)/2||Math.abs(b.z-golf.z)>=(golf.d+b.d)/2)
})
