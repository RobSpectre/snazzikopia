// Everybody who came to see a show. One small mesh each. SnazCrowd.cpp makes
// them hop on the beat. Metres, standing at the origin and facing +Z.
import {prop} from './props.js'

const sides=[-1,1], ink='#231a2c', cream='#fff1c9', turn=2*Math.PI
const plush={fuzz:.8,rough:.9,detail:'fur',k:.03}, shiny={detail:'gloss',fuzz:0,rough:.15}, crisp={skin:null,rough:.5}

// Big dark eyes, a lit corner each, pink cheeks and a mouth wide open.
function face(rig,y,z,{x=.085,w=.088,h=.112,blush='#ff9fae',mouth=.075,skin='fan',iris}={}) {
  const {b}=rig
  for(const s of sides) {
    b(s*x,y,z,w,h,.05,ink,false,-.06*s,.3*s,'oval',{skin:'eye'+s,...shiny,k:.002})
    if(iris)b(s*x,y-h*.2,z+.014,w*.72,h*.5,.05,iris,false,0,.3*s,'oval',{skin:'eye'+s,...shiny,paint:true,feather:.003})
    b(s*x-.013,y+h*.2,z+.0165+.004*s,.03,.033,.016,'#ffffff',true,0,0,'oval',{skin:null})
    b(s*(x+w*.72),y-h*.62,z-.01,.07,.045,.12,blush,false,0,0,'oval',{skin,paint:true,feather:.016})
  }
  if(mouth) {
    b(0,y-h*.86,z+.008,mouth,mouth*.72,.045,'#541c30',false,0,0,'oval',{skin:'eye mouth',k:.003,rough:.5})
    b(0,y-h*.86-mouth*.17,z+.014,mouth*.62,mouth*.34,.045,'#ef6f7f',false,0,0,'oval',{skin:'eye mouth',paint:true,feather:.003})
  }
}
// A small round body, two feet, and two arms that are never coming down.
function shape({b,span},color,{belly,look=plush,head=[.4,.35,.36],arms=[[.15,.28,.02],[.27,.47,.06]],feet=color,paws=color,skin='fan'}={}) {
  const o={skin,...look}
  b(0,.21,0,.34,.36,.3,color,false,0,0,'oval',o)
  b(0,.45,0,...head,color,false,0,0,'oval',o)
  if(belly)b(0,.2,.15,.21,.24,.16,belly,false,0,0,'oval',{skin,paint:true,feather:.012})
  for(const s of sides) {
    const [[x,y,z],[u,v,w]]=arms
    span([x*s,y,z],[u*s,v+.02*s,w],.1,.1,color,'tube',o)
    b(u*s,v+.02*s,w,.115,.11,.11,paws,false,0,0,'oval',o)
    b(.085*s,.04,.05,.125,.08,.17,feet,false,0,.2*s,'oval',{skin:'foot'+s,...look})
  }
}

// Front row for the goblins. The hand is foam and the horns are his own.
function goblin(rig) {
  const {b,span,post}=rig, skin='#9fd052', smooth={skin:'fan',fuzz:.2,rough:.6,k:.03}
  shape(rig,skin,{look:{fuzz:.2,rough:.6,k:.03},feet:'#3a2f45'})
  // The tour shirt. It fitted before the tour.
  const tee={skin:'shirt',fuzz:.4,rough:.9,k:.03}, black='#33284a'
  b(0,.215,0,.38,.27,.345,black,false,0,0,'oval',tee)
  b(0,.15,0,.35,.13,.32,black,false,0,0,'oval',tee)
  for(const s of sides)b(.15*s,.285,.01,.14,.11,.13,black,false,.5*s,0,'oval',tee)
  b(0,.222,.138,.125,.115,.085,'#dcff55',false,0,0,'oval',{...crisp})
  for(const s of sides) {
    span([.16*s,.48,-.01],[.36*s,.57,-.05],.15,.08,skin,'lock',smooth)
    b(.235*s,.51,.02,.12,.045,.05,'#d98a7a',false,.4*s,0,'oval',{skin:'fan',paint:true,feather:.01})
  }
  face(rig,.47,.165,{iris:'#c3d63c',mouth:.11})
  for(const s of sides)b(.024*s,.4,.19,.022,.034,.018,cream,false,0,0,'soft',crisp)
  for(const [x,h] of [[-.05,.1],[0,.14],[.05,.1]])span([x,.6,0],[x*1.7,.6+h,-.03],.06,.05,'#abf46a','lock',{skin:'tuft',fuzz:.8,k:.012})
  // One enormous foam hand. Metal, but soft to the touch.
  const foam={skin:'foam',fuzz:.3,rough:.8,k:.02}
  b(.3,.575,.07,.22,.21,.11,'#ff4b65',false,0,0,'oval',foam)
  b(.3,.5,.07,.13,.08,.1,'#ff4b65',false,0,0,'soft',foam)
  for(const x of [.225,.375]) {
    span([x,.6,.07],[x+(x-.3)*.3,.765,.07],.075,.08,'#ff4b65','tube',foam)
    b(x+(x-.3)*.3,.77,.07,.078,.085,.082,'#ff4b65',false,0,0,'oval',foam)
  }
  for(const x of [.27,.33])b(x,.645,.09,.06,.07,.09,'#ff4b65',false,0,0,'oval',foam)
}

