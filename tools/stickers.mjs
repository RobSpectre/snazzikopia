// The die-cut stickers in the Snazzidex, shops, speech tags and help pages.
// node tools/stickers.mjs [--out file.png]
// Every one is a picture of the baked Content/Data/Cast.bin, so run this after
// a bake that changes a character. SnazStickers.inl names the cells in order.
import {writeFileSync} from 'node:fs'
import {resolve} from 'node:path'
import {fileURLToPath} from 'node:url'
import {parseArgs} from 'node:util'
import {staff} from '../src/staff.js'
import {axles} from '../src/vehicles.js'
import {baked,pose} from './look/mesh.mjs'
import {png} from './look/image.mjs'
import {draw,measure,stand} from './look/stage.mjs'

const {values:flag}=parseArgs({options:{out:{type:'string'}}})
const friends=['rave','abra','beetel','basq','boaty','doc']
// [rig, only the head, degrees round, degrees down]
const cells=[
  ...['hero','rob','fleur','molly','ada','spook','obsidian',...friends].map(id=>[id,true,id==='spook'?14:18,4]),
  ...friends.map(id=>[id,false,24,8]),
  ...['snow','encore','gala'].map(id=>['hero-'+id,false,24,6]),
  ...['prius','amg','combine'].map(id=>['car/'+id+'-0',false,52,17]),
  ...staff().map(a=>[a.id,true,18,4])
]
const Columns=5,Cell=256,Over=2,room=Cell*Over, rows=Math.ceil(cells.length/Columns)

async function subject([id,head]) {
  if(id.startsWith('car/')) {
    const kind=id.slice(4,-2),[body]=await baked(id),[wheel]=await baked(`car/${kind}-wheel`)
    // Stored nose first along Unreal's +X, with one wheel for all four.
    return [stand(body.mesh,Math.PI,[0,0,0]),...axles[kind].map(([x,y,z])=>stand(wheel.mesh,Math.PI,[-y/100,z/100,x/100]))]
  }
  let joints=pose(await baked(id))
  if(id.startsWith('hero-')) {
    // The shop swaps an outfit's meshes onto her own joints.
    const hero=await baked('hero'),at=j=>hero.find(h=>h.id===j.id)?.pivot||[0,0,0]
    joints=joints.map(j=>({...j,mesh:{...j.mesh,pos:j.mesh.pos.map((v,i)=>v+at(j)[i%3])}}))
  }
  return joints.filter(j=>!head || j.id==='head' || j.parent==='head').map(j=>j.mesh)
}

const meshes=[],views=[],W=Columns*room,H=rows*room
for(const [n,cell] of cells.entries()) {
  const mine=await subject(cell),range=[meshes.length,mine.length]
  const [azimuth,pitch]=[cell[2],cell[3]].map(v=>v*Math.PI/180),{w,h,at}=measure(mine,azimuth,pitch)
  meshes.push(...mine)
  const [x,y]=[n%Columns*room,Math.floor(n/Columns)*room],view={range,at,azimuth,pitch,scale:room*.88/Math.max(w,h)}
  // Once on black, once on white.
  views.push({...view,rect:[x,y,room,room],spin:2},{...view,rect:[x,y+H,room,room],spin:3})
}
const shot=draw(W,H*2,meshes,views)

const linear=Float32Array.from({length:256},(_,i)=>(i/255)<=.04045?i/255/12.92:((i/255+.055)/1.055)**2.4)
const encode=v=>Math.round(255*Math.min(1,Math.max(0,v<=.0031308?v*12.92:1.055*v**(1/2.4)-.055)))
const matte=new Float32Array(W*H)
for(let k=0;k<W*H;k++) {
  let gap=0
  for(let j=0;j<3;j++) gap+=linear[shot[(W*H+k)*3+j]]-linear[shot[k*3+j]]
  matte[k]=1-gap/3
}
// An ivory border, as if cut from sticker paper just outside the figure.
const Border=6.5*Over,reach=Math.ceil(Border),brush=[]
for(let y=-reach;y<=reach;y++) for(let x=-reach;x<=reach;x++) {
  const a=Math.min(1,Border+.5-Math.hypot(x,y))
  if(a>0) brush.push([x,y,a])
}
const paper=new Float32Array(W*H)
for(let y=0;y<H;y++) for(let x=0;x<W;x++) {
  const a=matte[y*W+x]
  if(a<.02) continue
  // Open interiors are already covered, so only the rim needs the brush.
  if(x&&y&&x<W-1&&y<H-1 && Math.min(matte[y*W+x-1],matte[y*W+x+1],matte[(y-1)*W+x],matte[(y+1)*W+x])>.99) { paper[y*W+x]=1; continue }
  const [cx,cy]=[Math.floor(x/room)*room,Math.floor(y/room)*room]
  for(const [u,v,b] of brush) {
    const [p,q]=[x+u,y+v]
    if(p<cx||q<cy||p>=cx+room||q>=cy+room) continue
    if(paper[q*W+p]<a*b) paper[q*W+p]=a*b
  }
}
const ivory=[255,246,222].map(v=>linear[v]),out=Buffer.alloc(W/Over*H/Over*4)
for(let y=0;y<H/Over;y++) for(let x=0;x<W/Over;x++) {
  const sum=[0,0,0,0]
  for(let v=0;v<Over;v++) for(let u=0;u<Over;u++) {
    const k=(y*Over+v)*W+x*Over+u,a=Math.min(1,Math.max(0,matte[k]))
    for(let j=0;j<3;j++) sum[j]+=linear[shot[k*3+j]]+ivory[j]*Math.max(0,paper[k]-a)
    sum[3]+=Math.max(paper[k],a)
  }
  const at=(y*W/Over+x)*4
  // Printed a little brighter than the night they were photographed in.
  for(let j=0;j<3;j++) out[at+j]=encode((sum[j]/Math.max(1e-4,sum[3]))**.88*1.06)
  out[at+3]=Math.round(255*sum[3]/Over**2)
}
const file=resolve(flag.out||fileURLToPath(new URL('../Content/Data/Art/Stickers.png',import.meta.url)))
writeFileSync(file,png(out,W/Over,H/Over,4))
console.log(`${file}  ${W/Over}x${H/Over}, ${cells.length} stickers`)
