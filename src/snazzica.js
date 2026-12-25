import {figure} from './figure.js'
import {masked} from './forms.js'
import {compile,distance} from './sculpt/shapes.js'

// Snazzica, sculpted like a collectible. Hair, cloth and limbs are drawn as
// tapered strokes along curves, then melted together by the bake. Three shop
// outfits share her face, her joints and their pivots.
const skin='#ffcbb9', warm='#f0997c', blush='#f08f7c', ivory='#fff4d8', silver='#d3dfeb', gold='#ffb957'
const wine='#7f1d42', lips='#c73359', liner='#1b1424', knit='#e2255a', rose='#ff6b8d', plum='#5b3552', bag='#6b3a5a'
const hair='#992e1b', deep='#7c2418', auburn='#b03a22', copper='#d5662c', ginger='#ed8a43'
const sides=[-1,1], TAU=2*Math.PI

const unit=v=>{const l=Math.hypot(...v)||1; return v.map(a=>a/l)}
const cross=([a,b,c],[d,e,f])=>[b*f-c*e,c*d-a*f,a*e-b*d]
const mix=(a,b,t)=>a+(b-a)*t
// A smooth curve through rows of numbers. Columns past x, y and z ride along.
function curve(path,t) {
  const n=path.length-1, i=Math.max(0,Math.min(n-1,Math.floor(t*n))), u=t*n-i
  const p=path[Math.max(0,i-1)], q=path[i], r=path[i+1], v=path[Math.min(n,i+2)]
  return q.map((_,k)=>.5*(2*q[k]+(r[k]-p[k])*u+(2*p[k]-5*q[k]+4*r[k]-v[k])*u*u+(3*q[k]-p[k]-3*r[k]+v[k])*u*u*u))
}
const loop=(n,at)=>Array.from({length:n+1},(_,i)=>at(i*TAU/n))

