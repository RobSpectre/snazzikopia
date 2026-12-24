import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'

test('Handheld marquees keep the full backing and one outward face per ink stroke', t => {
  const city = JSON.parse(readFileSync(new URL('../Content/Data/City.json', import.meta.url)))
  // SnazCity checks HasField, so even a false tag would flatten that region.
  const boards = city.regions.filter(r => 'marquee' in r)
  assert.equal(boards.length, city.signs.length)
  let strokes = 0
  for (const [i, region] of boards.entries()) {
    const [x,y,z,w,h,label,ink,back,angle] = city.signs[i]
    const [board,...letters] = region.parts
    assert.equal(region.marquee, true, label)
    assert.deepEqual(board.slice(0,8), [x,y,z,1.4,w,h,back,false], label)
    assert.ok(letters.length, label)
    for (const p of region.parts)
      assert.deepEqual([p[8] ?? 0, p[9] ?? 0, p[10] ?? 0], [angle,0,0], label)

    // Unreal rotates by -angle. Project each centre onto local -X and +Y.
    const c = Math.cos(angle), s = Math.sin(angle)
    for (const [u,v,centerZ,depth,width,height,color] of letters) {
      assert.equal(color, ink, label)
      assert.equal(depth, .6, label)
      const front = (x-u)*c + (v-y)*s, across = (u-x)*s + (v-y)*c
      const gap = front - (board[3] + depth)/2
      // One millimetre, allowing for yaw rounded to four decimal places.
      assert.ok(gap > 0 && Math.abs(gap-.1) < .0002 + Math.abs(across)*.00005, label)
      assert.ok(Math.abs(across) + width/2 <= w/2 && Math.abs(centerZ-z) + height/2 <= h/2, label)
    }
    strokes += letters.length
  }
  t.diagnostic(`${boards.length} signs, ${strokes} strokes, ${strokes * (24-4)} fewer handheld vertices`)
})
