import test from 'node:test'
import assert from 'node:assert/strict'
import { cyclone } from '../src/world/cyclone.js'
import { makeKit } from '../src/world/kit.js'
import { marquee } from '../src/marquee.js'

const world={boxes:[],signs:[],lights:[]}
cyclone(makeKit(world))
const track=world.cyclone
const at=i=>track[(i+track.length)%track.length]
const dist=(p,q)=>Math.hypot(p.x-q.x,p.y-q.y,p.z-q.z)
const rad=Math.PI/180

test('One closed, continuous 2640-foot circuit in 1:50',()=>{
  let length=0, seconds=0, drop=0
  for (const [i,p] of track.entries()) {
    const q=at(i+1), d=dist(p,q)
    assert.ok(d>.69 && d<.72)
    assert.ok(p.speed>=2 && p.speed<27)
    assert.ok(Math.abs(p.bank)<=30.01)
    assert.ok(Math.abs(q.bank-p.bank)<9)
    assert.ok(p.x>158 && p.x<194 && p.z>-6 && p.z<122)
    length+=d
    seconds+=2*d/(p.speed+q.speed)
    drop=Math.max(drop,Math.asin((p.y-q.y)/d)/rad)
  }
  assert.ok(Math.abs(length-2640*.3048)<.001)
  assert.ok(Math.abs(seconds-110)<.01)
  assert.ok(Math.abs(Math.max(...track.map(p=>p.y))-75*.3048)<.003)
  assert.ok(Math.abs(drop-58.6)<.01)
  assert.ok(dist(track[0],{x:174,y:2,z:22})<.001)
  assert.ok(at(1).z<at(0).z)
})

test('The course weaves back under both high turns before the inset final fan',()=>{
  const fans=track.filter((p,i)=>(p.z-at(i-1).z)*(at(i+1).z-p.z)<0)
  assert.equal(fans.length,6)
  const [lead,south,north,inside,returning,final]=fans
  assert.ok(lead.z<5 && lead.y<2 && lead.bank>0)
  assert.ok(south.z>115 && south.y>17 && south.bank < -10)
  assert.ok(north.z<2 && north.y>20 && north.bank>10)
  assert.ok(inside.z>110 && inside.y<south.y-4 && inside.bank>15)
  assert.ok(returning.z<4 && returning.y<north.y-4 && returning.bank>15)
  assert.ok(final.z<102 && final.z>95 && final.bank>15)
  assert.ok(world.boxes.length<16000)
})

// Beam boxes use local Z rotation before world Y rotation. Test the vehicle
// against that actual oriented timber and rail geometry, not just the path.
const dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]]
function frame(yaw,pitch,bank=0) {
  const c=Math.cos(yaw),s=Math.sin(yaw),h=Math.sin(pitch),v=Math.cos(pitch)
  const up=[-c*h,v,-s*h],side=[-s,0,c],r=Math.sin(bank),u=Math.cos(bank)
  return [[c*v,h,s*v],up.map((e,i)=>u*e+r*side[i]),side.map((e,i)=>u*e-r*up[i])]
}
function overlap(a,b) {
  const delta=[a.x-b.x,a.y-b.y,a.z-b.z]
  const radius=(box,n)=>Math.abs(dot(box.axes[0],n))*box.w/2+
    Math.abs(dot(box.axes[1],n))*box.h/2+Math.abs(dot(box.axes[2],n))*box.d/2
  const separated=n=>Math.abs(dot(delta,n))>radius(a,n)+radius(b,n)+1e-7
  if (a.axes.some(separated)||b.axes.some(separated)) return false
  for (const u of a.axes) for (const v of b.axes) if (separated(cross(u,v))) return false
  return true
}
test('The cars, passengers and chase camera clear the structure through every crossing',()=>{
  const boxes=[...world.boxes,...world.signs.flatMap(marquee)].map(b=>({
    ...b,axes:frame(-(b.ry||0),b.rz||0),radius:Math.hypot(b.w,b.h,b.d)/2
  }))
  for (const [i,p] of track.entries()) {
    const a=at(i-1), b=at(i+1), dx=b.x-a.x, dz=b.z-a.z
    const axes=frame(Math.atan2(dz,dx),Math.atan2(b.y-a.y,Math.hypot(dx,dz)),p.bank*rad)
    // The wheel/track interface occupies the lowest 22 cm.
    for (const [offset,w,h,d] of [[1.39,2.3,2.34,1.65],[2.78,.35,.35,.35]]) {
      const [x,y,z]=[p.x,p.y,p.z].map((v,j)=>v+offset*axes[1][j])
      const envelope={x,y,z,w,h,d,axes}
      for (const box of boxes) {
        if (Math.abs(box.x-x)>box.radius+2 || Math.abs(box.z-z)>box.radius+2 ||
            Math.abs(box.y-y)>box.radius+2) continue
        if (overlap(box,envelope)) assert.fail('Blocked rail sample '+i+' by '+JSON.stringify(box))
      }
    }
  }
})
