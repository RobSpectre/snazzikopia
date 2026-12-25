// Fast character proofs without Unreal, for sculpting and review.
// node tools/look.mjs <rig> [--view front|three|side|back|iso|face|sheet] [--joint head]
//   [--lod 0] [--pose blink|walk|grin|oh|happy|cheer|soft] [--size 900] [--out file.png] [--cast] [--raw]
// node tools/look.mjs --lineup fleur,molly,ada,spook    (fleur:0,fleur:1,fleur:2 compares LODs)
// node tools/look.mjs --list
// --cast reads the baked Content/Data/Cast.bin instead of sculpting src/.
// --raw shows the authored parts before they are sculpted together.
import {createHash} from 'node:crypto'
import {existsSync,mkdirSync,mkdtempSync,readFileSync,renameSync,rmSync,writeFileSync} from 'node:fs'
import {execFileSync} from 'node:child_process'
import {dirname,join,resolve} from 'node:path'
import {fileURLToPath} from 'node:url'
import {parseArgs} from 'node:util'
import {find,names} from './look/rigs.mjs'
import {baked,inside,meshes,pose,poses} from './look/mesh.mjs'
import {caption,png} from './look/image.mjs'

const began=performance.now()
const {values:flag,positionals:[id]}=parseArgs({allowPositionals:true,options:{
  view:{type:'string',default:'sheet'},joint:{type:'string'},lod:{type:'string',default:'0'},pose:{type:'string'},
  size:{type:'string',default:'900'},out:{type:'string'},lineup:{type:'string'},list:{type:'boolean'},cast:{type:'boolean'},raw:{type:'boolean'}}})
if(flag.list) { console.log((await names()).join('\n')); process.exit() }
if(!id && !flag.lineup) throw Error('Name a rig, or use --lineup a,b,c or --list')
const size=Number(flag.size),lod=Number(flag.lod)
if(!(size>=200 && size<=2400)) throw Error('Use --size 200..2400')
if(![0,1,2].includes(lod)) throw Error('Use --lod 0, 1 or 2')
if(flag.pose && !poses.includes(flag.pose)) throw Error('Use --pose '+poses.join(', '))

const work=fileURLToPath(new URL('../Dist/look/',import.meta.url))
function program() {
  const source=fileURLToPath(new URL('look/render.cpp',import.meta.url))
  const binary=join(work,'render-'+createHash('sha1').update(readFileSync(source)).digest('hex').slice(0,10))
  if(!existsSync(binary)) {
    mkdirSync(work,{recursive:true})
    // Several artists may land here at once. Only a finished build is renamed.
    const partial=`${binary}.${process.pid}`
    execFileSync(process.env.CXX||'c++',['-std=c++17','-O2','-ffast-math','-pthread',source,'-o',partial],{stdio:'inherit'})
    renameSync(partial,binary)
  }
  return binary
}

async function subject(name,lod) {
  const joints=pose(flag.cast?await baked(name,lod,flag.joint):await meshes(await find(name),lod,flag.joint,flag.raw),flag.pose)
  const total=[0,1,2].map(n=>joints.reduce((s,j)=>s+(j.tris[n]??j.tris.at(-1)),0))
  console.log(`${name}: ${total.map((n,i)=>`LOD${i} ${n.toLocaleString('en')}`).join(', ')} triangles in ${joints.length} joints`)
  const loose=joints.filter(j=>j.loose).map(j=>j.id)
  if(!flag.raw && loose.length) console.log(`  swept or drawn from parts: ${loose.join(' ')}`)
  for(const j of joints) {
    const share=inside(j.mesh)
    if(share>.01) console.log(`  WARNING ${j.id}: ${(share*100).toFixed(1)}% of triangles face inwards and vanish in game`)
    if(!j.mesh.pos.every(Number.isFinite)) console.log(`  WARNING ${j.id}: broken vertex positions`)
  }
  return {name,joints,tris:total[lod]}
}

// Extent of a set of joints on a camera's screen axes, in metres.
function extent(joints,azimuth,pitch) {
  const [ca,sa,cp,sp]=[Math.cos(azimuth),Math.sin(azimuth),Math.cos(pitch),Math.sin(pitch)]
  const lo=[1e9,1e9,1e9],hi=[-1e9,-1e9,-1e9]
  for(const {mesh:{pos}} of joints) for(let i=0;i<pos.length;i+=3) {
    const [x,y,z]=[pos[i],pos[i+1],pos[i+2]]
    const q=[x*ca-z*sa,y*cp-(x*sa+z*ca)*sp,y*sp+(x*sa+z*ca)*cp]
    for(let k=0;k<3;k++) { lo[k]=Math.min(lo[k],q[k]); hi[k]=Math.max(hi[k],q[k]) }
  }
  const [u,v,w]=lo.map((a,k)=>(a+hi[k])/2)
  return {w:hi[0]-lo[0],h:hi[1]-lo[1],at:[u*ca-v*sa*sp+w*sa*cp,v*cp+w*sp,-u*sa-v*ca*sp+w*ca*cp]}
}
const deg=Math.PI/180
const angles={three:[36,9],front:[0,5],side:[90,5],back:[180,7],iso:[45,37],face:[17,3]}

