// Offline front-row preview. Read the already-quantized city, including the
// bank field, and run the same bounded midpoint integration as SnazPark.cpp.
import {readFileSync,writeFileSync} from 'node:fs'
import {form} from '../src/forms.js'
import {placed} from '../src/props.js'
const data=JSON.parse(readFileSync(new URL('../Content/Data/City.json',import.meta.url)))
const [name,frameRate='24',width='1280']=process.argv.slice(2)
const fps=Number(frameRate), w=Number(width), h=w*9/16
const scene=data.regions.flatMap(r=>r.parts).map(([n,e,u,d,a,b,c,g,yaw=0,roll=0,shape=0])=>
  // A snow cap, shape six, is closest to the soft box here.
  [e/100,u/100,-n/100,a/100,b/100,d/100,yaw,roll,parseInt(c.slice(1),16),Number(g),shape===6?3:shape])
for(const {mesh,pos:[n,e,u],yaw,scale} of data.props||[])
  for(const p of placed({mesh,x:e/100,y:u/100,z:-n/100,ry:yaw,scale}))
    scene.push([p.x,p.y,p.z,p.w,p.h,p.d,p.ry||0,p.rz||0,parseInt(p.color.slice(1),16),p.glow?1:0,form(p)])
scene.push([0,-1.23,0,1200,.4,1200,0,0,0x1d3e68,0,0])
const lights=data.lights.map(([n,e,u,c,r])=>[e/100,u/100,-n/100,r/100,parseInt(c.slice(1),16)])
const path=data.cyclone.map(([n,e,u,v,b])=>[e/100,u/100,-n/100,v/100,b*Math.PI/180])
const {sin,cos}=Math
const diff=(a,b)=>a.slice(0,3).map((v,i)=>v-b[i])
const add=(...args)=>args.reduce((a,b)=>a.slice(0,3).map((v,i)=>v+b[i]))
const scaled=(a,k)=>a.map(x=>x*k)
const arc=[0]
for(const [i,p] of path.entries())arc.push(arc.at(-1)+Math.hypot(...diff(p,path[(i+1)%path.length])))
function field(s) {
  s=(s+arc.at(-1))%arc.at(-1)
  let lo=0,hi=path.length
  while(hi-lo>1){const mid=(hi+lo)>>1;if(arc[mid]<=s)lo=mid;else hi=mid}
  const u=(s-arc[lo])/(arc[hi]-arc[lo]), q=path[hi%path.length]
  return path[lo].map((v,i)=>v+(q[i]-v)*u)
}
function basis([x,y,z],bank) {
  const yaw=Math.atan2(z,x), pitch=Math.atan2(y,Math.hypot(x,z))
  const a=cos(yaw), b=sin(yaw), u=cos(pitch), v=sin(pitch)
  const lat=[-b,0,a], vertical=[-v*a,u,-v*b]
  return [[u*a,v,u*b],add(scaled(lat,cos(bank)),scaled(vertical,-sin(bank))),
          add(scaled(vertical,cos(bank)),scaled(lat,sin(bank)))]
}
function seat(s,lead) {
  const p=field(s)
  const [f,r,u]=basis(diff(field(s+1.15),field(s-1.15)),p[4])
  return add(p,scaled(f,lead),scaled(r,-.33),scaled(u,1.51))
}
const views=[]
let s=0
for(let i=0;i<110*fps;i++) {
  const eye=seat(s,.68),target=seat(s+4.2,0),p=field(s)
  views.push([...eye,...basis(diff(target,eye),p[4]*.83).flat(),s/arc.at(-1),p[3]])
  const steps=Math.ceil(120/fps),dt=1/(fps*steps)
  for(let k=0;k<steps;k++)s+=dt*field(s+.5*dt*field(s)[3])[3]
}
console.log('Preview ends',Math.abs(s-arc.at(-1)).toFixed(3),'m from the station.')
writeFileSync(name,[[w,h,scene.length,lights.length,views.length],...scene,...lights,...views].map(a=>a.join(' ')).join('\n'))
