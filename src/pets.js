import {figure} from './figure.js'
import {rods,surface} from './surface.js'
import {sweep} from './sweep.js'
export {mammal} from './cats.js'

const ink='#2a2138', milk='#fff6de', coral='#ff7545', gold='#ffb548', butter='#ffd586'
const amber='#e08a2c', rust='#d9512f', lip='#6b2436', maw='#7a2b3f', raspberry='#e2255a'

// The tail starts at the boardwalk. A second coil rests on the first, then
// two tangent cubic bends take the neck up into the moving head socket.
// Bands follow the distance along the centreline, so they keep one width on
// both coils. FSerpent::Build in SnazPets.cpp repeats this path, its radii
// and its colours for the body that follows Snazzica. Change both together.
function coil(b) {
  const line=[]
  const smooth=t=>t<=0?0:t>=1?1:t*t*(3-2*t)
  for(let k=0;k<=460;k++) {
    const turn=k*1.65/460, a=turn*2*Math.PI-1.31
    const r=.835-.306*smooth(turn/.235)-.09*smooth((turn-.7)/.49)
    const radius=.001+.103*smooth(turn/.209)
    const y=radius+.181*smooth((turn-.646)/.471)+.119*smooth((turn-1.414)/.36)
    line.push([Math.sin(a)*r-.043,y,Math.cos(a)*r+.016,radius])
  }
  // The neck slims towards the ruff, like a swan's.
  function bend(p1,p2,end){
    const start=line.at(-1)
    for(let k=1;k<=37;k++){
      const t=k/37, s=1-t
      line.push(end.map((v,j)=>s*s*s*start[j]+3*s*t*(s*p1[j]+t*p2[j])+t*t*t*v))
    }
  }
  bend([-.05,.4,-.46,.102],[-.138,.555,-.358,.096],[-.094,.665,-.216,.086])
  bend([-.05,.775,-.074,.076],[.173,.762,-.072,.07],[.18,.918,.021,.074])

  // Resample: long steps inside a band, close rings where two colours meet,
  // so every edge is a clean brush line. Four of them keep the bends smooth.
  const edges=[0,.31,.45,.545,.673], shade=[coral,ink,butter,ink], step=.0185
  const along=[0]
  for(let i=1;i<line.length;i++)along.push(along[i-1]+Math.hypot(...[0,1,2].map(k=>line[i][k]-line[i-1][k])))
  const total=along.at(-1), stops=[0]
  for(let lap=-1;lap*.673<total;lap++) for(let i=0;i<4;i++) {
    const d=lap*.673+edges[i]-.144
    if(d>.012&&d<total-.012)stops.push(d-.0105,d-.0035,d+.0035,d+.0105)
  }
  stops.push(total)
  const path=[]
  let at=0
  const ring=d=>{
    while(at<line.length-2&&along[at+1]<d)at++
    const t=(d-along[at])/(along[at+1]-along[at])
    const phase=((d+.144)%.673), band=edges.findIndex((e,i)=>phase>=e&&phase<edges[i+1])
    path.push([...line[at].map((v,k)=>v+(line[at+1][k]-v)*t),shade[band]])
  }
  for(let i=0;i<stops.length-1;i++) {
    const n=Math.max(1,Math.ceil((stops[i+1]-stops[i])/step))
    for(let k=0;k<n;k++)ring(stops[i]+(stops[i+1]-stops[i])*k/n)
  }
  ring(total)
  sweep(b,path)
}

