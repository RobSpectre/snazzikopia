import { figure } from './figure.js'
import { ada } from './ada.js'
import { sweep } from './sweep.js'

const ink='#2c2434', brown='#4a2f34', umber='#63403c', ginger='#d57b39', amber='#e5954c'
const apricot='#f6b785', honey='#ffce84', milk='#fff6de', snow='#fff8e6', cream='#f3dfc6'
const coral='#e65b78', blush='#ff9981', lash='#1d1524', gold='#ffb548', sides=[-1,1]

// Surfaces. `long` runs along the back and tail end, `short` lies close to
// the muzzle and feet. The coat is plush by its fuzz and sculpted tufts: the
// strand pattern swirls like marble where the fur changes direction.
const long={detail:'none',fuzz:1,rough:.9,clump:.012,k:.03}
const short={detail:'none',fuzz:.7,rough:.85,clump:.004,k:.02}
const metal={detail:'metal',fuzz:0,rough:.25,clump:0,k:.004}
const glass={detail:'gloss',fuzz:0,rough:.07,clump:0}

// Aim a shape from its root to its tip.
function aim(b,[x,y,z],[u,v,w],width,depth,color,shape,opts) {
  const dx=u-x, dy=v-y, dz=w-z
  b((x+u)*.5,(y+v)*.5,(z+w)*.5,Math.hypot(dx,dy,dz),width,depth,color,false,
    Math.atan2(dy,Math.hypot(dx,dz)),Math.atan2(-dz,dx),shape,opts)
}
const lock=(b,root,tip,width,color,depth=width*.7,opts)=>aim(b,root,tip,width,depth,color,'lock',opts)

// A pen line drawn smoothly through a few points. It swells after the start
// and runs out to a fine end.
function stroke(b,points,width,color,depth,opts) {
  const per=3, last=(points.length-1)*per, at=k=>{
    const i=Math.min(points.length-2,Math.floor(k/per)), t=k/per-i
    const [a,p,q,d]=[-1,0,1,2].map(n=>points[Math.max(0,Math.min(points.length-1,i+n))])
    return p.map((v,j)=>.5*(2*v+(q[j]-a[j])*t+(2*a[j]-5*v+4*q[j]-d[j])*t*t+(3*v-3*q[j]+d[j]-a[j])*t*t*t))
  }
  for(let k=0;k<last;k++) {
    const p=at(k), q=at(k+1), u=k/last, end=k===last-1, over=end?.9:.1
    aim(b,p.map((v,j)=>v+(v-q[j])*(k?.1:.5)),q.map((v,j)=>v+(v-p[j])*over),width*(1-.45*u*u),depth*(1-.45*u*u),color,end?'lock':k?'tube':'oval',opts)
  }
}

// Two coats meet in pointed locks, never in a ruled line. Strokes start just
// inside their own patch along `line` and cross the border the way `way` says.
function fray(b,line,way,count,color,{long=.05,wide=.034,depth=.3,turn=0}={}) {
  const size=Math.hypot(...way), dir=way.map(v=>v/size)
  for(let k=0;k<count;k++) {
    const u=(k+.5)/count*(line.length-1), i=Math.min(line.length-2,Math.floor(u)), t=u-i
    const p=line[i].map((v,j)=>v+(line[i+1][j]-v)*t), beat=Math.sin(k*2.4+line[0][0]*40+1)
    const len=long*(1+.32*beat), side=turn*(k/(count-1||1)-.5)+.16*Math.cos(k*4.1)
    // Lean each stroke a little within the plane it is brushed on.
    const [dx,dy,dz]=dir, flat=Math.hypot(dx,dz)
    const to=flat>.35?[dx,dy+side,dz]:[dx+side,dy,dz]
    lock(b,p.map((v,j)=>v-to[j]*len*.45),p.map((v,j)=>v+to[j]*len*.75),wide*(1+.18*beat),color,depth,{paint:true,feather:.006})
  }
}

function brush(b,calico) {
  // Fleur writes a thin question mark, Molly carries a white-tipped plume.
  // Roots are buried behind the hip. The native skin bends these samples.
  const knots=calico?
    [[0,.424,-.365],[.03,.47,-.478],[.093,.562,-.568],[.182,.69,-.606],[.262,.829,-.583],[.301,.957,-.507],[.283,1.045,-.404],[.226,1.075,-.292]]:
    [[0,.424,-.365],[-.028,.436,-.49],[-.096,.507,-.588],[-.19,.628,-.625],[-.277,.763,-.601],[-.324,.896,-.536],[-.306,1.0,-.452],[-.221,1.036,-.387]]
  const coat=calico?[ginger,ginger,ink,ink,ginger,snow,snow]:[brown,ink,ginger,ink,umber,ginger,apricot]
  const path=[], per=calico?9:7, count=(knots.length-1)*per
  for(let k=0;k<=count;k++) {
    const i=Math.min(knots.length-2,Math.floor(k/per)), t=k/per-i, u=k/count
    const [a,p,q,d]=[-1,0,1,2].map(n=>knots[Math.max(0,Math.min(knots.length-1,i+n))])
    const at=p.map((v,j)=>.5*(2*v+(q[j]-a[j])*t+
      (2*a[j]-5*v+4*q[j]-d[j])*t*t+(3*v-3*q[j]+d[j]-a[j])*t*t*t))
    // Ease into a round cap, not a visible flat disc.
    const cap=Math.max(0,(u-(calico?.88:.66))/(calico?.12:.34))
    const round=Math.sqrt(Math.max(.0004,1-cap**1.8))
    // The plume swells from a slim root, stays full past the middle and runs
    // out to a soft brush tip.
    const swell=t=>t*t*(3-2*t)
    const full=!calico?.047-.014*u:u<.52?.042+.06*swell(u/.52):u<.64?.102:.102-.052*swell((u-.64)/.42)
    path.push([...at,full*round,coat[i]])
  }
  sweep(b,path)
}

