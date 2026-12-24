import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync, readdirSync } from 'node:fs'
import { blocks } from '../src/blocks.js'
import { kits } from '../src/kits.js'
import { captions } from '../src/captions.js'
import { marquee } from '../src/marquee.js'
import { mammal } from '../src/pets.js'
import { snazzica } from '../src/snazzica.js'
import { form } from '../src/forms.js'
import { date, dialogue } from '../src/story.js'
import { createWorld } from '../src/world.js'

// Read the deliverable directly. Rebuilding here would hide stale packaged data.
const content = new URL('../Content/', import.meta.url)
const city = JSON.parse(readFileSync(new URL('Data/City.json', content), 'utf8'))
const world = createWorld()
const places = new Map(city.places.map(p => [p.id, p]))
const venues = ['irving', 'townhall', 'bowery', 'lpr', 'terminal5', 'carnegie']
const friends = { bowery: 'rave', magic: 'abra', jim: 'beetel', shed: 'basq', picnic: 'boaty', firehouse: 'doc' }

function point(pos, label) {
  assert.ok(Array.isArray(pos) && pos.length === 3 && pos.every(Number.isFinite), label)
}

// Source metres are Y up. The native loader takes centimetres, X north, Z up.
const round = value => Math.round(value * 10000) / 10000 + 0 // Normalize JSON's signed zero.
const cm = ({x, y = 0, z}) => [-100*z, 100*x, 100*y].map(round)

test('Snazzikopia ships the authored destinations, race, golf and builder catalog', () => {
  assert.equal(city.schema, 1)
  const metadata = ({id, name, description, act = ''}) => ({id, name, description, act})
  assert.equal(city.places.length, 21)
  assert.deepEqual(city.places.map(metadata), world.places.map(metadata))
  assert.deepEqual(city.places.map(p => p.pos), world.places.map(cm))
  assert.equal(places.size, city.places.length)
  for (const p of city.places) {
    assert.match(p.id, /^[a-z][a-z0-9]*$/)
    assert.match(p.name, /\S/, p.id)
    assert.match(p.description, /\S/, p.id)
    point(p.pos, p.id)
  }
  assert.equal(city.race.length, 19)
  assert.deepEqual(city.race.map(g => g.pos), world.marathon.map(cm))
  for (const [i, gate] of city.race.entries()) {
    assert.equal(gate.id, 'gate' + i)
    assert.match(gate.name, /\S/, gate.id)
    point(gate.pos, gate.id)
  }
  assert.deepEqual(city.race[0].pos, places.get('marathon').pos)
  assert.deepEqual(city.race.at(-1).pos, places.get('park').pos)
  assert.deepEqual(city.golf, cm(world.golf))
  const catalog = ({id, name, category, color, solid}) => ({id, name, category, color, solid})
  assert.equal(city.blocks.length, 78)
  assert.deepEqual(city.blocks.map(catalog), blocks.map(catalog))
  for (const [i, b] of city.blocks.entries()) {
    assert.equal(b.height, blocks[i].height * 100, b.id)
    assert.equal(b.parts.length, blocks[i].parts.length, b.id)
  }
})

test('The six kits preserve their recipes, preview cells and unique inventory keys', () => {
  assert.equal(city.kits.length, 6)
  const ids = new Set(city.blocks.map(b => b.id))
  assert.equal(new Set([...ids, ...city.kits.map(k => k.id)]).size, 84)
  assert.deepEqual(city.kits.map(({id, name, members}) => ({id, name, members})), kits)
  for (const kit of city.kits) {
    assert.equal(kit.parts.length, kit.members.length, kit.id)
    for (const [id] of kit.members) assert.ok(ids.has(id), kit.id + ' references ' + id)
  }
})

