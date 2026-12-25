// The pieces people build with, sculpted. Each one fits a cell of one metre,
// stands on its floor at the origin and faces +Z. Their records are in
// blocks/things.js, and the bake writes them to Cast.bin as prop/piece-<id>.
import {cold,felt,metal,prop,satin} from './props.js'

// pieces2.js carries on from here with the same tools.
export const up=Math.PI/2, turn=2*Math.PI, sides=[-1,1]
export const walnut='#855039', oak='#d18b4a', brass='#ffb548', cream='#fff1c9', chrome='#d7e4ee'
export const iron='#34304a', edge='#5a5478', ink='#2a2138', berry='#c73359', cherry='#e2255a'
export const enamel={detail:'gloss',rough:.25}, wood={rough:.55,k:.01}, crisp={skin:null}
export const shiny={...metal,skin:null}, velvet={fuzz:.6,rough:.8,k:.03}, fur={fuzz:.9,rough:.9,detail:'fur',k:.03}

// Extra points along a line, rounding every corner but the ones that ask to
// stay sharp with a fourth number.
export function bend(points,n=2) {
  const out=[], at=i=>points[Math.max(0,Math.min(points.length-1,i))]
  points.slice(0,-1).forEach((p,i)=>{
    const q=at(i+1), a=p[3]?p:at(i-1), d=q[3]?q:at(i+2)
    for(let k=0;k<n;k++) {
      const t=k/n, u=t*t, v=u*t
      out.push([0,1,2].map(c=>.5*(2*p[c]+(q[c]-a[c])*t+(2*a[c]-5*p[c]+4*q[c]-d[c])*u+(3*p[c]-a[c]-3*q[c]+d[c])*v)))
    }
  })
  return [...out,points.at(-1).slice(0,3)]
}

// A few more tools on top of the ones in props.js.
export const kit=(id,budget,build)=>prop('piece-'+id,budget,rig=>{
  const {b,rope}=rig
  build({...rig,
    // Coin facing the camera.
    disc(x,y,z,r,deep,color,opts,glow=false) {b(x,y,z,deep,2*r,2*r,color,glow,0,up,'tube',opts)},
    // A flat oval sticker. A ball that thin would cost seven times as much.
    spot(x,y,z,w,h,deep,color,opts,glow=false) {b(x,y,z,deep,h,w,color,glow,0,up,'tube',opts)},
    // Box turned about X. A positive angle lifts its far edge.
    lean(x,y,z,w,h,d,angle,color,opts,glow=false,shape='box') {b(x,y,z,d,h,w,color,glow,angle,up,shape,opts)},
    // Flat hoop, or part of one, lying down or facing the camera.
    hoop(x,y,z,rx,rz,r,color,opts,{from=0,to=1,steps=18,upright=false,glow=false}={}) {
      rope(Array.from({length:steps+1},(_,i)=>{
        const a=turn*(from+(to-from)*i/steps), u=rx*Math.cos(a), v=rz*Math.sin(a)
        return upright?[x+u,y+v,z]:[x+u,y,z+v]
      }),r,color,opts,glow)
    },
    // Four pads and a heel, as printed on half the things in this city.
    paw(x,y,z,s,color,opts,deep=.03,glow=false) {
      if(opts.skin===null&&deep<.02)return [[0,-.16,.62,.5],[-.37,.12,.24,.3],[-.14,.33,.27,.32],[.14,.33,.27,.32],[.37,.12,.24,.3]]
        .forEach(([u,v,w,h])=>b(x+u*s,y+v*s,z,deep,h*s,w*s,color,glow,0,up,'tube',opts))
      b(x,y-.16*s,z,.62*s,.5*s,deep,color,glow,0,0,'oval',opts)
      for(const [u,v,w] of [[-.37,.12,.24],[-.14,.33,.27],[.14,.33,.27],[.37,.12,.24]])
        b(x+u*s,y+v*s,z,w*s,.32*s,deep,color,glow,-.5*u,0,'oval',opts)
    }})
})

function sofa({b,post}) {
  const wine='#b83b5a'
  b(0,.27,.03,.9,.22,.86,'#88294f',false,0,0,'soft',{skin:'seat',...velvet})
  b(0,.42,.1,.68,.2,.68,'#dc515d',false,0,0,'soft',{skin:'cushion',...velvet})
  b(0,.62,-.33,.88,.66,.26,wine,false,0,0,'soft',{skin:'back',...velvet})
  b(0,.86,-.33,.6,.24,.24,wine,false,0,0,'oval',{skin:'back',...velvet})
  for(const i of sides) {
    b(i*.4,.44,.06,.18,.34,.78,wine,false,0,0,'soft',{skin:'back',...velvet})
    b(i*.4,.58,.06,.8,.19,.19,wine,false,0,up,'tube',{skin:'back',...velvet})
    for(const j of sides)post(i*.34,0,j*.32+.02,.18,.04,walnut,crisp)
  }
  for(const j of [-1,0,1])b(j*.18,.66,-.2,.05,.05,.03,brass,false,0,0,'oval',shiny)
}

function stove({b,post,span,disc,hoop}) {
  const mint='#8fd3c4'
  b(0,.41,0,.92,.72,.84,mint,false,0,0,'box',{skin:'body',k:.03,...enamel})
  b(0,.03,0,.84,.06,.78,iron,false,0,0,'box',crisp)
  b(0,.8,0,.96,.05,.9,cream,false,0,0,'box',{skin:'top',k:.01,...enamel})
  b(0,.9,-.4,.92,.2,.08,mint,false,0,0,'soft',{skin:'splash',...enamel})
  b(0,.35,.42,.7,.38,.05,'#4b9b8e',false,0,0,'box',{skin:'door',k:.01,...enamel})
  b(0,.34,.445,.46,.22,.02,'#ffb458',true,0,0,'box',crisp)
  // Something is rising in there.
  b(0,.29,.455,.24,.12,.016,'#a8562c',false,0,0,'oval',crisp)
  span([-.28,.59,.475],[.28,.59,.475],.035,.035,chrome,'tube',shiny)
  for(const i of sides) for(const j of sides) {
    post(i*.23,.825,j*.2,.012,.14,iron,crisp)
    post(i*.23,.83,j*.2,.014,.09,edge,crisp)
  }
  for(let i=0;i<4;i++)disc(-.3+i*.2,.71,.43,.04,.05,i===2?cherry:cream,{...crisp,rough:.3})
  // Kettle's on.
  b(.23,.9,.2,.27,.13,.27,cherry,false,0,0,'soft',{skin:'kettle',k:.02,...enamel})
  span([.33,.88,.2],[.45,.955,.2],.055,.055,cherry,'tube',{skin:'kettle',k:.02,...enamel})
  hoop(.23,.93,.2,.095,.055,.013,ink,{skin:'grip'},{from:0,to:.5,steps:6,upright:true})
}

function radio({b,post,span,disc}) {
  b(0,.36,0,.86,.56,.36,'#e07a4f',false,0,0,'soft',{skin:'case',k:.02,detail:'gloss',rough:.35})
  b(0,.36,.13,.72,.42,.14,cream,false,0,0,'soft',{skin:'face',k:.01,rough:.6})
  b(-.17,.36,.2,.3,.3,.03,'#8a4a35',false,0,0,'soft',{skin:null,detail:'denim'})
  b(.18,.44,.2,.26,.1,.03,'#ffd98a',true,0,0,'box',crisp)
  b(.13,.44,.217,.016,.1,.012,cherry,false,0,0,'box',crisp)
  for(const i of [0,1])disc(.1+.16*i,.29,.2,.045,.06,brass,shiny)
  span([-.28,.64,0],[.28,.64,0],.05,.07,'#8a4a35','tube',{skin:'handle',k:.03,detail:'leather'})
  for(const i of sides) {
    span([i*.28,.6,0],[i*.28,.65,0],.05,.05,brass,'tube',shiny)
    for(const j of sides)post(i*.3,0,j*.1,.12,.034,walnut,{skin:'legs',k:.004,...wood})
  }
  span([.34,.6,-.1],[.46,.96,-.1],.018,.018,chrome,'tube',shiny)
  b(.462,.966,-.1,.045,.045,.045,cherry,false,0,0,'oval',crisp)
}

// Bottom half of a front door. Frame and leaf run on into the fanlight.
const door='#1f5f57', panel='#2f7d70', stone='#8c4a40', sill='#9b5d50'
function doorframe({b}) {
  for(const i of sides) {
    b(i*.425,.5,.03,.15,1,.42,stone,false,0,0,'box',crisp)
    b(i*.325,.5,.06,.05,1,.3,cream,false,0,0,'box',crisp)
  }
}
function stoopdoor(rig) {
  const {b,span,disc}=rig, black='#2c2434'
  doorframe(rig)
  b(0,.5,-.02,.6,1,.18,door,false,0,0,'box',{...crisp,...enamel})
  b(0,.04,.12,.84,.08,.34,sill,false,0,0,'box',{skin:'step',k:.01})
  for(const i of sides)b(i*.145,.83,.08,.23,.24,.035,panel,false,0,0,'box',{skin:'panel'+i,...enamel})
  b(0,.36,.08,.5,.2,.035,panel,false,0,0,'box',{skin:'panel',...enamel})
  b(0,.16,.08,.58,.13,.02,brass,false,0,0,'box',shiny)
  // The mail slot, currently occupied.
  b(0,.585,.085,.42,.15,.04,brass,false,0,0,'box',{skin:'slot',k:.01,...metal})
  b(0,.585,.108,.33,.08,.012,ink,false,0,0,'box',crisp)
  span([-.04,.585,.05],[-.05,.57,.25],.12,.13,black,'tube',{skin:'paw',...fur})
  b(-.053,.54,.3,.19,.15,.16,'#fff6ea',false,0,0,'oval',{skin:'paw',...fur,k:.012})
  for(const i of [-1,0,1])b(-.053+i*.06,.525-.006*i*i,.352,.068,.09,.08,'#ffffff',false,0,0,'oval',{skin:null,fuzz:.8,rough:.9})
  disc(.26,.66,.1,.04,.03,brass,shiny)
  b(.26,.66,.14,.085,.085,.075,brass,false,0,0,'oval',shiny)
}

function fanlight(rig) {
  const {b,span,disc,hoop,paw}=rig
  for(const i of sides) {
    b(i*.425,.465,.03,.15,.93,.42,stone,false,0,0,'box',crisp)
    b(i*.325,.2,.06,.05,.4,.3,cream,false,0,0,'box',crisp)
  }
  b(0,.965,.03,1,.07,.46,sill,false,0,0,'box',crisp)
  b(0,.2,-.02,.6,.4,.18,door,false,0,0,'box',{...crisp,...enamel})
  for(const i of sides)b(i*.145,.17,.08,.23,.26,.035,panel,false,0,0,'box',{skin:'panel'+i,...enamel})
  // A brass paw to knock with.
  disc(0,.21,.11,.13,.03,'#8a3d2c',{skin:null,...metal})
  paw(0,.205,.145,.23,brass,{skin:'knocker',k:.006,...metal},.07)
  b(0,.435,.07,.7,.07,.32,cream,false,0,0,'box',crisp)
  b(0,.7,-.08,.7,.46,.2,stone,false,0,0,'box',crisp)
  // Half a wheel of light, sunk behind the bar.
  b(0,.47,.03,.05,.8,.66,'#ffc86a',true,0,up,'tube',crisp)
  hoop(0,.47,.08,.325,.395,.032,cream,{skin:'arch',k:.01},{from:0,to:.5,steps:12,upright:true})
  hoop(0,.47,.075,.12,.13,.022,door,{skin:'spokes',k:.008},{from:0,to:.5,steps:6,upright:true})
  for(const a of [.22,.41,.59,.78])
    span([.12*Math.cos(a*Math.PI),.47+.13*Math.sin(a*Math.PI),.075],[.32*Math.cos(a*Math.PI),.47+.39*Math.sin(a*Math.PI),.075],.032,.032,door,'tube',{skin:'spokes',k:.008})
  b(0,.875,.12,.13,.14,.14,sill,false,0,0,'box',{skin:'key',k:.02})
}

// Whoever lives here is asleep, and has left the cat in charge.
function catwindow({b,span,rope}) {
  const frame='#fff1e0', black='#332a40', red=berry
  b(0,.5,-.1,.84,.84,.05,'#ffc86a',true,0,0,'box',crisp)
  for(const i of sides) {
    b(i*.45,.5,-.04,.1,1,.24,frame,false,0,0,'box',{skin:'frame',k:.01,rough:.5})
    // Curtains, tied back with cord.
    b(i*.31,.72,-.01,.26,.42,.1,red,false,i*.3,0,'soft',{skin:'curtain'+i,...velvet})
    b(i*.37,.44,-.01,.12,.2,.1,red,false,0,0,'soft',{skin:'curtain'+i,...velvet})
    b(i*.375,.27,0,.17,.28,.11,red,false,i*-.1,0,'soft',{skin:'curtain'+i,...velvet})
    b(i*.37,.45,.01,.15,.05,.13,brass,false,i*.15,0,'soft',{skin:null,...satin})
  }
  b(0,.955,-.04,1,.09,.24,frame,false,0,0,'box',{skin:'frame',k:.01,rough:.5})
  b(0,.87,.02,.82,.1,.12,red,false,0,0,'soft',{skin:'pelmet',...velvet})
  b(0,.045,.08,1,.09,.5,frame,false,0,0,'box',{skin:'frame',k:.01,rough:.5})
  // The cat came with it.
  const coat={skin:'cat',...fur}
  b(-.02,.24,.12,.3,.32,.25,black,false,0,0,'oval',coat)
  b(-.02,.15,.13,.36,.16,.3,black,false,0,0,'oval',coat)
  b(0,.47,.15,.27,.23,.23,black,false,.06,0,'oval',coat)
  for(const i of sides) {
    span([i*.085,.53,.14],[i*.115+.005,.665,.13],.12,.075,black,'cone',{...coat,k:.02})
    b(i*.058,.485,.255,.062,.075,.02,'#a4ff9a',true,0,i*.3,'oval',crisp)
    b(i*.058,.485,.266,.018,.06,.012,ink,false,0,i*.3,'oval',crisp)
    b(i*.07,.105,.25,.1,.07,.1,'#fff6ea',false,0,0,'oval',{skin:'socks',k:.01,fuzz:.7})
  }
  b(0,.44,.262,.03,.022,.02,'#ff8fae',false,0,0,'oval',crisp)
  rope([[.1,.14,.08],[.22,.13,.18],[.27,.13,.3],[.27,.1,.365],[.265,.05,.375]],.04,black,{skin:'tail',...fur})
}

