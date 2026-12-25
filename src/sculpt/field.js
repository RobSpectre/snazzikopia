import {compile,distance,swallows,tufts} from './shapes.js'

const furry=(p,q,x,y,z)=>{
  const band=1.6*p.clump+.012
  if(q>band||q<-band)return q
  return q-p.clump*(tufts(p,x,y,z)-.55)*(1-q*q/(band*band))
}

// Give a compiled shape its place in a blend.
export function prepare(p) {
  const s=compile(p)
  s.k=p.k
  let [x,y,z]=p.flow||[s.xx,s.xy,s.xz]
  const l=Math.hypot(x,y,z)||1
  x/=l; y/=l; z/=l
  s.comb=[x,y,z]
  // Fur deeper than the shape itself would tear it apart.
  s.clump=Math.min(p.clump,.3*s.least)
  if(s.clump>0) {
    const f=[x*s.xx+y*s.xy+z*s.xz,x*s.yx+y*s.yy+z*s.yz,x*s.zx+z*s.zz]
    const u=Math.abs(f[1])<.8?[f[2],0,-f[0]]:[0,f[2],-f[1]], m=Math.hypot(...u)
    ;[s.fx,s.fy,s.fz]=f
    ;[s.ux,s.uy,s.uz]=u.map(v=>v/m)
    s.vx=s.fy*s.uz-s.fz*s.uy; s.vy=s.fz*s.ux-s.fx*s.uz; s.vz=s.fx*s.uy-s.fy*s.ux
    const width=Math.max(.04,Math.min(.09,p.clump*4.6))
    s.rows=Math.max(3,Math.round(Math.PI*Math.cbrt(s.a*s.b*s.c)/width))
    s.strands=Math.max(4,Math.min(9,Math.round(2*Math.PI*Math.sqrt(s.b*s.c)/width*1.6)))
    s.seed=Math.round((p.x*7+p.y*13+p.z*29)*1000)|0
  }
  return s
}

// One group of parts that melts together. Queries go through coarse blocks,
// each of which remembers only the parts that can matter inside it.
export class Field {
  constructor(adds,cuts,paints,block,reach) {
    this.adds=adds; this.cuts=cuts; this.paints=paints
    this.block=block
    this.kmax=adds.reduce((k,p)=>Math.max(k,p.k),0)
    this.reach=reach??this.kmax+adds.reduce((k,p)=>Math.max(k,p.clump),0)
    this.all={adds,cuts,paints}
    this.coarse=new Map(); this.lists=new Map()
  }
  near(x,y,z) {
    const b=this.block, i=Math.floor(x/b), j=Math.floor(y/b), k=Math.floor(z/b)
    const key=((i+4096)*8192+j+4096)*8192+k+4096
    let list=this.lists.get(key)
    if(!list) {
      const I=i>>2, J=j>>2, K=k>>2, wide=((I+1024)*2048+J+1024)*2048+K+1024
      let from=this.coarse.get(wide)
      if(!from)this.coarse.set(wide,from=this.gather(this.all,(I*4+2)*b,(J*4+2)*b,(K*4+2)*b,4*b))
      this.lists.set(key,list=this.gather(from,(i+.5)*b,(j+.5)*b,(k+.5)*b,b))
    }
    return list
  }
  gather(from,x,y,z,size) {
    // Half the diagonal, plus slack for the probes that measure a slope.
    const r=size*.87+.009
    const pick=(parts,extra)=>parts.filter(p=>{
      const far=r+extra
      if(Math.abs(x-p.x)>p.ex+far||Math.abs(y-p.y)>p.ey+far||Math.abs(z-p.z)>p.ez+far)return false
      return distance(p,x,y,z)<(p.type===5?1.7:1)*far
    })
    const adds=pick(from.adds,this.reach)
    return {adds,cuts:adds.length?pick(from.cuts,.03):[],paints:adds.length?pick(from.paints,.03):[],
      solid:adds.some(p=>swallows(p,x,y,z,r))}
  }
  // Nearest solid, ignoring blends, for occlusion. Stops caring beyond `d`.
  nearest(x,y,z,d) {
    for(const p of this.near(x,y,z).adds) {
      const u=x-p.x, v=y-p.y, w=z-p.z, far=p.radius+Math.max(0,d)
      if(u*u+v*v+w*w>far*far)continue
      const q=distance(p,x,y,z)
      if(q<d)d=q
    }
    return d
  }
  value(list,x,y,z) {
    let least=1e9, d=1e9
    for(const p of list.adds) {
      if(d>0) {
        const u=x-p.x, v=y-p.y, w=z-p.z, far=p.radius+d+p.k+p.clump
        if(u*u+v*v+w*w>far*far)continue
      }
      let q=distance(p,x,y,z)
      if(p.clump>0)q=furry(p,q,x,y,z)
      if(q<least)least=q
      if(d>1e8)d=q
      else {
        const h=p.k-Math.abs(d-q)
        d=(d<q?d:q)-(h>0?h*h/(4*p.k):0)
      }
    }
    // Many coats lying on each other would swell. Cap what they can add.
    const cap=.27*this.kmax, soft=.13*this.kmax, grown=least-d
    if(grown>cap)d=least-cap-soft*(1-Math.exp((cap-grown)/soft))
    for(const p of list.cuts) {
      const q=-distance(p,x,y,z), h=p.k-Math.abs(d-q)
      d=(d>q?d:q)+(h>0?h*h/(4*p.k):0)
    }
    return d
  }
  // Which part's paint shows here. The proudest one wins, then paint on top.
  owner(list,x,y,z) {
    let least=1e9, best=null
    for(const p of list.adds) {
      let q=distance(p,x,y,z)
      if(p.clump>0)q=furry(p,q,x,y,z)
      if(q<least) {least=q; best=p}
    }
    for(const p of list.cuts) if(-distance(p,x,y,z)>least)best=p
    return best
  }
}
