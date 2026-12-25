// Fills in everything the authors left out: which parts melt together, which
// stay crisp, how glossy they are, and how the triangle budget is shared.
import {compile,thickness} from './shapes.js'

export const details=['none','fur','knit','denim','leather','metal','gloss']
const roughness={gloss:.12,metal:.3,leather:.5}, fuzziness={fur:1,knit:.5,denim:.25}
const budgets={hero:24000,rob:18000,partner:18000,guitar:8000,drums:8000}
export const triangles=rig=>rig.budget||budgets[rig.id]||(rig.line||rig.walker?9000:rig.prop?2000:18000)

// Joints that bend at runtime keep their sampled sweep in City.json. They are
// still sculpted for previews, on top of the character's own budget.
export const bends=(rig,joint)=>joint.id==='coil'||joint.id==='tail'&&(rig.id==='fleur'||rig.id==='molly')

// An eye is a run of flattened ovals, each smaller and further forward than
// the last, finished with lit reflections. Each run becomes a small skin of
// its own with a hair's breadth of blending, so the iris, pupil and lights
// are cut as clean curves on one surface instead of a stack of shells.
function eyes(parts) {
  const found=new Map()
  const loose=q=>q&&q.skin==null&&!q.cut&&!q.paint&&q.shape==='oval'
  let count=0
  parts.forEach((g,i)=>{
    if(!g.glow||!loose(g)||Math.max(g.w,g.h)>.09||found.has(g))return
    const near=q=>loose(q)&&!found.has(q)&&Math.max(q.w,q.h)<.34&&Math.hypot(q.x-g.x,q.y-g.y)<.09&&Math.abs(q.z-g.z)<.16
    const run=[g]
    for(let j=i-1,skipped=0;j>=0&&skipped<2;j--) {
      if(near(parts[j])&&parts[j].d<=.72*Math.min(parts[j].w,parts[j].h))run.push(parts[j])
      else skipped++
    }
    for(let j=i+1;near(parts[j])&&Math.max(parts[j].w,parts[j].h)<.05;j++)run.push(parts[j])
    // A glowing bead on its own is a lamp or a jewel, not a reflection.
    if(run.some(q=>!q.glow&&Math.max(q.w,q.h)>1.6*Math.max(g.w,g.h))) {
      for(const q of run)found.set(q,'eye '+count)
      count++
    }
  })
  return found
}

function resolve(p,eye) {
  const thin=thickness(p), widest=Math.max(p.w,p.h,p.d)
  if(!(thin>0))throw Error('Empty shape')
  let skin=p.skin
  if(eye)skin=eye
  else if(p.cut||p.paint)skin??='body'
  else if(skin===undefined)skin=p.glow||thin<.016||widest<.035?null:'body'
  // A voxel mesh cannot hold a hair or a sheet of card.
  else if(skin!==null&&thin<.011)skin=null
  const detail=p.detail??(eye?'gloss':'none')
  if(!details.includes(detail))throw Error('Unknown surface detail '+detail)
  const rgb=/^#([0-9a-f]{6})$/i.exec(p.color)
  if(!rgb)throw Error('Unknown colour '+p.color)
  const n=parseInt(rgb[1],16)
  return {x:p.x,y:p.y,z:p.z,w:p.w,h:p.h,d:p.d,rz:p.rz||0,ry:p.ry||0,shape:p.shape||'box',skin,
    // An eye nobody styled presses its own socket, so fur never buries it.
    socket:!!eye&&p.skin===undefined&&thin>.04,
    k:eye?.0012:Math.max(.001,p.k??Math.min(.022,.35*thin)),cut:!!p.cut,paint:!!p.paint,feather:p.feather??.004,
    clump:eye?0:p.clump||0,flow:p.flow||(p.shape==='lock'?null:[0,-1,-.35]),
    own:p.fuzz!==undefined||p.rough!==undefined||p.detail!==undefined,
    look:[n>>16,n>>8&255,n&255,Math.round((p.glow?2.6:.16)/4*255),
      Math.max(1,Math.round((p.rough??roughness[detail]??.8)*255)),
      Math.round((p.fuzz??fuzziness[detail]??0)*255),details.indexOf(detail)]}
}

export function plan(rig) {
  const total=triangles(rig)
  const joints=rig.joints.filter(j=>j.parts.length).map(j=>{
    const crisp=eyes(j.parts), lo=[1/0,1/0,1/0], hi=[-1/0,-1/0,-1/0]
    const parts=j.parts.map(p=>{
      try {return resolve(p,crisp.get(p))}
      catch(e) {throw Error(`${rig.id} ${j.id}: ${e.message}`)}
    })
    for(const p of parts) if(!p.cut&&!p.paint) {
      const s=compile(p)
      for(const [i,[c,e]] of [[s.x,s.ex],[s.y,s.ey],[s.z,s.ez]].entries()) {
        lo[i]=Math.min(lo[i],c-e)
        hi[i]=Math.max(hi[i],c+e)
      }
    }
    const [a,b,c]=hi.map((v,i)=>v-lo[i])
    return {id:j.id,pivot:[j.x,j.y,j.z],pos:[-100*j.z,100*j.x,100*j.y],parent:j.parent,parts,area:1.2*(a*b+b*c+c*a)}
  })
  const weight=j=>j.area**.7*(j.id==='head'?2.1:j.parent==='head'?1.6:1)+.01
  const sum=joints.filter(j=>!bends(rig,j)).reduce((n,j)=>n+weight(j),0)
  for(const j of joints) {
    j.budget=Math.round(bends(rig,j)?Math.min(3600,.2*total):total*weight(j)/sum)
    // Start about seven times denser than the budget, then spend it well.
    const fine=j.id==='head'||j.parent==='head'
    const ideal=Math.sqrt(2*j.area/(7*j.budget))
    j.voxel=Math.min(fine?.008:rig.prop?.03:.011,Math.max(fine?.0055:.0065,ideal))
  }
  return {id:rig.mesh||rig.id,ground:rig.ground??0,joints}
}
