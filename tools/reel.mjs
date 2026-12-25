// Offline art preview. Each frame uses the native project’s source models,
// joint pivots, city layout, wheel suspension and a virtual camera in metres.
// Usage: node tools/reel.mjs frameNumber output.scene [width] [samples]
import {writeFileSync} from 'node:fs'
import {createWorld} from '../src/world.js'
import {marquee} from '../src/marquee.js'
import {actors} from '../src/actors.js'
import {form,puppet} from '../src/forms.js'
import {blocks} from '../src/blocks.js'
import {scenery} from '../src/props.js'

const [frame,output,width=1024,samples=5]=process.argv.slice(2)
const time=Number(frame)/15
const world=createWorld()
const {sin,cos,PI}=Math
const shots=[
  [0,[-.04,.9,5.98,5.55,26,13,5.85,.034],[-.04,.85,5.98,4.7,7,9,5.2,.032]],
  [2.6,[-11,2.35,-10.18,16.7,23,23,15.5,.038],[-11,2.3,-10.18,14.7,5,18,14.6,.038]],
  [5,[20,3.46,-6.55,18.8,-7,14,8.1,.031],[20,3.41,-6.55,17.8,7,14,7.9,.024]],
  [7.6,[32.5,6.68,50.5,54,27,22,57,.045],[33,6.95,50.5,46,8,15,53,.04]],
  [10.6,[34.17,.57,57.8,2.79,-3,9,3.14,.028],[34.055,.76,58.03,1.58,-26,3,1.98,.014]],
  [12.6,[-.02,1.65,4.87,12.35,12,13,14,.042],[-.02,2.54,4.47,13.98,3,9,16,.04]],
  [16.6]
]
const k=shots.findLastIndex(([t])=>time>=t)
if(k<0||k>=shots.length-1)throw Error('Frame must be in 0..248')
const [start,a,b]=shots[k], u=(time-start)/(shots[k+1][0]-start)
const camera=a.map((v,i)=>v+(b[i]-v)*(.5-.5*cos(PI*u)))
const [cx,cy,cz,span]=camera
const parts=[]
// Mirror the Bowery routine in ASnazCity::Animate. The kit stays planted
// and the two guitarists answer each other on a shared four-count sway.
function bowery(actor,joint) {
  const rad=PI/180, beat=time*2*PI*114/60
  const drum=actor.id==='drums', wing=drum?0:-Math.sign(actor.yaw)
  const sway=sin(beat*.25), neck=-3+5*wing*sway
  const pick=(4.5+2*wing*sway)*sin(beat)
  const {x,y,z,id}=joint
  let angles=[0,0,0]
  if(id==='head')angles=[7*cos(beat),wing*14*sway,wing*13*sway]
  if(id==='guitar')angles=[0,0,neck]
  if(id==='armL'||id==='armR') {
    const side=id==='armL'?-1:1, hit=.5*(1+side*cos(beat))
    angles=drum?[-7*(1-hit),-side*(5+8*hit),side*(3+23*hit)]:
      side<0?[pick-.54*neck,0,0]:[.8*neck,-.42*neck,0]
  }
  const rotate=([u,v,w],pitch,yaw,roll)=>{
    const a=u*cos(roll)+v*sin(roll),b=v*cos(roll)-u*sin(roll)
    const c=w*cos(pitch)+b*sin(pitch)
    return [a*cos(yaw)-c*sin(yaw),b*cos(pitch)-w*sin(pitch),c*cos(yaw)+a*sin(yaw)]
  }
  const pose=q=>rotate(rotate(q,...angles.map(a=>a*rad)),0,-actor.yaw,0)
  const anchor=rotate([x,y,z],0,-actor.yaw,0)
  for(const p of joint.parts){
    const delta=pose([p.x-x,p.y-y,p.z-z])
    const axes=[[1,0,0],[0,1,0],[0,0,1]].flatMap(q=>pose(rotate(q,0,-p.ry,-p.rz)))
    parts.push({...p,x:actor.x+anchor[0]+delta[0],y:actor.y+anchor[1]+delta[1],
      z:actor.z+anchor[2]+delta[2],axes})
  }
}
const hub=world.groups[0], pivots=new Map(world.groups.map(p=>[p.id,p]))
for(const p of [...scenery(world),...world.signs.flatMap(marquee)]) {
  // Match the street cutaway during the Bowery shot. The camera begins
  // inside the overhang on the opposite side of the street.
  if(k===2 && p.x===14.85 && p.z===2.27)continue
  if(Math.hypot(p.x-cx,p.z-cz)>span*2+15+Math.max(p.w,p.d))continue
  if(!p.group || (p.group!==hub.id && pivots.get(p.group).parent!==hub.id)){ parts.push(p);continue }
  // Gondolas orbit the axle but hang vertically on their own swing pins.
  const angle=hub.speed*time
  const pin=p.group===hub.id?p:pivots.get(p.group)
  const x=pin.x-hub.x,y=pin.y-hub.y
  parts.push({...p,x:p.x+x*(cos(angle)-1)-y*sin(angle),y:p.y+y*(cos(angle)-1)+x*sin(angle),
    rz:(p.rz||0)+(pin===p?angle:0)})
}
parts.push({x:0,y:-1.23,z:0,w:640,h:.4,d:640,color:'#1d3e68'})
for(const [i,actor] of actors(world).entries()){
  let {x,y,z,yaw,id}=actor
  if(id==='hero'&&k===5){x=-.1;z=6.35;yaw=.34}
  if(Math.hypot(cx-x,cz-z)>span*1.8+10)continue
  const band=id==='guitar'||id==='drums',phase=i*1.832
  const t=time+phase, swing=sin(t*(band?8:2.1))
  y+=band?.07*(1+swing):id==='spook'?0:.013*(1+swing)
  for(const joint of puppet(actor)){
    if(k===2 && band && actor.stop==='bowery'){bowery(actor,joint);continue}
    const key=joint.id
    const tail=key==='tail', head=key==='head'
    const arm=key==='armL'||key==='armR'
    const twist=tail?(id==='ada'?.65:.35)*sin(t*(id==='ada'?12:3)):head?.155*sin(t*2.18):0
    const tilt=head?(id==='ada'?.23:.076)*sin(3*t):
      key==='guitar'?swing*.16:arm?(key==='armL'?1:-1)*swing*(band?.48:.084):0
    for(const p of joint.parts){
      const dx=p.x-joint.x,dy=p.y-joint.y,dz=p.z-joint.z
      const ax=dx*cos(tilt)-dy*sin(tilt)
      const px=joint.x+ax*cos(twist)+dz*sin(twist),pz=joint.z+dz*cos(twist)-ax*sin(twist)
      parts.push({...p,x:x+px*cos(yaw)+pz*sin(yaw),z:z+pz*cos(yaw)-px*sin(yaw),
        y:y+joint.y+dx*sin(tilt)+dy*cos(tilt),ry:(p.ry||0)+twist+yaw,rz:(p.rz||0)+tilt})
    }
  }
}
if(k===5) {
  const pattern=['...#...','..###..','.#####.','#######','###.###','.##.##.']
  const shapes=[]
  pattern.forEach((row,h)=>[...row].forEach((v,i)=>{
    if(v==='#')shapes.push([i-3,h,4,h>=4?'pink':'rose'])
  }))
  shapes.forEach(([x,y,z,id],i)=>{
    const dt=time-start-.25-i*.082
    if(dt<0)return
    const drop=Math.max(0,.16-dt)**2*18
    for(const p of blocks.find(b=>b.id===id).parts)
      parts.push({...p,x:x+p.x,y:y+p.y+drop,z:z+p.z,glow:dt<.16})
  })
}
// Snowflakes follow a continuous drift across the lens, in world space.
let seed=1225
const rand=()=>((seed=(1664525*seed+1013904223)>>>0)/4294967296)
for(let i=0;i<800;i++){
  const s=a[3],x=a[0]+s*(rand()-.5)*1.48
  const speed=.07+.08*rand()
  const y=a[1]+s*(.5-((rand()+time*speed)%1)),z=a[2]+s*(rand()-.42)*(k===2?.43:1.12)
  const size=s*(.0008+rand()*.0019)
  parts.push({x:x+.092*sin(i+time),y,z,w:size,h:size*1.28,d:size,color:'#e3f3ff',glow:i%5===0})
}
const lights=world.lights.filter(l=>Math.hypot(l.x-cx,l.z-cz)<span*1.4+12)
const rows=[[width,Math.round(width*9/16),samples,...camera],[parts.length,lights.length]]
for(const p of parts)rows.push([p.x,p.y,p.z,p.w,p.h,p.d,p.ry||0,p.rz||0,parseInt(p.color.slice(1),16),p.glow?1:0,
  form(p)+(p.axes?8:0),...(p.axes||[])])
for(const l of lights)rows.push([l.x,l.y,l.z,l.radius,parseInt(l.color.slice(1),16)])
writeFileSync(output,rows.map(row=>row.join(' ')).join('\n'))