function tub({b,post,span,hoop}) {
  const white='#fff6ea', bath={skin:'tub',k:.03,...enamel}
  b(0,.44,0,.9,.66,.62,white,false,0,0,'oval',bath)
  b(0,.4,0,.84,.4,.56,white,false,0,0,'soft',bath)
  b(-.36,.62,0,.18,.26,.42,white,false,.35,0,'oval',bath)
  b(0,.92,0,1.2,.6,.9,white,false,0,0,'box',{...bath,cut:true,k:.006})
  b(0,.62,0,.78,.34,.5,white,false,0,0,'oval',{...bath,cut:true,k:.01})
  hoop(0,.625,0,.42,.285,.04,white,{...bath,k:.02},{steps:18})
  b(0,.56,0,.8,.05,.53,'#6fd3de',false,0,0,'oval',{skin:'water',k:.02,detail:'gloss',rough:.12})
  for(const [x,z,s] of [[-.27,.1,.15],[-.31,-.05,.17],[-.2,-.12,.13],[.3,-.13,.11]])
    b(x,.6,z,s,s*.9,s,'#ffffff',false,0,0,'oval',{skin:'foam',k:.02,rough:.7,fuzz:.4})
  // Claws.
  for(const i of sides) for(const j of sides) {
    span([i*.25,.26,j*.17],[i*.33,.07,j*.23],.1,.1,brass,'tube',{skin:'claw'+i+j,k:.02,...metal})
    b(i*.345,.05,j*.24,.13,.1,.12,brass,false,0,0,'oval',{skin:'claw'+i+j,k:.02,...metal})
  }
  // He was here first.
  const rubber={skin:'duck',k:.02,rough:.35,detail:'gloss'}, yellow='#ffce3a'
  b(.08,.655,.04,.3,.18,.22,yellow,false,.08,.5,'oval',rubber)
  span([.17,.67,-.01],[.245,.775,-.055],.11,.12,yellow,'cone',rubber)
  b(0,.81,.085,.19,.185,.185,yellow,false,0,0,'oval',rubber)
  b(-.09,.79,.137,.11,.042,.09,'#ff7a2c',false,0,.5,'oval',{skin:null,rough:.4})
  for(const [x,z,r] of [[.005,.177,.1],[-.09,.062,-1.25]])b(x,.84,z,.036,.044,.022,ink,false,0,r,'oval',crisp)
  // Taps at the shallow end.
  span([.42,.62,0],[.42,.82,0],.05,.05,brass,'tube',{skin:'tap',k:.01,...metal})
  span([.42,.8,0],[.32,.77,0],.05,.05,brass,'tube',{skin:'tap',k:.01,...metal})
  for(const j of sides)b(.42,.7,j*.1,.06,.07,.11,j>0?'#7fb8e8':cherry,false,0,0,'soft',crisp)
}

function floorlamp({b,post,drum,span,hoop}) {
  const rose='#e86f7c', amber='#ffb45c'
  post(0,0,0,.045,.19,brass,{skin:'foot',k:.02,...metal})
  b(0,.05,0,.24,.08,.24,brass,false,0,0,'oval',{skin:'foot',k:.02,...metal})
  post(0,.04,0,.86,.022,brass,shiny)
  b(0,.34,0,.075,.09,.075,brass,false,0,0,'oval',shiny)
  // Silk over a warm bulb, gathered at the top and flaring at the hem.
  const silk={skin:'shade',k:.03,rough:.7,fuzz:.35}, tip=.03
  drum('shade',0,.66,0,.27,.3,.13,rose,silk)
  b(0,.68,0,.6,.07,.6,rose,false,0,0,'oval',silk)
  for(let i=0;i<8;i++) {
    const a=i*turn/8+.2
    span([.31*Math.cos(a),.66,.31*Math.sin(a)],[.12*Math.cos(a),.95,.12*Math.sin(a)],.035,.05,'#fbb0ac','tube',{skin:'shade',paint:true,feather:.012})
  }
  b(0,.645,0,.54,.05,.54,amber,true,0,0,'oval',{skin:'bulb'})
  hoop(0,.655,0,.292,.292,.022,brass,{skin:'braid',k:.008,...satin},{steps:20})
  for(let i=0;i<18;i++) {
    const a=i*turn/18, x=.292*Math.cos(a), z=.292*Math.sin(a)
    span([x,.665,z],[x*1.03,.535+tip*(i%2),z*1.03],.058,.058,amber,'tube',{skin:'fringe',k:.004,rough:.8},true)
  }
  post(0,.92,0,.035,.055,brass,shiny)
  b(0,.965,0,.065,.065,.065,brass,false,0,0,'oval',shiny)
  // One moth, fully committed.
  for(const i of sides)b(.15+i*.055,.85,.19-i*.05,.17,.12,.022,'#fff1dc',false,i*.5,.78,'oval',{skin:null,fuzz:.7})
  b(.157,.835,.195,.035,.13,.04,'#a5785a',false,0,.78,'oval',{skin:null,fuzz:.6})
  span([.16,.6,.1],[.16,.42,.1],.012,.012,brass,'tube',shiny)
  b(.16,.41,.1,.045,.05,.045,cherry,false,0,0,'oval',crisp)
}

const plate=({b},color=ink)=>{
  b(0,.5,-.07,.98,.9,.1,color,false,0,0,'box',{skin:'plate',k:.03,rough:.5})
  for(const i of sides) for(const j of sides)b(i*.42,.5+j*.38,-.012,.045,.045,.03,chrome,false,0,0,'oval',shiny)
}
function neoncat(rig) {
  const {b,rope,span,hoop}=rig, mint='#51ffd7', tube={skin:'neon',k:.004}
  plate(rig)
  // One line, never lifted: ear, ear, back, tail.
  const line=list=>rope(bend(list.map(([x,y,sharp])=>[x,y,.03,sharp])),.025,mint,tube,true)
  line([[-.1,.165],[-.21,.19],[-.24,.3],[-.2,.42],[-.25,.52],[-.24,.65],[-.225,.8,1],[-.13,.715],[-.01,.715],[.085,.8,1],[.1,.65],[.11,.52],[.06,.42],[.13,.32],[.15,.22],[.1,.165],[-.1,.165]])
  line([[.13,.175],[.26,.165],[.35,.24],[.36,.36],[.29,.46],[.3,.57],[.39,.6]])
  for(const i of sides) {
    hoop(-.07+i*.085,.6,.03,.032,.03,.014,mint,{skin:'eye'+i,k:.004},{from:.02,to:.48,steps:4,upright:true,glow:true})
    span([-.07+i*.1,.535,.03],[-.07+i*.215,.545+.01*i,.03],.016,.016,'#ff8fae','tube',crisp,true)
  }
  b(-.07,.55,.035,.06,.045,.04,'#ff5f93',true,0,0,'oval',crisp)
}

function sheetghost({b,span,bow,post}) {
  const white='#f4f2ff', sheet={skin:'sheet',k:.06,rough:.9,fuzz:.5}
  b(0,.7,0,.46,.5,.44,white,false,.05,0,'oval',sheet)
  b(.01,.46,0,.5,.62,.46,white,false,0,0,'soft',sheet)
  b(.01,.28,0,.62,.34,.58,white,false,0,0,'soft',sheet)
  // Hem in folds, and arms held up for effect.
  for(let i=0;i<9;i++) {
    const a=i*turn/9+.2, r=.265+.02*(i%2)
    span([.7*r*Math.cos(a),.5,.7*r*Math.sin(a)],[1.12*r*Math.cos(a),.09+.03*(i%3),1.08*r*Math.sin(a)],.2,.2,white,'tube',{...sheet,k:.03})
  }
  for(const i of sides) {
    span([i*.16,.5,.05],[i*.37,.63+.05*i,.16],.19,.17,white,'tube',sheet)
    b(i*.385,.63+.05*i,.17,.17,.17,.15,white,false,0,0,'oval',sheet)
    b(i*.09,.75,.185,.115,.18,.07,ink,false,-i*.08,i*.25,'oval',{skin:'eye'+i,rough:.2,detail:'gloss'})
    b(i*.09+.02,.795,.217,.026,.032,.014,'#ffffff',true,0,0,'oval',crisp)
    b(i*.165,.655,.17,.1,.06,.08,'#f7b4c8',false,0,i*.5,'oval',{skin:'sheet',paint:true,feather:.02})
    // Dressed for the building, down to the shoes.
    b(i*.11,.045,.27,.15,.09,.2,'#6b3a2c',false,0,i*.2,'soft',{skin:'shoe'+i,...enamel})
  }
  b(.0,.645,.222,.05,.055,.04,ink,false,0,0,'oval',{skin:null,rough:.4})
  b(0,.03,0,.44,.06,.42,ink,false,0,0,'box',{skin:'dark',rough:1})
  bow(0,.53,.27,.37,cherry,'#98173e',{tails:false,tilt:.2,depth:.4})
  // Mended once.
  b(.17,.29,.27,.17,.16,.3,'#41c5aa',false,.2,.4,'box',{skin:'sheet',paint:true,detail:'denim'})
}

function fridge({b,span,post,lean,rope}) {
  const coral='#f2a7a0', coat={skin:'body',k:.04,...enamel}
  b(0,.73,-.03,.85,.48,.77,coral,false,0,0,'soft',coat)
  b(0,.44,-.03,.84,.76,.76,coral,false,0,0,'box',coat)
  b(0,.63,.36,1,.022,.12,coral,false,0,0,'box',{...coat,cut:true,k:.008})
  for(const i of sides)b(i*.3,.025,0,.14,.05,.6,iron,false,0,0,'box',crisp)
  for(const [y,h] of [[.74,.13],[.44,.26]]) {
    span([-.31,y-h/2,.4],[-.31,y+h/2,.4],.05,.05,chrome,'tube',shiny)
    for(const i of sides)span([-.31,y+i*h*.42,.33],[-.31,y+i*h*.42,.4],.04,.04,chrome,'tube',shiny)
  }
  b(.22,.76,.35,.2,.06,.03,chrome,false,0,0,'soft',shiny)
  // Six magnets, one menu, no mustard.
  b(.17,.45,.352,.25,.32,.012,'#fff6e2',false,-.06,0,'box',{skin:null,...{rough:.8}})
  b(.178,.565,.36,.18,.045,.012,berry,false,-.06,0,'box',crisp)
  for(const [y,w] of [[.49,.17],[.44,.13],[.39,.16],[.34,.1]])b(.17-.085+w/2,y,.36,w,.018,.01,'#8b7f98',false,-.06,0,'box',crisp)
  b(.165,.61,.375,.075,.07,.03,'#ffce3a',false,0,0,'oval',crisp)
  const magnet=(x,y,s,color,shape='soft',tilt=0)=>b(x,y,.36,s,s,.035,color,false,tilt,0,shape,{skin:null,rough:.35})
  magnet(-.12,.57,.085,'#41c5aa','soft',.2)
  magnet(-.03,.44,.08,'#5a86e0','oval')
  magnet(-.15,.38,.075,'#8a5fc0','box',.5)
  magnet(.03,.735,.085,'#41c5aa','box',-.25)
  // The heart, straight from the pound.
  for(const i of sides)b(-.13+i*.026,.76,.365,.075,.12,.04,cherry,false,i*-.6,0,'oval',{skin:'heart',k:.008,rough:.35})
}

function turntable({b,post,span,disc,lean}) {
  const black='#2b2433'
  for(const i of sides) for(const j of sides)span([i*.33,.3,j*.2],[i*.375,.012,j*.245],.07,.07,walnut,'tube',{skin:'legs',k:.004,...wood})
  b(0,.43,0,.96,.3,.72,walnut,false,0,0,'box',{skin:'case',k:.02,...wood})
  b(0,.585,.0,.9,.03,.66,'#e8c48c',false,0,0,'box',{...crisp,rough:.5})
  // Records in the rack below.
  b(0,.41,.34,.84,.2,.06,ink,false,0,0,'box',crisp)
  for(const [i,c] of [berry,'#41c5aa','#ffce3a',cream,'#5a86e0','#ee7a3c','#8a5fc0',cream,berry,'#41c5aa'].entries())
    b(-.35+i*.062+(i>7)*.09,.4-.006*(i%3),.35,.042,.17,.05,c,false,i===9?.35:i===8?.22:0,0,'box',{...crisp,rough:.7})
  post(-.1,.6,.03,.02,.29,chrome,{skin:null,...metal})
  const vinyl={skin:'vinyl',k:.004,detail:'gloss',rough:.2}
  post(-.1,.612,.03,.03,.275,black,vinyl)
  for(const [r,c] of [[.21,'#4a4058'],[.17,black],[.1,cherry]])post(-.1,.6,.03,.1,r,c,{skin:'vinyl',paint:true})
  post(-.1,.65,.03,.03,.014,chrome,shiny)
  // The arm, down in the groove.
  post(.33,.6,-.17,.09,.05,brass,shiny)
  span([.33,.7,-.17],[.3,.69,.1],.03,.03,brass,'tube',shiny)
  span([.3,.69,.1],[.12,.665,.17],.03,.03,brass,'tube',shiny)
  b(.1,.66,.175,.08,.04,.05,cream,false,0,.4,'box',crisp)
  for(const j of [0,1])post(.35,.6,.12+j*.11,.03,.035,j?cherry:cream,crisp)
  // Lid propped open.
  lean(0,.78,-.38,.94,.05,.42,1.32,walnut,{...crisp,...wood})
  lean(0,.785,-.35,.82,.03,.32,1.32,'#d85f6d',{skin:null,...felt})
}

