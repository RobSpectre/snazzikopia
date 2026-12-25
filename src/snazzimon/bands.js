// Six bands of three. Everybody in a trio shares one costume box: a lead who
// reads as tall, a drummer who reads as round and a rhythm player who reads
// as small. Pivots are the ones SnazActing plays: head, armL, armR and either
// guitar or kit. A drumstick has to land on (.69,1.17,.32) on its own side.
import {figure} from '../figure.js'
import {compile,distance} from '../sculpt/shapes.js'
import {gold, half, ivory, mint, pink, red, sides} from './kit.js'

const night='#33285a', plum='#3a2f45', edge='#5a4668', glint='#fff8e6', spark='#f9faff'
const felt={fuzz:.55,rough:.92,detail:'knit',k:.014}, weave={fuzz:.2,rough:.85,detail:'denim',k:.012}
const fur={fuzz:1,rough:.9,detail:'fur',clump:.012,k:.03}, short={fuzz:.7,rough:.85,detail:'fur',clump:.004,k:.022}
const hair={fuzz:.25,rough:.45,detail:'fur',clump:.006,k:.014}, wool={fuzz:1,rough:.95,detail:'fur',clump:.02,k:.02}
const hide={fuzz:0,rough:.42,detail:'leather',k:.01}, flesh={fuzz:.15,rough:.65,k:.026}
const shiny={fuzz:0,rough:.16,detail:'gloss',k:.006}, metal={fuzz:0,rough:.26,detail:'metal',k:.006}
const wood={fuzz:0,rough:.5,k:.006}, paper={fuzz:.2,rough:.82,k:.01}, bone={fuzz:0,rough:.4,k:.008}
const plain={skin:undefined,k:undefined,fuzz:undefined,rough:undefined,detail:undefined,clump:undefined}
const wash=(feather=.014)=>({paint:true,feather})

function workshop(rig) {
  const {b,bone,actor}=rig, compiled=new WeakMap(), closed=[]
  const oval=(x,y,z,w,h,d,c,o,rz=0,ry=0)=>b(x,y,z,w,h,d,c,false,rz,ry,'oval',o)
  const soft=(x,y,z,w,h,d,c,o,rz=0,ry=0)=>b(x,y,z,w,h,d,c,false,rz,ry,'soft',o)
  const box=(x,y,z,w,h,d,c,o,rz=0,ry=0)=>b(x,y,z,w,h,d,c,false,rz,ry,'box',o)
  // An upright cylinder, and one that faces the audience.
  const drum=(x,y,z,w,h,d,c,o,tilt=0)=>b(x,y,z,h,w,d,c,false,half+tilt,0,'tube',o)
  const coin=(x,y,z,w,h,depth,c,o,yaw=0)=>b(x,y,z,depth,h,w,c,false,0,yaw-half,'tube',o)
  const beam=([x,y,z],[u,v,t],h,d,c,o,shape='tube',glow=false)=>{
    const run=Math.hypot(u-x,t-z)
    b((x+u)/2,(y+v)/2,(z+t)/2,Math.hypot(run,v-y),h,d,c,glow,Math.atan2(v-y,run),Math.atan2(z-t,u-x),shape,o)
  }
  const tuft=(p,q,h,d,c,o)=>beam(p,q,h,d,c,o,'lock')
  const lamp=(x,y,z,w,h,d,c,o,yaw=0)=>b(x,y,z,w,h,d,c,true,0,yaw,'oval',o)

  // Clay rolled along a curve through [x,y,z,radius]. The colour may change
  // on the way, and `flat` thins it from front to back.
  function rope(path,c,o,flat=1) {
    const n=path.length-1, q=i=>path[Math.max(0,Math.min(n,i))]
    const at=s=>{
      const i=Math.min(n-1,Math.floor(s)), u=s-i, [a,p,r,d]=[-1,0,1,2].map(k=>q(i+k))
      return [...[0,1,2].map(j=>.5*(2*p[j]+(r[j]-a[j])*u+(2*a[j]-5*p[j]+4*r[j]-d[j])*u*u+(3*p[j]-3*r[j]+d[j]-a[j])*u*u*u)),p[3]+(r[3]-p[3])*u]
    }
    const tint=typeof c==='function'?c:()=>c, stops=[0]
    for(let i=0;i<n;i++) {
      const l=Math.hypot(...[0,1,2].map(j=>q(i+1)[j]-q(i)[j])), m=Math.max(1,Math.ceil(l/Math.max(.02,.4*(q(i)[3]+q(i+1)[3]))))
      for(let k=1;k<=m;k++)stops.push(i+k/m)
    }
    for(let k=1;k<stops.length;k++) {
      const p=at(stops[k-1]), r=at(stops[k]), w=p[3]+r[3], d=[0,1,2].map(j=>r[j]-p[j]), l=Math.hypot(...d), s=.3*w/(l||1)
      beam([0,1,2].map(j=>p[j]-d[j]*s),[0,1,2].map(j=>r[j]+d[j]*s),w,w*flat,tint((stops[k-1]+stops[k])/2/n),o)
    }
    for(const [k,s] of [[0,0],[n,1]]) {const [x,y,z,r]=q(k); oval(x,y,z,2*r,2*r,2*r*flat,tint(s),o)}
  }
  // A garment turned from [height, width, depth, forward] outlines, hem first.
  function bell(rings,c,o,x=0) {
    for(let i=0;i<rings.length-1;i++) {
      const [p,q]=[rings[i],rings[i+1]], m=Math.max(1,Math.ceil(Math.abs(q[0]-p[0])/.034))
      for(let k=0;k<m;k++) {
        const u=(k+.5)/m, s=u*u*(3-2*u)*.4+u*.6, v=j=>(p[j]||0)+((q[j]||0)-(p[j]||0))*s
        drum(x,p[0]+(q[0]-p[0])*u,v(3),v(1),Math.abs(q[0]-p[0])/m+.024,v(2),c,{k:.02,...o,k:Math.max(.018,o?.k||0)})
      }
    }
  }
  // A rolled edge with some thickness to it.
  function hem(y,w,d,c,o,z=0,h=.05) {
    drum(0,y,z,w+.05,.55*h,d+.05,c,o)
    drum(0,y,z,w+.026,h,d+.026,c,o)
  }
  // The nearest solid surface looking at the current joint from the front, so
  // buttons and eyes always sit on something.
  function front(x,y,back=false) {
    const set=actor.joints.at(-1).parts.filter(p=>!p.cut&&!p.paint&&!p.glow&&p.skin!==null)
    const s=back?-1:1
    for(let z=.95*s;z*s>-.6;) {
      let d=1
      for(const p of set) {
        if(!compiled.has(p))compiled.set(p,compile(p))
        d=Math.min(d,distance(compiled.get(p),x,y,z))
      }
      if(d<.0015)return z
      z-=s*Math.max(.002,.7*d)
    }
    return 0
  }
  // A round of felt glued square to whatever is there. The angle runs round the
  // body from the front, and `at` is the axis it turns on.
  function patch(angle,y,w,c,at=[0,0],o=felt,out=.005,deep=.018) {
    const n=Math.sin(angle), k=Math.cos(angle)
    const set=actor.joints.at(-1).parts.filter(p=>!p.cut&&!p.paint&&!p.glow&&p.skin!==null)
    for(const p of set) if(!compiled.has(p))compiled.set(p,compile(p))
    const near=(x,v,z)=>set.reduce((d,p)=>Math.min(d,distance(compiled.get(p),x,v,z)),1)
    let far=.8, d=1
    while(far>.02&&(d=near(at[0]+far*n,y,at[1]+far*k))>.001)far-=Math.max(.002,.7*d)
    const x=at[0]+far*n, z=at[1]+far*k, e=.02
    const g=[near(x+e,y,z)-near(x-e,y,z),near(x,y+e,z)-near(x,y-e,z),near(x,y,z+e)-near(x,y,z-e)], l=Math.hypot(...g)||1
    const [u,v,t]=g.map(q=>q/l), s=out
    b(x+u*s,y+v*s,z+t*s,deep,w,w,c,false,Math.asin(v),Math.atan2(u,t)-half,'tube',{...o,skin:null})
  }
  const lean=(x,y,e=.035)=>Math.max(-.7,Math.min(.7,.85*Math.atan((front(x-e,y)-front(x+e,y))/(2*e))))
  const button=(x,y,w,c,o=shiny)=>coin(x,y,front(x,y)+.008,w,w,.026,c,{...o,skin:null},lean(x,y))
  // A flat thing sewn or glued to the front: a patch, a door.
  const sew=(x,y,w,h,d,c,o,rz=0)=>box(x,y,front(x,y)+.2*d,w,h,d,c,o,rz,lean(x,y))

  // Rim, iris, crescent, pupil and two lights in one socket, a lash line that
  // is heavier at the outer corner, and as much lid as the mood asks for.
  // `open` runs from 1, wide awake, to 0. From the street camera, high above, the
  // corner by the nose sinks and turns any level lash into a glare: `soft` lifts it.
  function eye(x,y,w,h,iris,ray,{lid='#3a2f45',lash='#2a2138',open=1,tilt=0,white,rim='#241c30',out=0,pupil='#17111f',soft=0}={}) {
    const s=Math.min(w,h), yaw=lean(x,y), z=front(x,y)+out-.004, c=Math.cos(yaw), n=Math.sin(yaw), side=Math.sign(x)||1
    const put=(u,v,f)=>[x+u*w*c+f*s*n,y+v*h,z+f*s*c-u*w*n]
    const layer=(u,v,f,a,e,d,color,lit=false)=>b(...put(u,v,f),a*w,e*h,d*s,color,lit,tilt*side,yaw,'oval',plain)
    layer(0,0,0,1,1,.55,rim)
    if(white)layer(0,-.01,.05,.92,.92,.5,white)
    const m=white?.74:1, g=white?.05:0
    layer(0,-.029*m,.069+g,.89*m,.88*m,.483,iris)
    layer(0,-.14*m,.112+g,.77*m,.6*m,.42,ray)
    layer(0,.02*m,.152+g,.6*m,.7*m,.39,pupil)
    layer(-.13*m,.16*m,.33+g,.23*m,.2*m,.07,glint,true)
    layer(.12*m,-.1*m,.325+g,.1*m,.09*m,.05,spark,true)
    const edge=.5-.62*(1-open)
    if(open<1)oval(...put(0,(.56+edge)/2,.02),1.13*w,(.72-edge)*h,.86*s,lid,{...flesh,k:.006},tilt*side,yaw)
    // The inner end stops short, or it dips under the skin and comes up as a dash.
    const arc=[-1,-.5,0,.5,1].map(t=>t===-side?(soft?.38:.78)*t:t).map(t=>{
      const u=.53*t, v=open<1?edge-.1*t*t+tilt*side*t*w/h*.5:(.5*Math.sqrt(1-.72*t*t)+(tilt*.5*w/h-soft)*side*t)
      const f=.38*Math.sqrt(Math.max(0,1-3.6*u*u-(open<1?3.6*v*v:.93)))
      return [...put(u,v,.09+f),(.05+.022*t*side)*h*(Math.abs(t)===1?.7:1)]
    })
    rope(arc,lash,{fuzz:0,rough:.4,skin:'lash',k:.004})
    closed.push({at:put,w,h,s,yaw,lid,lash})
  }
  // Eyelids for a blink, hung on the head.
  function lids() {
    if(!closed.length)return
    bone('lids',0,1.093,0,{parent:'head'})
    closed.forEach(({at,w,h,s,yaw,lid,lash},i)=>{
      const o={...flesh,skin:'lid'+i,k:.004}
      oval(...at(0,0,.04),1.07*w,1.05*h,.82*s,lid,o,0,yaw)
      rope([-1,0,1].map(t=>[...at(.46*t,-.12-.16*(1-t*t),.06+.42*(1-.75*t*t)),.045*h]),lash,o)
    })
  }
  // A brow runs from the nose outwards. `rise` lifts its inner end.
  // With `out` it is rolled along a round forehead instead of bridging it.
  function brow(x,y,w,h,c,rise=0,o=hair,out) {
    const s=Math.sign(x), inner=[x-.5*w*s,y+rise], outer=[x+.5*w*s,y-.3*rise]
    if(out) {
      const at=u=>[inner[0]+(outer[0]-inner[0])*u,inner[1]+(outer[1]-inner[1])*u+.3*h*Math.sin(Math.PI*u)]
      rope([[0,.34],[.3,.5],[.65,.42],[1,.16]].map(([u,f])=>[...at(u),front(...at(u))+out,f*h]),c,{...o,clump:0,skin:'brow',k:.004},.8)
      return
    }
    tuft([...inner,front(...inner)+.006],[...outer,front(...outer)+.004],h,.8*h,c,{...o,clump:0,skin:'brow',k:.004})
  }

  // An open grin, nearly flat along the top lip and round below. `lift` is how
  // far the corners sit above the middle of it, `lean` tips it to one side.
  function grin(x,y,w,lift,{c='#5a2342',tongue='#ef5f7d',lean=0,r=.026}={}) {
    const deep=.5*(r+.62*lift)
    const arc=[-1,-.76,-.4,0,.4,.76,1].map(u=>{
      const q=Math.max(.007,deep*Math.sqrt(1-.97*u*u)), px=x+.5*w*u, py=y+.62*lift+.38*lift*u*u-q+lean*u
      return [px,py,front(px,py)+.004,q]
    })
    const mid=arc[3]
    rope(arc,c,{cut:true,k:.005})
    if(tongue)oval(mid[0]+.06*w,mid[1]-.55*deep,mid[2]-.6*deep,.5*w,1.1*deep,1.5*deep,tongue,{...shiny,skin:'tongue'})
  }

  // Trousers and a shoe with a sole, a heel and some spring in the toe.
  function leg(i,x,hip,c,o,r=.08,z=0) {
    rope([[.72*x*i,hip,0,r*1.12],[x*i*.98,hip*.55+.05,.03+z,r*.8],[x*i,.17,z-.015,r*.74]],c,o)
  }
  function boot(i,x,z,s,c,sole,o=hide,{curl=0,turn=.22,shaft=.2,cuff}={}) {
    const n=Math.sin(turn*i), k=Math.cos(turn*i), at=(f,u=0)=>[x*i+f*s*n+u*k,z+f*s*k-u*n], skin='boot'+i
    const lay=(form,f,y,w,h,d,color,p)=>{const [u,t]=at(f); form(u,y,t,w*s,h*s,d*s,color,p,0,turn*i)}
    lay(soft,.055,.03,.175,.062,.35,sole,{...o,skin})
    lay(soft,-.075,.03,.15,.06,.12,sole,{...o,skin})
    lay(oval,.02,.095*s,.15,.15,.24,c,{...o,skin,k:.02})
    lay(oval,.125,.088*s,.165,.125,.19,c,{...o,skin,k:.02})
    drum(x*i,.5*(.08+shaft),z-.02,.145*s,shaft-.05,.155*s,c,{...o,skin,k:.03})
    if(cuff)drum(x*i,shaft-.01,z-.02,.2*s,.055,.21*s,cuff,{...felt,skin:'cuffs'+i})
    if(curl) {
      const [u,t]=at(.2), [p,q]=at(.27), [e,f]=at(.25)
      rope([[u,.09*s,t,.05*s],[p,.12*s,q,.034*s],[e,.12*s+curl,f,.02*s]],c,{...o,skin})
    }
  }

  // Sleeve, cuff and hand. `to` is the wrist.
  function arm(i,to,c,o,{r=.078,elbow,cuff,cuffs=felt,wide=1.25,wrist=.72}={}) {
    bone(i<0?'armL':'armR',.309*i,1.029,0)
    const e=elbow||[(Math.abs(to[0])+.13)*i,Math.min(.86,to[1]+.08),.12], [x,y,z]=to
    rope([[.25*i,1.0,-.01,r],[.345*i,.955,.02,r*1.06],[...e,r*.94],[(e[0]+2*x)/3,(e[1]+2*y)/3,(e[2]+2*z)/3,r*.84],[x,y,z,r*wrist]],c,{...o,k:.02})
    if(cuff) {
      const d=[x-e[0],y-e[1],z-e[2]], l=Math.hypot(...d), at=s=>d.map((v,j)=>to[j]+v/l*s)
      beam(at(-.035),at(.022),2*r*wide,2*r*wide,cuff,{...cuffs,skin:'cuff',k:.012})
    }
  }
  // Seen from the back of the hand: a palm, three curled fingers and a thumb.
  function strum(x,y,z,s,c,o,aim=-.5) {
    const u=Math.cos(aim), v=Math.sin(aim), at=(f,g,t)=>[x+(f*u-g*v)*s,y+(f*v+g*u)*s,z+t*s], p={...o,skin:'hand',k:.012}
    oval(x,y,z,s,.86*s,.6*s,c,p,aim)
    for(const j of [-1,0,1])rope([[...at(.3,.27*j,.08),.165*s],[...at(.62,.29*j,.06),.15*s],[...at(.84-.07*j*j,.27*j,-.16),.115*s]],c,{...p,k:.007})
    rope([[...at(-.05,.32,.02),.16*s],[...at(.28,.62,-.02),.12*s]],c,p)
  }
  // Round a neck: palm behind, fingers over the front.
  function fret(g,u,s,c,o) {
    const p={...o,skin:'hand',k:.012}
    oval(...g(u,-.35*s,-.5*s),.95*s,.8*s,.62*s,c,p,g.a)
    for(const j of [-1,0,1])rope([[...g(u+.29*j*s,-.52*s,-.1*s),.15*s],[...g(u+.3*j*s,-.4*s,.4*s),.145*s],[...g(u+.3*j*s,.08*s,.46*s),.115*s]],c,{...p,k:.007})
    rope([[...g(u-.3*s,.1*s,-.45*s),.15*s],[...g(u-.36*s,.52*s,-.2*s),.12*s]],c,p)
  }
  // A drummer's arm: sleeve, fist and the stick that belongs to it.
  function stick(i,c,o,skin,look,{r=.085,cuff,cuffs,wide,s=.15,rod='#e2b06a',rods=wood,tip}={}) {
    arm(i,[.4*i,.875,.37],c,o,{r,elbow:[.5*i,.83,.12],cuff,cuffs,wide})
    const x=.402*i, y=.925, z=.425, p={...look,skin:'hand',k:.012}
    oval(x,y,z,s,.92*s,.86*s,skin,p)
    for(const j of [-1,0,1])oval(x-.05*s*i,y+.27*j*s,z+.36*s,.74*s,.27*s,.42*s,skin,{...p,k:.005},.1*i)
    rope([[x-.4*s*i,y+.1*s,z+.1*s,.16*s],[x-.2*s*i,y+.5*s,z+.32*s,.13*s]],skin,p)
    if(tip)tip([.373*i,.81,.44],[.502*i,1.306,.388])
    else {
      beam([.373*i,.79,.44],[.502*i,1.3,.388],.03,.03,rod,{...rods,skin:null})
      oval(.504*i,1.306,.388,.05,.066,.05,rod,{...rods,skin:null})
    }
  }

  // Everything on an instrument is measured along its neck.
  function axis(x,y,z,a) {
    const c=Math.cos(a), s=Math.sin(a), g=(u,v,w=0)=>[x+u*c-v*s,y+u*s+v*c,z+w]
    return Object.assign(g,{a})
  }
  function neck(g,from,to,{h=.07,c='#b6784f',board=plum,frets=4,strings='#e6e2f4',bridge,w=.05,dots=ivory}={}) {
    const mid=(from+to)/2, l=to-from
    box(...g(mid,0,0),l,h,.055,c,{...wood,skin:'neck'},g.a)
    box(...g(mid,0,.03),l,.8*h,.02,board,{...wood,skin:'neck',k:.002},g.a)
    for(let k=1;k<=frets;k++)beam(g(from+l*k/(frets+1.4),-.42*h,.045),g(from+l*k/(frets+1.4),.42*h,.045),.01,.01,dots,{...metal,skin:null})
    for(const j of [-1,0,1])beam(g(bridge??from-.2,.24*h*j,w+.012),g(to+.05,.24*h*j,.052),.007,.007,strings,{...metal,skin:null})
  }
  const pegs=(g,u,c,n=2,v=.075,step=.055,o=metal)=>{
    for(let k=0;k<n;k++) for(const j of sides)beam(g(u+k*step,(v-.024)*j),g(u+k*step,(v+.022)*j),.034,.03,c,{...o,skin:null})
  }
  // The one stage light everybody gets, sunk into the front of the instrument.
  function pilot(g,u,v,c,w=.044) {
    const [x,y]=g(u,v)
    lamp(x,y,front(x,y)+.006,w,w,.03,c,{skin:null})
  }
  // A strap from the hip, over her left shoulder and down the back.
  function strap(c,o,w=.5,d=.3,r=.024) {
    rope([[-.42*w,.66,.4*d,r],[-.12*w,.84,.56*d,r],[.24*w,1.02,.5*d,r],[.4*w,1.09,.06*d,r],[.22*w,1.0,-.52*d,r],[-.2*w,.8,-.55*d,r],[-.46*w,.66,-.3*d,r]],c,{...o,skin:'strap'})
  }
  return {b,bone,oval,soft,box,drum,coin,beam,tuft,lamp,rope,bell,hem,front,lean,button,sew,patch,eye,lids,brow,grin,leg,boot,arm,strum,fret,stick,axis,neck,pegs,pilot,strap}
}

