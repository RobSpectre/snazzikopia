// Small scenes behind the shop windows and up on the roofs. Each is sculpted
// as one piece, stands on y 0 like everything in props.js, and leaves with
// its building (ASnazCity::LoadProps goes by the names window- and roof-).
import {prop,cold,metal,satin,felt,paper} from './props.js'

const up=Math.PI/2, turn=2*Math.PI, sides=[-1,1], crisp={skin:null}, gloss={skin:null,detail:'gloss',rough:.16}
const coal='#25202f', snow='#f4f2ff', cream='#fff1c9', brass='#ffb548', cherry='#c73359', steel='#c4d0e4'

// The same tools for somebody at x, y, z, turned by yaw and k times the size.
// Skins carry the name, so neighbours never melt into each other.
function at(rig,name,X,Y,Z,yaw=0,k=1) {
  const c=Math.cos(yaw), s=Math.sin(yaw)
  const b=(x,y,z,w,h,d,color,glow=false,rz=0,ry=0,shape='oval',o={})=>rig.b(X+k*(x*c+z*s),Y+k*y,Z+k*(z*c-x*s),
    w*k,h*k,d*k,color,glow,rz,ry+yaw,shape,{...o,skin:o.skin===null?null:name+(o.skin||''),k:(o.k??.022)*k,...(o.feather?{feather:o.feather*k}:{})})
  const span=([x,y,z],[u,v,t],h,d,color,shape='tube',o,glow=false)=>b((x+u)/2,(y+v)/2,(z+t)/2,Math.hypot(u-x,v-y,t-z),h,d,color,glow,
    Math.atan2(v-y,Math.hypot(u-x,t-z)),Math.atan2(z-t,u-x),shape,o)
  const post=(x,y,z,h,r,color,o,glow=false)=>b(x,y+h/2,z,h,2*r,2*r,color,glow,up,0,'tube',o)
  const rope=(points,r,color,o,glow=false)=>{
    for(let i=1;i<points.length;i++) {
      const p=points[i-1], q=points[i], L=Math.hypot(q[0]-p[0],q[1]-p[1],q[2]-p[2])+1.3*r
      b((p[0]+q[0])/2,(p[1]+q[1])/2,(p[2]+q[2])/2,L,2*r,2*r,Array.isArray(color)?color[i%color.length]:color,glow,
        Math.atan2(q[1]-p[1],Math.hypot(q[0]-p[0],q[2]-p[2])),Math.atan2(p[2]-q[2],q[0]-p[0]),'oval',o)
    }
  }
  return {b,span,post,rope}
}
const curve=(n,f)=>Array.from({length:n+1},(_,i)=>f(i/n))
const plush={k:.03,fuzz:.8,rough:.9}, down={k:.03,fuzz:.6,rough:.86}, knit={detail:'knit',fuzz:.6,rough:.92}

// ---- Birds and other staff

function eyes({b},x,y,z,s,white='#fff8ea',look=[0,0],yaw=.3) {
  for(const i of sides) {
    b(i*x,y,z,.9*s,s,.5*s,white,false,0,i*yaw,'oval',gloss)
    b(i*x*.96+look[0]*s,y+look[1]*s,z+.17*s,.52*s,.62*s,.28*s,coal,false,0,i*yaw,'oval',gloss)
    b(i*x*.96+look[0]*s-.12*s,y+look[1]*s+.17*s,z+.31*s,.19*s,.21*s,.08*s,'#fff6de',true,0,0,'oval',crisp)
  }
}

// 65 cm tall and awake.
function owl(r,coat,pale,ring,wing) {
  const {b,span}=r
  b(0,.21,0,.33,.42,.28,coat,false,0,0,'oval',down)
  b(0,.18,.1,.23,.29,.16,pale,false,0,0,'oval',{...down,paint:true,feather:.012})
  for(let n=0;n<5;n++)b((n%2-.5)*.09*(n<4?1:0),.24-.045*Math.floor(n/2)*1.4,.142,.034,.03,.02,wing,false,0,0,'oval',{...down,paint:true,feather:.006})
  b(0,.44,.01,.36,.28,.29,coat,false,0,0,'oval',down)
  for(const i of sides) {
    b(i*.078,.45,.1,.18,.19,.1,ring,false,0,i*.25,'oval',{...down,k:.012})
    span([i*.09,.54,.02],[i*.17,.66,0],.07,.1,coat,'cone',down)
    for(const n of [-1,0,1])b(i*.08+n*.03,.012,.12,.026,.03,.08,'#ff9a3c',false,0,n*.3,'oval',{skin:'feet',k:.008,rough:.5})
  }
  eyes(r,.076,.455,.142,.105,'#ffd34d')
  span([0,.43,.15],[0,.372,.2],.055,.05,'#ff9a3c','cone',{...crisp,rough:.5})
}

// ---- Beauty & Essex: what a pawn shop is left with.

function essex(rig) {
  const v=at(rig,'cloth',0,0,0), plum='#5b2446', gold='#ffc251'
  v.b(0,.035,.05,2.3,.07,.72,plum,false,0,0,'soft',{k:.02,...felt})
  v.b(.72,.16,-.06,.62,.24,.46,plum,false,0,0,'soft',{k:.02,...felt})
  v.b(-.02,.1,-.12,.6,.14,.42,plum,false,0,0,'soft',{k:.02,...felt})
  // Somebody's guitar. It still hums when the train goes under.
  const g=at(rig,'gtr',-.78,.06,.02,.12), axe={skin:'body',k:.03,detail:'gloss',rough:.2}
  g.span([-.03,.02,.02],[.03,.27,0],.4,.09,'#e2453f','oval',axe)
  g.span([.0,.2,.01],[.06,.42,-.01],.31,.085,'#e2453f','oval',axe)
  for(const i of sides)g.span([.05+i*.1,.36,-.005],[.09+i*.14,.5,-.02],.075,.075,'#e2453f','soft',axe)
  g.span([.03,.13,.05],[.075,.33,.04],.17,.02,cream,'oval',{skin:null,rough:.4})
  g.span([.065,.3,.055],[.235,.98,-.02],.062,.035,'#8b5030','box',{skin:null,rough:.5})
  g.span([.235,.97,-.02],[.275,1.13,-.035],.11,.035,'#e2453f','soft',{skin:null,detail:'gloss',rough:.2})
  for(let n=0;n<3;n++)for(const i of sides)g.b(.243+.013*n+i*.068,1.0+.05*n,-.022,.032,.026,.026,gold,false,0,0,'oval',crisp)
  for(const y of [.17,.27])g.span([.0+y*.25,y,.066],[.13+y*.25,y-.03,.066],.035,.02,coal,'soft',crisp)
  for(const i of sides)g.span([.02+i*.1,.0,.1],[.03+i*.07,.1,-.13],.03,.03,coal,'tube',crisp)
  // A brass telescope, trained on Queens.
  const t=at(rig,'tel',.02,.17,-.13,.2)
  for(const a of [.5,2.6,4.5])t.span([0,.36,0],[.2*Math.cos(a),.0,.2*Math.sin(a)],.034,.034,'#8b5030','tube',{skin:'legs',k:.01,rough:.5})
  t.b(0,.38,0,.08,.08,.08,gold,false,0,0,'oval',{skin:'knob',...metal})
  t.span([-.3,.33,-.06],[0,.47,.03],.095,.095,'#8b5030','tube',{skin:'tube',k:.008,detail:'leather',rough:.45})
  t.span([-.02,.46,.024],[.3,.61,.12],.13,.13,gold,'tube',{skin:'tube',k:.008,...metal})
  t.span([.28,.6,.114],[.34,.629,.132],.165,.165,gold,'tube',{skin:'tube',k:.008,...metal})
  t.span([.335,.626,.13],[.35,.633,.135],.13,.13,'#9be8ff','tube',gloss,true)
  t.span([-.35,.307,-.075],[-.29,.335,-.057],.07,.07,gold,'tube',{skin:'tube',k:.008,...metal})
  // Rings, for people in a hurry.
  const q=at(rig,'tray',.12,.07,.27,-.08)
  q.b(0,.045,0,.56,.09,.24,'#2b6f73',false,0,0,'soft',{k:.02,...felt})
  for(let n=0;n<4;n++) {
    const x=-.19+.127*n
    q.span([x,.125,-.012],[x,.125,.012],.1,.1,gold,'tube',{skin:'ring'+n,k:.004,...metal})
    q.b(x,.125,0,.06,.06,.06,gold,false,0,0,'oval',{skin:'ring'+n,k:.004,cut:true})
    q.b(x,.19,0,.05,.045,.045,['#ff5d7d','#7fe9ff','#9dff9f','#ffe27a'][n],true,.78,0,'box',crisp)
  }
  // The owl is stuffed. That is what it says on the tag.
  const o=at(rig,'owl',.74,.28,-.04,.35,1.08)
  owl(o,'#8b5a4a','#ffe3b8','#ffd9a3','#6b3f3c')
  for(const i of sides)o.b(i*.165,.22,-.015,.09,.33,.21,'#6b3f3c',false,i*.1,0,'oval',{...down,skin:'wing'+i})
  o.rope(curve(5,f=>[.1*Math.cos(Math.PI*(1-f)),.335-.05*Math.sin(Math.PI*f),.135+.03*Math.sin(Math.PI*f)]),.009,cherry,crisp)
  o.b(.02,.2,.2,.17,.2,.018,'#fffaf0',false,.14,0,'soft',{skin:null,rough:.6})
  for(const [y,w] of [[.24,.1],[.2,.12],[.16,.07]])o.b(.02-(y-.2)*.14,y,.213,w,.018,.01,y===.24?'#d8402f':'#5a5478',false,.14,0,'box',crisp)
}

