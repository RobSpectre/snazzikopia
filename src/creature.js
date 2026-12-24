// Curved portrait details. Like figure.js, coordinates are in metres,
// +Y is up and +Z faces the audience. An eye sits on the skin at (x,y,z).
import {sweep} from './sweep.js'

const black='#161021', glint='#fff8e6'
export function lock(b,[x,y,z],[u,v,t],h,d,color,glow=false) {
  const dx=u-x, dy=v-y, dz=t-z
  b((x+u)/2,(y+v)/2,(z+t)/2,Math.hypot(dx,dy,dz),h,d,color,glow,
    Math.atan2(dy,Math.hypot(dx,dz)),Math.atan2(-dz,dx),'lock')
}

// A dark iris root, lower crescent, pupil and two lights share a single
// curved socket. The two reflections stay on the same side of both eyes.
export function gaze(b,x,y,z,w,h,iris,rim,yaw=0,tilt=0) {
  const c=Math.cos(yaw), s=Math.sin(yaw)
  const layer=(u,v,t,width,height,depth,color,lit=false)=>{
    b(x+(u*c+t*s)*w,y+v*h,z+(t*c-u*s)*w,width*w,height*h,depth*w,
      color,lit,tilt,yaw)
  }
  layer(0,0,0,1,1,.55,black)
  layer(0,-.029,.069,.889,.878,.483,iris)
  layer(0,-.129,.111,.781,.63,.419,rim)
  layer(0,.026,.149,.702,.748,.391,'#110d1e')
  layer(-.025,.11,.226,.546,.481,.25,'#2b213c')
  layer(-.126,.161,.338,.21,.18,.064,glint,true)
  layer(.112,-.093,.324,.091,.08,.046,'#f9faff',true)
  layer(.144,-.263,.279,.112,.044,.04,rim)
}

// Fit tangent-aligned ring samples to a Catmull-Rom centreline. The root
// begins inside the parent mesh, so it still meets the back during a turn.
export function plume(b,points,palette) {
  const rings=[]
  for(let i=0;i<points.length-1;i++){
    const [a,p,q,d]=[-1,0,1,2].map(k=>points[Math.max(0,Math.min(points.length-1,i+k))])
    const n=Math.ceil(Math.hypot(...q.slice(0,3).map((v,j)=>v-p[j]))/.014)
    for(let k=0;k<n;k++){
      const t=k/n
      const [x,y,z]=p.slice(0,3).map((v,j)=>.5*(2*v+(q[j]-a[j])*t+
        (2*a[j]-5*v+4*q[j]-d[j])*t*t+(3*v-3*q[j]+d[j]-a[j])*t*t*t))
      rings.push([x,y,z,p[3]+(q[3]-p[3])*t,palette(i+t)])
    }
  }
  sweep(b,[...rings,[...points.at(-1),palette(points.length-1)]])
}