// Irving Plaza: goblin metal. Moss, bone and rust, patched tunics, and a
// coat-check ticket on every ear.
const goblin=(skin='#7fb04a')=>({skin,shade:'#557f3a',light:'#abd070',inner:'#d98a7a'})
function goblinEar(t,i,tip,g,h=.17,notch=true) {
  const {rope,oval,box,front}=t, [x,y,z]=[.19*i,1.35,-.03], [u,v,w]=tip
  const mid=[(x+u)/2,(y+v)/2+.03,(z+w)/2]
  rope([[x,y,z,h*.36],[(x+mid[0])/2,(y+mid[1])/2+.01,(z+mid[2])/2,h*.5],[...mid,h*.42],[(u+mid[0])/2,(v+mid[1])/2+.01,(w+mid[2])/2,h*.24],[u,v,w,.013]],g.skin,{...flesh,k:.016},.42)
  oval(.62*x+.38*u,.62*y+.38*v+.02,z+.08,1.0*Math.abs(u-x),h*.42,.14,g.inner,wash(.012),Math.atan2(v-y,u-x))
  if(notch)oval(.42*x+.58*u,mid[1]-h*.3,mid[2],.062,.07,.2,g.shade,{cut:true,k:.006},.4*i)
  if(i<0) {
    // Ticket 001. Nobody has ever gone back for the coat.
    const a=.35*x+.65*u, b=mid[1]-.5*h
    box(a,b-.03,mid[2]+.035,.062,.085,.012,ivory,{...paper,skin:null},.16)
    oval(a,b+.022,mid[2]+.03,.028,.028,.028,gold,{...metal,skin:null})
  }
}
function irvingLead(t) {
  const {bone:joint,oval,soft,box,drum,beam,tuft,rope,bell,front,button,sew,eye,lids,brow,leg,boot,arm,strum,fret,axis,neck,pegs,strap}=t
  const g=goblin(), rust='#a5532f'
  for(const i of sides) {
    leg(i,.17,.6,'#5b4a6b',weave,.074)
    boot(i,.18,.02,1.12,'#7a4438','#3c2b3e',hide,{curl:.075,shaft:.25})
    drum(.18*i,.235,0,.18,.05,.19,'#c98a5a',{...fur,clump:.008,skin:'cuff'+i})
  }
  bell([[.5,.46,.34],[.6,.38,.29],[.72,.33,.25],[.88,.42,.28],[1.0,.52,.28],[1.07,.3,.24]],rust,felt)
  for(let k=0;k<11;k++) {
    const a=2*Math.PI*(k+.3)/11, c=Math.cos(a), s=Math.sin(a), l=.40+.05*(k*7%3)
    tuft([.185*c,.56,.13*s],[.26*c,l,.2*s],.13,.06,k%4===1?'#8a4129':rust,{...felt,k:.02})
  }
  sew(-.1,.9,.13,.12,.03,'#c98a3c',{...felt,skin:'patch',k:.004},.2)
  sew(.12,.6,.12,.11,.03,'#5b4a6b',{...felt,skin:'patch',k:.004},-.15)
  drum(0,.715,0,.385,.055,.305,'#4a3340',{...hide,skin:'belt'})
  beam([-.06,.715,front(0,.715)+.02],[.06,.73,front(0,.715)+.02],.045,.045,ivory,{...bone,skin:'toggle'},'soft')
  rope([[-.2,1.05,.1,.05],[0,1.0,.17,.055],[.2,1.05,.1,.05],[.21,1.08,-.08,.05],[0,1.07,-.16,.05],[-.21,1.08,-.08,.05],[-.2,1.05,.1,.05]],'#6b5148',{...fur,clump:.016,skin:'ruff'})
  strap('#4a3340',hide,.5,.29)

  joint('head',0,1.093,0)
  oval(0,1.41,-.02,.46,.42,.44,g.skin,flesh)
  oval(0,1.27,.03,.47,.3,.38,g.skin,flesh)
  soft(0,1.165,.06,.27,.15,.27,g.skin,{...flesh,k:.04})
  for(const i of sides)oval(.15*i,1.3,.14,.16,.13,.14,g.light,flesh)
  rope([[0,1.42,.16,.04],[0,1.36,.27,.05],[.005,1.3,.36,.052],[.01,1.245,.4,.03]],g.skin,{...flesh,k:.03})
  oval(.01,1.27,.4,.11,.1,.1,'#d9785c',wash(.03))
  // Screaming, and having the time of his life.
  oval(0,1.175,.24,.25,.125,.24,'#5a2342',{cut:true,k:.014},.07)
  oval(.01,1.137,.2,.14,.06,.16,'#ef5f7d',{...shiny,skin:'tongue'})
  for(const i of sides) {
    tuft([.085*i,1.235,.2],[.075*i,1.165,.235],.045,.036,ivory,{...bone,skin:'tooth'})
    tuft([.05*i,1.112,.21],[.052*i,1.16,.235],.036,.032,ivory,{...bone,skin:'tooth'})
    goblinEar(t,i,i<0?[-.63,1.5,-.12]:[.6,1.6,-.1],g,.19)
    eye(.112*i,1.392,.165,.175,'#8a7a1c','#f2ff7d',{lid:g.shade,lash:'#33402a',tilt:-.06,soft:.09})
    brow(.125*i,1.512+(i>0?.02:0),.18,.04,'#3f5c2c',.03)
  }
  const crest=[[.17,.10,1.79,.0],[.1,.04,1.98,-.02],[.0,-.06,2.05,.03],[-.1,-.2,1.99,-.02],[-.17,-.33,1.83,.02],[-.2,-.4,1.62,0]]
  crest.forEach(([z,w,y,x],k)=>tuft([0,1.5-.02*k,z],[x,y,w],.21,.11,k%2?'#8fd957':'#abf46a',{...hair,skin:'crest',k:.012}))
  for(const [x,z,u,v,w] of [[-.14,-.14,-.2,1.08,-.27],[0,-.18,.03,1.0,-.33],[.14,-.14,.2,1.1,-.26]])
    tuft([x,1.42,z],[u,v,w],.2,.14,'#7fc44c',{...hair,skin:'crest'})
  lids()

  const n=axis(-.17,.73,.36,.44)
  joint('guitar',0,.801,.352)
  // A felling axe with six strings and one bite missing.
  const blade={...metal,skin:'blade',k:.012}
  t.coin(...n(-.06,0,0),.52,.52,.075,'#b9c6d8',blade)
  t.coin(...n(-.02,.36,0),.44,.44,.4,'#7d8ba3',{...blade,cut:true})
  t.coin(...n(-.02,-.36,0),.44,.44,.4,'#7d8ba3',{...blade,cut:true})
  for(const [u,v,r] of [[-.31,.04,.075],[-.3,-.05,.06],[-.24,.12,.05]])t.coin(...n(u,v,0),r,r,.4,'#e8f0ff',{...blade,cut:true,k:.004})
  box(...n(-.04,0,.02),.22,.13,.085,rust,{...wood,skin:'neck',k:.008},n.a)
  neck(n,.02,.78,{h:.062,c:'#8a4f36',board:'#4a3340',bridge:-.13,w:.052})
  soft(...n(.83,.0,0),.16,.12,.06,'#8a4f36',{...wood,skin:'neck'},n.a)
  tuft(n(.8,.03,0),n(.98,.11,0),.07,.05,ivory,{...bone,skin:'horn'})
  tuft(n(.8,-.03,0),n(.98,-.11,0),.07,.05,ivory,{...bone,skin:'horn'})
  beam(n(-.08,-.055,.068),n(-.08,.055,.068),.03,.03,ivory,{...bone,skin:null})
  t.pilot(n,-.16,-.1,'#abf46a')

  arm(-1,[-.24,.79,.42],'#8a4129',felt,{r:.07,cuff:'#c98a5a',cuffs:{...fur,clump:.008},wide:1.3})
  strum(-.17,.755,.47,.135,g.skin,flesh,-.35)
  arm(1,[.37,.9,.33],'#8a4129',felt,{r:.07,cuff:'#c98a5a',cuffs:{...fur,clump:.008},wide:1.3})
  fret(n,.56,.135,g.skin,flesh)
}

function irvingDrums(t) {
  const {bone:joint,oval,soft,box,drum,coin,beam,tuft,rope,bell,hem,front,button,sew,eye,lids,leg,boot,stick}=t
  const g=goblin('#6f9f52'), iron='#6d6488'
  for(const i of sides) {
    leg(i,.24,.45,'#5b4a6b',weave,.1)
    boot(i,.25,.02,1.25,'#7a4438','#3c2b3e',hide,{shaft:.22})
  }
  bell([[.26,.66,.5],[.36,.74,.56],[.55,.83,.6,.01],[.75,.76,.56,.01],[.95,.6,.44],[1.06,.36,.32]],'#d0934a',felt)
  hem(.27,.64,.48,'#8a5f34',felt)
  for(const [x,y,c,z] of [[-.2,.84,'#a5532f',.2],[.2,.7,'#5b4a6b',-.2]])sew(x,y,.16,.15,.03,c,{...felt,skin:'patch',k:.004},z)
  drum(0,.58,0,.86,.06,.63,'#4a3340',{...hide,skin:'belt'})
  rope([[-.26,1.03,.1,.06],[-.12,.97,.21,.07],[.12,.97,.21,.07],[.26,1.03,.1,.06],[.25,1.05,-.12,.06],[0,1.04,-.2,.06],[-.25,1.05,-.12,.06],[-.26,1.03,.1,.06]],'#6b5148',{...fur,clump:.018,skin:'ruff'})
  button(0,.88,.06,ivory,bone)

  joint('head',0,1.093,0)
  oval(0,1.32,-.01,.62,.44,.5,g.skin,flesh)
  oval(0,1.18,.05,.6,.26,.42,g.skin,{...flesh,k:.05})
  oval(0,1.1,.06,.34,.13,.3,g.light,{...flesh,k:.04})
  // The helmet was made for somebody with a smaller ego.
  const cap={...metal,skin:'helm',k:.012}
  oval(0,1.5,-.03,.64,.5,.6,iron,cap)
  oval(0,1.33,.0,.9,.26,.9,iron,{...cap,cut:true})
  rope([[-.33,1.44,.02,.034],[-.2,1.465,.25,.036],[0,1.47,.31,.036],[.2,1.465,.25,.036],[.33,1.44,.02,.034],[.22,1.44,-.26,.034],[0,1.44,-.33,.034],[-.22,1.44,-.26,.034],[-.33,1.44,.02,.034]],'#8d83a8',{...cap,k:.006})
  rope([[0,1.48,.31,.024],[0,1.66,.2,.026],[0,1.75,-.03,.028],[0,1.66,-.26,.026],[0,1.48,-.33,.024]],'#8d83a8',{...cap,k:.006})
  for(const i of sides) {
    rope([[.27*i,1.56,-.02,.085],[.42*i,1.61,-.02,.075],[.51*i,1.72,-.02,.056],[.5*i,1.86,0,.036],[.44*i,1.94,.03,.012]],
      u=>u>.72?'#fff6de':u>.24&&u<.32?'#b99a78':'#ead7ae',{...bone,skin:'horn',k:.012})
    coin(.21*i,1.52,.27,.045,.045,.03,gold,{...metal,skin:null},.6*i)
    goblinEar(t,i,[.62*i,1.27+(i>0?.05:0),-.1],g,.17)
    eye(.13*i,1.365,.17,.15,'#a5611c','#ffd64f',{lid:g.shade,lash:'#33402a',open:.78})
    tuft([.15*i,1.14,.23],[.17*i,1.245,.285],.065,.055,ivory,{...bone,skin:'tooth'})
    oval(.21*i,1.24,.2,.16,.12,.12,'#a9bd62',wash(.04))
  }
  oval(0,1.29,.27,.19,.15,.16,'#8bb861',{...flesh,k:.02})
  oval(0,1.27,.36,.16,.1,.1,'#d9785c',wash(.03))
  rope([[-.16,1.165,.26,.013],[0,1.13,.32,.015],[.16,1.165,.26,.013]],'#4a2a3c',{cut:true,k:.008})
  tuft([0,1.08,.2],[.02,.93,.3],.16,.1,'#abf46a',{...hair,skin:'beard'})
  for(const i of sides)tuft([.09*i,1.09,.18],[.13*i,.97,.26],.12,.08,'#8fd957',{...hair,skin:'beard'})
  lids()

  joint('kit')
  // Dinner was at six. Sound check was at five.
  const pot={...metal,k:.02,skin:'pot'}
  bell([[.13,.44,.4,.6],[.22,.66,.6,.6],[.42,.8,.72,.6],[.58,.74,.66,.6],[.66,.66,.6,.6]],iron,pot)
  drum(0,.68,.6,.76,.06,.7,'#8d83a8',{...pot,k:.01})
  drum(0,.705,.6,.6,.04,.54,'#abf46a',{fuzz:0,rough:.3,skin:'stew',k:.004})
  t.lamp(.12,.735,.66,.12,.05,.12,'#d7ff9a',{skin:'glow',k:.01})
  t.lamp(-.1,.732,.7,.08,.04,.08,'#d7ff9a',{skin:'glow',k:.01})
  for(const i of sides) {
    tuft([.2*i,.2,.75],[.27*i,.0,.86],.13,.12,'#4f4867',pot)
    rope([[.33*i,.62,.72,.022],[.45*i,.58,.76,.022],[.46*i,.47,.78,.022],[.37*i,.44,.8,.022]],'#c9b7e2',{...metal,skin:'ring'})
    // Upturned saucepans on posts of kindling, frying pans for cymbals.
    rope([[.62*i,.03,.42,.034],[.57*i,.3,.4,.028],[.6*i,.62,.4,.032]],'#8a5a3c',{...wood,skin:'post'+i})
    drum(.55*i,.68,.42,.33,.2,.31,i<0?'#c9774a':'#a9b4cc',{...metal,skin:'pan'+i})
    drum(.55*i,.78,.42,.36,.03,.34,i<0?'#e29a6a':'#cfd8ea',{...metal,skin:'pan'+i})
    beam([.72*i,.7,.42],[.92*i,.66,.5],.05,.035,'#5b4a5f',{...wood,skin:'pan'+i})
    beam([.72*i,.02,.24],[.69*i,1.15,.3],.034,.034,'#8a5a3c',{...wood,skin:'mast'+i})
    t.b(.69*i,1.165,.32,.5,.045,.44,'#5f5877',false,-.11*i,0,'oval',{...metal,skin:'lid'+i})
    t.b(.69*i,1.185,.32,.36,.03,.31,'#8d83a8',false,-.11*i,0,'oval',{...metal,skin:'lid'+i,k:.004})
    beam([.88*i,1.13,.36],[1.08*i,1.08,.48],.045,.03,'#4a3340',{...wood,skin:'lid'+i})
  }
  for(const i of sides)stick(i,'#b87c3c',felt,g.skin,flesh,{r:.095,cuff:'#6b5148',cuffs:{...fur,clump:.01},wide:1.2,s:.17,
    rod:ivory,rods:bone,tip:(p,q)=>{
      rope([[...p,.02],[...q,.018]],ivory,{...bone,skin:'femur'})
      for(const k of sides)oval(q[0]+.022*k,q[1]+.008,q[2],.05,.052,.045,ivory,{...bone,skin:'femur'})
    }})
}

