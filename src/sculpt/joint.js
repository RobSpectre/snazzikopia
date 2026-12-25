// One joint, start to finish: grid the blended field, settle the vertices on
// the surface, cut the triangles along the painted borders, simplify, shade.
import {distance} from './shapes.js'
import {Field,prepare} from './field.js'
import {shell} from './shells.js'
import {simplifier} from './simplify.js'

// 0 0 1, 0 1 0 ... corner offsets of a cell, and its twelve edges.
const corner=Array.from({length:8},(_,i)=>[i&1,i>>1&1,i>>2&1])
const edges=[]
for(let a=0;a<8;a++) for(const b of [1,2,4]) if(!(a&b))edges.push([a,a|b])

function grid(field,h) {
  const lo=[1/0,1/0,1/0], hi=[-1/0,-1/0,-1/0]
  for(const p of field.adds) for(const [i,c,e] of [[0,p.x,p.ex],[1,p.y,p.ey],[2,p.z,p.ez]]) {
    lo[i]=Math.min(lo[i],c-e)
    hi[i]=Math.max(hi[i],c+e)
  }
  const pad=field.reach+2.5*h, first=lo.map(v=>Math.floor((v-pad)/h/4)*4)
  const count=hi.map((v,i)=>(Math.ceil((v+pad)/h/4)*4-first[i]))
  const [nx,ny,nz]=count, sy=nx, sz=nx*ny, total=nx*ny*nz
  if(total>12e6)throw Error('Sculpting grid is too large')
  const value=new Float32Array(total).fill(1)
  for(let k=0;k<nz;k+=4) for(let j=0;j<ny;j+=4) for(let i=0;i<nx;i+=4) {
    const x=(first[0]+i+2)*h, y=(first[1]+j+2)*h, z=(first[2]+k+2)*h, list=field.near(x,y,z)
    if(!list.adds.length)continue
    // Deep inside or well clear, the middle speaks for the whole block.
    const middle=list.solid&&!list.cuts.length?-1:field.value(list,x,y,z)
    const plain=middle===-1||middle>7*h
    for(let c=0;c<4;c++) for(let b=0;b<4;b++) for(let a=0;a<4;a++)
      value[(k+c)*sz+(j+b)*sy+i+a]=plain?middle:field.value(list,(first[0]+i+a)*h,(first[1]+j+b)*h,(first[2]+k+c)*h)||1e-9
  }
  // A cell whose corners touch only across a diagonal would pinch the skin
  // into an open book. Fill the pinch and the surface is a proper manifold.
  const offsets=corner.map(([a,b,c])=>a+b*sy+c*sz)
  const faces=[[0,1,3,2],[4,5,7,6],[0,1,5,4],[2,3,7,6],[0,2,6,4],[1,3,7,5]]
  const cells=[]
  for(let k=0;k<nz-1;k++) for(let j=0;j<ny-1;j++) for(let i=0;i<nx-1;i++) {
    const at=k*sz+j*sy+i
    let mask=0
    for(let c=0;c<8;c++) if(value[at+offsets[c]]<0)mask|=1<<c
    if(mask&&mask!==255)cells.push(at)
  }
  let work=cells
  for(let pass=0;pass<12&&work.length;pass++) {
    const touched=new Set()
    const fill=at=>{
      value[at]=-1e-5
      for(const o of offsets)touched.add(at-o)
    }
    for(const at of work) {
      const inside=offsets.map(o=>value[at+o]<0), n=inside.filter(Boolean).length
      if(!n||n===8)continue
      for(const f of faces) {
        const [a,b,c,d]=f.map(v=>inside[v])
        if(a===c&&b===d&&a!==b)for(const v of f) if(!inside[v])fill(at+offsets[v])
      }
      if(n===2||n===6)for(let c=0;c<4;c++) if(inside[c]===inside[7-c]&&inside.filter(v=>v===inside[c]).length===2)
        for(let v=0;v<8;v++) if(!inside[v])fill(at+offsets[v])
    }
    for(const at of touched)cells.push(at)
    work=[...touched]
  }
  // Surface nets: a vertex per mixed cell, a quad per crossed grid edge.
  const ids=new Map(), pos=[], tri=[]
  cells.sort((a,b)=>a-b)
  for(const at of cells) {
    if(ids.has(at))continue
    let x=0, y=0, z=0, n=0
    for(const [a,b] of edges) {
      const u=value[at+offsets[a]], v=value[at+offsets[b]]
      if(u<0===v<0)continue
      const t=u/(u-v)
      x+=corner[a][0]+(corner[b][0]-corner[a][0])*t
      y+=corner[a][1]+(corner[b][1]-corner[a][1])*t
      z+=corner[a][2]+(corner[b][2]-corner[a][2])*t
      n++
    }
    if(!n)continue
    ids.set(at,pos.length/3)
    const i=at%sy, j=Math.floor(at/sy)%ny, k=Math.floor(at/sz)
    pos.push((first[0]+i+x/n)*h,(first[1]+j+y/n)*h,(first[2]+k+z/n)*h)
  }
  const step=[1,sy,sz]
  for(const at of ids.keys()) for(let m=0;m<3;m++) {
    const u=value[at], v=value[at+step[m]]
    if(u<0===v<0)continue
    const p=step[(m+1)%3], q=step[(m+2)%3]
    const ring=[ids.get(at),ids.get(at-p),ids.get(at-p-q),ids.get(at-q)]
    if(v<0)ring.reverse()
    tri.push(ring)
  }
  return {pos,quads:tri}
}

