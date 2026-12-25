// Closed shells for the parts that must stay crisp: eyes, studs, buckles and
// anything thinner than a voxel. Same outlines as SnazMeshBatch.h, but every
// position is shared so the result stays watertight.
const TIP=Math.sqrt(6.75)

// Returns {p:[x,y,z...],n:[...],i:[...]} in rig metres, anticlockwise outside.
export function shell(s,lod=0) {
  const p=[], n=[], idx=[]
  const {a,b,c}=s
  function vertex(x,y,z,u,v,w) {
    const d=Math.hypot(u,v,w)||1
    u/=d; v/=d; w/=d
    p.push(s.x+x*s.xx+y*s.yx+z*s.zx,s.y+x*s.xy+y*s.yy,s.z+x*s.xz+y*s.yz+z*s.zz)
    n.push(u*s.xx+v*s.yx+w*s.zx,u*s.xy+v*s.yy,u*s.xz+v*s.yz+w*s.zz)
    return p.length/3-1
  }
  const size=2*Math.max(b,c,s.type===1||s.type===3?a:0)
  if(s.type===0) {
    // A chamfered box: three spans a side, corners bent to a round normal.
    const r=lod>1?.0001:Math.min(.006,.28*s.least)
    const lines=h=>lod>1?[-h,h]:[-h,-(h-r),h-r,h], G=[lines(a),lines(b),lines(c)], last=G[0].length-1
    const seen=new Map()
    const at=(i,j,k)=>{
      const key=i*16+j*4+k
      if(!seen.has(key)) {
        const q=[G[0][i],G[1][j],G[2][k]], h=[a,b,c]
        const inner=q.map((v,m)=>Math.max(r-h[m],Math.min(h[m]-r,v))), o=q.map((v,m)=>v-inner[m])
        const d=Math.hypot(...o)
        seen.set(key,vertex(...inner.map((v,m)=>v+o[m]/d*r),...o))
      }
      return seen.get(key)
    }
    for(let m=0;m<3;m++) for(const side of [0,last]) for(let u=0;u<last;u++) for(let v=0;v<last;v++) {
      const q=(i,j)=>{const g=[0,0,0]; g[m]=side; g[(m+1)%3]=i; g[(m+2)%3]=j; return at(...g)}
      const f=[q(u,v),q(u+1,v),q(u+1,v+1),q(u,v+1)]
      if(!side)f.reverse()
      idx.push(f[0],f[1],f[2],f[0],f[2],f[3])
    }
    return {p,n,i:idx}
  }
  const wanted=size<.012?6:size<.022?8:size<.045?12:size<.09?16:size<.17?22:28
  const around=Math.max(5,Math.round(wanted*[1,.7,.45][lod]))
  const pipe=s.type===2, cone=s.type===4, lock=s.type===5
  const rings=pipe||cone?1:Math.max(3,Math.round(around*(lock?.6:.5)))
  const root=v=>Math.abs(v)<1e-6?0:Math.sign(v)*Math.sqrt(Math.abs(v))
  const point=(j,i)=>{
    const v=Math.PI*(j/rings-.5), u=i*2*Math.PI/around
    let S=Math.sin(u), C=Math.cos(u)
    if(pipe)return [j?a:-a,b*C,c*S,0,C/b,S/c]
    if(cone)return [-a,b*C,c*S,.5/a,C/b,S/c]
    if(lock) {
      const t=.5*(1+Math.sin(v)), q=Math.sqrt(6.75*t), r=q*(1-t)
      return [a*(2*t-1),b*(C*r+1.36*t*(1-t)),c*S*r,
        -.5*(1.36*(1-2*t)*C+3.375*(1-3*t)/q)/a,C/b,S/c]
    }
    const r=Math.cos(v), q=[Math.sin(v),r*C,r*S].map(s.type===3?root:x=>x)
    const m=s.type===3?q.map(x=>x*x*x):q
    return [a*q[0],b*q[1],c*q[2],m[0]/a,m[1]/b,m[2]/c]
  }
  // Poles are single vertices, so there are no degenerate slivers.
  const flat=pipe||cone
  const from=flat?0:1, to=flat?(cone?0:1):rings-1, first=p.length/3
  for(let j=from;j<=to;j++) for(let i=0;i<around;i++) vertex(...point(j,i))
  const ring=(j,i)=>first+(j-from)*around+i%around
  for(let j=from;j<to;j++) for(let i=0;i<around;i++)
    idx.push(ring(j,i),ring(j+1,i),ring(j+1,i+1),ring(j,i),ring(j+1,i+1),ring(j,i+1))
  const cap=(x,rim,out)=>{
    const m=vertex(x,0,0,out,0,0)
    for(let i=0;i<around;i++) idx.push(m,...(out<0?[rim(i),rim(i+1)]:[rim(i+1),rim(i)]))
  }
  if(flat) {
    // Ends carry their own flat normals; positions still match the rim.
    for(const e of cone?[-1]:[-1,1]) {
      const start=p.length/3
      for(let i=0;i<around;i++) {const q=point(e<0?0:1,i); vertex(q[0],q[1],q[2],e,0,0)}
      cap(e*a,i=>start+i%around,e)
    }
    if(cone) {
      const tip=[]
      for(let i=0;i<around;i++) {const u=(i+.5)*2*Math.PI/around; tip.push(vertex(a,0,0,.5/a,Math.cos(u)/b,Math.sin(u)/c))}
      for(let i=0;i<around;i++) idx.push(ring(0,i),tip[i],ring(0,i+1))
    }
  } else {
    cap(-a,i=>ring(from,i),-1)
    cap(a,i=>ring(to,i),1)
  }
  return {p,n,i:idx.reverse()}
}