function irvingRhythm(t) {
  const {bone:joint,oval,soft,box,drum,beam,tuft,rope,bell,front,button,sew,eye,lids,brow,leg,boot,arm,strum,fret,axis,neck,pegs}=t
  const g={...goblin('#93bd50'),light:'#c3e07f'}
  for(const i of sides) {
    leg(i,.12,.36,'#8a4129',weave,.066)
    boot(i,.14,.03,1.2,'#5b4a6b','#3c2b3e',hide,{shaft:.17,curl:.05})
  }
  bell([[.3,.5,.38],[.4,.46,.35],[.6,.4,.31],[.85,.42,.28],[.98,.46,.26],[1.04,.26,.22]],'#6d5b86',felt)
  for(let k=0;k<9;k++) {
    const a=2*Math.PI*(k+.6)/9, c=Math.cos(a), s=Math.sin(a)
    tuft([.2*c,.36,.15*s],[.27*c,.22+.04*(k%2),.21*s],.14,.06,k%3===1?'#54466c':'#6d5b86',{...felt,k:.02})
  }
  sew(.09,.5,.13,.13,.03,'#c98a3c',{...felt,skin:'patch',k:.004},.25)
  drum(0,.6,0,.43,.05,.34,'#c98a5a',{...hide,skin:'belt'})
  rope([[-.2,1.0,.1,.045],[0,.93,.17,.05],[.2,1.0,.1,.045],[.18,1.02,-.1,.045],[0,1.02,-.15,.045],[-.18,1.02,-.1,.045],[-.2,1.0,.1,.045]],'#c98a5a',{...fur,clump:.014,skin:'ruff'})

  joint('head',0,1.093,0)
  oval(0,1.3,-.01,.56,.46,.48,g.skin,flesh)
  oval(0,1.2,.05,.52,.28,.4,g.skin,{...flesh,k:.05})
  oval(0,1.12,.1,.26,.12,.24,g.light,{...flesh,k:.04})
  oval(0,1.235,.26,.1,.085,.1,'#a9cf5e',{...flesh,k:.018})
  oval(0,1.23,.31,.1,.07,.07,'#e2866a',wash(.02))
  // Grinning so hard that the ears have to come along.
  t.grin(.01,1.118,.24,.05,{lean:.012,r:.036})
  tuft([-.06,1.175,.255],[-.064,1.12,.27],.05,.035,ivory,{...bone,skin:'tooth'})
  tuft([.085,1.115,.23],[.09,1.175,.255],.045,.035,ivory,{...bone,skin:'tooth'})
  for(const i of sides) {
    goblinEar(t,i,i<0?[-.66,1.42,-.06]:[.7,1.3,-.06],g,.27)
    eye(.135*i,1.318,.2,.215,'#3f7a3a','#abf46a',{lid:g.shade,lash:'#33402a',tilt:-.04,soft:.09})
    brow(.14*i,1.465+(i<0?.012:0),.14,.038,'#5a7d33',.035)
    oval(.2*i,1.18,.2,.13,.08,.1,'#e09a62',wash(.04))
  }
  // Topknot, tied with something from the soup.
  for(const [x,y,z,u,v,w] of [[0,1.5,0,-.13,1.68,-.06],[0,1.5,0,.03,1.72,-.02],[0,1.5,0,.16,1.64,-.05],[0,1.5,-.02,.04,1.6,-.2]])
    tuft([x,y,z],[u,v,w],.12,.1,u===.03?'#abf46a':'#8fd957',{...hair,skin:'crest'})
  beam([-.12,1.53,.03],[.12,1.55,.03],.036,.036,ivory,{...bone,skin:'pin'})
  for(const i of sides) for(const k of sides)oval(.13*i,1.54+.01*i+.018*k,.03,.045,.045,.045,ivory,{...bone,skin:'pin'})
  lids()

  const n=axis(-.3,.6,.36,.46)
  joint('guitar',0,.801,.352)
  // Built from a door. Longer than she is tall, and louder.
  const slab={...wood,skin:'slab',k:.02}
  soft(...n(-.1,0,0),.44,.34,.09,'#a5532f',slab,n.a)
  tuft(n(.02,.12,0),n(.3,.2,0),.13,.08,'#a5532f',slab)
  tuft(n(.02,-.1,0),n(.22,-.21,0),.12,.08,'#a5532f',slab)
  tuft(n(-.2,.1,0),n(-.42,.2,0),.14,.08,'#a5532f',slab)
  tuft(n(-.2,-.1,0),n(-.4,-.18,0),.14,.08,'#a5532f',slab)
  box(...n(-.08,-.005,.04),.24,.16,.03,'#d08348',{...wood,skin:'plate',k:.004},n.a)
  neck(n,.04,1.13,{h:.075,c:'#8a5a3c',board:'#4a3340',frets:6,bridge:-.2,w:.062})
  soft(...n(1.2,.01,0),.2,.14,.06,'#a5532f',{...wood,skin:'neck'},n.a)
  pegs(n,1.15,ivory,2,.085,.08,bone)
  for(const v of [-.07,.07])oval(...n(-.24,v,.055),.045,.045,.03,ivory,{...bone,skin:null})
  t.lamp(...n(-.02,-.085,.056),.03,.03,.02,'#abf46a',{skin:null})

  arm(-1,[-.33,.7,.4],'#54466c',felt,{r:.068,elbow:[-.46,.8,.12],cuff:'#c98a5a',cuffs:{...fur,clump:.008}})
  strum(-.27,.65,.46,.14,g.skin,flesh,-.2)
  arm(1,[.33,.84,.33],'#54466c',felt,{r:.068,cuff:'#c98a5a',cuffs:{...fur,clump:.008}})
  fret(n,.68,.14,g.skin,flesh)
}

// Bowery Ballroom: cherry-cola noise pop. Moonlit cats, dark glasses, swing
// coats, and the same cherry sticker on everything they own.
const cocoa='#6b4052', cola='#4c2f43'
function cherries(t,x,y,z,s=1) {
  for(const i of sides)t.oval(x+.024*s*i,y-.01*s*(i+1),z,.042*s,.042*s,.026,'#ef334b',{...shiny,skin:null})
  t.beam([x-.02*s,y+.01*s,z],[x+.016*s,y+.055*s,z],.008,.008,'#2f7d5b',{skin:null})
}
function cat(t,{coat,pale,ears,w=.54,ear='#e88aa8',earIn=.15,tall=1}) {
  const {oval,tuft}=t
  oval(0,1.35,-.01,w,.46*tall,.46,coat,short)
  oval(0,1.25,.03,w*.98,.3,.4,coat,{...short,k:.04})
  for(const i of sides) {
    tuft([.2*i,1.24,.04],[w*.62*i,1.2,-.02],.14,.1,coat,{...short,k:.02})
    tuft([.2*i,1.18,.04],[w*.5*i,1.1,.02],.12,.1,coat,{...short,k:.02})
    oval(.055*i,1.19,.2,.13,.1,.12,pale,{...short,k:.016})
    tuft([earIn*i,1.46,-.01],[ears[0]*i,ears[1],ears[2]],.2,.12,coat,{...short,skin:'ear',k:.012})
    tuft([(earIn+.012)*i,1.5,.045],[(ears[0]-.01)*i,ears[1]-.05,ears[2]+.055],.11,.06,ear,{...short,skin:'ear',k:.004})
  }
  oval(0,1.14,.16,.12,.07,.12,pale,{...short,k:.02})
  oval(0,1.232,.262,.056,.04,.04,'#e65b78',{...shiny,skin:null})
}
// Two shiny lenses with the stage lights in them.
function shades(t,x,y,w,h,{c='#2a2038',rim,form='oval',tilt=0,out=.012}={}) {
  const {b,beam,front,lean}=t
  for(const i of sides) {
    const z=front(x*i,y)+out, yaw=.7*lean(x*i,y), n=Math.sin(yaw), k=Math.cos(yaw)
    b(x*i,y,z,w+.034,h+.034,.05,rim,false,tilt*i,yaw,form,{...shiny,skin:'rim',k:.004})
    b(x*i+.016*n,y,z+.016,w,h,.045,c,false,tilt*i,yaw,form,{...shiny,skin:'lens',k:.004})
    b(x*i-.22*w*k+.03*n,y+.2*h,z+.034,.3*w,.2*h,.022,glint,true,.7,yaw,'oval',{...shiny,skin:null})
    b(x*i+.2*w*k+.03*n,y-.2*h,z+.032,.14*w,.1*h,.016,spark,true,.7,yaw,'oval',{...shiny,skin:null})
    beam([(x+.5*w)*i,y+.1*h,z],[.27*i,y+.12*h,-.02],.024,.024,rim,{...shiny,skin:'arms'})
  }
  beam([-x+.4*w,y+.1*h,front(0,y)+.03],[x-.4*w,y+.1*h,front(0,y)+.03],.026,.026,rim,{...shiny,skin:'rim',k:.006})
}
function catTail(t,path,c,tip) {
  t.rope(path,u=>u>.78?tip:c,{...short,skin:'tail'})
}
function boweryLead(t) {
  const {bone:joint,oval,soft,box,drum,coin,beam,tuft,rope,bell,hem,front,button,lids,brow,leg,boot,arm,strum,fret,axis,neck,pegs,strap}=t
  const coat='#a596c8', pale='#efe4f2', silk='#fff0c9', shade='#ecd08f'
  for(const i of sides) {
    leg(i,.12,.56,'#43c9b4',{...weave,detail:'knit'},.07)
    boot(i,.15,.02,1.08,'#fff0dc',cocoa,shiny,{shaft:.33})
  }
  catTail(t,[[0,.62,-.16,.045],[-.12,.5,-.32,.045],[-.32,.56,-.4,.042],[-.38,.76,-.38,.038],[-.3,.88,-.36,.02]],coat,pale)
  // A swing coat: tiny shoulders, enormous hem.
  bell([[.44,.72,.56],[.52,.66,.51],[.7,.5,.39],[.88,.4,.3],[1.0,.46,.28],[1.07,.26,.22]],'#f0588f',felt)
  hem(.45,.7,.54,'#fff0dc',felt)
  beam([0,.48,front(0,.5)-.002],[0,.98,front(0,.95)-.002],.02,.02,'#c23a72',{paint:true,feather:.002})
  for(const [k,y] of [.86,.72,.58].entries())button(.075,y,.066,'#fff0dc')
  for(const i of sides)tuft([.02*i,1.06,.13],[.24*i,.95,.15],.12,.05,'#fff0dc',{...felt,skin:'collar'})
  tuft([0,1.05,-.1],[0,.94,-.2],.36,.06,'#fff0dc',{...felt,skin:'collar'})
  strap(cocoa,hide,.46,.32)

  joint('head',0,1.093,0)
  cat(t,{coat,pale,ears:[.27,1.86,-.07],w:.5})
  t.grin(.004,1.146,.15,.042,{lean:.006,r:.024})
  shades(t,.125,1.335,.185,.165,{rim:'#ff6fa4',tilt:-.06})
  // The bob: a heavy fringe, a helmet of hair and two ends that flip.
  const wig={...hair,skin:'wig',k:.022}
  oval(0,1.51,-.06,.6,.36,.54,silk,wig)
  oval(0,1.38,-.17,.6,.5,.36,silk,wig)
  for(const [x,u,v,c] of [[-.18,-.25,1.415,silk],[-.06,-.1,1.42,shade],[.06,.06,1.425,silk],[.17,.24,1.42,silk]])tuft([x*.6,1.63,.1],[u,v,.24-.2*u*u],.17,.09,c,wig)
  for(const i of sides) {
    rope([[.27*i,1.5,-.0,.1],[.315*i,1.32,.02,.095],[.31*i,1.17,.03,.08],[.37*i,1.09,.05,.05],[.44*i,1.12,.05,.018]],u=>u>.5&&u<.72?shade:silk,wig)
    rope([[.2*i,1.4,-.24,.1],[.25*i,1.2,-.25,.09],[.31*i,1.1,-.27,.055],[.39*i,1.13,-.28,.018]],silk,wig)
  }
  rope([[-.24,1.66,.06,.024],[0,1.725,.05,.026],[.24,1.66,.06,.024]],'#ff569b',{...shiny,skin:'band'})
  for(const i of sides)tuft([.15,1.69,.12],[.15+.12*i,1.75,.12],.1,.06,'#ff569b',{...shiny,skin:'bow'})
  oval(.15,1.69,.13,.05,.05,.05,'#e0357c',{...shiny,skin:'bow'})
  lids()

  const n=axis(-.17,.73,.36,.44), heart={...shiny,skin:'heart',k:.03}
  joint('guitar',0,.801,.352)
  for(const v of [-.115,.115])t.coin(...n(-.02,v,0),.28,.28,.1,'#e8324f',heart)
  box(...n(-.11,0,0),.27,.27,.1,'#e8324f',heart,n.a+Math.PI/4)
  tuft(n(-.2,0,0),n(-.36,0,0),.2,.09,'#e8324f',heart)
  oval(...n(-.03,.12,.045),.17,.1,.04,'#ff8aa0',wash(.02),n.a+.5)
  box(...n(-.04,-.01,.05),.17,.1,.024,'#fff0dc',{...shiny,skin:'plate'},n.a)
  neck(n,.02,.76,{h:.06,c:'#f6e2c0',board:cola,bridge:-.12,w:.062})
  for(const v of sides)oval(...n(.82,.03*v,0),.15,.09,.055,'#e8324f',{...shiny,skin:'neck',k:.01},n.a+.35*v)
  pegs(n,.79,'#fff0dc',2,.068,.05,shiny)
  cherries(t,...n(-.12,.15,.058),1.1)
  t.pilot(n,-.13,-.12,'#51ffd7')

  arm(-1,[-.24,.79,.42],'#f0588f',felt,{r:.072,cuff:'#fff0dc',wide:1.4})
  strum(-.17,.755,.475,.13,pale,short,-.35)
  arm(1,[.37,.9,.33],'#f0588f',felt,{r:.072,cuff:'#fff0dc',wide:1.4})
  fret(n,.56,.13,pale,short)
}

function boweryDrums(t) {
  const {bone:joint,oval,soft,box,drum,coin,beam,tuft,rope,bell,hem,front,button,eye,lids,brow,leg,boot,stick}=t
  const coat='#f3dfd0', pale='#fff6ec', hive='#d9486e', wave='#f28aa0'
  for(const i of sides) {
    leg(i,.17,.48,'#ff8fba',{...weave,detail:'knit'},.092)
    boot(i,.2,.02,1.16,'#8a5670',cola,shiny,{shaft:.2})
  }
  catTail(t,[[0,.5,-.24,.055],[.2,.44,-.4,.055],[.46,.56,-.42,.052],[.52,.78,-.38,.045],[.42,.9,-.36,.022]],coat,hive)
  bell([[.34,.92,.68],[.44,.88,.64],[.62,.76,.55],[.8,.64,.46],[.96,.54,.37],[1.06,.34,.28]],'#4fd4bd',felt)
  hem(.35,.9,.66,'#fff0dc',felt)
  for(const y of [.88,.72])for(const i of sides)button(.09*i,y,.07,'#fff0dc')
  for(const i of sides)tuft([.02*i,1.05,.17],[.3*i,.93,.17],.14,.06,'#fff0dc',{...felt,skin:'collar'})
  tuft([0,1.05,-.12],[0,.92,-.24],.42,.06,'#fff0dc',{...felt,skin:'collar'})

  joint('head',0,1.093,0)
  cat(t,{coat,pale,ears:[.43,1.66,.05],w:.62,earIn:.24})
  for(const i of sides) {
    oval(.2*i,1.22,.18,.15,.1,.12,'#f59a9f',wash(.04))
    eye(.13*i,1.345,.16,.17,'#2f8f86','#8ff5dc',{lid:'#c88fb8',tilt:-.04,lash:cola,soft:.09})
    oval(.135*i,1.435,.2,.2,.1,.16,'#c88fb8',wash(.014))
    brow(.14*i,1.455,.13,.026,hive,.035)
    tuft([.2*i,1.35,.21],[.29*i,1.41,.15],.035,.03,cola,{...hair,skin:'lash'})
  }
  // Low on the nose, so that she can look over them at you.
  for(const i of sides) {
    const z=front(.115*i,1.27)+.03
    t.b(.115*i,1.258,z,.17,.08,.04,'#ff569b',false,.1*i,.34*i,'soft',{...shiny,skin:'rim',k:.004})
    t.b(.117*i,1.258,z+.013,.13,.05,.036,'#2a2038',false,.1*i,.34*i,'soft',{...shiny,skin:'lens',k:.004})
  }
  t.grin(0,1.14,.16,.04,{c:'#7a2f4c',r:.024})
  // A beehive, combed up and lacquered until it holds its own opinions. It is one
  // smooth egg with steep strands. Stacked rings look like something else.
  const nest={...hair,skin:'hive',k:.016}
  oval(0,1.555,-.05,.6,.34,.52,hive,nest)
  oval(.004,1.71,-.06,.53,.46,.47,hive,nest)
  oval(.012,1.84,-.066,.42,.36,.38,hive,nest)
  const egg=y=>[[1.46,.285],[1.56,.3],[1.68,.268],[1.8,.224],[1.9,.166],[1.98,.085]].reduce((o,[v,r],i,l)=>{
    if(i&&y>=l[i-1][0]&&y<=v)return l[i-1][1]+(r-l[i-1][1])*(y-l[i-1][0])/(v-l[i-1][0])
    return o
  },.1)
  for(let i=0;i<9;i++) {
    const a=i*2*Math.PI/9+.2, top=1.965-.02*(i%2)
    rope([0,.25,.5,.75,1].map(u=>{
      const y=1.5+(top-1.5)*u, w=a+.95*u*u, r=egg(y)-.012
      return [r*Math.sin(w)+.01*u,y,-.055+.87*r*Math.cos(w),.04-.018*u]
    }),i%3===1?wave:hive,nest)
  }
  for(const i of sides) {
    rope([[.27*i,1.5,.1,.05],[.33*i,1.36,.1,.042],[.31*i,1.24,.12,.03],[.35*i,1.17,.13,.012]],wave,nest)
    tuft([-.06,1.6,.24],[-.06+.2*i,1.68+.03*i,.23],.17,.07,mint,{...shiny,skin:'bow'})
    tuft([-.06,1.6,.24],[-.06+.12*i,1.47,.265],.09,.04,'#2fc6ac',{...shiny,skin:'bow'})
  }
  oval(-.06,1.6,.255,.075,.075,.06,'#2fc6ac',{...shiny,skin:'bow'})
  lids()

  joint('kit')
  // Standing up, two drums, no bass pedal. One of them is dressed for church.
  const shell={...shiny,skin:'tom',k:.006}
  drum(0,.5,.6,.62,.44,.58,'#ff7fae',shell)
  for(const x of [-.225,-.075,.075,.225])t.box(x,.5,.6,.075,.5,.62,'#fff0dc',{paint:true,skin:'tom',feather:.002})
  for(const y of [.29,.71])drum(0,y,.6,.655,.05,.615,'#d8dff0',{...metal,skin:'hoop'})
  drum(0,.735,.6,.58,.03,.54,'#fff6ec',{fuzz:0,rough:.6,skin:'head',k:.003})
  for(const i of sides) {
    tuft([0,.52,.88],[.24*i,.6,.88],.2,.09,'#e8324f',{...shiny,skin:'bow'})
    tuft([0,.5,.89],[.13*i,.34,.9],.11,.045,'#c9243f',{...shiny,skin:'bow'})
    beam([.2*i,.3,.76],[.26*i,.0,.82],.035,.035,'#d8dff0',{...metal,skin:null})
  }
  oval(0,.52,.915,.09,.09,.07,'#c9243f',{...shiny,skin:'bow'})
  beam([0,.3,.4],[0,0,.36],.035,.035,'#d8dff0',{...metal,skin:null})
  drum(-.56,.72,.46,.36,.17,.34,'#4fd4bd',{...shiny,skin:'snare'})
  for(const y of [.65,.8])drum(-.56,y,.46,.385,.035,.365,'#d8dff0',{...metal,skin:'hoop'})
  beam([-.56,.66,.46],[-.56,.02,.46],.036,.036,'#d8dff0',{...metal,skin:'post'})
  drum(-.56,.02,.46,.26,.04,.26,cocoa,{...metal,skin:'post'})
  for(const i of sides) {
    beam([.7*i,.02,.28],[.69*i,1.18,.3],.032,.032,'#d8dff0',{...metal,skin:'mast'+i})
    drum(.7*i,.025,.28,.25,.045,.25,cocoa,{...metal,skin:'mast'+i})
    t.b(.69*i,1.17,.32,.5,.036,.44,'#ffcf6e',false,-.11*i,0,'oval',{...metal,skin:'cymbal'+i})
    t.b(.69*i,1.19,.32,.15,.07,.14,'#ffe0a0',false,-.11*i,0,'oval',{...metal,skin:'cymbal'+i})
  }
  cherries(t,-.55,.73,.645,1.2)
  t.lamp(0,.52,.955,.052,.052,.03,'#ffb0d0',{skin:null})
  for(const i of sides)stick(i,'#4fd4bd',felt,pale,short,{r:.09,cuff:'#fff0dc',wide:1.3,s:.16,rod:'#ff569b',rods:shiny})
}

