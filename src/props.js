// Sculpted street furniture. Each prop is modelled once, standing on the
// ground at the origin and facing +Z, then placed many times by world/kit.js.
// Sizes match the solid hulls there, so a prop may be scaled but not stretched.
import {figure} from './figure.js'
import {placedProps} from './cityprops.js'
import {placedShore} from './shoreprops.js'
import {scenes} from './scenes.js'
import {tableTwo} from './people/staff-a.js'

const up=Math.PI/2, turn=2*Math.PI, sides=[-1,1]
const snow='#f4f2ff', shade='#d4e3f1', iron='#34304a', edge='#5a5478', brass='#ffb548'
const raspberry='#c73359', cherry='#cc3448', lemon='#ffe29c', cream='#fff1c9', coal='#25202f'
const needles=['#114d48','#1a5a50','#23685a','#347d63'], wood='#824337', oak='#b56b4a'
export const cold={skin:'snow',rough:.85,fuzz:.35,k:.05}, metal={detail:'metal',rough:.3}
export const paper={rough:.55}, satin={rough:.38,fuzz:.12}, felt={fuzz:.55,rough:.92}

// Repeatable wobble, so nothing is evenly spaced and every bake is the same.
export const wobble=(i,j=0)=>{const v=Math.sin(i*127.1+j*311.7)*43758.5453; return 2*(v-Math.floor(v))-1}

// What is left of each cone after a drum is sliced, for clearance checks.
const sliced=new WeakMap()

// The furniture people build with (pieces.js) shares these helpers.
export function prop(id,budget,build) {
  const rig=figure('prop/'+id,'',0,0), {b}=rig
  const own={
    ...rig,
    // Upright cylinder, standing on y.
    post(x,y,z,h,r,color,opts,glow=false) {b(x,y+h/2,z,h,2*r,2*r,color,glow,up,0,'tube',opts)},
    // Bar, spike or bough between two points.
    span([x,y,z],[u,v,t],h,d,color,shape='tube',opts,glow=false) {
      b((x+u)/2,(y+v)/2,(z+t)/2,Math.hypot(u-x,v-y,t-z),h,d,color,glow,
        Math.atan2(v-y,Math.hypot(u-x,t-z)),Math.atan2(z-t,u-x),shape,opts)
    },
    // Tapered drum in a skin of its own. A cone, sliced off level at both ends.
    drum(skin,x,y,z,h,r,top,color,opts) {
      const wide=Math.max(r,top), L=h*wide/Math.abs(r-top), way=r>top?1:-1
      b(x,way>0?y+L/2:y+h-L/2,z,L,2*wide,2*wide,color,false,way*up,0,'cone',{skin,k:.008,...opts})
      sliced.set(rig.actor.joints.at(-1).parts.at(-1),{y:y+h/2,w:h,rz:up,shape:'tube'})
      b(x,way>0?y+h+L/2:y-L/2,z,3*wide,L,3*wide,color,false,0,0,'box',{skin,k:.008,cut:true})
    },
    // Closed or open rope through many points, fat enough for the sculptor.
    rope(points,r,color,opts,glow=false) {
      for(let i=1;i<points.length;i++) {
        const [p,q]=[points[i-1],points[i]], c=Array.isArray(color)?color[i%color.length]:color
        const L=Math.hypot(q[0]-p[0],q[1]-p[1],q[2]-p[2])+1.3*r
        b((p[0]+q[0])/2,(p[1]+q[1])/2,(p[2]+q[2])/2,L,2*r,2*r,c,glow,
          Math.atan2(q[1]-p[1],Math.hypot(q[0]-p[0],q[2]-p[2])),Math.atan2(p[2]-q[2],q[0]-p[0]),'oval',opts)
      }
    },
    // A full bow: two hollow loops, a knot and two tails with a swallow's cut.
    bow(x,y,z,s,color,dark,{tilt=.42,tails=true,depth=.55}={}) {
      for(const i of sides) {
        const m=i*s*(i>0?.3:.27), skin='bow'+i, h=y+s*.09
        b(x+m,h,z,s*.6,s*.38,s*depth,color,false,i*tilt,0,'oval',{skin,...satin,k:.01})
        b(x+m*1.13,h+s*.02,z+s*.04,s*.31,s*.15,s,dark,false,i*tilt,0,'oval',{skin,cut:true,...satin,k:.02})
        if(tails)own.span([x+i*s*.05,y,z+s*.05],[x+i*s*(i>0?.42:.31),y-s*(i>0?.5:.62),z+s*.13],s*.13,s*.23,i>0?color:dark,'lock',{skin:'tails',...satin,k:.02})
      }
      b(x,y+s*.05,z+s*.05,s*.23,s*.25,s*(depth*.9),color,false,.1,0,'soft',{skin:'knot',...satin})
    }
  }
  build(own)
  return Object.assign(rig.actor,{prop:true,budget,ground:0})
}

// One sweeping branch. Three fingers and the snow it is carrying.
function bough({span},a,y,r0,r,drop,thick,green,tip,load,skin,wide=1.75) {
  const at=(angle,rad,h)=>[rad*Math.cos(angle),h,rad*Math.sin(angle)]
  const k=.03
  span(at(a,r0,y),at(a,r,y-drop),thick,thick*wide,green,'lock',{skin,k,fuzz:.5,rough:.9})
  for(const s of sides) {
    const spread=.4*thick/Math.max(.2,r)*2.6
    span(at(a+s*spread*.2,r0+.3*(r-r0),y-drop*.2),at(a+s*spread,r*(s>0?.95:.89),y-drop*1.07),thick*.76,thick*1.1,tip,'lock',{skin,k,fuzz:.5,rough:.9})
  }
  if(load)span(at(a,r0,y+thick*.32),at(a+.03*load,r0+(r-r0)*(.8+.1*load),y+thick*.36-drop*.76),thick*.72,thick*(wide+.2*load),snow,'lock',{...cold,skin,k:.035})
}

function star({b,span},y,s,tilt) {
  const lit={skin:null}
  for(let i=0;i<5;i++) {
    const a=up+tilt+i*turn/5
    span([.12*s*Math.cos(a),y+.12*s*Math.sin(a),0],[s*Math.cos(a),y+s*Math.sin(a),0],s*.66,s*.36,lemon,'cone',lit,true)
  }
  b(0,y,0,s*.82,s*.82,s*.5,'#fff6ce',true,0,0,'oval',lit)
}

