// The pictures of the building pieces in the handpurse and on the belt.
// node tools/pieces.mjs [--out file.png] [--only id,id] [--cell 144]
// Every one is made from the baked City.json and Cast.bin, so run this after a
// bake that changes a piece. Cell n is the nth entry of city.blocks followed by
// city.kits, 16 to a row. Two more cells follow: an open tin, and the wet paint
// in it, which the game lays over the tin in any color. The Boutique has none.
import {readFileSync,writeFileSync} from 'node:fs'
import {createHash} from 'node:crypto'
import {resolve} from 'node:path'
import {fileURLToPath} from 'node:url'
import {parseArgs} from 'node:util'
import {crc32} from 'node:zlib'
import {finishes} from '../src/finishes.js'
import {finishId} from '../src/world/surfaces.js'
import {prop} from '../src/props.js'
import {baked,meshes as sculpted} from './look/mesh.mjs'
import {png} from './look/image.mjs'
import {draw,measure,stand} from './look/stage.mjs'

const {values:flag}=parseArgs({options:{out:{type:'string'},only:{type:'string'},cell:{type:'string',default:'144'}}})
const city=JSON.parse(readFileSync(new URL('../Content/Data/City.json',import.meta.url),'utf8'))
const Cell=Number(flag.cell),Over=2,room=Cell*Over,Columns=16
// From the south-east and above, the way she sees them on the street.
const azimuth=34*Math.PI/180,pitch=32*Math.PI/180
const [ca,sa,cp,sp]=[Math.cos(azimuth),Math.sin(azimuth),Math.cos(pitch),Math.sin(pitch)]

const surface=new Map(Object.keys(finishes).map(name=>[finishId(name),finishes[name]]))
// Finishes the sculptor's own shading knows.
const detail=new Map([[2,2],[3,3],[4,4],[5,5],[6,6]])
const squared=hex=>[1,3,5].map(i=>(parseInt(hex.slice(i,i+2),16)/255)**2)
const byte=v=>Math.round(255*Math.sqrt(Math.min(1,Math.max(0,v))))

// One face of a box, cut into tiles that each take the average of the pattern
// under them. u runs to the right and v up, as in src/finishes.js.
const sides=[
  [[0,1,0],[1,0,0],[0,0,-1]],[[0,0,1],[1,0,0],[0,1,0]],[[1,0,0],[0,0,-1],[0,1,0]],
  [[0,-1,0],[1,0,0],[0,0,1]],[[0,0,-1],[-1,0,0],[0,1,0]],[[-1,0,0],[0,0,1],[0,1,0]]]
function boxes(parts,grain) {
  const pos=[],nrm=[],flow=[],cm=[],rgba=[],attr=[],idx=[]
  for(const [N,E,Up,dN,dE,dU,color,glow,ry=0,rz=0,,finish=0] of parts) {
    const size=[dE,dU,dN],at=[E,Up,-N],base=squared(color)
    const [cz,sz,cy,sy]=[Math.cos(rz),Math.sin(rz),Math.cos(ry),Math.sin(ry)]
    const turn=([x,y,z])=>{const u=x*cz-y*sz,v=x*sz+y*cz; return [u*cy+z*sy,v,z*cy-u*sy]}
    for(const [n,U,V] of sides) {
      const span=axis=>Math.abs(axis[0])*size[0]+Math.abs(axis[1])*size[1]+Math.abs(axis[2])*size[2]
      const [w,h,deep]=[span(U),span(V),span(n)]
      // The game veins a large slab of marble or ice and brushes a sheet of steel.
      const slab=(finish===5||finish===6)&&Math.min(w,h)>40
      const drawn=glow||detail.has(finish)&&!slab?null:surface.get(finish)
      // A lip of light runs around every box, so plain paint has an edge too.
      const cuts=length=>{
        const lip=Math.min(1.6,length*.2),inner=length-2*lip,count=drawn?Math.max(1,Math.round(inner/grain)):1
        return [-length/2,...Array.from({length:count+1},(_,i)=>-inner/2+inner*i/count),length/2]
      }
      const [us,vs]=[cuts(w),cuts(h)]
      for(let j=0;j+1<vs.length;j++) for(let i=0;i+1<us.length;i++) {
        const rim=i===0||j===0||i+2===us.length||j+2===vs.length
        let c=[0,0,0],fuzz=0,metal=0,shine=0
        if(drawn) for(const p of [.25,.75]) for(const q of [.25,.75]) {
          const s=drawn(us[i]+(us[i+1]-us[i])*p,vs[j]+(vs[j+1]-vs[j])*q,base,w,h)
          c=c.map((v,k)=>v+Math.max(0,s.c[k])/4); fuzz+=(s.fuzz||0)/4; metal+=(s.metal||0)/4; shine+=(s.shine||0)/4
        }
        else c=base
        if(rim && !glow) c=c.map(v=>v*1.16+.004)
        const first=pos.length/3
        for(const [a,b] of [[i,j],[i+1,j],[i+1,j+1],[i,j+1]]) {
          pos.push(...turn([0,1,2].map(k=>U[k]*us[a]+V[k]*vs[b]+n[k]*deep/2)).map((v,k)=>(v+at[k])/100))
          nrm.push(...turn(n)); flow.push(0,0,0); cm.push(us[a],vs[b]); rgba.push(...c.map(byte),255)
          attr.push(Math.round((glow?2.6:.16)/4*255),204,Math.round(255*fuzz),detail.get(finish)||(metal>.5?5:shine>.5?6:0))
        }
        idx.push(first,first+1,first+2,first,first+2,first+3)
      }
    }
  }
  return {pos,nrm,flow,cm,rgba,attr,idx}
}