function boweryRhythm(t) {
  const {b,bone:joint,oval,soft,box,drum,coin,beam,tuft,rope,bell,hem,front,button,sew,lids,brow,leg,boot,arm,strum,fret,axis,neck,pegs,strap}=t
  const coat='#f2a868', pale='#fff1dc', slick='#5a3850', sheen='#96607d', jacket='#46365a'
  for(const i of sides) {
    leg(i,.12,.42,'#5f6fa8',weave,.076)
    drum(.13*i,.165,-.01,.16,.045,.17,'#a5b2dd',{...weave,skin:'turn'+i})
    boot(i,.14,.02,1.1,'#ff569b','#fff0dc',hide,{shaft:.15})
  }
  catTail(t,[[0,.42,-.16,.045],[.14,.34,-.3,.045],[.32,.42,-.36,.04],[.34,.6,-.34,.034],[.26,.68,-.3,.02]],coat,pale)
  bell([[.42,.42,.33],[.5,.45,.35],[.72,.46,.34],[.9,.5,.32],[.99,.48,.28],[1.04,.28,.22]],jacket,hide)
  hem(.43,.42,.33,edge,{...weave,detail:'knit'})
  soft(0,.78,.12,.2,.5,.12,'#fff0dc',{...felt,skin:'tee'})
  for(const y of [.62,.7,.78,.86])box(0,y,.16,.22,.034,.1,'#ff569b',{paint:true,skin:'tee',feather:.002})
  for(const i of sides) {
    tuft([.05*i,.98,.18],[.17*i,.7,.18],.12,.05,edge,{...hide,skin:'lapel'})
    // The collar is up. The collar is always up.
    tuft([.1*i,.98,.13],[.3*i,1.2,.06],.2,.05,edge,{...hide,skin:'collar'})
  }
  soft(0,1.06,-.17,.42,.24,.06,edge,{...hide,skin:'collar'})

  joint('head',0,1.093,0)
  cat(t,{coat,pale,ears:[.32,1.63,-.02],w:.54,earIn:.2})
  // Half a smile. The other half costs extra.
  t.grin(.012,1.142,.15,.034,{lean:.016,r:.021})
  for(const i of sides)oval(.2*i,1.4,.12,.1,.24,.24,slick,wash(.01))
  shades(t,.118,1.335,.19,.125,{rim:'#fff0dc',form:'soft',tilt:-.05})
  // The quiff goes up, forward and over, and does not discuss it.
  const wax={...hair,rough:.3,skin:'quiff',k:.02}
  oval(0,1.5,-.06,.5,.24,.44,slick,wax)
  rope([[0,1.44,-.2,.13],[0,1.53,-.1,.14],[.01,1.6,.04,.14],[.03,1.645,.17,.115],[.06,1.61,.27,.075],[.07,1.55,.27,.034]],u=>u>.42&&u<.6?sheen:slick,wax)
  for(const [x,u,v,c] of [[-.12,-.09,1.62,sheen],[.13,.17,1.61,slick],[-.17,-.17,1.55,slick]])tuft([x,1.48,.02],[u,v,.24],.13,.12,c,wax)
  for(const i of sides)tuft([.2*i,1.46,.1],[.25*i,1.28,.11],.1,.05,slick,wax)
  lids()

  const n=axis(-.17,.7,.36,.44), body={...shiny,skin:'body2',k:.03}
  joint('guitar',0,.801,.352)
  oval(...n(-.12,-.03,0),.34,.34,.1,'#3fcfb8',body,n.a)
  tuft(n(-.04,.09,0),n(.2,.19,0),.17,.085,'#3fcfb8',body)
  tuft(n(-.02,-.1,0),n(.17,-.18,0),.14,.085,'#3fcfb8',body)
  tuft(n(-.18,.06,0),n(-.36,.1,0),.22,.09,'#3fcfb8',body)
  oval(...n(-.05,-.05,.05),.28,.2,.03,'#fff0dc',{...shiny,skin:'plate',k:.02},n.a-.2)
  neck(n,.0,.72,{h:.06,c:'#f6e2c0',board:cola,bridge:-.2,w:.06})
  tuft(n(.7,.0,0),n(.93,.04,0),.13,.05,'#3fcfb8',{...shiny,skin:'neck'})
  pegs(n,.76,'#e8ecf8',2,.07,.05)
  for(const u of [-.1,.0])box(...n(u,.0,.062),.032,.12,.024,'#d8dff0',{...metal,skin:null},n.a)
  cherries(t,...n(-.23,-.05,.052),1.1)
  t.pilot(n,-.12,-.1,'#ff8fc0')

  arm(-1,[-.24,.76,.42],jacket,hide,{r:.078,cuff:edge,cuffs:hide,wide:1.1})
  strum(-.17,.725,.475,.135,pale,short,-.35)
  arm(1,[.36,.87,.33],jacket,hide,{r:.078,cuff:edge,cuffs:hide,wide:1.1})
  fret(n,.54,.135,pale,short)
}

// Town Hall: a living Advent calendar. Small numbered doors on every coat,
// and one of them hangs from its only hinge with a chocolate amp inside.
const berry='#d3364a', pine='#2f7d5b', fir='#25634a'
const digits={2:[[0,2,1,2],[1,2,1,1],[1,1,0,1],[0,1,0,0],[0,0,1,0]],4:[[0,2,0,1],[0,1,1,1],[1,2,1,0]],
  1:[[.5,2,.5,0]],7:[[0,2,1,2],[1,2,.4,0]],3:[[0,2,1,2],[1,2,1,0],[0,1,1,1],[0,0,1,0]]}
function door(t,x,y,w,h,c,trim,number='',ajar=false) {
  const {b,box,front,lean,beam,oval}=t, z=front(x,y), yaw=lean(x,y), k=Math.cos(yaw), n=Math.sin(yaw)
  box(x,y,z,w+.03,h+.03,.028,trim,{...felt,detail:'none',skin:'frame',k:.003},0,yaw)
  if(ajar) {
    box(x,y,z+.004,w,h,.03,'#5b3340',{fuzz:0,rough:.9,skin:'frame',k:.002},0,yaw)
    box(x,y-.012,z+.03,.6*w,.62*h,.045,'#7a4a34',{...shiny,skin:'chocolate',k:.004})
    for(const j of sides)t.coin(x,y-.012+.15*h*j,z+.056,.3*w,.26*h,.012,'#b57a50',{...shiny,skin:null})
    box(x-.5*w-.38*w,y-.012,z+.05,w,h,.022,c,{...felt,detail:'none',skin:'leaf',k:.003},-.1,-.85)
    return
  }
  box(x,y,z+.012,w,h,.034,c,{...felt,detail:'none',skin:'leaf',k:.003},0,yaw)
  oval(x+.34*w*k+.034*n,y-.05*h,z+.036-.34*w*n,.026,.026,.02,gold,{...metal,skin:null})
  const s=.24*h, wide=.17*h
  ;[...number].forEach((d,j)=>{
    const from=(j-(number.length-1)/2)*1.6*wide-.5*wide-.06*w
    for(const [u,v,p,q] of digits[d])beam([x+(from+u*wide)*k+.03*n,y+(v-1)*s,z+.033],[x+(from+p*wide)*k+.03*n,y+(q-1)*s,z+.033],.0115,.0115,ivory,{fuzz:0,rough:.5,skin:null})
  })
}
function townhallLead(t) {
  const {bone:joint,oval,soft,box,drum,coin,beam,tuft,rope,bell,hem,front,button,sew,eye,lids,brow,leg,boot,arm,strum,fret,axis,neck,pegs}=t
  const hare='#f0dfd0', light='#fff6ea', cuff={...fur,clump:.012}
  for(const i of sides) {
    leg(i,.12,.5,'#8a4a4a',weave,.07)
    boot(i,.15,.02,1.1,'#7a4a3a','#4a2f3c',hide,{shaft:.26})
    drum(.15*i,.27,0,.19,.06,.2,light,{...cuff,skin:'cuff'+i})
  }
  bell([[.36,.64,.5],[.46,.6,.47],[.66,.5,.39],[.86,.44,.32],[.99,.48,.29],[1.07,.28,.24]],pine,felt)
  hem(.38,.62,.48,light,cuff,0,.07)
  // Twenty-four on the chest. The rest of December on the skirts.
  door(t,.0,.86,.19,.2,berry,gold,'24')
  door(t,-.16,.56,.11,.12,gold,ivory,'7')
  door(t,.17,.6,.11,.13,berry,ivory,'',true)
  rope([[-.2,1.04,.12,.05],[0,1.0,.19,.055],[.2,1.04,.12,.05],[.21,1.06,-.08,.05],[0,1.06,-.17,.05],[-.21,1.06,-.08,.05],[-.2,1.04,.12,.05]],u=>Math.floor(u*12)%2?ivory:berry,{...felt,skin:'scarf'})
  rope([[-.17,1.02,.17,.05],[-.24,.88,.2,.055],[-.25,.72,.24,.058],[-.27,.64,.26,.05]],u=>Math.floor(u*6)%2?ivory:berry,{...felt,skin:'scarf'},.6)

  joint('head',0,1.093,0)
  oval(0,1.37,-.01,.45,.46,.42,hare,short)
  oval(0,1.23,.06,.38,.26,.34,hare,{...short,k:.04})
  for(const i of sides) {
    oval(.065*i,1.2,.2,.15,.12,.13,light,{...short,k:.018})
    tuft([.16*i,1.24,.05],[.27*i,1.16,.03],.13,.09,light,{...short,k:.02})
    oval(.165*i,1.25,.15,.12,.09,.12,'#f08f7c',wash(.035))
    eye(.105*i,1.345,.145,.17,'#6b3f2a','#d99a54',{lid:'#dcc0ae',lash:'#5a3340',tilt:-.06,soft:.1})
    brow(.115*i,1.465+(i>0?.014:0),.12,.028,'#b48f7c',.035)
    // Lop ears, worn as ear flaps.
    rope([[.17*i,1.5,-.02,.05],[.3*i,1.48,-.01,.07],[.37*i,1.34,.02,.078],[.37*i,1.18,.05,.066],[.345*i,1.07,.07,.03]],hare,{...short,skin:'ear',k:.02},.62)
    rope([[.335*i,1.4,.05,.03],[.375*i,1.3,.065,.036],[.37*i,1.18,.085,.026]],'#ef9d95',{...short,skin:'ear',k:.004},.6)
  }
  oval(0,1.258,.262,.06,.042,.04,'#e0607a',{...shiny,skin:null})
  rope([[0,1.235,.26,.009],[0,1.2,.27,.009]],'#8a5560',{cut:true,k:.004})
  // One long held note.
  oval(0,1.155,.215,.085,.09,.14,'#6d2440',{cut:true,k:.01})
  oval(0,1.13,.195,.07,.04,.07,'#ef5f7d',{...shiny,skin:'tongue'})
  soft(0,1.185,.262,.046,.042,.025,ivory,{...bone,skin:'tooth'})
  // The tall hat, and a pompom with ambitions.
  const knit={...felt,skin:'hat',k:.03}
  bell([[1.5,.5,.47,-.02],[1.6,.47,.44,-.03],[1.72,.37,.35,-.04],[1.83,.26,.25,-.05],[1.9,.17,.17,-.05]],berry,knit)
  for(const y of [1.63,1.77])drum(0,y,-.04,.9,.05,.9,ivory,{paint:true,skin:'hat',feather:.003})
  drum(0,1.7,-.04,.9,.03,.9,pine,{paint:true,skin:'hat',feather:.003})
  drum(0,1.5,-.015,.55,.11,.52,ivory,{...felt,skin:'brim',k:.02})
  drum(0,1.52,-.015,.565,.045,.535,ivory,{...felt,skin:'brim',k:.02})
  oval(.03,1.955,-.05,.23,.21,.23,ivory,{...wool,skin:'bobble'})
  tuft([-.12,1.5,.24],[-.27,1.58,.2],.09,.04,'#57cb91',{...felt,skin:'holly',k:.004})
  tuft([-.12,1.5,.25],[.0,1.57,.24],.09,.04,'#3fa877',{...felt,skin:'holly',k:.004})
  for(const [x,y] of [[-.14,1.49],[-.095,1.505]])oval(x,y,.28,.05,.05,.05,'#ef334b',{...shiny,skin:null})
  lids()

  // A glass bauble, tuned to G.
  const n=axis(-.17,.73,.37,.44), glass={...shiny,skin:'glass',k:.02}
  joint('guitar',0,.801,.352)
  oval(...n(-.12,0,-.005),.47,.47,.16,'#e0a53a',glass)
  t.coin(...n(-.12,0,0),.7,.12,.5,berry,{paint:true,skin:'glass',feather:.003})
  t.box(...n(-.12,0,0),.05,.6,.5,ivory,{paint:true,skin:'glass',feather:.003},n.a)
  t.box(...n(-.24,0,0),.03,.6,.5,ivory,{paint:true,skin:'glass',feather:.003},n.a)
  beam(n(.08,0,0),n(.16,0,0),.13,.11,'#e8ecf8',{...metal,skin:'cap'})
  neck(n,.06,.76,{h:.06,c:'#8a4a34',board:'#5a2f38',bridge:-.18,w:.074})
  rope([[...n(.8,-.05),.022],[...n(.88,-.03),.024],[...n(.9,.05),.022],[...n(.82,.07),.02],[...n(.76,.03),.02]],'#e0a53a',{...metal,skin:'neck'})
  pegs(n,.72,ivory,1,.07)
  t.coin(...n(-.04,0,.078),.1,.1,.02,'#5a2f38',{...shiny,skin:null})
  t.pilot(n,-.14,-.15,'#ffd98a')

  arm(-1,[-.24,.79,.43],pine,felt,{r:.072,cuff:light,cuffs:cuff,wide:1.3})
  strum(-.18,.755,.49,.13,berry,felt,-.35)
  arm(1,[.37,.9,.34],pine,felt,{r:.072,cuff:light,cuffs:cuff,wide:1.3})
  fret(n,.56,.13,berry,felt)
}