// Tribeca's own tree. Seven tiers of drooping boughs under fresh snow, gold
// garlands, glass balls and a star that somebody put on in a hurry.
function festiveTree(rig) {
  const {b,span}=rig, balls=['#ffce3a','#f02f5c','#36d0a2','#ff7644','#ffe29c']
  b(0,.42,0,.36,.84,.34,wood,false,0,0,'soft',{skin:'trunk',rough:.95})
  for(let i=0;i<5;i++) {
    const a=i*turn/5+.4
    span([.1*Math.cos(a),.5,.1*Math.sin(a)],[.44*Math.cos(a),.02,.44*Math.sin(a)],.17,.2,'#6e372f','lock',{skin:'trunk',rough:.95,k:.05})
  }
  // The heart of the tree, so no gap shows daylight.
  b(0,2.95,0,3.9,1.5,1.5,needles[0],false,up,0,'cone',{skin:'tree',k:.03,fuzz:.5,rough:.9})
  const count=[10,10,9,8,7,6,5]
  for(let i=0;i<7;i++) {
    const f=i/6, reach=1.36*(1-f)**.9+.3, y=1.4+3.08*f**.95, n=count[i], drop=.2+.38*(1-f)**.7, thick=.35-.14*f
    const tips=[]
    for(let j=0;j<n;j++) {
      const a=(j+.5*(i&1)+.13*wobble(i,j))*turn/n, r=reach*(1+.06*wobble(j,i+3)), fall=drop*(1+.13*wobble(i+5,j))
      // Fleur and Molly have been here: one bough is missing at cat height.
      const bare=i===0&&j===2
      if(!bare)bough(rig,a,y,.05,r,fall,thick,needles[Math.min(2,(i+j)%3)],needles[1+(i+j)%3],.62+.38*wobble(j,i),'tree',1.8+.45*(1-f))
      tips.push({a,r,y:y-fall,bare})
    }
    // Gold rope looped from bough to bough on every other tier.
    if(i&1) for(const [j,p] of tips.entries()) {
      const q=tips[(j+1)%n], step=((q.a-p.a)%turn+turn)%turn
      const at=t=>{
        const r=(p.r+(q.r-p.r)*t)*(.86+.1*Math.sin(Math.PI*t)), a=p.a+step*t
        return [r*Math.cos(a),p.y+(q.y-p.y)*t+.17*drop+.24*thick-.14*Math.sin(Math.PI*t),r*Math.sin(a)]
      }
      for(let k=0;k<3;k++)span(at(k/3),at((k+1)/3),.066,.066,'#ffc251','tube',{skin:null,rough:.35,fuzz:.2})
    }
    for(const [j,p] of tips.entries()) {
      const s=j%2?.12:.169, r=p.r*.97
      if(!p.bare&&(j%2===0||i===2))
        b(r*Math.cos(p.a+.06),p.y-s*.42,r*Math.sin(p.a+.06),s,s*1.05,s,balls[(j+2*i)%5],true,0,0,'oval',{skin:null,detail:'gloss'})
    }
  }
  // The leader, with the snow it caught first.
  span([0,4.34,0],[.02,4.96,0],.3,.3,needles[2],'cone',{skin:'tree',k:.08,fuzz:.5,rough:.9})
  span([-.03,4.42,0],[.03,4.86,0],.26,.28,snow,'lock',{...cold,skin:'tree',k:.08})
  star(rig,5.06,.6,.13)
  // The one that got away.
  b(.98,.09,1.02,.18,.18,.18,balls[1],true,0,0,'oval',{skin:null,detail:'gloss'})
}

// Street trees: four fat snowy tiers on a bent trunk.
function streetTree(rig,[dark,mid,light],bend,house) {
  const {b,span}=rig
  b(.02*bend,.4,0,.27,.86,.27,wood,false,-.07*bend,0,'soft',{skin:'trunk',rough:.95})
  for(let i=0;i<4;i++) {
    const a=i*turn/4+.5
    span([.05*Math.cos(a),.34,.05*Math.sin(a)],[.3*Math.cos(a),.01,.3*Math.sin(a)],.13,.15,wood,'lock',{skin:'trunk',rough:.95,k:.04})
  }
  b(.05*bend,2.45,0,2.9,.8,.8,dark,false,up,0,'cone',{skin:'tree',k:.03,fuzz:.5,rough:.9})
  const count=[9,8,6,5]
  for(let i=0;i<4;i++) {
    const f=i/3, reach=.93-.52*f, y=1.42+2.08*f, n=count[i], x=bend*.09*Math.sin(f*2.6)
    const shifted={span:(p,q,...rest)=>span([p[0]+x,p[1],p[2]],[q[0]+x,q[1],q[2]],...rest)}
    for(let j=0;j<n;j++) {
      const a=(j+.5*(i&1)+.15*wobble(i+bend*3,j))*turn/n
      bough(shifted,a,y,.03,reach*(1+.08*wobble(j,i+bend)),(.52-.1*f)*(1+.12*wobble(i,j+bend*7)),.36-.11*f,j%2?dark:mid,j%3?mid:light,.7+.3*wobble(j,i),'tree')
    }
  }
  // A soft cap of snow, pulled into a peak.
  span([0,3.36,0],[bend*.05,3.98,0],.3,.3,mid,'cone',{skin:'tree',k:.08,fuzz:.5,rough:.9})
  span([-.03*bend,3.42,0],[bend*.1,4.06,0],.3,.34,snow,'lock',{...cold,skin:'tree',k:.1})
  if(house) {
    // A bird box with a light on.
    b(.34,1.16,.72,.24,.27,.2,'#d78964',false,0,.2,'box',{skin:null})
    b(.36,1.17,.83,.09,.1,.03,'#ffb448',true,0,.2,'oval',{skin:null})
    for(const i of sides)b(.34+i*.075,1.335,.73,.21,.045,.28,wood,false,-i*.62,.2,'box',{skin:null})
    b(.34,1.4,.73,.23,.09,.27,snow,false,0,.2,'soft',cold)
  }
}

function wreathOn(rig,x,y,z,s) {
  const {b,span}=rig, n=15, leafy={skin:'wreath',k:.02*s,fuzz:.5,rough:.9}
  for(let i=0;i<n;i++) for(const [j,off] of [-1,1,0].entries()) {
    const a=(i+j*.33)*turn/n, r=s*(.38+off*.03), q=a+(off?.4:.55), out=s*(off>0?.57+.03*wobble(i):off<0?.2:.43)
    span([x+r*Math.cos(a),y+r*Math.sin(a),z+s*(off?.01:.05)],
      [x+out*Math.cos(q),y+out*Math.sin(q),z+s*(off?.05:.19)],s*.15,s*.14,needles[1+(i+j)%3],'lock',leafy)
  }
  for(const [a,r] of [[1.1,.39],[2.2,.36],[2.75,.42]])
    b(x+s*r*Math.cos(a),y+s*(r*Math.sin(a)+.06),z+s*.07,s*.3,s*.11,s*.17,snow,false,a-up,0,'oval',{...cold,skin:'wreath',k:.03*s})
  for(const [a,r] of [[.25,.4],[.52,.37],[1.75,.41],[3.6,.4],[3.9,.36]])
    b(x+s*r*Math.cos(a),y+s*r*Math.sin(a),z+s*.16,s*.1,s*.1,s*.1,a<1||a>3?'#ec3f6c':brass,a>1&&a<3,0,0,'oval',{skin:null,detail:'gloss'})
  rig.bow(x-.05*s,y-s*.38,z+s*.19,s*.66,raspberry,'#8f2148',{depth:.36})
}