// She came for the lights and stayed for The Raveonettes.
function moth(rig) {
  const {b,span,rope}=rig, fur='#cbb6f0', pale='#f3e8ff', wing='#8f6fd0'
  for(const s of sides) {
    const o={skin:'wing'+s,fuzz:.6,rough:.8,k:.016}
    b(.2*s,.34,-.11,.26,.33,.045,wing,false,-.5*s,.25*s,'oval',o)
    b(.17*s,.16,-.1,.2,.2,.045,wing,false,.4*s,.25*s,'oval',o)
    b(.23*s,.37,-.1,.13,.16,.09,'#ffd36a',false,-.5*s,.25*s,'oval',{...o,paint:true,feather:.005})
    b(.23*s,.37,-.1,.06,.08,.1,ink,false,-.5*s,.25*s,'oval',{...o,paint:true,feather:.004})
  }
  shape(rig,fur,{belly:pale,arms:[[.14,.27,.05],[.24,.44,.11]],paws:pale,feet:'#5b4a8a'})
  for(let i=0;i<9;i++) {const a=i*turn/9; b(.13*Math.sin(a),.325,.12*Math.cos(a)+.01,.13,.11,.13,pale,false,0,0,'oval',{skin:'ruff',fuzz:1,k:.02})}
  face(rig,.475,.165,{w:.1,h:.125,iris:'#7f4fd0'})
  for(const s of sides) {
    rope([[.05*s,.6,.03],[.1*s,.69,.05],[.17*s,.745,.06]],.014,'#5b4a8a',{skin:'feeler',fuzz:.5})
    for(const [x,y,r] of [[.105,.69,.034],[.14,.725,.044],[.18,.752,.05]])b(x*s,y,.055,2*r,1.5*r,1.4*r,pale,false,.7*s,0,'oval',{skin:'feeler',fuzz:1,k:.012})
  }
}

// He has opened every door but one, and he brought it along.
function caroler(rig) {
  const {b,span,rope}=rig, fur='#b9a08e', pink='#f0a9a0', scarf='#d8334f'
  shape(rig,fur,{belly:'#f3e2cf',arms:[[.14,.27,.05],[.2,.36,.17]],feet:pink,paws:pink})
  for(const s of sides) {
    b(.17*s,.62,-.03,.2,.2,.07,fur,false,0,.2*s,'oval',{skin:'ear'+s,...plush})
    b(.17*s,.615,.005,.13,.13,.05,pink,false,0,.2*s,'oval',{skin:'ear'+s,paint:true,feather:.01})
  }
  b(0,.425,.17,.13,.09,.1,'#f3e2cf',false,0,0,'oval',{skin:'fan',...plush})
  b(0,.448,.222,.045,.036,.036,'#8a3d52',false,0,0,'oval',{skin:null,...shiny})
  face(rig,.495,.155,{mouth:0})
  b(0,.4,.205,.055,.045,.04,'#541c30',false,0,0,'oval',{skin:'eye mouth',rough:.5})
  const wrap={skin:'scarf',detail:'knit',fuzz:.6,rough:.9,k:.014}
  b(0,.305,.0,.31,.085,.29,scarf,false,0,0,'oval',wrap)
  span([-.09,.3,.12],[-.14,.13,.18],.08,.045,scarf,'soft',wrap)
  rope([[0,.13,-.13],[.08,.06,-.25],[.22,.05,-.27],[.3,.13,-.24]],.017,pink,{skin:'tail',fuzz:.2,k:.01})
  // Door twenty-four. Do not open before the encore.
  const card={skin:null,rough:.7}, x=.03, y=.33, z=.245
  b(x,y-.09,z,.25,.29,.02,'#2b8261',false,.05,0,'box',card)
  b(x,y-.09,z+.01,.205,.245,.014,cream,false,.05,0,'box',card)
  // Two and four, in ribbon.
  const bar=(u,v,w,h,r=0)=>b(x+u,y-.09+v,z+.02,w,h,.012,scarf,false,.05+r,0,'box',card)
  bar(-.045,.055,.06,.018); bar(-.022,.03,.018,.05); bar(-.045,0,.06,.018,.5); bar(-.045,-.045,.066,.018)
  bar(.03,.03,.017,.066); bar(.045,0,.062,.017); bar(.06,.005,.018,.12)
}

