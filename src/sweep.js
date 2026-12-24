// Samples are [x,y,z,radius,color] in metres, in order from root to tip.
// In Unreal the sample centres and radii form one swept surface. The same
// knots are also tangent-aligned primitives for the offline ray tracer.
export function sweep(b,points) {
  if (points.length<2) throw new Error('A sweep needs at least two samples')
  const unit=([x,y,z])=>{
    const d=Math.hypot(x,y,z)
    if(!(d>1e-6)) throw new Error('Coincident or reversing sweep samples')
    return [x/d,y/d,z/d]
  }
  for(const [i,p] of points.entries()) {
    const [x,y,z,r,color]=p
    if(!(r>0)) throw new Error('A sweep needs positive radii')
    const before=points[i-1], after=points[i+1]
    const lead=before && [x-before[0],y-before[1],z-before[2]]
    const trail=after && [after[0]-x,after[1]-y,after[2]-z]
    const a=unit(lead||trail), c=unit(trail||lead)
    const [dx,dy,dz]=unit(a.map((v,k)=>v+c[k]))
    // Allow for the longer outer edge of a bend, including tight curls.
    const span=Math.max(Math.hypot(...(lead||trail)),Math.hypot(...(trail||lead)))
    const width=span+r*Math.hypot(a[0]-c[0],a[1]-c[1],a[2]-c[2])+.0005
    // Round off a steep taper at either end. At these knots short
    // cylinders would expose the flat disc of every individual sample.
    const slope=Math.abs((after||p)[3]-(before||p)[3])/(span*(before&&after?2:1))
    const cap=slope>.069 && 2*r>width
    b(x,y,z,cap?Math.max(width*2,2*r):width,2*r,2*r,color,false,
      Math.atan2(dy,Math.hypot(dx,dz)),Math.atan2(-dz,dx),cap?'oval':'tube')
  }
}