function lamp(rig,dressed) {
  const {b,post,drum,span}=rig, cast={...metal,rough:.42}
  drum('foot',0,0,0,.2,.24,.17,iron,cast)
  drum('foot2',0,.19,0,.42,.15,.085,iron,cast)
  b(0,.2,0,.42,.09,.42,edge,false,0,0,'oval',{skin:null,...cast})
  b(0,.61,0,.24,.09,.24,brass,false,0,0,'oval',{skin:null,...metal})
  post(0,.6,0,2.36,.058,iron,{skin:null,...cast})
  for(let i=0;i<6;i++)post(.055*Math.cos(i*turn/6),.66,.055*Math.sin(i*turn/6),2.2,.02,edge,{skin:null,...cast})
  // A flared collar holds the glass like a tulip.
  drum('collar',0,2.84,0,.24,.075,.24,iron,cast)
  b(0,2.88,0,.21,.08,.21,brass,false,0,0,'oval',{skin:null,...metal})
  b(0,3.09,0,.54,.08,.54,edge,false,0,0,'oval',{skin:null,...cast})
  b(0,3.37,0,.42,.6,.42,'#ffe8a6',true,0,0,'soft',{skin:'glass'})
  for(let i=0;i<4;i++) {
    const a=i*turn/4+turn/8, r=.268
    span([.225*Math.cos(a),3.09,.225*Math.sin(a)],[r*Math.cos(a),3.38,r*Math.sin(a)],.045,.045,iron,'tube',{skin:null,...cast})
    span([r*Math.cos(a),3.36,r*Math.sin(a)],[.24*Math.cos(a),3.68,.24*Math.sin(a)],.045,.045,iron,'tube',{skin:null,...cast})
  }
  b(0,3.68,0,.66,.1,.66,iron,false,0,0,'oval',{skin:'cap',...cast})
  b(0,3.86,0,.4,.46,.46,iron,false,up,0,'cone',{skin:'cap',k:.05,...cast})
  b(.01,3.78,0,.6,.15,.58,snow,false,.05,0,'oval',cold)
  b(.03,3.86,.01,.36,.17,.35,snow,false,.1,0,'oval',cold)
  post(0,3.9,0,.13,.03,iron,{skin:null,...cast})
  b(0,4.05,0,.11,.13,.11,brass,false,0,0,'oval',{skin:null,...metal})
  if(dressed) {
    for(const i of sides) {
      span([0,2.56,0],[i*.44,2.56,0],.05,.05,iron,'tube',{skin:null,...cast})
      b(i*.46,2.56,0,.09,.09,.09,brass,false,0,0,'oval',{skin:null,...metal})
    }
    b(.24,2.61,0,.3,.07,.11,snow,false,0,0,'oval',cold)
    wreathOn(rig,.05,2.46,.13,.68)
  }
}

function bench(rig) {
  const {b,rope,span}=rig, cast={skin:'iron',k:.014,...metal,rough:.42}
  for(const i of sides) {
    const x=i*.92, line=[]
    // Each end is one bar of iron: scroll foot, seat rail, back and arm.
    rope([[x,.05,.36],[x,.03,.3],[x,.12,.25],[x,.28,.27],[x,.42,.3],[x,.47,.2],[x,.46,0],[x,.45,-.2]],.036,iron,cast)
    rope([[x,.05,-.4],[x,.03,-.34],[x,.14,-.27],[x,.32,-.21],[x,.5,-.22],[x,.72,-.27],[x,.95,-.33],[x,1.05,-.36]],.038,iron,cast)
    for(let j=0;j<=12;j++) {
      const a=j*.52, r=.115-.0065*j
      line.push([x,.68+r*Math.sin(a+.4),.23+r*Math.cos(a+.4)])
    }
    rope([[x,.76,-.29],[x,.79,-.12],[x,.8,.08],[x,.78,.2],line[0]],.036,edge,cast)
    rope(line,.026,edge,cast)
    rope([[x,.45,.22],[x,.57,.24],[x,.62,.29]],.03,iron,cast)
    rope([[x,.2,.25],[x,.27,.08],[x,.27,-.08],[x,.2,-.23]],.026,iron,cast)
  }
  for(let j=0;j<4;j++)b(0,.515-.012*Math.abs(j-1.3),.27-j*.145,2.2,.052,.122,j%2?oak:'#a85f43',false,.002*(j-1),0,'box',{skin:null,rough:.7})
  for(let j=0;j<3;j++)b(0,.67+j*.165,-.225-j*.043,2.2,.125,.05,j%2?'#a85f43':oak,false,.003*(1-j),0,'box',{skin:null,rough:.7})
  // Two sets of initials on a little brass plate.
  b(.5,.835,-.236,.2,.075,.016,brass,false,0,0,'box',{skin:null,...metal})
  // Snow, except where two people sat a minute ago.
  for(const [x,w,h] of [[-.93,.34,.13],[-.68,.44,.17],[-.38,.42,.12],[.93,.32,.12],[.77,.3,.15]])b(x,.55,.03+.03*wobble(x*9),w,h,.5,snow,false,0,0,'soft',cold)
  for(const [x,w,h] of [[-.86,.5,.12],[-.5,.56,.15],[-.06,.62,.11],[.36,.5,.14],[.78,.58,.12]])b(x,1.085,-.33,w,h,.16,snow,false,.02*wobble(x*5),0,'soft',cold)
  for(const i of sides)b(i*.92,.85,-.02,.12,.06,.3,snow,false,0,0,'oval',cold)
}

// Gifts are authored one metre across and scaled down to fit their tags.
function gift(rig,color,dark,ribbon,shadow,pattern) {
  const {b}=rig
  b(0,.4,0,.93,.8,.93,color,false,0,.02,'box',{skin:'paper',k:.05,...paper})
  b(0,.4,0,1,.78,1,color,false,0,.02,'soft',{skin:'paper',k:.05,...paper})
  b(0,.8,0,1.04,.17,1.04,color,false,0,-.03,'box',{skin:'lid',k:.03,...paper})
  b(0,.815,0,1.09,.19,1.09,color,false,0,-.03,'soft',{skin:'lid',k:.03,...paper})
  // Printed paper: candy stripes, bands or nothing but a good fold.
  for(const i of [-2,-1,0,1,2]) {
    if(pattern==='stripe')for(const z of [0,1])b(z?0:i*.19,.36,z?i*.19:0,z?1.2:.075,.8,z?.075:1.2,dark,false,0,0,'box',{skin:'paper',paint:true})
    if(pattern==='band')b(0,.38+i*.15,0,1.2,.06,1.2,dark,false,0,0,'box',{skin:'paper',paint:true})
  }
  for(const turned of [0,1]) {
    const [w,d]=turned?[1.06,.17]:[.17,1.06]
    b(0,.4,0,w,.8,d,ribbon,false,0,0,'box',{skin:'ribbon',k:.02,...satin})
    b(0,.82,0,turned?1.13:.18,.22,turned?.18:1.13,ribbon,false,0,-.03,'box',{skin:'ribbon',k:.02,...satin})
  }
  rig.bow(0,.99,0,.82,ribbon,shadow,{tails:false})
  for(const i of sides)rig.span([i*.04,.99,.06],[i*(.36+.05*i),.94,.42+.07*i],.1,.22,shadow,'lock',{skin:'tails',...satin})
}
function hatbox(rig,color,dark,ribbon,shadow) {
  const {b,post}=rig
  post(0,.02,0,.72,.45,color,{skin:'paper',k:.02,...paper})
  for(let i=0;i<8;i++) {
    const a=i*turn/8
    b(.45*Math.cos(a),.36,.45*Math.sin(a),.2,.9,.16,dark,false,0,-a,'box',{skin:'paper',paint:true})
  }
  post(0,.66,0,.2,.495,ribbon,{skin:'lid',k:.02,...satin})
  b(0,.86,0,.95,.12,.95,color,false,0,0,'oval',{skin:'lid',k:.03,...paper})
  b(0,.72,0,1.02,.055,1.02,shadow,false,0,0,'box',{skin:'lid',paint:true})
  rig.bow(0,1,0,.9,ribbon,shadow,{tails:false,tilt:.5})
  for(const i of sides)rig.span([i*.05,.98,.05],[i*.26,.93,.42],.1,.2,shadow,'lock',{skin:'tails',...satin})
}
function parcel(rig,color,dark,ribbon,shadow) {
  // Whatever this is, it is certainly not a bone.
  const {b,span}=rig, wrap={skin:'paper',k:.06,...paper}
  span([-.34,.21,-.09],[.34,.23,.09],.3,.34,color,'tube',wrap)
  for(const i of sides) for(const j of sides)
    b(i*.36+.015*j,.21+.012*i*j,i*.09+j*.13,.31,.36+.03*i*j,.29,color,false,i*j*.12,j*i*.3-.25,'soft',wrap)
  // Creases where the paper was forced to agree, and a stripe for luck.
  for(const [x,y,z,a] of [[-.2,.38,.1,.5],[.22,.39,.02,-.4],[.05,.3,.21,.1],[-.28,.34,-.12,-.7]])
    b(x,y,z,.26,.02,.03,shadow,false,.2*a,a,'oval',{...wrap,cut:true,k:.03})
  for(let i=-3;i<=3;i++)b(i*.155,.25,0,.05,.8,1.4,dark,false,-.4,-.26,'box',{skin:'paper',paint:true})
  for(const x of [-.11,.12])b(x,.22+.02*x,x*.26,.075,.375,.4,ribbon,false,.05,-.26,'soft',{skin:'ribbon',...satin})
  rig.bow(0,.44,.03,.66,ribbon,shadow,{tails:false})
  for(const i of sides)span([i*.04,.44,.08],[i*.26,.33,.36],.08,.17,shadow,'lock',{skin:'tails',...satin})
  span([.1,.42,.2],[.36,.33,.44],.014,.014,cream,'tube',{skin:null})
  b(.39,.27,.44,.2,.13,.015,cream,false,-.3,-.3,'box',{skin:null,...paper})
}