// Forty candles would have been a fire risk.
function cake(rig) {
  const {b,post,rope}=at(rig,'',0,0,0), berry='#bf3157', teal='#427c86'
  post(0,0,0,.03,.44,brass,{skin:'plate',k:.01,...metal})
  post(0,.03,0,.27,.37,berry,{skin:'low',k:.02,rough:.6})
  post(0,.28,0,.05,.385,cream,{skin:'low',k:.015,rough:.5})
  post(0,.31,0,.2,.24,berry,{skin:'top',k:.02,rough:.6})
  post(0,.49,0,.05,.255,cream,{skin:'top',k:.015,rough:.5})
  for(let n=0;n<11;n++) {
    const a=n*turn/11, c=Math.cos(a), s=Math.sin(a)
    b(.37*c,.285-.03*(n%3),.37*s,.1,.13+.06*(n%3),.07,cream,false,0,-a+up,'oval',{skin:'low',k:.015,rough:.5})
    b(.385*c,.05,.385*s,.09,.075,.09,cream,false,0,0,'oval',{skin:'pipe',k:.012,rough:.5})
    if(n%2)b(.25*c,.495-.02*(n%3),.25*s,.08,.12,.06,cream,false,0,-a+up,'oval',{skin:'top',k:.015,rough:.5})
  }
  for(let n=0;n<7;n++)b(.17*Math.cos(n*turn/7),.555,.17*Math.sin(n*turn/7),.07,.07,.07,n%2?'#ff5d7d':'#ffd34d',false,0,0,'oval',gloss)
  for(const i of sides) {
    post(i*.56,0,.02,.03,.09,brass,{skin:'foot'+i,k:.01,...metal})
    post(i*.56,.03,.02,.36,.035,teal,{skin:null,rough:.5})
    b(i*.56,.445,.02,.065,.12,.065,'#ffe29c',true,0,0,'oval',crisp)
  }
}

// ---- Beetle House: the cake has a guest.

function beetle(rig) {
  const {b,post,span,rope}=at(rig,'',0,0,0), black='#2b2338', bone='#fff6e4', pink='#ff9aa6', band='#e8687f'
  post(0,0,0,.04,.52,'#6d4a91',{skin:'plate',k:.012,rough:.35})
  for(const [y,h,r,skin,n] of [[.04,.27,.43,'low',6],[.31,.2,.29,'top',5]]) {
    post(0,y,0,h,r,black,{skin,k:.02,rough:.55})
    for(let i=0;i<n;i++)b(0,y+h/2,0,3*r,h+.1,r*(n===6?.27:.33),bone,false,0,i*Math.PI/n,'box',{skin,paint:true,feather:.004})
    for(let i=0;i<12;i++)b(r*.99*Math.cos(i*turn/12),y+h,r*.99*Math.sin(i*turn/12),.12*r/.36,.075,.12*r/.36,'#9bffa9',false,0,0,'oval',{skin:'ice'+skin,k:.02,rough:.4})
  }
  // He was here first. He has dressed.
  const spine=f=>[.05+.16*Math.sin(f*4.6),.46+.5*f,.02-.1*Math.sin(f*3.1)+.13*f]
  const worm={skin:'worm',k:.02,rough:.42,fuzz:.15}
  for(let i=0;i<9;i++)span(spine(i/9-.03),spine((i+1)/9+.03),.17-.004*i,.17-.004*i,pink,'soft',{...worm,k:.05})
  for(let i=1;i<9;i++)span(spine(i/9-.022),spine(i/9+.022),.3,.3,band,'tube',{...worm,paint:true,feather:.006})
  const [hx,hy,hz]=spine(1)
  b(hx,hy+.05,hz+.03,.25,.24,.25,pink,false,0,0,'oval',worm)
  const face=at(rig,'face',hx,hy+.06,hz+.03,.25)
  eyes(face,.062,.035,.1,.095,'#fff8ea',[.05,-.05])
  face.b(.0,-.055,.115,.13,.06,.05,'#7a2440',false,0,0,'oval',crisp)
  for(const i of sides)face.b(i*.022,-.036,.142,.026,.026,.012,'#fffaf0',false,0,0,'box',crisp)
  for(const i of sides) {
    face.span([i*.015,-.17,.12],[i*.15,-.17,.1],.13,.06,'#d8283f','cone',{skin:'tie',k:.01,...satin})
    face.b(i*.12,-.17,.105,.05,.13,.06,'#d8283f',false,0,0,'soft',{skin:'tie',k:.02,...satin})
    face.b(i*.12,-.17,.137,.022,.022,.012,bone,false,0,0,'oval',crisp)
  }
  face.b(0,-.17,.125,.055,.065,.05,'#ff6a5e',false,0,0,'soft',{skin:'knot',...satin})
  // Two candles in the house colour.
  for(const i of sides) {
    const x=i*.8, h=i<0?.52:.38
    post(x,0,.05,.035,.13,brass,{skin:'foot'+i,k:.02,...metal})
    post(x,.03,.05,h-.18,.03,brass,{skin:'foot'+i,k:.02,...metal})
    post(x,h-.16,.05,.03,.085,brass,{skin:'foot'+i,k:.02,...metal})
    post(x,h-.14,.05,.24,.045,black,{skin:'wax'+i,k:.012,rough:.5})
    b(x+.03,h+.06,.08,.04,.1,.04,black,false,0,0,'oval',{skin:'wax'+i,k:.012,rough:.5})
    b(x,h+.175,.05,.08,.16,.08,'#9bffa9',true,0,0,'oval',crisp)
    b(x,h+.155,.075,.04,.075,.04,'#f4ffe0',true,0,0,'oval',crisp)
  }
}

// ---- Night Owl: last orders were at noon.

function nightOwl(rig) {
  const v=at(rig,'bar',0,0,0), oak='#a8593c', dark='#6b3436', blue='#4666b8'
  v.b(0,.21,.16,1.5,.42,.26,oak,false,0,0,'soft',{k:.015,rough:.5})
  for(const x of [-.5,0,.5])v.b(x,.22,.292,.4,.28,.03,dark,false,0,0,'soft',{skin:'panel',k:.01,rough:.5})
  v.b(0,.44,.17,1.64,.055,.37,'#ffcf86',false,0,0,'soft',{skin:'top',k:.012,detail:'gloss',rough:.25})
  v.span([-.74,.09,.35],[.74,.09,.35],.03,.03,brass,'tube',{skin:'rail',k:.01,...metal})
  for(const x of [-.6,.6])v.b(x,.09,.32,.035,.035,.08,brass,false,0,0,'oval',{skin:'rail',k:.01,...metal})
  // The barman, in what he had on.
  const o=at(rig,'owl',-.06,.18,-.12,.18,1.3)
  owl(o,'#7b6bb0','#ffe9cf','#fff1dc','#5a4c93')
  const cap={skin:'cap',k:.02,...felt}
  o.b(0,.565,-.005,.33,.1,.29,'#fff6ea',false,0,0,'oval',{skin:'cuff',...cold})
  o.span([0,.56,-.01],[.05,.74,-.03],.29,.27,blue,'soft',{...cap,k:.05})
  o.span([.04,.72,-.03],[.2,.78,-.01],.16,.16,blue,'soft',{...cap,k:.05})
  o.span([.19,.78,-.01],[.29,.62,.03],.1,.1,blue,'soft',{...cap,k:.05})
  o.b(.3,.56,.035,.11,.11,.11,'#ffe27a',true,0,0,'oval',crisp)
  for(const [x,y,z] of [[-.08,.62,.125],[.05,.67,.115],[.13,.74,.075]])o.b(x,y,z,.045,.045,.02,'#ffe27a',true,.78,0,'box',crisp)
  // One thimble, very clean.
  o.span([-.15,.3,.02],[-.1,.33,.22],.12,.09,'#5a4c93','soft',{...down,skin:'wl'})
  o.span([.15,.3,.02],[.09,.36,.23],.12,.09,'#5a4c93','soft',{...down,skin:'wr'})
  o.b(-.07,.355,.25,.13,.09,.09,'#fff6ea',false,.4,0,'soft',{skin:'cloth',k:.03,...felt})
  o.span([.02,.34,.26],[.04,.43,.26],.085,.085,steel,'tube',{skin:'thimble',k:.012,...metal})
  o.b(.042,.432,.26,.08,.05,.08,steel,false,0,0,'oval',{skin:'thimble',k:.012,...metal})
  // The rest of the glassware.
  for(const [x,h] of [[.42,.075],[.54,.085],[.66,.07]]) {
    v.post(x,.465,.17,h,.042,steel,{skin:'t'+x,k:.012,...metal})
    v.b(x,.465+h,.17,.078,.05,.078,steel,false,0,0,'oval',{skin:'t'+x,k:.012,...metal})
  }
  for(const [x,h,c] of [[-.68,.2,'#4fae7b'],[-.55,.26,'#d8683f'],[-.42,.17,'#4aa8c4']]) {
    v.post(x,.465,.16,h*.62,.05,c,{skin:'b'+x,k:.03,detail:'gloss',rough:.18})
    v.post(x,.465+h*.5,.16,h*.5,.02,c,{skin:'b'+x,k:.03,detail:'gloss',rough:.18})
    v.b(x,.465+h*.32,.206,.07,.06,.012,cream,false,0,0,'soft',crisp)
  }
}