function eye(b,s,cat) {
  // One polished ball per eye. The iris, pupil and lights are cut into its
  // surface, so they stay true in profile when Fleur lifts the envelope.
  const {x,y,z,w,h,d,yaw,tilt,iris,pupil,low,rim,lid,under}=cat.eye, i=s<0?0:1, top=cat.eye.top[i], turn=s*yaw
  const c=Math.cos(turn), n=Math.sin(turn), name=s<0?'L':'R'
  const at=(u,v,f=0)=>[s*x+c*u+n*f,y+v,z+c*f-n*u]
  const ball=(grow,color,opts)=>b(...at(0,0),w+grow,h+grow,d+grow,color,false,s*tilt,turn,'oval',opts)
  const disc=(u,v,wide,tall,color,opts,glow=false)=>
    b(...at(u,v,d*.5),d,tall,wide,color,glow,0,turn-Math.PI/2,'tube',opts)
  const skin='eye '+name, inlay={...glass,skin,paint:true,feather:.001}
  // A dark, soft-edged socket makes the liner.
  b(...at(0,0,d*.32),w+.006,h+.006,d*.5,lash,false,s*tilt,turn,'oval',{cut:true,k:.012,clump:0,detail:'none',fuzz:.3,rough:.6})
  // Nobody sees behind an eye, so its back is flat and costs nothing.
  const trimmed=(group,tone)=>b(...at(0,0,-.2),.4,.4,.4+d*.1,tone,false,0,turn,'box',{...group,cut:true,k:.001})
  ball(0,rim,{...glass,skin,k:.001})
  trimmed({...glass,skin},rim)
  disc(0,0,w*.9,h*.92,iris[0],inlay)
  disc(0,-h*.035,w*.79,h*.79,iris[1],inlay)
  disc(0,-h*.17,w*.62,h*.46,iris[2],inlay)
  disc(0,h*.02,w*pupil[0],h*pupil[1],'#150f1e',inlay)
  disc(-w*.13,h*(top<.3?.06:.17),w*.2,w*.21,milk,inlay,true)
  disc(w*.13,-h*.13,w*.09,w*.09,milk,inlay,true)
  hood(b,s,cat,'upper',1,top,cat.eye.line,lid[i],cat.eye.arch)
  hood(b,s,cat,'lower',-1,-low,0,under[i],.5)
}
// Lids are solid caps over the ball, trimmed along a gentle arc.
function hood(b,s,cat,part,sign,line,edge,color,round,proud=0) {
  const {x,y,z,w,h,d,yaw,tilt,lift}=cat.eye, turn=s*yaw, c=Math.cos(turn), n=Math.sin(turn), grow=lift+proud
  const at=(u,v,f)=>[s*x+c*u+n*f,y+v,z+c*f-n*u]
  const group={skin:part+' '+(s<0?'L':'R'),k:.004,clump:0}
  b(...at(0,0,0),w+grow,h+grow,d+grow,color,false,s*tilt,turn,'oval',group)
  b(...at(0,0,-.2),.4,.4,.4+d*.1,color,false,0,turn,'box',{...group,cut:true,k:.001})
  const trim=(gap,tone,opts)=>b(...at(sign*s*cat.eye.slope,line*h-sign*(round-gap),.05),2*round,2*round,.62,tone,false,0,turn-Math.PI/2,'tube',{...group,...opts})
  if(edge)trim(edge,lash,{paint:true,feather:.001,detail:'none',fuzz:.2,rough:.5})
  trim(0,edge?lash:color,{cut:true,k:.002,detail:'none',fuzz:.2,rough:.5})
}
// The upper lid halfway down: Fleur judging, Molly nearly asleep. The game
// hides it like the closed lids, and it covers the usual ones when it shows.
function soft(b,cat) {
  for(const s of sides) hood(b,s,cat,'soft',1,cat.eye.soft,cat.eye.line*1.3,cat.eye.shut[s<0?0:1],cat.eye.arch*1.5,.006)
}

