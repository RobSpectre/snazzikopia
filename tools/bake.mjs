import { mkdirSync, readFileSync, readdirSync, writeFileSync } from 'node:fs'
import { fileURLToPath } from 'node:url'
import { createWorld } from '../src/world.js'
import { blocks, categories } from '../src/blocks.js'
import { kits } from '../src/kits.js'
import { marquee } from '../src/marquee.js'
import { company } from '../src/cast.js'
import { vehicleMeshes } from '../src/vehicles.js'
import { form } from '../src/forms.js'
import { cap, finish, finishId } from '../src/world/surfaces.js'
import { hosts } from '../src/world/hosts.js'
import { steam } from '../src/world/steam.js'
import { dialogue, date } from '../src/story.js'
import { evening } from '../src/evening.js'
import { captions } from '../src/captions.js'
import { bends, castFile, fingerprint, sculptCast, trim } from '../src/sculpt/index.js'

process.chdir(fileURLToPath(new URL('../', import.meta.url)))
const world=createWorld()
const coord=({x,y=0,z})=>[-100*z,100*x,100*y]
const size=({w,h,d})=>[100*d,100*w,100*h]
const encode=p=>[...coord(p),...size(p),p.color,!!p.glow,
  ...(p.ry||p.rz||form(p)?[p.ry||0,p.rz||0]:[]),...(form(p)?[form(p)]:[])]
// Scenery adds its finish. Loose snow turns into a rounded cap, shape six.
const dress=p=>{
  const row=encode(p), soft=cap(p), id=soft?0:finish(p)
  return soft||id?[...row.slice(0,8),p.ry||0,p.rz||0,soft?6:form(p),...(id?[id]:[])]:row
}
// A building piece only has the finish it names. Its paint never picks one.
const encodePiece=p=>{
  const row=encode(p), id=p.finish?finishId(p.finish):0
  return id?[...row.slice(0,8),p.ry||0,p.rz||0,form(p),id]:row
}
// Lengths reach the game in centimetres.
const encodeBlock=b=>({...b,parts:b.parts.map(encodePiece),height:b.height*100,
  ...(b.at?{at:coord({x:b.at[0],y:b.at[1],z:b.at[2]})}:{}),...(b.seat?{seat:b.seat*100}:{}),
  ...(b.light?{light:{color:b.light.color,radius:b.light.radius*100,y:b.light.y*100}}:{})})
const regions=new Map(), carriers=hosts(world.boxes)
const tile=({x,y,z,h})=>[Math.floor(x/6),Math.floor(z/6),y>1.6||h>2?1:0].join(',')
for(const p of world.boxes) {
  // The hull of a sculpted prop. It only collides.
  if(p.hidden)continue
  const key=p.sky?'heavens':p.cutaway?'cut-'+p.cutaway:p.group||p.batch||tile(carriers.get(p)||p)
  if(!regions.has(key)) regions.set(key,{group:p.group||'',parts:[],cutaway:p.cutaway,...(p.sky?{sky:true}:{}),...(p.whole?{whole:true}:{})})
  regions.get(key).parts.push(dress(p))
}
// Each board and its luminous lettering share one draw and one occlusion bound.
world.signs.forEach((s,i)=>regions.set('sign'+i,{group:'',marquee:true,cutaway:s.cutaway,parts:marquee(s).map(encode)}))
const readWaves=(path,prefix)=>readdirSync(path).filter(s=>s.endsWith('.wav')).sort().map(s=>prefix+s.slice(0,-4))
// Catalog art is a miniature of the occupied cells. Keep a single dominant
// color per cell so the HUD needn't redraw hundreds of individual brick seams.
function thumbnail(kit) {
  const thumb=kit.members.map(([id,n,e,level,turn])=>{
    const block=blocks.find(b=>b.id===id)
    if(!block) throw Error('Missing block in '+kit.name+': '+id)
    const volume=b=>b.w*b.h*b.d
    const main=block.parts.reduce((a,b)=>volume(b)>volume(a)?b:a)
    const extent=axis=>Math.max(...block.parts.map(b=>b[axis]))
    const top=Math.max(...block.parts.map(b=>b.y+b.h/2))
    return {x:e,z:-n,y:level/2+top/2,w:extent(turn%2?'d':'w')*.98,d:extent(turn%2?'w':'d')*.98,
      h:top*.98, color:main.color,glow:main.glow}
  })
  const bounds=axis=>[Math.min(...thumb.map(b=>b[axis]-.5)),Math.max(...thumb.map(b=>b[axis]+.5))]
  const [[x0,x1],[y0,y1],[z0,z1]]=['x','y','z'].map(bounds)
  const scale=1.1/Math.max(x1-x0,y1-y0,z1-z0)
  const parts=thumb.map(b=>encode({...b,x:(b.x-(x0+x1)/2)*scale,y:(b.y-(y0+y1)/2)*scale+.5,
    z:(b.z-(z0+z1)/2)*scale,w:b.w*scale,h:b.h*scale,d:b.d*scale}))
  return {...kit,parts}
}
mkdirSync('Content/Audio',{recursive:true})

