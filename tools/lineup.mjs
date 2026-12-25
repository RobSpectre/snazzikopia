// All six Snazzimon on fresh snow, straight from the baked Cast.bin.
// node tools/lineup.mjs [Previews/Snazzimon.png] [2160]
// Uses the same proof renderer as look.mjs. Node and a C++17 compiler are required.
import {writeFileSync} from 'node:fs'
import {resolve} from 'node:path'
import {baked,pose} from './look/mesh.mjs'
import {png} from './look/image.mjs'
import {draw,measure,stand} from './look/stage.mjs'

const [output='Previews/Snazzimon.png',size='2160']=process.argv.slice(2)
const width=Number(size),height=Math.round(width*.358)
if(!Number.isInteger(width) || width<320 || width>4320) throw Error('Use a width from 320 to 4320.')
// The tall ones stand at the back. Everybody turns a little toward the middle.
const places=[['abra',-3.1,-.25,20],['basq',-1.84,.1,12],['rave',-.56,.3,6],['beetel',.76,.24,-6],['doc',2.0,.04,-13],['boaty',3.3,-.12,-22]]
const meshes=[]
for(const [id,x,z,yaw] of places) {
  const rig=pose(await baked(id)).map(j=>j.mesh)
  // Rigs are stored where their story takes place, so centre each one first.
  const {at}=measure(rig,0,0)
  meshes.push(...rig.map(m=>stand(stand(m,0,[-at[0],0,-at[2]]),yaw*Math.PI/180,[x,0,z])))
}
const [azimuth,pitch]=[0,7*Math.PI/180],{w,h,at}=measure(meshes,azimuth,pitch)
const image=draw(width,height,meshes,[{rect:[0,0,width,height],range:[0,meshes.length],at:[at[0],at[1]-h*.01,at[2]],azimuth,pitch,
  scale:Math.min(width*.93/w,height*.86/h),distance:Math.max(w,h)*3}])
writeFileSync(resolve(output),png(image,width,height))
console.log(`${resolve(output)}  ${width}x${height}`)