function closed(b,cat) {
  // Shown only during a blink. The lash line curves like a smile.
  const {x,y,z,w,h,d,yaw,tilt,shut,crease}=cat.eye
  for(const s of sides) {
    const turn=s*yaw, c=Math.cos(turn), n=Math.sin(turn), skin='shut '+(s<0?'L':'R')
    b(s*x,y,z,w+.022,h+.022,d+.022,shut[s<0?0:1],false,s*tilt,turn,'oval',{...short,skin,clump:0})
    b(s*x-n*.21,y,z-c*.21,.4,.4,.4,shut[s<0?0:1],false,0,turn,'box',{skin,cut:true,k:.001,clump:0})
    const arc=(v,wide,tall,color)=>b(s*x+n*d*.5,y+v,z+c*d*.5,d,tall,wide,color,false,0,turn-Math.PI/2,'tube',
      {...short,skin,paint:true,feather:.001})
    arc(h*.03,w*.84,h*.56,crease[s<0?0:1])
    arc(h*.13,w*.96,h*.56,shut[s<0?0:1])
  }
}

function ear(b,s,cat) {
  const {root,tip,wide,thick,colors,inner}=cat.ear, i=s<0?0:1
  const [x,y,z]=[s*root[0],root[1],root[2]], [u,v,w]=[s*tip[i][0],tip[i][1],tip[i][2]]
  const mix=(t,dx,dy,dz)=>[x+(u-x)*t+dx,y+(v-y)*t+dy,z+(w-z)*t+dz]
  bone(b,s,x,y,z)
  b.style({...long,clump:0,k:.02})
  // A cupped leaf with a real rim, rooted well inside the crown.
  // The cone stops short of the tip and a soft leaf rounds it off.
  aim(b,mix(-.3,0,0,0),mix(.9,0,0,0),wide*1.12,thick,colors[i],'cone')
  aim(b,mix(-.3,0,0,0),mix(.72,0,0,0),wide*.98,thick,colors[i],'oval')
  aim(b,mix(.15,0,0,0),mix(.98,0,0,0),wide*.56,thick*.66,colors[i],'oval')
  const cup={cut:true,k:.008,clump:0,fuzz:.5,detail:'none'}
  aim(b,mix(-.1,0,0,thick*.42),mix(.87,0,0,thick*.3),wide*.8,thick*.8,'#d97378','cone',cup)
  aim(b,mix(-.1,0,0,thick*.42),mix(.6,0,0,thick*.36),wide*.7,thick*.8,'#d97378','oval',cup)
  aim(b,mix(-.2,0,0,thick*.1),mix(.74,0,0,thick*.05),wide*.6,thick*1.5,blush,'cone',{paint:true,feather:.012,detail:'none',fuzz:.5})
  // Guard hairs cross the opening from the inner edge.
  for(const [t,r,len] of [[-.02,.34,.44],[-.12,.16,.42]])
    lock(b,mix(t,-s*wide*r,0,thick*.12),mix(t+len,s*wide*(.12-r*.4),0,thick*.5),.05,inner,.028,{skin:null})
}
function bone(b,s,x,y,z) { b.bone(s<0?'earL':'earR',x,y,z,{parent:'head'}) }

function nose(b,y,z,size) {
  const wet={...glass,skin:null,rough:.2}
  b(0,y,z,.07*size,.036*size,.042,coral,false,0,0,'oval',wet)
  aim(b,[0,y+.012,z],[0,y-.038*size,z-.004],.036,.052*size,coral,'lock',wet)
  for(const s of sides) b(s*.02*size,y-.004,z+.014,.012,.008,.012,'#8d2b45',false,s*.5,0,'oval',wet)
}

function mouth(b,color) {
  // The letter rests on this lip. Its dark roof hides behind the chin until
  // the jaw drops.
  const wet={skin:null,clump:0,detail:'none',fuzz:0,rough:.35}
  b(0,.682,.489,.044,.046,.118,color)
  b(0,.656,.49,.086,.028,.073,'#472333',false,0,0,'oval',wet)
  b(0,.64,.462,.07,.05,.1,'#331826',false,0,0,'oval',wet)
}

function smile(b,cat) {
  // The line leaves the lip, rides the edge of the muzzle and turns up on the
  // cheek. Fleur keeps hers higher on one side.
  const line={skin:null,clump:0,detail:'none',fuzz:0,rough:.5}
  cat.smile.forEach((points,i)=>stroke(b,points.map(([x,y,z])=>[i?x:-x,y,z]),.0105,'#5a2834',.014,line))
}

function whiskers(b,cat) {
  // Three hairs leave each cheek from different rooted spots, clear of the
  // letter on the bottom, and taper to a fine point.
  for(const s of sides) for(let k=0;k<3;k++) {
    const [x,y,z]=cat.spots[k], tip=[s*[.33,.362,.328][k],y+[.044,.004,-.036][k]+s*.005,.436-.012*k]
    b(s*x,y,z,.008,.008,.007,cat.spot,false,0,0,'oval',{skin:null,clump:0,detail:'none',fuzz:.4})
    lock(b,[s*x,y,z],tip,.0082,milk,.007,{skin:null,clump:0,detail:'none',fuzz:0,rough:.4})
  }
}

