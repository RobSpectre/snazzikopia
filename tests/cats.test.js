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
  const ink = '#2c2434', ginger = '#d57b39'
  // Cheeks from each cat's own right to her own left. The coats are opposites.
  for (const [cat, iris, cheeks] of [[fleur, '#f6a32e', [ink, ginger]], [molly, '#61c598', [ginger, ink]]]) {
    const {parts} = cat.head
    assert.equal(parts.filter(p => p.color === iris).length, 2)
    assert.equal(parts.filter(p => p.glow).length, 4)
    for (const s of [-1, 1]) {
      const fur = parts.filter(p => p.shape === 'lock' && !p.paint && p.x*s > .2 && p.y < .85)
      assert.ok(fur.some(p => p.color === cheeks[s < 0 ? 0 : 1]), 'swept cheek fur')
      assert.ok(!fur.some(p => p.color === cheeks[s < 0 ? 1 : 0]), 'the mask is split')
      assert.equal(cat[s < 0 ? 'earL' : 'earR'].parts[0].color, s < 0 ? ink : ginger)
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

test('Fleur smirks, Molly smiles and neither scowls', () => {
  const lip = fleur.head.parts.find(p => p.color === '#472333')
  const corner = (cat, s) => {
    const line = cat.head.parts.filter(p => p.color === '#5a2834' && p.x*s > 0)
    assert.ok(line.length > 6)
    return line.reduce((a, p) => p.x*s > a.x*s ? p : a)
  }
  for (const cat of [fleur, molly]) for (const s of [-1, 1]) {
    assert.ok(corner(cat, s).y > lip.y + .04, 'corners turn up')
    // Pale painted brows. Low inner ends over raised outer ones look angry.
    const pale = cat === molly ? '#f3dfc6' : s < 0 ? '#f6b785' : '#e5954c'
    const brow = cat.head.parts.filter(p => p.paint && p.color === pale && p.h < .03 && p.y > .88 && p.x*s > .05)
      .sort((a, b) => a.x*s - b.x*s)
    assert.ok(brow.length > 4)
    assert.ok(Math.max(...brow.map(p => p.y)) > brow[0].y + .01, 'arched')
    assert.ok(brow.at(-1).y < brow[0].y + .02, 'no scowl')
  }
  assert.ok(corner(fleur, 1).y > corner(fleur, -1).y + .015, 'one side higher')
  assert.ok(Math.abs(corner(molly, 1).y - corner(molly, -1).y) < 1e-9)
})

test('Ears, eyelids and jaws are separate joints that ride on the head', () => {
  for (const cat of [fleur, molly]) {
    for (const id of ['earL', 'earR', 'lids', 'jaw']) assert.equal(cat[id].parent, 'head', id)
    assert.ok(cat.earL.x < 0 && cat.earR.x > 0)
    assert.deepEqual(xyz(cat.lids), xyz(cat.head))
    // A half lid for judging and dozing sits outside the everyday one and
    // inside the closed shells, and leaves most of the eye to see.
    assert.equal(cat.moodSoft.parent, 'head')
    assert.deepEqual(xyz(cat.moodSoft), xyz(cat.head))
    for (const s of [-1, 1]) {
      const lid = parts => parts.find(p => !p.cut && !p.paint && /^(upper|soft)/.test(p.skin) && p.x*s > 0)
      const usual = lid(cat.head.parts), half = lid(cat.moodSoft.parts)
      assert.ok(half.w > usual.w && half.h > usual.h && half.d > usual.d)
      const trim = parts => parts.find(p => p.cut && p.shape === 'tube' && /^(upper|soft)/.test(p.skin) && p.x*s > 0)
      const line = p => p.y + p.h/2
      const eye = cat.head.parts.find(p => /^eye /.test(p.skin) && !p.cut && !p.paint && p.x*s > 0)
      const shut = (eye.y + eye.h/2 - line(trim(cat.moodSoft.parts))) / eye.h
      assert.ok(shut > .42 && shut < .6, 'half shut, not ' + shut)
      assert.ok(line(trim(cat.head.parts)) > line(trim(cat.moodSoft.parts)) + .04)
    }
    // The closed shells cover the eyes completely.
    for (const s of [-1, 1]) {
      const ball = cat.head.parts.find(p => /^eye /.test(p.skin) && !p.cut && !p.paint && p.x*s > 0)
      const shut = cat.lids.parts.find(p => !p.cut && !p.paint && p.x*s > 0)
      assert.ok(shut.w > ball.w && shut.h > ball.h && shut.d > ball.d)
      assert.ok(Math.hypot(...delta(ball, shut)) < 1e-9)
    }
  }
  // One white sock is higher than the others, and only Fleur's.
  const top = leg => Math.max(...leg.parts.filter(p => p.color === '#f6b785').map(p => p.y + p.h/2))
  const socks = ['frontL', 'left', 'right'].map(id => top(fleur[id]))
  assert.ok(top(fleur.frontR) > Math.max(...socks) + .04)
})

test('Both tail paths are connected and tapered without folding the inner skin', () => {
  for (const {tail} of [fleur, molly]) {
    const path = tail.parts
    const widths = path.map(p => p.h), peak = widths.indexOf(Math.max(...widths))
    if (tail === fleur.tail) assert.equal(peak, 0, 'a thin tail only tapers')
    else assert.ok(peak > 10 && widths[peak] > 1.8*widths[0], 'a plume fills out')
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
      // Combed tiers may ripple by a hair. Anything more reads as beads.
      if (i > peak) assert.ok(p.h <= 1.03*Math.min(...widths.slice(peak, i)), 'no bead-like swellings')
      else assert.ok(p.h >= .97*Math.max(...widths.slice(0, i)), 'no bead-like necks')
      if (i + 1 === path.length) continue
      const outVec = delta(path[i+1], p), a = unit(inVec), b = unit(outVec)
      const curvature = 2 * Math.hypot(...a.map((v, j) => v - b[j])) / (step + Math.hypot(...outVec))
      assert.ok(curvature * p.h / 2 < .9, 'bend radius must exceed the fur radius')
      const tangent = unit(a.map((v, j) => v + b[j]))
      assert.ok(Math.hypot(...axis(p).map((v, j) => v - tangent[j])) < 1e-6)
    }
    assert.ok(length > .95 && length < 1.10)
    assert.ok(path.at(-1).h < widths[peak] * .03, 'small end cap')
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