// He heard there would be a splash zone at every venue.
function fish(rig) {
  const {b,span,post}=rig, skin='#ff9a4a', pale='#ffe0a8', slick={fuzz:.1,rough:.35,k:.03}
  shape(rig,skin,{belly:pale,look:slick,head:[.33,.28,.3],arms:[[.14,.27,.02],[.28,.42,.05]],feet:'#2f8f86',paws:'#ff7a3a'})
  b(0,.6,-.02,.045,.15,.18,'#ff7a3a',false,0,0,'oval',{skin:'fin',...slick})
  span([0,.17,-.12],[0,.24,-.31],.17,.05,'#ff7a3a','lock',{skin:'tail',...slick})
  face(rig,.475,.14,{x:.078,w:.09,h:.108,mouth:.055})
  // The bowl. Open at the front, so he can sing.
  const glass={skin:'bowl',detail:'gloss',fuzz:0,rough:.06,k:.012}
  b(0,.485,-.035,.5,.47,.46,'#a9e2f5',false,0,0,'oval',glass)
  b(0,.475,.2,.42,.37,.5,'#e8faff',false,0,0,'oval',{...glass,cut:true})
  b(0,.475,.0,.35,.31,.34,'#e8faff',false,0,0,'oval',{...glass,cut:true})
  b(0,.285,-.01,.33,.05,.31,'#ffce3a',false,0,0,'oval',{skin:'collar',detail:'metal',rough:.3})
  b(.11,.63,.13,.09,.05,.05,'#ffffff',false,-.6,.5,'oval',{...glass,paint:true,feather:.006})
  for(const [x,y,z,r] of [[.1,.755,.04,.05],[.02,.8,.02,.034],[-.07,.75,.07,.04]])b(x,y,z,r,r,r,'#d6f4ff',false,0,0,'oval',{skin:null,...shiny})
}

// Three eyes, one for each member of the band.
function alien(rig) {
  const {b,span,rope}=rig, skin='#58d6b0', jelly={fuzz:.1,rough:.25,k:.035}
  shape(rig,skin,{belly:'#b9f5dc',look:jelly,head:[.42,.33,.34],feet:'#3aa98a'})
  b(0,.55,0,.26,.18,.24,skin,false,0,0,'oval',{skin:'fan',...jelly})
  for(const [x,y,w] of [[-.115,.46,.088],[0,.535,.112],[.115,.46,.088]]) {
    b(x,y,.165-.12*Math.abs(x),w,w*1.18,.05,ink,false,0,1.6*x,'oval',{skin:'eye'+x,...shiny,k:.002})
    b(x,y-.02,.178-.12*Math.abs(x),w*.7,w*.5,.05,'#a578ff',false,0,1.6*x,'oval',{skin:'eye'+x,...shiny,paint:true,feather:.003})
    b(x-.013,y+.022,.183-.115*Math.abs(x),.03,.032,.016,'#ffffff',true,0,0,'oval',{skin:null})
  }
  b(0,.4,.178,.12,.062,.04,'#24304a',false,0,0,'oval',{skin:'eye mouth',rough:.4})
  b(0,.387,.186,.07,.026,.04,'#ef6f7f',false,0,0,'oval',{skin:'eye mouth',paint:true,feather:.003})
  for(const s of sides) {
    rope([[.09*s,.6,0],[.15*s,.68,.01],[.17*s,.735,.03]],.014,skin,{skin:'stalk',...jelly,k:.012})
    b(.172*s,.752,.034,.062,.062,.062,'#dcff55',true,0,0,'oval',{skin:null})
    b(.13*s,.385,.12,.07,.045,.12,'#ff9fd0',false,0,0,'oval',{skin:'fan',paint:true,feather:.014})
  }
  // A sign, in his own language. The band can read it.
  span([.29,.42,.07],[.31,.62,.07],.024,.024,'#b56b4a','tube',crisp)
  b(.31,.685,.075,.25,.15,.02,'#492871',false,.06,0,'soft',{...crisp})
  for(const [u,w,h,c] of [[-.07,.05,.05,'#4bffe9'],[0,.05,.085,'#dcff55'],[.07,.05,.05,'#ff9fd0']])b(.31+u,.685+u*.06,.09,w,h,.014,c,false,.785*(u===0?0:1),0,'soft',{...crisp})
}

