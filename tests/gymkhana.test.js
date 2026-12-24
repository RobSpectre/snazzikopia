import test from 'node:test'
import assert from 'node:assert/strict'
import { createWorld } from '../src/world.js'
import { makeKit } from '../src/world/kit.js'
import { gymkhana } from '../src/world/gymkhana.js'
import { marquee } from '../src/marquee.js'

const scene = createWorld()
const practice = { boxes: [], signs: [] }
gymkhana(makeKit(practice))
const parts = [...practice.boxes, ...practice.signs.flatMap(marquee)]
const cones = practice.boxes.filter(p => p.shape === 'cone')

test('Gymkhana stays cosmetic in the existing Staten Island lot', () => {
  assert.equal(scene.signs.filter(s => s.text === 'GYMKHANA').length, 1)
  assert.ok(parts.length <= 200)
  for (const p of parts) {
    assert.ok(!p.solid)
    // Conservatively enclose each rotated part. The road and marathon
    // run along z=40, the M14 pole at 42.7 and the last sidewalk at 44.65.
    const radius = Math.hypot(p.w, p.d, p.rz ? p.h : 0) / 2
    assert.ok(Math.abs(p.x + 28) + radius < 9)
    const depth = (p.w * Math.abs(Math.sin(p.ry || 0)) + p.d * Math.abs(Math.cos(p.ry || 0))) / 2
    assert.ok(Math.abs(p.z - 55) + depth <= 8)
  }
  for (const p of scene.boxes.filter(p => p.solid))
    assert.ok(Math.abs(p.x + 28) >= 8.5 + p.w / 2 || Math.abs(p.z - 55) >= 7.5 + p.d / 2)
})

test('The entire overhead sign clears cars and tall vehicles', () => {
  const overhead = parts.filter(p => p.z < 48)
  assert.ok(overhead.length > 0)
  for (const p of overhead) assert.ok(p.y - p.h / 2 >= 2.5)
})

test('The grid has room for a car and the cones leave a slalom between rings', () => {
  assert.equal(cones.length, 7)
  for (const c of cones) {
    assert.ok(Math.hypot(c.x + 28, c.z - 60.75) > 2.5)
    assert.equal(c.rz, Math.PI / 2)
  }
  const slalom = cones.filter(c => Math.abs(c.x + 28) < 1).sort((a,b) => b.z - a.z)
  assert.deepEqual(slalom.map(c => Math.sign(c.x + 28)), [-1, 1, -1])
  for (let i = 1; i < slalom.length; i++) assert.ok(slalom[i - 1].z - slalom[i].z >= 3)
  for (const x of [-32,-24]) assert.ok(cones.some(c => c.x === x && c.z === 53.5))
})
