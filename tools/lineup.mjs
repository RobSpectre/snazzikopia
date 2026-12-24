// Rooftop cast photo. Uses the game rigs in their bind pose and the same
// renderer as preview.mjs. Node, a C++17 compiler and ffmpeg are required.
// node tools/lineup.mjs Previews/Snazzimon.png 2160 16
// Set SNAZ_SCENE to export a scene for a prebuilt preview.cpp renderer.
// Its first two values are the width and height of the returned RGB24 frame.
import {execFileSync} from 'node:child_process'
import {writeFileSync,mkdtempSync,rmSync} from 'node:fs'
import {tmpdir} from 'node:os'
import {join} from 'node:path'
import {fileURLToPath} from 'node:url'
import {monster} from '../src/snazzimon.js'
import {form} from '../src/forms.js'

const [output='Previews/Snazzimon.png',size='2160',passes='16']=process.argv.slice(2)
const width=Number(size),height=Math.round(width*.358),samples=Number(passes)
if(!Number.isInteger(width)||width<128||width>8192||!Number.isInteger(samples)||samples<1||samples>512)
  throw new Error('Use width 128..8192 and samples 1..512.')
const boxes=[],lights=[]
function actor(id,x,z,yaw){
  const rig=monster({id,x:0,z:0})
  const a=yaw*Math.PI/180,c=Math.cos(a),s=Math.sin(a)
  for(const j of rig.joints)for(const p of j.parts)
    boxes.push({...p,x:x+c*p.x+s*p.z,z:z+c*p.z-s*p.x,ry:p.ry+a})
}
function block(x,y,z,w,h,d,color,glow=false,shape='box'){
  boxes.push({x,y,z,w,h,d,color,glow,shape})
}
function light(x,y,z,radius,color){lights.push({x,y,z,radius,color})}

const camera=[.025,1.23,0,11.77,0,8,16,.093]
actor('magic',-4.89,-.45,22)
actor('shed',-3.01,-.12,11)
actor('bowery',-.927,.22,4)
actor('jim',1.184,.195,-5)
actor('firehouse',2.905,-.12,-10)
actor('picnic',4.811,-.54,-23)
block(0,-.12,1.5,18,.24,9,'#8b9cc0')
for(const x of [-3.81,0,3.81]){
  light(x-.89,2.35,2.4,4.44,'#ffe0be')
  light(x+.9,2.93,-1.64,3.97,'#8be1ff')
}

// Distant office windows are smaller than the circle of confusion so
// they read as city lights without competing with the catchlights.
function tower(x,y,z,w,color){
  block(x,y-4.6,z,w,9.2,1.23,color)
  for(let j=0;j<15;j++)for(let k=-2;k<=2;k++){
    const q=Math.sin(x*7.673+j*8.175+k*6.648)
    if(q>-.31)continue
    block(x+k*w*.186,y-.25-j*.39,z+.626,.085,.136,.04,q<-.81?'#996654':'#455489',true)
  }
}
for(let i=-14;i<=14;i++) {
  const x=i*1.23,z=-21.5+Math.cos(i*.43)
  const tip=i===0?-.63:.11+.86*Math.sin(i*3.365+.62)+.51*Math.cos(i*2.57)
  tower(x,tip,z,1.164,i%2?'#2c325b':'#3d4567')
}
function needle(x,y,z,c){
  tower(x,y,z,1.28,'#414766')
  for(let k=0;k<4;k++){
    const w=1.15-.247*k
    block(x,y+.17+k*.35,z,w,.362,w,'#393b5a')
    for(const j of [-1,1])block(x+j*w*.3,y+.169+k*.35,z+w*.505,.084,.314,.05,c,true)
  }
  block(x,y+1.922,z,.106,1.126,.104,'#d7daef',true)
  block(x,y+2.459,z,.14,.162,.139,'#ff5834',true,'oval')
}
needle(-.03,-.176,-20.3,'#ffa977')
tower(-8.816,1.494,-19.105,1.187,'#222f50')
for(const [x,h] of [[-9.19,.814],[-8.452,.402]]){
  block(x,1.494+h/2,-19.105,.081,h,.085,'#7595d1',true)
  block(x,1.514+h,-19.105,.131,.107,.097,'#ff6548',true)
}
tower(8.4,1.465,-19.825,1.116,'#32385c')
block(8.4,1.466,-19.825,.931,.783,.92,'#f9be88',true,'oval')
block(8.4,1.891,-19.825,.06,.548,.06,'#d2c4d6',true)
const rows=[[width,height,samples,...camera],[boxes.length,lights.length]]
for(const p of boxes)rows.push([p.x,p.y,p.z,p.w,p.h,p.d,p.ry||0,p.rz||0,parseInt(p.color.slice(1),16),p.glow?1:0,form(p)])
for(const l of lights)rows.push([l.x,l.y,l.z,l.radius,parseInt(l.color.slice(1),16)])
const data=rows.map(row=>row.join(' ')).join('\n')
if(process.env.SNAZ_SCENE){
  writeFileSync(process.env.SNAZ_SCENE,data)
  process.exit(0)
}
const scratch=mkdtempSync(join(tmpdir(),'snaz-cast-'))
try {
  const scene=join(scratch,'lineup.scene')
  const renderer=join(scratch,process.platform==='win32'?'preview.exe':'preview')
  writeFileSync(scene,data)
  execFileSync(process.env.CXX||'c++',['-std=c++17','-pthread','-O3',
    fileURLToPath(new URL('./preview.cpp',import.meta.url)),'-o',renderer])
  const input=execFileSync(renderer,[scene],{maxBuffer:width*height*3+1024})
  execFileSync('ffmpeg',['-nostdin','-loglevel','error','-f','rawvideo','-pix_fmt','rgb24','-s',width+'x'+height,
    '-i','-','-frames:v','1','-y',output],{input})
  console.log(output)
} finally {
  rmSync(scratch,{recursive:true,force:true})
}
