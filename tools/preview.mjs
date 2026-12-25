// Art-direction proof sheets. Uses the same box geometry and bind poses
// as the native project, with an offline ray tracer instead of UE lighting.
// Requires Node 22.2+ and a C++17 compiler (c++ or $CXX).
// node tools/preview.mjs title,portrait,plaza,coney,brandy,irving Previews 1440 24
// Optional SNAZ_TITLE_RGBA takes a raw W x H straight-alpha HUD proof. Without
// it the title preset renders the opening camera without any UI overlays.
import {mkdtempSync,mkdirSync,readFileSync,writeFileSync,rmSync} from 'node:fs'
import {tmpdir} from 'node:os'
import {join,resolve} from 'node:path'
import {fileURLToPath} from 'node:url'
import {execFileSync} from 'node:child_process'
import {crc32,deflateSync} from 'node:zlib'
import {createWorld} from '../src/world.js'
import {marquee} from '../src/marquee.js'
import {actors} from '../src/actors.js'
import {form,puppet} from '../src/forms.js'
import {scenery} from '../src/props.js'

const world=createWorld()
const subjects=actors(world)
const [names='title',output='Previews',size='1280',passes='12']=process.argv.slice(2)
const width=Number(size), height=Math.round(width*9/16), samples=Number(passes)
if(!Number.isInteger(width)||width<128||width>8192||!Number.isInteger(samples)||samples<1||samples>512)
  throw new Error('Use width 128..8192 and samples 1..512.')
// x, y, z, width in metres, yaw, pitch, camera distance (0 = ortho), aperture
const shots={
  title:[-2.27,.88,8.27,10.8,45,37,0,0],
  cups:[0,.12,6,7.36,17,21,-8,0],
  portrait:[-.04,.9,5.98,4.85,17,9,5.15,.085],
  jessica:[0,1.44,6,2.95,37,6,3,.023],
  ada:[34.17,.56,57.8,2.4,3,7,2.65,.023],
  underbite:[34.055,.775,58.03,1.36,-26.35,2,1.74,.009],
  // Native dialogue portrait, from Ada's head joint plus her gaze offset.
  hello:[34.067,.508,58.054,1.42*width/height,-15,7,-1.45,0],
  collar:[34.17,.553,57.8,2.37,85,15,2.52,.015],
  profile:[34.055,.76,58.03,1.68,45,3,1.92,.01],
  spook:[-51.86,.481,61.92,3.17,-12,19,3.76,.024],
  home:[0,.95,6,24,45,37,0,0],
  plaza:[-1.52,2.11,5.52,15.3,18,19,13.5,.09],
  coney:[32.5,6.50,50.5,50.2,24,20,55,.11],
  wheel:[33,8.5,48.4,37,3,9,36,.09],
  brandy:[-11,2.35,-10.18,15.3,16,22,15,.048],
  irving:[13,3.22,-22.35,16.2,8.5,14,10,.055],
  bowery:[20,3.44,-6.55,18.1,3,14,7.6,.031],
  lpr:[-26,3.41,-6.4,17.2,-7,15,10,.043],
  terminal5:[-26,3.67,-40.4,18.2,11,14,11,.043],
  carnegie:[-9,4.06,-40.4,18.7,-8,14,11,.043],
  sideshow:[11,3.49,52.77,15.1,8,8,12,.029],
  obsidian:[11,1.93,52.48,5.6,8,6,5.4,.039],
  midway:[115,4,32,99,12,39,108,.05],
  luna:[87.26,3.42,52.4,15.25,10,12,15,.03],
  cyclone:[174,9,55,150,-70,25,179,.04],
  station:[169,8,22,51,-72,18,41,.03],
  boardwalk:[77,5,48,171,14,29,185,.05],
  townhall:[-9,3.78,-22.4,19.0,7,13,9.2,.038],
  skyline:[0,3,-11,159,35,34,0,0]
}

