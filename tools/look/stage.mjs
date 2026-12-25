// Shared by the tools that print finished pictures of the baked cast.
import {createHash} from 'node:crypto'
import {existsSync,mkdirSync,mkdtempSync,readFileSync,renameSync,rmSync,writeFileSync} from 'node:fs'
import {execFileSync} from 'node:child_process'
import {join} from 'node:path'
import {fileURLToPath} from 'node:url'

const work=fileURLToPath(new URL('../../Dist/look/',import.meta.url))
const source=fileURLToPath(new URL('render.cpp',import.meta.url))
const bytes=a=>Buffer.from(a.buffer,a.byteOffset,a.byteLength)
const typed=(Type,a)=>bytes(a instanceof Type?a:Type.from(a))

function renderer() {
  const tool=join(work,'render-'+createHash('sha1').update(readFileSync(source)).digest('hex').slice(0,10))
  if(!existsSync(tool)) {
    mkdirSync(work,{recursive:true})
    const partial=`${tool}.${process.pid}`
    execFileSync(process.env.CXX||'c++',['-std=c++17','-O2','-ffast-math','-pthread',source,'-o',partial],{stdio:'inherit'})
    renameSync(partial,tool)
  }
  return tool
}

// Width, height and centre of some meshes as a camera sees them, in metres.
export function measure(meshes,azimuth,pitch) {
  const [ca,sa,cp,sp]=[Math.cos(azimuth),Math.sin(azimuth),Math.cos(pitch),Math.sin(pitch)]
  const lo=[1e9,1e9,1e9],hi=[-1e9,-1e9,-1e9]
  for(const {pos} of meshes) for(let i=0;i<pos.length;i+=3) {
    const [x,y,z]=[pos[i],pos[i+1],pos[i+2]]
    const q=[x*ca-z*sa,y*cp-(x*sa+z*ca)*sp,y*sp+(x*sa+z*ca)*cp]
    for(let k=0;k<3;k++) { lo[k]=Math.min(lo[k],q[k]); hi[k]=Math.max(hi[k],q[k]) }
  }
  const [u,v,w]=lo.map((a,k)=>(a+hi[k])/2)
  return {w:hi[0]-lo[0],h:hi[1]-lo[1],at:[u*ca-v*sa*sp+w*sa*cp,v*cp+w*sp,-u*sa-v*ca*sp+w*ca*cp]}
}

// Each view is {rect:[x,y,w,h], range:[first,count], spin, at, azimuth, pitch,
// scale, distance}. Spin 2 and 3 drop the snow for flat black and white.
export function draw(W,H,meshes,views) {
  const scene=[bytes(Int32Array.of(W,H,meshes.length,views.length))]
  for(const m of meshes) scene.push(bytes(Uint32Array.of(m.pos.length/3,m.idx.length)),
    typed(Float32Array,m.pos),typed(Float32Array,m.nrm),typed(Float32Array,m.flow),typed(Float32Array,m.cm),
    typed(Uint8Array,m.rgba),typed(Uint8Array,m.attr),typed(Uint32Array,m.idx))
  for(const v of views) scene.push(bytes(Int32Array.of(...v.rect,...v.range,v.spin??1)),
    bytes(Float32Array.of(...v.at,v.azimuth,v.pitch,v.scale,v.distance||0)))
  const tool=renderer(),box=mkdtempSync(join(work,'stage-'))
  try {
    writeFileSync(join(box,'scene'),Buffer.concat(scene))
    execFileSync(tool,[join(box,'scene'),join(box,'rgb')],{stdio:'inherit'})
    return readFileSync(join(box,'rgb'))
  } finally { rmSync(box,{recursive:true,force:true}) }
}

// Turned about the vertical through its own origin, then stood somewhere.
export function stand(m,yaw,[x,y,z]) {
  const c=Math.cos(yaw),s=Math.sin(yaw)
  const turn=(a,by=[0,0,0])=>{
    const out=new Float32Array(a.length)
    for(let i=0;i<a.length;i+=3) out.set([c*a[i]+s*a[i+2]+by[0],a[i+1]+by[1],c*a[i+2]-s*a[i]+by[2]],i)
    return out
  }
  return {...m,pos:turn(m.pos,[x,y,z]),nrm:turn(m.nrm),flow:turn(m.flow)}
}
