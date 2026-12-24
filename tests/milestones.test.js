import test from 'node:test'
import assert from 'node:assert/strict'
import { date, dialogue, friends } from '../src/story.js'
import { createWorld } from '../src/world.js'

const visits = date.map(([id]) => id)
const stops = visits.filter(id => id !== 'home')

test('All twelve saved date steps keep their conversations and ten stops', () => {
  assert.deepEqual(stops, [
    'brandy', 'picnic', 'magic', 'bowery', 'coney', 'jim',
    'shed', 'golf', 'firehouse', 'lot'
  ])
  assert.deepEqual(visits, ['home', ...stops.slice(0, 9), 'home', 'lot'])
  for (const [id, task] of date) {
    assert.ok(task.trim() && dialogue[id]?.length, id)
  }
  for (const id of friends) assert.ok(stops.includes(id), id)
  assert.match(dialogue.home.join(' '), /Ten stops.*Brandy Library.*gold star/)
  assert.match(dialogue.finale.join(' '), /Two keys.*East Village/)
  assert.doesNotMatch(dialogue.lotEarly.join(' '), /Rob|home together/i)
  assert.match(dialogue.lot.join(' '), /home together/)
})

test('The date, one shared paw pin and ten detours cover every destination once', () => {
  const { places } = createWorld()
  const ids = places.map(p => p.id)
  const detours = ids.filter(id => !visits.includes(id))
  assert.equal(detours.length, 10)
  const rows = [...visits.slice(1), ...detours]
  assert.equal(new Set(rows).size, rows.length)
  assert.deepEqual(rows.sort(), ids.sort())
})