// ---- Up on the roofs. The camera looks from the south-east, so everybody
// faces it, and the joke has to work from across the street.

// 33 cm of pigeon. `look` turns the head.
function pigeon(r,color,look=0,sit=false) {
  const {b,span}=r, neck='#4fae9b', plume={k:.03,fuzz:.6,rough:.86}, y=sit?.13:.17
  b(0,y,-.02,.2,.19,.28,color,false,0,0,'oval',plume)
  span([0,y,-.1],[0,y-.02,-.25],.05,.12,'#5a6685','soft',plume)
  span([0,y+.04,.07],[0,y+.15,.1],.12,.12,neck,'tube',{...plume,k:.035})
  const s=Math.sin(look), c=Math.cos(look), hx=.02*s, hz=.1+.015*c
  b(hx,y+.19,hz,.14,.13,.14,'#7187a8',false,0,look,'oval',{...plume,k:.014})
  span([hx+.05*s,y+.18,hz+.05*c],[hx+.12*s,y+.165,hz+.12*c],.035,.035,'#ffc9a8','cone',crisp)
  for(const i of sides) {
    const ex=hx+i*.056*c+.035*s, ez=hz-i*.056*s+.035*c
    b(ex,y+.2,ez,.05,.056,.05,'#ff9a3c',false,0,look,'oval',gloss)
    b(ex+i*.012*c+.012*s,y+.2,ez-i*.012*s+.012*c,.034,.038,.034,coal,false,0,look,'oval',gloss)
    b(i*.095,y+.01,-.03,.05,.13,.24,'#8a9cba',false,0,0,'oval',{...plume,skin:'w'+i})
    if(!sit)span([i*.04,.09,.01],[i*.045,.0,.03],.02,.02,'#ff7d6e','tube',crisp)
  }
}

function loft(rig) {
  const blue='#2f6f8f', dark='#1d3f58', trim='#ffe2a0', {b,span}=at(rig,'',0,0,0)
  const paint={skin:'house',k:.012,rough:.6}
  for(const x of [-.72,.72])for(const z of [-.5,.02])span([x,-.02,z],[x,.42,z],.09,.09,'#8b5030','box',{skin:'legs',k:.01})
  b(0,.82,-.24,1.76,.86,.72,blue,false,0,0,'box',paint)
  b(0,.41,-.2,1.9,.07,.9,trim,false,0,0,'box',{skin:'floor',k:.01,rough:.6})
  for(let n=0;n<7;n++)b(-.76+n*.253,.82,.123,.012,.82,.02,dark,false,0,0,'box',{skin:'house',paint:true,feather:.003})
  // A pitched roof under the week's snow.
  for(const i of sides)b(0,1.33,-.24+i*.23,1.98,.06,.56,'#d9604f',false,0,0,'box',{skin:'roof'+i,k:.01})
  b(0,1.41,-.24,1.96,.2,.98,snow,false,0,0,'soft',{...cold,skin:'snow',k:.07})
  // Five round doors with a perch each.
  const doors=[[-.58,1.0],[0,1.0],[.58,1.0],[-.3,.64],[.3,.64]]
  for(const [n,[x,y]] of doors.entries()) {
    span([x,y,.1],[x,y,.15],.3,.3,trim,'tube',{skin:'ring'+n,k:.008,rough:.5})
    span([x,y,.12],[x,y,.158],.225,.225,n===3?'#ffb45e':dark,'tube',crisp,n===3)
    if(n!==1)span([x,y-.16,.12],[x,y-.16,.3],.03,.03,'#8b5030','tube',crisp)
  }
  // Everybody is looking at the new one. He says he has always been here.
  const grey=['#93a5c2','#a9b3cc','#8291b5','#b7c0d4']
  for(const [n,[x,y,z,look,yaw,k,sit]] of [[-.66,1.5,-.18,1.1,.25,1.25],[-.3,1.5,-.16,1.15,.2,1.3],[.62,1.5,-.18,-.95,-.05,1.25],
    [-.58,.86,.2,.75,.3,1.1,true],[.3,.5,.22,-.35,.2,1.15,true],[-.34,.02,.52,.6,.4,1.35]].entries())pigeon(at(rig,'p'+n,x,y,z,yaw,k),grey[n%4],look,sit)
  const p=at(rig,'polly',.18,1.5,-.14,.35,1.45), green={k:.03,fuzz:.55,rough:.8}
  p.b(0,.2,-.01,.19,.29,.2,'#3fc06a',false,0,0,'oval',green)
  p.b(0,.19,.07,.13,.2,.1,'#ffd34d',false,0,0,'oval',{...green,paint:true,feather:.012})
  p.b(0,.37,.02,.18,.17,.18,'#ff4d5e',false,0,0,'oval',{...green,k:.02})
  p.span([0,.1,-.08],[0,-.12,-.17],.05,.1,'#2f7fd6','soft',{...green,skin:'tail'})
  for(const i of sides) {
    p.b(i*.052,.385,.09,.066,.07,.034,'#fffaf0',false,0,i*.4,'oval',gloss)
    p.b(i*.05,.385,.107,.03,.036,.018,coal,false,0,i*.4,'oval',gloss)
    p.b(i*.1,.21,-.02,.05,.23,.15,i<0?'#2f9f58':'#2f7fd6',false,i*.1,0,'oval',{...green,skin:'w'+i})
    p.span([i*.04,.06,.02],[i*.045,.0,.03],.024,.024,coal,'tube',crisp)
  }
  p.span([0,.36,.1],[0,.325,.165],.07,.06,'#fff1c9','cone',{skin:null,rough:.35})
  for(let n=0;n<3;n++)p.span([0,.44,-.01],[0,.56-.02*n,-.06-.04*n],.03,.05,['#ffd34d','#ff8a4a','#ff4d5e'][n],'lock',{...green,skin:'crest'})
}

// He has a towel down since October.
function sunbather(rig) {
  const w=at(rig,'chair',-.12,0,-.1,.62), beam={skin:null,rough:.55}, wood='#c98450'
  for(const i of sides) {
    w.span([i*.46,.0,-.62],[i*.46,.42,.66],.05,.05,wood,'box',beam)
    w.span([i*.42,.0,.42],[i*.42,1.12,-.52],.05,.05,wood,'box',beam)
  }
  w.span([-.46,1.1,-.5],[.46,1.1,-.5],.05,.05,wood,'tube',beam)
  w.span([-.46,.4,.64],[.46,.4,.64],.05,.05,wood,'tube',beam)
  // Striped canvas with a good deal of cat in it.
  const canvas={skin:'canvas',k:.02,fuzz:.3,rough:.85}, sag=[[1.09,-.5],[.62,-.24],[.36,.08],[.4,.64]]
  for(let n=0;n<3;n++)w.span([0,...sag[n]],[0,...sag[n+1]],.045,.82,cream,'soft',canvas)
  for(const x of [-.27,0,.27])w.b(x,.7,0,.13,1.6,2,'#ff6f61',false,0,0,'box',{...canvas,paint:true,feather:.004})
  const fur='#ff9f45', pale='#fff0d6', stripe='#d9682c', c=at(rig,'cat',-.12,0,-.1,.62)
  c.b(0,.66,.08,.84,.52,.72,fur,false,0,0,'oval',plush)
  c.b(0,.76,.2,.56,.42,.56,pale,false,0,0,'oval',{...plush,paint:true,feather:.03})
  for(const i of sides)for(let n=0;n<3;n++)c.b(i*.4,.72,-.08+n*.13,.2,.4,.045,stripe,false,i*.5,0,'oval',{...plush,paint:true,feather:.01})
  c.b(0,1.08,-.26,.56,.44,.42,fur,false,0,0,'oval',plush)
  for(const i of sides) {
    c.span([i*.17,1.22,-.28],[i*.25,1.42,-.3],.13,.2,fur,'cone',{...plush,k:.02})
    c.b(i*.21,1.32,-.225,.07,.11,.05,'#ff9db4',false,-i*.3,0,'oval',{...plush,paint:true,feather:.01})
    c.b(i*.085,1.0,-.075,.18,.13,.14,pale,false,0,0,'oval',{...plush,k:.02})
    // Paws behind the head, feet in the air.
    c.span([i*.34,.9,-.14],[i*.46,1.1,-.3],.16,.16,fur,'soft',plush)
    c.span([i*.45,1.08,-.3],[i*.27,1.18,-.42],.15,.15,fur,'soft',plush)
    c.span([i*.27,.56,.36],[i*.3,.72,.66],.2,.22,fur,'soft',plush)
    c.b(i*.3,.77,.7,.21,.22,.12,pale,false,0,0,'oval',{...plush,skin:'foot'+i})
    c.b(i*.3,.75,.765,.09,.08,.03,'#ff9db4',false,0,0,'oval',crisp)
    for(const n of [-1,0,1])c.b(i*.3+n*.058,.835-.01*Math.abs(n),.755,.042,.045,.03,'#ff9db4',false,0,0,'oval',crisp)
    // Very good sunglasses.
    c.b(i*.125,1.12,-.055,.22,.155,.05,'#1c1830',false,-i*.12,i*.22,'soft',{skin:'shades',k:.012,detail:'gloss',rough:.1})
    c.b(i*.125-.045,1.15,-.028,.06,.022,.012,'#dff4ff',true,.6,0,'oval',crisp)
    for(const h of [0,.04])c.span([i*.12,.99+h*.4,-.02],[i*.34,.96+h*2,-.07],.012,.012,cream,'tube',crisp)
  }
  c.b(0,1.16,-.05,.12,.04,.05,'#1c1830',false,0,0,'soft',{skin:'shades',k:.012,detail:'gloss',rough:.1})
  c.b(0,1.035,.0,.07,.05,.05,'#ff7f96',false,0,0,'oval',gloss)
  for(let n=0;n<5;n++)c.span([.36+.05*n,.5-.1*n,.12+.02*n],[.42+.05*n,.4-.08*n,.14+.02*n],.14,.14,n%2?stripe:fur,'soft',{...plush,skin:'tail'})
  // The lamp from the diner downstairs, which has been asking about it.
  const l=at(rig,'lamp',-.78,0,-.52,.62), iron={skin:null,rough:.4}
  l.post(0,0,0,.06,.2,'#3d3a5c',iron)
  l.rope(curve(10,f=>[.62*f*f,.04+1.62*Math.sin(f*2.0)/Math.sin(1.57),.1*f]),.026,'#3d3a5c',{skin:'pole',k:.01,rough:.4})
  l.span([.6,1.62,.1],[.72,1.36,.16],.2,.2,'#d8283f','tube',{skin:'hood',k:.03,rough:.35})
  l.span([.66,1.5,.13],[.76,1.28,.18],.4,.4,'#d8283f','cone',{skin:'hood',k:.03,rough:.35})
  l.b(.735,1.33,.17,.26,.15,.26,'#ff5a36',true,-.4,0,'oval',crisp)
  // Something cold, for later.
  w.post(.66,0,.3,.3,.13,'#8b5030',{skin:'stool',rough:.6})
  w.post(.66,.3,.3,.17,.055,'#ffd34d',{skin:null,detail:'gloss',rough:.12})
  w.span([.66,.42,.3],[.73,.62,.3],.018,.018,'#ff4d5e','tube',crisp)
  w.b(.6,.48,.32,.09,.06,.02,'#ff4d5e',false,.6,0,'cone',crisp)
}