function kennel({b,post,disc,span,paw}) {
  const brown='#a8604f', green=door
  b(0,.44,-.08,.86,.8,.7,brown,false,0,0,'box',{skin:'house',k:.015,rough:.85})
  for(const y of [.2,.32,.44,.56])b(0,y,-.08,.9,.012,.74,'#8a4a3e',false,0,0,'box',{skin:'house',paint:true})
  b(0,.02,-.06,.94,.04,.78,stone,false,0,0,'box',{skin:'base',k:.01})
  // Cornice and a tar roof, like everybody else on the block.
  b(0,.87,-.05,.96,.09,.8,'#6f9a86',false,0,0,'box',{skin:'cornice',k:.012})
  b(0,.8,-.05,.9,.06,.74,'#4f6f62',false,0,0,'box',{skin:'cornice',k:.012})
  for(let i=0;i<5;i++)b(-.34+i*.17,.785,.31,.06,.09,.06,'#6f9a86',false,0,0,'box',crisp)
  b(0,.915,-.06,.86,.03,.7,'#4a4058',false,0,0,'box',crisp)
  b(-.2,.93,-.16,.46,.08,.4,'#f4f2ff',false,0,0,'soft',{...cold,k:.03})
  // Door, wide enough for a chin.
  b(0,.27,.26,.42,.46,.06,cream,false,0,0,'box',{skin:'arch',k:.02})
  disc(0,.5,.26,.21,.06,cream,{skin:'arch',k:.02})
  b(0,.27,.27,.33,.48,.06,ink,false,0,0,'box',{skin:'way',k:.01})
  disc(0,.5,.27,.165,.06,ink,{skin:'way',k:.01})
  // It is ajar. It is always ajar.
  b(.235,.29,.35,.24,.44,.04,green,false,0,-1.05,'box',{skin:'leaf',k:.01,...enamel})
  b(.25,.3,.375,.045,.045,.045,brass,false,0,0,'oval',shiny)
  for(const i of sides) {
    b(i*.32,.6,.27,.15,.2,.03,'#ffc86a',true,0,0,'box',crisp)
    b(i*.32,.6,.283,.02,.2,.02,cream,false,0,0,'box',crisp)
    b(i*.32,.6,.283,.15,.02,.02,cream,false,0,0,'box',crisp)
    b(i*.32,.48,.29,.2,.035,.06,cream,false,0,0,'box',crisp)
  }
  // Two steps down.
  b(0,.06,.36,.5,.12,.2,sill,false,0,0,'box',{skin:'stoop',k:.008})
  b(0,.03,.44,.5,.06,.11,sill,false,0,0,'box',{skin:'stoop',k:.008})
  // Her name in bone.
  const bone={skin:'bone',k:.015,...enamel}, pink='#ff5fa2'
  span([-.13,.86,.38],[.13,.86,.38],.08,.07,pink,'tube',bone)
  for(const i of sides) for(const j of sides)b(i*.155,.86+j*.045,.38,.11,.11,.08,pink,false,0,0,'oval',bone)
}

function bigbed({b,post,rope,lean}) {
  const duvet='#fff1e0', puff={skin:'duvet',k:.035,rough:.9,fuzz:.4}
  b(0,.44,-.46,1,.72,.08,walnut,false,0,0,'box',{...crisp,...wood})
  b(0,.83,-.46,.8,.12,.08,walnut,false,0,0,'soft',{skin:'head',...wood})
  for(const i of sides) {
    post(i*.45,0,-.44,.9,.045,walnut,crisp)
    b(i*.45,.925,-.44,.1,.1,.1,brass,false,0,0,'oval',shiny)
    b(i*.44,.07,.3,.1,.14,.1,walnut,false,0,0,'box',crisp)
  }
  b(0,.19,-.02,1,.12,.8,walnut,false,0,0,'box',{...crisp,...wood})
  b(0,.32,-.02,.98,.14,.78,'#f7dfe6',false,0,0,'box',{...crisp,rough:.9})
  // Goose down, stitched in squares.
  b(0,.4,.08,.99,.16,.6,duvet,false,0,0,'box',{...puff,k:.02})
  b(0,.3,.35,.99,.26,.09,duvet,false,0,0,'box',{...puff,k:.02})
  for(const i of [-1,0,1]) {
    for(const j of [0,1])b(i*.314,.47,.06+j*.235,.33,.16,.26,duvet,false,0,0,'soft',{...puff,k:.012})
    b(i*.314,.31,.355,.325,.24,.13,duvet,false,0,0,'soft',{...puff,k:.012})
  }
  b(0,.5,-.13,1,.13,.18,berry,false,0,0,'soft',{skin:'fold',rough:.9,fuzz:.5,k:.02})
  b(0,.47,-.12,1,.1,.15,berry,false,0,0,'box',{skin:'fold',rough:.9,fuzz:.5,k:.02})
  for(const i of sides)b(i*.235,.52,-.31,.42,.2,.25,i<0?'#ffffff':'#fbdfe8',false,i*.08,i*.06,'soft',{skin:'pillow'+i,rough:.9,fuzz:.4})
  // Book, abandoned at the good part.
  for(const i of sides)b(.24+i*.075,.59,.13,.17,.025,.2,'#2f9f97',false,-i*.45,0,'box',{skin:null,rough:.6})
  // Slippers with opinions.
  for(const i of [0,1]) {
    const x=-.33+i*.17, z=.445
    b(x,.045,z,.12,.09,.11,'#f7a8c4',false,0,0,'soft',{skin:'slipper'+i,k:.015,fuzz:.8,rough:.9})
    for(const j of sides)b(x+j*.032,.115,z-.02,.042,.13,.036,'#f7a8c4',false,j*-.2,0,'oval',{skin:null,fuzz:.8,rough:.9})
  }
}

function cornice({b,disc,span}) {
  const paint='#7fae98', dark='#55796b', pale='#a9cdb9', plain={rough:.6}, trim={...plain,k:.004}
  // Courses from the wall up. They stop where the next begins, because the
  // ends stay visible at the corner of a building. The three widest are crisp
  // boxes: those keep a truly flat face, so a row of them has no seams.
  for(const [y,top,front,color,skin] of [[0,.1,.2,paint,'foot'],[.1,.52,.16,paint],[.52,.75,.12,dark],[.75,.82,.3,paint,'shelf'],[.82,.88,.41,pale,'lip'],[.88,1,.5,paint]])
    b(0,(y+top)/2,(front-.5)/2,1,top-y,front+.5,color,false,0,0,'box',skin?{...trim,skin}:{...crisp,...plain})
  // Teeth, eight to the metre so they carry on next door.
  for(let i=0;i<8;i++) if(i!==1&&i!==6)b(-.4375+i*.125,.685,.17,.07,.13,.15,pale,false,0,0,'box',{...trim,skin:'teeth'})
  for(const x of [-.3125,.3125]) {
    b(x,.62,.18,.13,.26,.17,paint,false,0,0,'box',{...trim,skin:'bracket'+x})
    b(x,.655,.27,.15,.19,.19,paint,false,0,0,'tube',{...trim,skin:'bracket'+x})
    b(x,.47,.2,.14,.12,.14,paint,false,0,0,'tube',{...trim,skin:'bracket'+x})
  }
  // Where the grand buildings put a goddess.
  const relief={skin:'face',k:.012,rough:.5}
  disc(0,.31,.165,.185,.03,pale,{...trim,skin:'medal'})
  b(0,.3,.2,.24,.2,.09,'#e3f3e6',false,0,0,'oval',relief)
  for(const i of sides) {
    span([i*.068,.36,.2],[i*.105,.485,.2],.105,.06,'#e3f3e6','cone',relief)
    b(i*.052,.315,.248,.046,.058,.034,'#3c5a50',false,0,0,'oval',{...trim,skin:'gaze'})
  }
  b(0,.268,.25,.044,.034,.034,'#3c5a50',false,0,0,'oval',{...trim,skin:'gaze'})
}

function counter({b,span,post}) {
  const teal='#2f7a70', light='#3f9184'
  b(0,.05,-.03,1,.1,.8,'#22403f',false,0,0,'box',crisp)
  b(0,.49,-.02,1,.78,.88,teal,false,0,0,'box',{...crisp,rough:.45})
  for(let i=0;i<4;i++)b(0,.94,(i-1.5)/4,1,.12,1/4,i%2?oak:'#e3a765',false,0,0,'box',{...crisp,rough:.5})
  for(const i of sides) {
    b(i*.245,.32,.425,.43,.4,.03,light,false,0,0,'box',{skin:'door'+i,k:.01,rough:.45})
    b(i*.245,.32,.444,.3,.27,.05,teal,false,0,0,'box',{skin:'door'+i,paint:true})
    b(i*.07,.43,.455,.06,.06,.05,brass,false,0,0,'oval',{skin:'knob'+i,k:.004,...metal})
  }
  // The left drawer never quite shuts.
  b(-.245,.7,.42,.43,.2,.09,light,false,0,0,'box',{skin:'drawer',k:.01,rough:.45})
  b(.245,.7,.42,.43,.2,.04,light,false,0,0,'box',{skin:'drawer2',k:.01,rough:.45})
  b(-.245,.7,.475,.13,.05,.045,brass,false,0,0,'soft',{skin:'pull',k:.004,...metal})
  span([.12,.72,.468],[.37,.72,.468],.028,.028,brass,'tube',shiny)
  // Tea towel.
  b(.25,.57,.478,.2,.32,.03,cream,false,.02,0,'box',{skin:'towel',k:.01,rough:.95,fuzz:.4})
  for(const y of [.46,.52,.65])b(.25,y,.478,.3,.03,.1,berry,false,.02,0,'box',{skin:'towel',paint:true})
}

function pizza({b,post,span,spot,lean,disc}) {
  const card='#f3e2c4', cheese='#ffcf5a', crust='#d8903f'
  const flat={skin:null,rough:.9}
  b(-.05,.03,-.03,.8,.04,.8,card,false,0,0,'box',flat)
  for(const i of sides) {
    b(-.05+i*.39,.075,-.03,.025,.13,.8,card,false,0,0,'box',flat)
    b(-.05,.075,-.03+i*.39,.8,.13,.025,card,false,0,0,'box',flat)
  }
  lean(-.05,.44,-.445,.8,.028,.7,1.49,card,flat)
  // The chef on the lid is somebody we know.
  const print=flat
  disc(-.05,.4,-.418,.2,.014,'#d8402f',print)
  spot(-.05,.38,-.404,.24,.19,.02,'#fff6ea',print)
  for(const i of sides) {
    span([-.05+i*.075,.43,-.41],[-.05+i*.105,.53,-.41],.1,.02,'#fff6ea','cone',print)
    spot(-.05+i*.05,.39,-.396,.032,.042,.014,ink,print)
  }
  spot(-.05,.35,-.396,.036,.027,.014,'#ff7f9c',print)
  b(-.05,.56,-.404,.17,.1,.02,'#ffffff',false,0,0,'box',print)
  // Seven slices of eight.
  const pie={skin:'pie',k:.012,rough:.45}, gap=[.36,.36]
  post(-.05,.06,-.03,.05,.36,cheese,pie)
  for(let i=0;i<18;i++) {
    const a=i*turn/18
    b(-.05+.335*Math.cos(a),.095,-.03+.335*Math.sin(a),.15,.075,.08,crust,false,0,up-a,'oval',{...pie,skin:'crust',rough:.8,k:.015})
  }
  const slice=skin=>{
    for(const a of [.31,.72])b(-.05+.3*Math.cos(up-a+.2),.12,-.03+.3*Math.sin(up-a+.2),.62,.2,.17,cheese,false,0,a-up-.2,'box',{skin,cut:true,k:.004})
  }
  slice('pie'); slice('crust')
  for(const [x,z] of [[-.22,-.18],[.0,-.24],[.14,-.1],[-.27,.04],[-.13,.16],[-.06,-.06]])
    post(x,.08,z,.1,.057,'#c93a2b',{skin:'pie',paint:true})
  for(const [x,z] of [[-.12,-.24],[.09,-.2],[-.2,.12],[.2,.02]])b(x,.115,z,.05,.02,.03,'#4d9a53',false,0,x*9,'box',crisp)
  // The missing one, and the witness.
  b(.13,.15,.415,.2,.035,.14,cheese,false,.08,up+1.45,'cone',{skin:null,rough:.45})
  b(.225,.145,.41,.045,.05,.15,crust,false,0,0,'box',{skin:null,rough:.8})
  const grey='#8f86a3', rat={skin:'rat',k:.025,fuzz:.8,rough:.9}
  b(.36,.1,.29,.19,.19,.24,grey,false,0,-.5,'oval',rat)
  b(.31,.19,.36,.15,.13,.16,grey,false,0,-.5,'oval',rat)
  b(.27,.175,.42,.07,.06,.08,grey,false,0,-.5,'oval',rat)
  for(const i of sides) {
    b(.325+i*.062,.27,.33+i*.035,.085,.09,.03,'#f3a9b8',false,0,-.5,'oval',{skin:null,rough:.6})
    b(.285+i*.045,.205,.432+i*.026-.012,.024,.03,.024,ink,false,0,-.5,'oval',crisp)
  }
  b(.247,.18,.455,.026,.024,.024,'#ff7f9c',false,0,0,'oval',crisp)
  span([.42,.05,.2],[.47,.04,-.02],.03,.03,'#f3a9b8','tube',crisp)
  span([.47,.04,-.02],[.45,.04,-.2],.024,.024,'#f3a9b8','cone',crisp)
}