const tetra=[[1,-1,-1],[-1,-1,1],[-1,1,-1],[1,1,1]]
const g=new Float64Array(4)
// Leaves the unit gradient in g[0..2], its length in g[3], returns the mean.
function gradient(field,x,y,z,e) {
  const list=field.near(x,y,z)
  let gx=0, gy=0, gz=0, sum=0
  for(const [a,b,c] of tetra) {
    const d=field.value(list,x+a*e,y+b*e,z+c*e)
    gx+=a*d; gy+=b*d; gz+=c*d; sum+=d
  }
  const l=Math.sqrt(gx*gx+gy*gy+gz*gz)
  g[0]=l?gx/l:0; g[1]=l?gy/l:1; g[2]=l?gz/l:0; g[3]=l/(4*e)
  return sum/4
}
function settle(field,pos,limit,steps) {
  for(let i=0;i<pos.length;i+=3) {
    const ox=pos[i], oy=pos[i+1], oz=pos[i+2]
    let x=ox, y=oy, z=oz
    for(let s=0;s<steps;s++) {
      const d=gradient(field,x,y,z,.0012)/Math.max(.35,g[3])
      if(!Number.isFinite(d))break
      x-=g[0]*d; y-=g[1]*d; z-=g[2]*d
      const m=Math.hypot(x-ox,y-oy,z-oz)
      if(m>limit) {
        x=ox+(x-ox)*limit/m; y=oy+(y-oy)*limit/m; z=oz+(z-oz)*limit/m
        break
      }
      if(Math.abs(d)<2e-5)break
    }
    pos[i]=x; pos[i+1]=y; pos[i+2]=z
  }
}

function area2(p,a,b,c) {
  const ux=p[3*b]-p[3*a], uy=p[3*b+1]-p[3*a+1], uz=p[3*b+2]-p[3*a+2]
  const vx=p[3*c]-p[3*a], vy=p[3*c+1]-p[3*a+1], vz=p[3*c+2]-p[3*a+2]
  return [uy*vz-uz*vy,uz*vx-ux*vz,ux*vy-uy*vx]
}

// Loose crumbs come from tuft tips the grid only just caught.
function largest(pos,tri,smallest) {
  const up=Int32Array.from({length:pos.length/3},(_,i)=>i)
  const root=i=>{while(up[i]!==i)i=up[i]=up[up[i]]; return i}
  for(let t=0;t<tri.length;t+=3) for(const k of [1,2])up[root(tri[t+k])]=root(tri[t])
  const count=new Map()
  for(let t=0;t<tri.length;t+=3)count.set(root(tri[t]),(count.get(root(tri[t]))||0)+1)
  const most=Math.max(...count.values())
  return tri.filter((_,i)=>{const n=count.get(root(tri[i-i%3])); return n>=smallest||n===most})
}

// Paint classes: every distinct colour and surface gets a small number.
class Palette {
  constructor() {this.names=new Map(); this.looks=[]; this.pairs=new Map()}
  add(look) {
    const key=look.join()
    if(!this.names.has(key)) {this.names.set(key,this.looks.length); this.looks.push(look)}
    return this.names.get(key)
  }
  over(base,paint) {
    if(paint.own)return paint.id
    const key=base*65536+paint.id
    if(!this.pairs.has(key)) {
      const a=this.looks[base], b=this.looks[paint.id]
      this.pairs.set(key,this.add([b[0],b[1],b[2],b[3],a[4],a[5],a[6]]))
    }
    return this.pairs.get(key)
  }
}
const hard=p=>p.feather<=.01
function paintAt(field,palette,x,y,z) {
  const list=field.near(x,y,z), p=field.owner(list,x,y,z)
  if(!p)return 0
  let id=p.id
  for(const q of list.paints) if(hard(q)&&distance(q,x,y,z)<0)id=palette.over(id,q)
  return id
}

