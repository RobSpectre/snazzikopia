// Windows, sills, trim and roofs leave with the wall that carries them. Each
// cutaway tile is six metres across and a tower is wider, so a piece looks up
// its wall instead of trusting the tile it happens to stand in.
const span=p=>{
  const c=Math.abs(Math.cos(p.ry||0)), s=Math.abs(Math.sin(p.ry||0))
  const x=(p.w*c+p.d*s)/2, z=(p.w*s+p.d*c)/2
  return {p,x0:p.x-x,x1:p.x+x,z0:p.z-z,z1:p.z+z,y0:p.y-p.h/2,y1:p.y+p.h/2,size:p.w*p.d*p.h}
}
// The hull of a building with rooms cut into it still is its wall (shell:true).
const free=p=>!(p.hidden&&!p.shell||p.sky||p.cutaway||p.group||p.batch)
const reach=.6, foot=.4, perch=.3
// Balconies and fire escapes say so themselves, with overhang:true.
const out=a=>a.p.overhang?1.4:reach
// Knee-high things that stick out of a front go with it too: the base of a
// column, a doorstep, a bench under the window. Floors and curbs stay.
// What stands in a shop window is part of the shop, however low it is. It says
// so itself, with inside:true.
const skirt=(a,w)=>a.p.inside||(a.y1>.25&&Math.min(a.x1-a.x0,a.z1-a.z0)<2.6&&
  (a.x0<w.x0-.02||a.x1>w.x1+.02||a.z0<w.z0-.02||a.z1>w.z1+.02))

export function hosts(boxes) {
  const parts=boxes.filter(free).map(span)
  const walls=parts.filter(a=>a.y1-a.y0>=3&&Math.max(a.x1-a.x0,a.z1-a.z0)>=3).sort((a,b)=>b.size-a.size)
  const carrier=a=>walls.find(w=>w.size>a.size&&a.x0>=w.x0-out(a)&&a.x1<=w.x1+out(a)&&a.z0>=w.z0-out(a)&&a.z1<=w.z1+out(a)&&
    a.y0>=w.y0-foot&&a.y0<=w.y1+perch)
  const root=new Map()
  // Walls run from large to small, so a setback finds the tower below it first.
  for(const w of walls) { const on=carrier(w); root.set(w.p,on?root.get(on.p):w.p) }
  for(const a of parts) if(!root.has(a.p)) {
    const on=carrier(a)
    if(on&&(a.y1>1.5||skirt(a,on))) root.set(a.p,root.get(on.p))
  }
  return root
}
