// The sculptor. Turns the authored parts of a figure into one continuous,
// painted skin per joint with three levels of detail.
//
//   sculptRig(rig,{lods})  rig as returned by figure().actor. Synchronous.
//     lods is how many levels to return (3). Positions are Unreal centimetres
//     relative to the joint pivot, with Unreal winding.
//   sculptCast(rigs,{cache})  the same for many rigs, over worker threads.
//   castFile(meshes,source)  [{id,lods}] to the bytes of Content/Data/Cast.bin.
//   fingerprint(rigs)  changes when the sculptor or any of the rigs does.
import {createHash} from 'node:crypto'
import {mkdirSync,readFileSync,readdirSync,renameSync,rmSync,writeFileSync} from 'node:fs'
import {Worker} from 'node:worker_threads'
import {availableParallelism} from 'node:os'
import {fileURLToPath} from 'node:url'
import {sculptJoint} from './joint.js'
import {bends,plan} from './plan.js'

export {bends}

export function sculptRig(rig,{lods=3}={}) {
  const planned=plan(rig)
  return {joints:planned.joints.map((j,i)=>({id:j.id,pos:j.pos,parent:j.parent,lods:sculptJoint(planned,i,lods)}))}
}

const fields=[['pos',Float32Array],['nrm',Int8Array],['rgba',Uint8Array],['attr',Uint8Array],['flow',Int8Array],['idx',Uint32Array]]
// Cached joints are plain bytes: a level count, then six sized arrays a level.
function pack(lods) {
  const chunks=[Buffer.from(Uint32Array.of(lods.length).buffer)]
  for(const lod of lods) for(const [name] of fields) {
    const a=lod[name]
    chunks.push(Buffer.from(Uint32Array.of(a.length).buffer),Buffer.from(a.buffer,a.byteOffset,a.byteLength))
  }
  return Buffer.concat(chunks)
}
function unpack(bytes) {
  let at=4
  return Array.from({length:bytes.readUInt32LE(0)},()=>Object.fromEntries(fields.map(([name,Type])=>{
    const n=bytes.readUInt32LE(at), size=n*Type.BYTES_PER_ELEMENT
    const a=new Type(new Uint8Array(bytes.subarray(at+4,at+4+size)).buffer)
    at+=4+size
    return [name,a]
  })))
}

let source
function version() {
  if(!source) {
    const h=createHash('sha256'), dir=new URL('./',import.meta.url)
    for(const f of readdirSync(dir).filter(f=>f.endsWith('.js')&&f!=='index.js').sort())h.update(readFileSync(new URL(f,dir)))
    source=h.digest('hex')
  }
  return source
}

export function fingerprint(rigs) {
  const h=createHash('sha256').update(version())
  // Rounded like the bake, so another machine's last digit does not count.
  const steady=(_,v)=>typeof v==='number'?Math.round(v*1e4)/1e4:v
  for(const rig of rigs)h.update(JSON.stringify([rig.mesh||rig.id,plan(rig),rig.coats],steady))
  return h.digest('hex')
}

export async function sculptCast(rigs,{cache,threads=4}={}) {
  if(cache)mkdirSync(cache,{recursive:true})
  const jobs=[], result=rigs.map(()=>({joints:[]}))
  for(const [r,rig] of rigs.entries()) {
    const planned=plan(rig), key=createHash('sha256').update(version()+JSON.stringify(planned)).digest('hex')
    for(const [i,j] of planned.joints.entries()) {
      const joint={id:j.id,pos:j.pos,parent:j.parent,lods:null}, file=cache&&`${cache}/${key.slice(0,40)}-${i}.bin`
      result[r].joints.push(joint)
      let bytes
      try {if(file)bytes=readFileSync(file)} catch {/* not sculpted yet */}
      if(bytes)joint.lods=unpack(bytes)
      else jobs.push({planned,i,joint,file,cost:j.budget})
    }
  }
  // Long jobs first, so one big head is not left running alone at the end.
  jobs.sort((a,b)=>b.cost-a.cost)
  const count=Math.min(threads,4,availableParallelism(),jobs.length)
  await Promise.all(Array.from({length:count},()=>new Promise((done,fail)=>{
    const worker=new Worker(fileURLToPath(new URL('./worker.js',import.meta.url)))
    let job
    const next=()=>{
      job=jobs.shift()
      if(job)worker.postMessage({planned:job.planned,i:job.i})
      else worker.terminate().then(done)
    }
    worker.on('message',lods=>{
      job.joint.lods=lods
      if(job.file) {
        const draft=`${job.file}.${process.pid}`
        writeFileSync(draft,pack(lods))
        renameSync(draft,job.file)
      }
      next()
    })
    worker.on('error',fail)
    next()
  })))
  return result
}

