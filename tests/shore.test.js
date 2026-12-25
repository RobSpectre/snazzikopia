import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { createWorld } from '../src/world.js'
import { bounds, placed } from '../src/props.js'
import { shorePropRigs } from '../src/shoreprops.js'
import { fanRigs } from '../src/fans.js'
import { ferry, floe, waterline } from '../src/world/harbour.js'
import { stand, swim } from '../src/world/shore.js'

const world=createWorld(), rigs=shorePropRigs(), known=[...rigs,...fanRigs()]
const read=path=>readFileSync(new URL('../'+path,import.meta.url),'utf8')
const street=(file,table)=>read('Source/Snazzikopia/SnazStreet'+file+'.h').split(table+'[] =')[1].split('};')[0]
  .split('\n').filter(l=>l.includes('{{')).map(l=>l.split('//')[0].match(/-?(?:\d*\.)?\d+/g).map(Number))
const walks=street('PeopleRoutes','Walks'), lanes=street('Map','Lanes'), poles=street('Map','Stops').map(r=>r.slice(2))
const gap=(b,x,z)=>Math.hypot(Math.max(0,Math.abs(x-b.x)-b.w/2),Math.max(0,Math.abs(z-b.z)-b.d/2))
const along=([x,z],[u,v],step=.25)=>{const n=Math.ceil(Math.hypot(u-x,v-z)/step); return Array.from({length:n+1},(_,i)=>[x+(u-x)*i/n,z+(v-z)*i/n])}

// The same line, distance and heading as SnazVoyage.h.
const line=ferry.path, arc=[0]
for(let i=0;i<line.length;i++) {
  const [x,z]=line[i], [u,v]=line[(i+1)%line.length]
  arc.push(arc.at(-1)+Math.hypot(u-x,v-z))
}
const lap=arc.at(-1)
function on(s) {
  s=(s%lap+lap)%lap
  const i=arc.findLastIndex(a=>a<=s), k=Math.min(i,line.length-1)
  const [x,z]=line[k], [u,v]=line[(k+1)%line.length], f=(s-arc[k])/(arc[k+1]-arc[k])
  return [x+(u-x)*f,z+(v-z)*f]
}
// Every 20 cm round the edge of the hull, which is longer at the bow.
const rim=[]
for(let u=-3;u<=3.001;u+=.2)for(const v of [-1.4,1.4])rim.push([u,v])
for(let v=-1.4;v<=1.401;v+=.2)for(const u of [-3,3])rim.push([u,v])
function hull(s) {
  const [x,z]=on(s), a=on(s+1.5), b=on(s-1.5), run=Math.hypot(a[0]-b[0],a[1]-b[1])
  const [c,d]=[(a[0]-b[0])/run,(a[1]-b[1])/run]
  return rim.map(([u,v])=>[x+u*c-v*d,z+u*d+v*c])
}

test('The ferry never touches land, a bridge, the pier or the seals, all the way round',()=>{
  // Bridges and piers are in the list of land. Mooring posts and railings are not.
  const afloat=world.boxes.filter(b=>!b.group&&!b.sky&&!b.hidden&&b.x>-25&&b.x<20&&b.z>20&&b.z<37&&b.y-b.h/2<4)
  for(let i=0;i<200;i++)for(const [x,z] of hull(i*lap/200)) {
    for(const r of world.land)assert.ok(gap(r,x,z)>.5,`sample ${i} at ${x.toFixed(1)}, ${z.toFixed(1)}`)
    for(const b of afloat)assert.ok(gap(b,x,z)>.2,`sample ${i} hits ${b.x}, ${b.y}, ${b.z}`)
    assert.ok(Math.hypot((x-floe.x)/1.55,(z-floe.z)/1.2)>1,'the floe')
  }
  assert.ok(lap>50&&lap<65)
  const group=world.groups.find(g=>g.id==='ferry')
  assert.deepEqual([group.axis,group.x,group.z,group.y],['path',...line[0],waterline])
})

test('Everything on the ferry goes with the ferry, her name included',()=>{
  const parts=world.boxes.filter(b=>b.group==='ferry')
  assert.ok(parts.length>150&&parts.length<400)
  assert.ok(parts.every(b=>!b.solid))
  assert.ok(!world.signs.some(s=>s.text==='MARMALADE'))
  const riders=world.shore.filter(s=>s.kind==='rider')
  assert.ok(riders.length&&riders.every(s=>world.groups.some(g=>g.id===s.group)))
})