function townhallDrums(t) {
  const {b,bone:joint,oval,soft,box,drum,coin,beam,tuft,rope,bell,hem,front,button,eye,lids,brow,leg,boot,stick}=t
  const crust='#c07a3e', baked='#9a5a2e', sugar='#fff5dc', bun={fuzz:.12,rough:.8,k:.03}
  const icing={fuzz:0,rough:.35,skin:'icing',k:.006}
  // Piped along the surface with a steady paw.
  const pipe=(points,r=.014,c=sugar)=>rope(points.map(([x,y])=>[x,y,front(x,y)+.35*r,r]),c,icing)
  for(const i of sides) {
    rope([[.2*i,.46,0,.13],[.25*i,.25,.02,.12],[.27*i,.12,.06,.115]],crust,bun)
    oval(.27*i,.09,.13,.2,.16,.2,crust,bun)
  }
  bell([[.3,.62,.42],[.42,.76,.48],[.6,.82,.5],[.78,.74,.46],[.95,.58,.38],[1.05,.38,.3]],crust,bun)
  for(const [y,w,k] of [[.93,.22,.02],[.45,.33,-.02]])pipe([-1,-.66,-.33,0,.33,.66,1].map((u,j)=>[u*w,y+(j%2?.022:-.014)+k*u*u]))
  door(t,-.24,.74,.15,.16,berry,sugar,'3')
  for(const [y,c] of [[.82,pine],[.7,berry]])button(.02,y,.085,c)
  // A real bow tie. It is a concert.
  for(const i of sides)tuft([0,1.03,.19],[.21*i,1.05,.21],.17,.07,berry,{...felt,skin:'bow'})
  oval(0,1.03,.21,.075,.08,.07,fir,{...felt,skin:'bow'})

  joint('head',0,1.093,0)
  soft(0,1.38,-.01,.68,.52,.4,crust,bun)
  oval(0,1.24,.04,.66,.28,.36,crust,{...bun,k:.05})
  oval(0,1.25,.16,.3,.21,.18,'#dba064',{...bun,k:.024})
  oval(0,1.31,.255,.12,.08,.08,'#5a3032',{...shiny,skin:'nose'})
  t.grin(0,1.185,.17,.045,{c:'#6b2f2c',r:.022})
  pipe([[-.115,1.232],[-.1,1.205],[-.06,1.168],[0,1.155],[.06,1.168],[.1,1.205],[.115,1.232]],.009)
  for(const i of sides) {
    oval(.27*i,1.62,-.03,.23,.23,.15,crust,{...bun,skin:'ear',k:.02})
    oval(.27*i,1.62,.045,.13,.13,.05,'#f3a78f',{...bun,skin:'ear',k:.01})
    rope([[.17*i,1.62,.05,.013],[.21*i,1.71,.045,.013],[.29*i,1.73,.045,.013],[.365*i,1.68,.045,.013],[.38*i,1.59,.04,.013]],sugar,icing)
    eye(.165*i,1.405,.15,.17,'#5a3032','#c97f48',{lid:baked,lash:'#5a3032'})
    pipe([[.1*i,1.525+(i>0?.02:0)],[.17*i,1.55+(i>0?.02:0)],[.24*i,1.52+(i>0?.012:0)]],.015)
    oval(.25*i,1.28,.17,.14,.1,.12,'#ef7f6f',wash(.03))
    pipe([[.3*i,1.44],[.325*i,1.36],[.315*i,1.27],[.27*i,1.18]],.012)
  }
  // A dollop of royal icing, and the cherry nobody was allowed to touch.
  const cream={fuzz:0,rough:.4,skin:'cream',k:.026}
  oval(0,1.63,0,.44,.17,.36,sugar,cream)
  for(const [x,y,z] of [[-.17,1.575,.12],[-.06,1.54,.17],[.07,1.565,.17],[.17,1.545,.12]])oval(x,y,z,.11,.14,.09,sugar,cream)
  rope([[0,1.68,0,.13],[.01,1.76,0,.1],[.0,1.83,-.01,.062],[.035,1.88,0,.02]],sugar,cream)
  oval(-.06,1.80,.07,.1,.1,.1,'#ef334b',{...shiny,skin:'cherry'})
  beam([-.06,1.84,.07],[-.1,1.93,.05],.014,.014,fir,{skin:null})
  tuft([-.092,1.915,.052],[-.2,1.945,.075],.062,.024,pine,{...shiny,skin:'leaf'})
  lids()

  joint('kit')
  // Danish butter tins. For once there is nobody's sewing in them.
  const tin={...shiny,rough:.3,k:.006}
  coin(0,.42,.6,.8,.8,.36,berry,{...tin,skin:'tin'})
  for(const z of [.43,.77])coin(0,.42,z,.84,.84,.05,gold,{...metal,skin:'rim'})
  coin(0,.42,.785,.7,.7,.03,'#2c6d8c',{...tin,skin:'lid'})
  for(let k=0;k<6;k++) {
    const a=k*Math.PI/3+.26
    beam([0,.42,.805],[.24*Math.cos(a),.42+.24*Math.sin(a),.805],.04,.022,ivory,{...tin,skin:'flake'})
    for(const j of sides)beam([.15*Math.cos(a),.42+.15*Math.sin(a),.805],[.15*Math.cos(a)+.085*Math.cos(a+.8*j),.42+.15*Math.sin(a)+.085*Math.sin(a+.8*j),.805],.03,.022,ivory,{...tin,skin:'flake'})
  }
  for(const i of sides) {
    drum(.53*i,.66,.42,.36,.25,.34,i<0?pine:'#2c6d8c',{...tin,skin:'tin'+i})
    for(const y of [.55,.785])drum(.53*i,y,.42,.39,.04,.37,gold,{...metal,skin:'band'+i})
    drum(.53*i,.8,.42,.34,.02,.32,'#ffe9b8',{...tin,skin:'top'+i})
    for(const x of [-.09,.09])oval(.53*i+x,.665,.585,.05,.05,.03,ivory,{...tin,skin:null})
    beam([.53*i,.54,.42],[.6*i,.02,.44],.04,.04,'#8a4a34',{...wood,skin:'post'+i})
    // Candy cane stands and iced biscuits, one with a bite out.
    rope([[.76*i,.02,.26,.024],[.75*i,.4,.27,.024],[.73*i,.8,.28,.024],[.69*i,1.15,.3,.024]],u=>Math.floor(u*12)%2?ivory:berry,{...tin,skin:'cane'+i})
    const p={...bun,skin:'biscuit'+i,k:.008}
    b(.69*i,1.165,.32,.5,.05,.46,'#d99a55',false,-.11*i,0,'oval',p)
    b(.69*i,1.19,.32,.38,.035,.34,i<0?'#ff9fb4':'#fff5dc',false,-.11*i,0,'oval',{...icing,skin:'glaze'+i})
    if(i>0)for(const [x,z] of [[.92,.42],[.94,.33]])oval(x,1.15,z,.13,.2,.12,baked,{...p,cut:true})
    for(const [x,z,c] of [[-.08,.05,berry],[.07,.09,pine],[.0,-.07,gold],[.09,-.04,berry]])
      oval(.69*i+x,1.208-.11*i*x,.32+z,.035,.02,.035,c,{skin:null})
  }
  t.lamp(0,.42,.822,.07,.07,.03,'#ffd98a',{skin:null})
  for(const i of sides)stick(i,crust,bun,crust,bun,{r:.1,cuff:sugar,cuffs:icing,wide:1.05,s:.18,rod:'#7a4a34',rods:wood})
}

function townhallRhythm(t) {
  const {bone:joint,oval,soft,box,drum,coin,beam,tuft,rope,bell,hem,front,button,eye,lids,brow,leg,boot,arm,strum,fret,axis,neck}=t
  const mouse='#a88d9c', pale='#e9d3cf'
  for(const i of sides) {
    leg(i,.115,.4,ivory,weave,.072)
    boot(i,.13,.02,1.05,plum,'#241c30',shiny,{shaft:.25})
    drum(.13*i,.255,-.02,.17,.035,.18,gold,{...metal,skin:'trim'+i})
  }
  rope([[.0,.42,-.16,.026],[.2,.3,-.28,.024],[.4,.36,-.34,.021],[.44,.54,-.32,.018],[.36,.64,-.3,.012]],'#e79aa0',{...flesh,skin:'tail'})
  bell([[.36,.52,.4],[.46,.45,.35],[.6,.38,.3],[.8,.46,.31],[.95,.52,.3],[1.03,.3,.24]],berry,felt)
  hem(.37,.51,.39,gold,{...metal,rough:.4},0,.035)
  drum(0,.62,0,.41,.055,.32,ivory,{...hide,skin:'belt'})
  box(0,.62,front(0,.62)+.01,.09,.08,.03,gold,{...metal,skin:null})
  for(const y of [.74,.83,.92]) {
    const z=front(0,y)
    beam([-.12,y+.01,front(.12,y)+.004],[.12,y+.01,front(.12,y)+.004],.024,.024,gold,{...metal,skin:'frog'})
    beam([-.05,y+.01,z+.004],[.05,y+.01,z+.004],.024,.024,gold,{...metal,skin:'frog'})
    for(const i of sides)oval(.13*i,y+.01,front(.13,y)+.006,.045,.045,.035,gold,{...metal,skin:'frog'})
  }
  for(const i of sides) {
    oval(.28*i,1.0,0,.2,.075,.2,gold,{...metal,skin:'epaulette'})
    for(const a of [-.8,0,.8])beam([(.28+.08*Math.cos(a))*i,.99,.08*Math.sin(a)],[(.28+.105*Math.cos(a))*i,.92,.11*Math.sin(a)],.034,.034,gold,{...metal,skin:'epaulette'})
  }
  door(t,-.15,.5,.1,.1,pine,gold,'1')

  joint('head',0,1.093,0)
  oval(0,1.3,-.01,.5,.42,.44,mouse,short)
  oval(0,1.2,.05,.46,.26,.36,mouse,{...short,k:.04})
  tuft([0,1.24,.12],[0,1.215,.36],.17,.2,pale,{...short,k:.03})
  oval(0,1.245,.345,.07,.06,.055,'#e65b78',{...shiny,skin:'nose'})
  // The jaw is hinged. It cracks walnuts, mostly for the crunch.
  soft(0,1.1,.13,.2,.1,.17,'#f3b98f',{...flesh,skin:'jaw'})
  box(0,1.155,.17,.17,.026,.12,ivory,{...bone,skin:'jaw',k:.002})
  for(const x of [-.03,.03])beam([x,1.145,.232],[x,1.168,.232],.006,.006,'#8a5a5c',{skin:null})
  for(const i of sides) {
    beam([.1*i,1.05,.19],[.1*i,1.16,.2],.009,.009,'#8a4a34',{skin:null})
    tuft([.03*i,1.185,.29],[.2*i,1.2+(i>0?.02:0),.25],.075,.05,ivory,{...hair,skin:'moustache'})
    eye(.12*i,1.32,.155,.175,'#3a2a55','#9a7fd0',{lid:'#8a6f82',lash:'#4a3048',soft:.08})
    brow(.125*i,1.44+(i<0?.014:0),.13,.034,ivory,.035)
    coin(.17*i,1.22,front(.17*i,1.22),.09,.09,.2,'#ef6a72',wash(.012),.6*i)
    // Dinner-plate ears.
    coin(.33*i,1.46,-.03,.32,.32,.07,mouse,{...short,skin:'ear',k:.02},.25*i)
    coin(.335*i,1.46,.012,.22,.22,.03,'#f0a3a0',{...short,skin:'ear',k:.012},.25*i)
  }
  // A drum major's shako with the plume over one eye.
  drum(0,1.555,-.01,.36,.16,.36,berry,{...felt,skin:'shako',k:.01},.05)
  drum(.004,1.645,-.01,.4,.04,.4,plum,{...hide,skin:'top'},.05)
  drum(-.004,1.485,.0,.385,.045,.385,gold,{...metal,skin:'trim'},.05)
  soft(0,1.47,.19,.27,.03,.14,plum,{...shiny,skin:'visor'})
  tuft([-.0,1.55,.18],[-.09,1.61,.2],.05,.02,gold,{...metal,skin:'badge'})
  tuft([-.0,1.55,.18],[.09,1.61,.2],.05,.02,gold,{...metal,skin:'badge'})
  oval(0,1.555,.185,.06,.075,.03,gold,{...metal,skin:'badge'})
  tuft([.13,1.6,.05],[.22,1.72,.06],.12,.1,ivory,{...wool,skin:'plume',clump:.01})
  tuft([.12,1.62,.03],[.05,1.73,.03],.11,.09,ivory,{...wool,skin:'plume',clump:.01})
  lids()

  // A candy cane, strung like a bass. Lick responsibly.
  const n=axis(-.24,.64,.37,.44), stripe={...shiny,skin:'cane',k:.01}
  joint('guitar',0,.801,.352)
  const twist=u=>Math.floor(u*17)%3===0?berry:Math.floor(u*17)%3===1?ivory:'#ffe9e4'
  rope([[...n(-.2,0),.058],[...n(.1,0),.056],[...n(.45,0),.05],[...n(.8,0),.048],[...n(1.0,.02),.048],[...n(1.1,.1),.047],[...n(1.07,.2),.045],[...n(.96,.23),.042],[...n(.9,.18),.036]],twist,stripe)
  coin(...n(-.13,0,-.01),.38,.38,.09,'#fff5dc',{...shiny,skin:'mint',k:.02})
  for(let k=0;k<5;k++) {
    const a=k*2*Math.PI/5+.3
    const c=Math.cos(a), s=Math.sin(a)
    tuft(n(-.13+.02*c,.02*s,.02),n(-.13+.21*c,.21*s,.02),.13,.09,berry,{...shiny,skin:'mint',k:.004})
  }
  for(const j of [-1,0,1])beam(n(-.24,.016*j,.066),n(.92,.016*j,.062),.007,.007,'#8a5a5c',{skin:null})
  for(let k=0;k<4;k++)beam(n(.2+.13*k,-.035,.052),n(.2+.13*k,.035,.052),.012,.012,gold,{...metal,skin:null})
  t.pilot(n,-.16,-.13,'#ffd98a')

  arm(-1,[-.31,.72,.42],berry,felt,{r:.066,elbow:[-.47,.8,.12],cuff:gold,cuffs:metal,wide:1.15})
  strum(-.24,.675,.48,.13,ivory,felt,-.3)
  arm(1,[.36,.86,.33],berry,felt,{r:.066,cuff:gold,cuffs:metal,wide:1.15})
  fret(n,.66,.13,ivory,felt)
}

// Le Poisson Rouge: polka-dot mathematics. Papier-mache heads, pyjamas, and
// floor tape on every foot because they do lose count at seven.
const inkly='#2a2138', dotty={...weave,detail:'none'}
function tape(t,x,z) {t.box(x,.012,z,.2,.02,.06,'#ffe14d',{...paper,skin:null},0,.5)}
function lprLead(t) {
  const {bone:joint,oval,soft,box,drum,coin,beam,tuft,rope,bell,hem,front,button,eye,lids,brow,leg,boot,arm,strum,fret,axis,neck,pegs}=t
  for(const i of sides) {
    rope([[.1*i,.58,0,.1],[.135*i,.36,.02,.088],[.15*i,.17,0,.1]],ivory,{...dotty,skin:'leg'})
    boot(i,.16,.03,1.1,red,'#7d2136',felt,{shaft:.12})
  }
  for(const [x,y,a] of [[-.13,.4,-.3],[.14,.3,.4]])t.patch(a,y,.08,inkly,[x,0])
  tape(t,.17,.2)
  bell([[.48,.5,.36],[.6,.46,.34],[.8,.42,.3],[.97,.48,.28],[1.06,.28,.22]],ivory,dotty)
  for(const [a,y] of [[-.62,.6],[.05,.63],[.75,.62],[.62,.86],[3.0,.62],[2.35,.8],[-2.5,.76],[-3.0,.94]])t.patch(a,y,.088,inkly)
  hem(.49,.49,.35,red,felt,0,.04)
  for(const i of sides)tuft([.01*i,1.03,.13],[.2*i,.96,.14],.12,.05,red,{...felt,skin:'collar'})
  oval(0,1.05,-.02,.4,.1,.34,red,{...felt,skin:'collar'})

  joint('head',0,1.093,0)
  // Newspaper, flour, water and conviction.
  bell([[1.1,.46,.42],[1.18,.54,.49],[1.3,.52,.47],[1.45,.42,.38],[1.62,.3,.27],[1.8,.17,.16],[1.94,.08,.08]],ivory,{...paper,k:.03})
  hem(1.11,.47,.43,red,paper,0,.045)
  for(const [a,y,w] of [[-.75,1.6,.088],[.25,1.64,.088],[-.3,1.8,.07],[.95,1.78,.066],[1.45,1.5,.088],[-1.25,1.36,.088],[1.35,1.25,.088],[2.7,1.6,.088],[-2.6,1.46,.088],[3.0,1.27,.088],[-2.2,1.74,.07]])t.patch(a,y,w,inkly,[0,0],paper)
  oval(.0,1.985,0,.13,.13,.13,red,{...wool,skin:'pom',clump:.01})
  // Crepe streamers, left over from the last encore.
  for(const [x,y,z,c] of [[.17,1.83,.07,red],[-.15,1.86,.06,'#ff7a6b'],[.05,1.82,-.17,red]])tuft([0,1.95,0],[x,y,z],.06,.022,c,{...paper,skin:'crepe'})
  for(const i of sides) {
    eye(.115*i,1.375,.165,.19,'#35507e','#7fb2e6',{lid:'#e8d9b8',lash:inkly,white:'#fffaf0',out:.004})
    oval(.17*i,1.26,.17,.12,.09,.14,'#f58c7a',wash(.03))
    brow(.12*i,1.5+(i>0?.022:0),.13,.036,inkly,.022,paper,.008)
  }
  // The nose arrives a bar before the rest of him.
  rope([[0,1.35,.17,.05],[.0,1.33,.3,.046],[.01,1.325,.43,.038],[.015,1.35,.55,.026]],red,{...paper,skin:'nose',k:.012})
  oval(.018,1.358,.565,.07,.07,.07,'#ff7a6b',{...paper,skin:'nose'})
  rope([-1,-.5,0,.5,1].map(u=>{const x=.105*u, y=1.185+.034*u*u+.008*u; return [x,y,front(x,y)+.002,.0095]}),inkly,{...paper,skin:'mouth',k:.004})
  lids()

  // Two necks: one in seven, one in five. They agree every thirty-five beats.
  const n=axis(-.17,.7,.36,.4), slab={...shiny,skin:'slab',k:.03}
  joint('guitar',0,.801,.352)
  soft(...n(-.1,.04,0),.36,.42,.1,red,slab,n.a)
  tuft(n(.02,.2,0),n(.19,.27,0),.13,.09,red,slab)
  tuft(n(.02,-.13,0),n(.17,-.2,0),.12,.09,red,slab)
  for(const [u,v,r] of [[-.2,.16,.08],[-.22,-.06,.088],[-.05,.21,.06]])coin(...n(u,v,.05),r,r,.012,ivory,{...shiny,skin:null})
  for(const v of [-.055,.125]) {
    const g=Object.assign((u,w,z)=>n(u,w+v,z),{a:n.a})
    neck(g,.04,v>0?.74:.8,{h:.055,c:ivory,board:inkly,frets:v>0?3:4,bridge:-.16,w:.06})
    soft(...g(v>0?.8:.86,0,0),.14,.09,.05,v>0?inkly:red,{...shiny,skin:'neck'},n.a)
    pegs(g,v>0?.78:.84,ivory,1,.058,.05,shiny)
  }
  t.pilot(n,-.1,-.13,'#fff0b0')

  arm(-1,[-.24,.77,.42],ivory,{...dotty,skin:'sleeve'},{r:.078,cuff:red,wide:1.2})
  t.patch(-.7,.93,.08,inkly,[-.35,.03])
  t.patch(-2.4,.92,.08,inkly,[-.35,.03])
  strum(-.18,.735,.48,.13,'#f7d9b8',paper,-.35)
  arm(1,[.38,.83,.33],ivory,{...dotty,skin:'sleeve'},{r:.078,cuff:red,wide:1.2})
  t.patch(.5,.94,.08,inkly,[.35,.03])
  t.patch(2.5,.93,.08,inkly,[.36,.03])
  fret(Object.assign((u,w,z)=>n(u,w-.055,z),{a:n.a}),.58,.13,'#f7d9b8',paper)
}

