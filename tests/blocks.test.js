import { test } from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { blocks, categories } from '../src/blocks.js'
import { finishes } from '../src/finishes.js'
import { finishId } from '../src/world/surfaces.js'

test('builder catalog has a stable starter belt and unique ids', () => {
  assert.equal(new Set(blocks.map(b => b.id)).size, blocks.length)
  for (const b of blocks) {
    assert.match(b.id, /^[a-z][a-zA-Z_]*$/)
    assert.ok(categories.includes(b.category), b.id + ' sits on an unknown shelf: ' + b.category)
  }
  assert.equal(new Set(categories).size, categories.length)
})

// Every saved build is made of these. An id, height or solid that changes
// here breaks a house somebody already lives in.
const first = 'snow brick oak glass roof stairs hedge lantern~ gift brownstone marble asphalt paver subway copper ' +
  'checker clay concrete rose slab- column walnut cedar birch blue pink cream deck- woodsteps crate picket fence ' +
  'clear brass balcony books sofa table rug~ fireplace grass ice leaves powder soil planter~ fir~ tree~ lights~ ' +
  'snowman~ candle~ cane~ mintgift hydrant bench post tower awning neon~ amp keys guitar~ drum stage mic~ bowl~ ' +
  'bed~ cat hide pumpkin~ cups~ popcorn~ purse~ roller hotdog~ witch~ snooze~ ferry~'
test('the first 78 pieces keep their order, ids, heights and solidity', () => {
  const now = blocks.slice(0, 78).map(b => b.id + (b.height === .5 ? '-' : '') + (b.solid ? '' : '~'))
  assert.equal(now.join(' '), first)
})

test('optional fields hold what the game expects', () => {
  const hex = /^#[a-f0-9]{6}$/i
  for (const {id, line, light, use, seat, tint, at, scale, mesh, alt, keepsake} of blocks) {
    if (line !== undefined) assert.ok(line.length > 3 && line.length <= 70 && !/[|]|\s$/.test(line), id + ' line')
    if (light) {
      assert.match(light.color, hex, id)
      assert.ok(light.radius >= 1 && light.radius <= 8 && light.y >= 0 && light.y <= 1, id + ' light, in metres')
    }
    if (use !== undefined) assert.ok(['lamp', 'fire', 'sit', 'piano', 'record', 'gift', 'dish', 'knock'].includes(use), id + ' ' + use)
    if (seat !== undefined) assert.ok(seat > 0 && seat <= 1, id + ' seat, in metres')
    if (tint !== undefined) assert.match(tint, hex, id)
    if (at) assert.ok(at.length === 3 && at.every(n => Math.abs(n) <= 1), id + ' at, in metres')
    if (scale !== undefined) assert.ok(scale > 0 && scale < 4, id)
    for (const m of [mesh, alt]) if (m !== undefined) assert.match(m, /^prop\/[a-z0-9-]+$/, id)
    assert.ok(keepsake === undefined || keepsake === true, id)
  }
})

test('drawn finishes are known and only sit on straight, dark boxes', () => {
  for (const {id, parts} of blocks) for (const p of parts) {
    if (p.finish === undefined) continue
    const n = finishId(p.finish)
    assert.ok(n > 0 && n <= 33, id + ' ' + p.finish)
    // A drawn pattern reads the flat face of a box. A lamp has no use for one.
    if (n > 6) assert.ok(!p.shape && !p.ry && !p.rz && !p.glow, id + ' ' + p.finish)
  }
  const shader = ['shade_city.py', 'shade_pieces.py'].map(f => readFileSync(new URL('../tools/' + f, import.meta.url), 'utf8'))
  for (let n = 21; n <= 33; ++n) assert.ok(shader[1].includes('Id<' + (n - .5) + ')'), 'The shader draws finish ' + (n - 1))
})

function reach({w, h, d, ry = 0, rz = 0}) {
  const [c, s] = [Math.abs(Math.cos(rz)), Math.abs(Math.sin(rz))]
  const flat = c*w + s*h, [a, b] = [Math.abs(Math.cos(ry)), Math.abs(Math.sin(ry))]
  return [a*flat + b*d, s*w + c*h, b*flat + a*d]
}

test('pictures can draw every finish, and patterns line up across a wall', () => {
  const base = [.4, .3, .2], used = new Set(blocks.flatMap(b => b.parts.map(p => p.finish)).filter(Boolean))
  for (const name of used) {
    const draw = finishes[name]
    assert.ok(draw, name)
    if (finishId(name) < 20) continue
    for (let i = 0; i < 60; ++i) {
      const u = Math.sin(i * 7.3) * 49, v = Math.sin(i * 3.9 + 1) * 49, here = draw(u, v, base).c
      for (const [x, y] of [[u + 100, v], [u, v - 100]])
        draw(x, y, base).c.forEach((c, k) => assert.ok(Math.abs(c - here[k]) < .02 || name === 'icing' || name === 'tile', `${name} at ${u}, ${v}`))
    }
  }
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
      // Webs, ladders and panes lean. Measure them the way they stand.
      const [w, h, d] = reach(p)
      assert.ok(Math.abs(p.x) + w / 2 <= 0.500001, id)
      assert.ok(Math.abs(p.z) + d / 2 <= 0.500001, id)
      assert.ok(p.y >= h / 2 - 1e-6 && p.y + h / 2 <= height + 1e-6, id)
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

test('a pot of paint finds the main part of every box piece and never half of one', () => {
  const rgb = hex => [1, 3, 5].map(i => parseInt(hex.slice(i, i + 2), 16) / 255)
  // The rule of the shader: hue against hue, sharp up to .16 and gone at .24.
  const off = (a, b) => Math.max(...a.map((v, i) => Math.abs(v / Math.max(...a) - b[i] / Math.max(...b))))
  for (const {id, parts, color, tint, mesh} of blocks) {
    if (mesh) continue
    let hit = 0, all = 0
    for (const p of parts) {
      const area = p.w*p.h + p.h*p.d + p.w*p.d
      all += area
      if (off(rgb(p.color), rgb(tint || color)) < .2) hit += area
    }
    // A letter is thin, and its glyph is what should change.
    assert.ok(hit / all > (id.startsWith('letter_') ? .02 : .12), id + ' takes paint on ' + (100*hit/all).toFixed(0) + '%')
  }
  const at = id => blocks.find(b => b.id === id)
  for (const id of ['glass', 'brass', 'snow', 'neon', 'awning', 'column', 'keys', 'bed']) assert.ok(at(id).tint, id)
})