function flatten(actor) {
  if(names==='cups' && actor.stop==='home')actor={...actor,yaw:({hero:22,fleur:33,molly:-18}[actor.id]||0)*Math.PI/180}
  if(names==='hello' && actor.id==='ada')actor={...actor,yaw:-22*Math.PI/180}
  const s=Math.sin(actor.yaw),c=Math.cos(actor.yaw)
  return puppet(actor).flatMap(j=>j.parts.map(b=>({...b,
    x:actor.x+b.x*c+b.z*s,y:actor.y+b.y,z:actor.z+b.z*c-b.x*s,ry:actor.yaw+(b.ry||0)
  })))
}
function writeScene(camera,path) {
  const [x,,z,span]=camera
  const boxes=[...scenery(world),...subjects.flatMap(flatten),...world.signs.flatMap(marquee)]
    .filter(p=>span>18 || Math.hypot(p.x-x,p.z-z)<span*2+19+Math.max(p.w,p.d))
  boxes.push({x:0,y:-1.23,z:0,w:640,h:.4,d:640,color:'#1d3e68'})
  const lights=world.lights.filter(l=>Math.hypot(l.x-x,l.z-z)<span*1.4+12)
  if(camera===shots.spook)lights.push(
    {x:-53.1,y:2.35,z:63.4,radius:3.5,color:'#ffd4bb'},
    {x:-50.85,y:2.125,z:61.24,radius:2.46,color:'#86d7ee'})
  const rows=[[width,height,samples,...camera],[boxes.length,lights.length]]
  for(const p of boxes) rows.push([p.x,p.y,p.z,p.w,p.h,p.d,p.ry||0,p.rz||0,parseInt(p.color.slice(1),16),p.glow?1:0,form(p)])
  for(const l of lights) rows.push([l.x,l.y,l.z,l.radius,parseInt(l.color.slice(1),16)])
  writeFileSync(path,rows.map(row=>row.join(' ')).join('\n'))
}
const word=n=>{const b=Buffer.alloc(4); b.writeUInt32BE(n);return b}
function chunk(id,data=Buffer.alloc(0)){
  const payload=Buffer.concat([Buffer.from(id),data])
  return Buffer.concat([word(data.length),payload,word(crc32(payload))])
}
function png(rgb) {
  if(rgb.length!==width*height*3)throw new Error('Truncated preview')
  const scan=Buffer.alloc(height*(width*3+1))
  for(let i=0;i<height;i++)rgb.copy(scan,(width*3+1)*i+1,i*width*3,(i+1)*width*3)
  const header=Buffer.concat([word(width),word(height),Buffer.from([8,2,0,0,0])])
  return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',header),chunk('IDAT',deflateSync(scan)),chunk('IEND')])
}
if(process.env.SNAZ_SCENE) {
  if(!shots[names])throw Error('Choose a single known camera')
  writeScene(shots[names],process.env.SNAZ_SCENE)
  process.exit(0)
}
const scratch=mkdtempSync(join(tmpdir(),'snaz-preview-'))
try {
  mkdirSync(output,{recursive:true})
  const source=fileURLToPath(new URL('./preview.cpp',import.meta.url))
  const executable=join(scratch,process.platform==='win32'?'preview.exe':'preview')
  execFileSync(process.env.CXX||'c++',['-std=c++17','-pthread','-O3',source,'-o',executable])
  for(const name of names.split(',')) {
    const p=world.places.find(p=>p.id===name)
    const camera=shots[name]||(p&&[p.x,1.4,p.z-1,15,32,32,0,0])
    if(!camera)throw new Error('No such location: '+name)
    const scene=join(scratch,'city.txt')
    writeScene(camera,scene)
    const rgb=execFileSync(executable,[scene],{maxBuffer:width*height*3+1024})
    // An optional same-size straight-alpha RGBA buffer from the HUD test.
    const overlay=process.env.SNAZ_UI_RGBA||(name==='title' && process.env.SNAZ_TITLE_RGBA)
    if(overlay) {
      const ui=readFileSync(overlay)
      if(ui.length!==width*height*4)throw new Error('Title and HUD dimensions must match')
      for(let p=0;p<width*height;p++){
        const a=ui[p*4+3]/255
        for(let j=0;j<3;j++)rgb[3*p+j]=Math.round(a*ui[4*p+j]+(1-a)*rgb[3*p+j])
      }
    }
    const path=resolve(output,name+'.png')
    writeFileSync(path,png(rgb))
    console.log(path)
  }
} finally {
  rmSync(scratch,{recursive:true,force:true})
}
