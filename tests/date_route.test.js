import test from 'node:test'
import assert from 'node:assert/strict'
import { spawnSync } from 'node:child_process'
import { mkdtempSync, readFileSync, rmSync } from 'node:fs'
import { tmpdir } from 'node:os'
import { join } from 'node:path'
import { fileURLToPath } from 'node:url'

test('Click-to-walk connects the date in order, including both return crossings', t => {
  const city = JSON.parse(readFileSync(new URL('../Content/Data/City.json', import.meta.url)))
  const stops = new Map(city.places.map(p => [p.id, p.pos]))
  // Local clicks at bridge approaches keep long walks within the pawn's
  // bounded search. Coordinates are native centimetres, north then east.
  const via = {
    'picnic-magic': [stops.get('home').slice(0, 2)],
    'bowery-coney': [[-2100,1700], [-3500,1700]],
    'coney-jim': [[-3500,1700], [-2100,1700]],
    'shed-golf': [[-2100,-2300], [-3500,-2300]],
    'golf-firehouse': [[-3500,-2300], [-2100,-2300]]
  }
  const clicks = []
  let previous
  for (const [id] of city.date) {
    const [north, east] = stops.get(id)
    for (const point of via[previous + '-' + id] ?? []) clicks.push([id, ...point])
    clicks.push([id, north, east])
    previous = id
  }

  const dir = mkdtempSync(join(tmpdir(), 'snaz-date-'))
  t.after(() => rmSync(dir, {recursive:true, force:true}))
  const binary = join(dir, 'walk' + (process.platform === 'win32' ? '.exe' : ''))
  const source = fileURLToPath(new URL('date_route.cpp', import.meta.url))
  const build = spawnSync('c++', ['-std=c++17', '-pipe', '-O2', source, '-o', binary], {encoding:'utf8'})
  if (build.error?.code === 'ENOENT') return t.skip('Requires a C++17 compiler')
  assert.equal(build.status, 0, build.error?.message ?? build.stderr)
  const rows = [[city.land.length, city.solids.length, clicks.length], ...city.land, ...city.solids, ...clicks]
  const input = rows.map(row => row.join(' ')).join('\n') + '\n'
  const result = spawnSync(binary, {input, encoding:'utf8'})
  assert.equal(result.status, 0, result.stderr || result.error?.message)
})