// A metre of goblin. `cheer` holds something up, otherwise the hands are on
// the cheeks, where the hands go.
function goblin(r,skin,apron,dismay) {
  const {b,span}=r, hide={k:.03,fuzz:.25,rough:.65}, ink='#1f2a22'
  for(const i of sides) {
    span([i*.09,.26,0],[i*.11,.07,.01],.12,.12,'#5a4636','soft',{skin:'legs',k:.02})
    b(i*.12,.05,.05,.17,.1,.25,'#4a3a4f',false,0,i*.2,'soft',{skin:'boot'+i,rough:.5})
  }
  b(0,.38,0,.36,.34,.28,'#6d4a91',false,0,0,'oval',{skin:'shirt',k:.03,...knit})
  b(0,.35,.1,.27,.3,.13,apron,false,0,0,'soft',{skin:'apron',k:.02,...felt})
  b(0,.73,0,.5,.42,.4,skin,false,0,0,'oval',hide)
  for(const i of sides) {
    span([i*.2,.76,-.02],[i*.56,.86-(dismay?.16:0),-.06],.2,.08,skin,'lock',{...hide,k:.03})
    span([i*.24,.77,.01],[i*.46,.84-(dismay?.12:0),-.02],.1,.05,'#ff9fb0','lock',{...hide,paint:true,feather:.01})
    b(i*.11,.8,.155,.16,dismay?.19:.15,.09,'#fff6cf',false,0,i*.3,'oval',gloss)
    b(i*.1,.795,.196,dismay?.05:.075,dismay?.06:.09,.03,ink,false,0,i*.3,'oval',gloss)
    b(i*.1-.018,.82,.212,.024,.024,.01,'#fffdf2',true,0,0,'oval',crisp)
    span([i*.04,dismay?.95:.9,.17],[i*.2,dismay?.92:.93,.13],.035,.05,ink,'lock',{skin:null,rough:.7})
    b(i*.17,.66,.14,.1,.07,.06,'#ff9f7a',false,0,0,'oval',{...hide,paint:true,feather:.03})
  }
  b(0,.69,.22,.13,.12,.15,skin,false,0,0,'oval',{...hide,k:.025})
  if(dismay)b(0,.585,.165,.12,.13,.07,'#5b2038',false,0,0,'oval',crisp)
  else {
    b(0,.6,.16,.25,.09,.08,'#5b2038',false,0,0,'oval',crisp)
    b(0,.625,.195,.19,.035,.02,'#fffaf0',false,0,0,'soft',crisp)
  }
  for(const n of [-1,0,1])span([n*.05,.9,-.02],[n*.1,1.06-.03*Math.abs(n),-.04],.06,.06,ink,'cone',{skin:'hair',k:.02})
  for(const i of sides) {
    const arm={skin:'arm'+i,k:.03,fuzz:.25,rough:.65}, hand=dismay?[i*.24,.68,.13]:i>0?[.36,.62,.2]:[-.3,.38,.16]
    const elbow=dismay?[i*.36,.5,.08]:i>0?[.33,.44,.12]:[-.33,.45,-.02]
    span([i*.17,.48,0],elbow,.12,.12,'#6d4a91','soft',{...knit,skin:'sleeve'+i,k:.03})
    span(elbow,hand,.1,.1,skin,'soft',arm)
    b(...hand,.13,.14,.11,skin,false,0,0,'oval',arm)
  }
}

function barbecue(rig) {
  const {b,post,span,rope}=at(rig,'',0,0,0)
  // The kettle, lid leaning against it, everything inside doing too well.
  for(const a of [.6,2.7,4.8])span([.05+.12*Math.cos(a),.42,.05+.12*Math.sin(a)],[.05+.3*Math.cos(a),0,.05+.3*Math.sin(a)],.04,.04,steel,'tube',{skin:null,...metal})
  b(.05,.5,.05,.7,.42,.7,'#2e2a45',false,0,0,'oval',{skin:'kettle',k:.01,detail:'gloss',rough:.2})
  b(.05,.77,.05,1,.3,1,coal,false,0,0,'box',{skin:'kettle',k:.01,cut:true})
  rope(curve(16,f=>[.05+.335*Math.cos(f*turn),.62,.05+.335*Math.sin(f*turn)]),.022,steel,{skin:'rim',k:.006,...metal})
  b(.05,.6,.05,.6,.07,.6,'#ff6a2a',true,0,0,'oval',crisp)
  for(let n=-2;n<=2;n++)span([.05+n*.11,.635,-.22],[.05+n*.11,.635,.32],.016,.016,'#3d3a5c','tube',crisp)
  for(const [x,z,a] of [[-.08,-.02,.4],[.08,.12,-.3],[.17,-.1,.8]])b(x,.665,z,.2,.065,.07,'#c9573a',false,0,a,'soft',{skin:null,rough:.35})
  // One goblin with a marshmallow. One goblin with an opinion.
  goblin(at(rig,'ga',-.62,0,.02,.72,1.12),'#8fd05a','#ff6f8d',false)
  goblin(at(rig,'gb',.76,0,-.32,.42,1.0),'#5fbf8a','#ffd34d',true)
  const hand=[-.18,.7,-.09], tip=[.26,1.18,.3]
  span([-.3,.6,-.13],tip,.026,.026,'#a8683e','tube',crisp)
  const [x,y,z]=tip
  b(x,y+.02,z,.18,.21,.18,'#2a2026',false,.2,0,'soft',{skin:null,rough:.95})
  for(const [u,v,w,h,c] of [[0,.2,.3,.44,'#ff7a22'],[-.08,.14,.17,.3,'#ff9a2c'],[.09,.15,.16,.28,'#ff5a26'],[0,.15,.17,.28,'#ffe27a']])
    b(x+u,y+v,z+(c==='#ffe27a'?.06:0),w,h,.18,c,true,0,0,'oval',crisp)
  b(x+.03,y+.45,z,.1,.2,.09,'#ff9a2c',true,.2,0,'oval',crisp)
  // The bag it came in, and what is left to go wrong.
  b(.3,.12,.62,.26,.24,.17,'#6fb7ff',false,0,.4,'soft',{skin:'bag',k:.03,rough:.35})
  for(const [u,v,w] of [[.24,.25,.62],[.34,.26,.6],[.3,.29,.65],[.52,.05,.7]])b(u,v,w,.09,.09,.09,'#fffaf4',false,.3,.4,'soft',{skin:null,...felt})
}

