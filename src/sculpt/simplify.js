// Quadric edge collapse for a closed mesh whose triangles carry paint labels.
// Borders between paints act as creases, so a marking keeps its outline while
// the plain areas around it give up their triangles.
export function simplifier(pos,tri,label,contrast) {
  const n=pos.length/3, m=label.length
  const P=Float64Array.from(pos), T=Int32Array.from(tri), alive=new Uint8Array(m).fill(1)
  const Q=new Float64Array(10*n), stamp=new Int32Array(n), dead=new Uint8Array(n)
  const around=Array.from({length:n},()=>[])
  let left=m
  function plane(v,a,b,c,d,w) {
    const q=10*v
    Q[q]+=w*a*a; Q[q+1]+=w*a*b; Q[q+2]+=w*a*c; Q[q+3]+=w*a*d; Q[q+4]+=w*b*b
    Q[q+5]+=w*b*c; Q[q+6]+=w*b*d; Q[q+7]+=w*c*c; Q[q+8]+=w*c*d; Q[q+9]+=w*d*d
  }
  const normals=new Float64Array(3*m)
  for(let t=0;t<m;t++) {
    const a=T[3*t], b=T[3*t+1], c=T[3*t+2]
    around[a].push(t); around[b].push(t); around[c].push(t)
    const ux=P[3*b]-P[3*a], uy=P[3*b+1]-P[3*a+1], uz=P[3*b+2]-P[3*a+2]
    const vx=P[3*c]-P[3*a], vy=P[3*c+1]-P[3*a+1], vz=P[3*c+2]-P[3*a+2]
    let x=uy*vz-uz*vy, y=uz*vx-ux*vz, z=ux*vy-uy*vx
    const l=Math.sqrt(x*x+y*y+z*z)
    if(l<1e-14)continue
    x/=l; y/=l; z/=l
    normals[3*t]=x; normals[3*t+1]=y; normals[3*t+2]=z
    const d=-(x*P[3*a]+y*P[3*a+1]+z*P[3*a+2])
    for(const v of [a,b,c])plane(v,x,y,z,d,l)
  }
  // Fence planes along each change of paint, stronger where it shows more.
  for(let t=0;t<m;t++) for(let k=0;k<3;k++) {
    const a=T[3*t+k], b=T[3*t+(k+1)%3]
    let other=-1
    for(const s of around[a]) if(s!==t&&(T[3*s]===b||T[3*s+1]===b||T[3*s+2]===b)) {other=s; break}
    if(other<0||label[other]===label[t])continue
    const ex=P[3*b]-P[3*a], ey=P[3*b+1]-P[3*a+1], ez=P[3*b+2]-P[3*a+2]
    const nx=normals[3*t], ny=normals[3*t+1], nz=normals[3*t+2]
    const x=ey*nz-ez*ny, y=ez*nx-ex*nz, z=ex*ny-ey*nx, l=Math.sqrt(x*x+y*y+z*z)
    if(l<1e-12)continue
    const w=l*l*contrast(label[t],label[other])
    const d=-(x*P[3*a]+y*P[3*a+1]+z*P[3*a+2])/l
    plane(a,x/l,y/l,z/l,d,w); plane(b,x/l,y/l,z/l,d,w)
  }

  // A binary heap in flat arrays. Stale entries are recognised by stamps.
  let size=0, room=m*4+64
  let cost=new Float64Array(room), hu=new Int32Array(room), hv=new Int32Array(room), hs=new Int32Array(room)
  function push(c,u,v,s) {
    if(size===room) {
      const grow=(a,T)=>{const b=new T(room*2); b.set(a); return b}
      cost=grow(cost,Float64Array); hu=grow(hu,Int32Array); hv=grow(hv,Int32Array); hs=grow(hs,Int32Array)
      room*=2
    }
    let i=size++
    while(i) {
      const p=i-1>>1
      if(cost[p]<=c)break
      cost[i]=cost[p]; hu[i]=hu[p]; hv[i]=hv[p]; hs[i]=hs[p]
      i=p
    }
    cost[i]=c; hu[i]=u; hv[i]=v; hs[i]=s
  }
  function pop() {
    const c=cost[--size], u=hu[size], v=hv[size], s=hs[size]
    let i=0
    for(;;) {
      let k=2*i+1
      if(k>=size)break
      if(k+1<size&&cost[k+1]<cost[k])k++
      if(cost[k]>=c)break
      cost[i]=cost[k]; hu[i]=hu[k]; hv[i]=hv[k]; hs[i]=hs[k]
      i=k
    }
    cost[i]=c; hu[i]=u; hv[i]=v; hs[i]=s
  }
  const q=new Float64Array(10), at=new Float64Array(3)
  const error=(x,y,z)=>q[0]*x*x+2*q[1]*x*y+2*q[2]*x*z+2*q[3]*x+q[4]*y*y+2*q[5]*y*z+2*q[6]*y+q[7]*z*z+2*q[8]*z+q[9]
  // Leaves the best meeting point in `at` and returns what it costs.
  function meet(u,v) {
    for(let i=0;i<10;i++)q[i]=Q[10*u+i]+Q[10*v+i]
    const ax=P[3*u], ay=P[3*u+1], az=P[3*u+2], bx=P[3*v], by=P[3*v+1], bz=P[3*v+2]
    const len=(ax-bx)**2+(ay-by)**2+(az-bz)**2
    const mx=(ax+bx)/2, my=(ay+by)/2, mz=(az+bz)/2
    let best=error(mx,my,mz)
    at[0]=mx; at[1]=my; at[2]=mz
    const c0=q[4]*q[7]-q[5]*q[5], c1=q[2]*q[5]-q[1]*q[7], c2=q[1]*q[5]-q[2]*q[4]
    const det=q[0]*c0+q[1]*c1+q[2]*c2, trace=q[0]+q[4]+q[7]
    if(Math.abs(det)>1e-5*trace*trace*trace) {
      const x=-(c0*q[3]+c1*q[6]+c2*q[8])/det
      const y=-(c1*q[3]+(q[0]*q[7]-q[2]*q[2])*q[6]+(q[1]*q[2]-q[0]*q[5])*q[8])/det
      const z=-(c2*q[3]+(q[1]*q[2]-q[0]*q[5])*q[6]+(q[0]*q[4]-q[1]*q[1])*q[8])/det
      if((x-mx)**2+(y-my)**2+(z-mz)**2<len) {
        const e=error(x,y,z)
        if(e<best) {best=e; at[0]=x; at[1]=y; at[2]=z}
      }
    }
    for(const [x,y,z] of [[ax,ay,az],[bx,by,bz]]) {
      const e=error(x,y,z)
      if(e<best-1e-18) {best=e; at[0]=x; at[1]=y; at[2]=z}
    }
    // Even out flat regions instead of leaving them to rounding noise.
    return Math.max(0,best)+1e-6*len*len
  }
  const offer=(u,v)=>{const c=meet(u,v); push(c,u,v,stamp[u]+stamp[v])}
  const mark=new Int32Array(n)
  let tick=0
  for(let t=0;t<m;t++) for(let k=0;k<3;k++) {
    const a=T[3*t+k], b=T[3*t+(k+1)%3]
    if(a<b)offer(a,b)
  }
  function flips(v,other) {
    for(const t of around[v]) {
      if(!alive[t])continue
      const a=T[3*t], b=T[3*t+1], c=T[3*t+2]
      if(a===other||b===other||c===other)continue
      const [p,r]=a===v?[b,c]:b===v?[c,a]:[a,b]
      const ux=P[3*r]-P[3*p], uy=P[3*r+1]-P[3*p+1], uz=P[3*r+2]-P[3*p+2]
      const turn=(x,y,z)=>{
        const vx=x-P[3*p], vy=y-P[3*p+1], vz=z-P[3*p+2]
        return [uy*vz-uz*vy,uz*vx-ux*vz,ux*vy-uy*vx]
      }
      const o=turn(P[3*v],P[3*v+1],P[3*v+2]), w=turn(at[0],at[1],at[2])
      const lo=Math.hypot(...o), lw=Math.hypot(...w)
      if(lw<1e-10||o[0]*w[0]+o[1]*w[1]+o[2]*w[2]<.25*lo*lw)return true
      // No needles: they catch the light and fold when the skin settles.
      const reach=Math.max(ux*ux+uy*uy+uz*uz,(at[0]-P[3*p])**2+(at[1]-P[3*p+1])**2+(at[2]-P[3*p+2])**2)
      if(lw<.04*reach&&lw<lo)return true
    }
    return false
  }
  function run(target) {
    while(left>target&&size) {
      const u=hu[0], v=hv[0], s=hs[0]
      pop()
      if(dead[u]||dead[v]||s!==stamp[u]+stamp[v])continue
      // Two closed fans may only share the pair of corners beside the edge.
      tick++
      let shared=0
      for(const t of around[u]) if(alive[t]) for(let k=0;k<3;k++)mark[T[3*t+k]]=tick
      mark[u]=mark[v]=0
      const near=[]
      for(const t of around[v]) if(alive[t]) for(let k=0;k<3;k++) {
        const w=T[3*t+k]
        if(w===v||w===u)continue
        if(mark[w]===tick) {shared++; mark[w]=-tick}
        else if(mark[w]!==-tick) {mark[w]=-tick; near.push(w)}
      }
      if(shared!==2)continue
      meet(u,v)
      if(flips(u,v)||flips(v,u))continue
      P[3*u]=at[0]; P[3*u+1]=at[1]; P[3*u+2]=at[2]
      for(let i=0;i<10;i++)Q[10*u+i]+=Q[10*v+i]
      const fan=[]
      for(const t of around[u]) if(alive[t]) {
        if(T[3*t]===v||T[3*t+1]===v||T[3*t+2]===v) {alive[t]=0; left--}
        else fan.push(t)
      }
      for(const t of around[v]) if(alive[t]) {
        for(let k=0;k<3;k++) if(T[3*t+k]===v)T[3*t+k]=u
        fan.push(t)
      }
      around[u]=fan; around[v]=[]
      dead[v]=1
      stamp[u]+=stamp[v]+1
      tick++
      for(const t of fan) for(let k=0;k<3;k++) {
        const w=T[3*t+k]
        if(w!==u&&mark[w]!==tick) {mark[w]=tick; offer(u,w)}
      }
    }
  }
  return function(target) {
    run(target)
    const names=new Int32Array(n).fill(-1), p=[], t=[], l=[]
    for(let i=0;i<m;i++) if(alive[i]) {
      for(let k=0;k<3;k++) {
        const v=T[3*i+k]
        if(names[v]<0) {names[v]=p.length/3; p.push(P[3*v],P[3*v+1],P[3*v+2])}
        t.push(names[v])
      }
      l.push(label[i])
    }
    return {pos:Float64Array.from(p),tri:Int32Array.from(t),label:Int32Array.from(l)}
  }
}
