// Turns a rig into triangles in authoring space (metres, +Y up, facing +Z).
// Sculpted joints come from src/sculpt. Joints that stay as parts, such as
// the cats' bending tails, use the same shapes as SnazMeshBatch.h.
import {readFileSync} from 'node:fs'
import {fileURLToPath} from 'node:url'
import {masked} from '../../src/forms.js'

const cache=fileURLToPath(new URL('../../Dist/look/sculpted',import.meta.url))

const details=['none','fur','knit','denim','leather','metal','gloss']
const hex=c=>[1,3,5].map(i=>parseInt(c.slice(i,i+2),16))
const unit=a=>{const d=Math.hypot(...a)||1; return a.map(v=>v/d)}
const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]]

function builder() {
  const pos=[],nrm=[],flow=[],rgba=[],attr=[],idx=[]
  return {pos,nrm,flow,rgba,attr,idx,
    vertex(p,n,color,glow,rough=.8,fuzz=0,detail=0,along=[0,0,0]) {
      pos.push(...p); nrm.push(...unit(n)); flow.push(...along); rgba.push(...color,255)
      attr.push(Math.round((glow?2.6:.16)/4*255),rough*255,fuzz*255,detail)
      return pos.length/3-1
    }}
}

function solid(out,p) {
  const H=[p.w/2,p.h/2,p.d/2], color=hex(p.color)
  const cz=Math.cos(p.rz||0),sz=Math.sin(p.rz||0),cy=Math.cos(p.ry||0),sy=Math.sin(p.ry||0)
  const turn=([x,y,z])=>{const u=x*cz-y*sz,v=x*sz+y*cz; return [u*cy+z*sy,v,z*cy-u*sy]}
  const put=(v,n)=>out.vertex(turn(v.map((a,i)=>a*H[i])).map((a,i)=>a+[p.x,p.y,p.z][i]),turn(n.map((a,i)=>a/H[i])),
    color,p.glow,p.rough??.8,p.fuzz??0,Math.max(0,details.indexOf(p.detail)))
  if(!p.shape || p.shape==='box') {
    for(let i=0;i<3;i++) for(const s of [-1,1]) {
      const n=[0,0,0],a=[0,0,0],b=[0,0,0]; n[i]=s; a[(i+1)%3]=s; b[(i+2)%3]=1
      const v=[[-1,-1],[1,-1],[1,1],[-1,1]].map(([u,w])=>put(n.map((c,k)=>c+a[k]*u+b[k]*w),n))
      out.idx.push(v[0],v[1],v[2],v[0],v[2],v[3])
    }
    return
  }
  const pipe=p.shape==='tube',cone=p.shape==='cone',soft=p.shape==='soft',lock=p.shape==='lock'
  const around=28,rings=pipe||cone?1:14
  const smooth=a=>Math.abs(a)<1e-6?0:soft?Math.sign(a)*Math.sqrt(Math.abs(a)):a
  const grid=[]
  for(let j=0;j<=rings;j++) {
    const v=Math.PI*(j/rings-.5),r=cone?(j?0:1):pipe?1:Math.cos(v)
    grid.push(Array.from({length:around},(_,i)=>{
      const u=i*2*Math.PI/around,c=Math.cos(u),s=Math.sin(u)
      let q=[smooth(Math.sin(v)),smooth(r*c),smooth(r*s)], n=soft?q.map(a=>a**3):[...q]
      if(lock) {
        const t=.5*(1+q[0]),root=Math.sqrt(6.75*t),radius=root*(1-t)
        q=[q[0],c*radius+1.36*t*(1-t),s*radius]
        n=j?[-.5*(1.36*(1-2*t)*c+3.375*(1-3*t)/root),c,s]:[-1,0,0]
      }
      if(pipe) n[0]=0
      if(cone) n=[.5,c,s]
      return put(q,n)
    }))
  }
  for(let j=0;j<rings;j++) for(let i=0;i<around;i++) {
    const k=(i+1)%around,[a,b,c,d]=[grid[j][i],grid[j][k],grid[j+1][k],grid[j+1][i]]
    out.idx.push(a,b,c,a,c,d)
  }
  if(pipe||cone) for(const s of cone?[-1]:[-1,1]) {
    const mid=put([s,0,0],[s,0,0])
    const rim=Array.from({length:around},(_,i)=>put([s,Math.cos(i*2*Math.PI/around),Math.sin(i*2*Math.PI/around)],[s,0,0]))
    for(let i=0;i<around;i++) out.idx.push(mid,...(s>0?[rim[i],rim[(i+1)%around]]:[rim[(i+1)%around],rim[i]]))
  }
}