export function snake() {
  const {b,bone,style,actor}=figure('spook','golf',-51.82,61.92,0,-.46,8)
  const X=.18, sides=[-1,1], rod=rods(b)

  // His golf ball, kept warm in the middle of the coil like an egg.
  style({skin:'body',rough:.3,detail:'gloss'})
  b(-.02,.056,-.15,.112,.112,.112,'#fffaf0')
  style(null)

  bone('coil')
  coil(b)

  bone('head',X,.872,0)
  const head=actor.joints.at(-1).parts
  style({skin:'body',rough:.38,k:.03})
  // A neck, a broad cranium, two smug jowls and a blunt, squared snout.
  rod([X,.8,-.045],[X,.955,.035],.15,.15,ink)
  b(X,1.03,.025,.36,.262,.33,coral)
  for(const s of sides) b(X+s*.105,.968,.09,.196,.14,.226,butter)
  b(X,.976,.18,.236,.112,.28,ink,false,0,0,'oval',{k:.04})
  b(X,.972,.205,.18,.08,.21,ink,false,0,0,'soft',{k:.03})
  for(const s of sides) b(X+s*.046,1.003,.278,.05,.034,.05,ink,false,0,0,'oval',{k:.03})
  const probe=surface(head)
  // A point on the face at a compass angle around the middle of the head.
  const face=(angle,y,z=.1)=>probe([X,y,z],[Math.sin(angle),0,Math.cos(angle)])

  // Paint: an inky mask leaves the coral crown as a widow's peak, and the
  // lips are butter from one smile corner to the other.
  for(const s of sides) {
    b(X+s*.128,1.062,.19,.176,.31,.34,ink,false,-s*.72,s*.2,'oval',{paint:true})
    b(X+s*.18,1.02,.05,.14,.085,.26,ink,false,s*.1,0,'oval',{paint:true})
  }
  rod([X,1.13,.12],[X,.998,.305],.105,.16,coral,'lock',{paint:true})
  b(X,.952,.25,.5,.07,.32,butter,false,0,0,'oval',{paint:true})
  b(X,.895,.14,.34,.06,.42,milk,false,0,0,'oval',{paint:true,feather:.014})
  b(X,.982,-.1,.56,.125,.32,ink,false,0,0,'oval',{paint:true})
  for(const s of sides) b(X+s*.17,.962,.17,.07,.05,.07,'#ff9a6a',false,0,0,'oval',{paint:true,feather:.02})

  // One mouth line follows the snout all the way round and curls up smugly.
  const smile=[]
  for(let i=-13;i<=13;i++) {
    const u=i/13, y=.9455+.003*Math.cos(u*9)+.036*Math.max(0,(Math.abs(u)-.55)/.45)**1.5
    smile.push(face(u*1.12,y,.12).p)
  }
  for(let i=1;i<smile.length;i++) {
    // In front the gap above his chin draws the line.
    if(Math.abs(i-14+.5)>6) rod(smile[i-1],smile[i],.014,.026,lip,'tube',{cut:true,k:.003},.004)
    rod(smile[i-1],smile[i],.011,.04,lip,'tube',{paint:true},.004)
  }
  // Below that line the snout is open for the jaw, up to a dark red palate.
  b(X,.8945,.25,.25,.1,.28,maw,false,0,0,'box',{cut:true,k:.006})
  for(const s of sides) {
    // Dimples at the corners and slit nostrils.
    const d=face(s*1.16,.986,.12)
    b(d.p[0],d.p[1],d.p[2],.02,.024,.02,lip,false,0,0,'oval',{cut:true,k:.008})
    const n=probe([X+s*.046,1.006,.2],[0,.1,1])
    b(...n.p,.026,.015,.026,'#17111f',false,s*.45,0,'oval',{cut:true,k:.005})
    // Two very small fangs. They stand inside the chin until he opens up.
    rod([X+s*.058,.957,.256],[X+s*.057,.926,.257],.017,.015,'#fffaf0','lock',{skin:null,rough:.2,detail:'gloss',k:undefined})
  }

  const eye=s=>[X+s*.119,1.069,.166,s*.44,.162,.176]
  // Gold eyes under heavy lids. His own left lid is a little higher, which
  // is as close as he comes to being impressed.
  for(const s of sides) {
    const [x,y,z,yaw,w,h]=eye(s)
    const c=Math.cos(yaw), a=Math.sin(yaw)
    const lens=(u,v,t,W,H,D,color,lit=false)=>
      b(x+(u*c+t*a)*w,y+v*h,z+(t*c-u*a)*w,W*w,H*h,D*w,color,lit,0,yaw,'oval',{skin:undefined,k:undefined,rough:.08,detail:'gloss'})
    // A roomy socket, so no cheek ever peeps through the glass.
    b(x+a*.012,y-.004,z+c*.012,w*1.05,h*1.05,w*.72,ink,false,0,yaw,'oval',{cut:true,k:.004})
    lens(0,0,0,1,1,.6,'#1b1426')
    lens(0,-.02,.07,.9,.89,.52,amber)
    lens(0,-.11,.117,.8,.68,.45,gold)
    lens(0,-.22,.165,.56,.36,.36,'#ffe79a')
    lens(-s*.05,.02,.222,.46,.64,.31,'#160f20')
    lens(-s*.05-.09,.03,.37,.19,.16,.06,'#fff8e6',true)
    lens(-s*.05+.09,-.19,.365,.09,.08,.046,'#f9faff',true)
    // The lid is a slightly larger ball with everything under the lash line
    // cut away, so it has a real edge that shades the eye.
    const hood='hood'+s, drop=s>0?.17:.1, slant=-s*.12
    b(x,y,z,w*1.17,h*1.14,w*.86,rust,false,0,yaw,'oval',{skin:hood,k:.004})
    b(x,y+drop*h-.1,z+.02,.3,.2,.3,ink,false,slant,yaw,'box',{skin:hood,cut:true,k:.004})
    // The lower lid pushes up at the outside: he is trying not to smile.
    const under='under'+s
    b(x,y,z,w*1.13,h*1.12,w*.8,ink,false,0,yaw,'oval',{skin:under,k:.004})
    b(x,y-.31*h+.11,z+.02,.3,.22,.3,ink,false,s*.16,yaw,'box',{skin:under,cut:true,k:.004})
    // Butter brow ridges ride on the lids, his own left one arched.
    const top=surface(head,hood)
    let last
    for(let i=0;i<=7;i++) {
      const u=(i/7*2-.9)*s, q=yaw+u*.95
      const p=top([x,y+.01,z],[Math.sin(q),.92+(s>0?.34:.14)*Math.sin(i*.45),Math.cos(q)]).p
      const fat=.031*Math.sin(Math.PI*(i+.7)/8.4)**.8
      if(last)rod(last,p,fat,fat,butter,'oval',{skin:hood,k:.008},.026)
      last=p
    }
  }

  // Scales, only where a close-up will find them.
  for(let row=0;row<5;row++) for(let i=-2;i<=2;i++) {
    const p=probe([X,1.02,0],[(i+(row%2)*.5)*.3,1,.62-.33*row])
    if(p.p[2]<.13)b(...p.p,.034,.03,.034,'#ffa071',false,0,0,'oval',{paint:true,feather:.012})
  }

  // The ruff: one ivory ribbon folded into deep pleats around the throat.
  style({skin:'ruff',k:.01,rough:.85,fuzz:.35,detail:'none'})
  const axis=[0,.93,.367], down=[0,-.367,.93], center=[X,.852,-.012]
  const hem=[]
  for(let i=0;i<72;i++) {
    const t=i*Math.PI/36, wave=.021*Math.sin(9*t)
    const at=r=>center.map((v,k)=>v+r*((k?0:Math.cos(t))+down[k]*Math.sin(t))+axis[k]*wave*(r-.05)/.1)
    rod(at(.06),at(.186),.022,.022,milk)
    hem.push(at(.186))
  }
  hem.forEach((p,i)=>rod(p,hem[(i+1)%hem.length],.026,.026,'#fffaf0','oval',undefined,.022))

  // A tilted crown. Turn it over and it is a boardwalk bottle cap: crimped
  // gold teeth around a raspberry liner, held on with elastic.
  const tilt=-.24, up=[-Math.sin(tilt),Math.cos(tilt),0], out=[Math.cos(tilt),Math.sin(tilt),0]
  const seat=[X+.032,1.142,.005]
  const on=(r,t,h)=>seat.map((v,k)=>v+r*(out[k]*Math.cos(t)+(k===2?Math.sin(t):0))+up[k]*h)
  style({skin:'crown',k:.005,rough:.25,detail:'metal',fuzz:0})
  rod(on(0,0,-.02),on(0,0,.034),.158,.158,gold)
  for(let i=0;i<12;i++) {
    const t=(i+.5)*Math.PI/6
    rod(on(.072,t,-.02),on(.1,t,i%2?.102:.076),.048,.048,gold,'cone')
    if(i%2) b(...on(.096,t,.086),.028,.028,.028,milk,false,0,0,'oval',{skin:null,detail:'gloss',rough:.15})
  }
  b(...on(0,0,.03),.14,.075,.14,raspberry,false,tilt,0,'oval',{detail:'none',rough:.9,fuzz:.6})
  style({skin:null,k:undefined,rough:.7,detail:'none',fuzz:0})
  for(const s of sides) {
    let last
    for(let i=0;i<=9;i++) {
      const t=.55+i*.235, p=probe([X,1.0,.03],[s*Math.sin(t),Math.cos(t),.1*i/9]).p
      if(last)rod(last,p,.008,.008,milk,'tube',undefined,.003)
      last=p
    }
  }

  // Closed lids for a blink or a regal nod, with a lash line that smiles.
  bone('lids',X,.872,0,{parent:'head'})
  for(const s of sides) {
    const [x,y,z,yaw,w,h]=eye(s)
    const skin='lid'+s
    style({skin,k:.004,rough:.38,detail:'none',fuzz:0})
    b(x,y,z,w*1.19,h*1.16,w*.88,rust,false,0,yaw)
    const lid=surface(actor.joints.at(-1).parts,skin)
    let last
    for(let i=-6;i<=6;i++) {
      const u=i/6, p=lid([x,y-.03+.034*u*u,z],[Math.sin(yaw+u*1.05),0,Math.cos(yaw+u*1.05)]).p
      if(last)rod(last,p,.014,.014,'#3a1a2c','tube',{k:.002},.004)
      last=p
    }
  }

  // The chin hangs from the corners of the mouth. Its rim tucks 6 mm up
  // behind the upper lip, so nothing shows while it is shut.
  bone('jaw',X,.952,.09,{parent:'head'})
  style({skin:'body',k:.012,rough:.38,detail:'none',fuzz:0})
  b(X,.932,.14,.25,.1,.335,butter)
  b(X,1.001,.15,.4,.1,.5,maw,false,0,0,'box',{cut:true,k:.004})
  b(X,.962,.14,.206,.03,.27,maw,false,0,0,'oval',{paint:true})
  b(X,.895,.14,.34,.06,.42,milk,false,0,0,'oval',{paint:true,feather:.014})
  b(X,.948,.17,.09,.02,.18,'#c93a55',false,0,0,'oval',{k:.01})

  bone('tongue',X,.947,.36)
  style({skin:'body',k:.01,rough:.3,detail:'none'})
  // Rooted behind the lips, it dips, then flicks both tips up like a serif.
  const lick=[[X,.948,.29],[X,.944,.37],[X,.934,.44],[X,.932,.49]]
  lick.forEach((p,i)=>i&&rod(lick[i-1],p,.02,.044-.003*i,'#e84258','oval',undefined,.034))
  for(const s of sides) {
    rod([X+s*.008,.933,.48],[X+s*.042,.944,.53],.022,.026,'#e84258','oval',undefined,.016)
    rod([X+s*.037,.942,.52],[X+s*.082,.982,.575],.024,.026,'#ff6693','lock')
  }
  return actor
}