function fishtank({b,span,post,rope}) {
  const frame='#3a4a66', sea='#2f7fc4'
  for(const i of sides) for(const j of sides)post(i*.38,0,j*.2,.2,.032,walnut,crisp)
  b(0,.215,0,.92,.07,.56,walnut,false,0,0,'box',{...crisp,...wood})
  b(0,.285,0,.9,.07,.54,frame,false,0,0,'box',{skin:'foot',k:.01,...enamel})
  for(const i of sides) {
    b(0,.915,i*.255,.9,.05,.035,frame,false,0,0,'box',{skin:'foot',k:.004,...enamel})
    b(i*.4325,.915,0,.035,.05,.475,frame,false,0,0,'box',{skin:'foot',k:.004,...enamel})
  }
  b(0,.955,-.225,.7,.05,.1,frame,false,0,0,'box',{skin:'lamp',k:.01,...enamel})
  for(const i of sides) for(const j of sides)b(i*.433,.6,j*.254,.034,.6,.034,frame,false,0,0,'box',{skin:'foot',k:.004,...enamel})
  // Glass would be too much to ask, so the light is in the water behind him.
  b(0,.6,-.235,.85,.6,.02,sea,true,0,0,'box',crisp)
  b(0,.34,0,.86,.06,.5,'#f0c98a',false,0,0,'soft',{skin:'sand',k:.03,rough:.95})
  b(-.28,.36,.1,.2,.08,.18,'#f0c98a',false,0,0,'oval',{skin:'sand',k:.03,rough:.95})
  // Weed.
  for(const [x,z,h,c] of [[-.34,-.12,.42,'#35b27a'],[-.26,-.16,.3,'#5fd39a'],[.37,-.12,.36,'#35b27a']])
    rope(bend([[x,.35,z],[x+.035,.35+h*.35,z],[x-.03,.35+h*.7,z],[x+.02,.35+h,z]]),.026,c,{skin:'weed'+x,k:.01})
  // His castle.
  const stone='#c9a3d8', keep={skin:'keep',k:.006,rough:.85}
  b(.22,.45,-.08,.24,.2,.16,stone,false,0,0,'box',keep)
  for(const i of sides) {
    post(.22+i*.12,.35,-.05,.29,.055,stone,keep)
    b(.22+i*.12,.71,-.05,.14,.14,.14,'#ff569b',false,up,0,'cone',{skin:null,rough:.6})
  }
  b(.22,.42,.01,.085,.14,.03,ink,false,0,0,'soft',crisp)
  // Himself, and the crown he voted for.
  const fish={skin:'fish',k:.02,...enamel}, gold='#ff7a2c'
  b(-.05,.63,.07,.36,.27,.2,gold,false,.06,-.35,'oval',fish)
  for(const i of sides)span([.09,.64,.02],[.28,.64+i*.13,-.05],.12,.05,gold,'lock',{...fish,k:.015})
  span([.02,.74,.045],[.12,.81,.01],.1,.035,'#ffa94a','lock',{...fish,k:.012})
  b(0,.58,.165,.14,.08,.03,'#ffb45c',false,-.5,-.35,'oval',{skin:null,...enamel})
  for(const [x,z,r] of [[-.125,.155,-.35],[-.185,.02,-1.9]]) {
    b(x,.67,z,.105,.11,.05,'#ffffff',false,0,r,'oval',crisp)
    b(x-(r<-1?.022:.004),.668,z+(r<-1?-.006:.024),.055,.065,.025,ink,false,0,r,'oval',crisp)
  }
  b(-.22,.6,.13,.05,.05,.09,'#ffa94a',false,0,-.35,'oval',crisp)
  post(-.09,.755,.08,.045,.055,brass,shiny)
  for(let i=0;i<4;i++) {const a=i*up+.5; b(-.09+.04*Math.cos(a),.815,.08+.04*Math.sin(a),.06,.035,.035,brass,false,up,0,'cone',shiny)}
  for(const [x,y,z,s] of [[-.27,.74,.12,.045],[-.3,.83,.08,.055]])b(x,y,z,s,s,s,'#c4f3ff',false,0,0,'oval',{skin:null,...enamel})
}

function jukebox({b,post,span,disc,hoop}) {
  const wood2='#a8542f', shell={skin:'shell',k:.02,detail:'gloss',rough:.5}
  b(0,.34,-.06,.8,.53,.54,wood2,false,0,0,'box',shell)
  b(0,.6,-.06,.54,.78,.8,wood2,false,0,up,'tube',shell)
  b(0,.04,-.03,.88,.08,.62,iron,false,0,0,'box',{...crisp,...enamel})
  // Two arches, bubbling.
  const arch=(r,color,name,z)=>{
    const line=[[-r,.12,z]]
    for(let i=0;i<=10;i++) {const a=Math.PI*(1-i/10); line.push([r*Math.cos(a),.6+r*.97*Math.sin(a),z])}
    span([-r,.12,z],[-r,.6,z],.065,.065,color,'tube',{skin:name,k:.004},true)
    span([r,.12,z],[r,.6,z],.065,.065,color,'tube',{skin:name,k:.004},true)
    hoop(0,.6,z,r,r*.97,.0325,color,{skin:name,k:.004},{from:0,to:.5,steps:12,upright:true,glow:true})
  }
  arch(.335,'#ff569b','pink',.215)
  arch(.255,'#3fe6cc','mint',.225)
  for(const i of sides) for(const y of [.25,.5])b(i*.295,y,.23,.2,.045,.07,brass,false,0,0,'box',shiny)
  // A lit window with the next record waiting.
  b(0,.6,.2,.06,.4,.4,'#ffb84a',true,0,up,'tube',crisp)
  b(0,.52,.2,.4,.16,.055,'#ffb84a',true,0,0,'box',crisp)
  disc(0,.64,.235,.13,.03,ink,{skin:null,...enamel})
  disc(0,.64,.245,.055,.03,cherry,crisp)
  span([.13,.74,.25],[.05,.66,.265],.025,.025,chrome,'tube',shiny)
  b(0,.46,.24,.42,.07,.05,cream,false,0,0,'box',{skin:null,rough:.5})
  for(let i=0;i<5;i++)b(-.15+i*.075,.46,.268,.045,.035,.02,[berry,'#41c5aa',berry,'#5a86e0',berry][i],false,0,0,'box',crisp)
  // Speaker cloth and a brass fan. Your quarter goes on the right.
  b(0,.25,.21,.42,.3,.03,'#6b2f3a',false,0,0,'box',{skin:null,detail:'denim'})
  for(let i=0;i<5;i++) {const a=(i-2)*.36; span([0,.11,.235],[.24*Math.sin(a),.11+.27*Math.cos(a),.235],.028,.03,brass,'tube',shiny)}
  b(0,.12,.24,.11,.09,.06,brass,false,0,0,'oval',shiny)
}

function monstera({b,span,drum,post,lean}) {
  const pot='#d8704c', leafy=['#3b9c68','#4cb079','#62c389']
  drum('pot',0,0,0,.3,.17,.24,pot,{k:.01,rough:.85})
  post(0,.25,0,.08,.262,'#e58a62',{skin:'lip',k:.01,rough:.85})
  post(0,.31,0,.03,.225,'#4a2e2c',{...crisp,rough:1})
  // Six leaves, each torn in its own way.
  const leaf=(turned,reach,y,rise,s,i)=>{
    const c=Math.cos(turned), z=-Math.sin(turned), at=(r,h)=>[c*r,h,z*r], skin='leaf'+i, color=leafy[i%3]
    span(at(.03,.3),at(reach*.55,y-.02),.03,.03,'#5fae5a','tube',crisp)
    const x=reach, h=y+.04, tilt=rise
    const u=(l,w,o=0)=>[c*(x+l*Math.cos(tilt))+Math.sin(turned)*w,h+l*Math.sin(tilt)+o,z*(x+l*Math.cos(tilt))+Math.cos(turned)*w]
    const slab=(l,w,L,W,T,a,opts,ink=color,shape='oval')=>b(...u(l,w),L,T,W,ink,false,tilt,turned+a,shape,opts)
    const skinny={skin,k:.02,rough:.45}
    for(const j of sides)slab(-.06*s,j*.19*s,.72*s,.5*s,.04,j*.35,skinny)
    slab(.12*s,0,.8*s,.52*s,.045,0,skinny)
    for(const j of sides) {
      for(const [l,w,a] of [[-.06,.43,.35],[.25,.36,.7]])slab(l*s,j*w*s,.34*s,.12*s,.3,-j*(up-a),{skin,cut:true,k:.004})
      slab(.12*s,j*.15*s,.17*s,.1*s,.3,-j*.9,{skin,cut:true,k:.004})
    }
    slab(.02*s,0,.86*s,.035*s,.075,0,{skin,paint:true},'#8fd99a','box')
  }
  leaf(.35,.2,.72,.35,.42,0)
  leaf(1.5,.16,.8,.6,.38,1)
  leaf(2.7,.2,.68,.3,.4,2)
  leaf(3.9,.22,.58,.1,.36,1)
  leaf(5,.21,.6,.02,.44,0)
  leaf(5.75,.24,.47,-.1,.3,2)
  // It has been through a lot.
  for(const i of sides)b(.02,.155,.212,.17,.06,.02,'#ffd9b8',false,i*.75-.1,0,'soft',{skin:null,rough:.7})
}

function cauldron({b,span,hoop,post}) {
  const pot='#4a466c', brew='#7be05a', cast={skin:'pot',k:.03,rough:.45,detail:'metal'}
  b(0,.4,0,.8,.64,.8,pot,false,0,0,'oval',cast)
  b(0,.84,0,1,.4,1,pot,false,0,0,'box',{...cast,cut:true,k:.01})
  post(0,.6,0,.08,.33,pot,cast)
  hoop(0,.675,0,.34,.34,.045,'#5d5886',{skin:'lip',k:.01,rough:.4,detail:'metal'},{steps:18})
  for(let i=0;i<3;i++) {
    const a=i*turn/3+.5
    span([.22*Math.cos(a),.16,.22*Math.sin(a)],[.32*Math.cos(a),.02,.32*Math.sin(a)],.1,.1,pot,'tube',{...cast,k:.02})
  }
  for(const i of sides)hoop(i*.41,.5,0,.055,.075,.024,brass,{skin:'ring'+i,k:.004,...metal},{steps:10,upright:true})
  // It moves when you stop looking.
  post(0,.655,0,.03,.31,brew,{skin:'brew',k:.03},true)
  for(const [x,z,s] of [[-.17,-.12,.17],[.14,-.17,.13],[.21,.06,.1],[-.02,.2,.12]])b(x,.69,z,s,s*.9,s,brew,true,0,0,'oval',{skin:'brew',k:.03})
  b(.28,.83,-.1,.07,.07,.07,brew,true,0,0,'oval',crisp)
  for(const [x,y,h,s] of [[.13,.55,.26,.085],[-.17,.6,.16,.07]])
    b(x,y,Math.sqrt(.4**2-((y-.4)*1.25)**2-x*x)-.01,s,h,.07,brew,true,0,Math.asin(x/.4),'oval',crisp)
  for(const [i,x,z] of [[0,-.13,.09],[1,.03,.05]]) {
    b(x,.725+i*.02,z,.14,.14,.14,'#f7fff0',false,0,0,'oval',{skin:'ball'+i,...enamel})
    b(x+.02,.745+i*.02,z+.055,.06,.07,.035,ink,false,0,.2,'oval',crisp)
  }
  span([.12,.62,-.04],[.29,.98,-.17],.045,.045,oak,'tube',{skin:'spoon',k:.01,...wood})
  b(.29,.965,-.17,.06,.06,.06,oak,false,0,0,'oval',{skin:'spoon',k:.01,...wood})
}

function radiator({b,span,post,disc}) {
  const silver='#d9d4cf', z=-.27, fat={skin:'iron',k:.012,rough:.4,detail:'metal'}
  for(let i=0;i<7;i++) {
    const x=(i-3)*.122
    for(const j of sides)b(x,.42,z+j*.09,.105,.62,.12,silver,false,0,0,'soft',{...fat,skin:'fin'+i})
    for(const y of [.18,.66])b(x,y,z,.11,.14,.3,silver,false,0,0,'soft',{...fat,skin:'fin'+i})
  }
  for(const y of [.2,.64])span([-.42,y,z],[.42,y,z],.07,.07,'#b9b3b8','tube',shiny)
  for(const i of sides)b(i*.366,.06,z,.08,.12,.32,'#a39da8',false,0,0,'soft',crisp)
  span([.42,.2,z],[.455,.2,z],.06,.06,brass,'tube',shiny)
  post(.45,0,z,.2,.025,brass,shiny)
  b(.45,.265,z,.07,.07,.1,cherry,false,0,0,'soft',crisp)
  // Laundry day. The other one is still missing.
  const knit={skin:'sock',k:.03,fuzz:.6,detail:'knit',rough:.95}
  b(-.12,.745,z,.17,.05,.36,berry,false,0,0,'soft',knit)
  b(-.12,.57,z+.175,.17,.36,.06,berry,false,0,0,'soft',knit)
  b(-.08,.41,z+.18,.25,.12,.07,berry,false,-.15,0,'oval',knit)
  b(.02,.395,z+.18,.11,.14,.1,'#ffce8a',false,0,0,'oval',{skin:'sock',paint:true})
  for(const y of [.5,.6,.7])b(-.12,y,z+.18,.3,.04,.2,'#fff1e0',false,0,0,'box',{skin:'sock',paint:true})
}

function globe({b,post,hoop,span,drum}) {
  const green='#2f6b57', deep='#21493d', cast={skin:null,rough:.4,detail:'metal'}
  b(0,.04,0,.36,.08,.36,deep,false,0,0,'box',cast)
  b(0,.11,0,.27,.08,.27,green,false,0,0,'box',cast)
  post(0,.14,0,.46,.055,green,cast)
  for(const y of [.17,.57])post(0,y,0,.045,.085,deep,cast)
  // Somebody knitted the post a jumper.
  const wool={skin:'wool',k:.012,fuzz:.7,detail:'knit',rough:.95}
  for(let i=0;i<6;i++)b(0,.255+i*.048,0,.175,.065,.175,i%2?'#fff1e0':berry,false,0,0,'oval',wool)
  b(.075,.3,.07,.06,.06,.06,'#ffce3a',false,0,0,'oval',{skin:null,fuzz:.9})
  drum('cup',0,.6,0,.07,.07,.13,deep,{rough:.4,detail:'metal'})
  b(0,.8,0,.35,.35,.35,'#4fe0a8',true,0,0,'oval',{skin:'glass',k:.004})
  hoop(0,.8,0,.178,.178,.017,deep,{skin:'band',k:.004,rough:.4},{steps:18})
  post(0,.955,0,.03,.05,deep,cast)
}

function neonmoon(rig) {
  const {b,rope,hoop,span}=rig, yellow='#ffd23f', tube={skin:'moon',k:.004}
  plate(rig)
  // Down the outside of the moon, back up the inside, stopping for a nose.
  const out=[]
  for(let i=0;i<=16;i++) {const a=up*.62+turn*.69*i/16; out.push([.05+.315*Math.cos(a),.5+.315*Math.sin(a),.03])}
  const [head,foot]=[out[0],out.at(-1)]
  rope(out,.026,yellow,tube,true)
  rope(bend([[...head,1],[.09,.685,.03],[.035,.6,.03],[.1,.52,.03,1],[.035,.475,.03],[.06,.38,.03],[.13,.3,.03],[...foot,1]]),.026,yellow,tube,true)
  hoop(-.08,.56,.03,.05,.045,.016,yellow,{skin:'lid',k:.004},{from:.52,to:.98,steps:5,upright:true,glow:true})
  hoop(-.03,.4,.03,.05,.045,.014,'#ff5f93',{skin:'smile',k:.004},{from:.5,to:.85,steps:4,upright:true,glow:true})
  // Two stars to keep it company.
  for(const [x,y,r,c] of [[.31,.6,.085,'#51ffd7'],[.35,.36,.05,'#ff8fc0']]) for(let i=0;i<4;i++) {
    const a=i*Math.PI/4+.2, q=i%2?.6*r:r
    span([x-q*Math.cos(a),y-q*Math.sin(a),.03],[x+q*Math.cos(a),y+q*Math.sin(a),.03],.022,.022,c,'tube',crisp,true)
  }
}