// Split triangles where the paint changes, at the exact place it changes, so
// a marking ends in a clean brush line instead of a ragged staircase.
function outline(field,palette,pos,tri) {
  const n=pos.length/3, ids=new Int32Array(n)
  for(let i=0;i<n;i++)ids[i]=paintAt(field,palette,pos[3*i],pos[3*i+1],pos[3*i+2])
  const cut=new Map(), out=[], label=[]
  const p=Array.from(pos)
  function split(a,b) {
    if(a>b)[a,b]=[b,a]
    const key=a*4194304+b
    let v=cut.get(key)
    if(v===undefined) {
      let u=0, w=1
      for(let s=0;s<6;s++) {
        const t=(u+w)/2
        const id=paintAt(field,palette,p[3*a]+(p[3*b]-p[3*a])*t,p[3*a+1]+(p[3*b+1]-p[3*a+1])*t,p[3*a+2]+(p[3*b+2]-p[3*a+2])*t)
        if(id===ids[a])u=t
        else w=t
      }
      const t=Math.max(.06,Math.min(.94,(u+w)/2))
      v=p.length/3
      for(let k=0;k<3;k++)p.push(p[3*a+k]+(p[3*b+k]-p[3*a+k])*t)
      cut.set(key,v)
    }
    return v
  }
  const face=(a,b,c,id)=>{out.push(a,b,c); label.push(id)}
  for(let t=0;t<tri.length;t+=3) {
    let [a,b,c]=[tri[t],tri[t+1],tri[t+2]]
    if(ids[a]===ids[b]&&ids[b]===ids[c]) {face(a,b,c,ids[a]); continue}
    if(ids[a]!==ids[b]&&ids[b]!==ids[c]&&ids[c]!==ids[a]) {
      const ab=split(a,b), bc=split(b,c), ca=split(c,a), m=p.length/3
      for(let k=0;k<3;k++)p.push((p[3*ab+k]+p[3*bc+k]+p[3*ca+k])/3)
      face(a,ab,m,ids[a]); face(ab,b,m,ids[b]); face(b,bc,m,ids[b])
      face(bc,c,m,ids[c]); face(c,ca,m,ids[c]); face(ca,a,m,ids[a])
      continue
    }
    // Turn it so that a is the odd one out.
    if(ids[a]===ids[b])[a,b,c]=[c,a,b]
    else if(ids[c]===ids[a])[a,b,c]=[b,c,a]
    const ab=split(a,b), ca=split(c,a)
    face(a,ab,ca,ids[a])
    face(ab,b,c,ids[b]); face(ab,c,ca,ids[b])
  }
  return {pos:p,tri:out,label}
}

const eye=name=>name.startsWith('eye ')

