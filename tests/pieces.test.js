import test from 'node:test'
import assert from 'node:assert/strict'
import {existsSync,readFileSync} from 'node:fs'
import {blocks} from '../src/blocks.js'
import {remodel,things} from '../src/blocks/things.js'
import {company} from '../src/cast.js'
import {pieceRigs} from '../src/pieces.js'
import {pieceRigs2} from '../src/pieces2.js'
import {home} from '../src/blocks/home.js'
import {more} from '../src/blocks/more.js'
import {createWorld} from '../src/world.js'
import {castFile,readCast,sculptCast} from '../src/sculpt/index.js'

const rigs=[...pieceRigs(),...pieceRigs2()], made=await sculptCast(rigs)
const shapes=new Map(rigs.map((r,i)=>[r.id,made[i].joints[0].lods]))
const using=mesh=>blocks.filter(b=>b.mesh===mesh||b.alt===mesh)
const colors=hex=>[1,3,5].map(i=>parseInt(hex.slice(i,i+2),16))
const hue=c=>c.map(v=>v/Math.max(1,...c))
// Extent in catalogue metres: east, up, south.
function extent({pos}) {
  const lo=[1/0,1/0,1/0], hi=[-1/0,-1/0,-1/0]
  for(let i=0;i<pos.length;i+=3) for(const [k,v] of [pos[i+1],pos[i+2],-pos[i]].entries()) {
    lo[k]=Math.min(lo[k],v/100); hi[k]=Math.max(hi[k],v/100)
  }
  return {lo,hi}
}

test('No piece falls back to boxes',()=>{
  const shelf=new Set(company(createWorld()).cast.filter(r=>r.prop).map(r=>r.id))
  for(const {id,mesh,alt} of blocks) for(const m of [mesh,alt])if(m)assert.ok(shelf.has(m),`${id} needs ${m}`)
  for(const b of [...things,...more])assert.equal(b.mesh,'prop/piece-'+b.id)
  for(const b of home)assert.ok(b.mesh,b.id)
  for(const id in remodel)assert.ok(blocks.find(b=>b.id===id)?.mesh,id)
  for(const {id} of rigs)assert.ok(using(id).length,id+' is never used')
})

test('The baked pieces name meshes that are in the baked cast',()=>{
  const at=name=>new URL('../Content/Data/'+name,import.meta.url)
  assert.ok(existsSync(at('Cast.bin')),'Run node tools/bake.mjs')
  const ids=new Set(readCast(readFileSync(at('Cast.bin'))).map(m=>m.id))
  for(const b of JSON.parse(readFileSync(at('City.json'))).blocks)
    for(const m of [b.mesh,b.alt])if(m)assert.ok(ids.has(m),`${b.id} would show boxes instead of ${m}`)
})

test('Every sculpt is one light mesh that stays in its cell',()=>{
  assert.equal(new Set(rigs.map(r=>r.id)).size,rigs.length)
  for(const rig of rigs) {
    assert.match(rig.id,/^prop\/piece-[a-z]+(-[a-z]+)?$/)
    assert.equal(rig.joints.length,1,rig.id)
    const lods=shapes.get(rig.id), count=lods.map(l=>l.idx.length/3)
    assert.ok(count[0]<=1800&&count[1]<=850&&count[2]<=400,`${rig.id} has ${count} triangles`)
    for(const {scale=1} of using(rig.id)) {
      const {lo,hi}=extent(lods[0])
      for(const [k,a,b] of [[0,-.5,.5],[1,0,1],[2,-.5,.5]])
        assert.ok(scale*lo[k]>=a-.006&&scale*hi[k]<=b+.006,`${rig.id} reaches ${lo[k]} to ${hi[k]} on axis ${k}`)
    }
  }
})

test('The whole shelf stays under five and a half megabytes',()=>{
  const bytes=castFile([...shapes].map(([id,lods])=>({id,lods})),'0'.repeat(64)).length
  assert.ok(bytes<5.5*2**20,`${(bytes/2**20).toFixed(2)} MB of pieces`)
})

test('Reused city furniture is scaled to fit too',()=>{
  const city=company(createWorld()).cast.filter(r=>r.prop&&Object.values(remodel).some(m=>m.mesh===r.id&&m.scale))
  return sculptCast(city).then(done=>city.forEach((rig,i)=>{
    const {lo,hi}=extent(done[i].joints[0].lods[0]), {scale}=Object.values(remodel).find(m=>m.mesh===rig.id)
    for(const k of [0,2])assert.ok(scale*lo[k]>-.5&&scale*hi[k]<.5,rig.id)
    assert.ok(scale*hi[1]<=1&&scale*hi[1]>.7,`${rig.id} is ${scale*hi[1]} tall`)
  }))
})