function collar(b,cat) {
  const {y,z,wide,deep,tilt,band,edge}=cat.collar
  const c=Math.cos(tilt), n=Math.sin(tilt)
  const ring=(offset,height,color,grow,opts)=>b(0,y+offset*c,z+offset*n,height,deep+grow,wide+grow,color,false,
    Math.PI/2-tilt,-Math.PI/2,'tube',opts)
  const felt={detail:'leather',fuzz:.1,rough:.5,clump:0,skin:null}
  // The neck fills the band, so it is worn and not hovering.
  b(0,y,z,.34,deep-.024,wide-.024,cat.neck,false,Math.PI/2-tilt,-Math.PI/2,'oval',{...long,clump:.003,k:.02})
  // It sits in a groove combed into the coat, so neither edge drowns in fur.
  ring(-.016,.05,cat.neck,.07,{cut:true,k:.02,clump:0,detail:'none',fuzz:1,rough:.9,skin:'body'})
  ring(0,.052,band,0,felt)
  for(const s of sides) ring(s*.022,.013,edge,.01,felt)
  // Heart tag on a ring, tipped forward so it catches the light from above.
  const front=z+deep/2*c, drop=y-deep/2*n
  const tag={...metal,skin:null}, ty=drop-.078, tz=front+cat.collar.hang
  b(0,drop-.014,tz-.004,.012,.046,.046,gold,false,0,0,'tube',tag)
  for(const s of sides) {
    b(s*.0215,ty,tz,.06,.104,.03,gold,false,-s*.62,0,'oval',tag)
    b(s*.0135,ty-.001,tz+.011,.036,.066,.02,'#fff0b8',false,-s*.62,0,'oval',tag)
  }
}

// Molly's folded to-do list, everything ticked but one.
function list(b) {
  const card={skin:null,clump:0,detail:'none',fuzz:0,rough:.9}, a=.95, n=Math.sin(a), c=Math.cos(a)
  const on=(u,v,f)=>[(.183+f)*n+c*u,.522+v,.14+(.196+f)*c-n*u]
  b(...on(0,0,.012),.082,.112,.009,'#fff3d2',false,.12,a,'box',card)
  b(...on(.004,.004,.02),.072,.1,.008,'#fffaea',false,.05,a,'box',card)
  for(let k=0;k<4;k++) {
    b(...on(.012,-.03+k*.02,.026),.036,.006,.004,'#5d6f8c',false,.05,a,'box',card)
    b(...on(-.02,-.031+k*.02,.026),.011,.011,.004,k?'#38a88f':coral,false,.05,a,'box',card)
  }
}
// A bauble from the tree, hooked into the fur beside Fleur's tail.
function ornament(b) {
  const [x,y,z]=[.062,.47,-.415]
  b(x,y,z,.056,.056,.056,'#d8263f',false,0,0,'oval',{...glass,skin:null,rough:.15})
  b(x,y+.029,z,.014,.02,.02,gold,false,Math.PI/2,0,'tube',{...metal,skin:null})
  lock(b,[x,y+.034,z],[x-.03,y+.078,z+.03],.012,gold,.007,{...metal,skin:null})
}

function paw(b,px,pz,sock,pads) {
  // The pad and toes are the exact shapes the native planted paw solver
  // projects onto the snow. Creases and beans only decorate them.
  b(px,.063,pz+.031,.155,.124,.184,sock,false,0,0,'oval',{...short,k:.016})
  for(const k of [-1,0,1])
    b(px+k*.044,.046,pz+.097-.009*Math.abs(k),.059,.083,.092,sock,false,0,0,'oval',{...short,clump:0,k:.004})
  for(const k of sides) b(px+k*.0225,.058,pz+.147,.011,.07,.036,pads[1],false,0,0,'oval',{paint:true,feather:.007})
  const bean={paint:true,feather:.003,detail:'none',fuzz:.3,rough:.6}
  b(px,.003,pz+.022,.072,.02,.062,pads[0],false,0,0,'oval',bean)
  for(const k of [-1,0,1]) b(px+k*.042,.004,pz+.096-.009*Math.abs(k),.03,.018,.036,pads[0],false,0,0,'oval',bean)
}