// Alternate side parking applies to everybody.
function sleigh(rig) {
  const {b,post,span,rope}=at(rig,'',0,0,0), paint='#d8283f', deep='#9d1d3b', gold='#ffc251', hull={skin:'hull',k:.05,detail:'gloss',rough:.24}
  for(const z of [-.36,.36]) {
    rope([[-.98,.1,z],[-.6,.05,z],[0,.045,z],[.55,.05,z],[.86,.1,z],[1.02,.26,z],[1.0,.42,z],[.88,.44,z]],.036,gold,{skin:'run'+z,k:.02,...metal})
    for(const x of [-.5,.36])span([x,.05,z],[x+.04,.36,z*.8],.045,.045,gold,'tube',{skin:'run'+z,k:.02,...metal})
  }
  b(-.02,.42,0,1.46,.22,.72,paint,false,0,0,'soft',hull)
  b(-.6,.74,0,.3,.72,.76,paint,false,.18,0,'soft',hull)
  b(.68,.62,0,.26,.5,.7,paint,false,-.35,0,'soft',hull)
  b(-.1,.56,0,.95,.3,.7,paint,false,0,0,'soft',hull)
  b(.02,.72,0,.98,.34,.5,deep,false,0,0,'soft',{...hull,cut:true,k:.03})
  rope(curve(9,f=>[-.78+1.62*f,1.1-.98*f+.78*f*f,.37]),.026,gold,{skin:'trimA',k:.01,...metal})
  rope(curve(5,f=>[.5*Math.cos(f*4.2)*(1-f)*.36-.1,.5+.16*Math.sin(f*4.2)*(1-f),.375]),.022,gold,{skin:'trimB',k:.01,...metal})
  b(-.34,.56,0,.4,.16,.52,'#7a3a8a',false,0,0,'soft',{skin:'seat',k:.03,...felt})
  for(const [x,z,w] of [[-.68,-.1,.26],[-.62,.18,.22],[.72,.02,.24]])b(x,x<0?1.12:.87,z,.24,.1,w,snow,false,0,0,'oval',{...cold,skin:'sn'+x})
  // The clamp. It is very yellow, so that nobody can say they missed it.
  const yellow='#ffd42e', c=at(rig,'clamp',.62,.13,.44)
  c.b(0,.06,.04,.46,.4,.1,yellow,false,0,0,'soft',{k:.03,rough:.35})
  c.b(0,.06,.1,.2,.2,.1,coal,false,.78,0,'soft',{skin:'lock',k:.02,rough:.3})
  c.b(0,.06,.155,.1,.1,.03,'#ff4d3d',true,0,0,'oval',crisp)
  for(const i of sides)c.b(i*.15,.06,.095,.05,.42,.012,coal,false,-.5,0,'box',crisp)
  c.span([-.2,-.08,0],[-.38,-.1,-.05],.09,.09,yellow,'soft',{k:.03,rough:.35})
  c.span([.2,.2,0],[.34,.28,-.05],.09,.09,yellow,'soft',{k:.03,rough:.35})
  // The ticket, tucked under the reins, and its author.
  rope(curve(8,f=>[.6-.7*f,.86-.16*Math.sin(f*Math.PI),.2-.1*f]),.018,'#8b5030',crisp)
  const t=at(rig,'ticket',.4,.84,.24,.5)
  t.b(0,.06,0,.36,.46,.02,'#fff4a8',false,.16,0,'box',{skin:null,rough:.6})
  t.b(-.025,.22,.013,.3,.09,.012,'#e2453f',false,.16,0,'box',crisp)
  for(let n=0;n<3;n++)t.b(-.008+.012*n,.11-.075*n,.013,[.26,.2,.24][n],.026,.012,'#3d3a5c',false,.16,0,'box',crisp)
  const w=at(rig,'warden',-.2,.64,.04,.62,1.75)
  pigeon(w,'#93a5c2',.35,true)
  const blue={skin:'cap',k:.012,rough:.5}
  w.b(.01,.405,.1,.15,.075,.15,'#2c4f8c',false,0,0,'oval',blue)
  w.b(.01,.38,.1,.13,.05,.13,'#2c4f8c',false,0,0,'oval',blue)
  w.b(.035,.372,.175,.11,.018,.07,coal,false,0,.35,'oval',{skin:null,rough:.25})
  w.b(.035,.405,.172,.035,.035,.02,gold,false,0,.35,'oval',crisp)
  w.b(.12,.17,.15,.1,.13,.02,'#fffaf0',false,-.2,.4,'box',crisp)
  w.span([.13,.2,.17],[.16,.3,.2],.016,.016,'#ff9a3c','tube',crisp)
}

// Nobody has answered yet. He is on hold.
function dish(rig) {
  const {b,span}=at(rig,'',0,0,0), wire={skin:null,...metal}, X=-.45, Z=-.2
  const k=at(rig,'cart',X,0,Z,.35)
  // A supermarket's cart. Single bars, not sculpted wire, which melts at this size.
  for(const x of [-.34,.34])for(const z of [-.24,.24]) {
    k.span([x,.06,z-.02],[x,.06,z+.02],.12,.12,coal,'tube',{skin:null,rough:.8})
    k.span([x,.08,z],[x*1.05,.78,z*1.12],.045,.045,steel,'tube',wire)
  }
  for(const y of [.55,.78])for(const i of sides) {
    k.span([-.37,y,i*.27],[.37,y,i*.27],.042,.042,steel,'tube',wire)
    k.span([i*.36,y,-.27],[i*.36,y,.27],.042,.042,steel,'tube',wire)
  }
  for(const n of [-1,0,1])k.span([n*.17,.3,.27],[n*.17,.78,.27],.032,.032,steel,'tube',wire)
  k.b(0,.31,0,.74,.05,.54,steel,false,0,0,'box',wire)
  for(const i of sides)k.span([-.36,.76,i*.25],[-.46,.88,i*.25],.04,.04,steel,'tube',wire)
  k.span([-.46,.88,.3],[-.46,.88,-.3],.055,.055,'#e2453f','tube',{skin:null,rough:.4})
  // Radio parts, a car battery and a toaster.
  k.b(-.1,.46,.03,.36,.28,.34,'#3d6fb0',false,0,.1,'soft',{skin:'box',k:.02,rough:.4})
  for(const n of [0,1,2])k.b(-.2+.1*n,.5,.21,.05,.05,.03,['#ff5d5d','#ffd34d','#7dff9a'][n],true,0,.1,'oval',crisp)
  k.b(.2,.43,.0,.2,.22,.32,'#e8b06a',false,0,-.1,'soft',{skin:'toast',k:.03,rough:.3})
  // The dish. A wok, a lot of foil, and belief.
  const c=[X+.02,1.18,Z+.02], aim=[.42,.62,.66], far=t=>c.map((v,i)=>v+aim[i]*t)
  span(far(-.12),far(.03),.4,.4,steel,'tube',{skin:'dish',k:.05,...metal})
  span(far(-.02),far(.2),1.12,1.12,'#a9b8d4','oval',{skin:'dish',k:.02,...metal})
  span(far(.09),far(.42),1.0,1.0,'#bccae2','oval',{skin:'dish',k:.012,cut:true,...metal})
  for(let n=0;n<9;n++) {
    const a=n*turn/9, u=[.843,0,-.537], v=[-.333,.785,-.523]
    const p=[0,1,2].map(i=>far(.115)[i]+.5*(u[i]*Math.cos(a)+v[i]*Math.sin(a)))
    b(...p,.17,.13,.15,n%2?'#d3def0':'#93a3c4',false,a,a,'oval',{skin:'dish',k:.03,...metal})
  }
  span([X,.32,Z],far(-.02),.1,.1,'#8b5030','tube',crisp)
  span(far(.08),far(.5),.03,.03,steel,'tube',crisp)
  b(...far(.52),.13,.13,.13,'#7dff9a',true,0,0,'oval',crisp)
  // The operator.
  const r=at(rig,'coon',.5,0,.16,.62,1.12), fur='#8d86a6', pale='#efe6f2', mask='#3a3350', y=.66
  r.b(0,.27,0,.42,.5,.36,fur,false,0,0,'oval',plush)
  r.b(0,.27,.12,.28,.36,.18,pale,false,0,0,'oval',{...plush,paint:true,feather:.02})
  r.b(0,y,.02,.48,.38,.38,fur,false,0,0,'oval',plush)
  r.b(0,y-.07,.19,.18,.13,.16,pale,false,0,0,'oval',{...plush,k:.02})
  r.b(0,y-.03,.275,.07,.05,.045,coal,false,0,0,'oval',gloss)
  r.b(0,y-.115,.25,.05,.045,.03,'#7a2440',false,0,0,'oval',crisp)
  for(const i of sides) {
    r.b(i*.19,y-.07,.06,.16,.15,.18,pale,false,i*-.35,0,'oval',plush)
    r.b(i*.12,y+.01,.17,.23,.155,.14,mask,false,-i*.42,0,'oval',{...plush,paint:true,feather:.012})
    r.b(i*.18,y+.17,-.02,.14,.16,.07,fur,false,i*-.35,0,'oval',plush)
    r.b(i*.11,.03,.16,.16,.1,.26,mask,false,0,i*.25,'oval',{skin:'foot'+i,fuzz:.4})
    // Headphones he found, or was found with.
    r.span([i*.215,y,.01],[i*.29,y,.01],.23,.23,'#ff5d7d','tube',{skin:'cup'+i,k:.02,rough:.35})
    r.span([i*.28,y,.01],[i*.31,y,.01],.13,.13,'#ffe29c','tube',crisp)
  }
  eyes(r,.105,y+.022,.185,.085,'#fff8ea',[.1,.12])
  r.rope(curve(9,f=>[.27*Math.cos(f*Math.PI),y+.02+.24*Math.sin(f*Math.PI),0]),.028,'#ff5d7d',{skin:'band',k:.012,rough:.35})
  r.span([.2,.38,.04],[.33,.36,.18],.13,.13,fur,'soft',{...plush,skin:'armr'})
  r.span([.33,.36,.18],[.17,.5,.3],.11,.11,mask,'soft',{...plush,skin:'armr'})
  r.span([-.2,.38,.04],[-.36,.56,.12],.13,.13,fur,'soft',{...plush,skin:'arml'})
  r.b(-.38,.6,.13,.12,.12,.1,mask,false,0,0,'oval',{...plush,skin:'arml'})
  // The microphone end of a very old telephone.
  r.span([.1,.5,.36],[.28,.55,.3],.06,.06,'#ff9a3c','soft',{skin:'phone',k:.02,rough:.3})
  r.span([.1,.5,.36],[.08,.55,.33],.11,.11,'#ff9a3c','soft',{skin:'phone',k:.02,rough:.3})
  r.span([.28,.55,.3],[.27,.61,.27],.11,.11,'#ff9a3c','soft',{skin:'phone',k:.02,rough:.3})
  for(let n=0;n<5;n++)r.span([-.12-.07*n,.1+.012*n*n,-.2-.045*n],[-.2-.07*n,.115+.012*(n+1)**2,-.24-.045*n],.17-.012*n,.17-.012*n,n%2?mask:fur,'soft',{...plush,skin:'tail',k:.012})
  // Green bulbs, because space means go.
  const line=curve(9,f=>[-1.02+2.06*f,1.5-.4*Math.sin(f*Math.PI)-.1*f,-.78])
  for(const [x,h] of [[-1.02,1.56],[1.04,1.46]])span([x,-.02,-.78],[x,h,-.78],.055,.055,'#8b5030','tube',crisp)
  for(let n=1;n<=9;n++)span(line[n-1],line[n],.032,.032,'#1b574c','tube',crisp)
  for(let n=1;n<9;n++)b(line[n][0],line[n][1]-.055,line[n][2],.085,.115,.085,'#7dff9a',true,0,0,'oval',crisp)
}

