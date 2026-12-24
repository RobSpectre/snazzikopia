import { test } from 'node:test'
import assert from 'node:assert/strict'
import { blocks } from '../src/blocks.js'

test('builder catalog has a stable starter belt and unique ids', () => {
  assert.ok(blocks.length >= 55)
  assert.equal(new Set(blocks.map(b => b.id)).size, blocks.length)
  assert.equal(new Set(blocks.map(b => b.category)).size, 8)
  assert.deepEqual(blocks.slice(0, 9).map(b => b.id),
    ['snow', 'brick', 'oak', 'glass', 'roof', 'stairs', 'hedge', 'lantern', 'gift'])
})

test('every Unreal piece fits its grid footprint, including glowing and half-height parts', () => {
  for (const {id, parts, height, solid, color} of blocks) {
    assert.equal(typeof solid, 'boolean')
    assert.match(color, /^#[a-f0-9]{6}$/i)
    assert.ok(height === 1 || height === 0.5, id)
    assert.ok(parts.length > 0 && parts.length <= 40, id)
    for (const p of parts) {
      assert.match(p.color, /^#[a-f0-9]{6}$/i)
      assert.ok(p.w > 0 && p.h > 0 && p.d > 0, id)
      assert.ok(Math.abs(p.x) + p.w / 2 <= 0.500001, id)
      assert.ok(Math.abs(p.z) + p.d / 2 <= 0.500001, id)
      assert.ok(p.y >= p.h / 2 - 1e-6 && p.y + p.h / 2 <= height + 1e-6, id)
      assert.ok(p.glow === undefined || p.glow === true, id)
    }
  }
})

test('parts avoid overlapping coplanar faces that would flicker in the renderer', () => {
  const axes = [['x', 'w'], ['y', 'h'], ['z', 'd']]
  for (const {id, parts} of blocks) {
    for (const [index, a] of parts.entries()) {
      for (const b of parts.slice(0, index)) {
        const overlaps = axes.every(([c, size]) =>
          Math.abs(a[c] - b[c]) + 1e-6 < (a[size] + b[size]) / 2)
        if (!overlaps) continue
        for (const side of [-0.5, 0.5]) {
          for (const [c, size] of axes) {
            assert.notEqual(a[c] + side*a[size], b[c] + side*b[size], id + ' ' + index + ' ' + c)
          }
        }
      }
    }
  }
})
