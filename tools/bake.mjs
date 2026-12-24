import { mkdirSync, readFileSync, readdirSync, writeFileSync } from 'node:fs'
import { fileURLToPath } from 'node:url'
import { createWorld } from '../src/world.js'
import { blocks } from '../src/blocks.js'
import { kits } from '../src/kits.js'
import { marquee } from '../src/marquee.js'
import { actors } from '../src/actors.js'
import { form } from '../src/forms.js'
import { dialogue, date } from '../src/story.js'
import { captions } from '../src/captions.js'

process.chdir(fileURLToPath(new URL('../', import.meta.url)))
const world=createWorld()
const coord=({x,y=0,z})=>[-100*z,100*x,100*y]
const size=({w,h,d})=>[100*d,100*w,100*h]
const encode=p=>[...coord(p),...size(p),p.color,!!p.glow,
  ...(p.ry||p.rz||form(p)?[p.ry||0,p.rz||0]:[]),...(form(p)?[form(p)]:[])]
const regions=new Map()
for(const p of world.boxes) {
  const key=p.sky?'heavens':p.cutaway?'cut-'+p.cutaway:p.group||p.batch||[Math.floor(p.x/6),Math.floor(p.z/6),p.y>1.6||p.h>2?1:0].join(',')
  if(!regions.has(key)) regions.set(key,{group:p.group||'',parts:[],cutaway:p.cutaway,...(p.sky?{sky:true}:{})})
  regions.get(key).parts.push(encode(p))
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
const data={
  schema:1, date, script:dialogue, captions,
  tracks:Object.fromEntries(JSON.parse(readFileSync('Notes/Score.json','utf8')).map(t=>[t.asset,t.title])),
  audio:[...readWaves('Content/Voice','voice_'),...readWaves('Content/Audio','')],
  places:world.places.map(p=>({id:p.id,name:p.name,description:p.description,act:p.act||'',pos:coord(p)})),
  race:world.marathon.map((p,i)=>({id:'gate'+i,name:p.name,pos:coord(p)})),
  golf:coord(world.golf),
  land:world.land.map(({x,z,w,d})=>[-z-d/2,x-w/2,-z+d/2,x+w/2].map(v=>v*100)),
  solids:world.boxes.filter(p=>p.solid).map(p=>[...coord(p),...size(p)]),
  blocks:blocks.map(b=>({...b,parts:b.parts.map(encode),height:b.height*100})),
  kits:kits.map(thumbnail),
  regions:[...regions.values()],
  groups:world.groups.map(g=>({id:g.id,parent:g.parent||'',pos:coord(g),axis:g.axis,speed:g.speed})),
  cyclone:world.cyclone.map(p=>[...coord(p),p.speed*100,p.bank||0]),
  attractions:world.attractions.map((p,i)=>({id:'luna'+i,name:p.name,kind:p.kind,pos:coord(p),
    group:p.group||'',seat:coord(p.seat||p),circuit:(p.circuit||[]).map(coord)})),
  lights:world.lights.map(l=>[...coord(l),l.color,l.radius*100]),
  signs:world.signs.map(s=>[...coord(s),s.w*100,s.h*100,s.text,s.color,s.bg,s.ry||0]),
  rigs:actors(world).map(a=>({id:a.id,pos:coord(a),stop:a.stop,yaw:a.yaw,unlock:a.unlock,
    joints:a.joints.filter(j=>j.parts.length).map(j=>({id:j.id,pos:coord(j),parts:j.parts.map(encode)}))})),
}
mkdirSync('Content/Data',{recursive:true})
const json=JSON.stringify(data,(_,v)=>{
  if(typeof v!=='number') return v
  if(!Number.isFinite(v)) throw Error('Invalid position')
  return Math.round(v*10000)/10000
})
writeFileSync('Content/Data/City.json',json+'\n')
console.log(world.boxes.length,'boxes,',data.regions.length,'batches,',data.rigs.length,'rigs,',data.blocks.length,'pieces,',kits.length,'kits,',data.places.length,'destinations')