// Mirrors SnazSweep: one skin through every sample. Tails are fur, coils scale.
function swept(out,parts,fur) {
  const at=parts.map(p=>[p.x,p.y,p.z]), around=20
  let side=[1,0,0]
  const grid=at.map((p,i)=>{
    const t=unit(at[Math.min(at.length-1,i+1)].map((v,k)=>v-at[Math.max(0,i-1)][k]))
    side=unit(side.map((v,k)=>v-t[k]*side.reduce((s,a,m)=>s+a*t[m],0)))
    const up=cross(t,side),r=parts[i].h/2
    return Array.from({length:around},(_,k)=>{
      const a=k*2*Math.PI/around,n=side.map((v,m)=>v*Math.cos(a)+up[m]*Math.sin(a))
      return out.vertex(p.map((v,m)=>v+n[m]*r),n,hex(parts[i].color),parts[i].glow,fur?.9:.8,fur?1:0,fur?1:0,t)
    })
  })
  for(let j=0;j+1<grid.length;j++) for(let i=0;i<around;i++) {
    const k=(i+1)%around
    out.idx.push(grid[j][i],grid[j][k],grid[j+1][k],grid[j][i],grid[j+1][k],grid[j+1][i])
  }
  for(const [ring,flip] of [[grid[0],true],[grid.at(-1),false]])
    for(let i=1;i+1<around;i++) out.idx.push(ring[0],...(flip?[ring[i+1],ring[i]]:[ring[i],ring[i+1]]))
}

function loose(joint) {
  const out=builder()
  const rope=joint.parts.length>30 && joint.parts.every(p=>p.shape==='tube'||p.shape==='oval')
  if(rope) swept(out,joint.parts,joint.id==='tail')
  else joint.parts.forEach(p=>solid(out,p))
  const at=(a,i)=>[-a[i*3+2],a[i*3],a[i*3+1]]
  const cm=Array.from({length:out.pos.length/3},(_,i)=>
    surface([joint.z-out.pos[i*3+2],out.pos[i*3]-joint.x,out.pos[i*3+1]-joint.y].map(v=>v*100),at(out.nrm,i),at(out.flow,i))).flat()
  return {...out,cm}
}

// Centimetres along the fur and across it, as M_Snaz measures them.
function surface(p,n,flow) {
  let t=flow.map((v,k)=>v-n[k]*(n[0]*flow[0]+n[1]*flow[1]+n[2]*flow[2]))
  if(t[0]**2+t[1]**2+t[2]**2<.05) t=Math.abs(n[2])<.9?[-n[1],n[0],0]:[1,0,0]
  t=unit(t)
  const across=cross(n,t)
  return [p[0]*t[0]+p[1]*t[1]+p[2]*t[2],p[0]*across[0]+p[1]*across[1]+p[2]*across[2]]
}

// Contract 1 vertices are UE centimetres from the joint pivot.
function fromUnreal(lod,pivot) {
  const n=lod.pos.length/3,pos=new Float32Array(n*3),nrm=new Float32Array(n*3),flow=new Float32Array(n*3),cm=new Float32Array(n*2)
  for(let i=0;i<n;i++) {
    const p=[lod.pos[i*3],lod.pos[i*3+1],lod.pos[i*3+2]]
    const [N,T]=[lod.nrm,lod.flow].map(a=>[a[i*4]/127,a[i*4+1]/127,a[i*4+2]/127])
    const facing=unit(N)
    pos.set([p[1]/100+pivot[0],p[2]/100+pivot[1],-p[0]/100+pivot[2]],i*3)
    nrm.set([facing[1],facing[2],-facing[0]],i*3)
    flow.set([T[1],T[2],-T[0]],i*3)
    cm.set(surface(p,facing,T),i*2)
  }
  return {pos,nrm,flow,cm,rgba:lod.rgba,attr:lod.attr,idx:lod.idx}
}

// Sculpts the whole rig over worker threads, or one joint within the budget
// it would get in the full figure. The cache only reuses unchanged plans.
async function sculpt(rig,only) {
  const root='../../src/sculpt/'
  const {bends,sculptCast,trim}=await import(root+'index.js')
  // Bending tails reach the game as sweeps, so draw them that way here.
  rig={...rig,joints:rig.joints.filter(j=>!bends(rig,j))}
  if(!only) {
    const [{joints}]=await sculptCast([rig],{cache})
    trim(cache,2500)
    return joints
  }
  const [{plan},{sculptJoint}]=await Promise.all([import(root+'plan.js'),import(root+'joint.js')])
  const planned=plan(rig)
  return planned.joints.flatMap((j,i)=>j.id===only || j.parent===only?[{id:j.id,lods:sculptJoint(planned,i,3)}]:[])
}

// Spare expressions are sculpted away from the face, so that they do not shade
// it. Worn, they hang from the same place as the head.
const worn=(id,pivot,head)=>masked(id) && head && Math.abs(pivot[2]-head[2])>1?[pivot[0],pivot[1],head[2]]:pivot

export async function meshes(rig,lod=0,only,raw=false) {
  const wanted=rig.joints.filter(j=>j.parts.length && (!only || j.id===only || j.parent===only))
  if(!wanted.length) throw Error(`${rig.id} has no joint ${only}. It has: ${rig.joints.map(j=>j.id).join(' ')}`)
  const skins=new Map(raw?[]:(await sculpt(rig,only)).filter(j=>j.lods?.length).map(j=>[j.id,j.lods]))
  return wanted.map(j=>{
    const lods=skins.get(j.id),host=rig.joints.find(h=>h.id===j.parent),pivot=worn(j.id,[j.x,j.y,j.z],host&&[host.x,host.y,host.z])
    const mesh=lods?fromUnreal(lods[Math.min(lod,lods.length-1)],pivot):loose(j)
    return {id:j.id,parent:j.parent,pivot,mesh,tris:lods?lods.map(l=>l.idx.length/3):[mesh.idx.length/3],loose:!lods}
  }).filter(j=>j.mesh.idx.length)
}

