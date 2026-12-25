import test from 'node:test'
import assert from 'node:assert/strict'
import {makeKit} from '../src/world/kit.js'
import {lunaPark} from '../src/world/luna.js'
import {marquee} from '../src/marquee.js'
import {bounds,placed} from '../src/props.js'
import {createWorld} from '../src/world.js'

const park={boxes:[],groups:[],signs:[],lights:[]}
lunaPark(makeKit(park))
const {attractions,boxes,groups,signs}=park
const rides=attractions.filter(a=>a.kind==='ride')
const motors=new Map(groups.map(g=>[g.id,g]))
const point=p=>[p.x,p.y,p.z].every(Number.isFinite)
const distance=(a,b)=>Math.hypot(a.x-b.x,a.y-b.y,a.z-b.z)

test('Luna Park guide has all four sections and a matching legible marquee for each stop',()=>{
  assert.equal(attractions.length,61) // Coney Island Cyclone has a separate station.
  assert.equal(new Set(attractions.map(a=>a.name)).size,61)
  const expected={ride:36,game:15,food:8,shop:2}
  for(const [kind,count] of Object.entries(expected)) {
    assert.equal(attractions.filter(a=>a.kind===kind).length,count,kind)
  }
  for(const a of attractions) {
    const s=signs.find(s=>s.text===a.name)
    assert.ok(s && s.z<a.z && a.z-s.z<1.5 && Math.abs(s.x-a.x)<.1,a.name)
    assert.ok(marquee(s).some(p=>p.glow),a.name)
    assert.ok(point(a) && a.y===0,a.name)
    if(a.kind!=='ride') assert.equal(a.group,'',a.name)
  }
  assert.ok(signs.some(s=>s.text==='Luna Park' && s.w>5))
  assert.ok(boxes.length<11000)
  for(const b of boxes) {
    assert.ok(point(b)&&b.w>0&&b.h>0&&b.d>0)
    assert.ok(b.x>=83 && b.x<=149 && b.z>=1 && b.z<=63)
    if(b.group) assert.ok(motors.has(b.group)&&!b.solid,b.group)
  }
})

test('The main gate and all 61 entrances connect on foot through the finished world',()=>{
  const world=createWorld()
  const start=world.places.find(p=>p.id==='luna')
  const solids=world.boxes.filter(b=>b.solid && b.y-b.h/2<1.66 && b.y+b.h/2>0 && b.x+b.w/2>=82)
  const clear=(x,z)=>world.land.some(l=>Math.abs(x-l.x)<=l.w/2 && Math.abs(z-l.z)<=l.d/2) &&
    !solids.some(b=>{
      const dx=Math.max(Math.abs(x-b.x)-b.w/2,0),dz=Math.max(Math.abs(z-b.z)-b.d/2,0)
      return dx*dx+dz*dz<.25
    })
  const open=[[start.x,start.z]], seen=new Set()
  for(const [x,z] of open) {
    const key=x+','+z
    if(seen.has(key)||x<83||x>149||z<1||z>63||!clear(x,z))continue
    seen.add(key)
    open.push([x-.5,z],[x+.5,z],[x,z-.5],[x,z+.5])
  }
  for(const {x,z,name} of attractions) {
    assert.ok(clear(x,z),name)
    assert.ok(seen.has(Math.round(x*2)/2+','+Math.round(z*2)/2),name)
  }
})

test('All ride motors have geometry, valid parents and well formed closed tracks',()=>{
  assert.equal(motors.size,groups.length)
  assert.deepEqual(new Set(groups.map(g=>g.axis)),new Set(['y','z','lift','swing','shuttle']))
  for(const [i,g] of groups.entries()) {
    assert.ok(point(g) && Number.isFinite(g.speed) && (g.parent?g.speed<0:g.speed>0),g.id)
    assert.ok(boxes.some(b=>b.group===g.id),g.id)
    if(g.parent) {
      const parent=motors.get(g.parent)
      assert.ok(parent && groups.indexOf(parent)<i,g.id)
      assert.equal(g.speed,-parent.speed)
      assert.equal(g.axis,parent.axis)
    }
    if(g.axis==='shuttle') {
      const path=rides.find(a=>a.group===g.id).circuit
      assert.ok(path.length>=12 && distance(path[0],g)<.001,g.id)
      for(const [j,p] of path.entries()) {
        const leg=distance(p,path[(j+1)%path.length])
        assert.ok(point(p) && p.y>0 && leg>.1 && leg<3,g.id+' leg '+j)
      }
    }
  }
})