function lprDrums(t) {
  const {b,bone:joint,oval,soft,box,drum,coin,beam,tuft,rope,bell,hem,front,button,eye,lids,brow,leg,boot,stick}=t
  for(const i of sides) {
    rope([[.17*i,.46,0,.13],[.21*i,.3,.02,.115],[.22*i,.17,0,.12]],red,{...dotty,skin:'leg'})
    boot(i,.23,.03,1.2,ivory,inkly,felt,{shaft:.12})
  }
  tape(t,-.24,.22)
  bell([[.34,.7,.5],[.48,.78,.55],[.66,.78,.54],[.84,.68,.46],[.98,.54,.36],[1.06,.34,.28]],red,dotty)
  for(const [a,y] of [[-.55,.86],[.0,.8],[.6,.88],[1.35,.62],[-1.4,.66],[2.6,.82],[-2.55,.74],[3.1,.55],[2.1,.56]])t.patch(a,y,.0895,ivory)
  hem(.35,.7,.5,ivory,felt)
  oval(0,1.05,-.02,.5,.11,.4,ivory,{...felt,skin:'collar'})
  for(const i of sides)tuft([.01*i,1.04,.17],[.26*i,.95,.17],.14,.05,ivory,{...felt,skin:'collar'})

  joint('head',0,1.093,0)
  // A cube. The dots were measured twice and still do not meet at the corners.
  box(0,1.41,0,.6,.58,.54,ivory,{...paper,k:.012})
  soft(0,1.41,0,.62,.6,.56,ivory,{...paper,k:.03})
  box(0,1.41,-.02,.64,.61,.06,red,{paint:true,feather:.003})
  box(0,1.655,0,.8,.1,.8,red,{paint:true,feather:.003})
  const pip={...paper,skin:null}
  for(const [x,y,w] of [[-.235,1.555,.088],[.02,1.565,.07],[.235,1.54,.088],[-.24,1.215,.088],[.235,1.2,.08]])coin(x,y,.281,w,w,.014,inkly,pip)
  for(const i of sides) for(const [z,y] of [[.15,1.5],[.14,1.24],[-.16,1.38+.05*i]])beam([.303*i,y,z],[.317*i,y,z],.0895,.0895,inkly,pip)
  for(const [x,y] of [[-.18,1.52],[.03,1.38],[.19,1.21]])coin(x,y,-.281,.0895,.0895,.014,inkly,pip)
  for(const i of sides) {
    eye(.135*i,1.4,.17,.19,'#2a2138','#8d7fc0',{lid:'#e8d9b8',lash:inkly,white:'#fffaf0',tilt:i*.03,out:.006})
    brow(.14*i,1.52+(i<0?.012:0),.15,.036,red,.016,paper)
  }
  box(.0,1.3,.29,.1,.1,.1,red,{...paper,skin:'nose',k:.004},.785)
  rope([[-.12,1.215,.27,.013],[-.05,1.19,.275,.014],[.05,1.19,.275,.014],[.12,1.225,.27,.013]],inkly,{cut:true,k:.004})
  box(.03,1.19,.275,.05,.04,.02,'#fffaf0',{...bone,skin:null},.04)
  // A small spinning top on the lid, in case of a tie.
  t.b(.07,1.76,.02,.11,.17,.17,red,false,-half,0,'cone',{...paper,skin:'top'})
  drum(.07,1.825,.02,.18,.03,.18,inkly,{...paper,skin:'top'})
  beam([.07,1.83,.02],[.075,1.9,.02],.03,.03,ivory,{...paper,skin:'top'})
  lids()

  joint('kit')
  // Drawn from the solids at the back of the geometry book.
  box(0,.39,.6,.72,.7,.38,inkly,{...shiny,skin:'cube',k:.01})
  box(0,.39,.79,.64,.62,.03,ivory,{...paper,skin:'face',k:.004})
  for(const [x,y,w,c] of [[-.2,.56,.15,red],[.06,.57,.12,inkly],[.22,.4,.16,red],[-.03,.36,.18,inkly],[-.24,.28,.13,inkly],[.12,.17,.14,red],[-.1,.15,.0895,red]])
    coin(x,y,.807,w,w,.012,c,{...paper,skin:null})
  for(const i of sides) {
    if(i<0) {
      drum(-.54,.66,.42,.34,.26,.32,ivory,{...shiny,skin:'tomL',k:.006})
      for(const [a,y] of [[-.5,.69],[.25,.64]])t.patch(a,y,.08,red,[-.54,.42],shiny)
      for(const y of [.535,.79])drum(-.54,y,.42,.37,.035,.35,inkly,{...shiny,skin:'ringL'})
    } else {
      // Six sides, by popular vote.
      for(const a of [0,Math.PI/3,2*Math.PI/3])box(.54,.66,.42,.33,.26,.19,red,{...shiny,skin:'tomR',k:.002},0,a)
      for(const a of [0,Math.PI/3,2*Math.PI/3])box(.54,.795,.42,.35,.03,.205,inkly,{...shiny,skin:'ringR',k:.002},0,a)
      for(const [a,y] of [[.0,.65],[1.047,.69]])t.patch(a,y,.08,ivory,[.54,.42],shiny)
    }
    beam([.54*i,.55,.42],[.58*i,.02,.44],.04,.04,inkly,{...metal,skin:'post'+i})
    beam([.72*i,.02,.26],[.69*i,1.16,.31],.034,.034,inkly,{...metal,skin:'mast'+i})
    drum(.72*i,.02,.26,.2,.04,.2,red,{...metal,skin:'mast'+i})
    if(i<0)b(-.69,1.17,.32,.42,.04,.4,'#ffcf6e',false,.11,.6,'box',{...metal,skin:'cymbalL',k:.004})
    else b(.69,1.17,.32,.5,.045,.45,'#ffcf6e',false,-.11,0,'oval',{...metal,skin:'cymbalR'})
    b(.69*i,1.195,.32,.13,.06,.13,red,false,-.11*i,0,'oval',{...shiny,skin:'bell'+i})
  }
  // One of the dots is a light. Nobody has worked out which.
  t.lamp(.245,.625,.81,.075,.075,.03,'#ff6b5a',{skin:null})
  for(const i of sides) {
    stick(i,red,{...dotty,skin:'sleeve'},'#f7d9b8',paper,{r:.092,cuff:ivory,wide:1.2,s:.16,rod:ivory,rods:paper})
    t.patch(.5*i,.94,.08,ivory,[.36*i,.03])
    t.patch(2.5*i,.92,.08,ivory,[.36*i,.03])
  }
}

function lprRhythm(t) {
  const {b,bone:joint,oval,soft,box,drum,coin,beam,tuft,rope,bell,hem,front,button,eye,lids,brow,leg,boot,arm,strum,fret,axis,neck,pegs}=t
  const fish='#ef4a4f', deep='#c42f45', belly='#ffd9b0', fin='#ff8a5e', wet={fuzz:0,rough:.35,k:.03}
  for(const i of sides) {
    rope([[.1*i,.42,0,.09],[.12*i,.28,.02,.082],[.13*i,.15,0,.09]],'#4a3d68',{...dotty,skin:'leg'})
    boot(i,.14,.03,1.05,ivory,red,felt,{shaft:.1})
  }
  tape(t,.16,.21)
  bell([[.33,.48,.38],[.45,.48,.38],[.65,.42,.32],[.85,.42,.3],[.98,.4,.27],[1.03,.3,.24]],'#4a3d68',dotty)
  for(const [a,y] of [[-.6,.45],[.15,.5],[.95,.47],[-.2,.68],[.65,.72],[2.5,.5],[-2.6,.48],[3.1,.68]])t.patch(a,y,.088,ivory)
  hem(.34,.48,.38,red,felt)
  // The ruff, pleated and dotted. It cost more than the van.
  for(let k=0;k<16;k++) {
    const a=k*Math.PI/8, c=Math.cos(a), s=Math.sin(a), y=1.0+(k%2?.022:-.022)
    tuft([.08*c,y,.06*s],[.37*c,y-.02,.31*s],.055,.16,k%4<2?ivory:'#ffe9c4',{...felt,skin:'ruff',k:.016})
  }

  joint('head',0,1.093,0)
  rope([[0,1.0,-.02,.13],[0,1.16,-.02,.15]],fish,wet)
  oval(0,1.33,-.02,.52,.48,.56,fish,wet)
  oval(0,1.22,.06,.46,.26,.42,belly,{...wet,k:.03})
  oval(0,1.46,-.02,.4,.26,.46,fish,{...wet,k:.03})
  // Mid-gulp, in five.
  t.b(0,1.225,.27,.1,.17,.13,'#ff8f80',false,0,-half,'tube',{...wet,skin:'lips',k:.012})
  rope(Array.from({length:9},(_,k)=>{const a=k*Math.PI/4; return [.078*Math.cos(a),1.225+.052*Math.sin(a),.315,.027]}),'#ff8f80',{...wet,skin:'lips',k:.012})
  oval(0,1.225,.35,.095,.055,.16,'#6d1f3c',{cut:true,skin:'lips',k:.006})
  for(const i of sides) {
    // Eyes on little turrets, as far apart as opinions.
    oval(.165*i,1.4,.14,.2,.21,.17,fish,{...wet,k:.024})
    eye(.17*i,1.405,.17,.18,'#c98a1c','#ffe27a',{lid:deep,lash:inkly,out:.006})
    brow(.175*i,1.525+(i>0?.014:0),.14,.035,deep,.022,wet)
    oval(.2*i,1.27,.17,.12,.08,.12,'#ff9a72',wash(.03))
    rope([[.19*i,1.2,.12,.01],[.215*i,1.28,.06,.011],[.2*i,1.36,.02,.01]],deep,{cut:true,k:.004})
    // Side fins do the work of ears.
    for(const [u,v,w,c] of [[.5,1.42,-.12,fin],[.55,1.31,-.13,'#ff9f6e'],[.49,1.2,-.12,fin]])
      tuft([.2*i,1.3,-.02],[u*i,v,w],.14,.05,c,{...wet,skin:'fin',k:.012})
  }
  for(const [z,y,w,s,c] of [[.16,1.52,.0,.12,fin],[.06,1.68,-.1,.15,'#ff9f6e'],[-.06,1.72,-.26,.16,fin],[-.16,1.6,-.4,.15,'#ff9f6e']])
    tuft([0,1.42,z],[.0,y,w],s,.05,c,{...wet,skin:'fin',k:.012})
  for(const i of sides)tuft([0,1.28,-.24],[.05*i,1.3+.17*i,-.55],.18,.05,fin,{...wet,skin:'fin',k:.02})
  for(const [a,y,w] of [[-.4,1.5,.075],[.55,1.52,.075],[.03,1.44,.06],[2.2,1.42,.088],[-2.3,1.36,.088],[2.5,1.22,.075]])t.patch(a,y,w,ivory,[0,-.02],{fuzz:0,rough:.4})
  lids()

  // An isosceles bass. The proof is left to the listener.
  const n=axis(-.2,.68,.36,.44), wedge={...shiny,skin:'wedge',k:.02}
  joint('guitar',0,.801,.352)
  for(const [u,v,p,q] of [[.12,0,-.26,.2],[.12,0,-.26,-.2],[-.26,.2,-.26,-.2]])beam(n(u,v),n(p,q),.1,.09,ivory,wedge)
  box(...n(-.15,0,0),.22,.24,.085,ivory,wedge,n.a)
  box(...n(-.03,0,0),.2,.13,.085,ivory,wedge,n.a)
  for(const [u,v,r,c] of [[-.24,.13,.085,red],[-.23,-.11,.0895,inkly],[-.08,-.08,.06,red]])coin(...n(u,v,.046),r,r,.012,c,{...shiny,skin:null})
  neck(n,.04,.84,{h:.066,c:red,board:inkly,frets:5,bridge:-.2,w:.056})
  coin(...n(.9,0,0),.15,.15,.055,ivory,{...shiny,skin:'neck'})
  coin(...n(.9,0,.03),.06,.06,.03,red,{...shiny,skin:'neck',k:.002})
  pegs(n,.88,inkly,1,.09,.05,shiny)
  t.pilot(n,-.15,.07,'#ff6b5a')

  arm(-1,[-.27,.74,.42],'#4a3d68',{...dotty,skin:'sleeve'},{r:.068,cuff:ivory,wide:1.25})
  strum(-.2,.7,.47,.13,fish,wet,-.35)
  arm(1,[.37,.87,.33],'#4a3d68',{...dotty,skin:'sleeve'},{r:.068,cuff:ivory,wide:1.25})
  fret(n,.6,.13,fish,wet)
}

// Terminal 5: desert lounge aliens. Slim suits, skinny ties and long eyes
// that have watched a great many sunsets, some of them on this planet.
const violet='#b583ff', sand='#e8b98a', silver='#dfe4f6', satin={fuzz:.1,rough:.45,k:.014}
function almond(t,x,y,w,h,tilt,{c='#2b1f52',ray='#8b5cf0',lid,open=1}={}) {
  t.eye(x,y,w,h,'#5d3fc4',ray,{lid,tilt,open,soft:.09,rim:c,lash:'#241c30',pupil:'#1a1234',out:.006})
}
function suit(t,rings,c,lapel,shirt,tie) {
  const {bell,tuft,front,beam}=t
  bell(rings,c,satin)
  const top=rings.at(-1)[0], hi=front(0,top-.06), lo=front(0,top-.33)
  beam([0,top-.0,hi-.012],[0,top-.36,lo-.002],.25,.06,shirt,{...satin,skin:'shirt'},'cone')
  for(const i of sides) {
    beam([.115*i,top-.015,hi-.004],[.012*i,top-.35,lo+.014],.052,.034,lapel,{...satin,rough:.3,skin:'lapel'},'soft')
    tuft([.1*i,top-.1,hi+.004],[.185*i,top-.075,hi-.012],.07,.03,lapel,{...satin,rough:.3,skin:'lapel'})
  }
  if(tie) {
    beam([0,top-.33,lo+.03],[0,top-.05,hi+.024],.056,.028,tie,{...satin,skin:'tie'},'soft')
    oval3(t,0,top-.055,hi+.026,.052,.045,.036,tie,'tie')
  }
}
const oval3=(t,x,y,z,w,h,d,c,skin)=>t.oval(x,y,z,w,h,d,c,{...satin,skin})
function terminalLead(t) {
  const {b,bone:joint,oval,soft,box,drum,coin,beam,tuft,rope,bell,hem,front,button,eye,lids,brow,leg,boot,arm,strum,fret,axis,neck,pegs}=t
  const skin='#7fe0c4', shade='#4fb59c', lilac='#8a62d6', deep='#5b3fa6'
  for(const i of sides) {
    rope([[.09*i,.66,0,.085],[.13*i,.4,.03,.062],[.15*i,.16,-.01,.07]],lilac,satin)
    boot(i,.16,.02,1.08,'#f3eadb','#33285a',shiny,{shaft:.12})
  }
  suit(t,[[.55,.4,.29],[.66,.35,.26],[.8,.33,.24],[.93,.42,.26],[1.02,.5,.25],[1.06,.24,.2]],lilac,'#33285a','#f8ecdc',mint)
  hem(.56,.39,.28,deep,satin,0,.03)
  button(0,.67,.045,'#33285a')
  // The cactus is a brooch. It is also his agent.
  const z=front(.15,.9)+.012
  beam([.15,.86,z],[.15,.95,z],.028,.028,'#57cb91',{...shiny,skin:'cactus'})
  rope([[.15,.89,z,.01],[.18,.89,z,.01],[.18,.925,z,.01]],'#57cb91',{...shiny,skin:'cactus'})
  rope([[.15,.9,z,.01],[.122,.905,z,.01],[.12,.935,z,.01]],'#57cb91',{...shiny,skin:'cactus'})

  joint('head',0,1.093,0)
  rope([[0,1.06,0,.058],[0,1.16,.01,.055]],skin,flesh)
  oval(0,1.42,-.01,.46,.42,.42,skin,flesh)
  oval(0,1.27,.04,.33,.3,.32,skin,{...flesh,k:.05})
  oval(0,1.165,.07,.17,.12,.2,skin,{...flesh,k:.04})
  for(const i of sides) {
    almond(t,.112*i,1.345,.185,.18,-.02,{lid:shade,ray:'#c79bff'})
    brow(.125*i,1.462+(i>0?.02:0),.13,.029,'#eef0fa',.035,hair,.01)
    oval(.13*i,1.25,.15,.09,.07,.1,'#f29bb8',wash(.035))
    tuft([.2*i,1.35,-.02],[.3*i,1.44,-.07],.1,.06,skin,{...flesh,k:.02})
    oval(.014*i,1.245,.22,.011,.014,.04,'#3f8f7c',{cut:true,k:.004})
  }
  oval(0,1.262,.2,.05,.04,.05,skin,{...flesh,k:.02})
  t.grin(.004,1.172,.13,.036,{lean:.008,r:.02})
  // Silver, waved by hand, and taller than the ceiling at his last job.
  const wave={...hair,rough:.3,skin:'wave',k:.02}
  oval(0,1.56,-.07,.46,.26,.42,silver,wave)
  rope([[.16,1.52,.1,.06],[.02,1.58,.18,.09],[-.13,1.66,.17,.1],[-.17,1.79,.1,.105],[-.06,1.9,.04,.1],[.08,1.93,.02,.085],[.17,1.87,.05,.055],[.16,1.8,.09,.025]],silver,wave)
  rope([[-.02,1.6,.04,.13],[.0,1.72,-.0,.14],[.04,1.84,-.03,.1]],'#d3d9ee',wave)
  for(const [x,u,v,w] of [[-.14,-.12,1.62,-.32],[.0,.02,1.72,-.36],[.14,.15,1.6,-.32]])tuft([x,1.62,.0],[u,v,w],.2,.16,'#d3d9ee',wave)
  for(const i of sides)tuft([.2*i,1.52,.03],[.225*i,1.3,.06],.09,.05,silver,wave)
  lids()

  // Moonrise over the parking lot.
  const n=axis(-.17,.73,.36,.44), moon={...shiny,skin:'moon',k:.012}
  joint('guitar',0,.801,.352)
  coin(...n(-.1,0,0),.52,.52,.09,'#ffe7a6',moon)
  coin(...n(-.0,.17,0),.36,.36,.4,'#d8ab5e',{...moon,cut:true})
  for(const [u,v,r] of [[-.25,-.02,.085],[-.12,-.17,.07],[-.19,.12,.05]])oval(...n(u,v,.05),r,r,.035,'#e6bb70',{...moon,cut:true})
  box(...n(.0,-.03,.0),.24,.1,.08,'#33285a',{...wood,skin:'neck'},n.a)
  neck(n,.02,.78,{h:.058,c:'#5b3fa6',board:'#33285a',bridge:-.14,w:.05,dots:violet})
  tuft(n(.72,0,0),n(.98,.05,0),.13,.05,'#ffe7a6',{...shiny,skin:'neck'})
  pegs(n,.8,silver,2,.068,.05)
  t.lamp(...n(-.08,-.1,.052),.05,.05,.024,mint,{skin:null})

  arm(-1,[-.24,.79,.42],lilac,satin,{r:.066,cuff:'#f8ecdc',cuffs:satin,wide:1.05})
  strum(-.17,.755,.47,.125,skin,flesh,-.35)
  arm(1,[.37,.9,.33],lilac,satin,{r:.066,cuff:'#f8ecdc',cuffs:satin,wide:1.05})
  fret(n,.56,.125,skin,flesh)
}