test('Nothing new is an attraction or a light',()=>{
  assert.equal(world.attractions.length,61)
  const inside=(l,a,b)=>l.x>a[0]&&l.x<b[0]&&l.z>a[1]&&l.z<b[1]
  assert.ok(!world.lights.some(l=>inside(l,[28,62.5],[38,71])||inside(l,[19.9,-57.5],[26.8,-49])))
})

test('Bears, pool, fire and trees stand clear of every route, lane, stop and the marathon',()=>{
  const beach=b=>b.x>29&&b.x<37.2&&b.z>62.6&&b.z<68.5
  const market=b=>b.x>19.9&&b.x<27.6&&b.z>-57.4&&b.z<-49.4
  const low=b=>b.y-b.h/2<1.95&&b.y+b.h/2>.05
  const things=[...world.boxes.filter(b=>!b.sky&&(beach(b)||market(b))),...world.props.filter(p=>beach(p)||market(p)).flatMap(placed).map(bounds)].filter(low)
  assert.ok(things.length>60)
  const clear=(points,room,name)=>{
    for(const [x,z] of points)for(const b of things)assert.ok(gap(b,x,z)>room,`${name}: ${b.color||b.mesh} at ${b.x.toFixed(1)}, ${b.z.toFixed(1)}`)
  }
  walks.forEach(([x,z,u,v,p,q],i)=>clear([...along([x,z],[u,v]),...along([u,v],[p,q])],.48,'walk '+i))
  lanes.forEach(([x,z,u,v,off],i)=>clear(along([x,z],[u,v]),off+1.2,'lane '+i))
  world.marathon.slice(1).forEach((q,i)=>clear(along([world.marathon[i].x,world.marathon[i].z],[q.x,q.z]),2,'marathon to '+q.name))
  clear(poles,.8,'bus stop')
  clear(world.places.map(p=>[p.x,p.z]),2.5,'place')
  clear(world.flocks.flatMap(f=>f.points.map(p=>[p[0],p[2]])),.15,'bird')
  // And of whatever stood there first.
  const solids=world.boxes.filter(b=>b.solid), mine=solids.filter(b=>beach(b)||market(b))
  assert.equal(mine.length,5+3+1)
  for(const a of mine)for(const b of solids)if(!mine.includes(b))
    assert.ok(Math.abs(a.x-b.x)>(a.w+b.w)/2+.5||Math.abs(a.z-b.z)>(a.d+b.d)/2+.5||b.y-b.h/2>a.y+a.h/2,`${a.x}, ${a.z} and ${b.x}, ${b.z}`)
})

test('Three bears and a duck at one pool, two seals on one floe, at most nine trees',()=>{
  const kinds=world.shore.map(s=>s.kind)
  assert.deepEqual(['toe','host','towel','duck','floe','seal','rider'].map(k=>kinds.filter(q=>q===k).length),[1,1,1,1,1,2,3])
  // The floe comes before the seals who sit on it.
  assert.ok(kinds.indexOf('floe')<kinds.indexOf('seal'))
  for(const s of world.shore)assert.ok(known.some(r=>r.id===s.mesh),s.mesh)
  for(const [x,,z] of world.shore.filter(s=>['toe','host','towel'].includes(s.kind)).map(s=>s.pos)) {
    assert.ok(Math.hypot(x-swim.x,z-swim.z)>1.4,'nobody is in the pool')
    assert.ok(world.boxes.some(b=>b.solid&&Math.abs(b.x-x)<.2&&Math.abs(b.z-z)<.2))
  }
  for(const [x,z] of [[-1.5,0],[1.5,0],[0,-1.1],[0,1.1]])assert.ok(world.land.every(r=>gap(r,floe.x+x,floe.z+z)>.2),'the floe floats')
  const trees=world.props.filter(p=>/^prop\/tree/.test(p.mesh)&&Math.abs(p.x-stand.x)<stand.w/2&&Math.abs(p.z-stand.z)<stand.d/2)
  assert.equal(trees.length,9)
  assert.equal(world.props.filter(p=>p.mesh==='prop/smallest-tree').length,1)
  for(const r of rigs)assert.ok(r.joints.length===1&&r.budget<=4000,r.id)
})
