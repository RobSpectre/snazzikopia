// Signed distances for the authored shapes. Everything here is in rig metres,
// +Y up and +Z forward. A shape's long axis is its local X, as in SnazMeshBatch.h.
const codes={box:0,oval:1,tube:2,soft:3,cone:4,lock:5}
const TIP=Math.sqrt(6.75)

export const thickness=p=>p.shape==='lock'||p.shape==='tube'||p.shape==='cone'?
  Math.min(p.h,p.d):Math.min(p.w,p.h,p.d)

export function compile(p) {
  const cz=Math.cos(p.rz||0), sz=Math.sin(p.rz||0), cy=Math.cos(p.ry||0), sy=Math.sin(p.ry||0)
  const type=codes[p.shape||'box'], a=p.w/2, b=p.h/2, c=p.d/2
  // Columns of Ry*Rz are the local axes. The lock rises above its own box.
  const s={type,x:p.x,y:p.y,z:p.z,a,b,c,least:Math.min(a,b,c),
    xx:cy*cz,xy:sz,xz:-sy*cz, yx:-cy*sz,yy:cz,yz:sy*sz, zx:sy,zy:0,zz:cy,
    k:0,clump:0,rows:0,strands:0,seed:0,fx:0,fy:0,fz:0,ux:0,uy:0,uz:0,vx:0,vy:0,vz:0,
    round:type===0?Math.min(.012,.3*Math.min(a,b,c)):0,
    ex:0,ey:0,ez:0,radius:0,id:0,look:0}
  const up=type===5?1.36*b:b
  // The farthest any of it reaches from the centre, for quick rejection.
  s.radius=type===1?Math.max(a,b,c):type===5?Math.max(a,Math.hypot(.75*a,1.36*b,c)):Math.hypot(a,b,c)
  s.ex=Math.abs(s.xx)*a+Math.abs(s.yx)*up+Math.abs(s.zx)*c
  s.ey=Math.abs(s.xy)*a+Math.abs(s.yy)*up
  s.ez=Math.abs(s.xz)*a+Math.abs(s.yz)*up+Math.abs(s.zz)*c
  return s
}

export function distance(s,px,py,pz) {
  const dx=px-s.x, dy=py-s.y, dz=pz-s.z
  const x=dx*s.xx+dy*s.xy+dz*s.xz, y=dx*s.yx+dy*s.yy+dz*s.yz, z=dx*s.zx+dz*s.zz
  const a=s.a, b=s.b, c=s.c
  switch(s.type) {
  case 1: {
    const u=x/a, v=y/b, w=z/c
    const k=Math.sqrt(u*u+v*v+w*w)
    if(k<1e-4)return -s.least
    const g=Math.sqrt(u*u/(a*a)+v*v/(b*b)+w*w/(c*c))
    return (k-1)*k/g
  }
  case 3: {
    const u=x/a, v=y/b, w=z/c, uu=u*u, vv=v*v, ww=w*w
    const q=Math.sqrt(uu*uu+vv*vv+ww*ww), k=Math.sqrt(q)
    if(k<1e-3)return -s.least
    const gu=uu*u/a, gv=vv*v/b, gw=ww*w/c
    return (k-1)*k*q/Math.sqrt(gu*gu+gv*gv+gw*gw)
  }
  case 0: {
    const r=s.round
    const u=Math.abs(x)-a+r, v=Math.abs(y)-b+r, w=Math.abs(z)-c+r
    const ou=u>0?u:0, ov=v>0?v:0, ow=w>0?w:0
    return Math.sqrt(ou*ou+ov*ov+ow*ow)+Math.min(0,Math.max(u,v,w))-r
  }
  case 2: {
    const v=y/b, w=z/c, k=Math.sqrt(v*v+w*w)
    const side=k<1e-4?-Math.min(b,c):(k-1)*k/Math.sqrt(v*v/(b*b)+w*w/(c*c))
    const end=Math.abs(x)-a
    // A rounded rim keeps blends off a knife edge. The thin slices of a sweep
    // stay square, or the seams between them would show as ripples.
    const r=a<.012?.0005:Math.min(.01,.35*s.least), i=side+r, j=end+r
    return (i>0&&j>0?Math.sqrt(i*i+j*j):Math.max(i,j))-r
  }
  case 4: {
    const v=y/b, w=z/c, k=Math.sqrt(v*v+w*w)
    const m=k<1e-4?Math.min(b,c):Math.sqrt(y*y+z*z)/k
    const slope=m/(2*a), n=Math.sqrt(1+slope*slope), radial=k*m, tip=x-a
    if(slope*radial>tip) {
      const side=(radial+slope*tip)/n, end=-a-x
      return side>0&&end>0?Math.sqrt(side*side+end*end):Math.max(side,end)
    }
    return Math.sqrt(tip*tip+radial*radial)
  }
  default: {
    const t=.5*(1+x/a)
    const inside=t<0?0:t>1?1:t
    const v=y/b-1.36*inside*(1-inside), w=z/c, e=Math.sqrt(v*v+w*w)
    const m=e<1e-4?Math.min(b,c):Math.sqrt(v*v*b*b+w*w*c*c)/e
    const L=2*a
    if(t>.28) {
      // Radius and bend both lean the surface. Past the end the distance runs
      // from the point itself, which keeps neighbouring tufts apart.
      const root=Math.sqrt(6.75*inside), radius=t>1?TIP*(1-t):root*(1-t)
      const fall=t>1?-TIP:3.375*(1-3*t)/root
      const along=(t-1)*L, radial=e*m
      if(t>1&&radial*TIP*m/L<along)return Math.sqrt(along*along+radial*radial)
      const lean=(fall+(e<1e-4||t>1?0:v/e)*1.36*(1-2*inside))/L
      return (e-radius)/Math.sqrt(1/(m*m)+lean*lean)
    }
    // The root is a paraboloid. Solve its second order distance.
    const f=e*e-6.75*t*(1-t)*(1-t)
    const gx=(6.75*(1-t)*(1-3*t)+(t<0?0:2*v*1.36*(1-2*inside)))/L, gr=2*e/m, q=1/(m*m)
    const g=gx*gx+gr*gr, disc=g-4*q*f
    if(disc<=0)return Math.sqrt(g)/(2*q)
    return 2*f/(Math.sqrt(g)+Math.sqrt(disc))
  }}
}