// ---- The subway steps

// He has a slice and a train to catch. Under 25 cm, going down.
function rat(rig) {
  const {b,span}=at(rig,'',0,0,0), fur='#7d7690', pink='#ff9db4', soft={k:.02,fuzz:.7,rough:.88}
  b(0,.075,-.06,.13,.13,.21,fur,false,0,0,'oval',soft)
  b(0,.105,.055,.1,.095,.12,fur,false,0,0,'oval',soft)
  span([0,.1,.1],[0,.09,.15],.05,.05,'#a49cb4','soft',soft)
  b(0,.093,.158,.022,.02,.02,pink,false,0,0,'oval',crisp)
  for(const i of sides) {
    b(i*.048,.165,.03,.062,.066,.022,fur,false,0,0,'oval',{...soft,k:.01})
    b(i*.048,.165,.041,.04,.045,.012,pink,false,0,0,'oval',{...soft,paint:true,feather:.006})
    b(i*.03,.125,.105,.022,.026,.018,coal,false,0,i*.4,'oval',gloss)
    b(i*.05,.012,-.02,.03,.024,.05,pink,false,0,0,'oval',crisp)
  }
  for(let n=0;n<5;n++)span([.05*Math.sin(n),.04+.012*n,-.15-.045*n],[.05*Math.sin(n+1),.052+.012*n,-.195-.045*n],.022,.022,pink,'soft',{skin:'tail',k:.01,rough:.6})
  // The slice is bigger than he is. That has never stopped anybody.
  for(const [z,w] of [[.15,.05],[.2,.12],[.26,.19],[.32,.26]])b(0,.05+(z-.15)*.12,z,w,.022,.085,'#ffcf5a',false,0,0,'soft',{skin:'slice',k:.016,rough:.45})
  b(0,.085,.365,.3,.045,.05,'#d9924a',false,0,0,'soft',{skin:null,rough:.8})
  for(const [x,z] of [[-.05,.3],[.055,.27],[.0,.22]])b(x,.066+(z-.15)*.12,z,.052,.014,.052,'#d8402f',false,0,0,'oval',crisp)
}

// ---- The other half of the shop windows

// October came in last week and will not leave. Somebody gave them hats.
function pumpkins(rig) {
  const {b}=at(rig,'',0,0,0)
  b(0,.03,0,2.1,.06,.7,'#3a2350',false,0,0,'soft',{skin:'cloth',k:.02,...felt})
  for(const [n,[x,z,k,yaw,c]] of [[-.66,.02,1,.3,'#ff8a2c'],[.05,-.06,1.28,.05,'#ff7a24'],[.7,.06,.86,-.1,'#ffa040']].entries()) {
    const p=at(rig,'p'+n,x,.05,z,yaw,k), rind={skin:'rind',k:.03,rough:.5}
    for(let i=0;i<7;i++) {
      const a=i*turn/7+.45
      p.b(.12*Math.sin(a),.19,.12*Math.cos(a),.27,.36,.27,c,false,0,0,'oval',rind)
    }
    // Lit from inside, and pleased about it.
    for(const i of sides) {
      p.b(i*.09,.24,.232,.085,n===1?.1:.05,.05,'#ffe27a',true,n===1?0:i*-.25,i*.3,'oval',crisp)
      p.b(i*.09,.115,.236,.06,.045,.04,'#ffe27a',true,i*.75,i*.3,'soft',crisp)
    }
    p.b(0,.1,.252,.16,.05,.04,'#ffe27a',true,0,0,'soft',crisp)
    if(n!==2)p.b(.035,.122,.268,.035,.03,.02,c,false,0,0,'box',crisp)
    const hat={skin:'hat',k:.03,...felt}, red=['#d8283f','#6d4a91','#2f8f6a'][n]
    p.b(0,.385,-.01,.31,.09,.3,'#fff6ea',false,0,0,'oval',{skin:'fur',...cold})
    p.span([0,.38,-.01],[.03,.54,-.02],.24,.24,red,'soft',hat)
    p.span([.03,.53,-.02],[.16,.6,0],.14,.14,red,'soft',hat)
    p.span([.15,.6,0],[.23,.48,.03],.09,.09,red,'soft',hat)
    p.b(.24,.44,.035,.1,.1,.1,'#fff6ea',false,0,0,'oval',{skin:'bobble',...cold})
  }
}

// The moon, off duty. Every clock in the place says noon.
function moon(rig) {
  const v=at(rig,'',0,0,0), glowing='#ffe29a'
  v.b(0,.035,0,2.0,.07,.62,'#2c3768',false,0,0,'soft',{skin:'cloth',k:.02,...felt})
  // A crescent lying on a cushion of cloud.
  for(const [x,y,w,h] of [[-.62,.14,.5,.24],[-.3,.17,.6,.3],[.06,.14,.5,.24]])v.b(x,y,-.02,w,h,.44,'#f1f0ff',false,0,0,'oval',{skin:'cloud',k:.07,...cold})
  const body={skin:'moon',k:.02,rough:.5}
  v.b(-.3,.58,.02,.74,.74,.24,glowing,true,0,0,'oval',body)
  v.b(-.49,.72,.02,.62,.62,.6,glowing,false,0,0,'oval',{...body,cut:true})
  // Asleep, and warm.
  const f=at(rig,'face',-.1,.42,.125,.15,1.15)
  for(const i of sides) {
    f.rope(curve(4,t=>[i*.055+.032*Math.cos(Math.PI*(1+t)),.02+.022*Math.sin(Math.PI*(1+t)),.005]),.008,'#7a4a38',crisp)
    f.b(i*.085,-.035,-.002,.05,.03,.02,'#ff9f8a',true,0,0,'oval',crisp)
  }
  f.b(0,-.06,.005,.035,.028,.02,'#7a4a38',false,0,0,'oval',crisp)
  for(const [n,[x,k,c]] of [[.42,1.05,'#e2453f'],[.72,.8,'#4aa8c4'],[.93,.62,'#ffb548']].entries()) {
    const q=at(rig,'clock'+n,x,.06,.06+.05*n,.25,k), shell={skin:'case',k:.012,rough:.35}
    q.span([0,.2,-.05],[0,.2,.05],.34,.34,c,'tube',shell)
    q.span([0,.2,.04],[0,.2,.058],.27,.27,'#fffaf0','tube',crisp)
    q.b(0,.245,.062,.022,.09,.012,coal,false,0,0,'box',crisp)
    q.b(.004,.255,.066,.014,.11,.012,'#e2453f',false,0,0,'box',crisp)
    for(const i of sides) {
      q.b(i*.1,.385,0,.12,.09,.1,'#ffc251',false,i*-.5,0,'oval',{skin:'bell'+i,...metal})
      q.span([i*.09,.05,0],[i*.14,.0,0],.035,.035,'#ffc251','tube',crisp)
    }
  }
}

// ---- Mittens & Sons

