// Finds where the sculpted skin of a half-finished joint lies, so that lids,
// lips, paint and jewellery can be laid on it instead of floating near it.
import {Field,prepare} from './sculpt/field.js'
import {thickness} from './sculpt/shapes.js'

// probe=surface(joint.parts) then probe([x,y,z],[u,v,w]) looks back along the
// direction from outside. Returns the point, its normal and the matching yaw.
export function surface(parts,skin='body') {
  const adds=parts.filter(p=>!p.cut&&!p.paint&&(p.skin===undefined?'body':p.skin)===skin)
    .map(p=>prepare({...p,k:p.k??Math.min(.022,.35*thickness(p)),clump:0}))
  const field=new Field(adds,[],[],.05), list={adds,cuts:[],paints:[]}
  return ([x,y,z],[u,v,w],far=.6)=>{
    const l=Math.hypot(u,v,w)
    u/=l; v/=l; w/=l
    const at=t=>field.value(list,x+u*t,y+v*t,z+w*t)
    let t=far
    for(let i=0;i<90;i++) {
      const d=at(t)
      if(d<1e-4||t<=0)break
      t-=Math.max(2e-4,.8*d)
    }
    t=Math.max(0,t)
    const p=[x+u*t,y+v*t,z+w*t], e=.004
    const n=[0,1,2].map(k=>{
      const a=[...p], b=[...p]
      a[k]+=e; b[k]-=e
      return field.value(list,...a)-field.value(list,...b)
    })
    const m=Math.hypot(...n)||1
    return {p,n:n.map(c=>c/m),yaw:Math.atan2(n[0],n[2])}
  }
}

// Evenly spaced points on a Catmull-Rom curve. Every channel after x, y and z
// (a radius, say) is carried along.
export function spline(points,step) {
  const out=[], last=points.length-1
  for(let i=0;i<last;i++) {
    const [a,p,q,d]=[-1,0,1,2].map(k=>points[Math.max(0,Math.min(last,i+k))])
    const n=Math.max(1,Math.ceil(Math.hypot(q[0]-p[0],q[1]-p[1],q[2]-p[2])/step))
    for(let k=0;k<n;k++) {
      const t=k/n
      out.push(p.map((v,j)=>.5*(2*v+(q[j]-a[j])*t+(2*a[j]-5*v+4*q[j]-d[j])*t*t+(3*v-3*q[j]+d[j]-a[j])*t*t*t)))
    }
  }
  return [...out,[...points[last]]]
}

// rod(from, to, height, depth, color, shape, opts, over) lays one part along a
// line, `over` metres longer than the gap so that a chain closes smoothly.
export const rods=b=>([x,y,z],[u,v,w],h,d,color,shape='tube',opts,over=0,glow=false)=>{
  const flat=Math.hypot(u-x,w-z)
  b((x+u)/2,(y+v)/2,(z+w)/2,Math.hypot(flat,v-y)+over,h,d,color,glow,
    Math.atan2(v-y,flat),Math.atan2(z-w,u-x),shape,opts)
}
