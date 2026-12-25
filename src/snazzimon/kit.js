// What the six Snazzimon and the six bands share: the palette and a few
// drafting helpers on top of figure().
import {gaze, lock, plume} from '../creature.js'

export {gaze, lock, plume}
export const ink='#141426', coal='#26263a', ivory='#fff5dc', ice='#c4daf6', steel='#60748f'
export const gold='#ffb548', mint='#51ffd7', blue='#49aaff', pink='#ff569b', red='#ef334b'
export const sides=[-1,1], half=Math.PI/2

// Axial pieces rotate around local Z first, then world Y. This lets a stripe
// follow a curved forehead and a fingertip reach forward as well as down.
export function sculpt(rig) {
  const {b}=rig
  function span(x,y,z,u,v,t,r,c,glow=false,shape='tube') {
    const run=Math.hypot(u-x,t-z)
    b((x+u)/2,(y+v)/2,(z+t)/2,Math.hypot(run,v-y),r,r,c,glow,
      Math.atan2(v-y,run),Math.atan2(z-t,u-x),shape)
  }
  function soft(x,y,z,w,h,d,c,rz=0,glow=false) {
    b(x,y,z,w,h,d,c,glow,rz,0,'soft')
  }
  function disc(x,y,z,r,depth,c,glow=false) {
    b(x,y,z,depth,r,r,c,glow,0,-half,'tube')
  }
  function vertical(x,y,z,w,h,d,c,glow=false) {
    b(x,y,z,h,w,d,c,glow,half,0,'tube')
  }
  function foot(i,x,y,z=0) { rig.bone(i<0?'left':'right',x*i,y,z) }
  function arm(i,x,y,z=0) { rig.bone(i<0?'armL':'armR',x*i,y,z) }
  function glint(x,y,z,r=.03) { b(x,y,z,r,r,.019,ivory,true) }
  return {...rig,span,soft,disc,vertical,arm,foot,glint}
}

// A tapering form through [x,y,z,height,depth,color?] stations, laid as close
// ovals so the sculptor melts them into one limb, ribbon or horn. Height is
// measured across the run in the plane that faces `yaw`, depth away from it.
// It never gets finer than the sculptor can hold: a thread breaks up into loose
// beads, and those can eat half the triangles of a head.
export function limb(b,points,color,{yaw=0,shape='oval',...opts}={}) {
  const c=Math.cos(yaw), s=Math.sin(yaw), spots=[], fine=.0125
  for(let i=0;i<points.length-1;i++) {
    const [a,p,q,d]=[-1,0,1,2].map(k=>points[Math.max(0,Math.min(points.length-1,i+k))])
    const long=Math.hypot(q[0]-p[0],q[1]-p[1],q[2]-p[2])
    const n=Math.max(1,Math.ceil(long/Math.max(.012,.21*Math.min(p[3]+q[3],p[4]+q[4]))))
    for(let k=0;k<n||(k===n&&i===points.length-2);k++) {
      const t=k/n, at=j=>.5*(2*p[j]+(q[j]-a[j])*t+(2*a[j]-5*p[j]+4*q[j]-d[j])*t*t+(3*p[j]-3*q[j]+d[j]-a[j])*t*t*t)
      spots.push([at(0),at(1),at(2),...[3,4].map(j=>p[j]+(q[j]-p[j])*t),(t<.5?p[5]:q[5])||color])
    }
  }
  for(const [i,[x,y,z,h,d,hue]] of spots.entries()) {
    const u=spots[Math.max(0,i-1)], v=spots[Math.min(spots.length-1,i+1)]
    const run=(v[0]-u[0])*c-(v[2]-u[2])*s, rise=v[1]-u[1]
    const step=Math.hypot(v[0]-u[0],rise,v[2]-u[2])/(i&&i<spots.length-1?2:1)
    b(x,y,z,Math.max(3.1*step,.8*Math.min(h,d),fine),Math.max(h,fine),Math.max(d,fine),hue,false,Math.atan2(rise,run),yaw,shape,opts)
  }
}