const list=[],views=[],notes=[]
// Game pixels per metre: 24 m across 1280 at the default zoom, 8.5 m closest.
const normal=1280/24,closest=1280/8.5
function shoot(range,joints,angle,[x,y,w,h],{scale=0,fit=1,label=angle}={}) {
  const [azimuth,pitch]=angles[angle].map(v=>v*deg), iso=angle==='iso'
  const box=extent(joints,azimuth,pitch), room=(iso?.8:.87)*fit
  const scaled=scale||Math.min(w*room/box.w,h*room/box.h)
  // A long lens. The game camera is orthographic.
  const distance=iso?0:Math.max(box.w,box.h,.2)*6
  views.push({rect:[x,y,w,h],range,spin:iso?0:1,camera:[...box.at,azimuth,pitch,scaled,distance]})
  if(label) notes.push([x+12,y+h-24,label])
}
function add(joints) {
  const range=[list.length,joints.length]
  list.push(...joints.map(j=>j.mesh))
  return range
}

let W,H
if(flag.lineup) {
  const cast=[]
  for(const entry of flag.lineup.split(',').filter(Boolean)) {
    const [name,level=lod]=entry.split(':')
    cast.push({...await subject(name,Number(level)),name:entry})
  }
  const cell=Math.min(Math.round(size*.62),Math.floor(2400/cast.length)),strip=Math.round(size*.26)
  W=cell*cast.length; H=size
  const boxes=cast.map(c=>extent(c.joints,angles.three[0]*deg,angles.three[1]*deg))
  // One scale for everybody, so relative heights read true.
  const scale=Math.min(...boxes.map(b=>Math.min(cell*.88/b.w,(H-strip)*.84/b.h)))
  cast.forEach((c,i)=>{
    const range=add(c.joints)
    shoot(range,c.joints,'three',[i*cell,0,cell,H-strip],{scale,label:c.name})
    // Feet share a line instead of each figure floating at its own centre.
    const lift=(boxes[i].h/2)-((H-strip)*.42)/scale
    views.at(-1).camera[1]+=-lift
    shoot(range,c.joints,'iso',[i*cell,H-strip,cell,strip],{scale:normal*2,label:i?'':'game x2'})
  })
} else {
  let {name,joints,tris}=await subject(id,lod)
  const face=joints.filter(j=>j.id==='head' || j.parent==='head')
  if(flag.view==='face' && face.length) joints=face
  const all=add(joints)
  if(flag.view!=='sheet') {
    if(!angles[flag.view]) throw Error('Unknown view '+flag.view)
    W=H=size
    shoot(all,joints,flag.view,[0,0,W,H],{label:''})
  } else {
    H=size; W=Math.round(size*16/9)
    const wide=Math.round(W*.36),half=Math.round(H/2),third=Math.floor((W-wide)/3)
    shoot(all,joints,'three',[0,0,wide,H])
    // One scale across the turnaround.
    const scale=Math.min(...['front','side','back'].map(a=>{
      const box=extent(joints,...angles[a].map(v=>v*deg))
      return Math.min(third*.9/box.w,half*.84/box.h)
    }))
    ;['front','side','back'].forEach((a,i)=>shoot(all,joints,a,[wide+i*third,0,i===2?W-wide-2*third:third,half],{scale}))
    const split=face.length && !flag.joint?Math.round((W-wide)*.56):0
    if(split) shoot(add(face),face,'face',[wide,half,split,H-half],{fit:1.08})
    const rest=[wide+split,half,W-wide-split,H-half]
    shoot(all,joints,'iso',rest,{scale:flag.joint?0:closest*size/900,label:'game close'})
    const chip=Math.round(size*.15)
    if(!flag.joint) shoot(all,joints,'iso',[W-chip,H-chip,chip,chip],{scale:normal,label:''})
    notes.push([12,12,`${name} LOD${lod} ${tris} tris`])
  }
}

const bytes=a=>Buffer.from(a.buffer,a.byteOffset,a.byteLength)
const typed=(Type,a)=>bytes(a instanceof Type?a:Type.from(a))
const scene=[bytes(Int32Array.of(W,H,list.length,views.length))]
for(const m of list) scene.push(bytes(Uint32Array.of(m.pos.length/3,m.idx.length)),
  typed(Float32Array,m.pos),typed(Float32Array,m.nrm),typed(Float32Array,m.flow),typed(Float32Array,m.cm),
  typed(Uint8Array,m.rgba),typed(Uint8Array,m.attr),typed(Uint32Array,m.idx))
for(const v of views) scene.push(bytes(Int32Array.of(...v.rect,...v.range,v.spin)),bytes(Float32Array.from(v.camera)))
const tool=program(),box=mkdtempSync(join(work,'run-'))
let image
try {
  writeFileSync(join(box,'scene'),Buffer.concat(scene))
  execFileSync(tool,[join(box,'scene'),join(box,'rgb')],{stdio:'inherit'})
  image=readFileSync(join(box,'rgb'))
} finally { rmSync(box,{recursive:true,force:true}) }
for(const [x,y,text] of notes) caption(image,W,x,y,text)
const out=resolve(flag.out||join(work,`${(flag.lineup||id).replace(/[^\w-]+/g,'_')}${flag.joint?'-'+flag.joint:''}${flag.view==='sheet'?'':'-'+flag.view}.png`))
mkdirSync(dirname(out),{recursive:true})
writeFileSync(out,png(image,W,H))
console.log(`${out}  ${W}x${H}, ${((performance.now()-began)/1000).toFixed(1)}s`)