const moved=(m,k,[x,y,z])=>({...m,pos:Float32Array.from(m.pos,(v,i)=>v*k+[x,y,z][i%3])})
const seen=new Map()
async function piece(block,grain) {
  const key=block.id+'/'+grain
  if(!seen.has(key)) seen.set(key,(async()=>{
    if(!block.mesh) return [boxes(block.parts,grain)]
    const [N,E,Up]=(block.at||[0,0,0]).map(v=>v/100)
    return (await baked(block.mesh)).map(j=>moved(j.mesh,block.scale||1,[E,Up,-N]))
  })())
  return seen.get(key)
}
async function kit({members}) {
  const all=[]
  for(const [id,n,e,level,turn] of members)
    for(const mesh of await piece(city.blocks.find(b=>b.id===id),7)) all.push(stand(mesh,-turn*Math.PI/2,[e,level/2,-n]))
  return all
}

const steel={detail:'metal',rough:.35},glossy={detail:'gloss',rough:.3}
const around=(degrees,r)=>[r*Math.sin(degrees*Math.PI/180),r*Math.cos(degrees*Math.PI/180)]
const tin=()=>[prop('paint-tin',1400,({post})=>{
  post(0,.02,0,.68,.33,'#c9d3e4',{...steel,k:.01}); post(0,0,0,.05,.352,'#aab6cc',{...steel,k:.01}); post(0,.665,0,.05,.352,'#dfe7f3',{...steel,k:.01})
}),prop('paint-wet',1800,({b,post})=>{
  post(0,.15,0,.36,.343,'#ffffff',{...glossy,k:.004}); post(0,.69,0,.04,.30,'#ffffff',{...glossy,k:.02})
  for(const [at,long,r] of [[4,.30,.048],[17,.19,.036],[58,.24,.044]]) {
    const [x,z]=around(at,.345)
    b(x,.715-long/2,z,2*r,long,2*r,'#ffffff',false,0,0,'oval',{...glossy,k:.03})
    const [u,v]=around(at,.31)
    b(u,.71,v,2.6*r,.07,2.6*r,'#ffffff',false,0,0,'oval',{...glossy,k:.03})
  }
})]
const paint={id:'paint-tin',mesh:'paint'},wet={id:'paint-wet',mesh:'paint',wet:true}
async function pot() {
  const [a,b]=await Promise.all(tin().map(async rig=>(await sculpted(rig)).map(j=>j.mesh)))
  const dry=b.map(m=>({...m,rgba:Uint8Array.from(m.rgba,(v,i)=>i%4<3?0:v)}))
  return {wet:[...a,...b],dry:[...a,...dry]}
}

const wanted=flag.only?.split(',')
const cells=[...city.blocks,...city.kits,paint,wet].filter(b=>!wanted||wanted.includes(b.id))
const columns=Math.min(Columns,cells.length),W=columns*room,H=Math.ceil(cells.length/columns)*room
const meshes=[],views=[],floors=[],open=await pot()
for(const [n,cell] of cells.entries()) {
  const mine=cell.mesh==='paint'?open.wet:cell.members?await kit(cell):await piece(cell,2),range=[meshes.length,mine.length]
  const {w,h,at}=measure(mine,azimuth,pitch)
  meshes.push(...mine)
  // A cube fills its cell. Small things come closer, but still look small.
  const fit=room*.9/Math.max(w,h),scale=cell.members?fit:Math.min(fit,room*.86)
  const [x,y]=[n%columns*room,Math.floor(n/columns)*room],view={range,at,azimuth,pitch,scale}
  // Once on black, once on white.
  views.push({...view,rect:[x,y,room,room],spin:2},{...view,rect:[x,y+H,room,room],spin:3})
  if(cell.wet) {
    // Once white and once black instead, and what changes is the paint.
    Object.assign(views.at(-1),{range:[meshes.length,open.dry.length],spin:2})
    meshes.push(...open.dry)
  }
  // Where it touches the ground, for the shadow it stands in.
  let low=1e9
  for(const m of mine) for(let i=1;i<m.pos.length;i+=3) low=Math.min(low,m.pos[i])
  const foot=[1e9,-1e9,1e9,-1e9]
  for(const m of mine) for(let i=0;i<m.pos.length;i+=3) if(m.pos[i+1]<low+.05) {
    foot[0]=Math.min(foot[0],m.pos[i]); foot[1]=Math.max(foot[1],m.pos[i])
    foot[2]=Math.min(foot[2],m.pos[i+2]); foot[3]=Math.max(foot[3],m.pos[i+2])
  }
  // Boxes stand square on the floor. Most sculpts are rounder than that.
  floors.push({low,foot,at,scale,round:!!cell.mesh})
}
const shot=draw(W,H*2,meshes,views)