test('Native mesh batches include the scenery, lettering and valid part rows', () => {
  const scenery = world.boxes.length + world.signs.reduce((n, sign) => n + marquee(sign).length, 0)
  assert.equal(city.regions.reduce((n, r) => n + r.parts.length, 0), scenery, 'Rebake City.json after changing scenery')
  assert.equal(city.signs.length, world.signs.length)
  assert.equal(city.lights.length, world.lights.length)
  assert.deepEqual(city.solids, world.boxes.filter(b => b.solid)
    .map(b => [...cm(b), ...[b.d, b.w, b.h].map(n => round(100*n))]))
  const joints = city.rigs.flatMap(r => r.joints)
  for (const {id, group, parts} of [...city.regions, ...city.blocks, ...city.kits, ...joints]) {
    assert.ok(parts.length, id || group || 'Empty static mesh')
    for (const p of parts) {
      const valid = (p.length === 8 || p.length === 10 || (p.length===11 && [1,2,3,4,5].includes(p[10]))) && p.slice(0, 6).every(Number.isFinite) &&
        p.slice(3, 6).every(n => n > 0) && /^#[a-f\d]{6}$/i.test(p[6]) &&
        typeof p[7] === 'boolean' && p.slice(8).every(Number.isFinite)
      if (!valid) assert.fail('Invalid native part: ' + JSON.stringify(p))
    }
  }
})

test('The midway keeps its 61 stamp keys, moving groups, seats and shuttle paths', () => {
  const groups = new Map()
  const moving = new Set(city.regions.map(r => r.group).filter(Boolean))
  for (const g of city.groups) {
    assert.ok(!groups.has(g.id) && (!g.parent || groups.has(g.parent)), g.id)
    groups.set(g.id, g)
  }
  assert.deepEqual(new Set(groups.keys()), moving)
  assert.equal(city.groups.length, world.groups.length)
  const sections = {ride: 36, game: 15, food: 8, shop: 2}
  assert.equal(city.attractions.length, 61)
  assert.equal(city.attractions.length, world.attractions.length)
  assert.deepEqual(city.attractions.map(a => a.kind),
    Object.entries(sections).flatMap(([kind, n]) => Array(n).fill(kind)))
  for (const [i, a] of city.attractions.entries()) {
    const source = world.attractions[i]
    assert.equal(a.id, 'luna' + i)
    assert.equal(a.name, source.name, a.id)
    assert.deepEqual(a.pos, cm(source), a.name)
    assert.deepEqual(a.seat, cm(source.seat ?? source), a.name)
    assert.equal(a.group, source.group, a.name)
    assert.equal(groups.has(a.group), a.kind === 'ride', a.name)
    assert.deepEqual(a.circuit, (source.circuit ?? []).map(cm), a.name)
    assert.equal(a.circuit.length > 0, groups.get(a.group)?.axis === 'shuttle', a.name)
  }
})

test('The atlas covers every entrance and the entire banked Cyclone circuit', () => {
  assert.deepEqual(city.land, world.land.map(({x, z, w, d}) =>
    [-z-d/2, x-w/2, -z+d/2, x+w/2].map(n => round(100*n))))
  const onLand = ([n, e]) => city.land.some(([s, w, north, east]) => n >= s && n <= north && e >= w && e <= east)
  for (const stop of [...city.places, ...city.attractions, ...city.race]) assert.ok(onLand(stop.pos), stop.id)
  assert.equal(city.cyclone.length, world.cyclone.length)
  assert.ok(city.cyclone.length >= 100) // Minimum enforced by FSnazPark::Start.
  for (const [i, row] of city.cyclone.entries()) {
    const p = world.cyclone[i]
    assert.deepEqual(row, [...cm(p), round(100*p.speed), round(p.bank)], 'Rail sample ' + i)
    assert.ok(onLand(row) && row[3] > 0 && Math.abs(row[4]) <= 30, 'Rail sample ' + i)
  }
})

test('Every destination and alternate conversation has playable speaker and line pairs', () => {
  assert.deepEqual(city.script, dialogue)
  assert.deepEqual(city.captions, captions)
  for (const key of [...places.keys(), 'again', 'waiting', 'finale', 'lotEarly', 'lotAgain', 'coneyEarly', 'golfEarly']) {
    const lines = city.script[key]
    assert.ok(Array.isArray(lines) && lines.length, key)
    for (const line of lines) {
      const fields = line.split('|')
      assert.ok(fields.length === 2 && fields.every(field => field.trim()), key + ' ' + line)
    }
  }
})