// Transform sample points into the actual oriented boxes used by the mesh
// baker. The actor's origin is at the feet, not at the centre of the torso.
function inside(p,b,r=0) {
  const a=b.ry||0,t=b.rz||0
  const x=p.x-b.x,y=p.y-b.y,z=p.z-b.z
  const u=x*Math.cos(a)-z*Math.sin(a)
  return Math.abs(x*Math.sin(a)+z*Math.cos(a))<b.d/2+r &&
    Math.abs(u*Math.cos(t)+y*Math.sin(t))<b.w/2+r &&
    Math.abs(y*Math.cos(t)-u*Math.sin(t))<b.h/2
}

test('Each boarding position has a moving floor and room to stand',()=>{
  for(const a of rides) {
    const {seat,name,group}=a
    assert.ok(point(seat) && motors.has(group),name)
    const floor={...seat,y:seat.y-.022}
    assert.ok(boxes.some(b=>b.group===group&&inside(floor,b)),name+' floor')
    const near=boxes.filter(b=>Math.abs(b.x-seat.x)<4 && Math.abs(b.z-seat.z)<4)
    for(let h=.05;h<1.66;h+=.075)
      assert.ok(!near.some(b=>inside({...seat,y:seat.y+h},b,.2)),name+' clearance '+h)
  }
})

// Follow the same pivot paths as SnazMotion.cpp in the local, Y-up coordinates.
// Wheel gondolas counter-rotate, so only their suspension pin follows the rim.
function passenger(a,phase) {
  const g=motors.get(a.group),p=a.seat,t=2*Math.PI*phase
  if(g.axis==='shuttle') {
    const i=phase*a.circuit.length,j=Math.floor(i)
    const u=a.circuit[j],v=a.circuit[(j+1)%a.circuit.length]
    assert.ok(g.x===p.x && g.z===p.z,a.name)
    return {x:u.x+(v.x-u.x)*(i-j),y:u.y+(v.y-u.y)*(i-j)+p.y-g.y,z:u.z+(v.z-u.z)*(i-j)}
  }
  if(g.axis==='lift') return {...p,y:p.y+2.5*(1-Math.cos(t))}
  if(g.axis==='y') {
    assert.equal(g.x,p.x,a.name)
    return {x:g.x+(p.z-g.z)*Math.sin(t),y:p.y,z:g.z+(p.z-g.z)*Math.cos(t)}
  }
  const hub=g.parent?motors.get(g.parent):g
  const angle=g.parent?t:Math.PI/4*Math.sin(t)
  const radius=hub.y-(g.parent?g.y:p.y)
  return {x:p.x+radius*Math.sin(angle),y:p.y+radius*(1-Math.cos(angle)),z:p.z}
}

test('Passengers clear the fixed supports over a complete circuit',()=>{
  for(const a of rides) {
    const fixed=[...boxes,...park.props.flatMap(placed).map(bounds)].filter(b=>!b.group && Math.abs(b.x-a.x)<5 && Math.abs(b.z-a.z+4)<4)
    // Include quarter-points on each segment of the steeper coaster courses.
    const samples=a.circuit?a.circuit.length*8:48
    for(let i=0;i<samples;i++) {
      const p=passenger(a,i/samples)
      assert.ok(p.y>.37 && Math.abs(p.x-a.x)<4.5 && Math.abs(p.z-a.z+4)<2.9,a.name)
      for(const b of fixed) {
        if(Math.abs(p.x-b.x)+Math.abs(p.z-b.z)>b.w+b.h+b.d+1) continue
        for(let h=.04;h<1.61;h+=.13) {
          if(inside({x:p.x,y:p.y+h,z:p.z},b,.2))
            assert.fail(a.name+' passenger overlaps '+JSON.stringify(b)+' at sample '+i)
        }
      }
    }
  }
})