function snowman(rig,hat,band) {
  const {b,span,drum,rope}=rig, ball={...cold,skin:'snowman',k:.05}, knit={fuzz:.6,rough:.92,detail:'knit',k:.02}
  // Rolled across a lawn, stacked in a hurry and starting to lean.
  b(.01,.24,0,1.02,.46,.98,snow,false,0,0,'soft',ball)
  b(0,.45,.02,1.09,.9,1.05,snow,false,.05,0,'oval',ball)
  b(-.03,.99,.02,.77,.64,.75,snow,false,-.06,0,'oval',ball)
  b(-.02,1.44,.04,.64,.58,.62,snow,false,.05,0,'oval',ball)
  b(-.02,1.35,.08,.6,.34,.55,snow,false,.04,0,'oval',ball)
  for(const [x,z,w] of [[-.42,.24,.42],[.46,.16,.36],[.12,-.44,.5],[-.36,-.3,.4]])b(x,.07,z,w,.2,w*.8,snow,false,0,0,'oval',ball)
  // Two mitten pats that never quite smoothed out.
  for(const [x,y,z,a] of [[.33,.62,.36,.5],[.27,1.1,.27,.2]])b(x,y,z,.16,.13,.07,shade,false,a,.6*Math.sign(x),'oval',{...ball,cut:true,k:.04})
  for(const [i,y] of [[-1,1.53],[1,1.545]]) {
    b(-.02+i*.115,y,.33,.085,.105,.06,coal,false,0,i*.2,'soft',{skin:null,rough:.3})
    b(-.035+i*.115,y+.022,.362,.024,.028,.014,'#fff8e6',true,0,0,'oval',{skin:null})
    span([-.02+i*.055,y+(i>0?.105:.08),.34],[-.02+i*.2,y+(i>0?.1:.07),.29],.055,.04,wood,'lock',{skin:null})
    b(-.02+i*.185,1.39,.315,.12,.08,.04,'#f3b6c4',false,0,i*.55,'oval',{skin:'snowman',paint:true,feather:.02})
  }
  // A carrot with a bend and a few rings.
  span([-.02,1.435,.3],[.02,1.43,.52],.13,.13,'#ef843c','tube',{skin:'carrot',k:.02,rough:.6})
  span([.012,1.43,.47],[.1,1.385,.74],.125,.125,'#ef843c','cone',{skin:'carrot',k:.03,rough:.6})
  for(const [i,z] of [.38,.47,.56].entries())b(.01+.018*i,1.43-.006*i,z,.14,.14,.012,'#c9602b',false,0,.15,'oval',{skin:'carrot',paint:true})
  for(let j=0;j<5;j++) {
    const u=(j-2)*.072
    b(-.005+u,1.3+3.2*u*u+.01*(j===4),.36-1.1*u*u,.05,.046,.045,coal,false,0,0,'soft',{skin:null,rough:.4})
  }
  for(const [y,z] of [[.98,.395],[.8,.42],[.58,.52]])b(.01,y,z,.095,.1,.055,coal,false,.2*wobble(y*9),0,'soft',{skin:null,rough:.4})
  // The scarf is real, borrowed and never coming back.
  for(let i=0;i<14;i++) {
    const a=i*turn/14
    b(-.02+.32*Math.cos(a),1.155+.02*Math.sin(a*2),.03+.31*Math.sin(a),.19,.16,.13,i%4<2?'#d44456':'#e8606a',false,.1,-a+up,'soft',{skin:'scarf',...knit})
  }
  span([.2,1.2,.33],[.29,.72,.5],.1,.2,'#d44456','tube',{skin:'scarf',...knit})
  b(.2,1.17,.35,.19,.2,.14,'#e8606a',false,.3,0,'soft',{skin:'scarf',...knit})
  for(const y of [.98,.84])b(.245+(.98-y)*.2,y,.41+(.98-y)*.35,.24,.05,.2,cream,false,.18,0,'box',{skin:'scarf',paint:true})
  for(let i=0;i<4;i++)span([.225+i*.045,.74,.5],[.24+i*.05,.62,.54],.034,.034,cream,'lock',{skin:null,...felt})
  // Felt hat, sat on once.
  const wool={skin:'hat',k:.03,...felt}
  b(-.03,1.68,.02,.94,.09,.9,hat,false,.11,0,'oval',wool)
  b(-.36,1.665,.02,.2,.1,.6,hat,false,.45,0,'oval',wool)
  b(-.055,1.86,0,.54,.4,.52,hat,false,.11,0,'soft',wool)
  b(-.09,2.02,0,.56,.16,.52,hat,false,.2,0,'oval',wool)
  b(-.05,2.12,.03,.26,.12,.3,hat,false,.2,0,'oval',{...wool,cut:true,k:.06})
  b(-.045,1.765,0,.59,.085,.57,band,false,.11,0,'soft',{skin:'band',...satin})
  span([.21,1.77,.16],[.29,2.08,.1],.035,.12,'#5fb8a2','lock',{skin:null,...felt})
  b(-.12,2.09,-.03,.4,.08,.36,snow,false,.22,0,'oval',cold)
  // Twig arms, one holding the fare home.
  const twig={skin:null,rough:.9}
  for(const i of sides) {
    const h=i>0?1.28:1.4
    span([i*.3,1.02,.05],[i*.6,1.13,.1],.06,.06,wood,'cone',twig)
    span([i*.3,1.02,.05],[i*.62,1.14,.1],.045,.045,wood,'tube',twig)
    span([i*.6,1.13,.1],[i*.8,h,.14],.044,.044,wood,'cone',twig)
    span([i*.58,1.12,.1],[i*.8,1.13,.2],.035,.035,wood,'cone',twig)
    span([i*.66,1.17,.11],[i*.68,h,.08],.03,.03,wood,'cone',twig)
  }
  b(.8,1.24,.16,.17,.11,.012,'#ffc251',false,.3,-.2,'box',{skin:null,rough:.3})
  b(.8,1.225,.168,.172,.03,.006,'#42609b',false,.3,-.2,'box',{skin:null,rough:.3})
}

