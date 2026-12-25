// Pattern cutting for the costumed Snazzimon. Lofts and ropes lay smoothly
// blended slices along a curve. Seams, buttons and brush marks find the
// surface of the joint being built, so they always sit on the cloth.
import {compile,distance,thickness} from '../sculpt/shapes.js'

const unit=v=>{const d=Math.hypot(...v)||1; return v.map(n=>n/d)}

// n+1 samples of a Catmull-Rom curve through points of any width.
export function curve(points,n) {
  return Array.from({length:n+1},(_,m)=>{
    const at=m/n*(points.length-1), i=Math.min(points.length-2,Math.floor(at)), t=at-i
    const [a,p,q,d]=[-1,0,1,2].map(k=>points[Math.max(0,Math.min(points.length-1,i+k))])
    return p.map((v,j)=>.5*(2*v+(q[j]-a[j])*t+(2*a[j]-5*v+4*q[j]-d[j])*t*t+(3*v-3*q[j]+d[j]-a[j])*t*t*t))
  })
}
const length=points=>points.reduce((s,p,i)=>s+(i?Math.hypot(...[0,1,2].map(k=>p[k]-points[i-1][k])):0),0)

export function craft(rig) {
  const {b}=rig, compiled=new WeakMap()
  const paint=(color,t)=>typeof color==='function'?color(t):color

  // Garments and limbs that hang: rings [x,y,z,width,depth] from end to end.
  function loft(rings,color,opts={},shape='oval',gap=.3) {
    const small=Math.min(...rings.flatMap(r=>r.slice(3)))
    const n=Math.max(rings.length-1,Math.ceil(length(rings)/Math.max(.02,gap*small)))
    curve(rings,n).forEach(([x,y,z,w,d],i)=>
      b(x,y,z,w,.62*Math.min(w,d)+.02,d,paint(color,i/n),false,0,0,shape,{k:.03,...opts}))
  }
  // Round tapering forms: points [x,y,z,radius].
  function rope(points,color,opts={},gap=.45) {
    const thin=points.reduce((s,p)=>s+p[3],0)/points.length
    const n=Math.max(points.length-1,Math.ceil(length(points)/(gap*thin)))
    curve(points,n).forEach(([x,y,z,r],i)=>{
      const w=2*Math.max(.004,r)
      b(x,y,z,w,w,w,paint(color,i/n),false,0,0,'oval',{k:Math.min(.03,.8*r),...opts})
    })
  }
  // A curl of fur: beads along the body, then one lock drawn out to the tip,
  // which stays a sharp point where ever smaller beads would round it off.
  function strand(points,color,opts={}) {
    const path=curve(points,points.length*14), whole=length(path), last=path.at(-1)
    let from, wide=0
    for(let i=0,gone=0,next=0;i<path.length&&gone<.66*whole;i++) {
      if(i)gone+=length([path[i-1],path[i]])
      const [x,y,z,r]=path[i]
      if(gone>.38*whole)from??=path[i]
      if(gone>.56*whole)wide=wide||1.8*r
      if(gone<next)continue
      b(x,y,z,2*r,2*r,2*r,paint(color,gone/whole),false,0,0,'oval',{k:Math.min(.025,.7*r),...opts})
      next=gone+.42*r
    }
    const tip=last.map((v,k)=>v+.1*(v-from[k]))
    bar(from,tip,wide,wide,paint(color,1),'lock',{k:.01,...opts})
  }
  // A thin cord drawn as straight tubes, crisp unless a skin is named.
  function cord(points,r,color,opts={},n=points.length*3) {
    const p=curve(points,n)
    for(let i=0;i<n;i++) bar(p[i],p[i+1],2*r,2*r,paint(color,i/n),'tube',{skin:null,...opts},.6*r)
  }
  // Any long shape from p to q: h thick in the upright plane, d across it.
  function bar([x,y,z],[u,v,t],h,d,color,shape='lock',opts,extra=0) {
    const dx=u-x, dy=v-y, dz=t-z
    b((x+u)/2,(y+v)/2,(z+t)/2,Math.hypot(dx,dy,dz)+extra,h,d,color,false,
      Math.atan2(dy,Math.hypot(dx,dz)),Math.atan2(-dz,dx),shape,opts)
  }
  // A rolled hem or tyre round a centre. `lift(angle)` tilts or scallops it.
  // Angle 0 is the front, a quarter turn is +X.
  function hoop([x,y,z],rx,rz,r,color,opts={},{n=26,from=0,to=2*Math.PI,lift=()=>0,upright=false}={}) {
    const at=a=>upright?[x+(upright==='x'?0:rx*Math.sin(a)),y+rz*Math.cos(a),z+(upright==='x'?rx*Math.sin(a):0)]
      :[x+rx*Math.sin(a),y+lift(a),z+rz*Math.cos(a)]
    for(let i=0;i<n;i++) {
      const a=from+(to-from)*i/n, c=from+(to-from)*(i+1)/n
      bar(at(a),at(c),2*r,2*r,paint(color,i/n),'tube',{k:.6*r,...opts},.7*r)
    }
  }

  function field(parts,x,y,z) {
    let d=1e9
    for(const p of parts) if(!p.cut) {
      const q=distance(compiled.get(p),x,y,z), k=p.k??Math.min(.022,.35*thickness(p)), h=k-Math.abs(d-q)
      d=Math.min(d,q)-(d<1e8&&h>0?h*h/(4*k):0)
    }
    return d
  }
  // First point of the current joint's soft skins met from `from` along `way`.
  // A near miss settles on the closest part of the outline.
  function touch(from,way,skin,lift=0) {
    const parts=rig.actor.joints.at(-1).parts.filter(p=>!p.cut&&!p.paint&&p.skin!==null&&!p.glow&&
      (!skin||(p.skin??'body')===skin)&&thickness(p)>.011)
    for(const p of parts) if(!compiled.has(p))compiled.set(p,compile(p))
    const w=unit(way)
    let [x,y,z]=from, near=.06, rim
    for(let i=0,gone=0;i<220&&gone<4;i++) {
      const d=field(parts,x,y,z)
      if(d<near) {near=d; rim=[x-w[0]*lift,y-w[1]*lift,z-w[2]*lift]}
      if(d<.0006)return rim
      const s=Math.max(.0008,.7*d)
      gone+=s; x+=w[0]*s; y+=w[1]*s; z+=w[2]*s
    }
    if(rim)return rim
    throw Error(`Nothing to sew to at ${from.map(v=>v.toFixed(3))} on ${rig.actor.id} ${rig.actor.joints.at(-1).id}`)
  }
  const front=(x,y,lift=0,skin)=>touch([x,y,1.6],[0,0,-1],skin,lift)
  const back=(x,y,lift=0,skin)=>touch([x,y,-1.6],[0,0,1],skin,lift)

  // Paint strokes: points [x,y,radius] projected onto the front or the back.
  function brush(points,color,{from=front,n=points.length*5,...opts}={}) {
    for(const [x,y,r] of curve(points,n)) {
      const p=from(x,y,0,opts.skin)
      b(...p,2*r,2*r,Math.max(.05,2*r),color,false,0,0,'oval',{paint:true,...opts})
    }
  }
  // A sewn-on patch: overlapping scraps that follow the cloth they cover.
  function patch(x,y,w,h,color,{from=front,turn=0,thick=.016}={}) {
    const nx=Math.max(2,Math.round(w/.055)), ny=Math.max(2,Math.round(h/.055)), c=Math.cos(turn), s=Math.sin(turn)
    const tile=1.6*Math.max(w/nx,h/ny)
    for(let i=0;i<nx;i++) for(let j=0;j<ny;j++) {
      const u=(i/(nx-1)-.5)*(w-tile), v=(j/(ny-1)-.5)*(h-tile)
      const [px,py,pz]=from(x+u*c-v*s,y+u*s+v*c,0,'body')
      b(px,py,pz,tile,tile,2*thick,color,false,turn,0,'soft',{k:.006,skin:'body'})
    }
  }
  // Running stitches along a projected path.
  function stitch(points,color,{from=front,dash=.036,gap=.032,r=.0055,skin,cross=false}={}) {
    const line=curve(points.map(([x,y])=>from(x,y,.002,skin)),points.length*8), total=length(line)
    const at=s=>{
      for(let i=1;i<line.length;i++) {
        const d=length([line[i-1],line[i]])
        if(s<=d||i===line.length-1)return line[i-1].map((v,k)=>v+(line[i][k]-v)*Math.min(1,s/d))
        s-=d
      }
    }
    const n=Math.max(1,Math.round((total+gap)/(dash+gap)))
    for(let i=0;i<n;i++) {
      const s=(total+gap)*i/n, p=at(s), q=at(Math.min(total,s+dash))
      if(cross) {
        const [ux,uy]=unit([q[0]-p[0],q[1]-p[1]]), m=p.map((v,k)=>(v+q[k])/2)
        bar([m[0]-uy*dash*.6,m[1]+ux*dash*.6,m[2]],[m[0]+uy*dash*.6,m[1]-ux*dash*.6,m[2]],2.4*r,2.4*r,color,'tube',{skin:null})
      } else bar(p,q,2*r,2.2*r,color,'tube',{skin:null})
    }
  }
  // Polished brass jingle bell, open slot down. Little ones are sculpted.
  function bell([x,y,z],r,color='#ffb548') {
    const brass={skin:r>.05?null:'brass',k:.004,detail:'metal',rough:.22,fuzz:0}
    b(x,y,z,2*r,1.94*r,2*r,color,false,0,0,'oval',brass)
    b(x,y,z,.24*r,2.24*r,2.24*r,'#d98a35',false,Math.PI/2,0,'tube',brass)
    if(r>.05) {
      b(x,y+1.05*r,z,.5*r,.34*r,.5*r,color,false,0,0,'oval',brass)
      b(x,y-.62*r,z+.3*r,.24*r,.9*r,1.5*r,'#3a2433',false,0,0,'oval',brass)
    }
  }
  // Soft closed eyelid with a smiling lash line, for the lids joint.
  function lid(x,y,z,w,h,yaw,color,line) {
    b(x,y,z,w*1.1,h*1.06,.84*w,color,false,0,yaw,'oval',{skin:'lid'+(x>0),k:.01})
    const c=Math.cos(yaw), s=Math.sin(yaw), at=(u,v,t)=>[x+u*c*w+t*s*w,y+v*h,z+t*c*w-u*s*w]
    const n=8, lash=u=>{
      const v=-.17-.16*(1-4*u*u)
      return at(u,v,.42*Math.sqrt(1-(u/.55)**2-(v/.53)**2)+.012)
    }
    for(let i=0;i<n;i++) bar(lash(-.47+.94*i/n),lash(-.47+.94*(i+1)/n),.016,.016,line,'tube',{skin:null},.006)
  }
  // Unlike the figure's own style(), start from a clean surface every time.
  function style(opts) {
    rig.style(null)
    if(opts)rig.style(opts)
  }
  return {...rig,style,loft,rope,strand,cord,bar,hoop,touch,front,back,brush,patch,stitch,bell,lid}
}