function sculpt(id,outfit) {
  const {actor,b,bone,style}=figure(id,'home',0,6,0,.785)
  actor.budget=28500
  const wear=look=>{style(null); style(look)}
  const here=()=>actor.joints.at(-1).parts

  // A stroke [x,y,z,width,thickness] that lies flat against whatever `out`
  // points away from. Parts can only roll level, so either the width or the
  // face of the stroke takes the horizontal axis, whichever is nearer to it.
  function stroke(path,color,out,opts,gap=.024) {
    let length=0
    for(let i=1;i<path.length;i++)length+=Math.hypot(...[0,1,2].map(k=>path[i][k]-path[i-1][k]))
    const n=Math.max(3,Math.ceil(length/gap)), long=4.2*length/n
    for(let i=0;i<=n;i++) {
      const [x,y,z,w,t]=curve(path,i/n), a=curve(path,Math.max(0,(i-.5)/n)), c=curve(path,Math.min(1,(i+.5)/n))
      const T=unit([0,1,2].map(k=>c[k]-a[k])), W=unit(cross(T,out(x,y,z))), N=cross(W,T)
      const flat=Math.abs(N[1])<Math.abs(W[1]), Z=flat?N:W, ry=Math.atan2(Z[0],Z[2])
      const wide=Math.max(.004,w), thin=Math.max(.004,t)
      b(x,y,z,long,flat?wide:thin,flat?thin:wide,color,false,
        Math.atan2(T[1],T[0]*Math.cos(ry)-T[2]*Math.sin(ry)),ry,'oval',{flow:T,...opts})
    }
  }
  const around=(cx,cy,cz)=>(x,y,z)=>[x-cx,y-cy,z-cz]
  const level=(cx=0,cz=0)=>(x,y,z)=>[x-cx,0,z-cz]
  const ahead=()=>[0,0,1]
  // Straight wire for piercings, piping and laces.
  function wire(a,c,w,color,opts) {
    const [dx,dy,dz]=c.map((v,i)=>v-a[i]), run=Math.hypot(dx,dz)
    b(...c.map((v,i)=>(v+a[i])/2),Math.hypot(run,dy)+w*.5,w,w,color,false,Math.atan2(dy,run),Math.atan2(-dz,dx),'tube',opts)
  }
  // Walks from a point towards the sculpted surface, so no feature floats
  // or sinks. `finder` keeps the shapes that exist when it is made. A ray
  // that slips past an edge stops where it came closest.
  function finder(wanted=p=>p.skin!==null) {
    const solid=here().filter(p=>!p.cut&&!p.paint&&!p.glow&&wanted(p)).map(p=>({s:compile(p),k:p.k??.022}))
    return (at,way)=>{
      let far=0, near=9, stop=0
      for(let step=0;step<90;step++) {
        let d=9
        for(const {s,k} of solid) {
          const q=distance(s,...at.map((v,i)=>v+way[i]*far)), h=Math.max(0,k-Math.abs(d-q))
          d=Math.min(d,q)-h*h/(4*k)
        }
        if(d<near) {near=d; stop=far}
        if(d<4e-4||far>1)break
        far+=.85*d
      }
      return at.map((v,i)=>v+way[i]*stop)
    }
  }
  const metal={skin:null,detail:'metal',rough:.25,fuzz:0}, enamel={skin:null,detail:'gloss',rough:.14,fuzz:0}
  const flesh={k:.045,fuzz:.15,rough:.62}

  // ---- clothes that hang on the body joint
  // An ellipse of cloth that may ripple. `rip` is the depth of its folds.
  const ring=(y,rx,rz,w,t,{rip=0,n=9,turn=0,z=0,dip=0,parts=54}={})=>loop(parts,a=>{
    const r=1+rip*Math.cos(n*a+turn)
    return [rx*r*Math.sin(a),y+dip*Math.cos(a),z+rz*r*Math.cos(a),w,t]
  })
  function neck() {
    wear({...flesh})
    stroke([[0,1.06,-.02,.2,.16],[0,1.13,-.012,.135,.13],[0,1.24,0,.14,.14]],skin,ahead,{},.03)
  }
  function scarf(main,light) {
    wear({skin:'scarf',k:.01,fuzz:.6,rough:.92,detail:'knit'})
    const out=level(0,-.01)
    // It dips in front, so that her chin and lips clear it.
    const dip=a=>.025*Math.max(0,Math.cos(a))
    stroke(loop(30,a=>[.158*Math.sin(a),1.15-.03*Math.cos(a)-dip(a)+.006*Math.sin(2*a),-.012+.136*Math.cos(a),.084,.084]),main,out,{},.026)
    // The second wrap crosses the first, so the front reads as two folds.
    stroke(loop(30,a=>[.183*Math.sin(a),1.108-.03*Math.cos(a-.55)-dip(a)+.014*Math.sin(a),-.004+.166*Math.cos(a),.066,.074]),main,out,{},.026)
    b(-.118,1.054,.137,.098,.092,.082,main,false,-.5,-.6)
    stroke([[-.118,1.052,.142,.05,.05],[-.15,.99,.168,.095,.036],[-.147,.925,.183,.108,.03],[-.156,.872,.186,.104,.028]],main,ahead)
    stroke([[-.112,1.12,-.13,.07,.05],[-.15,1.03,-.178,.105,.04],[-.14,.92,-.172,.118,.034],[-.165,.79,-.205,.124,.032]],main,()=>[0,0,-1])
    for(const [x,y,z,w,f] of [[-.156,.888,.186,.125,1],[-.153,.838,-.19,.145,-1],[-.16,.8,-.2,.145,-1]])
      b(x,y,z,w,.02,.06,light,false,.03,0,'box',{paint:true,feather:.002})
    for(let j=0;j<4;j++) {
      wire([-.196+j*.027,.866,.186],[-.2+j*.03,.83,.19],.017,light,{skin:null})
      wire([-.212+j*.032,.782,-.206],[-.216+j*.035,.737,-.211],.02,light,{skin:null})
    }
  }
  function strap(color,at) {
    // Over her right shoulder, across the front, behind the hip and home.
    wear({skin:'strap',k:.008,detail:'leather',fuzz:0,rough:.42})
    stroke(at,color,level(0,0),{},.026)
  }
  function purse(main,flap,x=.232,y=.7,z=.232) {
    // The clasp is the front door of a tiny brownstone.
    const ry=.5, at=(u,v,w)=>[x+u*Math.cos(ry)+w*Math.sin(ry),y+v,z-u*Math.sin(ry)+w*Math.cos(ry)]
    wear({skin:'bag',k:.012,detail:'leather',fuzz:0,rough:.42})
    b(...at(0,0,0),.196,.158,.088,main,false,-.05,ry,'soft')
    b(...at(0,-.03,0),.206,.1,.096,main,false,-.05,ry,'soft')
    b(...at(0,.034,.018),.206,.104,.082,flap,false,-.05,ry,'soft')
    b(...at(0,-.008,.045),.13,.06,.05,flap,false,-.05,ry,'soft')
    wear({...metal})
    for(const s of sides)b(...at(.096*s,.052,.01),.026,.03,.03,gold,false,0,ry)
    b(...at(0,-.012,.077),.058,.072,.014,'#a5452f',false,-.05,ry,'soft',enamel)
    b(...at(0,-.01,.083),.034,.056,.012,'#3b2140',false,-.05,ry,'soft',enamel)
    b(...at(0,.012,.09),.024,.012,.006,'#ffd98a',true,-.05,ry,'box')
    b(...at(.01,-.012,.091),.0085,.0085,.0085,gold)
    b(...at(0,-.05,.081),.066,.01,.022,ivory,false,-.05,ry,'box')
    style(null)
  }
  function heart(x,y,size,color) {
    const seek=finder(p=>p.skin==='dress'), z=seek([x,y,.4],[0,0,-1])[2]
    wear({skin:'eye heart',k:.004,fuzz:.6,rough:.95,detail:'knit'})
    for(const s of sides)b(x+.2*size*s,y+.03*size,z,.56*size,.94*size,.03,color,false,-.68*s)
  }
  // ---- head
  const H=[0,1.55,-.04], C=[.335,.298,.315]
  // A point on the brushed-back hair: azimuth from the face, height, lift.
  function crown(s,az,el,up=0) {
    const d=[Math.sin(az)*Math.cos(el),Math.sin(el),Math.cos(az)*Math.cos(el)]
    const r=1/Math.hypot(d[0]/C[0],d[1]/C[1],d[2]/C[2])+up
    return [H[0]+s*d[0]*r,H[1]+d[1]*r,H[2]+d[2]*r]
  }
  const bun=s=>[.318*s,1.882,-.055], lean=s=>unit([.6*s,.8,-.06])
  function buns() {
    const cloth={skin:'hair',k:.007,fuzz:.25,rough:.45,detail:'fur'}
    style(cloth)
    for(const s of sides) {
      const O=bun(s), A=lean(s), U=unit(cross(A,[0,0,1])), V=cross(A,U)
      const at=(r,a,h)=>O.map((v,k)=>v+A[k]*h+r*(U[k]*Math.cos(a)+V[k]*Math.sin(a)))
      const out=around(...O.map((v,k)=>v-A[k]*.05))
      b(...O,.2,.2,.2,deep)
      // Three thick ropes wind up from the tie and tuck into the middle.
      const dye=s<0?[auburn,copper,auburn]:[copper,auburn,auburn]
      for(let j=0;j<3;j++) {
        const from=j*TAU/3+(s<0?.5:1.4), row=(t,w,d)=>{
          const r=.112*Math.sqrt(Math.max(0,1-t**2.3))+.006, h=-.062+.175*t**.86
          return [...at(r,from+s*t*4.5,h),w,d]
        }
        const path=[row(0,.05,.05),row(.14,.092,.078),row(.32,.1,.085),row(.52,.092,.08),row(.72,.072,.07),row(.88,.05,.05),row(1,.02,.03)]
        stroke(path,dye[j],out,{},.017)
      }
      // Soft light rolls over the outside of each turn.
      stroke(loop(14,a=>[...at(.125,a,.035),.04,.09]),ginger,out,{paint:true,feather:.022},.03)
      // One wisp always gets away.
      const w=s<0?2.4:.4
      stroke([[...at(.1,w,.0),.05,.04],[...at(.16,w+.25,.012),.036,.03],[...at(.205,w+.42,.05),.02,.018],[...at(.215,w+.5,.09),.004,.005]],copper,out,{},.016)
      // Raspberry scrunchie.
      stroke(loop(24,a=>{const p=.094+.012*Math.cos(6*a); return [...at(p,a,-.106),.05,.046]}),knit,out,{skin:'tie',fuzz:.5,detail:'knit',rough:.9},.02)
    }
    style(null)
  }
  function mane() {
    wear({skin:'hair',k:.008,fuzz:.25,rough:.45,detail:'fur'})
    b(...H,2*C[0]-.03,2*C[1]-.03,2*C[2]-.03,deep)
    b(0,1.4,-.12,.5,.38,.36,deep)
    // The face looks out through one clean opening.
    b(0,1.425,.35,.5,.56,.42,deep,false,0,0,'oval',{cut:true,k:.02})
    const out=around(...H)
    const comb=(s,color,rows)=>stroke(rows.map(([az,el,up,w,t])=>[...crown(s,az,el,up),w,t]),color,out)
    for(const s of sides) {
      // Brushed from the centre seam and the nape up to each tie.
      comb(s,hair,[[3.1,-.95,-.01,.07,.05],[2.72,-.5,.004,.13,.06],[2.36,.02,.01,.15,.06],[2.02,.5,.02,.12,.06],[1.72,.76,.05,.08,.06]])
      comb(s,auburn,[[3.12,-.42,.0,.05,.04],[2.86,-.02,.008,.12,.055],[2.55,.38,.014,.13,.055],[2.16,.68,.03,.1,.055],[1.8,.84,.05,.07,.05]])
      comb(s,hair,[[3.1,.12,.002,.05,.04],[2.9,.42,.012,.11,.055],[2.6,.7,.016,.12,.055],[2.2,.88,.03,.1,.055],[1.8,.93,.05,.07,.05]])
      comb(s,copper,[[3.08,.62,.004,.04,.035],[2.86,.84,.014,.09,.05],[2.4,1.02,.018,.1,.05],[1.9,1.0,.04,.07,.05]])
      comb(s,auburn,[[2.5,-.9,-.004,.08,.05],[2.14,-.45,.006,.13,.06],[1.86,.05,.014,.13,.06],[1.68,.48,.03,.1,.06],[1.6,.74,.05,.07,.05]])
      comb(s,copper,[[2.42,-.2,.022,.012,.012],[2.2,.14,.03,.044,.03],[1.98,.46,.036,.04,.03],[1.78,.72,.05,.012,.012]])
      comb(s,hair,[[1.62,-.62,.0,.06,.05],[1.5,-.2,.01,.12,.06],[1.46,.24,.016,.12,.06],[1.52,.62,.04,.08,.06]])
      // Over the top from the part.
      comb(s,hair,[[.12,1.36,.0,.06,.05],[.75,1.26,.012,.11,.06],[1.2,1.08,.02,.12,.06],[1.45,.86,.04,.09,.06]])
      comb(s,auburn,[[.05,1.08,.004,.05,.04],[.5,1.04,.018,.11,.06],[.95,.9,.022,.11,.06],[1.34,.72,.04,.08,.06]])
      comb(s,ginger,[[.4,1.2,.03,.008,.01],[.86,1.12,.036,.03,.022],[1.2,.98,.042,.024,.02],[1.4,.86,.05,.006,.008]])
    }
    // Curtain bangs in staggered layers. Each side falls differently.
    for(const s of sides) {
      const f=s<0?1:0
      const fall=(color,rows,gap)=>stroke(rows.map(([x,y,z,w,t])=>[x*s,y,z,w,t]),color,out,{},gap)
      fall(hair,[[.012,1.842,.04,.05,.05],[.13,1.828,.12,.1,.075],[.245,1.742,.15,.105,.08],[.31,1.61,.145,.095,.07],[.326,1.49,.136,.07,.05],[.338,1.4-.02*f,.13,.036,.034],[.366,1.35-.02*f,.14,.005,.009]])
      fall(auburn,[[.012,1.844,.1,.05,.05],[.11,1.822,.185,.095,.075],[.212,1.74,.222,.1,.075],[.282,1.624,.212,.085,.062],[.31,1.53+.02*f,.196,.056,.045],[.34,1.468+.02*f,.196,.005,.009]])
      fall(hair,[[.01,1.836,.15,.048,.048],[.09,1.802,.235,.09,.07],[.176,1.722,.27,.094,.068],[.246,1.62,.252,.076,.055],[.278,1.546-.01*f,.23,.046,.038],[.306,1.5-.01*f,.224,.005,.009]])
      fall(copper,[[.008,1.822,.19,.045,.045],[.066,1.776,.268,.082,.062],[.138,1.698,.3,.084,.058],[.202,1.614-.012*f,.288,.06,.044],[.25,1.558-.012*f,.268,.005,.009]])
      fall(auburn,[[.002,1.815,.205,.03,.04],[.026,1.764,.28,.062,.05],[.062,1.702+.01*f,.308,.062,.042],[.1,1.66+.012*f,.31,.036,.03],[.132,1.643+.012*f,.306,.005,.008]])
      // One soft band of light runs over every strand.
      stroke([[.03,1.83,.24],[.1,1.79,.27],[.17,1.74,.27],[.235,1.7,.23],[.29,1.66,.15]].map(([x,y,z])=>[x*s,y,z,.036,.12]),ginger,out,{paint:true,feather:.026})
      // Long tapering lock in front of the ear, clear of the cheek.
      fall(copper,[[.262,1.66,.11,.05,.05],[.294,1.54,.12,.074,.06],[.298,1.44,.118,.066,.05],[.286,1.35,.122,.046,.04],[.274,1.29-.02*f,.134,.024,.026],[.282,1.245-.02*f,.15,.005,.008]])
    }
    // Deeper colour at the nape.
    b(0,1.33,-.2,.62,.3,.5,deep,false,0,0,'oval',{paint:true,feather:.05})
    style(null)
  }
  function face() {
    wear({...flesh})
    b(0,1.53,-.02,.585,.54,.56,skin)
    b(0,1.43,.06,.55,.34,.45,skin)
    for(const s of sides)b(.128*s,1.362,.125,.25,.22,.245,skin,false,0,0,'oval',{k:.05})
    b(0,1.305,.09,.32,.2,.34,skin,false,0,0,'oval',{k:.05})
    b(0,1.24,.165,.12,.085,.12,skin)
    b(0,1.5,-.4,1,1,.56,skin,false,0,0,'box',{cut:true,k:.004})
    const seek=finder(), front=(x,y)=>seek([x,y,.45],[0,0,-1])[2]
    // Small upturned nose.
    const nz=front(0,1.37)
    b(0,1.4,nz-.014,.044,.08,.036,skin,false,0,0,'oval',{k:.03})
    b(0,1.368,nz+.012,.056,.046,.052,skin,false,0,0,'oval',{k:.016})
    for(const s of sides)b(.021*s,1.362,nz-.001,.031,.028,.034,skin,false,0,0,'oval',{k:.02})
    for(const s of sides) {
      b(s*.014,1.346,nz+.022,.013,.009,.014,'#c9684f',false,0,0,'oval',{paint:true,feather:.004})
      // Ears peep out behind the face locks.
      b(s*.297,1.385,.0,.07,.135,.085,skin,false,-.2*s,.5*s,'oval',{k:.02})
      b(s*.33,1.39,.016,.05,.08,.044,warm,false,-.2*s,.5*s,'oval',{cut:true,k:.012})
      b(s*.19,1.352,.235,.15,.1,.2,blush,false,.2*s,0,'oval',{paint:true,feather:.042})
      // A warm wash over each lid, one shade under the skin.
      b(s*.15,1.512,.27,.13,.022,.16,'#f7ae8c',false,.2*s,0,'oval',{paint:true,feather:.045})
    }
    b(0,1.366,nz+.03,.06,.05,.05,'#f3a184',false,0,0,'oval',{paint:true,feather:.02})
    style(null)
    for(const s of sides) {
      // Eye axes: u outwards along the lid, v up, w out of the face.
      const X=.13, Y=1.44, Z=front(X,Y)-.008, ry=.31*s, n=[Math.sin(ry),0,Math.cos(ry)]
      const at=(u,v,w)=>[s*X+s*u*Math.cos(ry)+w*n[0],Y+v,Z-s*u*Math.sin(ry)+w*n[2]]
      const disc=(u,v,w,wide,high,deepness,color,glow=false,tilt=0)=>b(...at(u,v,w),wide,high,deepness,color,glow,tilt,ry,'oval',{rough:.3})
      disc(0,-.001,-.013,.177,.149,.06,'#eda88a',false,.1*s)
      disc(0,0,-.012,.168,.14,.066,'#fffaf0',false,.1*s)
      disc(-.008,.0,.004,.124,.132,.046,'#26343a')
      disc(-.008,-.001,.0065,.112,.12,.045,'#678f78')
      disc(-.008,-.022,.0095,.092,.07,.042,'#abd8b4')
      disc(-.008,.003,.012,.068,.078,.041,'#17111f')
      // Both lights sit on the same side of the world, not of the face.
      const g=-.022*s-.008, k=.018*s-.008
      disc(g,.026,.0245,.038,.038,.02,'#fffaf0',true)
      disc(k,-.026,.0252,.014,.014,.016,'#d8f5e2',true)
      const lid=(rows,color,opts)=>stroke(rows.map(([u,v,w,a,c])=>[...at(u,v,w),a,c]),color,()=>n,opts,.012)
      const ink={skin:'eye lash',k:.004,rough:.3,fuzz:0}
      lid([[-.084,.016,.004,.005,.01],[-.064,.04,.012,.015,.02],[-.012,.064,.026,.024,.024],[.046,.057,.02,.03,.024],[.09,.028,.004,.03,.024],[.122,.05,-.002,.02,.02],[.156,.092,-.012,.005,.01]],liner,ink)
      lid([[-.084,.02,-.004,.01,.016],[-.052,.066,.006,.018,.022],[.002,.084,.013,.022,.024],[.054,.076,.006,.02,.022],[.092,.05,-.012,.01,.016]],'#fdb996',{skin:'body',...flesh,k:.022})
    }
    // The dimple her smile tucks into.
    b(.099,1.311,front(.099,1.311)+.003,.014,.026,.018,skin,false,-.5,0,'oval',{cut:true,k:.012,skin:'body'})
    // Gold ring in her own right nostril.
    const hoop=Array.from({length:13},(_,i)=>i*TAU/12).map(a=>[-.0255+.013*Math.cos(a),1.351+.013*Math.sin(a),nz+.017-.009*Math.cos(a)])
    for(let i=1;i<hoop.length;i++)wire(hoop[i-1],hoop[i],.0062,gold,metal)
    return front
  }
  // ---- the parts of her face that move
  // Each expression is a joint of its own on the head. The game shows one
  // mouth at a time, and either no lids, a blink or a pair of happy eyes.
  function mask(id,room) {
    bone(id,0,1.177,0,{parent:'head'})
    // Triangles are shared out by size. A speck inside the skull claims a fair
    // share for something as small and as closely watched as a mouth.
    if(room)b(0,1.5,-room,.005,.005,.005,skin,false,0,0,'oval',{skin:null})
  }
  const gloss={skin:'eye lips',k:.005,rough:.28,fuzz:0}
  function brow(front) {
    mask('brow')
    for(const s of sides) {
      const up=s>0?.012:0
      stroke([[.065,1.609,.012],[.093,1.612,.021],[.138,1.609,.022],[.182,1.592,.016],[.216,1.568,.005]]
        .map(([x,y,w])=>[x*s,y+up,front(x,y+up)+.007,w,.024]),'#a0432a',level(0,-.02),{skin:'brow',k:.008,fuzz:.4,rough:.6,detail:'fur'},.014)
    }
  }
  function mouth(front) {
    mask('mouth',.1)
    // A half smile, higher on her own left.
    const line=(rows,color)=>stroke(rows.map(([x,y,w,t,out=0])=>[x,y,front(x,y)+out,w,t]),color,ahead,gloss,.009)
    line([[-.052,1.268,.005,.01,-.002],[-.03,1.257,.018,.02],[.004,1.25,.026,.026,.002],[.042,1.26,.02,.02],[.076,1.288,.005,.01,-.002]],lips)
    line([[-.066,1.276,.005,.01,-.002],[-.034,1.279,.014,.016],[-.012,1.284,.018,.018],[.004,1.279,.014,.016],[.022,1.287,.018,.018],[.05,1.292,.015,.016],[.086,1.306,.004,.01,-.002]],lips)
    line([[-.064,1.274,.004,.006,.002],[-.02,1.2685,.0065,.012,.005],[.006,1.266,.007,.012,.006],[.045,1.278,.0095,.013,.004],[.066,1.2905,.0085,.012,.003],[.086,1.306,.004,.006,.002]],wine)
    b(.0,1.248,front(.0,1.248)+.0145,.026,.008,.007,'#ff96a6',false,.05,0,'oval',{skin:null,rough:.2,fuzz:0})
  }
  function moods(front) {
    // Open mouths are one pillow of lip colour that follows the skin. The dark,
    // the teeth and the tongue are painted onto it, so every edge stays clean.
    const inside='#4a1f2c', bite='#fff4e2', tongue='#e8687c'
    const skinny={skin:'eye mouth',k:.005,rough:.3,fuzz:0}, dye={...skinny,paint:true,feather:.0012}
    const at=(x,y,out=0)=>[x,y,front(x,y)+out]
    const sweep=(n,row)=>Array.from({length:n+1},(_,i)=>row(2*i/n-1))
    // A grin with one long row of teeth, higher on her own left. u runs from
    // her right corner at -1 to her left at 1.
    mask('moodGrin',.2)
    const X=u=>.009+.074*u, lean=u=>.005*u
    const top=u=>1.277+.021*Math.abs(u)**1.8+lean(u), low=u=>1.234+.062*Math.abs(u)**2.4+lean(u)
    const row=(t,w,out,color,opts,from=-1,to=1)=>stroke(sweep(14,v=>{
      const u=mix(from,to,(v+1)/2)
      return [...at(X(u),mix(low(u),top(u),t),out),typeof w==='function'?w(u):w,opts.paint?.07:.022]
    }),color,ahead,opts,.009)
    for(let j=0;j<=4;j++)row(j/4,.014,-.002,lips,skinny,-.94,.94)
    row(0,u=>.011+.007*(1-u*u),.0015,lips,skinny)
    row(1,u=>.011+.004*(1-u*u),.0015,lips,skinny)
    for(let j=0;j<=4;j++)row(mix(.2,.84,j/4),u=>.013*(1-.75*u*u),0,inside,dye,-.86,.86)
    row(.25,u=>.017*(1-.6*(u*2)**2),0,tongue,dye,-.42,.46)
    row(.74,u=>.0155*(1-.45*u*u),0,bite,dye,-.8,.8)
    // A round little gasp.
    mask('moodOh',.12)
    const [cx,cy]=[.008,1.266]
    b(...at(cx,cy,-.004),.044,.05,.026,lips,false,0,0,'oval',skinny)
    stroke(sweep(16,v=>[...at(cx+.0165*Math.cos(Math.PI*v),cy+.0195*Math.sin(Math.PI*v),.003),.0145,.02]),lips,ahead,skinny,.008)
    b(...at(cx,cy),.0245,.031,.09,inside,false,0,0,'oval',dye)
    b(...at(cx,cy-.012),.018,.012,.09,tongue,false,0,0,'oval',dye)
  }
  // Closed eyes, full enough to swallow the open lash, the iris and its lights.
  // `line` is where the lashes meet, in rows of [u,v,width]. They stand `out`, or
  // the round lid hides them from the camera above her.
  function closed(front,id,line,full=1,out=.018) {
    mask(id)
    for(const s of sides) {
      const X=.13, Y=1.44, Z=front(X,Y)-.008, ry=.31*s, n=[Math.sin(ry),0,Math.cos(ry)]
      const at=(u,v,w)=>[s*X+s*u*Math.cos(ry)+w*n[0],Y+v,Z-s*u*Math.sin(ry)+w*n[2]]
      b(...at(0,.012,-.005-.012*(1-full)),.206,.191,.12*full,'#fdb996',false,.1*s,ry,'oval',{skin:'lid',...flesh})
      b(...at(.004,.056,.002-.012*(1-full)),.178,.082,.1*full,'#fdb996',false,.1*s,ry,'oval',{skin:'lid',...flesh,k:.03})
      b(...at(0,.078,.03),.17,.05,.1*full,'#f3ab8e',false,.1*s,ry,'oval',{skin:'lid',paint:true,feather:.028})
      const seek=finder(p=>p.skin==='lid'), back=n.map(v=>-v)
      stroke(line.map(([u,v,t])=>[...seek(at(u,v,.16),back),t,out]),
        liner,()=>n,{skin:'eye lash',k:.004,rough:.3,fuzz:0},.012)
    }
  }
  function lids(front) {
    // A blink curves down like a smile. Happy eyes arch the other way.
    closed(front,'lids',[[-.087,.0,.009],[-.05,-.036,.017],[.0,-.051,.022],[.05,-.038,.024],[.088,-.004,.021],[.108,.03,.014]],.94,.036)
    closed(front,'moodHappy',[[-.084,-.024,.006],[-.062,-.004,.013],[-.03,.013,.018],[.004,.018,.02],[.04,.011,.019],[.07,-.006,.015],[.092,-.026,.006]],.8)
  }
  // Six-sided drops that hang free of the hair and swing from the lobe.
  function earrings() {
    for(const s of sides) {
      const x=.338*s, y=1.318, z=.03, lay=(u,v,w)=>[x+u+.004*s,y-.106+v,z+.012+w]
      bone(s<0?'earL':'earR',x,y,z,{parent:'head'})
      b(x-.006*s,y+.008,z+.004,.022,.022,.022,silver,false,0,0,'oval',metal)
      wire([x,y,z+.006],lay(0,.074,0),.0085,silver,metal)
      // Six planes from the shoulder at (.044,.03), moved in by `lip`.
      const plate=(lip,depth,w,color,opts)=>{
        b(...lay(0,0,w),.088-2*lip,.148-2*lip,depth,color,false,0,0,'box',opts)
        for(const f of sides) for(const [x0,y0,x1,y1] of [[.044,.03,.022,-.074],[.024,.074,.044,.03]]) {
          const run=Math.hypot(x1-x0,y1-y0), nx=(y0-y1)/run, ny=(x1-x0)/run, far=.03-lip
          b(...lay(f*((x0+x1)/2+nx*far),(y0+y1)/2+ny*far,w),.06,.17,.08,color,false,f*Math.atan2(x0-x1,y0-y1)*-1,0,'box',{...opts,cut:true})
        }
      }
      plate(0,.02,0,silver,{skin:'eye rim',k:.002,detail:'metal',rough:.25,fuzz:0})
      plate(.0095,.031,0,'#120f1c',{skin:'eye enamel',k:.002,detail:'gloss',rough:.14,fuzz:0})
      for(const f of sides) {
        b(...lay(0,.0,f*.0165),.0095,.074,.006,silver,false,0,0,'box',metal)
        b(...lay(0,.016,f*.0165),.036,.0095,.006,silver,false,0,0,'box',metal)
      }
    }
  }
  // ---- body, one costume at a time
  const cotton={k:.012,fuzz:.3,rough:.85}, hide={k:.008,fuzz:0,rough:.42,detail:'leather'}
  // A flared skirt with real folds: each flute swells towards the hem.
  function skirt(color,edge,{top=.85,hem=.615,rx=.292,rz=.232,n=10,rip=.055,under=0,skin='dress'}={}) {
    wear({skin,...cotton})
    const mid=(top+hem)/2
    b(0,mid+.05,0,.40,.2,.31,color)
    b(0,mid-.02,0,.47,.2,.37,color)
    b(0,hem+.045,0,1.76*rx,.13,1.76*rz,color)
    for(let j=0;j<n;j++) {
      const a=(j+.5)*TAU/n, u=Math.sin(a), v=Math.cos(a)
      stroke([[.128*u,top,.095*v,.05,.05],[.2*u,mid+.02,.155*v,.078,.07],[(rx-.03)*u,hem+.06,(rz-.03)*v,.11,.08],[(rx-.012)*u,hem+.012,(rz-.012)*v,.125,.06]],color,level())
    }
    const wave={rip,n,turn:Math.PI,parts:60}
    stroke(ring(hem,rx,rz,.026,.024,wave),edge,level(),{skin:skin+'hem',k:.006},.022)
    if(under)stroke(ring(hem-.026,rx-.02,rz-.018,.044,.026,{rip:.075,n:n*2,parts:80}),under,level(),{skin:skin+'net',k:.004,fuzz:.5},.018)
  }
  function bodice(color,bare=false) {
    wear(bare?flesh:{skin:'dress',...cotton})
    b(0,1.055,-.012,.41,.13,.215,bare?skin:color,false,0,0,'oval',{k:.05})
    wear({skin:'dress',...cotton})
    b(0,.985,-.002,.345,.2,.235,color,false,0,0,'oval',{k:.05})
    for(const s of sides)b(s*.074,.985,.066,.165,.14,.14,color,false,0,0,'oval',{k:.035})
    b(0,.88,.002,.29,.2,.215,color,false,0,0,'oval',{k:.05})
  }
  function belt(color,y=.858,loose=0) {
    wear({skin:'belt',...hide})
    stroke(ring(y,.155+loose,.12+loose,.05,.026,{parts:26}),color,level(),{},.026)
  }
  function original() {
    const ink='#4b3558'
    neck()
    bodice(ink)
    skirt(ink,'#7a5074',{under:knit})
    b(0,.644,0,.7,.018,.6,'#7a5074',false,0,0,'box',{skin:'dress',paint:true,feather:.003})
    // Embroidered heart, high on her own left.
    heart(.088,.982,.096,knit)
    belt(plum)
    wear({...metal})
    b(0,.858,.142,.078,.062,.02,gold,false,0,0,'soft')
    b(0,.858,.15,.05,.036,.012,'#241c30',false,0,0,'soft')
    strap(plum,[[-.13,1.12,.1,.042,.018],[-.09,1.05,.15,.042,.018],[.0,.955,.168,.042,.018],[.1,.858,.165,.042,.018],[.19,.77,.205,.042,.018]])
    strap(plum,[[-.13,1.12,-.09,.042,.018],[-.06,1.03,-.138,.042,.018],[.05,.92,-.142,.042,.018],[.16,.82,-.13,.042,.018],[.27,.755,.03,.042,.018],[.275,.75,.15,.042,.018]])
    purse(bag,'#7e4a6b')
    scarf(knit,rose)
  }
  // Limbs swell and pinch. Rows are [x,y,z,width,depth].
  function arm(s,dressed,bare=true) {
    bone(s<0?'armL':'armR',s*.263,1.063,0)
    const m=rows=>rows.map(([x,...r])=>[x*s,...r])
    wear({...flesh,k:.02})
    if(bare)stroke(m([[.268,1.05,-.004,.11,.115],[.308,.955,-.008,.105,.108],[.335,.885,-.002,.092,.096],[.352,.83,.01,.102,.106],[.37,.765,.024,.082,.088],[.38,.715,.034,.068,.076]]),skin,ahead,{},.022)
    dressed(m)
    style(null)
  }
  function hand(s,color=skin,nail=knit,opts=flesh) {
    // A round mitten of a hand: fingers side by side with three soft grooves
    // between them, and a thumb.
    const polish={skin:null,detail:'gloss',rough:.25,fuzz:0}
    wear({...opts,k:.014})
    b(.389*s,.686,.041,.078,.106,.116,color,false,.12*s)
    for(const [j,z] of [.0,.0275,.055,.081].entries()) {
      const drop=[.006,-.006,-.008,.0][j]
      stroke([[.394*s,.672,z,.036,.046],[.403*s,.644+drop,z+.002,.037,.044],[.399*s,.619+drop,z+.005,.036,.041],[.386*s,.608+drop,z+.007,.03,.035]],color,()=>[s,0,0],{k:.007},.016)
      if(nail)b(.4165*s,.617+drop,z+.005,.017,.026,.022,nail,false,-.15*s,0,'oval',polish)
    }
    stroke([[.376*s,.706,.078,.044,.044],[.361*s,.68,.108,.043,.043],[.352*s,.655,.12,.035,.036]],color,()=>[s,0,0],{k:.012},.016)
    if(nail)b(.35*s,.651,.1365,.022,.025,.016,nail,false,0,0,'oval',polish)
  }
  function tattoo(s) {
    // An old-school black rose on a leafy stem, inked round the forearm.
    const ink='#352b49', petal='#c07a92', seek=finder(), turn=.5
    const dot=(u,y,w,h,color,up=0,tilt=0)=>{
      const a=turn+u/.05, way=[-s*Math.sin(a),0,-Math.cos(a)], axis=[s*mix(.335,.372,(.885-y)/.12),y,mix(-.002,.026,(.885-y)/.12)]
      const [x,,z]=seek(axis.map((v,i)=>v-.12*way[i]),way)
      b(x-way[0]*up,y,z-way[2]*up,w,h,.009,color,false,tilt*s,a*s,'oval',{skin:null,fuzz:.1,rough:.7})
    }
    for(let j=0;j<5;j++)dot(.017*Math.cos(j*TAU/5+.3),.86+.018*Math.sin(j*TAU/5+.3),.032,.031,ink,.0005)
    dot(0,.86,.037,.037,petal,.003); dot(.004,.862,.025,.025,ink,.0045); dot(.001,.859,.012,.013,petal,.0065)
    dot(.002,.808,.0095,.066,ink)
    dot(-.021,.816,.036,.017,ink,0,-.5); dot(.023,.8,.036,.017,ink,0,.5)
  }
  function cuff(s,color,stud) {
    wear({skin:'cuff',...hide})
    const at=(a,r=1)=>[s*(.3775+.046*r*Math.sin(a)),.729,.03+.05*r*Math.cos(a)]
    stroke(loop(18,a=>[...at(a),.046,.02]),color,level(.3775*s,.03),{},.02)
    for(const a of [-1,-.35,.3,.95])b(...at(a*s,1.22),.018,.018,.018,stud,false,0,0,'oval',metal)
  }
  function puff(s,color,band,top) {
    // Gathered at the shoulder, gathered again into a band.
    wear({skin:'sleeve',...cotton,k:.02})
    b(.285*s,1.02,0,.185,.175,.19,color,false,.32*s)
    if(top)b(.29*s,1.115,0,.26,.13,.26,top,false,.32*s,0,'oval',{paint:true,feather:.04})
    for(let j=0;j<7;j++) {
      const a=(j-3)*.5+(s<0?Math.PI:0), u=Math.sin(a+Math.PI/2), v=Math.cos(a+Math.PI/2)
      stroke([[.262*s+.03*u,1.088,.035*v,.03,.03],[.288*s+.085*u,1.045,.092*v,.05,.045],[.3*s+.092*u,.99,.098*v,.05,.045],[.31*s+.058*u,.944,.062*v,.03,.03]],color,level(.29*s,0),{k:.01},.022)
    }
    stroke(loop(20,a=>[(.3145+.063*Math.sin(a))*s,.935-.016*Math.sin(a),-.004+.066*Math.cos(a),.03,.024]),band,level(.3145*s,0),{skin:'band',k:.006},.02)
  }
  function leg(s,dressed) {
    bone(s<0?'left':'right',.139*s,.63,0)
    dressed(rows=>rows.map(([x,...r])=>[x*s,...r]))
    style(null)
  }
  const tights=(m,color)=>{
    wear({k:.02,fuzz:.35,rough:.85})
    stroke(m([[.118,.64,-.004,.176,.19],[.122,.56,0,.158,.172],[.127,.48,.008,.128,.138],[.132,.425,0,.13,.142],[.137,.35,-.012,.146,.158],[.139,.26,-.012,.12,.13]]),color,ahead,{},.028)
  }
  // Chunky platform boots, toes a little out.
  function boot(s,{leather,sole,welt=gold,lace,cap=leather,tongue=plum,shaft=.335,opts=hide}) {
    const toe=.13*s, ct=Math.cos(toe), st=Math.sin(toe)
    const f=([u,y,w,...r])=>[.139*s+u*s*ct+w*st,y,-u*s*st+w*ct,...r]
    const p=(u,y,w,W,h,d,color,shape='oval',o)=>b(...f([u,y,w]),W,h,d,color,false,0,toe,shape,o)
    wear({skin:'boot',...opts})
    stroke([[0,shaft,-.012,.172,.182],[0,shaft-.07,-.012,.166,.178],[0,.185,-.006,.15,.166],[0,.12,0,.165,.19]].map(f),leather,ahead,{k:.02},.026)
    p(0,.115,.012,.18,.15,.22,leather,'oval',{k:.03})
    p(0,.108,.105,.186,.128,.2,leather,'oval',{k:.035})
    p(0,.095,.135,.19,.125,.175,cap,'oval',{k:.02})
    // Creases where the vamp bends, and a stitched toe cap.
    p(0,.17,.105,.2,.012,.03,leather,'oval',{cut:true,k:.012})
    if(cap!==leather)p(0,.1,.2,.24,.2,.17,cap,'soft',{paint:true,feather:.002})
    wear({skin:'sole',k:.006,fuzz:0,rough:.7})
    // Upright drums keep the platform flat underneath and round at the toe.
    const slab=(w,W,d,y,h)=>{const [x,,z]=f([0,0,w]); b(x,y,z,h,W,d,sole,false,Math.PI/2,toe,'tube')}
    slab(.112,.212,.238,.032,.064); slab(.04,.186,.26,.032,.064); slab(-.05,.186,.18,.032,.064)
    p(0,.0,-.0,.26,.03,.045,sole,'box',{cut:true,k:.004})
    for(const w of [.09,.165])p(0,.002,w,.26,.02,.013,sole,'box',{cut:true,k:.003})
    p(0,.063,.05,.3,.03,.5,welt,'box',{paint:true,feather:.001,rough:.5})
    // Rolled collar and a pull tab.
    wear({skin:'collar',...opts})
    stroke(loop(20,a=>f([.084*Math.sin(a),shaft+.008,-.012+.089*Math.cos(a),.03,.026])),tongue,level(.139*s,-.012),{},.022)
    p(0,shaft+.012,-.108,.034,.075,.016,lace,'soft')
    if(lace) {
      const y0=.185, step=(shaft-.215)/3
      p(0,(y0+shaft)/2+.005,.078,.062,shaft-y0+.06,.03,tongue,'soft')
      wear({skin:null,fuzz:.4,rough:.85})
      const cord=(a,c,w)=>wire(f(a),f(c),w,lace)
      for(let j=0;j<3;j++) for(const d of j%2?[1,-1]:[-1,1])
        cord([-.043*d,y0+j*step,.085+(d>0?.006:0)],[.043*d,y0+(j+.8)*step,.085+(d>0?.006:0)],.0165)
      // A bow, one loop flopping lower.
      for(const d of sides) {
        p(.034*d,shaft-.012-(d>0?.008:0),.102,.066,.036,.02,lace,'oval',{}); here().at(-1).rz=d*(d>0?-.1:.45)
        cord([.004*d,shaft-.024,.1],[.03*d,shaft-.085,.1],.014)
      }
      p(0,shaft-.018,.108,.022,.026,.02,lace)
    }
    return {f,p,ct,st,toe}
  }
  const slouch=(s,colors,y=.36,r=.088)=>{
    wear({skin:'sock',k:.006,fuzz:.6,rough:.92,detail:'knit'})
    colors.forEach((c,j)=>stroke(loop(20,a=>[(.137+(r-.004*j)*Math.sin(a))*s,y+j*.03+.004*Math.sin(3*a+j),-.01+(r+.006-.004*j)*Math.cos(a),.036,.034]),c,level(.137*s,-.01),{},.022))
  }
  // ---- the shop's three outfits
  const ice='#63d6ea', seam='#1f77a0', cream='#fff9e1', pink='#ed2b83', leather='#2b1d3a', chrome='#d0e7f5'
  const iris='#6149bd', velvet='#33246e', silk='#7d63e6', piping='#ffc251'
  // Curly shearling: a loop of fat uneven lumps, no two the same size.
  function fleece(at,color=cream,size=.07,n=13,look) {
    wear({skin:'fleece',k:.018,fuzz:1,rough:.95,detail:'fur',...look})
    stroke(loop(2*n,a=>[...at(a),.7*size,.7*size]),color,level(),{},.03)
    for(let i=0;i<n;i++) {
      const wob=Math.sin(5.3*i+1)*.6+Math.sin(2.1*i)*.4, [x,y,z]=at((i+.16*wob)*TAU/n), big=size*(1.14+.2*wob)
      b(x,y+.007*wob,z,1.12*big,big,1.12*big,color,false,.5*wob)
    }
  }
  // A quilted roll, stitched tight above and below.
  function roll(y,rx,rz,high,color,puffy=.05) {
    stroke(loop(26,a=>[rx*Math.sin(a),y,rz*Math.cos(a),high,puffy]),color,level(),{},.03)
  }
  function snowDay() {
    neck()
    wear({skin:'quilt',k:.006,fuzz:.25,rough:.6})
    b(0,.9,0,.4,.42,.29,seam); b(0,.74,0,.5,.24,.36,seam)
    roll(1.045,.165,.12,.105,ice,.09); roll(.955,.188,.142,.11,ice,.09); roll(.862,.206,.158,.112,ice,.09)
    roll(.768,.232,.18,.112,ice,.09); roll(.678,.258,.204,.1,ice,.09)
    fleece(a=>[.274*Math.sin(a),.618,.222*Math.cos(a)],cream,.074,20)
    // A shearling placket with barrel toggles.
    const seek=finder(p=>p.skin==='quilt'), front=y=>seek([0,y,.5],[0,0,-1])[2]
    stroke([1.06,.98,.9,.82,.74,.66,.61].map(y=>[0,y,front(y)+.002,.07,.04]),cream,ahead,{skin:'fleece'})
    wear({skin:null,detail:'gloss',rough:.3})
    for(const y of [.95,.84,.725]) {
      const z=front(y)+.032
      b(0,y,z,.105,.03,.03,'#8a4b36',false,.06)
      for(const d of sides)wire([.045*d,y,z],[.1*d,y+.004,front(y)+.004-.012],.013,seam)
    }
    strap(plum,[[-.15,1.12,.11,.042,.018],[-.1,1.04,.195,.042,.018],[-.0,.945,.222,.042,.018],[.1,.858,.224,.042,.018],[.205,.775,.226,.042,.018]])
    strap(plum,[[-.15,1.12,-.1,.042,.018],[-.06,1.03,-.182,.042,.018],[.06,.92,-.205,.042,.018],[.19,.83,-.165,.042,.018],[.292,.77,.03,.042,.018],[.29,.76,.17,.042,.018]])
    purse(bag,'#7e4a6b',.238,.7,.268)
    fleece(a=>[.172*Math.sin(a),1.142-.02*Math.cos(a),-.01+.15*Math.cos(a)],cream,.088,13,{skin:'ruff'})
    fleece(a=>[.198*Math.sin(a),1.1-.026*Math.cos(a),-.004+.172*Math.cos(a)],cream,.076,14,{skin:'ruff'})
  }
  function encore() {
    neck()
    bodice('#3a2a46')
    // Box-pleated tartan. The checks are painted round the whole skirt.
    skirt(pink,'#ff8fbd',{under:'#453258',n:12,rip:.075,rx:.3,rz:.238})
    const cloth={skin:'dress',paint:true,feather:.002}
    for(const y of [.745,.665])b(0,y,0,.8,.03,.7,leather,false,0,0,'box',cloth)
    for(let j=0;j<10;j++)b(.26*Math.sin(j*TAU/10),.7,.21*Math.cos(j*TAU/10),.034,.26,.12,leather,false,0,j*TAU/10,'box',cloth)
    // A cropped moto jacket, zipped off centre.
    wear({skin:'moto',...hide,k:.02})
    b(0,1.05,-.014,.43,.15,.24,pink,false,0,0,'oval',{k:.04})
    b(0,.985,-.012,.39,.21,.255,pink,false,0,0,'soft',{k:.04})
    for(const s of sides)b(s*.092,.985,.062,.18,.19,.155,pink,false,0,0,'oval',{k:.03})
    stroke(loop(24,a=>[.182*Math.sin(a),.894-.012*Math.cos(a),.132*Math.cos(a)+.004,.034,.036]),pink,level(),{k:.008})
    b(.0,1.0,.17,.1,.3,.1,'#3a2a46',false,-.12,0,'soft',{paint:true,feather:.002})
    for(const s of sides) {
      stroke([[.15*s,1.12,.085,.05,.02],[.122*s,1.055,.146,.085,.022],[.088*s,.985,.166,.066,.022],[.05*s,.925,.163,.012,.014]],leather,ahead,{skin:'lapel',k:.006})
      for(const [x,y] of [[.128,1.072],[.106,1.02]])b(x*s,y,.168-.55*(y-1),.018,.018,.014,chrome,false,0,0,'oval',metal)
    }
    wire([.02,.9,.168],[-.035,.985,.178],.011,chrome,metal)
    wire([.02,.9,.168],[.032,.868,.172],.014,chrome,metal)
    belt(leather,.852)
    wear({...metal})
    for(let j=-4;j<=4;j++)if(j)b(.163*Math.sin(j*.34),.852,.128*Math.cos(j*.34)+.006,.02,.02,.018,chrome,false,0,j*.34)
    b(0,.852,.146,.074,.056,.02,chrome,false,0,0,'soft'); b(0,.852,.154,.046,.03,.012,leather,false,0,0,'soft')
    strap(leather,[[-.14,1.12,.1,.042,.018],[-.09,1.05,.165,.042,.018],[.0,.955,.188,.042,.018],[.1,.858,.178,.042,.018],[.19,.77,.212,.042,.018]])
    strap(leather,[[-.14,1.12,-.09,.042,.018],[-.06,1.03,-.156,.042,.018],[.05,.93,-.152,.042,.018],[.17,.82,-.13,.042,.018],[.275,.755,.03,.042,.018],[.275,.75,.15,.042,.018]])
    purse('#453258','#5d4270')
    // A tour bandana, knotted at the throat.
    wear({skin:'scarf',k:.01,fuzz:.4,rough:.85})
    stroke(loop(26,a=>[.15*Math.sin(a),1.14-.026*Math.cos(a),-.012+.132*Math.cos(a),.062,.058]),leather,level(0,-.01))
    stroke([[-.1,1.12,.1,.05,.03],[0,1.075,.158,.12,.03],[.1,1.12,.1,.05,.03]],leather,ahead)
    b(0,1.05,.17,.075,.09,.03,leather)
    for(const [x,y] of [[-.05,1.095],[0,1.1],[.05,1.095],[-.024,1.066],[.024,1.066]])b(x,y,.17,.014,.014,.05,'#ff8fbd',false,0,0,'oval',{paint:true,feather:.001})
  }
  function gala() {
    neck()
    bodice(iris,true)
    // An upside-down tulip: two scalloped velvet tiers over a dark petal hem.
    const cut={skin:'dress',k:.012,fuzz:.55,rough:.6}
    skirt(velvet,velvet,{rx:.296,rz:.236,n:8,rip:.03,hem:.612})
    const tier=(top,hem,rx,rz,color,name,turn)=>{
      wear({...cut,skin:name})
      const edge=a=>hem-.03*Math.abs(Math.cos(4*a+turn))
      for(let j=0;j<8;j++) {
        const a=(j*TAU-2*turn)/8, u=Math.sin(a), v=Math.cos(a)
        stroke([[.12*u,top,.092*v,.07,.05],[(rx*.72)*u,mix(top,hem,.45),(rz*.72)*v,.15,.07],[(rx-.012)*u,hem+.03,(rz-.012)*v,.2,.055],[rx*u,hem-.016,rz*v,.12,.035]],color,level(),{k:.02})
      }
      b(0,mix(top,hem,.5),0,1.5*rx,(top-hem)*.9,1.5*rz,color)
      // The piping is dyed into the hem, so it can never come away from it.
      stroke(loop(72,a=>[(rx+.01)*Math.sin(a),edge(a)+.01,(rz+.01)*Math.cos(a),.044,.11]),piping,level(),{paint:true,feather:.002,fuzz:0,rough:.3,detail:'metal'},.016)
    }
    tier(.8,.665,.298,.24,velvet,'low',0)
    tier(.87,.745,.258,.206,iris,'high',Math.PI/2)
    // The night sky of the twenty-fourth, embroidered.
    const seek=finder(p=>['dress','low','high'].includes(p.skin))
    const star=(x,y,size)=>{
      const [,,z]=seek([x,y,.5],[0,0,-1]), ry=1.1*x/.3
      for(const [w,h] of [[.3,1],[1,.3]])b(x,y,z+.002,size*w,size*h,.012,piping,false,0,ry,'oval',{skin:null,detail:'metal',rough:.3})
    }
    for(const [x,y,size] of [[.066,.965,.06],[-.078,.935,.042],[-.12,.79,.044],[.045,.79,.036],[-.045,.7,.05],[-.18,.7,.036],[.12,.71,.03]])star(x,y,size)
    belt(piping,.874,.012)
    // Off-shoulder drape.
    wear({...cut,skin:'drape'})
    stroke(loop(30,a=>[.216*Math.sin(a),1.034-.02*Math.cos(a)-.014*Math.cos(2*a),-.002+.138*Math.cos(a),.075,.046]),iris,level(),{k:.01})
    stroke(loop(36,a=>[.222*Math.sin(a),1.074-.02*Math.cos(a)-.014*Math.cos(2*a),-.002+.136*Math.cos(a),.026,.028]),piping,level(),{skin:'drapegold',k:.004,detail:'metal',rough:.3,fuzz:0},.02)
    b(0,1.17,0,.4,.034,.4,velvet,false,0,0,'box',{skin:'body',paint:true,feather:.002,fuzz:.5})
    b(0,1.14,.09,.036,.044,.02,piping,false,0,0,'oval',metal)
    b(0,1.14,.1,.02,.026,.012,silk,false,0,0,'oval',enamel)
    strap(piping,[[-.16,1.09,.12,.02,.016],[-.1,1.02,.152,.02,.016],[.0,.93,.156,.02,.016],[.1,.85,.158,.02,.016],[.19,.775,.21,.02,.016]])
    strap(piping,[[-.16,1.09,-.11,.02,.016],[-.06,1.0,-.148,.02,.016],[.06,.9,-.142,.02,.016],[.17,.82,-.13,.02,.016],[.275,.755,.03,.02,.016],[.275,.75,.15,.02,.016]])
    purse(velvet,iris)
  }
  // Headwear leaves the buns, bangs, earrings and face alone.
  function hat() {
    if(outfit==='snow') {
      // Two knitted rings leave room for the buns.
      wear({skin:'hat',k:.012,fuzz:.7,rough:.95})
      b(0,1.635,-.022,.79,.645,.785,ice)
      // Fat ribs from the brim up to the pom.
      for(let i=0;i<18;i++) {
        const a=(i+.5)*TAU/18
        stroke(Array.from({length:7},(_,j)=>{
          const h=.12+.19*j, r=Math.cos(h)
          return [.391*r*Math.sin(a),1.635+.318*Math.sin(h),-.022+.388*r*Math.cos(a),.1*r+.012,.034]
        }),ice,around(0,1.635,-.022))
      }
      // Everything under the tilted brim goes, or it would hang over her ears.
      b(0,1.341,.027,1,.62,1.1,ice,false,-.267,Math.PI/2,'box',{cut:true,k:.02})
      stroke(loop(36,a=>[.408*Math.sin(a),1.655+.1*Math.cos(a)-.03*Math.sin(a)**2,-.045+.4*Math.cos(a),.1,.064]),cream,(x,y,z)=>[x,.3*(y-1.45),z],{skin:'cuffs',k:.01},.026)
      for(const s of sides) {
        const O=bun(s), A=lean(s), U=unit(cross(A,[0,0,1])), V=cross(A,U)
        stroke(loop(20,a=>[...O.map((v,k)=>v-.035*A[k]+.14*(U[k]*Math.cos(a)+V[k]*Math.sin(a))),.05,.05]),seam,around(...O),{skin:'cuffs',k:.01},.024)
      }
      wear({skin:'eye pom',k:.016,fuzz:1,rough:.95,detail:'fur',clump:.012})
      b(0,1.99,-.08,.17,.16,.17,cream)
    } else if(outfit==='encore') {
      // One huge stage bow, off centre beside her own left bun.
      const at=(u,v,w)=>[.15+1.2*(u*.95-v*.3),1.895+1.2*(u*.3+v*.95),.15+w]
      wear({skin:'bow',k:.012,fuzz:.35,rough:.6})
      for(const d of sides) {
        const loopy=[[0,0,0,.05,.05],[.06*d,.034,.02,.1,.06],[.13*d,.05,.02,.15,.062],[.178*d,.02,.008,.12,.05],[.19*d,-.005,-.004,.06,.03]]
        stroke(loopy.map(([u,v,w,W,t])=>[...at(u,v,w),1.2*W,1.15*t]),pink,ahead,{},.02)
        b(...at(.12*d,.036,.052),.105,.066,.05,'#b81d66',false,.3+.25*d,0,'oval',{cut:true,k:.012})
        stroke([[...at(0,-.01,.01),.04,.03],[...at(.045*d,-.05,.03),.08,.028],[...at(.075*d,-.1,.035),.1,.022]],pink,ahead,{},.02)
        b(...at(.198*d,.01,.0),.03,.24,.12,leather,false,.3,0,'oval',{paint:true,feather:.003})
      }
      b(...at(0,0,.034),.085,.095,.065,leather,false,.3,0,'soft')
      for(const v of [-.02,.02])b(...at(0,v,.068),.018,.018,.014,chrome,false,0,0,'oval',metal)
    } else if(outfit==='gala') {
      // A gilded comb rises between the buns like a small tiara.
      const at=a=>[.19*Math.sin(a),1.79+.07*Math.cos(a),.135+.05*Math.cos(a)]
      wear({skin:'comb',k:.006,detail:'metal',rough:.25,fuzz:0})
      stroke(Array.from({length:9},(_,i)=>[...at((i-4)*.3),.034,.03]),piping,()=>[0,.3,1],{},.02)
      for(const [i,h] of [[-3,.045],[-2,.065],[-1,.075],[0,.07],[1,.075],[2,.065],[3,.045]]) {
        const [x,y,z]=at(i*.3)
        stroke([[x,y,z,.03,.022],[x*1.06,y+h*.6,z+.004,.026,.02],[x*1.1,y+h,z,.018,.018]],piping,ahead,{},.014)
        b(x*1.1,y+h+.006,z,.027,.027,.027,'#fff4e2',false,0,0,'oval',enamel)
        if(i%2===0)b(x*1.03,y+h*.42,z+.014,.026,.034,.016,i?'#8fd4ff':'#7d63e6',false,0,0,'oval',enamel)
      }
      const [x,y,z]=at(0)
      // A crescent moon with one star caught in it.
      b(x,y+.135,z,.135,.135,.04,piping,false,0,0,'oval',{skin:'eye moon',k:.003})
      b(x+.03,y+.152,z,.106,.106,.12,piping,false,0,0,'oval',{skin:'eye moon',k:.003,cut:true})
      for(const [w,h] of [[.018,.062],[.062,.018]])b(x+.03,y+.15,z,w,h,.016,'#fff4e2',false,0,0,'oval',enamel)
    }
  }

  // ---- assemble
  const costume={
    hero:{body:original,legs:'#8a5a78',boot:{leather:'#46324f',sole:'#6d5a78',lace:rose,tongue:plum}},
    snow:{body:snowDay,legs:'#24648a',boot:{leather:'#2f84ab',sole:'#fff1d6',welt:knit,lace:knit,tongue:seam,cap:'#246d94'}},
    encore:{body:encore,legs:skin,boot:{leather:pink,sole:'#453258',welt:chrome,lace:'#ffd1e4',tongue:leather,cap:leather}},
    gala:{body:gala,legs:'#46348c',boot:{leather:'#46324f',sole:'#6d5a78',welt:piping,lace:piping,tongue:iris}},
  }[outfit]
  costume.body()
  for(const s of sides) {
    leg(s,m=>{
      tights(m,costume.legs)
      if(outfit==='encore') {
        // Fishnet over the knee, inked in two directions round the leg.
        const line=(from,turn)=>stroke(Array.from({length:7},(_,i)=>{
          const y=.64-.045*i, a=from+turn*i, r=mix(.086,.066,Math.min(1,i/4))
          return [(.12+.003*i)*s+r*Math.sin(a),y,.002+(r+.004)*Math.cos(a),.018,.06]
        }),leather,level(.127*s,0),{skin:'body',paint:true,feather:.002},.014)
        for(let j=0;j<4;j++)for(const d of sides)line(j*TAU/4+.4,d*.62)
      }
      boot(s,costume.boot)
      if(outfit==='hero')slouch(s,[knit,'#ffe9d2',knit])
      if(outfit==='snow')fleece(a=>[(.139+.092*Math.sin(a))*s,.35,-.012+.096*Math.cos(a)],cream,.074,10)
      if(outfit==='encore')slouch(s,[leather],.352,.088)
      if(outfit==='gala')slouch(s,[iris,piping],.352,.088)
    })
    arm(s,()=>{
      if(outfit==='hero'||outfit==='encore')tattoo(s)
      if(outfit==='hero') {
        hand(s)
        puff(s,'#533c60','#7a5074','#6f4f7e')
        cuff(s,'#2b1f38',silver)
      } else if(outfit==='snow') {
        wear({skin:'quilt',k:.006,fuzz:.25,rough:.6})
        for(const [x,y,w] of [[.262,1.065,.15],[.277,1.03,.185],[.303,.965,.175],[.326,.9,.165],[.346,.838,.155],[.363,.782,.142]])b(x*s,y,mix(0,.02,(1.03-y)*4),w,.086,w*1.04,ice,false,.3*s,0,'soft')
        fleece(a=>[(.376+.048*Math.sin(a))*s,.735,.032+.052*Math.cos(a)],cream,.056,8)
        // Mittens. One of them is a cat.
        const cat=s>0, wool={skin:'mitten',k:.016,fuzz:.7,rough:.95,detail:'knit'}, dye=cat?'#ffb35c':knit
        wear(wool)
        b(.386*s,.668,.045,.078,.13,.12,dye,false,.08*s)
        b(.384*s,.63,.052,.07,.08,.1,dye)
        stroke([[.374*s,.704,.085,.045,.045],[.36*s,.674,.118,.045,.045],[.352*s,.65,.128,.034,.034]],dye,()=>[s,0,0],{},.018)
        if(cat) {
          for(const z of [.022,.074])b(.398,.722,z,.03,.05,.036,dye,false,-.15,0,'oval',{k:.006})
          wear({skin:null,detail:'gloss',rough:.3})
          for(const z of [.028,.066])b(.424,.675,z,.008,.02,.014,leather)
          b(.427,.657,.047,.008,.01,.014,rose)
          for(const z of [.02,.074])for(const y of [.65,.661])wire([.4225,y,z-.008],[.4225,y+.002,z+.008],.004,leather)
        }
      } else if(outfit==='encore') {
        hand(s,skin,leather)
        // Rolled jacket sleeve with a studded epaulette.
        wear({skin:'sleeve',...hide,k:.016})
        b(.28*s,1.03,-.002,.165,.17,.175,pink,false,.35*s)
        b(.303*s,.965,-.004,.145,.12,.155,pink,false,.3*s)
        stroke(loop(18,a=>[(.314+.07*Math.sin(a))*s,.918-.018*Math.sin(a),-.004+.076*Math.cos(a),.05,.03]),leather,level(.314*s,0),{skin:'band'},.022)
        stroke([[.215*s,1.115,0,.07,.02],[.28*s,1.118,0,.085,.022],[.345*s,1.07,0,.07,.02]],leather,()=>[0,1,0],{skin:'band'})
        for(const [x,y,z] of [[.262,1.133,-.022],[.262,1.133,.022],[.305,1.121,-.022],[.305,1.121,.022],[.34,1.093,0]])b(x*s,y,z,.02,.02,.02,chrome,false,0,0,'oval',metal)
        cuff(s,leather,chrome)
      } else {
        // Elbow gloves, one ring over the glove, a small velvet puff.
        const satin={k:.014,fuzz:.4,rough:.5}
        hand(s,silk,null,satin)
        wear({...satin,skin:'body'})
        stroke([[.332,.885,-.002,.108,.112],[.352,.83,.01,.112,.116],[.37,.765,.024,.092,.098],[.381,.71,.036,.078,.088]].map(([x,...r])=>[x*s,...r]),silk,ahead,{},.022)
        wear({skin:'glovegold',k:.004,detail:'metal',rough:.3})
        stroke(loop(18,a=>[(.332+.06*Math.sin(a))*s,.89-.012*Math.sin(a),-.002+.062*Math.cos(a),.018,.018]),piping,level(.332*s,0),{},.018)
        if(s>0)b(.412*s,.648,.045,.02,.022,.02,'#8fd4ff',false,0,0,'oval',enamel)
        puff(s,iris,piping)
      }
    },outfit!=='snow')
  }
  bone('head',0,1.177,0)
  const front=face()
  brow(front)
  mouth(front)
  // Hair hangs from the head on a joint of its own, so the buns can lag a beat.
  bone('hair',0,1.177,0,{parent:'head'})
  mane()
  buns()
  hat()
  style(null)
  lids(front)
  moods(front)
  earrings()
  // The sculptor shades every joint with all the others, so a spare mouth would
  // leave a smudge on the one she wears. The spares are made well in front of
  // her. SnazActing and tools/look put each of them back on her face.
  for(const j of actor.joints)if(masked(j.id)) { j.z+=3; for(const p of j.parts)p.z+=3 }
  return actor
}

export function snazzica() {
  return sculpt('hero','hero')
}
// Snow Day, Encore and Midnight Gala, in the order the shop sells them.
export function outfits() {
  return ['snow','encore','gala'].map(name=>sculpt('hero-'+name,name))
}