// Quiet during the show. Ear muffs, in case the show is not.
function lamb(rig) {
  const {b,span,rope}=rig, wool='#fff1dc', skin='#6b4f5e', muff='#ff6f91', curl={skin:'fan',fuzz:1,rough:.95,detail:'fur',k:.018}
  shape(rig,wool,{feet:skin,paws:skin,head:[.3,.3,.29]})
  for(let i=0;i<9;i++) {const a=i*turn/9; for(const [y,r] of [[.13,.15],[.25,.155]])b(r*Math.sin(a+y*4),y,.88*r*Math.cos(a+y*4),.13,.13,.13,wool,false,0,0,'oval',curl)}
  for(let i=0;i<8;i++) {const a=i*turn/8; b(.115*Math.sin(a),.595,.1*Math.cos(a)-.02,.14,.12,.13,wool,false,0,0,'oval',curl)}
  b(0,.63,-.01,.2,.13,.18,wool,false,0,0,'oval',curl)
  b(0,.455,.075,.27,.27,.22,skin,false,0,0,'oval',{skin:'mug',fuzz:.5,rough:.8,k:.03})
  b(0,.395,.14,.18,.14,.13,'#b08d98',false,0,0,'oval',{skin:'mug',fuzz:.5,rough:.8,k:.03})
  b(0,.432,.203,.05,.032,.03,'#33202a',false,0,0,'oval',{skin:null,...shiny})
  face(rig,.488,.17,{x:.07,w:.078,h:.1,mouth:0,skin:'mug',iris:'#b0703a',blush:'#e58a9a'})
  b(0,.379,.19,.1,.062,.04,'#541c30',false,0,0,'oval',{skin:'eye mouth',k:.003,rough:.5})
  b(0,.367,.198,.062,.034,.04,'#ff8f9f',false,0,0,'oval',{skin:'eye mouth',k:.003,rough:.5})
  rope([[-.17,.5,-.01],[-.15,.62,-.01],[-.08,.7,-.01],[0,.72,-.01],[.08,.7,-.01],[.15,.62,-.01],[.17,.5,-.01]],.018,'#c73359',{skin:'band',rough:.4,k:.01})
  for(const s of sides)b(.175*s,.48,.0,.09,.17,.17,muff,false,0,0,'oval',{skin:'muff'+s,fuzz:1,rough:.95,detail:'fur',k:.02})
}

// Front row, Coney Island. Under there is somebody who knew what to expect.
function poncho(rig) {
  const {b,span,rope}=rig, sheet='#8fd8ef', deep='#5fb4d6', wet={skin:'poncho',fuzz:0,rough:.12,detail:'gloss',k:.05}
  b(0,.44,-.01,.4,.42,.38,sheet,false,0,0,'oval',wet)
  b(0,.27,0,.46,.36,.42,sheet,false,0,0,'soft',wet)
  b(0,.15,0,.54,.18,.5,sheet,false,0,0,'soft',wet)
  span([0,.6,-.05],[.02,.73,-.15],.14,.13,sheet,'lock',wet)
  for(let i=0;i<8;i++) {const a=i*turn/8+.2; span([.2*Math.sin(a),.32,.19*Math.cos(a)],[.29*Math.sin(a),.08,.27*Math.cos(a)],.07,.07,i%2?sheet:deep,'tube',{...wet,k:.03})}
  // Eyes in the dark of the hood, over a fringe that is already dripping.
  b(0,.465,.16,.27,.2,.13,'#2a3a5c',false,0,0,'oval',{skin:'hole',rough:.9,k:.01})
  rope(Array.from({length:13},(_,i)=>{const a=i*turn/12; return [.145*Math.sin(a),.465+.112*Math.cos(a),.17+.02*Math.cos(2*a)]}),.021,deep,{...wet,skin:'brim',k:.01})
  for(const s of sides) {
    b(.062*s,.468,.215,.092,.112,.04,'#ffffff',false,0,.1*s,'oval',{skin:'eye'+s,...shiny,k:.002})
    b(.056*s,.462,.232,.058,.076,.03,ink,false,0,.1*s,'oval',{skin:'eye'+s,...shiny,k:.002})
    b(.056*s-.01,.484,.243,.024,.026,.012,'#ffffff',true,0,0,'oval',{skin:null})
    b(.1*s,.03,.07,.15,.075,.2,'#ffce3a',false,0,.15*s,'oval',{skin:'boot'+s,...shiny,k:.02})
  }
  // The snorkel stays on until the applause.
  rope([[.05,.372,.225],[.14,.35,.25],[.215,.4,.21],[.225,.55,.13],[.225,.73,.09]],.021,'#ff6f43',{skin:'snorkel',rough:.3,k:.01})
  span([.225,.69,.09],[.225,.76,.088],.06,.06,'#ffe29c','tube',{skin:'tip',rough:.3})
}