export function sculptJoint(planned,index,levels=3) {
  const {parts,pivot,voxel,budget}=planned.joints[index]
  const palette=new Palette(), skins=new Map(), crisp=[]
  const group=name=>{
    if(!skins.has(name))skins.set(name,{adds:[],cuts:[],paints:[]})
    return skins.get(name)
  }
  for(const p of parts) {
    const s=prepare(p)
    s.id=palette.add(p.look)
    s.own=p.own; s.feather=p.feather
    if(p.skin===null)crisp.push(s)
    else (p.cut?group(p.skin).cuts:p.paint?group(p.skin).paints:group(p.skin).adds).push(s)
    if(p.socket) {
      const q=prepare({...p,w:p.w-.008,h:p.h-.008,d:p.d-.008,k:.006})
      q.id=s.id
      group('body').cuts.push(q)
    }
  }
  // Everything solid that can shade this joint, whichever joint owns it.
  const solids=planned.joints.flatMap((j,i)=>j.parts.filter(p=>!p.cut&&!p.paint&&(p.skin!==null||Math.min(p.w,p.h,p.d)>.04))
    .map(p=>{const s=prepare({...p,clump:0,k:.001}); s.skin=i===index?p.skin:undefined; return s}))
  const scenes=new Map()
  const scene=skin=>{
    // A skin already knows its own shape, carved mouth included.
    if(!scenes.has(skin))scenes.set(skin,new Field(solids.filter(s=>s.skin!==skin),[],[],.05,.03))
    return scenes.get(skin)
  }
  const wide=new Field(solids,[],[],.1,.15)
  const ground=planned.ground
  function open(own,others,x,y,z,nx,ny,nz) {
    let dark=0, weight=.62
    for(const h of [.008,.02,.045,.09,.15]) {
      const a=x+nx*h, b=y+ny*h, c=z+nz*h
      let d=Math.min(h,b-ground)
      if(h>.03)d=wide.nearest(a,b,c,d)
      else {
        d=others.nearest(a,b,c,d)
        if(own) {const l=own.near(a,b,c); if(l.adds.length)d=Math.min(d,own.value(l,a,b,c))}
      }
      dark+=weight*Math.max(0,.93-Math.max(0,d)/h)
      weight*=.62
    }
    return Math.max(.22,1-.88*dark)
  }

  const out=Array.from({length:levels},()=>({p:[],n:[],c:[],a:[],f:[],i:[]}))
  function vertex(lod,x,y,z,nx,ny,nz,look,rgb,ao,flow) {
    lod.p.push(-100*(z-pivot[2]),100*(x-pivot[0]),100*(y-pivot[1]))
    const byte=v=>Math.max(-127,Math.min(127,Math.round(v*127)))
    lod.n.push(byte(-nz),byte(nx),byte(ny),0)
    lod.c.push(rgb[0],rgb[1],rgb[2],Math.round(255*ao))
    lod.a.push(look[3],look[4],look[5],look[6])
    // The comb direction lies in the surface.
    const [fx,fy,fz]=flow.comb, dot=fx*nx+fy*ny+fz*nz
    let u=fx-dot*nx, v=fy-dot*ny, w=fz-dot*nz
    let l=Math.hypot(u,v,w)
    if(l<.05) {
      [u,v,w]=Math.abs(ny)<.9?[-nx*ny,1-ny*ny,-nz*ny]:[1-nx*nx,-ny*nx,-nz*nx]
      l=Math.hypot(u,v,w)
    }
    lod.f.push(byte(-w/l),byte(u/l),byte(v/l),0)
  }

  // Shells first, so the skins know what is left to spend.
  const spent=out.map(()=>0)
  for(let level=0;level<levels;level++) {
    const lod=out[level], quota=budget*[1,.4,.12][level]
    const meshes=crisp.map(s=>({s,m:shell(s,level)}))
    // Far away the smallest studs and glints are less than a pixel.
    const small=[0,.006,.016][level]
    let kept=meshes.filter(({s})=>Math.max(s.a,s.b,s.c)*2>=small)
    const cost=list=>list.reduce((n,{m})=>n+m.i.length/3,0)
    const share=skins.size?.5:1
    for(let coarse=level+1;cost(kept)>share*quota&&coarse<=2;coarse++)
      kept=kept.map(({s})=>({s,m:shell(s,coarse)}))
    if(level&&cost(kept)>share*quota) {
      kept.sort((a,b)=>b.s.a*b.s.b*b.s.c-a.s.a*a.s.b*a.s.c)
      while(kept.length>1&&cost(kept)>share*quota)kept.pop()
    }
    if(!kept.length)kept=skins.size?[]:meshes.slice(0,1)
    for(const {s,m} of kept) {
      const base=lod.p.length/3, look=palette.looks[s.id], others=scene(null)
      for(let i=0;i<m.p.length;i+=3) {
        const [x,y,z]=m.p.slice(i,i+3), [nx,ny,nz]=m.n.slice(i,i+3)
        const lit=look[3]>60?1:.45+.55*open(null,others,x,y,z,nx,ny,nz)
        vertex(lod,x,y,z,nx,ny,nz,look,look,lit,s)
      }
      for(const i of m.i)lod.i.push(base+i)
      spent[level]+=m.i.length/3
    }
  }

  const raw=[]
  for(const [name,{adds,cuts,paints}] of skins) {
    if(!adds.length)continue
    const h=eye(name)?Math.min(voxel,.0045):voxel, field=new Field(adds,cuts,paints,4*h)
    const {pos,quads}=grid(field,h)
    if(!quads.length)continue
    settle(field,pos,h,3)
    let tri=[]
    const span=(a,b)=>(pos[3*a]-pos[3*b])**2+(pos[3*a+1]-pos[3*b+1])**2+(pos[3*a+2]-pos[3*b+2])**2
    for(const [a,b,c,d] of quads) {
      if(span(a,c)<=span(b,d))tri.push(a,b,c,a,c,d)
      else tri.push(a,b,d,b,c,d)
    }
    if(!eye(name))tri=largest(pos,tri,60)
    const painted=outline(field,palette,pos,tri)
    raw.push({name,field,soft:paints.filter(p=>!hard(p)),h,...painted})
  }
  // Eyes are looked at first, so they get double their share.
  const claim=r=>r.label.length*(eye(r.name)?2:1), all=raw.reduce((n,r)=>n+claim(r),0)
  for(const r of raw) {
    const {field,h}=r
    const reduce=simplifier(r.pos,r.tri,r.label,(a,b)=>{
      const p=palette.looks[a], q=palette.looks[b]
      return .08+2.5*Math.hypot(p[0]-q[0],p[1]-q[1],p[2]-q[2])/441
    })
    for(let level=0;level<levels;level++) {
      const quota=budget*[1,.4,.12][level]
      const target=Math.max(24,Math.floor((quota-spent[level])*claim(r)/all))
      const m=reduce(target), before=m.pos.slice()
      settle(field,m.pos,h*(1+level),3)
      // Back out any move that would turn a triangle over.
      for(let pass=0;pass<4;pass++) {
        let undone=0
        for(let t=0;t<m.tri.length;t+=3) {
          const [a,b,c]=m.tri.subarray(t,t+3), u=area2(before,a,b,c), v=area2(m.pos,a,b,c)
          if(u[0]*v[0]+u[1]*v[1]+u[2]*v[2]>.3*Math.hypot(...u)*Math.hypot(...v))continue
          for(const i of [a,b,c])for(let k=0;k<3;k++) if(m.pos[3*i+k]!==before[3*i+k]) {m.pos[3*i+k]=before[3*i+k]; undone++}
        }
        if(!undone)break
      }
      const lod=out[level], names=new Map(), others=scene(r.name), count=m.pos.length/3
      const facing=new Float64Array(3*count)
      for(let t=0;t<m.tri.length;t+=3) {
        const v=area2(m.pos,m.tri[t],m.tri[t+1],m.tri[t+2])
        for(let k=0;k<3;k++) for(let c=0;c<3;c++)facing[3*m.tri[t+k]+c]+=v[c]
      }
      const shade=Array(count)
      for(let i=0;i<count;i++) {
        const x=m.pos[3*i], y=m.pos[3*i+1], z=m.pos[3*i+2]
        gradient(field,x,y,z,[.0025,.004,.007][level])
        let nx=g[0], ny=g[1], nz=g[2]
        const [a,b,c]=facing.subarray(3*i,3*i+3), l=Math.hypot(a,b,c)||1
        if(!(g[3]>.05)||nx*a+ny*b+nz*c<.3*l) {nx=a/l; ny=b/l; nz=c/l}
        const list=field.near(x,y,z)
        shade[i]={x,y,z,nx,ny,nz,ao:open(field,others,x,y,z,nx,ny,nz)*(eye(r.name)?.3:1)+(eye(r.name)?.7:0),flow:field.owner(list,x,y,z)||field.adds[0],
          soft:r.soft.map(p=>{const t=Math.max(0,Math.min(1,.5-distance(p,x,y,z)/(2*p.feather))); return t*t*(3-2*t)})}
      }
      for(let t=0;t<m.label.length;t++) for(let k=0;k<3;k++) {
        const i=m.tri[3*t+k], key=i*65536+m.label[t]
        let v=names.get(key)
        if(v===undefined) {
          const s=shade[i], look=palette.looks[m.label[t]]
          v=lod.p.length/3
          names.set(key,v)
          let rgb=look
          r.soft.forEach((p,j)=>{
            if(s.soft[j]>0) {const to=palette.looks[p.id]; rgb=[0,1,2].map(c=>rgb[c]+(to[c]-rgb[c])*s.soft[j])}
          })
          vertex(lod,s.x,s.y,s.z,s.nx,s.ny,s.nz,look,rgb,s.ao,s.flow)
        }
        lod.i.push(v)
      }
    }
  }
  return out.map(l=>({pos:Float32Array.from(l.p),nrm:Int8Array.from(l.n),rgba:Uint8Array.from(l.c),
    attr:Uint8Array.from(l.a),flow:Int8Array.from(l.f),idx:Uint32Array.from(l.i)}))
}