export const awnings={green:'#25805f',red:'#cc3447',plum:'#8a3d78',blue:'#2b8aa8',pink:'#d4577d',navy:'#344579'}
function kiosk(rig) {
  const {b,post,span}=rig, plank={skin:'wood',k:.012,rough:.75}, timber='#96523f', deep='#6e372f'
  b(0,.56,0,3.2,1,1.58,timber,false,0,0,'box',plank)
  b(0,.08,0,3.35,.16,1.72,'#5c2f35',false,0,0,'box',plank)
  for(const i of sides) {
    b(i*1.6,.56,0,.1,1,1.68,deep,false,0,0,'box',plank)
    for(const j of [-1,0,1])b(i*1.6,.6,j*.52,.16,.6,.38,'#a85f43',false,0,0,'box',plank)
    for(const j of sides) {
      post(i*1.54,1.1,j*.7,1.36,.055,cream,{skin:null})
      for(const y of [1.2,2.36])b(i*1.54,y,j*.7,.16,.09,.16,brass,false,0,0,'oval',{skin:null,...metal})
    }
  }
  for(let i=-3;i<=3;i++)b(i*.42,.62,-.8,.32,.66,.1,'#a85f43',false,0,0,'box',plank)
  // Two layers of counter, softened by years of elbows.
  b(0,1.075,0,3.46,.08,1.8,oak,false,0,0,'box',{skin:'counter',k:.01,rough:.6})
  b(0,1.14,0,3.56,.075,1.9,cream,false,0,0,'box',{skin:'counter',k:.01,rough:.5})
  for(const z of [.95,-.95])b(0,1.14,z,3.5,.09,.05,cream,false,0,0,'oval',{skin:'counter',k:.03,rough:.5})
  // Shelves of sweets at the back and two work lamps over the till.
  b(0,1.52,-.73,3,.8,.08,deep,false,0,0,'box',{skin:'shelf',k:.01,rough:.75})
  for(const y of [1.46,1.9])b(0,y,-.62,2.96,.07,.28,oak,false,0,0,'box',{skin:'shelf',k:.01,rough:.75})
  for(let i=0;i<7;i++) if(i!==4)
    b(-1.22+i*.4,1.6+.02*(i%2),-.58,.2,i%3?.21:.28,.2,['#ec3f6c',cream,'#5fd9b8','#ffc251'][i%4],false,0,0,i%3?'soft':'oval',{skin:null,detail:'gloss',rough:.25})
  for(const x of [-.9,.9]) {
    b(x,2.2,-.1,.26,.24,.24,iron,false,up,0,'cone',{skin:null,...metal})
    b(x,2.1,-.1,.14,.14,.14,'#ffe8a6',true,0,0,'oval',{skin:null})
  }
  // Copper urns, stacked cups and a jar for tips.
  for(const [i,x] of [-1.12,-.62].entries()) {
    const copper=i?'#c96a45':'#d98a52'
    post(x,1.17,-.12,.44-.06*i,.17,copper,{skin:null,...metal})
    b(x,1.61-.06*i,-.12,.34,.24,.34,copper,false,0,0,'oval',{skin:null,...metal})
    for(const [y,h,r] of [[1.17,.06,.19],[1.57-.06*i,.045,.185],[1.71-.06*i,.07,.035]])post(x,y,-.12,h,r,r<.1?iron:brass,{skin:null,...metal})
    span([x,1.32,0],[x,1.32,.14],.055,.055,brass,'tube',{skin:null,...metal})
  }
  const cup=(x,y,z,color)=>b(x,y+.17-.29,z,.58,.17,.17,color,false,-up,0,'cone',{skin:null,rough:.6})
  for(const [x,z,c] of [[-.2,.42,'#c73359'],[.05,.55,'#c73359'],[.28,.38,'#2f8a5e']]) {
    cup(x,1.18,z,c)
    post(x,1.345,z,.03,.09,cream,{skin:null,rough:.6})
  }
  for(const [x,n] of [[.62,3],[.86,2]])for(let j=0;j<n;j++)cup(x,1.18+j*.075,.12,j%2?'#e4d2ac':cream)
  b(1.2,1.33,.2,.23,.32,.23,'#b7e3ea',false,0,0,'soft',{skin:null,detail:'gloss'})
  b(1.2,1.5,.2,.2,.06,.2,'#ffc251',false,0,0,'oval',{skin:null,...metal})
  // Flat board for the painted sign, with a carved edge around it.
  const board={skin:'board',k:.006,rough:.7}
  b(0,2.98,0,2.96,.64,.09,'#5c2f35',false,0,0,'box',board)
  for(const i of sides) {
    b(0,2.98+i*.325,.02,3.04,.065,.13,brass,false,0,0,'box',{...board,...metal})
    b(i*1.49,2.98,.02,.065,.7,.13,brass,false,0,0,'box',{...board,...metal})
    post(i*1.2,2.45,-.02,.24,.04,iron,{skin:null})
  }
  for(const [x,w,h] of [[-1.05,.9,.13],[-.35,.95,.17],[.4,.8,.12],[1.08,.85,.16]])b(x,3.355,0,w,h,.22,snow,false,.02*wobble(x),0,'soft',cold)
}

// The coloured half of a kiosk: canvas roof, front panel and bunting.
function awning(rig,hue) {
  const {b}=rig, canvas={skin:'canvas',k:.03,rough:.9,fuzz:.25,detail:'denim'}
  // Three spans falling forward, each hanging a little lower in the middle.
  for(const [z,y,L,slope] of [[-.72,2.56,.82,-.02],[0,2.53,.86,.07],[.7,2.45,.8,.17]])
    b(0,y,z,L,.075,3.7,cream,false,-slope,-up,'box',canvas)
  for(let i=-5;i<=5;i++) {
    const x=i*.335
    b(x,2.33,1.05,.325,.2,.075,i%2?hue:cream,false,0,0,'oval',canvas)
    b(x,2.36,1.05,.335,.12,.07,i%2?hue:cream,false,0,0,'box',canvas)
    if(i%2)b(x,2.5,0,.335,.7,2.3,hue,false,0,0,'box',{skin:'canvas',paint:true})
  }
  for(const s of sides) for(let i=0;i<6;i++) {
    b(s*1.84,2.38+.016*(5-i),-.88+i*.35,.075,.24,.34,i%2?hue:cream,false,0,0,'oval',canvas)
    b(s*1.84,2.45+.012*(5-i),-.88+i*.35,.07,.14,.35,i%2?hue:cream,false,0,0,'box',canvas)
  }
  for(const [x,z,w,h,d] of [[-1.3,-.4,1.1,.2,1.1],[-.45,-.5,1.2,.24,1],[.5,-.42,1.2,.2,1.1],[1.32,-.45,1,.23,1.15],[-1.05,.38,1.1,.17,.8],[.1,.3,1.1,.15,.6],[1.2,.42,.9,.17,.85]])
    b(x,2.61-.03*(z>0),z,w,h,d,snow,false,0,0,'soft',{...cold,k:.09})
  // Panelled front, with a row of felt scallops under the counter.
  b(0,.56,.8,3.02,.74,.05,hue,false,0,0,'box',{skin:null,rough:.6})
  for(const x of [-1.02,0,1.02])b(x,.54,.83,.86,.5,.04,cream,false,0,0,'box',{skin:null,rough:.6})
  for(const x of [-1.02,0,1.02])b(x,.54,.845,.76,.4,.04,hue,false,0,0,'box',{skin:null,rough:.6})
  for(let i=0;i<9;i++)b(-1.44+i*.36,.985,.865,.37,.24,.11,i%2?cream:hue,false,0,0,'oval',{skin:'bunting',k:.01,...felt})
  b(0,1.045,.865,3.3,.09,.12,hue,false,0,0,'box',{skin:'bunting',k:.01,...felt})
}