const looks={
  fleur:{
    neck:brown,
    eye:{x:.119,y:.797,z:.379,w:.18,h:.172,d:.114,yaw:.36,tilt:.2,slope:.025,pupil:[.46,.68],top:[.38,.31],soft:.03,low:.34,line:.011,arch:.15,lift:.013,
      iris:['#a25c24','#f6a32e','#ffe594'],rim:'#2a1a22',lid:[umber,ink],under:[apricot,amber],shut:[umber,ink],crease:[apricot,amber]},
    ear:{root:[.148,.955,.205],tip:[[.222,1.165,.176],[.292,1.108,.112]],wide:.2,thick:.105,colors:[ink,ginger],inner:apricot},
    spots:[[.066,.708,.534],[.081,.693,.516],[.068,.677,.528]],spot:'#a15b47',
    smile:[[[.02,.66,.526],[.05,.663,.529],[.077,.684,.52],[.1,.7,.415],[.122,.722,.396]],
      [[.02,.66,.526],[.05,.663,.529],[.077,.684,.52],[.106,.712,.408],[.136,.75,.391]]],
    collar:{y:.556,z:.146,wide:.3,deep:.326,tilt:.22,hang:.02,band:'#8040ad',edge:'#d398ff'}
  },
  molly:{
    neck:snow,
    eye:{x:.128,y:.803,z:.366,w:.2,h:.208,d:.124,yaw:.32,tilt:.06,slope:.01,pupil:[.58,.64],top:[.415,.41],soft:-.04,low:.38,line:.008,arch:.13,lift:.021,
      iris:['#296f64','#61c598','#b9f9a6'],rim:'#17262b',lid:[apricot,cream],under:[apricot,cream],shut:[ginger,ink],crease:[lash,cream]},
    ear:{root:[.176,.972,.205],tip:[[.262,1.187,.166],[.272,1.176,.17]],wide:.2,thick:.12,colors:[ink,ginger],inner:snow},
    spots:[[.078,.714,.541],[.098,.696,.522],[.08,.677,.535]],spot:'#bc796d',
    smile:Array(2).fill([[.02,.66,.529],[.055,.662,.533],[.09,.679,.518],[.109,.698,.445],[.124,.72,.437]]),
    collar:{y:.548,z:.152,wide:.352,deep:.372,tilt:.26,hang:.045,band:'#38cbbb',edge:'#96ffdf'}
  }
}

function fleurBody(b) {
  // Deep narrow chest, tucked waist, haunches ready to spring.
  b.style({...long,clump:.004,flow:[0,-.35,-1]})
  b(0,.415,.085,.34,.35,.38,brown)
  b(0,.425,.19,.27,.33,.25,brown)
  b(0,.43,-.09,.27,.27,.36,brown)
  b(0,.425,-.255,.33,.33,.3,brown)
  aim(b,[0,.44,.1],[0,.67,.2],.27,.27,brown,'oval',{k:.05})
  for(const s of sides) {
    b(s*.108,.405,.14,.16,.31,.23,s<0?ginger:brown)
    b(s*.11,.395,-.25,.175,.33,.29,s<0?ink:ginger)
    b(s*.062,.565,.105,.075,.07,.17,brown,false,0,s*.2)
    // Long hair only where it is earned: elbows, belly line and breeches.
    lock(b,[s*.12,.4,.06],[s*.165,.265,-.02],.1,s<0?ginger:brown,.1,{k:.024})
    lock(b,[s*.09,.38,-.05],[s*.115,.262,-.15],.09,umber,.11,{k:.024})
    lock(b,[s*.12,.44,-.3],[s*.15,.29,-.43],.1,s<0?ink:ginger,.11,{k:.024})
    lock(b,[s*.1,.38,-.31],[s*.125,.225,-.4],.09,s<0?umber:amber,.1,{k:.024})
  }
  for(const s of sides) lock(b,[s*.045,.44,-.33],[s*.04,.235+.02*s,-.425],.09,s<0?umber:brown,.1,{k:.02})
  // Brindle: broken flames of ginger and ink that follow the ribs, each a
  // few tapered strokes so the edges break like fur.
  const flame=(root,tip,width,color)=>{
    for(const [k,cut] of [[-.36,.74],[0,1],[.34,.84]]) {
      const [x,y,z]=root, [u,v,w]=tip, e=z+k*width
      lock(b,[x,y,e],[x+(u-x)*cut,y+(v-y)*cut,e+(w-z)*cut],width*.75,color,width*.56,{paint:true,feather:.004})
    }
  }
  flame([.02,.61,.07],[.2,.35,-.03],.17,ginger)
  flame([-.0,.62,-.06],[-.21,.36,-.12],.17,ink)
  flame([-.01,.61,-.17],[-.2,.36,-.25],.13,ginger)
  flame([.0,.61,-.09],[.2,.34,-.17],.14,ink)
  flame([.05,.61,-.24],[-.17,.5,-.33],.15,ginger)
  lock(b,[-.02,.59,-.02],[.02,.59,-.19],.07,apricot,.05,{paint:true,feather:.004})
  // Apricot bib, a small point of longer fur under the tag.
  for(const [x,w] of [[0,.13],[-.05,.1],[.05,.1]])lock(b,[x*1.5,.53,.28],[x*1.7,.25+Math.abs(x)*.9,.3],.3,apricot,w,{paint:true,feather:.006})
  lock(b,[0,.44,.2],[0,.232,.318],.09,apricot,.115,{k:.022})
  // Five chest tufts, longest in the middle, that break the front outline.
  for(const s of sides) {
    lock(b,[s*.045,.45,.2],[s*.062,.272,.305],.085,apricot,.075,{k:.022})
    lock(b,[s*.085,.47,.18],[s*.118,.325,.268],.08,apricot,.07,{k:.02})
  }
  fray(b,[[-.12,.5,.24],[-.105,.38,.24],[-.06,.29,.24]],[-.5,-.86,0],5,apricot,{long:.05,wide:.036,depth:.22})
  fray(b,[[.12,.5,.24],[.105,.38,.24],[.06,.29,.24]],[.5,-.86,0],5,apricot,{long:.05,wide:.036,depth:.22})
}