test('Pieces that join reach the edge of the cell exactly',()=>{
  for(const id of ['cornice','counter','couch','couch-left','couch-right','frosting','porthole']) {
    const {lo,hi}=extent(shapes.get('prop/piece-'+id)[0])
    for(const v of [-lo[0],hi[0]])assert.ok(Math.abs(v-.5)<1e-4,`${id} stops at ${v}`)
  }
  // The two halves of the front door meet, frame on frame.
  const [low,high]=['stoopdoor','fanlight'].map(id=>extent(shapes.get('prop/piece-'+id)[0]))
  assert.ok(Math.abs(low.hi[1]-1)<1e-4&&Math.abs(high.lo[1])<1e-4)
})

test('The boxes you bump into follow the sculpt you see',()=>{
  for(const {id,mesh,parts} of [...things,...home,...more]) {
    const {lo,hi}=extent(shapes.get(mesh)[0])
    for(const [k,[c,size]] of [['x','w'],['y','h'],['z','d']].entries()) {
      const a=Math.min(...parts.map(p=>p[c]-p[size]/2)), b=Math.max(...parts.map(p=>p[c]+p[size]/2))
      assert.ok(Math.abs(a-lo[k])<.13&&Math.abs(b-hi[k])<.13,`${id} axis ${k}: hull ${a} to ${b}, sculpt ${lo[k]} to ${hi[k]}`)
    }
  }
})

test('Nothing solid stops you where there is nothing to see',async()=>{
  const cast=company(createWorld()).cast.filter(r=>r.prop), solid=blocks.filter(b=>b.solid&&b.mesh)
  const done=await sculptCast(solid.map(b=>cast.find(r=>r.id===b.mesh)))
  for(const [i,{id,parts,scale=1,at=[0,0,0]}] of solid.entries()) {
    const {lo,hi}=extent(done[i].joints[0].lods[0])
    for(const [k,[c,size]] of [['x','w'],['y','h'],['z','d']].entries()) {
      const a=Math.min(...parts.map(p=>p[c]-p[size]/2)), b=Math.max(...parts.map(p=>p[c]+p[size]/2))
      assert.ok(a>=lo[k]*scale+at[k]-.11&&b<=hi[k]*scale+at[k]+.11,`${id} axis ${k}: boxes ${a} to ${b}, sculpt ${lo[k]*scale} to ${hi[k]*scale}`)
    }
  }
})

test('Every reused sculpt stays in its cell where it stands',async()=>{
  const cast=company(createWorld()).cast.filter(r=>r.prop), moved=blocks.filter(b=>b.mesh&&(b.at||b.scale))
  const done=await sculptCast(moved.map(b=>cast.find(r=>r.id===b.mesh)))
  for(const [i,{id,scale=1,at=[0,0,0]}] of moved.entries()) {
    const {lo,hi}=extent(done[i].joints[0].lods[0])
    for(const [k,a,b] of [[0,-.5,.5],[1,0,1],[2,-.5,.5]])
      assert.ok(lo[k]*scale+at[k]>=a-.015&&hi[k]*scale+at[k]<=b+.015,`${id} reaches ${lo[k]*scale+at[k]} to ${hi[k]*scale+at[k]} on axis ${k}`)
  }
})

test('Paint finds the main colour of every sculpted piece',()=>{
  for(const [rig,lods] of shapes) for(const b of using(rig)) {
    const key=hue(colors(b.tint||b.color)), {rgba,pos,idx}=lods[0]
    let found=0, all=0
    for(let t=0;t<idx.length;t+=3) {
      const [i,j,k]=idx.subarray(t,t+3), P=v=>pos.subarray(3*v,3*v+3), u=[0,1,2].map(n=>P(j)[n]-P(i)[n]), v=[0,1,2].map(n=>P(k)[n]-P(i)[n])
      const area=Math.hypot(u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0])
      all+=area
      if(hue([...rgba.subarray(4*i,4*i+3)]).every((c,n)=>Math.abs(c-key[n])<=.2))found+=area
    }
    assert.ok(found/all>.08,`${b.id}: paint would only touch ${(100*found/all).toFixed(1)}% of ${rig}`)
  }
})