test('The date returns home and reveals pets at the controller’s invitation thresholds', () => {
  assert.deepEqual(city.date, date)
  const stops = city.date.map(([stop, task]) => {
    assert.ok(places.has(stop), stop)
    assert.match(task, /\S/, stop)
    return stop
  })
  assert.deepEqual(stops, ['home', 'brandy', 'picnic', 'magic', 'bowery', 'coney',
    'jim', 'shed', 'golf', 'firehouse', 'home', 'lot'])
  assert.match(city.script.finale.at(-1), /Two keys/)
  assert.ok(city.script.lot.some(line => /make a home together/.test(line)))
  for (const [id, stop] of [['fleur', 'home'], ['molly', 'home'], ['ada', 'coney'], ['spook', 'golf']]) {
    const pets = city.rigs.filter(r => r.id === id)
    assert.equal(pets.length, 1, id)
    assert.equal(pets[0].stop, stop, id)
    assert.equal(pets[0].unlock, stops.indexOf(stop), id)
  }
})

test('Ada, Fleur and Molly can lift either forepaw without moving the hind legs', () => {
  // The native axes are X north, Y east, Z up. Negative X points into the
  // muzzle in the bind pose. Each joint must overlap the body and upper leg.
  const pivots = {
    left: [25.9, -14.1, 35], right: [25.9, 14.1, 35],
    frontL: [-15.5, -14.1, 35], frontR: [-15.5, 14.1, 35]
  }
  const insideOval = (point, p) => p[10] === 1 && p[8] === 0 && p[9] === 0 &&
    point.reduce((sum, v, i) => sum + ((v - p[i]) * 2 / p[i+3]) ** 2, 0) < 1
  for (const id of ['ada', 'fleur', 'molly']) {
    const rig = city.rigs.find(r => r.id === id)
    const core = rig.joints.find(j => j.id === 'core')
    const source = mammal(id, rig.stop, 0, 0)
    for (const [name, pivot] of Object.entries(pivots)) {
      const label = id + ' ' + name
      const leg = rig.joints.find(j => j.id === name)
      const authored = source.joints.find(j => j.id === name)
      assert.ok(leg && authored, label)
      assert.deepEqual(leg.pos, pivot, label)
      assert.deepEqual(leg.pos, cm(authored), label)
      assert.ok(core.parts.some(p => insideOval(pivot, p)), label)
      assert.ok(leg.parts.some(p => insideOval(pivot, p)), label)
      assert.equal(leg.parts.length, 7, label + ' upper leg, shin, sock, paw and three toes')
      assert.deepEqual(leg.parts.map(p => p.slice(0, 3)), authored.parts.map(cm), label)
      assert.ok(leg.parts.every(([x, y]) => Math.abs(x-pivot[0]) < 10 && Math.abs(y-pivot[1]) < 5), label)
    }
  }
})

test('The opening assets include separate letter and ticket art, swept hair, paired buns and coffin drops', () => {
  for (const leaf of ['LoveNote.png', 'TwoTickets.png']) {
    const image = readFileSync(new URL('Data/Art/' + leaf, content))
    assert.equal(image.toString('ascii', 1, 4), 'PNG')
    assert.ok(image.readUInt32BE(16) >= 1280)
    if (leaf === 'LoveNote.png') assert.equal(image[25], 6, 'Letter needs an alpha channel')
  }
  const head = id => city.rigs.find(r => r.id === id).joints.find(j => j.id === 'head').parts
  const authored = snazzica().joints.find(j => j.id === 'head').parts
  assert.deepEqual(head('hero').map(p => [p.slice(0,3),p[6],p[10] ?? 0]),
    authored.map(p => [cm(p),p.color,form(p)]))
  const lock = form({shape:'lock'})
  for (const side of [-1,1]) {
    assert.ok(head('hero').some(p => p[10] === lock && p[2] > 184 && p[1]*side > 20))
    assert.ok(head('hero').some(p => p[6] === '#120f1c' && p[1]*side > 25 && p[2] < 130))
  }
  assert.ok(head('ada').some(p => p[10] === lock))
})