// Express to the corner and back, since 1911.
function train(rig) {
  const v=at(rig,'',0,0,0)
  v.b(0,.04,0,2.6,.08,.78,snow,false,0,0,'soft',{...cold,skin:'ground',k:.04})
  for(const [x,z,w,h] of [[-.5,-.22,1.1,.56],[.55,-.24,1.0,.42],[.05,-.26,.7,.3]])v.b(x,.06,z,w,h,.34,snow,false,0,0,'oval',{...cold,skin:'ground',k:.08})
  for(const [x,y,k] of [[-.78,.28,1],[-.3,.3,1.25],[.62,.24,1.05]])for(let n=0;n<3;n++)
    v.span([x,y-.02+.1*n*k,-.2],[x,y+.17*k+.1*n*k,-.2],(.24-.055*n)*k,(.24-.055*n)*k,['#1b574c','#23685a','#347d63'][n],'cone',{skin:'tree'+x,k:.012,...felt})
  // Two rails, bent at the ends as if they went all the way round.
  const way=(f,off)=>{const x=-1.24+2.48*f, bend=Math.max(0,Math.abs(x)-.95); return [x,.09,.17+off-bend*bend*3.2]}
  for(const off of [-.055,.055])v.rope(curve(14,f=>way(f,off)),.012,steel,{skin:'rail'+off,k:.004,...metal})
  for(let n=0;n<13;n++) {const [x,,z]=way((n+.5)/13,0); v.b(x,.082,z,.05,.02,.2,'#8b5030',false,0,0,'box',{skin:null,rough:.8})}
  // The engine, with a face, because it would be rude not to.
  const e=at(rig,'engine',.78,.1,.17,0,1), red={skin:'boiler',k:.014,rough:.3}
  e.span([-.02,.15,0],[.24,.15,0],.19,.19,'#d8283f','tube',red)
  e.b(-.1,.17,0,.17,.26,.21,'#d8283f',false,0,0,'soft',red)
  e.b(-.1,.31,0,.23,.035,.26,'#2b6f73',false,0,0,'soft',{skin:'roof',k:.01,rough:.4})
  e.b(-.1,.21,.108,.1,.1,.012,'#ffe29c',true,0,0,'soft',crisp)
  e.b(.05,.045,0,.44,.05,.2,'#2b2740',false,0,0,'soft',{skin:'frame',k:.01})
  e.post(.17,.23,0,.12,.035,'#2b2740',{skin:'stack',k:.01})
  e.post(.17,.32,0,.045,.06,'#ffc251',{skin:'stack',k:.01,...metal})
  e.b(.06,.255,0,.08,.07,.08,'#ffc251',false,0,0,'oval',{skin:'dome',...metal})
  e.span([.24,.15,0],[.262,.15,0],.16,.16,'#ffc251','tube',{skin:'nose',k:.006,...metal})
  e.span([.258,.2,0],[.3,.2,0],.055,.055,'#fff3c4','tube',crisp,true)
  for(const x of [-.12,.03,.17])for(const z of [-.1,.1])e.span([x,.05,z-.015],[x,.05,z+.015],.1,.1,'#ffc251','tube',{skin:null,rough:.4})
  for(const [x,y,k] of [[.12,.42,.1],[.02,.5,.14],[-.12,.6,.18]])e.b(x,y,0,k,k*.9,k,'#ffffff',false,0,0,'oval',{skin:'puff',k:.05,...cold})
  // Six wagons of presents. Mittens rides at the back and signs for them.
  const paints=['#48bda6','#ffc251','#7a4a9c','#42609b','#ff7f96','#2f8f6a']
  for(let n=0;n<6;n++) {
    const x=.46-.285*n, bend=Math.max(0,Math.abs(x)-.95), w=at(rig,'w'+n,x,.1,.17-bend*bend*3.2,0,1), c=paints[n]
    w.b(0,.085,0,.23,.1,.19,c,false,0,0,'soft',{k:.01,rough:.4})
    w.b(0,.135,0,.25,.022,.21,'#fff1c9',false,0,0,'soft',{skin:'edge',k:.006})
    for(const i of sides)w.span([i*.07,.035,.085],[i*.07,.035,.115],.075,.075,'#ffc251','tube',{skin:null,rough:.4})
    w.span([.11,.05,0],[.17,.05,0],.02,.02,coal,'tube',crisp)
    if(n<5) {
      w.b(0,.2,0,.15,.15,.15,paints[(n+3)%6],false,0,.2*n,'soft',{skin:'gift',k:.008,rough:.4})
      w.b(0,.2,0,.035,.16,.16,'#fff6ea',false,0,.2*n,'box',{skin:'gift',paint:true,feather:.002})
      for(const i of sides)w.b(i*.03,.29,0,.06,.045,.03,cherry,false,i*.5,0,'oval',{skin:'bow',k:.008,...satin})
    } else {
      const m=at(rig,'mittens',x,.24,.17-bend*bend*3.2,.5,.62)
      m.b(0,.12,0,.25,.26,.22,'#4a4358',false,0,0,'oval',plush)
      m.b(0,.33,.02,.3,.25,.25,'#4a4358',false,0,0,'oval',plush)
      m.b(0,.28,.12,.16,.1,.1,'#fff6ea',false,0,0,'oval',{...plush,k:.02})
      m.b(0,.305,.175,.035,.026,.02,'#ff9db4',false,0,0,'oval',crisp)
      for(const i of sides) {
        m.span([i*.09,.42,.01],[i*.12,.54,0],.08,.12,'#4a4358','cone',plush)
        m.b(i*.075,.355,.13,.07,.075,.04,'#b9f27a',false,0,i*.3,'oval',gloss)
        m.b(i*.074,.353,.148,.024,.06,.02,coal,false,0,i*.3,'oval',gloss)
        m.b(i*.14,.14,.12,.11,.12,.1,'#ff5d7d',false,0,0,'oval',{skin:'mit'+i,...knit})
      }
    }
  }
}

// Facing +Z, 50 cm to the tips of the ears.
function mouse(r,coat,shirt) {
  const {b,span}=r, soft={k:.025,fuzz:.7,rough:.88}
  b(0,.13,0,.24,.26,.2,shirt,false,0,0,'oval',{skin:'shirt',k:.02,...knit})
  b(0,.32,.02,.25,.22,.23,coat,false,0,0,'oval',soft)
  span([0,.3,.1],[0,.285,.17],.09,.09,'#fff0e2','soft',soft)
  b(0,.29,.185,.036,.032,.03,'#ff7f96',false,0,0,'oval',gloss)
  for(const i of sides) {
    b(i*.12,.45,-.01,.17,.18,.05,coat,false,0,i*-.2,'oval',{...soft,k:.014})
    b(i*.12,.45,.018,.115,.125,.02,'#ffb3c4',false,0,i*-.2,'oval',{...soft,paint:true,feather:.008})
    b(i*.062,.345,.115,.045,.058,.03,coal,false,0,i*.4,'oval',gloss)
    b(i*.062-.01,.36,.131,.014,.015,.008,'#fffdf2',true,0,0,'oval',crisp)
    for(const h of [0,.02])span([i*.04,.29+h*.3,.16],[i*.15,.28+h*1.8,.14],.007,.007,'#fff0e2','tube',crisp)
  }
}

// Four o'clock. The news is small but it is all there.
function mice(rig) {
  const v=at(rig,'',0,0,0)
  v.b(0,.03,0,2.4,.06,.76,'#8a3d78',false,0,0,'soft',{skin:'rug',k:.02,...felt})
  // A cotton reel would do, but this is a good shop.
  v.post(0,.05,.02,.2,.05,'#8b5030',{skin:'leg',k:.02,rough:.5})
  v.post(0,.25,.02,.035,.36,'#fffaf0',{skin:'cloth',k:.02,...felt})
  for(let n=0;n<10;n++)v.b(.34*Math.cos(n*turn/10),.235,.02+.34*Math.sin(n*turn/10),.13,.12,.09,'#fffaf0',false,0,-n*turn/10+up,'oval',{skin:'cloth',k:.03,...felt})
  v.b(-.02,.35,-.03,.17,.15,.17,'#4aa8c4',false,0,0,'oval',{skin:'pot',k:.014,detail:'gloss',rough:.18})
  v.span([.05,.33,-.02],[.15,.4,.01],.035,.035,'#4aa8c4','soft',{skin:'pot',k:.014,detail:'gloss',rough:.18})
  v.b(-.02,.435,-.03,.035,.035,.035,'#ffc251',false,0,0,'oval',crisp)
  for(const [x,z] of [[-.22,.12],[.2,.16],[.04,.26]]) {
    v.post(x,.288,z,.012,.06,'#ffd9e2',{skin:'c'+x,k:.004,rough:.3})
    v.post(x,.298,z,.05,.034,'#ffd9e2',{skin:'c'+x,k:.004,rough:.3})
    v.b(x,.35,z,.052,.01,.052,'#a8593c',false,0,0,'oval',crisp)
  }
  v.b(-.13,.31,.24,.13,.05,.1,'#ffd04a',false,0,.3,'cone',{skin:null,rough:.5})
  // One pours an opinion, one agrees, and one is reading.
  for(const [n,[x,z,yaw,coat,shirt]] of [[-.66,.02,.75,'#a89ab8','#2f8f6a'],[.02,-.27,.12,'#e8c79c','#d8283f'],[.72,.04,.12,'#c9c4d4','#42609b']].entries()) {
    v.b(x,.12,z-.03,.34,.14,.3,['#ffc251','#4aa8c4','#ff7f96'][n],false,0,0,'soft',{skin:'pouf'+n,k:.03,...felt})
    mouse(at(rig,'m'+n,x,.17,z,yaw,1.12),coat,shirt)
  }
  // Raised cup, small finger out.
  const a=at(rig,'arm',-.66,.17,.02,.75,1.12)
  a.span([.1,.17,.05],[.16,.24,.15],.06,.06,'#2f8f6a','soft',{skin:'a',...knit})
  a.post(.17,.23,.17,.055,.036,'#ffd9e2',{skin:null,rough:.3})
  const p=at(rig,'news',.72,.17,.04,.12,1.12)
  for(const i of sides) {
    p.span([i*.11,.17,.04],[i*.15,.19,.17],.06,.06,'#42609b','soft',{skin:'a'+i,...knit})
    p.b(i*.075,.185,.205,.155,.21,.012,'#fffaf0',false,0,i*.28,'box',{skin:null,rough:.7})
    p.b(i*.078,.265,.217,.12,.026,.008,coal,false,0,i*.28,'box',crisp)
    for(let n=0;n<4;n++)p.b(i*.078,.225-.03*n,.216,.115,.009,.008,'#8a8698',false,0,i*.28,'box',crisp)
  }
  const s=at(rig,'specs',.72,.17,.04,.12,1.12)
  for(const i of sides)s.rope(curve(8,f=>[i*.06+.04*Math.cos(f*turn),.335+.04*Math.sin(f*turn),.142]),.006,'#ffc251',{skin:'rim'+i,k:.003,...metal})
}