// Six foot eight. He has been told. He is very sorry, and he can see everything.
function tall(rig) {
  const {b,span,rope,post}=rig, coat='#c9a36a', skin='#e8bf6a', spot='#a86a3a', hat='#5a4038', cloth={skin:'coat',fuzz:.4,rough:.85,k:.04}
  for(const s of sides) {
    span([.09*s,.5,0],[.1*s,.06,0],.13,.13,'#3a3348','tube',{skin:'leg'+s,rough:.8})
    b(.1*s,.045,.05,.13,.09,.24,'#5a2f2a',false,0,.1*s,'soft',{skin:'shoe'+s,rough:.4})
    const arm={skin:'arm'+s,fuzz:.4,rough:.85,k:.03}
    b(.18*s,1.09,0,.16,.17,.16,coat,false,0,0,'oval',arm)
    span([.185*s,1.09,0],[.24*s,.75,.03],.12,.12,coat,'tube',arm)
    b(.24*s,.735,.035,.13,.13,.13,coat,false,0,0,'oval',arm)
    span([.24*s,.735,.035],[.13*s,.67,.19],.1,.1,coat,'tube',arm)
    b(.135*s,.672,.185,.115,.115,.05,'#a97f4c',false,0,-.6*s,'oval',{...arm,skin:'cuff'+s})
  }
  span([0,.36,0],[0,.62,0],.46,.36,coat,'tube',cloth)
  b(0,.62,0,.42,.34,.34,coat,false,0,0,'oval',cloth)
  b(0,.93,0,.39,.5,.3,coat,false,0,0,'oval',cloth)
  span([0,.755,0],[0,.8,0],.41,.33,'#8a5a3c','tube',{skin:'belt',rough:.5,k:.01})
  b(.03,.775,.165,.065,.05,.02,'#ffce3a',false,0,0,'box',crisp)
  for(const y of [.98,.88])b(.02,y,.15,.036,.036,.02,'#6b4430',false,0,0,'oval',crisp)
  // The neck is most of the problem.
  const hide={skin:'neck',fuzz:.5,rough:.85,k:.03}
  span([0,1.1,0],[0,1.72,.03],.17,.17,skin,'tube',hide)
  for(const [x,y,z] of [[.05,1.32,.08],[-.06,1.44,.07],[.06,1.55,.08],[-.05,1.6,-.05],[.07,1.42,-.06],[-.02,1.3,-.09]])b(x,y,z,.075,.09,.075,spot,false,0,0,'oval',{skin:'neck',paint:true,feather:.006})
  b(0,1.16,0,.27,.1,.25,'#d8334f',false,0,0,'oval',{skin:'scarf',detail:'knit',fuzz:.6,k:.02})
  b(0,1.76,.03,.25,.25,.27,skin,false,0,0,'oval',hide)
  b(0,1.7,.16,.17,.13,.17,'#f7dfb0',false,0,0,'oval',hide)
  for(const s of sides) {
    b(.03*s,1.725,.24,.02,.024,.02,'#6b4430',false,0,0,'oval',{skin:'neck',paint:true,feather:.003})
    span([.1*s,1.8,-.02],[.22*s,1.83,-.04],.07,.04,skin,'lock',hide)
    span([.055*s,1.86,-.02],[.065*s,1.955,-.03],.028,.028,skin,'tube',{skin:'horn'+s,rough:.8})
    b(.066*s,1.965,-.03,.05,.05,.05,'#6b4430',false,0,0,'oval',{skin:'horn'+s,fuzz:.6})
  }
  face(rig,1.795,.13,{x:.086,w:.085,h:.11,mouth:0,skin:'neck',blush:'#f0906a'})
  rope([[-.055,1.695,.222],[-.03,1.668,.236],[0,1.66,.24],[.03,1.668,.236],[.055,1.695,.222]],.01,'#7a3036',{skin:'eye mouth',k:.004})
  // His hat, as small as they make them, so that nobody could possibly mind.
  b(.0,1.9,.0,.17,.02,.17,hat,false,.1,0,'oval',{skin:'hat',fuzz:.5,k:.008})
  post(0,1.9,0,.085,.052,hat,{skin:'hat',fuzz:.5,k:.008})
  post(0,1.912,0,.02,.056,'#d8334f',{skin:'hatband',rough:.5})
  // Two tickets. The other one is for whoever is standing behind him.
  for(const i of [0,1])b(.0+.03*i,.69+.02*i,.255+.012*i,.13,.07,.012,i?'#ff4f8b':cream,false,.2-.3*i,0,'box',crisp)
  b(0,.65,.215,.13,.09,.09,skin,false,0,0,'oval',{skin:'hands',fuzz:.5,k:.02})
}