// A New York taxi that has eaten well. The nose is at -X.
function taxi(rig) {
  const {b,span}=rig, yellow='#ffb02f', enamel={skin:'car',k:.09,rough:.28,detail:'gloss'}
  const glass={skin:'car',paint:true,detail:'gloss',rough:.1}, chrome={skin:null,...metal}
  b(0,.62,0,3.36,.56,1.5,yellow,false,0,0,'soft',enamel)
  b(-1.12,.74,0,1.24,.5,1.38,yellow,false,.03,0,'soft',enamel)
  b(1.3,.77,0,.92,.46,1.4,yellow,false,-.05,0,'soft',enamel)
  b(.12,1.1,0,2.02,.84,1.42,yellow,false,0,0,'soft',{...enamel,k:.07})
  b(.14,1.32,0,1.68,.46,1.32,yellow,false,0,0,'oval',{...enamel,k:.07})
  for(const i of sides) for(const j of sides) {
    const x=i*1.16
    b(x,.52,j*.66,1,.74,.44,yellow,false,0,0,'oval',enamel)
    b(x,.29,j*.86,.5,.76,.76,coal,false,0,up,'tube',{skin:'car',cut:true,k:.03})
    b(x,.3,j*.76,.24,.6,.6,'#3a3350',false,0,up,'tube',{skin:null,rough:.85})
    b(x,.3,j*.8,.2,.45,.45,cream,false,0,up,'tube',{skin:null,rough:.6})
    b(x,.3,j*.815,.2,.35,.35,'#9cbac8',false,0,up,'tube',chrome)
    b(x,.3,j*.905,.04,.13,.13,brass,false,0,up,'tube',chrome)
  }
  // Glass, wrapped around the corners with a thick pillar between.
  for(const j of sides) {
    b(-.28,1.2,j*.72,.72,.34,.5,'#2d4258',false,0,0,'soft',glass)
    b(.56,1.2,j*.72,.68,.34,.5,'#2d4258',false,0,0,'soft',glass)
    b(-.42,1.27,j*.74,.09,.42,.5,'#5d86a0',false,-.5,0,'box',glass)
    b(.44,1.27,j*.74,.09,.42,.5,'#5d86a0',false,-.5,0,'box',glass)
    b(.02,.745,j*.755,1.56,.18,.03,cream,false,0,0,'box',{skin:null,rough:.4})
    for(let i=0;i<16;i++)b(-.71+i*.0975,.745+(i%2?.042:-.042),j*.765,.0975,.084,.03,'#2f2a3c',false,0,0,'box',{skin:null,rough:.4})
    for(const x of [.02,.84])b(x,.94,j*.735,.17,.04,.06,'#9cbac8',false,0,0,'box',chrome)
    b(-.76,1.04,j*.82,.14,.17,.24,yellow,false,0,0,'soft',{...enamel,k:.03})
  }
  for(const i of sides)b(.12+i*.98,1.21,0,.5,.36,1.08,'#2d4258',false,0,0,'soft',glass)
  // Round lamps, a little grille and a bumper that looks surprised.
  for(const j of sides) {
    b(-1.6,.72,j*.5,.24,.34,.34,'#9cbac8',false,0,0,'oval',{skin:'lamps',k:.01,...metal})
    b(-1.68,.72,j*.5,.15,.26,.26,'#fff0b8',true,0,0,'oval',{skin:'lamps',k:.01})
    b(1.69,.72,j*.55,.12,.25,.21,'#ff514d',true,0,0,'soft',{skin:'lamps',k:.01})
  }
  b(-1.7,.52,0,.1,.17,.42,'#3a3350',false,0,0,'soft',{skin:'lamps',k:.01})
  for(const j of [-1,0,1])b(-1.745,.52,j*.1,.04,.14,.03,'#9cbac8',false,0,0,'box',chrome)
  const bar=(points)=>points.slice(1).forEach((q,i)=>span(points[i],q,.13,.09,'#b7cce0','tube',chrome))
  bar([-1,-.6,-.2,.2,.6,1].map(t=>[-1.69-.07*(1-t*t),.3+.08*t*t,.78*t]))
  bar([-1,-.4,.4,1].map(t=>[1.68+.07*(1-t*t),.36,.78*t]))
  b(1.76,.53,0,.03,.14,.34,cream,false,0,0,'box',{skin:null})
  // Roof light. The lettering is a sign in the city data.
  b(.1,1.69,0,.86,.27,.56,'#ffe29c',true,0,0,'box',{skin:null})
  b(.1,1.545,0,.96,.05,.66,brass,false,0,0,'box',chrome)
  for(const [x,y,z,w,h,d] of [[.02,1.83,-.03,.7,.14,.44],[.26,1.84,.05,.5,.12,.4],[.86,1.44,-.1,.62,.28,.9],[.8,1.44,.24,.5,.25,.6],[-.55,1.46,.06,.5,.24,.86],
    [-1.18,.94,-.1,.86,.3,.86],[-1.0,.95,.2,.6,.27,.7],[1.42,.96,.05,.62,.26,.96]])
    b(x,y,z,w,h,d,snow,false,0,0,'oval',{...cold,k:.07})
}

function hydrant(rig) {
  const {b,post,drum,span,rope}=rig, red='#d8374f', deep='#a8243f', coat={k:.03,rough:.42}
  post(0,0,0,.09,.2,deep,{skin:'pot',...coat})
  drum('pot2',0,.08,0,.42,.15,.125,red,coat)
  post(0,.47,0,.06,.185,deep,{skin:'pot',...coat})
  b(0,.54,0,.31,.28,.31,red,false,0,0,'oval',{skin:'pot',...coat})
  b(0,.69,0,.09,.07,.09,brass,false,0,0,'soft',{skin:null,...metal})
  for(const i of sides) {
    span([0,.36,0],[i*.2,.36,0],.13,.13,red,'tube',{skin:'pot',...coat})
    span([i*.18,.36,0],[i*.245,.36,0],.16,.16,brass,'tube',{skin:null,...metal})
    b(i*.255,.36,0,.05,.07,.07,brass,false,0,0,'soft',{skin:null,...metal})
    rope([[i*.23,.28,.02],[i*.2,.2,.09],[i*.12,.19,.13],[i*.05,.24,.15]],.014,edge,{skin:null,...metal})
  }
  b(0,.31,.14,.19,.19,.14,red,false,0,up,'tube',{skin:'pot',...coat})
  b(0,.31,.215,.07,.21,.21,brass,false,0,up,'tube',{skin:null,...metal})
  b(0,.31,.255,.07,.07,.04,brass,false,.785,0,'box',{skin:null,...metal})
  // A beret of snow, and a sticker from an admirer of bones.
  b(.02,.7,-.01,.35,.13,.34,snow,false,.14,0,'oval',{...cold,k:.05})
  b(-.02,.745,0,.24,.13,.23,snow,false,.14,0,'oval',{...cold,k:.05})
  b(.09,.18,.12,.08,.03,.05,cream,false,.3,.6,'oval',{skin:'pot2',paint:true})
  for(const i of sides)for(const j of sides)b(.09+i*.035,.18+i*.01+j*.013,.12-i*.025,.034,.034,.05,cream,false,0,.6,'oval',{skin:'pot2',paint:true})
}

