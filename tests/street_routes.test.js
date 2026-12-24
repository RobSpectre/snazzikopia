import test from 'node:test'
import assert from 'node:assert/strict'
import {spawnSync} from 'node:child_process'
import {mkdtempSync,readFileSync,rmSync} from 'node:fs'
import {tmpdir} from 'node:os'
import {join} from 'node:path'
import {fileURLToPath} from 'node:url'

test('M14 routes, traffic and parking clear the city, shops and pedestrian paths', t => {
  const {land, solids, places} = JSON.parse(readFileSync(new URL('../Content/Data/City.json', import.meta.url)))
  const arrivals = places.map(p => p.pos.slice(0, 2))
  // The pole is solid. Its overhanging signal housing also reaches the M14 windows.
  const street = readFileSync(new URL('../src/world/street.js', import.meta.url), 'utf8')
  const [, x, z] = street.match(/corner\(([\d.]+),(-[\d.]+),'E 15 ST'\)/)
  solids.push([-z*100,(x-.42)*100,216,50,52,132])
  // These three counters are spawned at runtime, after the city data loads.
  const shops = readFileSync(new URL('../Source/Snazzikopia/SnazShopStations.h', import.meta.url), 'utf8')
  const counters = [...shops.matchAll(/return FVector\((-?\d+),\s*(-?\d+),\s*0\)/g)]
  assert.equal(counters.length, 3)
  for (const [, north, east] of counters) {
    solids.push([+north, +east, 180, 140, 280, 360])
    arrivals.push([+north - 165, +east])
  }
  const dir = mkdtempSync(join(tmpdir(), 'snaz-street-'))
  t.after(() => rmSync(dir, {recursive:true, force:true}))
  const file = fileURLToPath(new URL('street_routes.cpp', import.meta.url))
  const binary = join(dir, 'routes' + (process.platform === 'win32' ? '.exe' : ''))
  const build = spawnSync('c++', ['-std=c++17','-pipe','-O2',file,'-o',binary], {encoding:'utf8'})
  if (build.error?.code === 'ENOENT') return t.skip('Requires a C++17 compiler')
  assert.equal(build.status, 0, build.error?.message ?? build.stderr)
  const rows = [[land.length, solids.length, arrivals.length], ...land, ...solids, ...arrivals]
  const input = rows.map(r => r.join(' ')).join('\n') + '\n'
  const result = spawnSync(binary, [], {encoding:'utf8', input})
  assert.equal(result.status, 0, result.stderr || result.error?.message)
})
