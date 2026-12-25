import test from 'node:test'
import assert from 'node:assert/strict'
import { createWorld } from '../src/world.js'
import { marquee } from '../src/marquee.js'
import { bounds, placed } from '../src/props.js'

const { places, boxes, signs, land, props: furniture } = createWorld()
const lot = places.find(p => p.id === 'lot')
const onLand = (x,z) => land.some(r => Math.abs(x-r.x)<=r.w/2 && Math.abs(z-r.z)<=r.d/2)

// Split at every shoreline so a cell spanning two adjoining islands is valid,
// but even a narrow water gap anywhere inside the cell fails.
function slices(lo,hi,axis,size) {
  const edges = land.flatMap(r => [r[axis]-r[size]/2,r[axis]+r[size]/2])
  const points = [lo,...new Set(edges.filter(v=>lo<v && v<hi)),hi].sort((a,b)=>a-b)
  return points.slice(1).map((v,i)=>(v+points[i])/2)
}
function terrain(x0,x1,z0,z1,expected) {
  for (const x of slices(x0,x1,'x','w')) for (const z of slices(z0,z1,'z','d')) {
    assert.equal(onLand(x,z),expected,`terrain at (${x}, ${z})`)
  }
}

// Project tilted beams and rotated signs onto the ground using the kit's
// Z tilt followed by Y yaw. Include sign boards and their actual lettering,
// and every part of the sculpted props.
const props = boxes.concat(signs.flatMap(s=>marquee(s)),furniture.flatMap(placed).map(bounds)).filter(p=>!p.sky)
function clear(x0,x1,z0,z1,ceiling=Infinity) {
  for (const p of props) {
    const tilt = p.rz || 0, yaw = p.ry || 0
    const halfY = (Math.abs(Math.sin(tilt))*p.w + Math.abs(Math.cos(tilt))*p.h)/2
    if (p.y-halfY>=ceiling || p.y+halfY<=0 || (!p.solid && p.y+halfY<.05)) continue
    const span = Math.abs(Math.cos(tilt))*p.w + Math.abs(Math.sin(tilt))*p.h
    const c = Math.abs(Math.cos(yaw)), s = Math.abs(Math.sin(yaw))
    const halfX = (span*c+p.d*s)/2, halfZ = (span*s+p.d*c)/2
    if (p.x+halfX<=x0 || p.x-halfX>=x1 || p.z+halfZ<=z0 || p.z-halfZ>=z1) continue
    assert.fail('Obstruction: '+JSON.stringify(p))
  }
}

test('East Village is the 21st stop with an open path through the gate',()=>{
  assert.equal(places.length,21)
  assert.equal(places[20],lot)
  assert.deepEqual([lot.id,lot.name,lot.x,lot.z],['lot','East Village',28,-13])
  terrain(lot.x-.3,38.3,lot.z-.3,-11.7,true)
  clear(lot.x-.3,38.3,lot.z-.3,-11.7,1.66)
})

test('The 225 one-metre cells are on land at the expected Unreal grid coordinates',()=>{
  // Invert tools/bake.mjs centimetre coordinates to check the playable grid.
  for (let X=500; X<=1900; X+=100) for (let Y=3100; Y<=4500; Y+=100) {
    const x=Y/100, z=-X/100
    terrain(x-.5,x+.5,z-.5,z+.5,true)
  }
})

test('No static props enter the lot at any building height',()=>{
  clear(30.5,45.5,-19.5,-4.5)
})

test('Two metres of water separate the East Village shoreline from Queens',()=>{
  terrain(45.5,47,-19.5,-4.5,true)
  terrain(47,49,-19.5,-4.5,false)
  terrain(49,50,-19.5,-4.5,true)
})