function fleurHead(b) {
  b.style({...long,clump:0,flow:[0,.25,-1]})
  // A wedge: broad across the cheekbones, narrow at the chin.
  b(0,.85,.215,.46,.34,.38,brown)
  b(0,.852,.2,.38,.26,.32,brown,false,0,0,'soft')
  b(0,.8,.31,.4,.26,.28,brown)
  b(0,.7,.33,.26,.2,.26,brown)
  for(const s of sides) {
    b(s*.15,.745,.27,.19,.17,.25,s<0?ink:ginger,false,s*.35)
    // Sleek cheek points, swept back.
    lock(b,[s*.16,.77,.26],[s*.305,.71,.14],.11,s<0?ink:ginger,.09,{k:.016})
    lock(b,[s*.15,.72,.27],[s*.268,.63,.18],.1,s<0?umber:amber,.08,{k:.016})
  }
  // Split mask: ginger brow over ink cheek, ink brow over ginger cheek.
  const mark=(x,y,z,w,h,d,color,rz=0,ry=0)=>b(x,y,z,w,h,d,color,false,rz,ry,'oval',{paint:true,feather:.006})
  mark(-.15,.93,.2,.25,.24,.6,ginger,.3)
  mark(.16,.94,.14,.29,.26,.6,ink,-.3)
  mark(.13,.79,.02,.24,.26,.3,ginger,.3)
  lock(b,[.05,1.03,.15],[-.014,.77,.47],.26,apricot,.062,{paint:true,feather:.004})
  // Tortoiseshell never keeps to the lines: every border is a row of licks.
  fray(b,[[.06,1.0,.3],[.03,.92,.37],[.008,.85,.42]],[.12,-1,0],4,apricot,{long:.085,wide:.031,depth:.3})
  fray(b,[[.012,1.0,.3],[-.004,.92,.37],[-.01,.85,.42]],[-.3,-.95,0],4,apricot,{long:.075,wide:.03,depth:.3})
  fray(b,[[-.055,.98,.26],[-.07,.9,.34],[-.066,.83,.4]],[.3,-.95,0],4,ginger,{long:.085,depth:.3})
  fray(b,[[.085,.98,.28],[.075,.9,.34],[.078,.83,.4]],[-.3,-.95,0],4,ink,{long:.08,depth:.3})
  fray(b,[[-.24,.87,.2],[-.2,.835,.3]],[-.35,-.94,0],3,ginger,{long:.065,wide:.04,depth:.2})
  fray(b,[[.17,.835,.3],[.24,.85,.18]],[.55,-.83,0],3,ink,{long:.075,wide:.045,depth:.2})
  // Longer fur down the nape, over the collar.
  for(const [x,y,c] of [[-.1,.6,ink],[.02,.585,umber],[.11,.61,ginger]])
    lock(b,[x*.7,.79,.15],[x,y,.015],.17,c,.1,{k:.045})
  // The patches fray down the back of the skull instead of ending in ovals.
  for(const [x,y,u,v,w,c] of [[-.19,.9,-.2,.7,.1,ginger],[-.11,.92,-.09,.68,.09,ginger],[.09,.92,.05,.72,.1,ink],[.0,1.0,.02,.8,.05,ginger]])
    lock(b,[x,y,.04],[u,v,.04],w,c,.24,{paint:true,feather:.004})
  // One brow up. She has heard this story before.
  const brow=(points,color)=>stroke(b,points,.027,color,.2,{paint:true,feather:.004})
  brow([[-.066,.921,.4],[-.128,.952,.37],[-.2,.93,.31]],apricot)
  brow([[.062,.904,.4],[.126,.926,.37],[.2,.902,.32]],amber)
  // Muzzle, small and tidy, on a pale mask that lets the smirk show.
  b(0,.668,.45,.31,.17,.3,apricot,false,0,0,'oval',{paint:true,feather:.006})
  b.style({...short,k:.016,flow:[0,-.2,-1]})
  b(0,.735,.42,.1,.11,.14,apricot)
  for(const s of sides) b(s*.037,.694,.492,.096,.076,.134,apricot,false,s*.3,0,'oval',{k:.008})
  mouth(b,apricot)
}