// True only when a ball is certainly inside. Lets the mesher skip the middle.
export function swallows(s,px,py,pz,r) {
  if(s.type!==1&&s.type!==3)return false
  const dx=px-s.x, dy=py-s.y, dz=pz-s.z
  const u=(dx*s.xx+dy*s.xy+dz*s.xz)/s.a, v=(dx*s.yx+dy*s.yy+dz*s.yz)/s.b, w=(dx*s.zx+dz*s.zz)/s.c
  const k=s.type===1?Math.sqrt(u*u+v*v+w*w):Math.sqrt(Math.sqrt(u**4+v**4+w**4))
  return k+r/s.least<1
}

function hash(i,j,k) {
  let h=Math.imul(i,374761393)+Math.imul(j,668265263)+Math.imul(k,1440662683)|0
  h=Math.imul(h^h>>>13,1274126177)
  return ((h^h>>>16)>>>0)/4294967296
}
// Sculpted fur, 0 in the partings to 1 on the crest of a tuft. Rounded shapes
// are combed like a head of hair: tufts leave the pole that faces against the
// flow, lie over each other like thatch and run along the surface to the far
// side. Locks and tubes get long twisting strands instead.
export function tufts(s,px,py,pz) {
  const dx=px-s.x, dy=py-s.y, dz=pz-s.z
  let x=(dx*s.xx+dy*s.xy+dz*s.xz)/s.a, y=(dx*s.yx+dy*s.yy+dz*s.yz)/s.b, z=(dx*s.zx+dz*s.zz)/s.c
  if(s.type===5||s.type===2||s.type===4) {
    const t=.5*(1+x)
    if(s.type===5)y-=1.36*Math.max(0,t*(1-t))
    const turn=(Math.atan2(z,y)/(2*Math.PI)+.1*t)*s.strands, i=Math.floor(turn), u=2*(turn-i)-1
    const crest=(.7+.3*hash((i+s.strands)%s.strands,7,s.seed))*(1-u*u)
    return .55+(crest-.55)*Math.max(0,Math.min(1,3*t,3.2*(1-t)))
  }
  const l=Math.sqrt(x*x+y*y+z*z)
  if(l<1e-6)return .5
  x/=l; y/=l; z/=l
  const along=x*s.fx+y*s.fy+z*s.fz
  const t=Math.acos(along<-1?-1:along>1?1:-along)*s.rows/Math.PI
  const angle=Math.atan2(x*s.vx+y*s.vy+z*s.vz,x*s.ux+y*s.uy+z*s.uz)/(2*Math.PI)+.5
  const first=Math.floor(t)
  // Soft enough at the tips that light rolls over them instead of pitting.
  let best=.3
  for(let j=first-2;j<=first;j++) {
    if(j<-1)continue
    const count=Math.max(4,Math.round(2*s.rows*Math.sin(Math.PI*Math.min(s.rows,j+1.2)/s.rows)))
    const w=angle*count+.5*(j&1), near=Math.floor(w)
    for(let k=near-1;k<=near+1;k++) {
      const name=((k%count)+count)%count, r=hash(name,j,s.seed), q=hash(name,j,s.seed+31)
      const T=(t-j-.25*q)/(1.95+.5*r)
      if(T<=0||T>=1)continue
      // Widest a third of the way down, then drawn out to a point.
      const wide=.74*(1-T*T*Math.sqrt(T)), u=(w-k-.5-.3*(q-.5)-.22*T*(r-.5))/wide
      const h=(.36+.64*T*(1.75-.75*T))*(.8+.2*r)*(1-u*u)*(T>.8?1-6*(T-.8)*(T-.8):1)
      if(h>best)best=h
    }
  }
  return best
}
