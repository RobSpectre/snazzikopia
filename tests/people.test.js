import test from 'node:test'
import assert from 'node:assert/strict'
import {existsSync,readFileSync} from 'node:fs'
import {partner,walkers} from '../src/people.js'
import {triangles} from '../src/sculpt/plan.js'

const read=path=>readFileSync(new URL('../'+path,import.meta.url),'utf8')
const cast=walkers(), rob=partner()
const joint=(rig,id)=>rig.joints.find(j=>j.id===id)
// How far the solid parts extend, treating every one as an ellipsoid.
// Paint and carving add nothing. A part rolls about z, then turns about y.
function reach(rig,axis) {
  let low=Infinity, high=-Infinity
  for(const j of rig.joints)for(const p of j.parts) if(!p.paint && !p.cut) {
    const c=Math.cos(p.rz||0), k=Math.sin(p.rz||0), across=Math.hypot(c*p.w,k*p.h)
    const half=(axis==='y'?Math.hypot(k*p.w,c*p.h):Math.hypot(Math.cos(p.ry||0)*across,Math.sin(p.ry||0)*p.d))/2
    low=Math.min(low,p[axis]-half)
    high=Math.max(high,p[axis]+half)
  }
  return [low,high]
}

test('Twelve different New Yorkers have a name, a line and the pivots the street poses',()=>{
  assert.deepEqual(cast.map(w=>w.id),['slice','carmen','amina','dev','zuzu','murray','dot','ellis','stavros','bea','nico','kofi'])
  for(const key of ['name','line']) assert.equal(new Set(cast.map(w=>w[key])).size,12)
  for(const w of cast) {
    // Short enough for two or three rows of a speech bubble.
    assert.ok(w.line.length>20 && w.line.length<60,w.id)
    for(const [id,x,y] of [['body',0,0],['head',0,1.08],['armL',-.27,.98],['armR',.27,.98],['legL',-.105,.5],['legR',.105,.5]]) {
      assert.equal(w.joints.filter(j=>j.id===id).length,1,w.id+' '+id)
      const j=joint(w,id)
      assert.ok(Math.abs(j.x-x)<1e-9 && Math.abs(j.y-y)<1e-9 && !j.z,w.id+' '+id)
      assert.ok(j.parts.length,w.id+' '+id)
    }
    assert.equal(joint(w,'lids').parent,'head',w.id)
    assert.ok(triangles(w)<=9000,w.id)
  }
})

test('Every neighbour fits the space the street checks and keeps the right hand free to wave',()=>{
  for(const w of cast) {
    const [low,high]=reach(w,'x'), [foot,crown]=reach(w,'y')
    assert.ok(high-low<.9,w.id+' is '+(high-low).toFixed(2)+' wide')
    assert.ok(crown>1.6 && crown<1.87,w.id+' is '+crown.toFixed(2)+' tall')
    assert.ok(foot>-.02 && foot<.02,w.id+' stands at '+foot.toFixed(3))
    // Nothing is held in armL. Whatever they carry is in the other hand.
    const free=joint(w,'armL')
    for(const p of free.parts) assert.ok(p.y>.5 && Math.abs(p.z)<.2 && p.x<-.15,w.id+' holds something in the waving hand')
  }
})

test('Rob keeps his face, his pivots and his pumpkins',()=>{
  assert.equal(rob.id,'rob')
  for(const [id,x,y] of [['body',0,0],['head',0,1.23],['armL',-.32,1.09],['armR',.32,1.09],['legL',-.15,.66],['legR',.15,.66]]) {
    const j=joint(rob,id)
    assert.ok(Math.abs(j.x-x)<1e-9 && Math.abs(j.y-y)<1e-9,id)
  }
  assert.equal(joint(rob,'lids').parent,'head')
  const colors=id=>new Set(joint(rob,id).parts.map(p=>p.color))
  // The goblin hat, its stitching, and a beard with silver in it.
  for(const color of ['#1987c4','#86dc23','#141018','#4b352e','#978c84']) assert.ok(colors('head').has(color),color)
  // Pumpkins everywhere, sleeves included, and bare forearms.
  for(const id of ['body','armL','armR'])for(const color of ['#ef4b1b','#ff8a1f']) assert.ok(colors(id).has(color),color+' on '+id)
  for(const id of ['armL','armR']) assert.ok(colors(id).has('#f2a67c'),id)
  const [,wide]=reach(rob,'x')
  assert.ok(wide<.5,'horns reach '+wide)
  assert.ok(triangles(rob)<=18000)
  const [,crown]=reach(rob,'y')
  assert.ok(crown>1.9 && crown<2.08,'crown at '+crown)
})

test('Everybody is out tonight, and nobody meets their twin',()=>{
  const table=read('Source/Snazzikopia/SnazStreetPeopleRoutes.h').split('Walks[] =')[1].split('};')[0]
  const walks=table.split('\n').filter(l=>l.includes('{{')).map(l=>l.split('//')[0].match(/-?(?:\d*\.)?\d+/g).map(Number))
  assert.equal(new Set(walks.map(w=>w[6])).size,12)
  const marks=w=>[[w[0],w[1]],[w[2],w[3]],[w[4],w[5]]]
  for(const [i,a] of walks.entries())for(const b of walks.slice(0,i)) if(a[6]===b[6])
    for(const p of marks(a))for(const q of marks(b)) assert.ok(Math.hypot(p[0]-q[0],p[1]-q[1])>25,cast[a[6]].name+' twice near '+p)
  const code=read('Source/Snazzikopia/SnazStreetPeopleRoutes.h').match(/enum ELook \{([^}]+)\}/)[1].split(',').map(s=>s.trim().toLowerCase())
  assert.deepEqual(code,[...cast.map(w=>w.id),'looks'])
})