function trash(rig) {
  const {b,span,rope,drum}=rig, green='#2f6b57', lit='#4a917a'
  drum('bin',0,.05,0,.74,.21,.27,coal,{rough:.9})
  const hoop=(y,r,t,color,dent=0)=>rope(Array.from({length:17},(_,i)=>{
    const a=i*turn/16, s=r*(1-dent*Math.max(0,Math.cos(a-.9))**6)
    return [s*Math.cos(a),y-dent*.2*Math.max(0,Math.cos(a-.9))**6,s*Math.sin(a)]
  }),t,color,{skin:'hoop',k:.01,rough:.45})
  hoop(.05,.235,.024,green)
  hoop(.44,.28,.018,green)
  hoop(.85,.325,.032,lit,.2)
  for(let i=0;i<16;i++) {
    const a=(i+.5)*turn/16
    span([.235*Math.cos(a),.04,.235*Math.sin(a)],[.322*Math.cos(a),.85,.322*Math.sin(a)],.026,.026,i%2?green:lit,'tube',{skin:null,rough:.5})
  }
  // Tonight's selection: news, coffee and most of a pretzel.
  b(-.08,.86,-.06,.4,.12,.34,'#d6deee',false,.2,.4,'soft',{skin:'litter',k:.02})
  b(.1,.85,-.1,.3,.12,.3,'#8a5a4a',false,-.3,0,'soft',{skin:'litter',k:.02})
  span([.12,.82,.09],[.19,1.06,.13],.12,.12,cream,'tube',{skin:'cup',k:.01,...paper})
  span([.145,.91,.103],[.17,.985,.118],.128,.128,'#c73359','tube',{skin:null,...paper})
  b(.193,1.065,.132,.14,.035,.14,iron,false,-.28,0,'oval',{skin:null})
  rope([[-.2,.9,.12],[-.24,.98,.1],[-.17,1.03,.1],[-.1,.96,.12],[-.03,1.02,.1],[.03,.96,.1],[-.02,.89,.12],[-.11,.93,.15],[-.2,.9,.12]],.028,'#b8683a',{skin:'pretzel',k:.01,rough:.5})
  for(const [x,y] of [[-.225,.95],[-.15,1.01],[-.05,1],[.015,.94]])b(x,y+.012,.135,.02,.016,.014,cream,false,0,0,'box',{skin:null})
  for(const [a,w] of [[2.6,.26],[4.3,.3],[5.6,.2]])b(.29*Math.cos(a),.895,.29*Math.sin(a),w,.08,.13,snow,false,0,-a+up,'oval',{...cold,k:.03})
  // Somebody lives here.
  for(const i of sides)b(.02+i*.035,.2,.226,.03,.036,.014,'#fff2a6',true,0,0,'oval',{skin:null})
}

// Fat city pigeons. Strutting, pecking, and refusing to move.
function pigeon(rig,pose) {
  const {b,span}=rig, grey='#8fa3bd', pale='#a9b9cf', dark='#5a6685'
  const plume={k:.03,fuzz:.6,rough:.85}, crisp={skin:null}, sheen={skin:'body',paint:true,feather:.012}
  const loaf=pose==='loaf', peck=pose==='peck', strut=pose==='strut'
  const lift=loaf?-.052:0, puff=loaf?1.1:1, y=.148+lift
  // One egg with a proud chest, narrowing to a square tail.
  b(0,y,-.02,.168*puff,.15,.235,grey,false,0,0,'oval',plume)
  b(0,y+(peck?-.012:.012),.05,.152*puff,.148,.14,pale,false,0,0,'oval',plume)
  span([0,y+.004,-.08],[0,y-.022+.3*lift,-.255],.034,.092,grey,'soft',{...plume,k:.03})
  b(0,y-.022+.3*lift,-.255,.16,.09,.062,dark,false,0,0,'soft',{...sheen,feather:.01})
  const head=peck?[0,.092,.198]:[0,y+(loaf?.115:.142),strut?.112:.092]
  const nape=peck?[0,y+.012,.07]:[0,y+.03,.045]
  span(nape,head,.092,.092,pale,'tube',{...plume,k:.04})
  b(...head,.088,.084,.094,'#7187a8',false,0,0,'oval',{...plume,k:.016})
  // Oil-on-water collar, teal below and violet above, painted into the down.
  const at=f=>nape.map((v,i)=>v+(head[i]-v)*f), slope=Math.atan2(head[1]-nape[1],head[2]-nape[2])
  for(const [f,w,c] of [[.36,.055,'#4fae9b'],[.66,.034,'#9a68c4']]) {
    const [,h,z]=at(f)
    span([0,h-w/2*Math.sin(slope),z-w/2*Math.cos(slope)],[0,h+w/2*Math.sin(slope),z+w/2*Math.cos(slope)],.2,.2,c,'tube',sheen)
  }
  const [,hy,hz]=head, dip=peck?-.034:-.008, reach=peck?.03:.052
  span([0,hy-.006,hz+.034],[0,hy+dip-.012,hz+.034+reach],.024,.026,'#d9a08c','cone',crisp)
  b(0,hy+(peck?-.006:.006),hz+.046,.026,.017,.02,cream,false,0,0,'oval',crisp)
  for(const i of sides) {
    b(i*.039,hy+.012,hz+.017,.012,.029,.029,'#ff8a3c',false,0,0,'oval',{...crisp,detail:'gloss'})
    b(i*.0435,hy+.012,hz+.019,.008,.016,.016,coal,false,0,0,'oval',{...crisp,detail:'gloss'})
    // Folded wing, lying along the flank, with two dark bars and a dark tip.
    b(i*.074*puff,y+.014,-.045,.038,.1,.225,pale,false,i*.24,i*.16,'oval',{...plume,k:.014})
    span([i*.066*puff,y+.012,-.08],[i*.03,y+.006,-.236],.062,.026,pale,'lock',{...plume,k:.02})
    for(const z of [-.062,-.1])b(i*.095*puff,y+.005,z,.07,.092,.017,dark,false,0,i*.12,'soft',{...sheen,feather:.004})
    b(i*.05,y+.004,-.225,.07,.07,.07,dark,false,0,0,'oval',{...sheen,feather:.01})
    if(loaf)continue
    const step=strut?i*.035:0
    span([i*.036,.09,0],[i*.037,.014,.012+step],.019,.019,'#ff7d5c','tube',crisp)
    for(const a of [-.55,0,.55])span([i*.037,.011,.006+step],[i*.037+.05*Math.sin(a),.007,.006+step+.052*Math.cos(a)],.014,.017,'#ff7d5c','cone',crisp)
    span([i*.037,.011,.014+step],[i*.037,.007,-.018+step],.012,.013,'#ff7d5c','cone',crisp)
  }
  // One of them has had a very good morning.
  if(strut) {
    const n=12, [by,bz]=[hy-.05,hz+.088]
    for(let i=0;i<n;i++) {
      const a=i*turn/n
      b(.04*Math.cos(a),by+.04*Math.sin(a),bz,.036,.034,.034,'#c9803f',false,a+up,0,'oval',{skin:'bagel',k:.014,rough:.5})
    }
  }
}

