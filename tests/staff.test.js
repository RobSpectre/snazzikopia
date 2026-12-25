import {test} from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {crowd,fanRigs} from '../src/fans.js'
import {tableTwo} from '../src/people/staff-a.js'
import {bounds,placed,propRigs} from '../src/props.js'
import {staff} from '../src/staff.js'
import {dialogue} from '../src/story.js'
import {createWorld} from '../src/world.js'

const people=staff(),world=createWorld(),fans=crowd()

const read=name=>readFileSync(new URL('../Source/Snazzikopia/'+name,import.meta.url),'utf8')
const rows=(file,table,columns)=>read(file).split(table+'[] =')[1].split('};')[0].split('\n').filter(l=>l.includes('{{'))
  .map(l=>l.split('//')[0].match(/-?(?:\d*\.)?\d+/g).map(Number)).map(r=>{assert.ok(r.length>=columns,table); return r})
const lanes=rows('SnazStreetMap.h','Lanes',5), walks=rows('SnazStreetPeopleRoutes.h','Walks',6)

// How far a point is from the stretch between two others.
function away([x,z],[ax,az],[bx,bz]) {
  const dx=bx-ax,dz=bz-az,t=Math.max(0,Math.min(1,((x-ax)*dx+(z-az)*dz)/(dx*dx+dz*dz||1)))
  return Math.hypot(x-ax-dx*t,z-az-dz*t)
}
const lane=p=>Math.min(...lanes.map(([a,b,c,d,half])=>away(p,[a,b],[c,d])-half))
const walk=p=>Math.min(...walks.flatMap(([a,b,c,d,e,f])=>[away(p,[a,b],[c,d]),away(p,[c,d],[e,f])]))
const dry=([x,z])=>world.land.some(l=>Math.abs(x-l.x)<l.w/2-.3 && Math.abs(z-l.z)<l.d/2-.3)
const solids=world.boxes.filter(p=>!p.sky && !p.group).concat(world.props.flatMap(placed)).map(p=>bounds({shape:'box',...p}))
const inside=([x,z],low,high)=>solids.find(b=>b.y+b.h/2>low && b.y-b.h/2<high && Math.abs(x-b.x)<b.w/2 && Math.abs(z-b.z)<b.d/2)

test('Everybody who speaks has a body', () => {
  const friends=['Snazzica','Rob','Ada','Fleur','Molly','Beeteljim','Boaty McBoatface','Raveesonic','Abracodex',
    'Doctor Stankman','Basquiatrix','Spookerton','Spookerton Frightlord the Third']
  // Paper talks for itself.
  const known=new Set([...friends,...people.map(p=>p.name),'A note on the gate'])
  for(const [key,lines] of Object.entries(dialogue)) for(const line of [lines].flat().filter(l=>typeof l==='string' && l.includes('|')))
    assert.ok(known.has(line.split('|')[0]),key+': '+line.split('|')[0])
  const said=new Set(Object.values(dialogue).flat().filter(l=>typeof l==='string').map(l=>l.split('|')[0]))
  for(const p of people) assert.ok(said.has(p.name),p.name+' never says a word')
})

test('Staff share one skeleton and stay inside their budget', () => {
  assert.equal(people.length,10)
  assert.equal(new Set(people.map(p=>p.id)).size,10)
  assert.equal(new Set(people.map(p=>p.name)).size,10)
  const pivots={body:[0,0,0],head:[0,1.08,0],armL:[-.27,.98,0],armR:[.27,.98,0],legL:[-.105,.5,0],legR:[.105,.5,0]}
  for(const {id,actor} of people) {
    assert.match(id,/^staff-[a-z]+$/)
    assert.ok(actor.budget<=5200,id+' '+actor.budget)
    for(const [name,at] of Object.entries(pivots)) {
      const j=actor.joints.find(j=>j.id===name)
      assert.ok(j?.parts.length,id+' '+name)
      assert.deepEqual([j.x,j.y,j.z],at,id+' '+name)
    }
    assert.equal(actor.joints.find(j=>j.id==='lids')?.parent,'head',id+' cannot blink')
    const boxes=actor.joints.flatMap(j=>j.parts).map(p=>bounds({shape:'box',...p}))
    const low=Math.min(...boxes.map(b=>b.y-b.h/2)),high=Math.max(...boxes.map(b=>b.y+b.h/2))
    assert.ok(Math.abs(low)<.03,id+' stands at '+low)
    assert.ok(high>1.2 && high<1.9,id+' is '+high+' tall')
  }
})

test('Nobody works in the road, and only three step into it to talk', () => {
  const stops=new Set(world.places.map(p=>p.id)),brave=[]
  for(const {id,posts} of people) for(const {stop,post,mark,yaw,markYaw,from=0,move} of posts) {
    const label=id+' at '+stop
    assert.ok(stops.has(stop),label)
    assert.ok([yaw,markYaw].every(Number.isFinite) && ['step','scamper','slide'].includes(move),label)
    assert.ok(dry(post) && dry(mark),label+' is over water')
    assert.ok(lane(post)>=1.5,label+' lane '+lane(post))
    assert.ok(walk(post)>=1.5,label+' walk '+walk(post))
    assert.equal(inside(post,.35,1.2),undefined,label+' is inside something')
    if(lane(mark)<1.5 || walk(mark)<1.5) brave.push(stop)
    // After Ada has turned up, the ticket taker only looks after lunch.
    if(id==='staff-ticket' && from>=5) continue
    const place=world.places.find(p=>p.id===stop)
    assert.ok(Math.hypot(mark[0]-place.x,mark[1]-place.z)<2.8,label+' cannot be heard')
  }
  assert.deepEqual(brave.sort(),['carnegie','irving','townhall'])
})

test('Fans stand clear of cars, walkers, walls and each other', () => {
  const meshes=new Map(fanRigs().map(r=>[r.id,r])),stops=new Set(world.places.map(p=>p.id))
  assert.equal(meshes.size,8)
  for(const r of meshes.values()) assert.ok(r.budget<=1500,r.id)
  for(const [i,{mesh,stop,pos:[x,y,z],yaw,tempoPhase,tall}] of fans.entries()) {
    const label=`${mesh} ${i} at ${stop}`
    assert.ok(meshes.has(mesh),label)
    assert.ok(stops.has(stop),label)
    assert.ok([x,y,z,yaw].every(Number.isFinite) && tempoPhase>=0 && tempoPhase<1 && typeof tall==='boolean',label)
    assert.ok(dry([x,z]),label+' is over water')
    assert.ok(lane([x,z])>=1.5-1e-6,label+' lane '+lane([x,z]))
    assert.ok(walk([x,z])>=1.5,label+' walk '+walk([x,z]))
    assert.equal(inside([x,z],y+.35,y+.8),undefined,label+' is inside something')
    for(const other of fans.slice(i+1)) assert.ok(Math.hypot(x-other.pos[0],z-other.pos[2])>.6,label+' leans on '+other.mesh)
  }
  assert.ok(new Set(fans.map(f=>f.mesh)).size===8,'every fan sculpt is used')
})

test('Table for two waits beside the bar', () => {
  const rig=tableTwo()
  assert.equal(rig.id,'prop/table-two')
  assert.ok(propRigs().some(r=>r.id===rig.id))
  assert.equal(world.props.filter(p=>p.id===rig.id || p.mesh===rig.id).length,1)
})