// Drops cache entries that have not been wanted for a while.
export function trim(cache,keep=4000) {
  const files=readdirSync(cache).filter(f=>f.endsWith('.bin'))
  if(files.length>keep)for(const f of files)rmSync(`${cache}/${f}`)
}

export function castFile(meshes,source) {
  const align=n=>n+3&~3, blob=[], stored=new Map()
  let size=0
  // Resprayed cars and shared faces repeat whole runs. Keep one copy of each.
  const store=bytes=>{
    const key=createHash('sha256').update(bytes).digest('hex')
    if(!stored.has(key)) {
      stored.set(key,size)
      size+=bytes.length
      blob.push(bytes)
    }
    return stored.get(key)
  }
  const seen=new Set()
  const entries=meshes.map(({id,lods})=>{
    if(seen.has(id))throw Error('Two sculpted meshes share the id '+id)
    seen.add(id)
    const min=[1/0,1/0,1/0], max=[-1/0,-1/0,-1/0], p=lods[0].pos
    for(let i=0;i<p.length;i++) {
      const v=p[i], a=i%3
      if(!Number.isFinite(v))throw Error('Invalid vertex in '+id)
      if(v<min[a])min[a]=v
      if(v>max[a])max[a]=v
    }
    const round=v=>Math.round(v*1000)/1000
    return {id,min:min.map(round),max:max.map(round),lods:lods.map(lod=>{
      const v=lod.pos.length/3, bytes=Buffer.alloc(v*28)
      for(let i=0;i<v;i++) {
        const at=i*28
        for(let k=0;k<3;k++)bytes.writeFloatLE(lod.pos[i*3+k],at+4*k)
        for(let k=0;k<4;k++) {
          bytes.writeInt8(lod.nrm[i*4+k],at+12+k)
          bytes[at+16+k]=lod.rgba[i*4+k]
          bytes[at+20+k]=lod.attr[i*4+k]
          bytes.writeInt8(lod.flow[i*4+k],at+24+k)
        }
      }
      const index=Buffer.alloc(lod.idx.length*4)
      lod.idx.forEach((n,i)=>index.writeUInt32LE(n,i*4))
      return {v,i:lod.idx.length,vo:store(bytes),io:store(index)}
    })}
  })
  let header=Buffer.from(JSON.stringify({source,meshes:entries}))
  header=Buffer.concat([header,Buffer.alloc(align(header.length)-header.length,' ')])
  const start=Buffer.alloc(12)
  start.write('SNZC','latin1')
  start.writeUInt32LE(1,4)
  start.writeUInt32LE(header.length,8)
  return Buffer.concat([start,header,...blob])
}

// The reader used by tests and tools. Mirrors the native loader.
export function readCast(bytes) {
  if(bytes.toString('latin1',0,4)!=='SNZC'||bytes.readUInt32LE(4)!==1)throw Error('Not a version 1 cast file')
  const n=bytes.readUInt32LE(8), base=12+n
  const {meshes}=JSON.parse(bytes.toString('utf8',12,base))
  return meshes.map(m=>({...m,lods:m.lods.map(({v,i,vo,io})=>{
    const lod={pos:new Float32Array(3*v),nrm:new Int8Array(4*v),rgba:new Uint8Array(4*v),
      attr:new Uint8Array(4*v),flow:new Int8Array(4*v),idx:new Uint32Array(i)}
    for(let a=0;a<v;a++) {
      const at=base+vo+a*28
      for(let k=0;k<3;k++)lod.pos[a*3+k]=bytes.readFloatLE(at+4*k)
      for(let k=0;k<4;k++) {
        lod.nrm[a*4+k]=bytes.readInt8(at+12+k)
        lod.rgba[a*4+k]=bytes[at+16+k]
        lod.attr[a*4+k]=bytes[at+20+k]
        lod.flow[a*4+k]=bytes.readInt8(at+24+k)
      }
    }
    for(let a=0;a<i;a++)lod.idx[a]=bytes.readUInt32LE(base+io+a*4)
    return lod
  })}))
}