function stool({b,post,hoop,span,drum}) {
  const red='#d8324e'
  b(0,.045,0,.5,.08,.5,chrome,false,0,0,'oval',{skin:'foot',k:.03,...metal})
  post(0,.004,0,.03,.24,chrome,{skin:'foot',k:.03,...metal})
  drum('foot',0,.03,0,.12,.12,.04,chrome,{...metal,k:.03})
  post(0,.05,0,.5,.045,chrome,shiny)
  hoop(0,.22,0,.18,.18,.02,chrome,{skin:'ring',k:.008,...metal},{steps:14})
  for(let i=0;i<3;i++) {const a=i*turn/3+.4; span([0,.22,0],[.17*Math.cos(a),.22,.17*Math.sin(a)],.028,.028,chrome,'tube',shiny)}
  post(0,.53,0,.05,.255,chrome,{skin:null,...metal})
  for(const y of [.545,.565])post(0,y-.004,0,.008,.262,edge,crisp)
  // Tufted once, sat on for sixty years.
  const pad={skin:'pad',k:.03,detail:'leather',rough:.35}
  post(0,.56,0,.09,.285,red,{...pad,k:.02})
  b(0,.63,0,.55,.18,.55,red,false,0,0,'oval',pad)
  for(let i=0;i<6;i++) {const a=i*turn/6+.26; span([.03*Math.cos(a),.725,.03*Math.sin(a)],[.21*Math.cos(a),.712,.21*Math.sin(a)],.035,.022,red,'oval',{...pad,cut:true,k:.02})}
  // Mended, by a professional.
  for(const a of [.35,1.25])b(.15,.7,.13,.2,.4,.055,'#c4cedb',false,0,a,'box',{skin:'pad',paint:true,detail:'metal',rough:.35})
  b(0,.705,0,.065,.04,.065,cream,false,0,0,'oval',{skin:null,...enamel})
}

function gallery({b,spot,disc,paw}) {
  const z=-.47, flat={skin:null,rough:.8}
  const frame=(x,y,w,h,tilt,rim,paper)=>{
    b(x,y,z,w,h,.05,rim,false,tilt,0,'box',{skin:'frame'+x,k:.004,rough:.4})
    b(x,y,z+.028,w-.09,h-.09,.012,paper,false,tilt,0,'box',flat)
    b(x,y+h/2+.012,z,.03,.03,.03,brass,false,0,0,'oval',shiny)
  }
  // A moon over somewhere.
  frame(-.24,.72,.44,.42,.05,brass,'#2c3a72')
  disc(-.24,.74,z+.035,.115,.012,'#ffe08a',flat)
  disc(-.19,.77,z+.04,.095,.012,'#2c3a72',flat)
  spot(-.24,.61,z+.036,.34,.09,.012,'#5a76b8',flat)
  // The artist walked through it.
  frame(.23,.79,.34,.33,-.12,ink,'#fff1e0')
  paw(.235,.785,z+.038,.2,berry,flat,.014)
  // Fish, with a frame it did not choose.
  frame(.24,.42,.42,.28,.09,'#e2607a','#8fe0d2')
  spot(.215,.42,z+.038,.19,.11,.016,'#ff7a2c',flat)
  b(.335,.43,z+.038,.1,.12,.016,'#ff7a2c',false,.09+Math.PI,0,'cone',flat)
  disc(.155,.43,z+.048,.013,.012,ink,flat)
  // A boat in trouble.
  frame(-.25,.26,.38,.38,-.08,walnut,'#bfe3f2')
  b(-.25,.16,z+.036,.28,.1,.012,'#3f7fb8',false,-.08,0,'box',flat)
  b(-.25,.2,z+.044,.17,.06,.016,cherry,false,.18,0,'box',flat)
  b(-.235,.3,z+.044,.17,.14,.014,'#ffffff',false,up+.18,0,'cone',flat)
  // Blank. It took him years.
  frame(.22,.14,.28,.22,.16,'#f3e2c4','#ffffff')
}

function disco({b,post,span}) {
  const ball='#59648c', y=.5, r=.33, skin='ball'
  b(0,y,0,2*r,2*r,2*r,ball,false,0,0,'oval',{skin,k:.002,detail:'metal',rough:.18})
  // Mirrors, laid in rows like bricks. A few have caught something.
  const tint=['#c3d3ea','#f3f8ff','#9fb4d6','#ffffff','#cfc2ee','#a9bcdd']
  for(let i=0;i<7;i++) {
    const t=(i-3)*.42, n=[5,9,12,13,12,9,5][i]
    for(let j=0;j<n;j++) {
      const a=(j+.5*(i%2))*turn/n
      b(r*Math.cos(t)*Math.cos(a),y+r*Math.sin(t),r*Math.cos(t)*Math.sin(a),.12,.112,.78*turn*r*Math.cos(t)/n,
        tint[(i*5+j*7)%6],false,t*0,-a,'box',{skin,paint:true,detail:'metal',rough:.15})
    }
  }
  b(0,y,0,.2,2.2*r,.2,'#c3d3ea',false,0,0,'box',{skin,paint:true,detail:'metal',rough:.15})
  for(const [t,a,c] of [[.45,1.1,'#ff569b'],[.1,.55,'#51d8ff'],[-.3,1.7,'#ffd86b'],[.75,2.6,'#51d8ff'],[.4,4.4,'#ff569b'],[-.1,3.3,'#ffd86b'],[.2,2.2,'#c79bff'],[-.35,.2,'#c79bff'],[.05,5.4,'#51d8ff']])
    b((r+.002)*Math.cos(t)*Math.cos(a),y+(r+.002)*Math.sin(t),(r+.002)*Math.cos(t)*Math.sin(a),.02,.08,.08,c,true,t,-a,'box',crisp)
  post(0,.81,0,.06,.075,chrome,shiny)
  post(0,.86,0,.12,.018,chrome,shiny)
  post(0,.965,0,.035,.1,ink,crisp)
}

// The city's own gift box, one metre wide, a moment later. The catalogue
// shows it at four fifths, like the wrapped one.
function unwrapped({b,lean,span},color,dark,ribbon,pattern) {
  const paper={skin:'paper',k:.03,rough:.55}, z=.1
  b(0,.36,z,.93,.72,.93,color,false,0,.02,'box',paper)
  b(0,.36,z,.98,.7,.98,color,false,0,.02,'soft',paper)
  b(0,.62,z,.82,.5,.82,color,false,0,.02,'box',{...paper,cut:true,k:.012})
  // Same printed paper as the closed one.
  for(const i of [-2,-1,0,1,2]) {
    if(pattern==='stripe')for(const t of [0,1])b(t?0:i*.19,.36,z+(t?i*.19:0),t?1.2:.075,.8,t?.075:1.2,dark,false,0,0,'box',{skin:'paper',paint:true})
    else b(0,.38+i*.15,z,1.2,.06,1.2,dark,false,0,0,'box',{skin:'paper',paint:true})
  }
  for(const i of sides) for(const t of [0,1])b(t?i*.49:0,.355,z+(t?0:i*.49),t?.04:.17,.71,t?.17:.04,ribbon,false,0,0,'box',{skin:null,rough:.38})
  b(0,.4,z,.82,.04,.82,ink,false,0,.02,'box',{skin:null,rough:1})
  // Tissue, thrown about.
  for(let i=0;i<11;i++) {
    const a=i*turn/11, r=.29+.03*(i%2)
    span([.6*r*Math.cos(a),.46,z+.6*r*Math.sin(a)],[1.3*r*Math.cos(a),.84+.05*(i%3),z+1.3*r*Math.sin(a)],.3,.05,i%2?'#ffffff':'#fff1e0','oval',{skin:'tissue',k:.02,rough:.95})
  }
  // The lid leans against the back, where it was dropped.
  lean(.05,.5,-.485,1.02,.13,.98,1.42,color,{skin:'lid',k:.02,rough:.55})
  for(const t of [0,1])lean(.05,.5,-.485,t?1.03:.17,.145,t?.17:.99,1.42,ribbon,{skin:null,rough:.38})
}
const giftOpen=rig=>unwrapped(rig,'#cc3448','#e8606a','#ffe29c','stripe')
const mintOpen=rig=>unwrapped(rig,'#48bda6','#7fd9c4','#f4f2ff','band')

// The pieces that shipped first, now by hand. Same footprint, same colours.
function books({b,paw}) {
  const plain={...crisp,...wood}
  b(0,.5,-.2,1,.75,.6,walnut,false,0,0,'box',plain)
  for(const i of sides)b(0,.5+i*.4375,-.05,1,.125,.9,walnut,false,0,0,'box',plain)
  b(0,.5,.24,.78,.115,.28,walnut,false,0,0,'box',plain)
  for(const i of sides)b(i*.445,.5,.24,.11,.75,.28,'#7a4833',false,0,0,'box',plain)
  // Read in no particular order, and put back in less.
  const spine=(x,y,w,h,color,tilt=0)=>b(x,y+h/2,.2,w,h,.2,color,false,tilt,0,'box',{...crisp,rough:.6})
  for(const [x,w,h,c] of [[-.32,.13,.27,'#41c5aa'],[-.205,.095,.23,'#c23b3b'],[-.09,.13,.28,'#d1953d'],[.025,.09,.25,'#257999']])spine(x,.565,w,h,c)
  spine(.17,.565,.09,.265,'#a04a80',.34)
  for(const [x,w,h,c] of [[.32,.12,.28,'#368658'],[.215,.075,.24,'#d1953d'],[.12,.1,.27,'#c23b3b']])spine(x,.125,w,h,c)
  for(const [y,w,c] of [[.16,.3,'#257999'],[.23,.26,'#41c5aa'],[.295,.28,'#a04a80']])b(-.2,y,.2,w,.065,.2,c,false,0,y-.23,'box',{...crisp,rough:.6})
}

function table({b,post,drum,span,hoop}) {
  const top={skin:'top',k:.03,...enamel}, stand={skin:'stand',k:.03,rough:.4,detail:'metal'}
  b(0,.695,0,1,.11,1,'#fae7bc',false,0,0,'box',top)
  b(0,.625,0,.93,.05,.93,brass,false,0,0,'box',{skin:null,...metal})
  drum('base',0,.05,0,.18,.17,.055,'#7a5a48',stand)
  post(0,.1,0,.45,.055,'#7a5a48',stand)
  drum('collar',0,.46,0,.15,.055,.19,'#7a5a48',stand)
  for(let i=0;i<4;i++) {
    const a=i*up+.785
    span([.08*Math.cos(a),.12,.08*Math.sin(a)],[.36*Math.cos(a),.04,.36*Math.sin(a)],.09,.09,brass,'tube',{skin:'feet',k:.02,...metal})
    b(.37*Math.cos(a),.035,.37*Math.sin(a),.11,.07,.11,brass,false,0,0,'oval',{skin:'feet',k:.02,...metal})
  }
  // Fixed forever with one matchbook.
  b(.27,.014,.27,.14,.026,.11,berry,false,0,.5,'box',crisp)
  // Yours is getting cold.
  post(.2,.75,-.16,.018,.12,'#f7f1ff',{skin:null,...enamel})
  post(.2,.765,-.16,.095,.07,berry,{skin:null,...enamel})
  post(.2,.855,-.16,.008,.058,'#5a3226',{skin:null,rough:.2})
  hoop(.28,.81,-.16,.035,.032,.011,berry,{skin:'ear',k:.004},{steps:6,upright:true})
}

function fireplace({b,span,disc}) {
  const red='#b75243', deep='#aa4b32', brick={skin:'brick',k:.012,rough:.85}
  b(0,.41,-.2,1,.82,.5,red,false,0,0,'box',{...crisp,rough:.85})
  for(const i of sides)b(i*.405,.41,.2,.19,.82,.36,deep,false,0,0,'box',brick)
  b(0,.73,.2,.8,.18,.34,deep,false,0,0,'box',brick)
  b(0,.36,.055,.64,.68,.02,ink,false,0,0,'box',{...crisp,rough:1})
  // A few bricks that came out proud.
  for(const [x,y,w] of [[-.41,.14,.13],[-.4,.38,.15],[-.42,.62,.11],[.4,.24,.15],[.415,.5,.12],[.4,.7,.14],[-.2,.755,.15],[.22,.75,.13]])
    b(x,y,.385,w,.075,.025,y>.3&&y<.6?'#d67a58':'#c96247',false,0,0,'box',{skin:null,rough:.85})
  b(0,.72,.385,.13,.17,.05,'#e8b48a',false,0,0,'box',{skin:null,rough:.8})
  b(0,.03,.22,1,.06,.56,'#6b4a52',false,0,0,'box',{...crisp,rough:.6})
  b(0,.91,0,1,.18,1,walnut,false,0,0,'box',{skin:null,...wood})
  // Logs, and a fire with somewhere to be.
  span([-.24,.12,.14],[.2,.14,.22],.1,.1,walnut,'tube',{skin:'logs',k:.01,rough:.9})
  span([.22,.12,.1],[-.17,.17,.26],.095,.095,'#6e4230','tube',{skin:'logs',k:.01,rough:.9})
  for(const [x,z,h,w,c] of [[0,.14,.44,.22,'#ff8332'],[-.13,.15,.3,.17,'#ff8332'],[.14,.17,.32,.17,'#ff8332'],[.01,.2,.29,.14,'#ffc83f'],[-.09,.21,.19,.1,'#ffc83f'],[.1,.22,.21,.1,'#ffc83f']])
    span([x*.8,.15,z],[x+.03*Math.sign(x+.01),.15+h,z],w,w*.6,c,'lock',{skin:c==='#ffc83f'?'inner':'outer',k:.02},true)
}