function drift(rig,lumps) {
  for(const [x,z,w,h,d] of lumps)rig.b(x,-h*.12,z,w,h*1.24,d,snow,false,0,0,'oval',{...cold,k:.12})
  for(const [x,z,w,h,d] of lumps.slice(0,2))rig.b(x+.12*w,h*.55,z+.42*d,w*.5,h*.4,d*.4,snow,false,0,0,'oval',{...cold,cut:true,k:.12})
  rig.b(0,-.64,0,6,1.2,4,snow,false,0,0,'box',{...cold,cut:true,k:.005})
}

function mailbox(rig) {
  const {b,span}=rig, blue='#42609b', light='#5f80bd', coat={skin:'box',k:.03,rough:.4}
  for(const i of sides) for(const j of sides)b(i*.2,.1,j*.17,.07,.22,.07,iron,false,0,0,'box',{skin:null,rough:.5})
  b(0,.56,0,.54,.76,.48,blue,false,0,0,'box',coat)
  b(0,.94,0,.54,.5,.48,blue,false,0,0,'tube',coat)
  b(0,.2,0,.58,.06,.52,'#34406e',false,0,0,'box',{skin:null,rough:.5})
  // Pull-down door, with room for a letter to the North Pole.
  b(0,.99,.215,.42,.2,.07,light,false,0,0,'soft',{skin:'door',k:.02,rough:.4})
  span([-.12,1.02,.265],[.12,1.02,.265],.035,.035,brass,'tube',{skin:null,...metal})
  b(.05,1.115,.2,.2,.1,.012,cream,false,-.12,0,'box',{skin:null,...paper})
  b(.05,1.12,.208,.045,.045,.01,cherry,false,0,0,'oval',{skin:null})
  b(0,.62,.243,.34,.22,.012,cream,false,0,0,'box',{skin:null,...paper})
  for(const i of sides)b(i*.035,.64,.252,.085,.075,.014,cherry,false,i*.7,0,'oval',{skin:null})
  b(0,.605,.252,.085,.085,.014,cherry,false,.785,0,'box',{skin:null})
  for(const [x,z,w,h,d] of [[-.08,0,.46,.13,.42],[.14,.02,.32,.17,.4]])b(x,1.2,z,w,h,d,snow,false,.03,0,'soft',{...cold,k:.05})
}

const list=()=>[
  prop('tree-festive',9000,festiveTree),
  prop('tree',3400,r=>streetTree(r,['#114d48','#206551','#347d63'],1,true)),
  prop('tree-blue',3200,r=>streetTree(r,['#194959','#276060','#40806c'],-1)),
  prop('tree-moss',3200,r=>streetTree(r,['#105849','#1e6c50','#4a9266'],.4)),
  prop('bench',3000,bench),
  prop('lamp',1900,r=>lamp(r)),
  prop('lamp-wreath',3900,r=>lamp(r,true)),
  prop('wreath',2200,r=>wreathOn(r,0,0,0,1)),
  prop('gift-cherry',2000,r=>gift(r,cherry,'#e8606a',lemon,'#ecab4c','stripe')),
  prop('gift-mint',2000,r=>gift(r,'#48bda6','#7fd9c4',snow,'#c9d5ea','band')),
  prop('gift-gold',1800,r=>gift(r,'#ecab4c','#c9832f',cherry,'#9d2133')),
  prop('gift-blue',2000,r=>hatbox(r,'#42609b','#7f9fd6',lemon,'#ecab4c')),
  prop('gift-teal',2000,r=>hatbox(r,'#269690','#1b6c60',snow,'#c9d5ea')),
  prop('gift-bone',2000,r=>parcel(r,cream,'#e8606a','#1e8485','#1b574c')),
  prop('snowman',3800,r=>snowman(r,'#3d3a5c',raspberry)),
  prop('snowman-berry',3800,r=>snowman(r,'#b93b45','#ffc251')),
  prop('snowman-pine',3800,r=>snowman(r,'#1b574c','#ffc251')),
  prop('snowman-plum',3800,r=>snowman(r,'#974284','#5fd9b8')),
  prop('kiosk',4000,kiosk),
  ...Object.entries(awnings).map(([name,hue])=>prop('awning-'+name,2600,r=>awning(r,hue))),
  prop('taxi',4000,taxi),
  prop('hydrant',1900,hydrant),
  prop('trash',2200,trash),
  prop('pigeon-strut',2400,r=>pigeon(r,'strut')),
  prop('pigeon-peck',2000,r=>pigeon(r,'peck')),
  prop('pigeon-loaf',1800,r=>pigeon(r,'loaf')),
  prop('drift',500,r=>drift(r,[[0,0,1.7,.62,.95],[-.6,.12,1,.4,.7],[.62,-.05,.9,.46,.62]])),
  prop('drift-long',600,r=>drift(r,[[-.5,0,1.7,.4,.72],[.62,.04,1.6,.5,.8],[1.35,-.06,.9,.26,.5],[-1.3,.05,.9,.28,.54]])),
  prop('mailbox',1500,mailbox),
  tableTwo(),
  ...placedProps(),
  ...placedShore(),
  ...scenes(),
]

let shelf
export const propRigs=()=>shelf??=list()

// The world as loose shapes, for the offline renders. Collision hulls stay out.
export const scenery=world=>[...world.boxes.filter(p=>!p.hidden),...world.props.flatMap(placed)]

// The parts of one placement in world space, for clearance checks.
export function placed({mesh,x,y=0,z,ry=0,scale:k=1}) {
  const rig=propRigs().find(r=>r.id===mesh), c=Math.cos(ry), s=Math.sin(ry)
  if(!rig)throw Error('No prop named '+mesh)
  return rig.joints[0].parts.filter(p=>!p.cut&&!p.paint).map(p=>({...p,...sliced.get(p)})).map(p=>({...p,mesh,
    x:x+k*(p.x*c+p.z*s),y:y+k*p.y,z:z+k*(p.z*c-p.x*s),w:k*p.w,h:k*p.h,d:k*p.d,ry:p.ry+ry}))
}
// The upright box around a tilted part, following its real outline. A bough's
// own box is mostly air, and would claim the pavement next to the tree.
export function bounds(p) {
  const [c,s,u,v]=[Math.cos(p.rz||0),Math.sin(p.rz||0),Math.cos(p.ry||0),Math.sin(p.ry||0)]
  const a=p.w/2, b=p.h/2, d=p.d/2, lock=p.shape==='lock', round=/^(tube|cone|lock)$/.test(p.shape)
  const spans=[[u*c,-u*s,v],[s,c,0],[-v*c,v*s,u]].map(([i,j,k])=>{
    if(!round) {
      const all=[i*a,j*b,k*d], half=p.shape==='oval'?Math.hypot(...all):all.reduce((n,e)=>n+Math.abs(e),0)
      return [-half,half]
    }
    // Slide a disc along the part. Locks swell, taper to a point and arch.
    let lo=1/0, hi=-1/0
    for(let n=0;n<=24;n++) {
      const t=n/24, r=lock?Math.sqrt(6.75*t)*(1-t):p.shape==='cone'?1-t:1
      const mid=i*a*(2*t-1)+(lock?1.36*t*(1-t)*j*b:0), reach=r*Math.hypot(j*b,k*d)
      lo=Math.min(lo,mid-reach); hi=Math.max(hi,mid+reach)
    }
    return [lo,hi]
  })
  const [x,y,z]=[p.x,p.y,p.z].map((q,n)=>q+(spans[n][0]+spans[n][1])/2), [w,h,l]=spans.map(([lo,hi])=>hi-lo)
  return {...p,x,y,z,w,h,d:l,ry:0,rz:0}
}