const linear=Float32Array.from({length:256},(_,i)=>(i/255)<=.04045?i/255/12.92:((i/255+.055)/1.055)**2.4)
const encode=v=>Math.round(255*Math.min(1,Math.max(0,v<=.0031308?v*12.92:1.055*v**(1/2.4)-.055)))
// The moon outside is blue and the paper she reads this on is not.
const plum=[.030,.008,.030],print=[1.20,1.12,.98]
function shadow(n,x,y) {
  const {low,foot,at,scale,round}=floors[n]
  const X=(x+.5-room/2)/scale+at[0]*ca-at[2]*sa
  const Y=(room/2-y-.5)/scale+at[1]*cp-(at[0]*sa+at[2]*ca)*sp
  const back=(low*cp-Y)/sp,[px,pz]=[X*ca+back*sa,back*ca-X*sa]
  const half=[(foot[1]-foot[0])/2,(foot[3]-foot[2])/2],off=[Math.abs(px-foot[0]-half[0]),Math.abs(pz-foot[2]-half[1])]
  const gap=round?Math.max(0,(((off[0]/half[0])**3+(off[1]/half[1])**3)**(1/3)-1)*Math.min(...half)):
    Math.hypot(...off.map((v,k)=>Math.max(0,v-half[k])))
  // Gone before the edge of the cell.
  const edge=Math.min(1,Math.min(x,y,room-1-x,room-1-y)/(room*.07))
  return .42*Math.exp(-((gap/.085)**2))*edge
}
const out=Buffer.alloc(W/Over*H/Over*4)
for(let y=0;y<H/Over;y++) for(let x=0;x<W/Over;x++) {
  const n=Math.floor(y/Cell)*columns+Math.floor(x/Cell)
  if(n>=cells.length) continue
  const sum=[0,0,0,0]
  for(let v=0;v<Over;v++) for(let u=0;u<Over;u++) {
    const [p,q]=[x*Over+u,y*Over+v],k=q*W+p
    let clear=0
    if(cells[n].wet) {
      for(let j=0;j<3;j++) clear+=(linear[shot[k*3+j]]-linear[shot[(W*H+k)*3+j]])/3
      const over=Math.min(1,Math.max(0,clear*5))
      for(let j=0;j<3;j++) sum[j]+=over*linear[shot[k*3+j]]**.7*print[j]
      sum[3]+=over
      continue
    }
    for(let j=0;j<3;j++) clear+=linear[shot[(W*H+k)*3+j]]-linear[shot[k*3+j]]
    clear=Math.min(1,Math.max(0,clear/3))
    const dark=clear>.004?clear*shadow(n,p%room,q%room):0
    for(let j=0;j<3;j++) sum[j]+=linear[shot[k*3+j]]**.86*print[j]+plum[j]*dark
    sum[3]+=1-clear+dark
  }
  const at=(y*W/Over+x)*4
  for(let j=0;j<3;j++) out[at+j]=encode(sum[j]/Math.max(1e-4,sum[3]))
  out[at+3]=Math.round(255*sum[3]/Over**2)
}

// The shelf shows them a little smaller than this, which softens them.
const crisp=Buffer.from(out),across=W/Over,down=H/Over
for(let y=1;y<down-1;y++) for(let x=1;x<across-1;x++) {
  const at=(y*across+x)*4
  if(out[at+3]<250) continue
  for(let j=0;j<3;j++) {
    let near=0,weight=0
    for(const k of [at-4,at+4,at-across*4,at+across*4]) if(out[k+3]>=250) { near+=out[k+j]; weight++ }
    if(weight) crisp[at+j]=Math.min(255,Math.max(0,out[at+j]+.55*(out[at+j]-near/weight)))
  }
}

// The order travels in the file, so that a test can tell an old sheet.
const order=createHash('sha1').update(cells.filter(c=>c!==paint&&c!==wet).map(c=>c.id).join(' ')).digest('hex')
const file=png(crisp,across,down,4),note=Buffer.from('tEXtOrder\0'+order,'latin1'),chunk=Buffer.alloc(note.length+8)
chunk.writeUInt32BE(note.length-4); note.copy(chunk,4); chunk.writeUInt32BE(crc32(note),note.length+4)
const path=resolve(flag.out||fileURLToPath(new URL('../Content/Data/Art/Pieces.png',import.meta.url)))
// The end marker is the last twelve bytes.
writeFileSync(path,Buffer.concat([file.subarray(0,-12),chunk,file.subarray(-12)]))
console.log(`${path}  ${W/Over}x${H/Over}, ${cells.length} pictures, ${(file.length/1e6).toFixed(1)} MB`)
