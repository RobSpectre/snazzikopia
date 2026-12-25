import { test } from 'node:test'
import assert from 'node:assert/strict'
import { blocks } from '../src/blocks.js'
import { kits } from '../src/kits.js'

const catalog = new Map(blocks.map(block => [block.id, block]))
const byId = new Map(kits.map(kit => [kit.id, kit]))

const old = 'heart brownstone stage holiday pets brandy'.split(' ').map(s => 'kit_' + s)
const rooms = 'kitchen parlor bath vinyl stoop ginger crypt diner subway garden palace bedroom fort sills couch'.split(' ').map(s => 'kit_' + s)
test('the six old kits come first and the rooms follow', () => {
  assert.deepEqual(kits.map(k => k.id), [...old, ...rooms])
})

test('a room shows off new pieces, says something dry and gives no keepsake away', () => {
  for (const {id, members, line} of kits) {
    for (const [block] of members) assert.ok(!catalog.get(block).keepsake, id + ' gives away ' + block)
    if (!rooms.includes(id)) continue
    const fresh = new Set(members.map(m => m[0]).filter(b => blocks.findIndex(q => q.id === b) >= 78))
    assert.ok(fresh.size >= 3, id + ' uses ' + [...fresh])
    assert.ok(line && line.length <= 70 && !line.includes('|'), id)
  }
})

test('unique kits use real inventory pieces and integer half-levels', () => {
  assert.equal(byId.size, kits.length)
  for (const {id, name, members} of kits) {
    assert.match(id, /^kit_[a-z]+$/)
    assert.ok(name && name.length <= 16, id)
    assert.ok(members.length > 0 && members.length <= 60, id)
    assert.ok(members.some(([, , , level]) => level === 0), id)
    for (const entry of members) {
      assert.equal(entry.length, 5)
      const [block, north, east, level, turn] = entry
      assert.ok(catalog.has(block), block)
      assert.ok([north, east, level, turn].every(Number.isInteger), entry.join())
      assert.ok(Math.abs(north) <= 3 && Math.abs(east) <= 3, id)
      assert.ok(level >= 0 && turn >= 0 && turn < 4, entry.join())
    }
  }
})

test('pieces occupy distinct cells and every overhang connects to the build', () => {
  for (const {id, members} of kits) {
    const cells = new Set()
    for (const [block, n, e, level] of members) {
      const height = 2 * catalog.get(block).height
      for (let z = level; z < level + height; ++z) {
        const key = [n, e, z].join()
        assert.ok(!cells.has(key), id + ' overlap at ' + key)
        cells.add(key)
      }
    }
    const queue = [[0, 0, 0]]
    const directions = [[1,0,0], [-1,0,0], [0,1,0], [0,-1,0], [0,0,1], [0,0,-1]]
    for (const [n, e, z] of queue) {
      if (!cells.delete([n, e, z].join())) continue
      for (const [dn, de, dz] of directions) queue.push([n+dn, e+de, z+dz])
    }
    assert.equal(cells.size, 0, id + ' disconnected at ' + [...cells].join(' / '))
  }
})

test('the gift reel heart builds upwards from its single rose-brick point', () => {
  const {members} = byId.get('kit_heart')
  const expected = ['...#...', '..###..', '.#####.', '#######', '###.###', '.##.##.']
  const rows = expected.map(() => Array(7).fill('.'))
  for (const [block, n, e, level] of members) {
    assert.equal(n, 0)
    assert.equal(block, level < 8 ? 'rose' : 'pink')
    rows[level / 2][e + 3] = '#'
  }
  assert.deepEqual(rows.map(line => line.join('')), expected)
})

test('the scenes include the four pets, the backline, the stoop and a holiday tree', () => {
  for (const [id, details] of [
    ['kit_pets', ['bowl', 'cat', 'bed', 'hide']],
    ['kit_stage', ['mic', 'keys', 'guitar', 'amp', 'drum']],
    ['kit_brownstone', ['stairs', 'balcony', 'brick', 'tower']],
    ['kit_holiday', ['tree', 'lights', 'snowman', 'gift', 'mintgift']]
  ]) {
    const pieces = byId.get(id).members.map(([block]) => block)
    for (const detail of details) assert.ok(pieces.includes(detail), id + ' lacks ' + detail)
  }
})

test('the two velvet chairs face each other across the Brandy Library table', () => {
  const {members} = byId.get('kit_brandy')
  const furniture = members.filter(([id]) => id === 'table' || id === 'sofa')
  assert.deepEqual(furniture, [
    ['table', 0, 0, 1, 0],
    ['sofa', 0, -1, 1, 3],
    ['sofa', 0, 1, 1, 1]
  ])
  assert.ok(members.some(([id]) => id === 'cups'))
})