function planter({b,span,spot}) {
  const clay='#c4684c', skin='trough'
  b(0,.17,0,.87,.34,.62,clay,false,0,0,'box',{skin,k:.02,rough:.85})
  b(0,.375,0,1,.13,.75,'#e18d5b',false,0,0,'box',{skin:'lip',k:.02,rough:.85})
  b(0,.45,0,.88,.05,.63,'#563937',false,0,0,'soft',{...crisp,rough:1})
  for(const [i,x,y,z,s,c,face] of [[0,-.28,.66,.06,.27,'#f97293','#8b2350'],[1,.0,.82,-.04,.29,'#b593ea','#5a3a9a'],[2,.29,.68,.04,.27,'#f1aa44','#a4482a']]) {
    span([x*.85,.44,z],[x,y-.03,z-.03],.045,.045,'#3f9e6c','tube',crisp)
    for(const j of sides)span([x*.9,.46,z],[x*.9+j*.13,.56,z+.08*j],.1,.05,'#73b44c','lock',{skin:'leaves'+i,k:.02})
    // Pansies always look as if you had said something.
    const petal={skin:'flower'+i,k:.01,fuzz:.3,rough:.8}
    for(const j of sides) {
      b(x+j*.055*s/.27,y+.055,z,.6*s,.62*s,.045,c,false,j*-.3,0,'oval',petal)
      b(x+j*.075*s/.27,y-.02,z+.012,.5*s,.46*s,.045,c,false,0,0,'oval',petal)
    }
    b(x,y-.06,z+.025,.6*s,.5*s,.05,c,false,0,0,'oval',petal)
    spot(x,y-.03,z+.05,.46*s,.38*s,.022,face,{...crisp,rough:.8})
    spot(x,y-.01,z+.064,.055,.045,.02,'#ffe06a',crisp)
  }
}

function candle({b,post,hoop,span}) {
  const wax='#fff0c7', drip={skin:'wax',k:.02,rough:.5}
  post(0,.02,0,.05,.35,'#b57236',{skin:'dish',k:.02,...metal})
  hoop(0,.085,0,.345,.345,.032,'#c98444',{skin:'dish',k:.02,...metal},{steps:18})
  hoop(.4,.11,.0,.075,.075,.03,'#c98444',{skin:'ring',k:.006,...metal},{steps:10,upright:true})
  post(0,.05,0,.58,.235,wax,drip)
  hoop(0,.625,0,.2,.2,.045,wax,drip,{steps:14})
  for(const [a,h,w] of [[.5,.3,.085],[1.5,.42,.1],[2.6,.22,.08],[4.1,.36,.09],[5.3,.26,.08]])
    b(.235*Math.cos(a),.62-h/2,.235*Math.sin(a),w,h,w,wax,false,0,0,'oval',drip)
  b(.13,.09,.25,.17,.08,.13,wax,false,0,0,'oval',drip)
  post(0,.62,0,.09,.014,ink,crisp)
  span([0,.66,0],[.03,.97,0],.2,.18,'#ff8f22','lock',{skin:'flame'},true)
  span([0,.67,.05],[.015,.85,.06],.1,.09,'#ffe06a','lock',crisp,true)
}

function cane({b,bow}) {
  const line=[]
  for(let i=0;i<=6;i++)line.push([-.17,.1+i*.095,0])
  for(let i=1;i<=6;i++) {const a=Math.PI*(1-i/6); line.push([.02+.19*Math.cos(a),.67+.2*Math.sin(a),0])}
  line.push([.215,.58,0])
  const red='#d73848', sugar={k:.004,...enamel}
  line.slice(1).forEach((q,i)=>{
    const p=line[i], L=Math.hypot(q[0]-p[0],q[1]-p[1]), a=Math.atan2(q[1]-p[1],q[0]-p[0])
    b((p[0]+q[0])/2,(p[1]+q[1])/2,0,L+.03,.21,.21,cream,false,a,0,'tube',{skin:'cane',...sugar,k:.02})
    // Stripes wound round it, not stacked on it.
    b((p[0]+q[0])/2,(p[1]+q[1])/2,0,.05,.42,.42,red,false,a+.42,0,'box',{skin:'cane',paint:true,detail:'gloss',rough:.25})
  })
  b(-.17,.06,0,.22,.12,.22,cream,false,0,0,'soft',{skin:'cane',...sugar,k:.02})
  b(.215,.56,0,.21,.13,.21,cream,false,0,0,'soft',{skin:'cane',...sugar,k:.02})
  for(const [x,y] of [[-.17,0],[.215,.49]])b(x,y,0,.3,.1,.3,red,false,0,0,'box',{skin:'cane',paint:true,detail:'gloss',rough:.25})
  bow(-.17,.53,.13,.34,'#41c5aa','#2b8f7c',{depth:.42})
}

function bench({b,rope,span}) {
  const cast={...shiny,rough:.42}, black='#343e52'
  for(const i of sides) {
    const x=i*.4, bar=(list,r)=>{for(let j=1;j<list.length;j++)span([x,...list[j-1]],[x,...list[j]],2*r,2*r,black,'tube',cast)}
    bar([[.4,.27],[.02,.33]],.034)
    bar([[.02,-.37],[.4,-.23],[.88,-.35]],.034)
    bar([[.62,-.29],[.64,.24],[.4,.24]],.028)
  }
  for(let j=0;j<4;j++)b(0,.43,-.17+j*.145,1,.05,.125,j%2?oak:'#c27a3c',false,0,0,'box',{skin:'seat',k:.004,rough:.6})
  for(let j=0;j<2;j++)b(0,.6+j*.175,-.225-j*.05,1,.145,.05,j?oak:'#c27a3c',false,0,0,'box',{skin:'back',k:.004,rough:.6})
  // Somebody's left hand is cold.
  const mitt={skin:'mitten',k:.02,fuzz:.7,detail:'knit',rough:.95}
  b(-.27,.485,.1,.19,.07,.16,berry,false,0,.3,'soft',mitt)
  span([-.25,.485,.15],[-.2,.485,.23],.065,.07,berry,'oval',mitt)
  b(-.165,.485,.07,.07,.08,.17,cream,false,0,.3,'soft',{skin:'cuff',fuzz:.9,rough:.95})
}

function tower({b,post,span,hoop}) {
  const black='#3b4358', stave={skin:'tank',k:.01,rough:.75}
  for(const i of sides) for(const j of sides) {
    b(i*.27,.15,j*.27,.08,.3,.08,black,false,0,0,'box',crisp)
    span([i*.27,.03,j*.27],[-i*.27*(i*j>0?1:-1),.27,j*.27*(i*j>0?1:-1)],.03,.03,'#53647b','tube',crisp)
  }
  b(0,.315,0,.74,.05,.74,black,false,0,0,'box',crisp)
  post(0,.33,0,.45,.36,oak,stave)
  for(let i=0;i<10;i++) {const a=i*turn/10; b(.36*Math.cos(a),.55,.36*Math.sin(a),.12,.7,.115,i%2?'#b8743c':'#dc9a58',false,0,-a,'box',{skin:'tank',paint:true,rough:.75})}
  for(const y of [.4,.55,.7])b(0,y,0,1,.035,1,black,false,0,0,'box',{skin:'tank',paint:true,...metal})
  b(0,.88,0,.24,.9,.9,'#53647b',false,up,0,'cone',{skin:'roof',k:.01,rough:.7})
  b(0,.775,0,.88,.05,.88,'#465469',false,0,0,'oval',{skin:'roof',k:.01,rough:.7})
  b(0,.965,0,.07,.07,.07,brass,false,0,0,'oval',shiny)
  // The ladder every kid on the block was told about.
  for(const i of sides)span([.2+i*.06,.02,.47],[.2+i*.06,.76,.415],.025,.025,'#d7dce8','tube',crisp)
  for(let i=0;i<5;i++)span([.14,.12+i*.14,.46-.013*i],[.26,.12+i*.14,.46-.013*i],.022,.022,'#d7dce8','tube',crisp)
}

function lantern({b,post,drum,span}) {
  const black='#343e52', cast={...crisp,...metal,rough:.45}
  b(0,.04,0,.62,.08,.62,black,false,0,0,'box',cast)
  b(0,.105,0,.52,.06,.52,brass,false,0,0,'box',cast)
  b(0,.375,0,.46,.5,.46,'#ffb84a',true,0,0,'box',crisp)
  for(const i of sides) for(const j of sides)b(i*.235,.375,j*.235,.06,.5,.06,black,false,0,0,'box',cast)
  for(const y of [.375])for(const t of [0,1])b(0,y,0,t?.49:.03,t?.03:.5,.49,black,false,0,0,'box',cast)
  b(0,.375,0,.49,.5,.03,black,false,0,0,'box',cast)
  b(0,.65,0,.74,.06,.74,'#f6b744',false,0,0,'box',cast)
  // Roof with a little chimney, and a hoop to carry it by.
  drum('roof',0,.68,0,.17,.35,.15,black,{...metal,rough:.45,k:.02})
  drum('cap',0,.83,0,.06,.13,.17,black,{...metal,rough:.45,k:.01})
  post(0,.88,0,.04,.15,'#b57236',cast)
  b(0,.945,0,.12,.1,.12,'#f6b744',false,0,0,'oval',cast)
  // The flame shows through every pane.
  for(const [x,z,r] of [[0,.236,0],[.236,0,up]])b(x,.33,z,.13,.2,.02,'#fff3c0',true,0,r,'oval',crisp)
}

function amp({b,span,disc,paw}) {
  const black='#322d48', tolex={skin:'cab',k:.02,detail:'leather',rough:.6}
  b(0,.44,0,1,.86,.62,black,false,0,0,'box',tolex)
  b(0,.35,.305,.88,.62,.04,'#8a6a5c',false,0,0,'box',{skin:null,detail:'denim',rough:.95})
  for(const i of sides) {
    b(i*.47,.35,.32,.05,.66,.07,black,false,0,0,'box',{...crisp,rough:.6})
    b(0,.35+i*.33,.32,.94,.045,.07,black,false,0,0,'box',{...crisp,rough:.6})
  }
  b(0,.775,.315,.9,.12,.05,'#d99a4e',false,0,0,'box',{skin:null,...metal})
  for(let i=0;i<5;i++)disc(-.34+i*.13,.775,.355,.038,.05,cream,{...crisp,rough:.35})
  // The light that means it's too late to complain.
  b(.37,.775,.35,.07,.07,.05,'#ff3a55',true,0,0,'oval',crisp)
  span([-.17,.895,0],[.17,.895,0],.045,.075,'#5a5478','tube',{skin:'handle',k:.02,detail:'leather'})
  for(const i of sides)b(i*.18,.875,0,.06,.05,.1,chrome,false,0,0,'soft',shiny)
  for(const i of sides) for(const y of [.045,.835])b(i*.456,y,.285,.085,.085,.085,brass,false,0,0,'soft',shiny)
  paw(.27,.22,.333,.17,'#f7a8c4',{skin:null,rough:.8},.014)
}

function keys({b,span,post,paw}) {
  const plum='#5d3746', trim={...crisp,...wood}
  b(0,.47,-.21,.97,.94,.36,plum,false,0,0,'box',trim)
  b(0,.97,-.19,1,.06,.5,walnut,false,0,0,'box',trim)
  b(0,.5,.19,1,.1,.42,walnut,false,0,0,'box',trim)
  b(0,.03,-.17,1,.06,.46,walnut,false,0,0,'box',trim)
  for(const i of sides) {
    b(i*.43,.24,.31,.09,.42,.09,walnut,false,0,0,'soft',{skin:'leg'+i,...wood})
    b(i*.43,.03,.31,.12,.06,.12,walnut,false,0,0,'soft',{skin:'leg'+i,...wood})
    b(i*.465,.6,.19,.07,.12,.42,walnut,false,0,0,'box',trim)
    b(i*.05,.09,.06,.05,.03,.14,brass,false,0,0,'soft',shiny)
  }
  for(let i=0;i<7;i++)b(-.369+i*.123,.565,.2,.115,.05,.36,cream,false,0,0,'box',{...crisp,rough:.2})
  for(const i of [0,1,3,4,5])b(-.3075+i*.123,.605,.13,.065,.05,.2,ink,false,0,0,'box',{...crisp,rough:.2})
  b(0,.245,-.02,.7,.27,.03,'#724559',false,0,0,'box',trim)
  // Tonight's programme.
  b(0,.665,-.01,.5,.035,.06,walnut,false,0,0,'box',trim)
  for(const i of sides) {
    b(i*.1,.78,-.012,.19,.21,.014,'#fffaf0',false,i*-.03,i*.12,'box',{...crisp,rough:.9})
    for(const j of [0,1,2])b(i*.1+(j-1)*.05,.8-.05*((j+i)&1),.004,.035,.028,.012,ink,false,.4,i*.12,'oval',crisp)
  }
}

function guitar({b,span,post,disc}) {
  const red='#d73848', solid={skin:'body',k:.03,...enamel}
  // Leaning on its stand, as at the end of every party.
  for(const i of sides)span([i*.05,.5,-.12],[i*.24,.015,-.2],.03,.03,edge,'tube',crisp)
  for(const i of sides) {
    span([i*.12,.08,-.14],[i*.12,.055,.12],.03,.03,edge,'tube',crisp)
    b(i*.13,.24,0,.3,.36,.12,red,false,i*.25,0,'oval',solid)
    span([i*.12,.34,0],[i*.215,.53+.03*i,0],.16,.1,red,'oval',solid)
  }
  b(0,.3,0,.32,.34,.12,red,false,0,0,'soft',solid)
  b(.05,.25,.058,.27,.27,.02,cream,false,.2,0,'oval',{skin:'guard',k:.01,...enamel})
  for(const y of [.2,.32])b(0,y,.075,.15,.05,.03,ink,false,0,0,'soft',crisp)
  b(0,.12,.07,.13,.03,.04,chrome,false,0,0,'box',shiny)
  for(const [x,y] of [[.14,.17],[.17,.25]])disc(x,y,.075,.022,.04,brass,shiny)
  b(0,.6,.04,.085,.46,.06,oak,false,0,0,'box',{...crisp,...wood})
  for(let i=0;i<5;i++)b(0,.45+i*.075,.073,.08,.014,.012,brass,false,0,0,'box',shiny)
  b(.02,.9,.02,.16,.18,.06,walnut,false,-.15,0,'soft',{skin:'head',...wood})
  for(const i of [0,1,2])for(const j of sides)b(.02+j*.1,.845+i*.05,.02,.05,.028,.03,chrome,false,0,0,'oval',shiny)
  b(-.17,.42,.06,.07,.07,.02,'#ffce3a',false,.785,0,'box',{...crisp,rough:.7})
}