// ---- Carmen's

// Everything in a jar, and the jars in order. She knows if one moves.
function jars(rig) {
  const v=at(rig,'',0,0,0), wood='#a8593c'
  for(const [y,z,d] of [[.03,.12,.46],[.36,-.12,.3],[.72,-.24,.24]]) {
    v.b(0,y,z,2.0,.05,d,wood,false,0,0,'box',{skin:'shelf',k:.008,rough:.5})
    if(y>.1)for(const x of [-.94,.94])v.b(x,y/2,z,.06,y,d*.8,wood,false,0,0,'box',{skin:'shelf',k:.008,rough:.5})
  }
  const fill=['#ff8a3c','#7ac25a','#e2453f','#ffd04a','#b85a9c','#5fb8a8','#d9924a']
  for(const [row,[y,z,n]] of [[.055,.16,6],[.385,-.1,7],[.745,-.22,6]].entries())for(let i=0;i<n;i++) {
    const x=(i-(n-1)/2)*(1.78/n), h=.19+.045*((i*2+row)%3), r=.075+.012*((i+row)%2), c=fill[(i*3+row*2)%7]
    v.post(x,y,z,h,r,c,{skin:'jar'+row+i,k:.02,detail:'gloss',rough:.12})
    v.post(x,y+h,z,.035,r*.86,['#ffc251','#d8283f','#fff1c9'][(i+row)%3],{skin:null,rough:.4})
    v.b(x,y+h*.48,z+r-.004,r*1.15,h*.36,.012,'#fffaf0',false,0,0,'soft',{skin:null,rough:.6})
  }
  // One of them contains a cat's opinion of being put on a shelf: a paw mark.
  v.b(.3,.165,.255,.045,.04,.012,coal,false,0,0,'oval',crisp)
  for(const n of [-1,0,1])v.b(.3+n*.026,.198-.006*Math.abs(n),.255,.02,.022,.012,coal,false,0,0,'oval',crisp)
}

// The counter where the cat works. The cat is out.
function counter(rig) {
  const v=at(rig,'',0,0,0), mint='#2f8f86'
  v.b(-.2,.24,-.02,1.5,.48,.4,mint,false,0,0,'soft',{skin:'counter',k:.014,rough:.4})
  for(const x of [-.68,-.2,.28])v.b(x,.24,.185,.4,.32,.02,'#fff1c9',false,0,0,'soft',{skin:null,rough:.5})
  v.b(-.2,.5,0,1.62,.05,.5,'#ffcf86',false,0,0,'soft',{skin:'top',k:.012,detail:'gloss',rough:.22})
  // A bell, a till and the good salami.
  v.post(.42,.525,.08,.02,.085,'#8b5030',{skin:'bell',k:.01})
  v.b(.42,.565,.08,.14,.1,.14,'#ffc251',false,0,0,'oval',{skin:'dome',...metal})
  v.b(.42,.62,.08,.03,.03,.03,'#ffc251',false,0,0,'oval',crisp)
  v.b(-.72,.62,-.04,.36,.2,.28,'#c73359',false,0,0,'soft',{skin:'till',k:.02,rough:.35})
  v.b(-.72,.78,-.09,.3,.14,.14,'#c73359',false,0,0,'soft',{skin:'till',k:.02,rough:.35})
  v.b(-.72,.79,-.016,.22,.08,.02,'#9bffa9',true,0,0,'soft',crisp)
  for(let n=0;n<6;n++)v.b(-.81+.09*(n%3),.655-.055*Math.floor(n/3),.105,.055,.035,.03,'#fff1c9',false,0,0,'oval',crisp)
  for(const [x,l] of [[-.32,.34],[-.12,.42],[.08,.3]]) {
    v.span([x,1.42,-.18],[x,1.18,-.18],.012,.012,'#fff1c9','tube',crisp)
    v.span([x,1.2,-.18],[x+.03,1.2-l,-.18],.12,.12,'#a83a3a','soft',{skin:'salami'+x,k:.02,rough:.6})
  }
  // His stool, with the cushion still dented.
  v.post(.82,0,.1,.035,.17,'#ffc251',{skin:'stool',k:.012,...metal})
  v.post(.82,.02,.1,.4,.03,'#ffc251',{skin:'stool',k:.012,...metal})
  v.b(.82,.46,.1,.42,.12,.38,'#c73359',false,0,0,'soft',{skin:'cushion',k:.03,...felt})
  v.b(.82,.55,.1,.26,.11,.22,'#c73359',false,0,0,'oval',{skin:'cushion',cut:true,k:.04,...felt})
  for(let n=0;n<4;n++)v.b(.76+.045*n,.5,.12+.03*(n%2),.05,.008,.012,'#ffb45e',false,0,n,'oval',crisp)
}

// The big one by the door of Beetle House, in the good hat. It fills the hull
// in world/keepsakes.js: 75 cm wide and 68 high.
function witch(rig) {
  const {b,span}=at(rig,'',0,0,0), rind={skin:'rind',k:.05,rough:.5}, felted={skin:'hat',k:.04,...felt}, ink='#2b2338'
  for(let i=0;i<9;i++) {
    const a=i*turn/9+.35
    b(.21*Math.sin(a),.33,.2*Math.cos(a),.36,.66,.36,i%2?'#ff7a24':'#ff8a30',false,0,0,'oval',rind)
  }
  for(const i of sides) {
    b(i*.155,.42,.33,.115,.15,.07,'#ffe27a',true,i*-.25,i*.4,'oval',crisp)
    b(i*.15,.405,.368,.05,.075,.03,ink,false,0,i*.4,'oval',gloss)
    b(i*.185,.215,.33,.11,.055,.06,'#ffe27a',true,i*.7,i*.45,'soft',crisp)
    span([i*.09,.52,.33],[i*.23,.545,.28],.045,.05,ink,'lock',{skin:null,rough:.7})
  }
  b(0,.185,.37,.27,.065,.05,'#ffe27a',true,0,0,'soft',crisp)
  for(const [x,y] of [[-.07,.205],[.075,.17]])b(x,y,.392,.05,.04,.03,'#ff8a30',false,0,0,'soft',crisp)
  span([0,.33,.37],[0,.3,.42],.07,.06,'#e2651c','cone',rind)
  // Crooked, on purpose, with a purple band.
  span([.004,.655,0],[-.004,.695,-.002],.94,.94,ink,'tube',{...felted,k:.02})
  span([.0,.66,0],[-.05,.93,-.02],.5,.5,ink,'tube',{...felted,k:.06})
  span([.012,.72,0],[-.012,.81,0],.6,.6,'#ad64ce','tube',{...felted,paint:true,feather:.004})
  span([-.04,.9,-.02],[-.09,1.12,-.02],.36,.34,ink,'soft',{...felted,k:.07})
  span([-.08,1.1,-.02],[-.2,1.3,.0],.22,.2,ink,'soft',{...felted,k:.06})
  span([-.19,1.28,0],[-.36,1.24,.04],.15,.14,ink,'cone',{...felted,k:.04})
  b(.07,.765,.262,.13,.12,.03,'#ffc251',false,.1,.1,'soft',{skin:null,...metal})
  b(.07,.765,.275,.07,.06,.02,ink,false,.1,.1,'soft',crisp)
}

export const scenes=()=>[
  prop('pizza-rat',1000,rat),
  prop('pumpkin-witch',2600,witch),
  prop('window-essex',3600,essex),
  prop('window-cake',2200,cake),
  prop('window-beetle',3800,beetle),
  prop('window-owl',3800,nightOwl),
  prop('window-pumpkins',2800,pumpkins),
  prop('window-moon',2800,moon),
  prop('window-train',4000,train),
  prop('window-mice',4000,mice),
  prop('window-jars',3000,jars),
  prop('window-counter',2600,counter),
  prop('roof-loft',4000,loft),
  prop('roof-cat',4000,sunbather),
  prop('roof-grill',4000,barbecue),
  prop('roof-sleigh',4000,sleigh),
  prop('roof-dish',4000,dish),
]