function mollyBody(b) {
  b.style({...long,clump:.016,flow:[0,-.6,-1]})
  b(0,.405,-.05,.44,.4,.6,snow)
  b(0,.42,-.23,.43,.39,.36,snow)
  b(0,.425,.13,.42,.38,.34,snow)
  b(0,.29,-.05,.35,.19,.46,cream)
  aim(b,[0,.44,.1],[0,.64,.19],.32,.32,snow,'oval',{k:.05})
  const island=(x,y,z,w,h,d,color,rz=0,ry=0)=>b(x,y,z,w,h,d,color,false,rz,ry,'oval',{paint:true,feather:.008})
  island(-.07,.6,-.07,.36,.3,.2,ink,.1,.35)
  island(.07,.56,-.29,.38,.36,.24,ginger,-.2,-.2)
  // Locks of each island lie over the white, combed back and down her sides.
  fray(b,[[-.19,.6,.04],[-.21,.5,-.05],[-.2,.5,-.16]],[0,-.72,-.7],6,ink,{long:.075,wide:.055,depth:.16})
  fray(b,[[-.05,.6,-.16],[.06,.6,-.14]],[.1,0,-1],4,ink,{long:.07,wide:.2,depth:.05})
  fray(b,[[.2,.56,-.2],[.215,.45,-.28],[.2,.48,-.38]],[0,-.8,-.6],6,ginger,{long:.075,wide:.055,depth:.16})
  fray(b,[[-.12,.55,-.24],[-.11,.52,-.36]],[-.8,-.5,-.35],4,ginger,{long:.07,wide:.06,depth:.12})
  // A skirt of belly fur half hides the short legs.
  for(const s of sides) for(const [z,drop,back] of [[.03,.2,-.05],[-.07,.19,-.06],[-.17,.21,-.06],[-.29,.22,-.05]])
    lock(b,[s*.12,.42,z],[s*.225,drop,z+back],.17,snow,.15,{k:.04})
  // Fluffy breeches, so she is as good leaving as arriving.
  for(const [x,y,u,v,c] of [[0,.47,.0,.25,cream],[.085,.49,.1,.235,snow],[.165,.47,.195,.24,snow]])
    for(const s of x?sides:[1]) lock(b,[s*x,y,-.36+x*.4],[s*u,v,-.475+u*.4],.13,c,.12,{k:.026})
  // Three-tier ruff over the breast, below the collar and clear of the tag.
  for(let tier=2;tier>=0;tier--) for(let i=-3+tier%2*.5;i<=3;i++) {
    const a=i*.46, y=.44-.045*tier, out=.225-.008*tier, drop=.14+.02*Math.cos(3*i+tier)
    lock(b,[.07*Math.sin(a),y+.03,.12+.07*Math.cos(a)],[out*Math.sin(a*1.05),y-drop,.12+out*Math.cos(a)],
      .15,tier===1?snow:tier?cream:milk,.12,{k:.03,clump:.008})
  }
}

function mollyHead(b) {
  b.style({...long,clump:0,flow:[0,.1,-1]})
  b(0,.84,.225,.53,.39,.4,snow)
  b(0,.84,.21,.44,.31,.34,snow,false,0,0,'soft')
  b(0,.75,.27,.54,.3,.36,snow)
  for(const s of sides) {
    b(s*.15,.71,.32,.23,.19,.23,snow)
    const cheek=s<0?ginger:ink
    // Three staggered tufts a side, tips down, instead of one stiff wing.
    lock(b,[s*.18,.85,.22],[s*.306,.79,.13],.1,cheek,.11,{k:.014})
    lock(b,[s*.18,.81,.25],[s*.345,.728,.165],.105,cheek,.12,{k:.012})
    lock(b,[s*.18,.765,.27],[s*.322,.672,.215],.09,cheek,.11,{k:.012})
    lock(b,[s*.17,.71,.29],[s*.325,.61,.22],.13,snow,.12,{k:.02})
    lock(b,[s*.12,.67,.31],[s*.225,.545,.28],.11,cream,.1,{k:.02})
  }
  const cap=(x,y,z,w,h,d,color,rz=0)=>b(x,y,z,w,h,d,color,false,rz,0,'oval',{paint:true,feather:.008})
  // The blaze is narrow between the eyes and bends toward her own left, the
  // way a real one is never quite straight.
  cap(-.19,.89,.26,.325,.42,.7,ginger,-.22)
  cap(-.082,.875,.36,.16,.2,.3,ginger,-.3)
  cap(.203,.89,.26,.325,.42,.7,ink,.24)
  // The caps fray along the crown, beside the blaze and over the jaw.
  fray(b,[[-.05,1.0,.3],[-.02,.9,.36],[-.028,.79,.4]],[.24,-.97,0],5,ginger,{long:.085,depth:.34})
  fray(b,[[.07,1.0,.3],[.058,.9,.36],[.078,.8,.4]],[-.2,-.98,0],5,ink,{long:.08,depth:.34})
  for(const [s,c] of [[-1,ginger],[1,ink]]) {
    fray(b,[[s*.14,.735,.3],[s*.2,.73,.25],[s*.25,.745,.18]],[s*.7,-.7,0],4,c,{long:.07,wide:.045,depth:.3})
    fray(b,[[s*.075,1.0,.08],[s*.075,.88,.0],[s*.085,.79,.0]],[-s*.12,-.99,0],3,c,{long:.12,wide:.06,depth:.24})
    fray(b,[[s*.1,.74,.0],[s*.2,.77,.02]],[s*.1,-1,0],3,c,{long:.1,wide:.075,depth:.24})
  }
  // A cowlick between the ears.
  lock(b,[.02,.985,.23],[-.07,1.05,.335],.075,snow,.05,{k:.014})
  lock(b,[.0,.99,.21],[.012,1.075,.3],.07,milk,.05,{k:.014})
  lock(b,[-.01,.99,.2],[.075,1.045,.27],.065,snow,.05,{k:.014})
  // Tiny pale brows, lifted high: forever about to be reasonable.
  for(const s of sides) stroke(b,[[s*.09,.942,.4],[s*.134,.96,.37],[s*.184,.949,.34]],.025,cream,.2,{paint:true,feather:.004})
  for(const [x,c] of [[-.13,ginger],[-.045,snow],[.05,snow],[.135,ink]])lock(b,[x*.7,.79,.15],[x*1.1,.58,.0],.18,c,.11,{k:.045})
  b.style({...short,k:.02,flow:[0,-.2,-1]})
  b(0,.74,.42,.13,.12,.16,milk)
  for(const s of sides) b(s*.045,.698,.493,.116,.088,.138,milk,false,s*.26,0,'oval',{k:.008})
  mouth(b,milk)
}