function drum({b,post,hoop,span}) {
  const berry2='#ca3263'
  for(let i=0;i<3;i++) {
    const a=i*turn/3+.5
    span([0,.24,0],[.34*Math.cos(a),.02,.34*Math.sin(a)],.045,.045,edge,'tube',crisp)
    b(.35*Math.cos(a),.03,.35*Math.sin(a),.07,.06,.07,ink,false,0,0,'oval',crisp)
    span([0,.38,0],[.3*Math.cos(a+.5),.45,.3*Math.sin(a+.5)],.035,.035,chrome,'tube',shiny)
  }
  post(0,.16,0,.26,.032,chrome,shiny)
  post(0,.44,0,.38,.375,berry2,{...crisp,...enamel})
  post(0,.6,0,.05,.379,'#f08fb0',{...crisp,...enamel})
  for(const y of [.435,.785])post(0,y,0,.045,.395,chrome,shiny)
  for(let i=0;i<6;i++) {const a=i*turn/6+.26; post(.388*Math.cos(a),.53,.388*Math.sin(a),.2,.021,brass,shiny)}
  post(0,.8,0,.045,.36,cream,{skin:null,rough:.7})
  // Somebody will be right back.
  for(const [a,q] of [[.4,1],[1.15,-1]]) {
    const c=Math.cos(a), t=Math.sin(a)
    span([-.27*c,.87+.02*(q>0),.27*t],[.24*c,.875+.02*(q>0),-.24*t],.034,.034,oak,'tube',{...crisp,...wood})
    b(.27*c,.88+.02*(q>0),-.27*t,.07,.05,.05,oak,false,0,a,'oval',{...crisp,...wood})
  }
}

function mic({b,post,span,hoop,disc}) {
  post(0,.0,0,.035,.25,iron,{skin:'foot',k:.02,...metal,rough:.45})
  b(0,.045,0,.4,.07,.4,iron,false,0,0,'oval',{skin:'foot',k:.02,...metal,rough:.45})
  post(0,.05,0,.72,.024,chrome,shiny)
  post(0,.42,0,.07,.036,ink,crisp)
  b(0,.79,0,.09,.09,.09,ink,false,0,0,'soft',crisp)
  span([0,.77,-.14],[0,.86,.1],.075,.075,iron,'tube',{skin:'body',k:.02,...metal,rough:.4})
  span([0,.835,.04],[0,.875,.13],.13,.13,iron,'tube',{skin:'body',k:.02,...metal,rough:.4})
  b(0,.885,.18,.2,.2,.22,chrome,false,0,0,'oval',{skin:'grille',detail:'knit',rough:.35})
  b(0,.885,.18,.022,.23,.23,'#8b93a8',false,1.2,up,'tube',{skin:'grille',paint:true,detail:'metal'})
  // For luck, and for wiping it afterwards.
  const silk={skin:'scarf',k:.02,...satin}
  b(0,.56,0,.12,.09,.12,berry,false,0,0,'oval',silk)
  span([.03,.56,.04],[.13,.26,.09],.09,.05,berry,'lock',silk)
  span([-.01,.56,.05],[.03,.18,.12],.1,.05,'#dc5a7c','lock',silk)
  span([0,.77,-.14],[-.04,.6,-.2],.022,.022,ink,'tube',crisp)
  span([-.04,.6,-.2],[-.1,.02,-.23],.022,.022,ink,'tube',crisp)
}

function dish(rig,full) {
  const {b,drum,hoop,span,spot}=rig, pink='#ee5374', glaze={skin:'dish',k:.02,...enamel}
  drum('dish',0,0,0,.21,.38,.33,pink,glaze)
  hoop(0,.21,0,.31,.31,.045,pink,glaze,{steps:18})
  b(0,.23,0,.54,.18,.54,pink,false,0,0,'oval',{...glaze,cut:true,k:.02})
  const bone={skin:null,rough:.5}
  b(0,.1,.365,.19,.055,.05,cream,false,0,0,'box',bone)
  for(const i of sides) for(const j of sides)spot(i*.1,.1+j*.027,.366,.072,.072,.05,cream,bone)
  if(!full) {
    b(0,.175,0,.56,.045,.56,'#5ee2f3',false,0,0,'oval',{skin:'water',detail:'gloss',rough:.1})
    b(-.08,.197,-.06,.17,.008,.07,'#d5fbff',false,0,.5,'oval',crisp)
    return
  }
  // Supper. It will last four seconds.
  const food={skin:'food',k:.015,rough:.9}
  b(0,.2,0,.54,.16,.54,'#a3623a',false,0,0,'oval',food)
  for(let i=0;i<17;i++) {
    const a=i*2.4, r=.052*Math.sqrt(i)
    b(r*Math.cos(a),.285-.35*r*r*1.6-.12*r,r*Math.sin(a),.105,.075,.1,['#c58248','#a3623a','#dc9d5c'][i%3],false,0,a,'soft',{...food,skin:'food'+i%3,k:.004})
  }
  span([-.09,.32,.05],[.09,.35,-.03],.07,.06,'#fff0cc','tube',{skin:'treat',k:.012,rough:.8})
  for(const [x,y,z] of [[-.11,.345,.08],[-.1,.32,.02],[.12,.38,.0],[.105,.35,-.065]])b(x,y,z,.09,.08,.085,'#fff0cc',false,0,0,'oval',{skin:'treat',k:.012,rough:.8})
}

function bed({b,post,hoop,paw}) {
  const plush={fuzz:.7,rough:.95}
  b(0,.11,0,.88,.2,.88,'#92508e',false,0,0,'soft',{skin:'base',k:.02,...plush})
  // One long bolster, lowest where you climb in.
  const ring=[]
  for(let i=0;i<=20;i++) {
    const a=up+.42+(turn-.84)*i/20, sq=v=>Math.sign(v)*Math.abs(v)**.72
    ring.push([.34*sq(Math.cos(a)),.235+.02*Math.max(0,-Math.sin(a)),.34*sq(Math.sin(a))])
  }
  ring.slice(1).forEach((q,i)=>{const p=ring[i]; b((p[0]+q[0])/2,(p[1]+q[1])/2,(p[2]+q[2])/2,.2,.2,.24,'#ef90bc',false,0,Math.atan2(p[2]-q[2],q[0]-p[0]),'oval',{skin:'roll',k:.03,...plush})})
  b(0,.205,.01,.6,.14,.62,'#fedac0',false,0,0,'soft',{skin:'cushion',k:.02,...plush})
  paw(.0,.115,.435,.17,'#ffd3e4',{skin:null,fuzz:.7},.03)
  // A few things that turned up here.
  b(.17,.29,.1,.085,.085,.085,'#41c5aa',false,0,0,'oval',{skin:null,fuzz:.8})
}

function cat({b,post,hoop,span}) {
  const teal='#4aa7aa', plush={fuzz:.7,rough:.95}
  b(0,.06,0,.8,.12,.8,teal,false,0,0,'soft',{skin:'base',...plush})
  post(0,.1,0,.68,.11,'#e7b67b',{skin:'post',k:.01,rough:.95,fuzz:.3})
  for(let i=0;i<7;i++)hoop(0,.17+i*.09,0,.115,.115,.032,i%2?'#d9a564':'#bf8849',{skin:'post',k:.01,rough:.95,fuzz:.3},{steps:8})
  b(0,.81,0,.92,.13,.92,teal,false,0,0,'soft',{skin:'shelf',...plush})
  b(0,.885,0,.76,.09,.76,'#a1d9ca',false,0,0,'soft',{skin:'pad',...plush})
  // Caught twice already.
  span([.3,.76,.3],[.33,.46,.36],.014,.014,cream,'tube',crisp)
  const mouse={skin:'mouse',k:.015,...felt}, grey='#a9a3c4'
  b(.33,.4,.36,.13,.18,.12,grey,false,0,0,'oval',mouse)
  for(const i of sides)b(.33+i*.05,.33,.4,.08,.08,.03,'#f7a8c4',false,0,0,'oval',{skin:null,...felt})
  b(.33,.31,.37,.035,.035,.035,'#ff5f93',false,0,0,'oval',crisp)
  for(const i of sides)b(.33+i*.028,.365,.42,.02,.026,.016,ink,false,0,0,'oval',crisp)
}

function hide({b,rope}) {
  const rock='#ac936e', back='#95806e', pale='#d7ad7d', stone={k:.05,rough:.95}
  b(0,.27,-.12,.88,.52,.5,back,false,0,0,'soft',{...stone,skin:'back'})
  for(const i of sides) {
    b(i*.31,.23,.23,.29,.47,.42,rock,false,i*.07,i*.1,'soft',{...stone,skin:'front'})
    b(i*.4,.1,.02,.18,.2,.5,back,false,0,0,'oval',{...stone,skin:'back'})
  }
  b(0,.42,.21,.74,.21,.46,rock,false,.03,0,'soft',{...stone,skin:'front'})
  b(0,.17,.3,.35,.34,.4,ink,false,0,0,'soft',{...stone,skin:'front',cut:true,k:.03})
  b(0,.18,.17,.36,.36,.16,'#1d1830',false,0,0,'soft',{skin:null,rough:1})
  b(.02,.565,.0,.66,.15,.56,pale,false,-.03,.08,'soft',{...stone,skin:'slab'})
  b(-.12,.655,-.05,.3,.07,.26,'#6f9f63',false,.05,.3,'oval',{skin:'moss',k:.02,fuzz:.9,rough:1})
  // By appointment only.
  b(.0,.455,.445,.27,.1,.03,brass,false,.05,0,'soft',{skin:null,...metal})
  rope([[-.075,.44,.463],[-.04,.475,.463],[0,.44,.463],[.04,.475,.463],[.085,.455,.463]],.011,ink,crisp)
  b(0,.03,.41,.3,.03,.16,berry,false,0,0,'box',{skin:'mat',k:.004,detail:'knit',rough:1})
}

function pumpkin({b,span,rope}) {
  const flesh={skin:'pumpkin',k:.012,rough:.5}, orange='#f77923'
  for(let i=0;i<8;i++) {
    const a=(i+.5)*turn/8
    b(.2*Math.cos(a),.41,.19*Math.sin(a),.4,.76,.31,i%2?orange:'#ee6c1a',false,0,-a,'oval',flesh)
  }
  b(0,.41,0,.56,.66,.52,orange,false,0,0,'oval',flesh)
  // A lid that no longer fits.
  span([0,.74,0],[.05,.93,-.02],.13,.13,'#5f8f4a','tube',{skin:'stem',k:.02,rough:.9})
  b(.07,.945,-.03,.14,.09,.1,'#77a33c',false,.4,0,'oval',{skin:'stem',k:.02,rough:.9})
  for(let i=0;i<5;i++) {const a=i*turn/5; span([.02*Math.cos(a),.77,.02*Math.sin(a)],[.15*Math.cos(a),.755,.15*Math.sin(a)],.07,.08,'#5f8f4a','lock',{skin:'stem',k:.02,rough:.9})}
  span([.06,.8,.05],[.32,.8,.17],.05,.2,'#85bc46','lock',{skin:'leaf',k:.02})
  rope(bend([[-.05,.79,.04],[-.17,.85,.1],[-.24,.78,.15],[-.19,.74,.17],[-.25,.7,.24]]),.018,'#85bc46',{skin:'curl',k:.004})
  // Two teeth, both his own.
  const lit={skin:null}, hot='#ffb52e'
  for(const i of sides) {
    b(i*.15,.51,.335,.17,.17,.07,hot,true,up,0,'cone',{skin:null})
    b(i*.15,.485,.365,.045,.055,.04,'#8a2f10',false,0,0,'oval',crisp)
  }
  b(0,.4,.375,.09,.08,.05,hot,true,up,0,'cone',lit)
  for(let i=0;i<7;i++) {
    const u=(i-3)/3
    b(u*.215,.265+.075*u*u,.365-.055*u*u,.085,.085,.06,hot,true,u*.5,u*.45,'box',{skin:'grin',k:.004})
  }
  for(const [x,y] of [[-.055,.3],[.085,.235]])b(x,y,.385,.05,.055,.05,orange,false,0,0,'box',crisp)
}

function cups({b,post,drum,span,hoop}) {
  b(0,.03,0,1,.06,.75,'#633d91',false,0,0,'box',{skin:'cloth',k:.01,...satin})
  for(const i of sides)b(0,.045,i*.33,1,.06,.05,'#f6b744',false,0,0,'box',{skin:null,...satin})
  for(const i of sides) {
    const x=i*.25, gold='#eb9830', cast={skin:'cup'+i,k:.015,...metal}
    post(x,.055,0,.035,.17,'#f6b744',cast)
    drum('foot'+i,x,.08,0,.09,.14,.04,'#f6b744',cast)
    post(x,.1,0,.24,.032,'#d58c2e',cast)
    b(x,.225,0,.105,.08,.105,'#f6b744',false,0,0,'oval',cast)
    b(x,.49,0,.38,.44,.38,gold,false,0,0,'oval',cast)
    b(x,.79,0,.5,.32,.5,gold,false,0,0,'box',{...cast,cut:true,k:.004})
    hoop(x,.645,0,.162,.162,.026,'#ffdf76',{skin:'rim'+i,k:.004,...metal},{steps:14})
    post(x,.622,0,.02,.15,'#b02f60',{skin:null,...enamel})
    b(x,.47,.185,.085,.1,.04,i>0?'#41c5aa':'#f54786',true,0,0,'oval',crisp)
  }
  // Raised.
  for(const i of sides)b(i*.052,.84,0,.155,.26,.12,'#ff5287',true,i*-.62,0,'oval',{skin:'heart',k:.01})
}

function popcorn({b,drum,post}) {
  const red='#d73848', card={skin:'box',k:.006,rough:.7}
  drum('box',0,0,0,.63,.3,.42,cream,card)
  for(let i=0;i<8;i++) {const a=i*turn/8; b(.38*Math.cos(a),.35,.38*Math.sin(a),.4,.9,.15,red,false,0,-a,'box',{skin:'box',paint:true,rough:.7})}
  post(0,.6,0,.06,.44,red,{skin:'rim',k:.01,rough:.7})
  // Three sizes of extra.
  const tone=['#fff3d6','#ffda72','#fffaf0']
  for(let i=0;i<22;i++) {
    const a=i*2.4, r=.085*Math.sqrt(i), y=.9-.95*r*r
    b(r*Math.cos(a),y-.03,r*Math.sin(a),.19,.15,.17,tone[i%3],false,.4*(i%3-1),a,'oval',{skin:'corn'+i%3,k:.012,rough:.85})
  }
  b(0,.7,0,.74,.22,.74,'#ffe3a0',false,0,0,'oval',{skin:'corn1',k:.012,rough:.85})
  // One got away.
  for(const [x,z,s] of [[.4,.4,.1],[.44,.37,.075],[.375,.42,.07]])b(x,.045,z,s,s*.9,s,'#fff3d6',false,0,0,'oval',{skin:'loose',k:.01,rough:.85})
}