function terminalDrums(t) {
  const {b,bone:joint,oval,soft,box,drum,coin,beam,tuft,rope,bell,hem,front,button,eye,lids,brow,leg,boot,stick}=t
  const skin='#b48af0', shade='#8a62cc', cloth='#e2a877', dark='#7d4f56'
  for(const i of sides) {
    rope([[.19*i,.44,0,.13],[.23*i,.28,.02,.11],[.24*i,.14,0,.12]],dark,satin)
    boot(i,.25,.03,1.2,'#f3eadb','#33285a',shiny,{shaft:.1})
  }
  suit(t,[[.3,.7,.52],[.44,.82,.6],[.62,.86,.62],[.8,.74,.52],[.96,.56,.4],[1.05,.34,.28]],cloth,dark,'#f8ecdc')
  hem(.31,.69,.51,dark,satin)
  for(const y of [.62,.74])button(0,y,.05,dark)
  // Bolo tie. The clasp is from a hotel that has not been built.
  for(const i of sides)rope([[.09*i,1.03,.17,.012],[.05*i,.97,front(.05,.95)+.012,.012],[.03*i,.9,front(.03,.9)+.016,.012],[.045*i,.8,front(.04,.8)+.016,.012]],'#33285a',{...hide,skin:'bolo'})
  oval(0,.92,front(0,.92)+.02,.085,.1,.04,mint,{...shiny,skin:'clasp'})

  joint('head',0,1.093,0)
  oval(0,1.3,0,.7,.44,.5,skin,flesh)
  oval(0,1.17,.04,.62,.22,.42,skin,{...flesh,k:.05})
  // The third one is for reading the room.
  eye(0,1.4,.15,.155,'#1f8f86',mint,{lid:shade,lash:'#33285a',rim:'#2b1f52',open:.96,out:.004})
  for(const i of sides) {
    eye(.18*i,1.325,.165,.18,'#1f8f86',mint,{lid:shade,lash:'#33285a',rim:'#2b1f52',tilt:-.05,soft:.09,out:.004})
    oval(.24*i,1.21,.17,.13,.08,.12,'#f29bd0',wash(.035))
    brow(.2*i,1.455,.12,.026,'#6a45ad',.035,flesh)
    for(const [y,w,c] of [[1.33,.42,skin],[1.24,.4,skin]])tuft([.28*i,1.27,-.04],[w*i,y,-.08],.1,.07,c,{...flesh,k:.02})
  }
  t.grin(.004,1.145,.3,.06,{c:'#4a2468',lean:.008,r:.034})
  tuft([.08,1.17,.215],[.085,1.115,.245],.04,.034,ivory,{...bone,skin:'tooth'})
  // A ten-gallon hat, which is nothing where he is from.
  const hat={...felt,skin:'hat',k:.03}, brim='#f0dcc0'
  const rim=Array.from({length:17},(_,k)=>{const a=k*Math.PI/8, c=Math.cos(a), s=Math.sin(a); return [.46*c,1.52+.13*c*c+(s>0?.075:-.035)*s*s,.01+(s>0?.33:.37)*s,.03]})
  // Turned up in front. Three eyes are a lot to keep under a hat.
  oval(0,1.528,-.015,.62,.075,.78,brim,hat,.12,-half)
  for(const i of sides)oval(.34*i,1.575,.01,.24,.055,.5,brim,hat,.5*i)
  rope(rim,'#fff3df',{...hat,k:.02})
  bell([[1.53,.46,.42],[1.62,.44,.4],[1.74,.41,.36],[1.82,.34,.29]],brim,hat)
  oval(0,1.86,.02,.1,.13,.36,'#d8bd9a',{...hat,cut:true})
  drum(0,1.585,0,.478,.055,.44,'#7d4f56',{...hide,skin:'band'})
  oval(0,1.585,.225,.07,.07,.03,mint,{...shiny,skin:null})
  for(const i of sides) {
    rope([[.12*i,1.74,-.04,.018],[.16*i,1.9,-.05,.014],[.2*i+(i>0?.03:0),1.98+(i>0?.02:0),-.02,.013]],skin,{...flesh,skin:'feeler'+i})
    oval(.2*i+(i>0?.03:0),1.985+(i>0?.02:0),-.015,.065,.065,.065,'#ffd76e',{...shiny,skin:null})
  }
  lids()

  joint('kit')
  // The kick is a moon. The cymbals still have their registration plates.
  const rock={fuzz:.1,rough:.85,skin:'moon',k:.02}
  oval(0,.43,.58,.82,.82,.42,'#efe3cf',rock)
  // Craters are inlaid, a pale rim and a dusty floor.
  for(const [a,y,w] of [[-.75,.58,.169],[.5,.68,.12],[.8,.36,.169],[-.35,.27,.13]]) {
    t.patch(a,y,w,'#fff4e0',[0,.58],{...rock,skin:undefined},.006,.028)
    t.patch(a,y,.74*w,'#c9b496',[0,.58],{...rock,skin:undefined},.012,.024)
  }
  for(const i of sides) {
    tuft([.2*i,.12,.6],[.3*i,.0,.72],.1,.1,'#8d7fb8',{...metal,skin:'foot'+i})
    // Low tables from the lounge, doing double duty as toms.
    drum(.53*i,.68,.42,.34,.2,.32,'#5b3fa6',{...shiny,skin:'tom'+i})
    for(const y of [.59,.775])drum(.53*i,y,.42,.37,.035,.35,silver,{...metal,skin:'ring'+i})
    beam([.53*i,.58,.42],[.57*i,.02,.44],.036,.036,silver,{...metal,skin:'post'+i})
    beam([.71*i,.02,.26],[.69*i,1.12,.31],.032,.032,silver,{...metal,skin:'mast'+i})
    drum(.71*i,.02,.26,.22,.04,.22,'#5b3fa6',{...metal,skin:'mast'+i})
    const p={...metal,skin:'saucer'+i,k:.02}
    b(.69*i,1.165,.32,.52,.075,.47,silver,false,-.11*i,0,'oval',p)
    b(.69*i,1.135,.32,.3,.08,.27,'#9aa3c8',false,-.11*i,0,'oval',p)
    oval(.695*i,1.215,.32,.2,.15,.19,i<0?mint:'#ff9fc8',{...shiny,skin:'dome'+i})
    for(const a of [.5,1.57,2.64]) {
      const x=.2*Math.cos(a), z=.18*Math.sin(a)
      b(.69*i+x,1.178-.11*i*x,.32+z,.028,.034,.034,'#ffd76e',true,half,0,'tube',{skin:null})
    }
  }
  for(const i of sides)stick(i,cloth,satin,skin,flesh,{r:.092,cuff:'#f8ecdc',cuffs:satin,wide:1.08,s:.165,rod:mint,rods:shiny})
}

function terminalRhythm(t) {
  const {b,bone:joint,oval,soft,box,drum,coin,beam,tuft,rope,bell,hem,front,button,eye,lids,brow,leg,boot,arm,strum,fret,axis,neck,pegs}=t
  const coat='#c98f63', cream='#ffe9cc', soot='#7a4f4a', cloth='#4d9e94', dark='#33285a'
  for(const i of sides) {
    rope([[.1*i,.42,0,.09],[.13*i,.27,.02,.07],[.14*i,.13,0,.08]],cloth,satin)
    boot(i,.15,.03,1.02,'#f3eadb',dark,shiny,{shaft:.09})
  }
  // The brush gives him away as a local.
  rope([[0,.44,-.14,.05],[-.12,.38,-.3,.09],[-.26,.44,-.42,.115],[-.33,.6,-.44,.09],[-.33,.72,-.4,.02]],u=>u>.72?cream:coat,{...fur,skin:'tail',clump:.016})
  suit(t,[[.38,.44,.34],[.5,.43,.33],[.68,.4,.3],[.86,.44,.29],[.97,.46,.26],[1.02,.28,.22]],cloth,dark,'#f8ecdc',violet)
  hem(.39,.43,.33,'#2f7a72',satin,0,.03)

  joint('head',0,1.093,0)
  oval(0,1.33,-.02,.46,.4,.42,coat,short)
  oval(0,1.24,.07,.38,.22,.3,cream,{...short,k:.03})
  rope([[0,1.27,.14,.1],[0,1.25,.27,.072],[0,1.245,.36,.055]],u=>u<.2?coat:cream,{...short,k:.024})
  oval(0,1.31,.24,.085,.06,.22,coat,{...short,k:.02})
  oval(0,1.275,.41,.075,.055,.05,'#3a2a45',{...shiny,skin:'nose'})
  rope([[-.07,1.215,.31,.009],[-.03,1.2,.38,.01],[.03,1.2,.38,.01],[.08,1.225,.3,.009]],'#6b3a44',{cut:true,k:.004})
  tuft([.045,1.215,.34],[.05,1.17,.365],.03,.026,ivory,{...bone,skin:'tooth'})
  for(const i of sides) {
    tuft([.15*i,1.25,.08],[.27*i,1.17,.08],.13,.09,cream,{...fur,k:.02,clump:.008})
    eye(.115*i,1.36,.15,.165,'#a8671d','#ffd257',{lid:'#a87350',lash:'#4a2f3c',tilt:-.06,soft:.12})
    brow(.115*i,1.472+(i<0?.016:0),.11,.031,cream,.035,hair,.01)
    oval(.16*i,1.36,.14,.17,.2,.14,'#a87350',wash(.03))
  }
  // Ears first, helmet second. Mission control has stopped asking.
  const shell={fuzz:0,rough:.25,detail:'gloss',skin:'dome',k:.012}
  oval(0,1.35,-.05,.72,.66,.66,'#e9e6f7',shell)
  oval(0,1.33,.12,.55,.5,.7,'#8f83bd',{...shell,cut:true})
  oval(0,1.33,-.04,.6,.54,.54,'#8f83bd',{...shell,cut:true})
  rope(Array.from({length:17},(_,k)=>{const a=k*Math.PI/8; return [.29*Math.cos(a),1.335+.262*Math.sin(a),.135-.02*Math.abs(Math.cos(a)),.03]}),violet,{...shell,skin:'visor'})
  oval(0,1.62,-.05,.17,.12,.62,violet,{paint:true,skin:'dome',feather:.003})
  drum(0,1.045,-.02,.42,.055,.4,silver,{...metal,skin:'ring'})
  for(const i of sides) {
    coin(.355*i,1.34,-.04,.17,.17,.07,violet,{...shell,skin:'pod'},half*i)
    tuft([.2*i,1.55,-.04],[.3*i,1.75,-.06],.18,.1,coat,{...short,skin:'ear',k:.012})
    tuft([.21*i,1.58,.005],[.295*i,1.71,-.015],.1,.05,'#ffb9a0',{...short,skin:'ear',k:.004})
  }
  t.lamp(-.36,1.345,.035,.045,.045,.045,mint,{skin:null})
  lids()

  // A saguaro with four strings. Watch the upper frets.
  const n=axis(-.2,.68,.36,.44), skin='#4fb87c', cactus={fuzz:.1,rough:.55,skin:'cactus',k:.014}
  joint('guitar',0,.801,.352)
  rope([[...n(-.28,0),.115],[...n(-.1,0),.12],[...n(.06,0),.09]],skin,cactus,.62)
  rope([[...n(-.12,.08),.05],[...n(-.1,.2),.055],[...n(.02,.235),.052],[...n(.13,.22),.042]],skin,cactus,.8)
  rope([[...n(-.2,-.08),.045],[...n(-.17,-.18),.05],[...n(-.05,-.2),.045],[...n(.04,-.19),.036]],skin,cactus,.8)
  for(const v of [-.05,.0,.05])beam(n(-.33,v,.055),n(.03,v,.06),.012,.05,'#2f8a5e',{paint:true,feather:.004,skin:'cactus'})
  for(const [u,v] of [[-.24,.075],[-.06,-.08],[-.3,-.05],[.0,.08],[-.05,.225],[-.1,-.195]])oval(...n(u,v,.055),.022,.022,.03,cream,{skin:null})
  for(const [k,c] of ['#ff6fa4','#ffa0c2','#ff6fa4'].entries())tuft(n(.13,.22,.01),n(.2+.01*(k===1),.19+.035*k,.02),.05,.04,c,{...felt,skin:'bloom',k:.004})
  neck(n,.02,.84,{h:.064,c:dark,board:'#5b3fa6',frets:5,bridge:-.2,w:.075,dots:mint})
  rope([[...n(.84,0),.045],[...n(.96,0),.045]],skin,{...cactus,skin:'neck'},.7)
  pegs(n,.87,silver,2,.062,.05)

  arm(-1,[-.27,.73,.44],cloth,satin,{r:.068,cuff:'#f8ecdc',cuffs:satin,wide:1.08})
  strum(-.2,.69,.5,.13,cream,short,-.35)
  arm(1,[.37,.87,.33],cloth,satin,{r:.068,cuff:'#f8ecdc',cuffs:satin,wide:1.08})
  fret(n,.6,.13,cream,short)
}

