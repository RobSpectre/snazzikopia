import test from 'node:test'
import assert from 'node:assert/strict'
import { createHash } from 'node:crypto'
import { readFileSync } from 'node:fs'
import { dialogue } from '../src/story.js'
import { captions } from '../src/captions.js'
import { evening } from '../src/evening.js'
import { blocks } from '../src/blocks.js'
import { keepsakes, keepsakeRigs } from '../src/blocks/keepsakes.js'
import { sculptCast } from '../src/sculpt/index.js'
import { createWorld } from '../src/world.js'
import { marquee } from '../src/marquee.js'
import { bounds, placed } from '../src/props.js'
import { company } from '../src/cast.js'
import { walkers } from '../src/people.js'

const sum = value => createHash('sha256')
  .update(typeof value === 'string' || Buffer.isBuffer(value) ? value : JSON.stringify(value))
  .digest('hex')

// These are real memories. The sums hold every word, and where it stands in
// its scene. If one of these fails, put the words back. Never edit the sum.
test('Every line of Rob’s, every caption and the letter are as he left them', () => {
  const his = Object.entries(dialogue).flatMap(([scene, lines]) =>
    lines.map((line, at) => [scene, at, line]).filter(([, , line]) => line.startsWith('Rob|')))
  assert.equal(his.length, 21)
  assert.equal(sum(his), 'a8a2497d7c27043fe932794a33947d8e9cd7f186948f2dd16c408da1bacd7c47')
  assert.equal(sum(captions), 'a2ce7f3c7b247d17965755ee6db5e7d2c864fec3ed45401635d851cfb653bc2e')
  const title = readFileSync(new URL('../Source/Snazzikopia/SnazTitle.inl', import.meta.url), 'utf8')
  const letter = [...title.matchAll(/Print\(TEXT\("([^"]+)"\),Sign,2[678],Left/g)].map(m => m[1])
  assert.deepEqual(letter, ['Jess,', 'My favorite place in New York', 'is right next to you.', 'Love, Rob'])
  assert.equal(sum(readFileSync(new URL('../Content/Data/Art/LoveNote.png', import.meta.url))), 'f3c580ca79a5c44baa177183bd444aad733e3b84c21008af9130720a32881c5d')
  // What each scene said before the game added a word of its own. The hosts
  // may say more afterwards, but never after Rob and never in his name.
  const long = {home:5, brandy:6, picnic:6, magic:5, bowery:5, coney:7, jim:5, shed:6, golf:5, firehouse:6, finale:9, lot:8,
    lotEarly:1, lotAgain:1, waiting:2, again:2, golfEarly:1, coneyEarly:1, cyclone:3, sideshow:4, luna:3, marathon:2, park:2,
    irving:2, townhall:2, lpr:2, terminal5:2, carnegie:3}
  assert.deepEqual(Object.keys(dialogue).slice(0, Object.keys(long).length), Object.keys(long))
  const before = Object.fromEntries(Object.entries(long).map(([scene, lines]) => [scene, dialogue[scene].slice(0, lines)]))
  assert.equal(sum(before), '91088825a729a51e3d6d2f2355e55c23210d5bbad2362d0dc185cafe59fd28c0')
  for (const [scene, lines] of Object.entries(dialogue))
    if (lines.length > long[scene]) assert.doesNotMatch(lines[long[scene]-1], /^Rob\|/, scene + ' ends on Rob')
})

const list = value => [value].flat(Infinity)
// Everything anybody can say, and which of it floats over a pet's head.
const cards = list([Object.values(evening.places), Object.values(evening.events), evening.idle, evening.finished,
  evening.caper.opening, evening.caper.first, evening.caper.hook.lines, evening.caper.spots.map(s => s.lines), evening.list.map(l => l.lines),
  evening.favours.map(f => f.found ?? []), evening.notes, evening.sights.map(s => s.lines)])
const spoken = list([Object.values(evening.scenes), Object.values(evening.replies).flatMap(r => [r.ask, r.hear]),
  Object.values(evening.encores).flatMap(e => [e.ask ?? [], e.hear ?? []])])

test('New lines belong to the pets and the hosts, and fit their paper', () => {
  const pets = ['Fleur', 'Molly', 'Ada', 'Spookerton']
  const hosts = new Set(Object.values(dialogue).flat().map(l => l.split('|')[0]))
  assert.ok(cards.length > 50 && spoken.length > 40)
  for (const line of [...cards, ...spoken]) {
    assert.equal(line.split('|').length, 2, line)
    const [who, text] = line.split('|')
    assert.ok(text.trim() === text && text.length > 2, line)
    assert.doesNotMatch(who, /Rob|Obsidian|Ricky|Vanessa/)
    assert.doesNotMatch(text, /\bRob\b|Obsidian|Ricky|Vanessa|Jess/)
    assert.doesNotMatch(text, /['"]/, 'Curly quotes only: ' + line)
    if (who !== 'Ada') assert.ok(!text.includes('!'), 'Only Ada exclaims: ' + line)
  }
  for (const line of cards) {
    const [who, text] = line.split('|')
    assert.ok(pets.includes(who), line)
    assert.ok(text.length <= 90, text.length + ' letters: ' + line)
  }
  for (const line of spoken) {
    const [who, text] = line.split('|')
    assert.ok(text.length < 150, line)
    assert.ok(hosts.has(who), 'Nobody on the date is called ' + who)
    if (who === 'Snazzica') assert.ok(evening.scenes.confession.includes(line), line)
  }
  assert.equal(new Set(cards).size, cards.length)
})

test('Every neighbour has three things to say, and six of them a favour to ask', () => {
  const looks = walkers()
  assert.deepEqual(Object.keys(evening.neighbours), looks.map(w => w.id))
  const said = looks.flatMap(({id, line}) => [line, ...evening.neighbours[id]])
    .concat(evening.favours.flatMap(f => [f.ask, f.thanks]))
  assert.ok(Object.values(evening.neighbours).every(more => more.length >= 2 && more.length <= 20))
  assert.equal(new Set(said).size, said.length)
  for (const line of Object.values(evening.neighbours).flat().concat(evening.favours.flatMap(f => [f.ask, f.thanks]))) {
    assert.ok(line.length <= 90 && line.trim() === line, line.length + ' letters: ' + line)
    assert.doesNotMatch(line, /['"|!]|\bRob\b|Obsidian|Ricky|Vanessa|Jess/, line)
  }
  // The journal keeps two bits each in this order, and the shelf follows it.
  assert.deepEqual(evening.favours.map(f => f.who), 'dot bea slice zuzu ellis carmen'.split(' '))
  assert.deepEqual(evening.favours.map(f => f.gift), evening.keepsakes.slice(1).map(k => k.id))
  const ids = new Set(blocks.map(b => b.id)), stops = new Set(createWorld().places.map(p => p.id))
  for (const {who, look, at, stop, piece, still, found, errand} of evening.favours) {
    // Exactly one way to do each, and it must be a way that exists.
    assert.equal([at, stop, piece, still].filter(Boolean).length, 1, who)
    assert.equal(!!look, !!at, who)
    assert.ok(!stop || stops.has(stop), who)
    assert.ok(!piece || ids.has(piece), who)
    assert.ok(!still || still <= 5, who)
    assert.ok(still || found.length, who)
    assert.ok(errand.length <= 30 && !/[.!]$/.test(errand), errand)
  }
})

test('Ten notes come to the gate, and Molly reads every one of them', () => {
  assert.equal(evening.notes.length, 10)
  for (const line of evening.notes) assert.match(line, /^Molly\|[^‘]+‘[^’]+.*’$/)
  // Rob has the last word at the lot. Nothing may be added to that scene.
  assert.match(dialogue.lotAgain.at(-1), /^Rob\|/)
})

test('Questions leave the tender endings and Rob’s last words alone', () => {
  for (const [stop, {ask, say, hear}] of Object.entries(evening.replies)) {
    assert.ok(!['home', 'brandy', 'magic', 'picnic'].includes(stop), stop)
    assert.ok(dialogue[stop], stop)
    assert.doesNotMatch(dialogue[stop].at(-1), /^Rob\|/, stop + ' ends on Rob, so nothing may follow it')
    assert.equal(ask.split('|')[0], hear[0].split('|')[0])
    assert.equal(say.length, 2)
    assert.equal(hear.length, 2)
    for (const words of say) assert.ok(words.length <= 32 && !words.includes('|'), words)
  }
  const {say, ...again} = evening.encores
  for (const words of [...say, ...again.home.say]) assert.ok(words.length <= 32, words)
  for (const [stop, {ask}] of Object.entries(again)) {
    assert.ok(stop === 'home' || dialogue[stop], stop)
    assert.ok(ask.includes('|'), stop)
  }
})

test('Eight wishes keep their places in the journal, and each has a remark of its own', () => {
  // SnazHouseRules.h counts the bits in this order.
  const order = 'sill_fleur sill_molly dish cave hearth couch record present'.split(' ')
  assert.deepEqual(evening.wishes.map(w => w.id), order)
  assert.match(source('SnazHouseRules.h'), /enum EWish \{ FleurSill, MollySill, FullDish, Cave, Hearth, Couch, Record, Present, Wishes \}/)
  for (const {id, who, item, want} of evening.wishes) {
    assert.equal(evening.events[id].length, 1, id)
    assert.equal(evening.events[id][0].split('|')[0], who, id)
    assert.ok(want.startsWith(who + ' would like ') && want.endsWith('.') && want.length <= 40, want)
    assert.ok(item.length <= 27 && !item.endsWith('.') || item.endsWith('size.'), item)
  }
  // Every one of them can be had from the shelf.
  const ids = new Set(blocks.map(b => b.id)), uses = new Set(blocks.map(b => b.use))
  for (const id of ['sill_fleur', 'sill_molly', 'hide', 'bowl', 'couch', 'fireplace', 'gift']) assert.ok(ids.has(id), id)
  for (const use of ['dish', 'fire', 'record', 'gift', 'sit']) assert.ok(uses.has(use), use)
})

test('The case file has four suspects, ten names and a hint for every promise', () => {
  const {suspects, later, filed} = evening.casefile
  assert.deepEqual(suspects.map(s => s.who), ['Fleur', 'Molly', 'Ada', 'Spookerton'])
  // Only the two who own up in the confession are marked as if they had.
  const guilty = suspects.filter(s => s.stamp === 'CONFESSED').map(s => s.who)
  assert.deepEqual(guilty, ['Fleur', 'Ada'])
  for (const who of guilty) assert.ok(evening.scenes.confession.some(l => l.startsWith(who + '|')))
  for (const {says, trace} of suspects) assert.ok(says.length <= 48 && (trace||'').length <= 52, says)
  // Ada and Spookerton are surprises. Until then the page has no name for them.
  assert.deepEqual(suspects.filter(s => s.trace).map(s => s.who+' '+s.stop), ['Ada coney', 'Spookerton golf'])
  for (const {trace} of suspects) if (trace) assert.doesNotMatch(trace, /Ada|dog|Spook|snake|throne|[!'"]/i)
  for (const s of [...evening.caper.spots, evening.caper.hook]) assert.ok(s.name.length <= 14, s.name)
  for (const f of evening.favours) assert.ok(f.hint.length <= 42 && f.hint.endsWith('.'), f.hint)
  // Nothing on this page may give away where the evening ends.
  for (const text of [later, filed, ...suspects.map(s => s.says), ...evening.favours.map(f => f.hint)])
    assert.doesNotMatch(text, /[!'"]|\bRob\b|Jess|East Village|\blot\b|key/i, text)
})

test('Remarks about a piece are about a piece she can have, and sights are on dry land', () => {
  const ids = new Set(blocks.map(b => b.id))
  for (const id of Object.keys(evening.events).filter(id => id.startsWith('put_'))) assert.ok(ids.has(id.slice(4)), id)
  const world = createWorld()
  assert.equal(new Set(evening.sights.map(s => s.id)).size, evening.sights.length)
  for (const {id, at: [x, z], reach} of evening.sights) {
    assert.ok(world.land.some(r => Math.abs(x-r.x) <= r.w/2 && Math.abs(z-r.z) <= r.d/2), id + ' is in the water')
    assert.ok(reach > 4 && reach < 20, id)
  }
})

test('Keepsakes, the list and the ornaments keep the places the journal gave them', () => {
  assert.deepEqual(evening.keepsakes.map(k => k.id), 'pawtree longhat gerald latepie sled easel register'.split(' '))
  assert.deepEqual(keepsakes.map(b => b.id), evening.keepsakes.map(k => k.id))
  assert.ok(keepsakes.every(b => b.keepsake && b.category === 'Keepsakes' && b.parts.length <= 25))
  assert.deepEqual(blocks.filter(b => b.keepsake).map(b => b.id), keepsakes.map(b => b.id))
  assert.deepEqual(evening.list.map(l => l.id), 'windows sofa hearth bed light tree'.split(' '))
  assert.deepEqual(evening.caper.spots.map(s => s.stop), 'brandy picnic magic bowery coney jim shed golf firehouse'.split(' '))
  const ids = new Set(blocks.map(b => b.id))
  for (const need of evening.list) assert.ok(need.any.some(id => ids.has(id)), 'Nothing on the shelf counts as ' + need.item)
})

test('Every keepsake is one light sculpt that stays in its cell', async () => {
  const rigs = keepsakeRigs(), made = await sculptCast(rigs)
  assert.deepEqual(rigs.map(r => r.id), keepsakes.map(b => b.mesh))
  rigs.forEach((rig, i) => {
    const [{pos, idx}] = made[i].joints[0].lods
    assert.ok(idx.length/3 <= (rig.id.endsWith('pawtree') ? 3100 : 2400), rig.id + ' has ' + idx.length/3 + ' triangles')
    // Unreal centimetres about the cell: north, east, up.
    for (let v = 0; v < pos.length; v += 3) {
      assert.ok(Math.abs(pos[v]) <= 50.6 && Math.abs(pos[v+1]) <= 50.6, rig.id + ' leans out of its cell')
      assert.ok(pos[v+2] >= -.6 && pos[v+2] <= 100.6, rig.id + ' is too tall')
    }
  })
})

const source = name => readFileSync(new URL('../Source/Snazzikopia/' + name, import.meta.url), 'utf8')
const numbers = text => text.match(/-?\d*\.?\d+/g).map(Number)
const table = (text, name) => text.split(name + '[] = {')[1].split('};')[0]
function along(x, z, [a, b], [c, d]) {
  const u = c-a, v = d-b, t = Math.max(0, Math.min(1, ((x-a)*u + (z-b)*v) / ((u*u + v*v) || 1)))
  return Math.hypot(x-a-u*t, z-b-v*t)
}
test('Every ornament and errand waits in the open, beside its stop and out of everybody’s way', () => {
  const world = createWorld(), map = source('SnazStreetMap.h')
  const walks = [...source('SnazStreetPeopleRoutes.h').matchAll(/\{\{([^}]+)\}, \{([^}]+)\}, \{([^}]+)\}, \d+, \d+/g)].map(m => m.slice(1, 4).map(numbers))
  const lanes = [...table(map, 'Lanes').matchAll(/\{\{([^}]+)\},\{([^}]+)\},([\d.]+)\}/g)].map(m => [numbers(m[1]), numbers(m[2]), +m[3]])
  const stalls = [...table(map, 'Parking').matchAll(/\{\{([^}]+)\},/g)].map(m => numbers(m[1]))
  const poles = [...table(map, 'Stops').matchAll(/\{\{[^}]+\},\{([^}]+)\}\}/g)].map(m => numbers(m[1]))
  assert.ok(walks.length > 5 && lanes.length > 5 && stalls.length > 5 && poles.length > 3, 'The street tables have moved')
  const crew = company(world).crew
  const drawn = world.boxes.concat(world.signs.flatMap(s => marquee(s)), world.props.flatMap(placed).map(bounds)).filter(p => !p.sky)
  const tall = p => (Math.abs(Math.sin(p.rz || 0))*p.w + Math.abs(Math.cos(p.rz || 0))*p.h)/2
  const away = (p, x, z) => {
    const c = Math.cos(p.ry || 0), s = Math.sin(p.ry || 0), dx = x-p.x, dz = z-p.z
    const wide = Math.abs(Math.cos(p.rz || 0))*p.w + Math.abs(Math.sin(p.rz || 0))*p.h
    return Math.hypot(Math.max(0, Math.abs(dx*c - dz*s) - wide/2), Math.max(0, Math.abs(dx*s + dz*c) - p.d/2))
  }
  // Things she could walk into: standing on the ground and under head height.
  const props = drawn.filter(p => p.y+tall(p) > .06 && p.y-tall(p) < 1.5)
  const errands = evening.favours.filter(f => f.at).map(({who, at}) => ({at, stop: {dot: 'townhall', bea: 'carnegie', carmen: 'home'}[who]}))
  assert.equal(errands.length, 3)
  for (const {at: [x, z]} of errands)
    assert.ok(evening.caper.spots.every(({at: [u, v]}) => Math.hypot(u-x, v-z) > 3), 'An errand on top of an ornament')
  for (const {stop, at: [x, z]} of evening.caper.spots.concat(errands)) {
    const home = world.places.find(p => p.id === stop), far = Math.hypot(x-home.x, z-home.z)
    assert.ok(far > 3.1 && far < 6.5, stop + ' is ' + far.toFixed(1) + ' m from its stop')
    for (let a = 0; a < 8; ++a) {
      const [u, v] = [x + .55*Math.cos(a*Math.PI/4), z + .55*Math.sin(a*Math.PI/4)]
      assert.ok(world.land.some(r => Math.abs(u-r.x) <= r.w/2 && Math.abs(v-r.z) <= r.d/2), stop + ' hangs over the water')
    }
    const near = Math.min(...props.map(p => away(p, x, z)))
    assert.ok(near >= .55, stop + ' is ' + near.toFixed(2) + ' m from something')
    assert.ok(world.places.every(p => Math.hypot(p.x-x, p.z-z) > 3.1), stop + ' would open a conversation')
    assert.ok(lanes.every(([a, b, half]) => along(x, z, a, b) - half > 1.25), stop + ' is in the road')
    assert.ok(stalls.every(([a, b]) => Math.hypot(a-x, b-z) > 2.5), stop + ' is under a parked car')
    assert.ok(poles.every(([a, b]) => Math.hypot(a-x, b-z) > 1.5), stop + ' is at a bus stop')
    assert.ok(walks.every(([a, b, c]) => along(x, z, a, b) > .7 && along(x, z, b, c) > .7), stop + ' is in a neighbour’s way')
    assert.ok(crew.every(c => Math.hypot(c.x-x, c.z-z) > 1), stop + ' is on somebody’s toes')
    // The lot, and the way in from the west.
    const lot = world.places.find(p => p.id === 'lot')
    assert.ok(Math.hypot(x-lot.x, z-lot.z) > 14, stop + ' is on the lot')
  }
  // The hook is on the tree itself, so only the way to it has to be clear.
  const [x, z] = evening.caper.hook.at
  assert.ok(world.places.every(p => p.id === 'home' || Math.hypot(p.x-x, p.z-z) > 3.1))
  assert.ok(lanes.every(([a, b, half]) => along(x, z, a, b) - half > 1))
})
