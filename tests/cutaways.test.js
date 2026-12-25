import test from 'node:test'
import assert from 'node:assert/strict'
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs'
import { spawnSync } from 'node:child_process'
import { tmpdir } from 'node:os'
import { join } from 'node:path'
import { fileURLToPath } from 'node:url'
import { hosts } from '../src/world/hosts.js'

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
  // The rim has no parts of its own in the cutaway. It is asked as a whole, or
  // it hides her every time she comes off the Brooklyn Bridge.
  const code = readFileSync(new URL('../Source/Snazzikopia/SnazCutaway.cpp', import.meta.url),'utf8')
  assert.match(code,/if \(A\.First\[I\]==A\.First\[I\+1\]\) S\.bCut=Hides\(S\.Bounds,/)
  assert.match(code,/A\.Leans\.Add\(\{J,I\}\); A\.Leans\.Add\(\{I,J\}\);/)
})

test('Nothing hangs in the air while the wall behind it is cut away', () => {
  // The split in ASnazCity::LoadCity. Curbs and wide floors stay on the
  // street, everything else in a tall tile leaves with it.
  const source = readFileSync(new URL('../Source/Snazzikopia/SnazCity.cpp', import.meta.url),'utf8')
  const [knee,curb,floor] = ['Knee','Curb','Floor'].map(k => Number(source.match(new RegExp(`\\b${k}=([\\d.]+)[,;]`))[1]))
  const box = ([x,y,z,d,w,h,,,yaw=0,roll=0]) => {
    const [cy,sy,cr,sr] = [Math.cos(yaw),Math.sin(yaw),Math.cos(roll),Math.sin(roll)].map(Math.abs)
    // Half axes turned about the depth axis, then about the vertical.
    const across = w*cr+h*sr, half = [(d*cy+across*sy)/2,(d*sy+across*cy)/2,(w*sr+h*cr)/2]
    return {min:[x,y,z].map((v,i) => v-half[i]), max:[x,y,z].map((v,i) => v+half[i])}
  }
  const left = []
  let gone = 0
  for (const r of regions) {
    if (r.group || r.cutaway || r.sky || r.whole) continue
    const parts = r.parts.map(box), tall = parts.some(b => b.max[2]>knee)
    for (const b of parts) {
      const wide = Math.min(b.max[0]-b.min[0],b.max[1]-b.min[1])>=floor
      if (!tall || (!r.marquee && (b.max[2]<=curb || (b.max[2]<=knee && wide)))) left.push({...b,tall})
      else gone++
    }
  }
  assert.ok(left.some(b => b.tall && b.max[2]>curb),'a raised floor stays')
  assert.ok(gone>30000)
  const touches = (a,b) => [0,1,2].every(i => a.min[i]<=b.max[i]+2 && b.min[i]<=a.max[i]+2)
  let standing = left.filter(b => b.min[2]<=curb)
  const floors = left.filter(b => b.tall && b.min[2]>curb)
  for (let next=standing; next.length;) {
    next = floors.filter(b => !standing.includes(b) && next.some(a => touches(a,b)))
    standing = standing.concat(next)
  }
  assert.deepEqual(floors.filter(b => !standing.includes(b)),[])
})

test('Windows, trim and roofs belong to the wall that carries them', () => {
  const box = (x,y,z,w,h,d,more={}) => ({x,y,z,w,h,d,ry:0,...more})
  const tower = box(3,6,3,14,12,14), setback = box(3,14,3,8,4,8)
  const pane = box(9.5,5,10.05,1.2,1.8,.1), high = box(6,14,7.05,1.2,1.8,.1), roof = box(3,12.2,3,14.4,.4,14.4)
  const lamp = box(14,2,3,.3,4,.3), curb = box(3,.1,10.4,14,.2,.4), wheel = box(9.5,5,10.05,1,1,.1,{group:'wheel'})
  const root = hosts([pane,setback,lamp,roof,tower,high,curb,wheel])
  for (const p of [pane,setback,high,roof]) assert.equal(root.get(p),tower)
  for (const p of [lamp,curb,wheel]) assert.equal(root.has(p),false)
})

