import test from 'node:test'
import assert from 'node:assert/strict'
import { spawnSync } from 'node:child_process'
import { mkdtempSync, rmSync } from 'node:fs'
import { tmpdir } from 'node:os'
import { join } from 'node:path'
import { fileURLToPath } from 'node:url'

test('Driving preserves click routes, momentum, burnouts, drifting and sustained donuts', t => {
  const dir = mkdtempSync(join(tmpdir(), 'snaz-street-drive-'))
  t.after(() => rmSync(dir, { recursive: true, force: true }))
  const binary = join(dir, process.platform === 'win32' ? 'drive.exe' : 'drive')
  const source = fileURLToPath(new URL('street_drive.cpp', import.meta.url))
  const build = spawnSync('c++', ['-std=c++17', '-pipe', '-O2', source, '-o', binary], { encoding: 'utf8' })
  if (build.error?.code === 'ENOENT') return t.skip('Requires a C++17 compiler')
  assert.equal(build.status, 0, build.stderr || build.error?.message)
  const run = spawnSync(binary, [], { encoding: 'utf8' })
  assert.equal(run.status, 0, run.stderr || run.error?.message)
})