// Everyone made of parts is sculpted into Cast.bin. City.json keeps the
// joints and names their meshes. A few tails still bend sample by sample.
const {crew,walkers,partner,staff,crowd,cast}=company(world)
const cache='Dist/sculpt-cache', began=performance.now()
mkdirSync(cache,{recursive:true})
trim(cache)
const sculpted=await sculptCast(cast,{cache})
// Her face, moods and earrings are the same sculpt whatever she is wearing.
const hero=sculpted[cast.findIndex(r=>r.id==='hero')].joints
cast.forEach((rig,i)=>{
  if(/^hero-/.test(rig.id))for(const j of sculpted[i].joints)
    if(/^(head|lids|brow|mouth|mood\w+|earL|earR)$/.test(j.id))j.lods=hero.find(h=>h.id===j.id).lods
})
const meshes=[], names=new Map()
cast.forEach((rig,i)=>{
  // One shell for a whole vehicle, resprayed for every paint it comes in.
  if(rig.vehicle)return void meshes.push(...vehicleMeshes(rig,sculpted[i].joints))
  const base=rig.prop?'prop/'+(rig.mesh||rig.id).replace(/^prop\//,''):rig.mesh||rig.id
  const made=sculpted[i].joints.filter(j=>!bends(rig,j))
  for(const j of made) {
    const id=rig.prop && made.length===1?base:base+'/'+j.id
    meshes.push({id,lods:j.lods})
    names.set(rig.joints.find(q=>q.id===j.id),id)
  }
})
const figure=rig=>rig.joints.filter(j=>j.parts.length).map(j=>({id:j.id,pos:coord(j),...(j.parent?{parent:j.parent}:{}),
  ...(names.has(j)?{mesh:names.get(j),parts:[]}:{parts:j.parts.map(encode)})}))
const props=(world.props||[]).map(p=>({mesh:p.mesh,pos:coord(p),yaw:p.ry||0,scale:p.scale||1}))
for(const p of props) if(!meshes.some(m=>m.id===p.mesh))throw Error('No sculpted prop named '+p.mesh)
// Standing places arrive as {x,y,z} or as [east, south] in metres.
const spot=p=>coord(Array.isArray(p)?p.length>2?{x:p[0],y:p[1],z:p[2]}:{x:p[0],z:p[1]}:p)
const {flocks=[],rink}=world
for(const {mesh} of [...crowd,...rink?.skaters||[],...world.shore||[]]) if(!meshes.some(m=>m.id===mesh))throw Error('No sculpted figure named '+mesh)
const data={
  schema:1, date, script:dialogue, captions, evening, categories,
  tracks:Object.fromEntries(JSON.parse(readFileSync('Notes/Score.json','utf8')).map(t=>[t.asset,t.title])),
  audio:[...readWaves('Content/Voice','voice_'),...readWaves('Content/Audio','')],
  places:world.places.map(p=>({id:p.id,name:p.name,description:p.description,act:p.act||'',pos:coord(p)})),
  race:world.marathon.map((p,i)=>({id:'gate'+i,name:p.name,pos:coord(p)})),
  golf:coord(world.golf),
  land:world.land.map(({x,z,w,d})=>[-z-d/2,x-w/2,-z+d/2,x+w/2].map(v=>v*100)),
  solids:world.boxes.filter(p=>p.solid).map(p=>[...coord(p),...size(p)]),
  blocks:blocks.map(encodeBlock),
  kits:kits.map(thumbnail),
  regions:[...regions.values()],
  groups:world.groups.map(g=>({id:g.id,parent:g.parent||'',pos:coord(g),axis:g.axis,speed:g.speed,
    ...(g.path?{path:g.path.map(spot)}:{}),...(g.waits?{waits:g.waits}:{}),...(g.rails?{rails:true}:{})})),
  cyclone:world.cyclone.map(p=>[...coord(p),p.speed*100,p.bank||0]),
  attractions:world.attractions.map((p,i)=>({id:'luna'+i,name:p.name,kind:p.kind,pos:coord(p),
    group:p.group||'',seat:coord(p.seat||p),circuit:(p.circuit||[]).map(coord)})),
  lights:world.lights.map(l=>[...coord(l),l.color,l.radius*100]),
  signs:world.signs.map(s=>[...coord(s),s.w*100,s.h*100,s.text,s.color,s.bg,s.ry||0]),
  rigs:crew.map(a=>({id:a.id,...(a.mesh?{mesh:a.mesh}:{}),pos:coord(a),stop:a.stop,yaw:a.yaw,unlock:a.unlock,joints:figure(a)})),
  ...(walkers.length?{walkers:walkers.map(w=>({id:w.id,name:w.name,line:w.line,joints:figure(w)}))}:{}),
  ...(partner?{partner:{id:partner.id||'rob',joints:figure(partner)}}:{}),
  ...(props.length?{props}:{}),
  steam:steam(world).map(s=>({pos:coord(s),size:s.size,...(s.roof?{roof:true}:{})})),
  staff:staff.map(a=>({id:a.id,name:a.name,joints:figure(a),
    posts:(a.posts||[]).map(p=>({...p,post:spot(p.post),...(p.mark?{mark:spot(p.mark)}:{})}))})),
  crowd:crowd.map(f=>({...f,pos:spot(f.pos)})),
  flocks:flocks.map(f=>({...f,home:spot(f.home),points:(f.points||[]).map(spot),...(f.target?{target:spot(f.target)}:{})})),
  ...(rink?{rink:{...rink,center:spot(rink.center)}}:{}),
  ...(world.shore?.length?{shore:world.shore.map(s=>({...s,pos:spot(s.pos)}))}:{}),
}
mkdirSync('Content/Data',{recursive:true})
const json=JSON.stringify(data,(_,v)=>{
  if(typeof v!=='number') return v
  if(!Number.isFinite(v)) throw Error('Invalid position')
  return Math.round(v*10000)/10000
})
const bytes=castFile(meshes,fingerprint(cast))
writeFileSync('Content/Data/Cast.bin',bytes)
writeFileSync('Content/Data/City.json',json+'\n')
console.log(world.boxes.length,'boxes,',data.regions.length,'batches,',data.rigs.length,'rigs,',data.blocks.length,'pieces,',kits.length,'kits,',data.places.length,'destinations,',
  data.staff.length,'staff,',data.crowd.length,'fans,',data.flocks.length,'flocks')
const tally=[0,1,2].map(n=>meshes.reduce((sum,m)=>sum+m.lods[n].idx.length/3,0))
console.log(meshes.length,'sculpted meshes,',tally.join(' / '),'triangles,',(bytes.length/2**20).toFixed(1),'MB,',((performance.now()-began)/1000).toFixed(1),'seconds')