test('A shop with rooms cut into it still is one wall', () => {
  const box = (x,y,z,w,h,d,more={}) => ({x,y,z,w,h,d,ry:0,...more})
  const hull = box(0,3,0,8,6,4,{solid:true,hidden:true,shell:true}), crate = box(2,.5,8,1,1,1,{solid:true,hidden:true})
  const back = box(0,3,-.5,8,6,3), lintel = box(0,4.4,1.5,8,3.2,1), floor = box(2,.44,1.5,2.6,.04,1,{inside:true}), rug = box(2,.1,6,2,.02,1)
  const root = hosts([crate,rug,floor,lintel,back,hull])
  for (const p of [back,lintel,floor]) assert.equal(root.get(p),hull)
  for (const p of [crate,rug]) assert.equal(root.has(p),false)
})

test('No scene in a window or up on a roof outstays its building', () => {
  // The rule in ASnazCity::LoadProps: the nearest part of the street at least
  // 1.4 m thick, within 1.5 m of the foot of the scene, takes it along.
  const source = readFileSync(new URL('../Source/Snazzikopia/SnazCity.cpp', import.meta.url),'utf8')
  const [,reach,thick] = source.match(/bWreath \? 60\. : ([\d.]+)\)[^]*?GetMin\(\)>=([\d.]+)/).map(Number)
  const street = regions.map((r,index) => ({...r,index})).filter(r => !r.group && !r.cutaway && !r.sky && !r.marquee)
  const gap = ([x,y,z,d,w,h],at) => Math.hypot(...[[x,d],[y,w],[z,h]].map(([c,s],i) => Math.max(0,Math.abs(at[i]-c)-s/2)))
  const scenes = city.props.filter(p => /^prop\/(roof|window)-/.test(p.mesh))
  assert.equal(scenes.filter(p => /roof-/.test(p.mesh)).length,5)
  assert.ok(scenes.length>=15)
  for (const {mesh,pos} of scenes) {
    let host, least = reach
    for (const r of street) if (r.parts.some(p => p[2]+p[5]/2>150)) for (const p of r.parts)
      if (Math.min(p[3],p[4],p[5])>=thick && gap(p,pos)<least) { least = gap(p,pos); host = r }
    assert.ok(host,`${mesh} at ${pos} has no wall`)
    if (/roof-/.test(mesh)) { assert.ok(least<25,`${mesh} stands ${Math.round(least)} cm above its roof`); continue }
    // Its floor, wallpaper and lamp leave in the same moment as the wall.
    let seen = 0
    for (const r of street) for (const [x,y,z,d,w,h] of r.parts)
      if (Math.abs(x-pos[0])<55 && Math.abs(y-pos[1])<100 && z+h/2>pos[2]-8 && z-h/2<pos[2]+215 && ++seen)
        assert.equal(r.index,host.index,`${mesh}: the part at ${[x,y,z].map(Math.round)} stays behind`)
    assert.ok(seen>=4,mesh+' stands in a room')
  }
})

test('The subway stairs go with their walls, and the sign with its posts', () => {
  const stairs = regions.filter(r => r.whole && r.parts.every(p => p[2]+p[5]/2<=150))
  assert.equal(stairs.length,1)
  const tops = stairs[0].parts.map(p => p[2]+p[5]/2), high = Math.max(...tops)
  // Waist high, so on the street it stays put and only a close-up removes it.
  assert.ok(high>90 && high<=150,'the walls end at '+high)
  assert.ok(tops.filter(t => t<=40).length>=9,'the steps are in it too')
  const hull = city.solids.find(([x,y,,d,w,h]) => x===-950 && y===-1070 && d===115 && w===454 && h===104)
  assert.ok(hull,'nobody walks down stairs that are not there')
  const board = city.signs.find(s => /^subway/i.test(s[5]))
  assert.ok(regions.some(r => !r.whole && !r.marquee && r.parts.some(p => p[2]+p[5]/2>board[2]+board[4]/2 &&
    Math.abs(p[1]-board[1])<=board[3]/2+30 && Math.abs(p[0]-board[0])<20)),'the sign hangs between the lamps')
})