export function mammal(id,stop,x,z,unlock=0) {
  if(id==='ada') return ada(stop,x,z,unlock)
  const calico=id==='molly', cat=looks[calico?'molly':'fleur']
  const {b,bone,style,actor}=figure(id,stop,x,z,0,calico?.28:.57,unlock)
  b.bone=bone; b.style=style
  if(calico)mollyBody(b)
  else fleurBody(b)
  collar(b,cat)
  if(calico)list(b)
  else ornament(b)
  for(const s of sides) for(const j of sides) {
    const px=s*.141, pz=j*.207-.052, hind=j<0
    const sock=calico?snow:apricot, coat=calico?s===j?snow:ginger:hind?s<0?ink:ginger:s<0?ginger:brown
    // Hip pivots and pad dimensions match the native planted paw solver.
    bone(hind?(s<0?'left':'right'):(s<0?'frontL':'frontR'),px,.35,pz)
    style({...short,clump:calico?.007:0,flow:[0,-1,-.1]})
    const g=calico?1.18:1
    b(px,.315,pz+(hind?.012:0),(hind?.15:.128)*g,.26,(hind?.2:.15)*g,coat,false,0,0,'oval',{k:.03})
    b(px,.215,pz-(hind?.022:.002),.098*g,.21,(hind?.115:.104)*g,coat,false,0,0,'oval',{k:.03})
    // An elbow in front and a hock behind, both a little fuller than the shin.
    b(px,hind?.2:.232,pz-(hind?.036:.018),.108*g,hind?.09:.1,(hind?.112:.116)*g,coat,false,0,0,'oval',{k:.026})
    const high=!calico&&!hind&&s>0?.055:0
    b(px,(calico?.115:.13)+high*.5,pz-(hind?.01:-.002),.088*g+high*.24,(calico?.12:.15)+high,.094*g+high*.24,sock,false,0,0,'oval',{k:.026})
    // Socks end in points, and no two are pulled up to the same height.
    const line=(calico?.168:.198)+high+.008*(s*(hind?1:-.6)+j)
    for(let k=0;k<7;k++) {
      const a=(k+.35)*Math.PI*2/7, u=px+.056*g*Math.sin(a), v=pz-(hind?.014:0)+.058*g*Math.cos(a)
      lock(b,[u,line-.07,v],[u+.006*Math.cos(k*4.1),line+.026+.013*Math.sin(k*2.4+px*20+j),v],.05*g,sock,.05,{paint:true,feather:.006})
    }
    // A soft ankle, so the foot is a boot and never a ball on a stick.
    b(px,.112,pz+.004,.124*(calico?1.08:1),.14,.142,sock,false,0,0,'oval',{k:.034})
    paw(b,px,pz,sock,calico?[blush,'#e3b9a4']:['#8d4a4a','#cf8a60'])
  }
  bone('tail',0,.424,-.365)
  style(null)
  brush(b,calico)
  bone('head',0,.568,.174)
  if(calico)mollyHead(b)
  else fleurHead(b)
  for(const s of sides) eye(b,s,cat)
  nose(b,calico?.738:.732,calico?.556:.55,calico?1.15:1)
  smile(b,cat)
  whiskers(b,cat)
  bone('lids',0,.568,.174,{parent:'head'})
  closed(b,cat)
  bone('moodSoft',0,.568,.174,{parent:'head'})
  soft(b,cat)
  bone('jaw',0,.662,.41,{parent:'head'})
  style({...short,k:.022})
  // The lip dips in the middle and lifts at the corners.
  const chin=calico?milk:apricot, wide=calico?1.12:1
  b(0,.629,.458,.078*wide,.048,.108,chin)
  for(const s of sides) b(s*.032*wide,.645,.474,.042,.032,.094,chin,false,s*.45)
  b(0,calico?.647:.65,calico?.49:.476,.036,.016,.084,'#d8687a',false,0,0,'oval',{skin:null,clump:0,detail:'gloss',fuzz:0,rough:.3})
  for(const s of sides) ear(b,s,cat)
  return actor
}