// The baked file, exactly as the game will load it. Read once per run.
const files=new Map()
async function load(data) {
  const {readCast}=await import('../../src/sculpt/index.js')
  return {city:JSON.parse(readFileSync(data+'/City.json','utf8')),all:readCast(readFileSync(data+'/Cast.bin'))}
}
export async function baked(id,lod=0,only,data=fileURLToPath(new URL('../../Content/Data',import.meta.url))) {
  if(!files.has(data)) files.set(data,load(data))
  const {city,all}=await files.get(data)
  const placed=[city.rigs,city.walkers,city.partner,city.staff].flat().filter(Boolean).flatMap(r=>r.joints).filter(j=>j.mesh)
  const found=all.filter(m=>m.id===id || m.id==='prop/'+id || m.id.startsWith(id+'/'))
  if(!found.length) throw Error(`Cast.bin has no ${id}. It has: ${[...new Set(all.map(m=>m.id.split('/')[0]))].join(' ')}`)
  const at=j=>{const [X,Y,Z]=j?.pos||[0,0,0]; return [Y/100,Z/100,-X/100]}
  return found.map(m=>{
    const j=placed.find(j=>j.mesh===m.id), host=j&&found.map(h=>placed.find(p=>p.mesh===h.id)).find(p=>p?.id===j.parent)
    const pivot=worn(m.id.slice(id.length+1),at(j),host&&at(host))
    return {id:m.id.slice(id.length+1),parent:j?.parent,pivot,mesh:fromUnreal(m.lods[Math.min(lod,m.lods.length-1)],pivot),
      tris:m.lods.map(l=>l.idx.length/3)}
  }).filter(j=>!only || j.id===only || j.parent===only)
}

// Degrees about +X (nod), +Y (turn) and +Z (tilt), roughly mid-stride.
const strides={left:[24,0,0],right:[-24,0,0],frontL:[-22,0,0],frontR:[22,0,0],legL:[26,0,0],legR:[-26,0,0],
  armL:[-24,0,0],armR:[24,0,0],head:[3,9,3],tail:[0,12,0],tailTrim:[0,12,0],earL:[-6,0,0],earR:[5,0,0]}

// What each expression puts on. An open mouth takes the place of the drawn one.
const faces={blink:['lids'],grin:['moodGrin'],oh:['moodOh'],happy:['moodHappy'],cheer:['moodGrin','moodHappy'],soft:['moodSoft']}
export const poses=['walk',...Object.keys(faces)]

export function pose(joints,name) {
  const worn=faces[name]||[], open=worn.some(id=>/^mood(Grin|Oh)$/.test(id))
  const shown=joints.length===1?joints:joints.filter(j=>masked(j.id)?worn.includes(j.id):j.id!=='mouth'||!open)
  if(name!=='walk') return shown
  return shown.map(j=>{
    const chain=[j,...joints.filter(p=>p.id===j.parent)].filter(p=>strides[p.id])
    let {pos,nrm,flow}=j.mesh
    for(const p of chain) {
      const [a,b,c]=strides[p.id].map(v=>v*Math.PI/180)
      const turn=([x,y,z])=>{
        [y,z]=[y*Math.cos(a)-z*Math.sin(a),y*Math.sin(a)+z*Math.cos(a)];
        [x,y]=[x*Math.cos(c)-y*Math.sin(c),x*Math.sin(c)+y*Math.cos(c)];
        return [x*Math.cos(b)+z*Math.sin(b),y,z*Math.cos(b)-x*Math.sin(b)]
      }
      const move=(from,at)=>{
        const to=new Float32Array(from.length)
        for(let i=0;i<from.length;i+=3) to.set(turn([0,1,2].map(k=>from[i+k]-at[k])).map((v,k)=>v+at[k]),i)
        return to
      }
      pos=move(pos,p.pivot); nrm=move(nrm,[0,0,0]); flow=move(flow,[0,0,0])
    }
    return {...j,mesh:{...j.mesh,pos,nrm,flow}}
  })
}

// Triangles whose winding disagrees with their normals disappear in game.
export function inside({pos,nrm,idx}) {
  let bad=0,count=0
  for(let i=0;i<idx.length;i+=3) {
    const [a,b,c]=[idx[i]*3,idx[i+1]*3,idx[i+2]*3]
    const n=cross([0,1,2].map(k=>pos[b+k]-pos[a+k]),[0,1,2].map(k=>pos[c+k]-pos[a+k]))
    if(Math.hypot(...n)<1e-12) continue
    count++
    if(n[0]*nrm[a]+n[1]*nrm[a+1]+n[2]*nrm[a+2]+n[0]*nrm[b]+n[1]*nrm[b+1]+n[2]*nrm[b+2]<0) bad++
  }
  return bad/Math.max(1,count)
}