// One tuft, wide at the root and drawn to a point. lock() with options.
export function tuft(b,[x,y,z],[u,v,t],h,d,color,opts) {
  const dx=u-x, dy=v-y, dz=t-z
  b((x+u)/2,(y+v)/2,(z+t)/2,Math.hypot(dx,dy,dz),h,d,color,false,
    Math.atan2(dy,Math.hypot(dx,dz)),Math.atan2(-dz,dx),'lock',opts)
}

// Rolled edge, speaker surround or bangle. The hoop faces +Z, or +X with
// `side`. `ry` and `rz` radii may differ.
export function hoop(b,x,y,z,r,q,thick,color,{side=false,n=22,...opts}={}) {
  for(let k=0;k<n;k++) {
    const a=(k+.5)*2*Math.PI/n, u=r*Math.cos(a), v=q*Math.sin(a)
    const [du,dv]=[-r*Math.sin(a),q*Math.cos(a)], long=1.5*2*Math.PI/n*Math.hypot(du,dv)
    if(side)b(x,y+v,z+u,long,thick,thick,color,false,Math.atan2(dv,du),-half,'tube',opts)
    else b(x+u,y+v,z,long,thick,thick,color,false,Math.atan2(dv,du),0,'tube',opts)
  }
}

// How far forward an oval reaches at (x,y), to seat features on a face.
export const front=([cx,cy,cz,w,h,d],x,y)=>
  cz+d/2*Math.sqrt(Math.max(0,1-((x-cx)*2/w)**2-((y-cy)*2/h)**2))

// One eye as a skin of its own, pressed into a socket so fur never buries it.
// The sculptor finds ordinary eyes by itself, but on large, turned ones it can
// miss a layer, and that layer then melts into the face. `draw` is gaze() or
// anything else that takes b first.
export function eyeball(b,draw,x,y,z,w,h,yaw,...rest) {
  b(x,y,z,w-.008,h-.008,.55*w-.008,'#161021',false,0,yaw,'oval',{skin:'body',cut:true,k:.006,clump:0,detail:'gloss',fuzz:0,rough:.12})
  // Reflections run deeper, or the pupil bites a corner out of them.
  const skin='eye '+(x<0?'right':'left')
  draw((u,v,t,wide,high,deep,color,lit,rz,ry)=>b(u,v,t,wide,high,deep+(lit?.04*w:0),color,lit,rz,ry,'oval',{skin,k:.0012,detail:'gloss'}),
    x,y,z,w,h,...rest)
}

// Lids for a gaze() eye with the same place, size and yaw. `line` is the open
// upper lid on the face; `shut` the closed shell for the hidden `lids` joint.
export function lidLine(b,x,y,z,w,h,yaw,color,opts={}) {
  const {from=.06,to=.94,thick=.13,drop=0,lower=false,...rest}=opts
  const c=Math.cos(yaw), s=Math.sin(yaw), out=yaw<0?-1:1, points=[]
  for(let k=0;k<=6;k++) {
    // Starts at the inner corner and grows heavier toward the outer one.
    const t=from+(to-from)*k/6, a=Math.PI*t*(lower?-1:1)
    const u=-out*.5*Math.cos(a)*w, v=(.5*Math.sin(a)-(lower?0:drop*Math.sin(a)))*h, q=(.13+.12*Math.sin(Math.PI*t))*w
    const r=thick*h*(.55+.75*t)*(k%6?1:.6)
    points.push([x+u*c+q*s,y+v,z+q*c-u*s,r,1.5*r])
  }
  limb(b,points,color,{yaw,...rest})
}
export function shut(b,x,y,z,w,h,yaw,color,lash,skin) {
  const c=Math.cos(yaw), s=Math.sin(yaw)
  b(x,y,z,1.08*w,1.05*h,.84*w,color,false,0,yaw,'oval',{skin,k:.004})
  const points=[]
  for(let k=0;k<=6;k++) {
    const u=(k/3-1)*.46, v=-.08-.17*(1-(u/.46)**2), q=.42*Math.sqrt(1-(u/.54)**2-(v/.525)**2)+.01
    points.push([x+(u*c+q*s)*w,y+v*h,z+(q*c-u*s)*w,.085*h,.05*w])
  }
  limb(b,points,lash,{yaw,skin,k:.004})
}
