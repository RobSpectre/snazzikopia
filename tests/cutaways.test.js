import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'

const city = JSON.parse(readFileSync(new URL('../Content/Data/City.json', import.meta.url)))
const {regions} = city

test('Staten Island shares a ground-only mesh across the entire map', () => {
  const base = regions.find(r => r.parts.some(([x,y,z,d,w]) =>
    x===-5300 && y===-4600 && z===-106 && d===3600 && w===6400))
  assert.ok(base && !base.group && !base.cutaway && !base.sky)
  // The surface, quay and foundation of all nine islands. A positive
  // height here would indicate street furniture in the ground batch.
  assert.equal(base.parts.length,27)
  assert.ok(base.parts.every(p => p[2]+p[5]*.5<=0 && !p[9]))
  assert.ok(base.parts.some(p => p[1]>10000))
  assert.ok(base.parts.some(p => p[0]>8000))
})

test('Wonder Wheel supports and nameplate follow the wheel cutaway without revolving', () => {
  const fixed = regions.filter(r => r.cutaway==='wheel')
  assert.equal(fixed.length,2)
  assert.ok(fixed.every(r => !r.group))
  const sign = city.signs.find(s => s[5]==='WONDER WHEEL')
  assert.deepEqual(fixed.find(r => r.marquee).parts[0].slice(0,3),sign.slice(0,3))
  assert.ok(regions.some(r => r.group==='wheel' && !r.cutaway))
})