function purse({b,rope,span,disc}) {
  const black='#322b44', hide2={skin:'bag',k:.03,detail:'leather',rough:.42}
  b(0,.29,0,.9,.5,.5,black,false,0,0,'soft',hide2)
  b(0,.52,0,.78,.18,.38,black,false,0,0,'soft',hide2)
  b(0,.33,.245,.62,.27,.05,'#443b5c',false,0,0,'soft',{skin:'flap',k:.02,detail:'leather',rough:.42})
  b(0,.62,0,.6,.05,.2,'#14101f',false,0,0,'oval',{skin:null,rough:1})
  for(const z of sides) {
    rope(bend([[-.23,.56,z*.13],[-.25,.76,z*.13],[-.12,.94,z*.12],[.12,.94,z*.12],[.25,.76,z*.13],[.23,.56,z*.13]]),.034,black,{skin:'strap'+z,k:.01,detail:'leather',rough:.42})
    for(const i of sides)b(i*.235,.575,z*.13,.1,.075,.085,brass,false,0,0,'soft',shiny)
  }
  b(0,.4,.28,.2,.1,.05,brass,false,0,0,'soft',shiny)
  b(0,.33,.3,.09,.12,.05,'#d58c2e',false,0,0,'oval',shiny)
  for(let i=0;i<7;i++)b(-.33+i*.11,.15+.06*Math.abs(i-3)/3,.255-.012*Math.abs(i-3),.05,.05,.03,chrome,false,0,0,'oval',shiny)
  // She has never found the bottom. Neither has the umbrella.
  rope([[.05,.55,0],[.05,.76,0],[.055,.84,0],[.1,.9,0],[.16,.88,0],[.175,.8,0]],.036,oak,{skin:'hook',k:.01,...wood})
  for(const [p,q,w] of [[[-.14,.62,.02],[-.17,.6,.23],.17],[[-.17,.61,.21],[-.2,.36,.31],.18],[[-.2,.4,.3],[-.24,.2,.31],.2]])
    span(p,q,.05,w,'#41c5aa','soft',{skin:'scarf',k:.03,...satin})
}

function roller({b,post,span,disc}) {
  const gold='#f6b744', paint={skin:'body',k:.03,...enamel}, grey='#8c93a5', axle=(x,y,z,L,r,c,o)=>b(x,y,z,L,2*r,2*r,c,false,0,0,'tube',o)
  axle(0,.24,.265,.76,.225,grey,{skin:'drum',k:.01,...metal})
  for(const i of sides) {
    axle(i*.385,.24,.265,.03,.15,'#596473',shiny)
    span([i*.43,.26,.28],[i*.43,.36,-.05],.09,.055,gold,'tube',{skin:'fork'+i,...enamel})
    axle(i*.39,.16,-.3,.15,.16,ink,{skin:'tyre'+i,k:.01,rough:.8})
    axle(i*.47,.16,-.3,.03,.08,gold,crisp)
    b(i*.3,.43,.125,.12,.12,.06,'#fff2b8',true,0,0,'oval',crisp)
    for(const z of [-.4,-.09])b(i*.29,.62,z,.055,.32,.055,ink,false,0,0,'box',{skin:'roof',k:.004})
  }
  b(0,.34,-.19,.84,.25,.56,gold,false,0,0,'soft',paint)
  b(0,.4,.02,.66,.2,.22,gold,false,0,0,'soft',paint)
  b(0,.6,-.245,.56,.3,.29,'#4d8db8',false,0,0,'box',{skin:null,...enamel,rough:.12})
  b(0,.79,-.235,.76,.07,.52,gold,false,0,0,'soft',{skin:'roof',...enamel})
  b(0,.87,-.235,.13,.14,.13,'#ff682e',true,0,0,'oval',crisp)
  // It is very happy to see the road.
  for(let i=0;i<5;i++)b((i-2)*.075,.385+.012*(i-2)**2,.145,.045,.05,.03,ink,false,0,0,'soft',crisp)
}

function hotdog({b,rope,span}) {
  const bun='#efa14c', soft={k:.03,rough:.65}
  b(0,.04,0,.98,.05,.76,'#47bcb6',false,0,0,'box',{skin:'tray',k:.01,rough:.6})
  for(const i of sides)b(0,.085,i*.355,.98,.08,.05,'#47bcb6',false,0,0,'box',{skin:'tray',k:.01,rough:.6})
  b(0,.07,0,.9,.025,.64,cream,false,0,0,'box',crisp)
  b(0,.19,0,.84,.18,.5,'#f7cf8e',false,0,0,'soft',{...soft,skin:'bun'})
  for(const i of sides) {
    b(0,.27,i*.2,.88,.31,.23,bun,false,0,0,'soft',{...soft,skin:'bun',k:.015})
    b(0,.35,i*.19,.76,.18,.19,'#dd8438',false,0,0,'oval',{skin:'bun',paint:true,feather:.05,rough:.6})
    for(let j=0;j<4;j++)b(-.27+j*.18+i*.03,.42-.004*j,i*.235,.05,.022,.032,'#fff3d6',false,0,j*1.3,'oval',crisp)
  }
  // Longer than the bun, as promised.
  rope(bend([[-.42,.4,.02],[-.2,.365,-.015],[0,.355,0],[.2,.365,.015],[.42,.4,-.02]]),.105,'#cd4d32',{skin:'sausage',k:.03,...enamel})
  rope(bend(Array.from({length:11},(_,i)=>[-.35+i*.07,.47+.012*Math.abs(i-5)/2,i%2?.055:-.055]),2),.027,'#ffd21f',{skin:'mustard',k:.008,...enamel})
}

function witch({b,span,drum,rope}) {
  const plum='#54407e', deep='#443163', wool={skin:'hat',k:.04,...felt}
  b(0,.07,0,.98,.09,.9,plum,false,.05,0,'oval',wool)
  b(-.34,.1,.05,.28,.09,.5,plum,false,.35,0,'oval',wool)
  b(.33,.05,-.1,.32,.08,.5,plum,false,-.1,0,'oval',wool)
  // Slept in, mostly.
  drum('crown',0,.08,0,.38,.31,.17,plum,{...felt,k:.03})
  b(.01,.4,0,.46,.14,.44,deep,false,-.12,0,'oval',{skin:'cone',...felt,k:.03})
  span([0,.38,0],[-.03,.72,0],.33,.33,plum,'tube',{skin:'cone',...felt,k:.05})
  b(-.035,.69,0,.32,.11,.3,deep,false,.2,0,'oval',{skin:'cone',...felt,k:.03})
  span([-.03,.66,0],[-.13,.9,.02],.23,.23,plum,'tube',{skin:'cone',...felt,k:.05})
  span([-.11,.87,.02],[-.36,.86,.04],.19,.19,plum,'cone',{skin:'cone',...felt,k:.05})
  // The band, the buckle and one star that is trying to leave.
  drum('band',0,.13,0,.13,.325,.275,'#bc3976',{...satin,k:.01})
  b(0,.2,.3,.21,.18,.05,'#f6b744',false,0,0,'box',{skin:'buckle',k:.01,...metal})
  b(0,.2,.32,.12,.09,.03,ink,false,0,0,'box',crisp)
  span([-.35,.85,.04],[-.37,.68,.05],.014,.014,cream,'tube',crisp)
  for(let i=0;i<5;i++) {const a=up+i*turn/5; span([-.37,.62,.05],[-.37+.095*Math.cos(a),.62+.095*Math.sin(a),.05],.07,.05,'#ffd25a','cone',crisp,true)}
  for(const [x,y,z,s] of [[.12,.53,.165,.05],[-.12,.6,.125,.045],[.16,.36,.2,.05]])b(x,y,z,s,s,.03,'#ffe28a',true,.78,.4,'box',crisp)
}

function snooze({b,disc,post,span,hoop,rope}) {
  const red='#ed4863', shell={skin:'clock',k:.02,...enamel}
  disc(0,.4,0,.335,.34,red,shell)
  hoop(0,.4,.17,.315,.315,.035,red,shell,{steps:20,upright:true})
  disc(0,.4,.165,.29,.03,cream,{skin:null,rough:.5})
  for(const i of sides) {
    span([i*.17,.16,0],[i*.27,.03,.02],.08,.08,'#7d8594','tube',shiny)
    b(i*.28,.035,.02,.11,.07,.11,ink,false,0,0,'oval',crisp)
    // Bells.
    span([i*.15,.62,0],[i*.215,.8,0],.055,.055,chrome,'tube',{skin:'stalk'+i,...metal})
    b(i*.235,.8,0,.33,.21,.33,red,false,-i*.42,0,'oval',{skin:'bell'+i,k:.01,...enamel})
    b(i*.165,.66,0,.42,.2,.42,red,false,-i*.42,0,'box',{skin:'bell'+i,cut:true,k:.008,...enamel})
    for(const [x,y] of [[i*.235,.4],[0,.4+i*.235]])b(x,y,.185,.045,.045,.015,ink,false,0,0,'oval',crisp)
    // Not awake. Do not ask.
    hoop(i*.105,.475,.186,.052,.042,.013,ink,{skin:'lash'+i,k:.004},{from:.52,to:.98,steps:5,upright:true})
    b(i*.17,.385,.183,.09,.055,.012,'#f7a8c4',false,0,0,'oval',crisp)
  }
  span([0,.68,0],[0,.8,0],.04,.04,ink,'tube',crisp)
  b(0,.81,0,.13,.08,.08,ink,false,0,0,'soft',crisp)
  span([0,.4,.19],[0,.56,.19],.032,.02,ink,'tube',crisp)
  span([0,.4,.19],[.11,.34,.19],.036,.02,ink,'tube',crisp)
  disc(0,.4,.2,.03,.03,red,crisp)
  // Nightcap.
  const cap={skin:'cap',k:.03,fuzz:.6,detail:'knit',rough:.95}
  span([.2,.83,.0],[.34,.95,.02],.27,.27,'#41c5aa','cone',cap)
  span([.3,.92,.02],[.42,.72,.1],.13,.13,'#41c5aa','cone',cap)
  b(.425,.7,.105,.1,.1,.1,cream,false,0,0,'oval',{skin:null,fuzz:.9})
}

function ferry({b,post,span}) {
  const orange='#ff7f28', navy='#2f4468', hull={skin:'hull',k:.02,rough:.45}
  b(0,.06,0,.78,.12,.52,navy,false,0,0,'soft',{skin:'keel',k:.02,rough:.6})
  b(0,.21,0,.86,.24,.62,orange,false,0,0,'soft',hull)
  for(const i of sides)b(i*.34,.21,0,.3,.23,.48,orange,false,0,0,'oval',hull)
  b(0,.31,0,1,.05,.64,'#ef6124',false,0,0,'oval',hull)
  b(0,.4,0,.74,.19,.5,cream,false,0,0,'box',{skin:'deck',k:.015,rough:.5})
  for(const j of sides) for(let i=0;i<5;i++)b(-.26+i*.13,.41,j*.25,.08,.1,.02,'#ffbe55',true,0,0,'box',crisp)
  b(0,.52,0,.86,.06,.62,orange,false,0,0,'box',{skin:'roof',k:.02,rough:.45})
  b(0,.61,0,.46,.13,.34,cream,false,0,0,'box',{skin:'bridge',k:.015,rough:.5})
  b(0,.62,.17,.38,.06,.02,'#40779d',false,0,0,'box',{skin:null,...enamel})
  b(0,.62,-.17,.38,.06,.02,'#40779d',false,0,0,'box',{skin:null,...enamel})
  b(0,.695,0,.5,.045,.38,orange,false,0,0,'box',{skin:'top',k:.01,rough:.45})
  for(const i of sides) {
    post(i*.13,.7,0,.17,.05,navy,{skin:'stack'+i,k:.01,rough:.5})
    post(i*.13,.81,0,.035,.056,cream,crisp)
    b(i*.4,.37,0,.05,.09,.4,navy,false,0,0,'soft',crisp)
  }
  // Still free. Still the best date in the harbor.
  b(.16,.93,.01,.1,.09,.09,'#f4f2ff',false,0,0,'oval',{...cold,skin:'puff',k:.02})
  b(.22,.965,.01,.08,.065,.08,'#f4f2ff',false,0,0,'oval',{...cold,skin:'puff',k:.02})
  span([-.42,.32,0],[-.42,.62,0],.018,.018,chrome,'tube',shiny)
  b(-.36,.575,0,.12,.08,.012,berry,false,0,0,'box',crisp)
  for(const i of sides)b(i*.15,.17,.315,.1,.1,.03,cream,false,0,0,'oval',crisp)
}

const made={
  sofa:[1240,sofa],stove:[1430,stove],radio:[1240,radio],stoopdoor:[1430,stoopdoor],fanlight:[1380,fanlight],catwindow:[1580,catwindow],
  tub:[1430,tub],floorlamp:[1380,floorlamp],neoncat:[1430,neoncat],sheetghost:[1430,sheetghost],fridge:[1340,fridge],
  turntable:[1430,turntable],kennel:[1430,kennel],bigbed:[1430,bigbed],cornice:[1640,cornice],counter:[1420,counter],pizza:[1430,pizza],
  fishtank:[1480,fishtank],jukebox:[1430,jukebox],monstera:[1380,monstera],cauldron:[1380,cauldron],radiator:[1340,radiator],
  globe:[1240,globe],neonmoon:[1340,neonmoon],stool:[1240,stool],gallery:[1240,gallery],disco:[1340,disco],
  'gift-open':[1150,giftOpen],'mintgift-open':[1150,mintOpen],'bowl-full':[1050,rig=>dish(rig,true)],
  books:[1430,books],table:[1050,table],fireplace:[1430,fireplace],planter:[1340,planter],candle:[1050,candle],cane:[1050,cane],
  bench:[1410,bench],tower:[1150,tower],lantern:[1340,lantern],amp:[1340,amp],keys:[1430,keys],guitar:[1340,guitar],drum:[1150,drum],
  mic:[1150,mic],bowl:[960,rig=>dish(rig,false)],bed:[1150,bed],cat:[1240,cat],hide:[1150,hide],pumpkin:[1340,pumpkin],
  cups:[1150,cups],popcorn:[1150,popcorn],purse:[1240,purse],roller:[1340,roller],hotdog:[1240,hotdog],witch:[1240,witch],
  snooze:[1290,snooze],ferry:[1340,ferry]
}

let shelf
export const pieceRigs=()=>shelf??=Object.entries(made).map(([id,[budget,build]])=>kit(id,budget,build))