// Carnegie Hall: mountain goats in evening dress. Tailcoats, and under them
// the cardigans they were asked not to wear.
const fleece='#f6ead2', caramel='#c98b4e', wine='#7a2f48', wineEdge='#a3506a', hoof='#5f4152'
function tails(t,c,lining,w=.4,z=-.14,y=.6,end=.24) {
  for(const i of sides) {
    t.rope([[.25*w*i,y+.12,z,.09],[.28*w*i,y-.08,z-.05,.085],[.3*w*i,end+.1,z-.09,.06],[.3*w*i,end,z-.1,.02]],c,{...felt,skin:'tails',k:.02},.5)
    t.oval(.28*w*i,end+.12,z-.115,.03,.03,.03,gold,{...metal,skin:null})
  }
}
function dress(t,rings,c,edge,knit,{open=.1}={}) {
  const {bell,tuft,front,soft,oval,button}=t, [lo]=rings[0], hi=rings.at(-1)[0]
  bell(rings,c,felt)
  // The cardigan shows between the coat's cutaway fronts.
  const mid=(lo+hi)/2, w=rings[1][1]
  soft(0,mid-.02,rings[1][2]*.5-.055,w*.56,hi-lo-.06,.16,knit,{...felt,skin:'cardigan'})
  oval(0,hi-.08,rings[1][2]*.5-.05,.17,.2,.12,'#fffaf0',{...weave,detail:'none',skin:'bib'})
  for(const i of sides) {
    const z=front(.22*w,mid)
    tuft([.24*w*i,lo+.05,z-.02],[.13*i,hi-.01,.13],.13,.05,edge,{...satin,skin:'lapel'})
    for(const s of [1,-1])tuft([0,hi-.025,.17],[.1*i,hi-.025+.02*s,.19],.05,.04,s>0?edge:c,{...satin,skin:'bow'})
  }
  oval(0,hi-.025,.185,.045,.05,.045,edge,{...satin,skin:'bow'})
  for(let k=0;k<3;k++)button(0,lo+.08+k*(hi-lo-.26)/2.4,.045,gold,metal)
}
function horn(t,i,path,look=['#d9b27c','#b98a58']) {
  t.rope(path.map(([x,y,z,r])=>[x*i,y,z,r]),u=>u>.9?'#fff0d0':look[Math.floor(u*13)%2],{...bone,skin:'horn',k:.006})
}
function goatEar(t,i,[x,y,z],[u,v,w],c,inner,h=.13) {
  t.tuft([x*i,y,z],[u*i,v,w],h,.06,c,{...short,skin:'ear',k:.01})
  t.tuft([(x+.03)*i,y-.005,z+.025],[(u-.015)*i,v+.002,w+.035],h*.58,.035,inner,{...short,skin:'ear',k:.004})
}
function hoofs(t,x,s,c) {
  for(const i of sides) {
    t.rope([[.62*x*i,.5,0,.1*s],[x*i,.3,.03,.066*s],[x*i,.13,-.0,.055*s]],c,{...felt,skin:'leg'+i})
    t.drum(x*i,.17,0,.15*s,.045,.16*s,fleece,{...wool,skin:'spat'+i,clump:.008})
    for(const j of sides)t.soft(x*i+.037*s*j,.055,.045,.075*s,.115,.19*s,hoof,{...shiny,rough:.3,skin:'hoof'+i,k:.004},0,.1*j)
  }
}
function carnegieLead(t) {
  const {b,bone:joint,oval,soft,box,drum,coin,beam,tuft,rope,bell,hem,front,button,eye,lids,brow,arm,strum,fret,axis,neck,pegs}=t
  hoofs(t,.14,1.05,'#8a5a5c')
  tails(t,wine,wineEdge,.42,-.13,.62,.26)
  dress(t,[[.54,.4,.3],[.68,.38,.28],[.84,.42,.28],[.98,.5,.27],[1.05,.26,.22]],wine,wineEdge,'#e0a83e')

  joint('head',0,1.093,0)
  rope([[0,1.05,-.02,.07],[0,1.2,-.01,.08]],fleece,short)
  oval(0,1.43,-.03,.4,.38,.38,fleece,short)
  oval(0,1.32,.1,.29,.28,.3,fleece,{...short,k:.04})
  oval(0,1.23,.19,.225,.19,.2,'#fff6e6',{...short,k:.03})
  oval(0,1.255,.275,.13,.075,.07,'#e79a92',{...flesh,k:.014})
  for(const i of sides) {
    oval(.032*i,1.253,.31,.02,.026,.04,'#8a4a55',{cut:true,k:.004})
    eye(.105*i,1.38,.13,.145,'#7a5a1e','#ffc95c',{lid:'#dcc6a4',lash:'#4a3040',tilt:-.05,soft:.1})
    brow(.115*i,1.485+(i>0?.022:0),.13,.045,caramel,.018)
    goatEar(t,i,[.17,1.42,-.05],[.45,1.32-(i>0?.05:0),-.05],fleece,'#e9a79a',.14)
    horn(t,i,[[.09,1.54,-.04,.058],[.14,1.72,-.09,.056],[.2,1.87,-.18,.048],[.245,1.95,-.31,.036],[.27,1.93,-.44,.022],[.29,1.85,-.5,.01]])
    // Round spectacles, taped at one hinge.
    const x=.108*i, y=1.378, z=front(x,y)+.05
    const rim=a=>[x+.09*Math.cos(a),y+.09*Math.sin(a),z-.02*Math.cos(a)*i]
    for(let k=0;k<12;k++)beam(rim((k-.06)*Math.PI/6),rim((k+1.06)*Math.PI/6),.017,.017,gold,{...metal,skin:null})
    beam([x+.085*i,y+.02,z-.02],[.21*i,1.41,-.02],.016,.016,gold,{...metal,skin:null})
  }
  beam([-.03,1.39,front(0,1.39)+.07],[.03,1.39,front(0,1.39)+.07],.018,.018,gold,{...metal,skin:null})
  rope([[-.07,1.19,.27,.01],[0,1.175,.285,.011],[.075,1.2,.265,.01]],'#8a4a55',{cut:true,k:.005})
  // Halfway through the theatre's letter. It needed salt.
  box(.1,1.185,.3,.1,.065,.012,'#fffaf0',{...paper,skin:null},.35,.5)
  for(const [x,u,v,w,h,c] of [[-.05,-.07,1.0,.2,.1,fleece],[.05,.06,.97,.22,.1,'#e6d3b0'],[0,-.01,.88,.27,.13,fleece],[.02,.04,.95,.27,.08,'#fff6e6']])
    tuft([x,1.18,.17],[u,v,w],h,.09,c,{...hair,skin:'beard'})
  for(const [x,u,v,w] of [[-.06,-.13,1.62,.07],[.02,.01,1.66,.12],[.07,.13,1.6,.08]])tuft([x,1.54,.03],[u,v,w],.12,.1,caramel,{...hair,skin:'forelock'})
  lids()

  const n=axis(-.17,.71,.36,.44), box6={fuzz:0,rough:.3,skin:'top',k:.03}
  joint('guitar',0,.801,.352)
  coin(...n(-.2,0,0),.42,.42,.13,'#d98f45',box6)
  coin(...n(.0,0,0),.32,.32,.13,'#d98f45',box6)
  coin(...n(-.2,0,.055),.38,.38,.034,'#f0bd72',{...box6,k:.02})
  coin(...n(.0,0,.055),.28,.28,.034,'#f0bd72',{...box6,k:.02})
  coin(...n(-.04,0,.075),.115,.115,.012,'#4a2a35',{...wood,skin:null})
  rope(Array.from({length:9},(_,k)=>{const a=k*Math.PI/4; return [...n(-.04+.068*Math.cos(a),.068*Math.sin(a),.072),.011]}),'#fff0d0',{...wood,skin:'rose'})
  box(...n(-.25,0,.08),.035,.15,.03,'#5f3a3c',{...wood,skin:'bridge'},n.a)
  tuft(n(-.03,-.06,.07),n(-.17,-.13,.07),.09,.03,wine,{...shiny,skin:'guard'})
  neck(n,.1,.76,{h:.062,c:'#a5683c',board:'#5f3a3c',bridge:-.25,w:.09})
  soft(...n(.83,0,0),.17,.09,.045,'#a5683c',{...wood,skin:'neck'},n.a)
  pegs(n,.79,gold,2,.062,.06)
  t.pilot(n,-.28,-.13,'#fff0b0')

  arm(-1,[-.25,.78,.44],wine,felt,{r:.07,cuff:'#e0a83e',wide:1.12})
  strum(-.18,.735,.5,.13,fleece,short,-.35)
  arm(1,[.37,.88,.33],wine,felt,{r:.07,cuff:'#e0a83e',wide:1.12})
  fret(n,.56,.13,fleece,short)
}

function carnegieDrums(t) {
  const {b,bone:joint,oval,soft,box,drum,coin,beam,tuft,rope,bell,hem,front,button,eye,lids,brow,stick}=t
  const face='#a9724a', navy='#4b4a7d', navyEdge='#7674b0'
  hoofs(t,.24,1.45,'#8a5a5c')
  tails(t,navy,navyEdge,.8,-.24,.56,.2)
  dress(t,[[.3,.78,.58],[.44,.9,.64],[.62,.92,.64],[.8,.82,.55],[.96,.62,.42],[1.05,.4,.3]],navy,navyEdge,'#d9694f')
  // One of him is a flock.
  rope(Array.from({length:9},(_,k)=>{const a=.95+k*(2*Math.PI-1.9)/8, n=Math.sin(a), c=Math.cos(a); return [.29*n,1.02+.045*(1-c)/2+.012*(k%2),.02+.24*c,.085+.012*(k%2)]}),fleece,{...wool,clump:.006,skin:'mane',k:.03})

  joint('head',0,1.093,0)
  oval(0,1.36,-.03,.5,.46,.44,face,short)
  oval(0,1.25,.11,.34,.3,.32,face,{...short,k:.04})
  oval(0,1.17,.19,.3,.2,.2,'#c4905f',{...short,k:.03})
  oval(0,1.215,.285,.13,.075,.06,'#6b3f45',{...shiny,rough:.3,skin:'nose'})
  t.grin(0,1.12,.2,.05,{c:'#5a2a36',lean:.008,r:.027})
  for(const i of sides) {
    oval(.17*i,1.21,.17,.12,.09,.12,'#e0826a',wash(.035))
    oval(.125*i,1.33,.17,.21,.21,.12,'#cf9a68',wash(.035))
    eye(.12*i,1.335,.15,.165,'#8a4a1e','#ffc46a',{lid:'#8a5a3c',lash:'#3a2436',tilt:-.05,soft:.12})
    // Rams make their case in spirals.
    horn(t,i,[[.2,1.5,-.06,.1],[.36,1.6,-.12,.1],[.5,1.53,-.12,.092],[.54,1.37,-.05,.082],[.46,1.24,.03,.07],[.36,1.27,.09,.056],[.35,1.38,.11,.042],[.42,1.42,.13,.02]],['#e8c48c','#c39259'])
    goatEar(t,i,[.21,1.27,-.0],[.4,1.1,.06],face,'#e9a79a',.12)
  }
  // Curls to the eyebrows and past them. He plays from memory.
  const curl={...wool,skin:'fringe',k:.012}
  for(const [x,y,z,r] of [[0,1.62,-.07,.4],[-.17,1.55,-.12,.3],[.17,1.55,-.12,.3],[0,1.46,-.21,.38],[-.13,1.62,.06,.22],[.14,1.62,.05,.22],[.0,1.66,.08,.2]])oval(x,y,z,r,.8*r,r,fleece,curl)
  for(const [x,y,z,r,c] of [[-.17,1.475,.16,.15,'#fff8ea'],[-.06,1.455,.205,.155,fleece],[.06,1.475,.205,.15,'#fff8ea'],[.17,1.455,.16,.155,fleece],[-.11,1.55,.16,.17,fleece],[.03,1.56,.18,.17,'#fff8ea'],[.14,1.55,.14,.16,fleece],[-.02,1.42,.23,.1,'#fff8ea']])oval(x,y,z,r,.86*r,.8*r,c,{...curl,clump:.012})
  tuft([0,1.09,.17],[.02,.93,.27],.2,.13,fleece,{...hair,skin:'beard'})
  for(const i of sides)tuft([.07*i,1.1,.15],[.12*i,.98,.22],.13,.09,'#e6d3b0',{...hair,skin:'beard'})
  lids()

  joint('kit')
  // Borrowed from the hall. They have noticed.
  const copper={...metal,rough:.24,k:.02}
  for(const i of sides) {
    const x=.33*i, z=.6, h=i<0?.62:.55
    bell([[h-.42,.12,.12,z],[h-.36,.34,.34,z],[h-.22,.55,.55,z],[h-.08,.63,.63,z],[h,.64,.64,z]],i<0?'#d9794f':'#c96a45',{...copper,skin:'bowl'+i},x)
    drum(x,h+.02,z,.69,.05,.69,gold,{...metal,skin:'hoop'+i})
    drum(x,h+.042,z,.6,.026,.6,'#fff3dc',{fuzz:0,rough:.6,skin:'head'+i,k:.003})
    for(let k=0;k<5;k++) {
      const a=k*2*Math.PI/5+.3, c=Math.cos(a), s=Math.sin(a)
      beam([x+.335*c,h+.03,z+.335*s],[x+.31*c,h-.17,z+.31*s],.026,.026,gold,{...metal,skin:null})
    }
    for(const a of [.4,2.75,4.7])beam([x+.16*Math.cos(a),h-.36,z+.16*Math.sin(a)],[x+.27*Math.cos(a),.0,z+.24*Math.sin(a)],.045,.045,'#8a5a3c',{...wood,skin:'legs'+i})
    beam([.74*i,.02,.18],[.69*i,1.16,.3],.032,.032,gold,{...metal,skin:'mast'+i})
    drum(.74*i,.02,.18,.2,.04,.2,hoof,{...metal,skin:'mast'+i})
    b(.69*i,1.17,.32,.5,.036,.44,'#ffd98a',false,-.11*i,0,'oval',{...metal,skin:'cymbal'+i})
    b(.69*i,1.19,.32,.15,.07,.14,gold,false,-.11*i,0,'oval',{...metal,skin:'cymbal'+i})
  }
  // He plays by candlelight, on the hoop, against advice.
  drum(.33,.63,.92,.05,.1,.05,'#fff8ea',{...bone,skin:'candle'})
  t.lamp(.33,.71,.92,.036,.066,.036,'#ffd98a',{skin:null})
  // Felt mallets, because he is a gentleman.
  for(const i of sides)stick(i,navy,felt,face,short,{r:.105,cuff:'#d9694f',wide:1.1,s:.175,tip:(p,q)=>{
    beam(p,q,.03,.03,'#e2b06a',{...wood,skin:null})
    oval(q[0],q[1],q[2],.1,.09,.1,'#fff8ea',{...wool,clump:.006,skin:'mallet'})
  }})
}

function carnegieRhythm(t) {
  const {b,bone:joint,oval,soft,box,drum,coin,beam,tuft,rope,bell,hem,front,button,eye,lids,brow,arm,strum,fret,axis,neck,pegs}=t
  const kid='#fff3e0', patch='#c98b4e', knit='#5fa08c'
  hoofs(t,.125,.95,'#8a5a5c')
  tuft([0,.5,-.14],[.03,.62,-.3],.13,.12,kid,{...fur,skin:'scut'})
  bell([[.36,.46,.36],[.48,.45,.35],[.66,.42,.31],[.84,.44,.29],[.97,.44,.26],[1.03,.26,.22]],knit,felt)
  hem(.38,.45,.35,'#3f7a6a',felt,0,.06)
  beam([0,.42,front(0,.45)],[0,.95,front(0,.93)],.05,.05,'#3f7a6a',{...felt,skin:'placket'},'soft')
  for(const y of [.5,.62,.74])button(0,y,.05,gold,metal)
  for(const i of sides)soft(.13*i,.53,front(.13*i,.53),.12,.1,.04,'#3f7a6a',{...felt,skin:'pocket'},0,.25*i)
  for(const i of sides)tuft([0,.985,.16],[.13*i,1.0,.18],.11,.05,wineEdge,{...satin,skin:'bow'})
  oval(0,.985,.18,.05,.055,.05,wine,{...satin,skin:'bow'})

  joint('head',0,1.093,0)
  rope([[0,1.0,-.01,.085],[0,1.16,0,.105]],kid,short)
  oval(0,1.35,-.02,.47,.42,.42,kid,short)
  oval(0,1.24,.09,.34,.26,.32,kid,{...short,k:.04})
  oval(0,1.205,.18,.23,.16,.18,'#fffaf0',{...short,k:.03})
  oval(0,1.24,.265,.1,.06,.05,'#ef9a94',{...flesh,k:.012})
  oval(-.17,1.4,.1,.26,.3,.3,patch,wash(.012))
  t.grin(0,1.155,.15,.042,{c:'#6d2c44',lean:.005,r:.023})
  soft(.008,1.146,front(.008,1.15)+.004,.036,.034,.018,ivory,{...bone,skin:'tooth'})
  for(const i of sides) {
    eye(.12*i,1.355,.165,.19,'#6f4a86','#c99cf0',{lid:i<0?'#b0763e':'#e6d3b8',lash:'#4a3040',soft:.08})
    brow(.125*i,1.485+(i<0?.014:0),.11,.034,i<0?'#8a5a34':patch,.02,hair,.008)
    oval(.165*i,1.255,.17,.12,.08,.1,'#f5a08e',wash(.03))
    goatEar(t,i,[.18,1.4,-.03],i<0?[.5,1.36,-.02]:[.47,1.22,-.0],i<0?patch:kid,'#f3aca0',.17)
    horn(t,i,[[.09,1.52,.0,.045],[.1,1.6,-.01,.04],[.115,1.665,-.03,.018]])
  }
  for(const [x,u,v,w,c] of [[-.05,-.1,1.6,.12,patch],[.03,.02,1.645,.13,kid],[.08,.12,1.58,.12,kid]])tuft([x,1.5,.06],[u,v,w],.11,.09,c,{...hair,skin:'forelock'})
  lids()

  // Nobody told her that it was meant for the floor.
  const n=axis(-.2,.5,.37,.86), body={fuzz:0,rough:.3,skin:'body2',k:.035}
  joint('guitar',0,.801,.352)
  coin(...n(-.14,0,0),.5,.5,.14,'#a34a3a',body)
  coin(...n(.13,0,0),.38,.38,.14,'#a34a3a',body)
  for(const v of sides)oval(...n(.02,.235*v,0),.15,.13,.4,'#7a3330',{...body,cut:true,k:.02})
  coin(...n(-.14,0,.06),.45,.45,.035,'#c9654a',{...body,k:.02})
  coin(...n(.13,0,.06),.33,.33,.035,'#c9654a',{...body,k:.02})
  for(const v of sides)rope([[...n(-.08,.115*v,.08),.012],[...n(-.0,.1*v,.082),.01],[...n(.06,.115*v,.08),.012]],'#4a2a35',{...wood,skin:'hole'})
  box(...n(-.06,0,.1),.03,.14,.05,'#f0bd72',{...wood,skin:'bridge'},n.a)
  neck(n,.26,1.12,{h:.07,c:'#8a3f36',board:'#4a2a35',frets:0,bridge:-.3,w:.11})
  rope([[...n(1.12,0),.036],[...n(1.24,.0),.036],[...n(1.3,.045),.034],[...n(1.26,.09),.03],[...n(1.21,.06),.024]],'#a34a3a',{...wood,skin:'scroll'})
  pegs(n,1.15,gold,2,.065,.055)
  beam(n(-.38,0,0),n(-.52,0,0),.028,.028,gold,{...metal,skin:null})
  t.pilot(n,-.27,-.13,'#ffd98a')

  arm(-1,[-.2,.7,.45],knit,felt,{r:.07,elbow:[-.46,.8,.14],cuff:'#3f7a6a',wide:1.15})
  strum(-.12,.66,.51,.13,kid,short,-.4)
  arm(1,[.34,.99,.32],knit,felt,{r:.07,elbow:[.47,.86,.12],cuff:'#3f7a6a',wide:1.15})
  fret(n,.66,.13,kid,short)
}

const acts={
  irving:[irvingLead,irvingDrums,irvingRhythm], bowery:[boweryLead,boweryDrums,boweryRhythm],
  townhall:[townhallLead,townhallDrums,townhallRhythm], lpr:[lprLead,lprDrums,lprRhythm],
  terminal5:[terminalLead,terminalDrums,terminalRhythm], carnegie:[carnegieLead,carnegieDrums,carnegieRhythm]
}

// Wing -1 leads, 0 drums and 1 plays rhythm. The two guitars face inwards.
export function band({id,stage:{x,y,z}},n) {
  const rig=figure(n?'guitar':'drums',id,x+n*2.04,z+(n?.382:-.45),y,-n*.2)
  acts[id][n+1](workshop(rig))
  return Object.assign(rig.actor,{mesh:`${id}-${n}`,budget:8000})
}