let shelf
export const fanRigs=()=>shelf??=Object.entries({goblin,moth,caroler,fish,alien,lamb,poncho,tall})
  .map(([kind,build])=>prop('fan-'+kind,1500,build))

// Venue corner stones in metres east and south, as in src/world.js.
const venues={
  irving:[13,-24,'goblin','moth'], townhall:[-9,-24,'caroler','lamb'], bowery:[20,-8,'moth','fish'],
  lpr:[-26,-8,'alien','fish'], terminal5:[-26,-42,'alien','goblin'], carnegie:[-9,-42,'lamb','caroler']
}
// tempoPhase is a share of one beat, so a row never moves like one machine.
export function crowd() {
  const rows=[], add=(kind,stop,x,y,z,yaw,more={})=>
    rows.push({mesh:'prop/fan-'+kind,stop,pos:[x,y,z],yaw,tempoPhase:Math.round(100*((rows.length*.382)%1))/100,tall:kind==='tall',...more})
  for(const [stop,[x,z,one,two]] of Object.entries(venues)) {
    // Two on top of the speakers, two at the corners of the deck.
    add(one,stop,x-4.34,3.125,z+1.52,.5)
    add(two,stop,x+4.34,3.125,z+1.52,-.5)
    add(two,stop,x-3.3,.68,z+2.95,.61)
    add(one,stop,x+3.3,.68,z+2.95,-.61)
  }
  add('goblin','bowery',17.5,0,-3.2,.8)
  add('moth','lpr',-29.5,0,-3.2,.8)
  // Directly in front of the balcony attendant, give or take a shoulder.
  add('tall','terminal5',-24.2,0,-36.8,.25)
  // The splash zone. The gap in the front row is Snazzica's seat.
  for(const [x,z,yaw] of [[7,56.1,2.4],[8.2,55.6,2.2],[9.6,55.6,1.8],[12.4,55.6,-1.9]])add('poncho','sideshow',x,0,z,yaw)
  // Along the marathon, where the bridges come down and at the finish.
  for(const [kind,x,z,yaw] of [['goblin',-27.9,42.4,-2.6],['caroler',15.2,37,.2],['lamb',16.5,36.8,-.1],
    ['alien',57.1,2.6,1.1],['fish',57.3,-25.3,1.2],['moth',26.2,-27.2,.9],['goblin',26,-26,1.3],
    ['alien',8.2,-55.5,-.5],['goblin',-2.7,-56.3,-.5],['moth',-2.7,-51.8,-2.4]])add(kind,'marathon',x,0,z,yaw)
  // Luna Park, on somebody's day off. They are only looking.
  for(const [kind,x,z,yaw] of [['moth',87.9,54.8,.5],['caroler',89.1,55.3,-.6],['fish',90.2,57.4,.7],
    ['alien',91.2,58.3,-.7],['lamb',86,64,2.4],['goblin',88.4,62.2,.6]])add(kind,'luna',x,.028,z,yaw,{sway:true})
  return rows
}
