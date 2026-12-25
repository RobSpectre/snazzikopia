// Reference render of the 60 Hz gameplay harness pose trace sampled at 15 fps.
// Load the same joint pivots and curved surfaces as the native game.
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs'
import {join} from 'node:path'
import {createWorld} from '../src/world.js'
import {actors} from '../src/actors.js'
import {form,puppet} from '../src/forms.js'
import {marquee} from '../src/marquee.js'
import {scenery} from '../src/props.js'

const [folder,width='800',spp='3',frame='all']=process.argv.slice(2)
mkdirSync(folder,{recursive:true})
const world=createWorld(), cast=actors(world).filter(a=>['ada','hero'].includes(a.id))
const {cos,sin,PI}=Math, deg=PI/180
const poses=JSON.parse(readFileSync('Notes/Ada.json','utf8')).frames
const add=(a,b)=>a.map((v,i)=>v+b[i])
const sub=(a,b)=>a.map((v,i)=>v-b[i])
const rot=([x,y,z],pitch,yaw,roll)=>{
  const a=yaw*deg,b=pitch*deg,c=roll*deg
  const u=x*cos(c)+y*sin(c), v=y*cos(c)-x*sin(c)
  const t=z*cos(b)+v*sin(b)
  return [u*cos(a)-t*sin(a),v*cos(b)-z*sin(b),t*cos(a)+u*sin(a)]
}
const row=(p,axes=[])=>[p.x,p.y,p.z,p.w,p.h,p.d,p.ry||0,p.rz||0,parseInt(p.color.slice(1),16),p.glow?1:0,form(p)+(axes.length?8:0),...axes.flat()].join(' ')
const cc=(x,z)=>Math.hypot(x-33,z-58)
const boxes=[...scenery(world),...world.signs.flatMap(marquee)].filter(p=>cc(p.x,p.z)<12+Math.max(p.w,p.d)/2)
const lights=world.lights.filter(l=>cc(l.x,l.z)<10).map(l=>[l.x,l.y,l.z,l.radius,parseInt(l.color.slice(1),16)].join(' '))
const set=boxes.map(p=>row(p)).join('\n')+'\n'
// SnazPets uses centimetres and a local +Y tube axis, which is +X here.
const stripe=i=>{
  const a=i*2*PI/36,bend=.59*sin(2*a),r=8.43*cos(bend)
  return [r*sin(a),8.43*sin(bend),-r*cos(a)]
}
const band=Array.from({length:36},(_,i)=>{
  const a=stripe(i),b=stripe(i+1),axis=sub(b,a)
  const yaw=Math.atan2(axis[0],-axis[2])/deg-90
  const roll=-Math.atan2(axis[1],Math.hypot(axis[0],axis[2]))/deg
  const axes=[[1,0,0],[0,1,0],[0,0,1]].map(v=>rot(v,0,yaw,roll))
  return {mid:add(a,b).map(v=>v/200),w:(Math.hypot(...axis)+.68)/100,axes}
})
let toyRoll=0,previous
for(const [i,p] of poses.entries()){
  const [t,n,e,h,pitch,yaw,roll,sz,hug,sit,scratch,headPitch,headYaw,headRoll,tailYaw,fl,fr,bl,br,bx,by,bz]=p
  if(previous)toyRoll+=Math.hypot(bx-previous[0],by-previous[1])*5.73
  previous=[bx,by]
  if(frame!=='all' && i!==Number(frame))continue
  const dog=[e/100,h/100,-n/100]
  const pan=Math.max(0,Math.min(1,(t-1.24)/1.35))
  const u=(.5-.5*cos(PI*pan))*(.5+.5*cos(PI*Math.max(0,t-5.97)))
  // Ease in a little headroom during the close-up. The nearer bun sweeps
  // upward as Snazzica looks down, while Ada and the ball stay in frame.
  const close=Math.max(0,(u-.53)/.47)
  const room=close*close*(3-2*close)
  const camera=[34.24-u*1.04,.959+.065*room,57.91,7.26-3.21*u+.52*room,7-22*u,16-8*u,6.55-2.97*u,.031]
  const parts=[]
  const ball=[34.17+by/100,bz/100,57.8-bx/100]
  const spin=v=>rot(v,toyRoll,33,0)
  parts.push(row({x:ball[0],y:ball[1],z:ball[2],w:.2,h:.2,d:.2,color:'#ff701a',shape:'oval'}))
  for(const {mid,w,axes} of band){
    const [x,y,z]=add(ball,spin(mid))
    parts.push(row({x,y,z,w,h:.0415,d:.0415,color:'#2154d6',shape:'tube'},axes.map(spin)))
  }
  for(const actor of cast){
    const isDog=actor.id==='ada'
    const center=isDog?dog:[33,.016*(1+sin(2.1*t)),58]
    const body=isDog?[pitch,yaw,roll]:[0,-45,0]
    for(const j of puppet(actor)) {
      const key=j.id, pivot=[j.x,j.y,j.z], shift=[0,0,0]
      let angle=[0,0,0]
      if(isDog){
        const side=key==='left'||key==='frontL'?-1:1
        const legs={frontL:fl,frontR:fr,left:bl,right:br}
        if(key==='head'){angle=[headPitch,headYaw,headRoll];shift[1]=-.03*scratch}
        else if(key==='tail')angle=[9*cos(3*t),tailYaw,0]
        else if(key in legs){
          const front=key.startsWith('front')
          angle=[legs[key],0,front?side*7*hug:0]
          if(front)shift[0]=-.03*side*hug
          else shift[1]=-.11*sit
        }
      }else if(key==='armR')angle=[scratch*(-70+6*sin(t*12)),0,0]
      else if(key==='head')angle=[3*sin(t*2.1)+17*scratch,6*sin(t*1.4)-19*scratch,0]
      else if(key==='armL')angle=[5*sin(t*2.1),0,0]
      for(const q of j.parts){
        const pos=add(pivot,add(rot(sub([q.x,q.y,q.z],pivot),...angle),shift))
        if(isDog)pos[1]*=sz
        const [x,y,z]=add(center,rot(pos,...body))
        const axes=[[1,0,0],[0,1,0],[0,0,1]].map(v=>rot(rot(rot(v,0,-q.ry/deg,-q.rz/deg),...angle),...body))
        parts.push(row({...q,x,y,z,h:q.h*(isDog?sz:1)},axes))
      }
    }
  }
  const data=[width,Math.round(width*9/16),spp,...camera,parts.length+boxes.length,lights.length].join(' ')+'\n'
  writeFileSync(join(folder,String(i).padStart(3,'0')+'.scene'),data+set+parts.join('\n')+'\n'+lights.join('\n'))
}