test('Every wall wreath has a wall to come and go with', () => {
  // ASnazCity::LoadProps hangs each on the nearest tall part within 60 cm.
  const walls = regions.filter(r => !r.group && !r.cutaway && !r.sky && r.parts.some(p => p[2]+p[5]/2>150)).flatMap(r => r.parts)
  const wreaths = city.props.filter(p => p.mesh==='prop/wreath')
  assert.ok(wreaths.length>=10)
  for (const {pos} of wreaths) {
    const gap = Math.min(...walls.map(([x,y,z,d,w,h]) =>
      Math.hypot(...[[x,d],[y,w],[z,h]].map(([c,s],i) => Math.max(0,Math.abs(pos[i]-c)-s/2)))))
    assert.ok(gap<30,`the wreath at ${pos} is ${Math.round(gap)} cm from a wall`)
  }
})

test('Signs, awnings, snow and shop goods leave with their building', t => {
  // The parts ASnazCity::LoadCity and LoadProps hand to the cutaway, run
  // through the very rules the game uses.
  const source = readFileSync(new URL('../Source/Snazzikopia/SnazCity.cpp', import.meta.url),'utf8')
  const code = readFileSync(new URL('../Source/Snazzikopia/SnazCutaway.cpp', import.meta.url),'utf8')
  assert.match(code,/SnazCutaway::Hang\(Parts,Shin\+10\.\)/)
  const [knee,curb,floor] = ['Knee','Curb','Floor'].map(k => Number(source.match(new RegExp(`\\b${k}=([\\d.]+)[,;]`))[1]))
  const shin = 40, waist = 90
  const box = ([x,y,z,d,w,h,,,yaw=0,roll=0]) => {
    const [cy,sy,cr,sr] = [Math.cos(yaw),Math.sin(yaw),Math.cos(roll),Math.sin(roll)].map(Math.abs)
    const across = w*cr+h*sr, half = [(d*cy+across*sy)/2,(d*sy+across*cy)/2,(w*sr+h*cr)/2]
    return {min:[x,y,z].map((v,i) => v-half[i]), max:[x,y,z].map((v,i) => v+half[i])}
  }
  const parts = [], slices = []
  const add = (b,slice) => { if (b.max[2]>shin) parts.push({...b,slice}) }
  regions.forEach((r,index) => {
    if (r.sky) return
    // Rides and the wheel never step aside, so what hangs on them is safe.
    if (r.group || r.cutaway) return r.parts.forEach(p => add(box(p),-1))
    const boxes = r.parts.map(box), top = Math.max(...boxes.map(b => b.max[2]))
    const tall = top>knee, rail = !tall && top>waist, slice = slices.length
    const high = b => r.whole || (tall ? r.marquee || !(b.max[2]<=curb || (b.max[2]<=knee && Math.min(b.max[0]-b.min[0],b.max[1]-b.min[1])>=floor)) :
      rail && (r.marquee || b.max[2]>shin))
    if (boxes.some(high)) slices.push(r.marquee ? 'the sign at '+r.parts[0].slice(0,3).map(Math.round) : 'tile '+index)
    for (const b of boxes) add(b,high(b) ? slice : -1)
  })
  const cast = readFileSync(new URL('../Content/Data/Cast.bin', import.meta.url))
  const meshes = new Map(JSON.parse(cast.subarray(12,12+cast.readUInt32LE(8)).toString()).meshes.map(m => [m.id,m]))
  for (const {mesh,pos,yaw=0,scale=1} of city.props) {
    const m = meshes.get(mesh), c = Math.cos(-yaw), s = Math.sin(-yaw)
    const corners = [m.min[0],m.max[0]].flatMap(x => [m.min[1],m.max[1]].map(y => [scale*(x*c-y*s),scale*(x*s+y*c)]))
    const b = {min:[0,1].map(i => pos[i]+Math.min(...corners.map(p => p[i]))), max:[0,1].map(i => pos[i]+Math.max(...corners.map(p => p[i])))}
    b.min.push(pos[2]+scale*m.min[2]); b.max.push(pos[2]+scale*m.max[2])
    if (b.max[2]<=shin || mesh==='prop/wreath') continue
    add(b,slices.length); slices.push(mesh+' at '+pos)
  }
  const folder = mkdtempSync(join(tmpdir(),'snaz-hang-'))
  try {
    const main = join(folder,'hang.cpp'), binary = join(folder,'hang')
    writeFileSync(main,`#include "${fileURLToPath(new URL('../Source/Snazzikopia/SnazCutawayRules.h', import.meta.url))}"
#include <cstdio>
int main() {
  std::vector<SnazCutaway::Part> Parts; SnazCutaway::Part P; std::vector<int> Adrift;
  while (scanf("%lf %lf %lf %lf %lf %lf %d",P.Min,P.Min+1,P.Min+2,P.Max,P.Max+1,P.Max+2,&P.Slice)==7) Parts.push_back(P);
  for (const auto& L : SnazCutaway::Hang(Parts,${shin}+10.,&Adrift)) printf("lean %d %d\\n",L.Slice,L.Host);
  for (int I : Adrift) printf("adrift %d\\n",I);
}`)
    const build = spawnSync('c++',['-std=c++17','-pipe','-O2',main,'-o',binary],{encoding:'utf8'})
    if (build.error?.code==='ENOENT') return t.skip('no C++ compiler')
    assert.equal(build.status,0,build.stderr)
    const run = spawnSync(binary,{encoding:'utf8',maxBuffer:1<<26,input:parts.map(p => [...p.min,...p.max,p.slice].join(' ')).join('\n')})
    assert.equal(run.status,0,run.stderr)
    const lines = run.stdout.trim().split('\n').map(l => l.split(' '))
    const leans = lines.filter(l => l[0]==='lean').map(l => l.slice(1).map(Number))
    const adrift = new Map()
    for (const [kind,i] of lines) if (kind==='adrift') adrift.set(slices[parts[i].slice],parts[i])
    assert.deepEqual([...adrift].map(([name,p]) => `${name} hangs on nothing: ${p.min.map(Math.round)} to ${p.max.map(Math.round)}`),[])
    // Walls carry things. Nobody carries a wall away with them by leaning on it.
    assert.ok(leans.length>200,`${leans.length} leans`)
    // A house stays when the tree or the lamp outside it steps aside.
    const stands = i => Math.max(0,...parts.filter(p => p.slice===i && p.min[2]<=shin+10).map(p => p.min.reduce((v,m,k) => v*(p.max[k]-m),1)))
    const bulk = i => parts.filter(p => p.slice===i).reduce((v,p) => v+p.min.reduce((u,m,k) => u*(p.max[k]-m),1),0)
    assert.deepEqual(leans.filter(([s,h]) => slices[h].startsWith('prop/') && stands(s)>bulk(h)).map(([s,h]) => `${slices[s]} goes with ${slices[h]}`),[])
    const hosts = new Map()
    for (const [slice,host] of leans) hosts.set(slice,[...hosts.get(slice)||[],host])
    for (const name of ['BRANDY LIBRARY','BOWERY BALLROOM','IRVING PLAZA','BEETLE HOUSE','CARNEGIE HALL','THE TOWN HALL']) {
      const board = city.signs.find(s => s[5].toUpperCase()===name)
      assert.ok(board,name)
      const slice = slices.indexOf('the sign at '+board.slice(0,3).map(Math.round))
      assert.ok(hosts.get(slice)?.length,`${name} has a wall to leave with`)
    }
  } finally { rmSync(folder,{recursive:true,force:true}) }
})