test('Ada has one left canine, two little teeth and a rear-spiked pink-trimmed collar', () => {
  const rig = city.rigs.find(r => r.id === 'ada')
  const joint = name => rig.joints.find(j => j.id === name).parts
  const head = joint('head'), body = joint('core')
  const local = mammal('ada', rig.stop, 0, 0)
  for (const {id, parts} of local.joints) {
    assert.deepEqual(joint(id).map(row => row.slice(0, 3)), parts.map(cm), id)
  }
  // Facing -X, her left is +Y. The three sections of a single tall fang
  // overlap in height, beyond the short muzzle and to the left of the incisors.
  const teeth = head.filter(p => p[6]==='#fff2d2')
  assert.ok(teeth.every(([x,y]) => x < -59 && y>0))
  assert.equal(teeth.filter(p => p[10]===3).length, 2)
  const canine = teeth.filter(p => p[10]===1).sort((a,b) => a[2]-b[2])
  assert.equal(canine.length, 3)
  assert.ok(canine.every(p => Math.abs(p[1]-6) < .3))
  for (const [i,p] of canine.entries()) {
    if (i) assert.ok(p[2]-p[5]/2 < canine[i-1][2]+canine[i-1][5]/2)
  }
  const spikes = body.filter(p => p[10]===4)
  assert.equal(spikes.length, 9)
  assert.ok(spikes.every(p => p[0]>-18 && Math.sin(p[8])>0))
  assert.equal(body.filter(p => p[10]===2 && p[6]==='#ff2689').length, 2)
  assert.deepEqual(city.script.coney.slice(1,3).map(line => line.split('|')[0]), ['Snazzica','Ada'])
  assert.match(city.script.finale[2], /Two of Cups/)
})

test('Animated rigs have named pivots, reachable unlocks and the limbs used by SnazCity', () => {
  assert.equal(city.rigs.length, 30)
  const limbs = {
    fleur: ['tail'], molly: ['tail'], ada: ['tail'], spook: ['tongue'],
    guitar: ['armL', 'armR', 'guitar'], drums: ['armL', 'armR', 'kit']
  }
  for (const rig of city.rigs) {
    const {id, stop, unlock, joints} = rig
    assert.ok(places.has(stop) && Number.isFinite(rig.yaw), id)
    point(rig.pos, id)
    assert.ok(Number.isInteger(unlock) && unlock >= 0 && unlock <= city.date.length, id)
    const keys = new Set(joints.map(j => j.id))
    assert.equal(keys.size, joints.length, id)
    const required = limbs[id] ?? ['left', 'right', 'armL', 'armR']
    for (const name of ['core', 'head', ...required]) assert.ok(keys.has(name), id + ' ' + name)
    for (const j of joints) {
      point(j.pos, id + ' ' + j.id)
      assert.ok(j.parts.length, id + ' ' + j.id)
    }
  }
  for (const [stop, id] of Object.entries({home: 'hero', sideshow: 'obsidian', ...friends})) {
    const rigs = city.rigs.filter(r => r.id === id)
    assert.equal(rigs.length, 1, id)
    assert.equal(rigs[0].stop, stop, id)
    assert.equal(rigs[0].unlock, 0, id)
  }
})

test('All six shows have a bill, stage musicians and both tracks', () => {
  assert.deepEqual(city.places.filter(p => p.act).map(p => p.id).sort(), [...venues].sort())
  for (const id of venues) {
    assert.match(places.get(id).act, /\S/, id)
    const band = city.rigs.filter(r => r.stop === id && ['guitar', 'drums'].includes(r.id))
    assert.deepEqual(band.map(r => r.id).sort(), ['drums', 'guitar', 'guitar'], id)
    assert.ok(band.every(r => r.unlock === 0), id)
    assert.ok(city.audio.includes('music_' + id) && city.audio.includes('music_' + id + '_b'), id)
  }
})

test('Every WAV maps to one native audio key and all required cues are present', () => {
  const waves = dir => readdirSync(new URL(dir, content), {withFileTypes: true})
    .filter(f => f.isFile() && /\.wav$/i.test(f.name)).map(f => f.name)
  const voices = waves('Voice/')
  assert.deepEqual(voices.sort(), Object.keys(friends).map(id => id + '.wav').sort())
  const files = [...voices.map(name => 'voice_' + name), ...waves('Audio/')]
  assert.equal(files.length, 48)
  assert.deepEqual(city.audio.map(key => key + '.wav').sort(), files.sort())
  assert.equal(new Set(city.audio.map(key => key.toLowerCase())).size, city.audio.length)
  for (const id of ['cat', 'dog', 'snake', 'cheer', 'gate', 'putt', 'jump', 'step', 'place', 'erase', 'select',
    'coast', 'lift', 'curtain', 'rev', 'skid', 'busdoor', 'siren']) {
    assert.ok(city.audio.includes(id), id)
  }
  for (const cue of ['city', 'date', 'coney', 'golf', 'marathon', 'finale']) {
    for (const side of ['', '_b']) assert.ok(city.audio.includes('music_' + cue + side), cue + side)
  }
})
