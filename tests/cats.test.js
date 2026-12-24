import test from 'node:test'
import assert from 'node:assert/strict'
import { mammal } from '../src/cats.js'
import { sweep } from '../src/sweep.js'

const joints = id => Object.fromEntries(mammal(id, 'home', 0, 0).joints.map(j => [j.id, j]))
const fleur = joints('fleur'), molly = joints('molly')
const xyz = ({x, y, z}) => [x, y, z]
const delta = (a, b) => [a.x - b.x, a.y - b.y, a.z - b.z]
const unit = v => v.map(x => x / Math.hypot(...v))
const axis = ({ry, rz}) => [Math.cos(ry) * Math.cos(rz), Math.sin(rz), -Math.sin(ry) * Math.cos(rz)]

test('Fleur holds the folded note at its top edge when the head nods', () => {
  const {head} = fleur
  // SnazLetter::Bite is local to the neck, in Unreal centimetres.
  const bite = {x: head.x, y: head.y + .087, z: head.z + .35}
  const lip = head.parts.find(p => p.color === '#472333')
  const radii = [lip.w / 2, lip.h / 2, lip.d / 2]
  const depth = Math.hypot(...delta(bite, lip).map((v, i) => v / radii[i]))
  assert.ok(depth > .9 && depth < 1, 'paper should touch the lip just inside the mouth')
  assert.ok(Math.abs(bite.y - .655) < 1e-6 && Math.abs(bite.z - .524) < 1e-6)
})

test('Both faces have two reflected eyes, distinct coat markings and rooted whiskers', () => {
  for (const [cat, iris, cheek] of [[fleur, '#f6a32e', '#211c2b'], [molly, '#61c598', '#d57b39']]) {
    const {parts} = cat.head
    assert.equal(parts.filter(p => p.color === iris).length, 2)
    assert.equal(parts.filter(p => p.glow).length, 4)
    assert.ok(parts.some(p => p.shape === 'oval' && p.color === cheek && p.x < -.2))
    for (const s of [-1, 1]) {
      const whiskers = parts.filter(p => p.shape === 'lock' && p.h < .01 && p.w > .2 && p.x*s > 0)
      assert.equal(whiskers.length, 3)
      for (const hair of whiskers) {
        const offset = axis(hair).map(a => a * hair.w / 2)
        const root = xyz(hair).map((v, i) => v - offset[i])
        assert.ok(parts.some(p => p.shape === 'oval' &&
          Math.hypot(...xyz(p).map((v, i) => v - root[i])) < 1e-6))
        assert.ok((hair.x + offset[0])*s > .3, 'tip clears the cheek')
      }
    }
  }
})

test('Both tail paths are connected and tapered without folding the inner skin', () => {
  for (const {tail} of [fleur, molly]) {
    const path = tail.parts
    assert.equal(Math.hypot(...delta(tail, path[0])), 0, 'pivot at first ring')
    let length = 0
    for (const [i, p] of path.entries()) {
      assert.ok(['tube', 'oval'].includes(p.shape))
      assert.equal(p.h, p.d)
      assert.ok(p.h > 0)
      if (!i) continue
      const inVec = delta(p, path[i-1]), step = Math.hypot(...inVec)
      assert.ok(step > .001 && step < .03)
      length += step
      assert.ok(p.h <= path[i-1].h, 'no bead-like swellings')
      if (i + 1 === path.length) continue
      const outVec = delta(path[i+1], p), a = unit(inVec), b = unit(outVec)
      const curvature = 2 * Math.hypot(...a.map((v, j) => v - b[j])) / (step + Math.hypot(...outVec))
      assert.ok(curvature * p.h / 2 < .9, 'bend radius must exceed the fur radius')
      const tangent = unit(a.map((v, j) => v + b[j]))
      assert.ok(Math.hypot(...axis(p).map((v, j) => v - tangent[j])) < 1e-6)
    }
    assert.ok(length > .95 && length < 1.10)
    assert.ok(path.at(-1).h < path[0].h * .03, 'small end cap')
    assert.ok(path.slice(-8).some(p => p.shape === 'oval'), 'rounded offline tip')
  }
  assert.ok(fleur.tail.parts.at(-1).x < 0 && molly.tail.parts.at(-1).x > 0)
})

test('A sweep rejects a broken centerline before generating invalid tangents', () => {
  const point = x => [x, 0, 0, .1, '#112233']
  const build = path => sweep(() => {}, path)
  assert.throws(() => build([point(0)]), /at least two/)
  assert.throws(() => build([point(0), point(0)]), /Coincident/)
  assert.throws(() => build([point(0), point(1), point(0)]), /reversing/)
  assert.throws(() => build([point(0), [1, 0, 0, 0]]), /radii/)
})
