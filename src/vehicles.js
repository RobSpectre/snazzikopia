// The motor pool: street cars, the M14, its stop pole and the Sunday karts.
// Everything here is written in the frame of SnazStreetVehicles.h, which the
// driving code depends on: centimetres, `a` through the nose, `s` to the
// vehicle's own right and `u` up from the road. The bake keeps that frame, so
// a mesh drops onto the same root, axles and seat as the native part lists.
import {figure} from './figure.js'
import {Field,prepare} from './sculpt/field.js'
import {plan} from './sculpt/plan.js'

const ink='#2a2540', tyre='#2d2b3d', chrome='#dbe8f2', brass='#ffbf62', snow='#f7f6ff'
const glass='#27507a', glint='#79b4d8', ivory='#fff5dc', ice='#e4fbff', warm='#ffe9ae', red='#ee2440', ember='#d8061f', amber='#ffa62b'
const dusk='#3b3654', pine='#1f6b57', fir='#2a7d62', icing='#ff8fb8'
const lacquer={detail:'gloss',rough:.24}, shiny={detail:'metal',rough:.2}, wet={detail:'gloss',rough:.1}
const rubber={detail:'none',rough:.86}, powder={detail:'none',rough:.95,fuzz:.35}
const sides=[-1,1]
const channels=c=>[1,3,5].map(i=>parseInt(c.slice(i,i+2),16))
const hex=c=>'#'+c.map(v=>Math.round(Math.max(0,Math.min(255,v))).toString(16).padStart(2,'0')).join('')
const blend=(a,b,t)=>{const [p,q]=[a,b].map(channels); return hex(p.map((v,i)=>v+(q[i]-v)*t))}
// Lower panels fall away into plum, as everything does near the night road.
const shade=c=>blend(c,'#35244f',.42)

// Front left, front right, rear left, rear right, as Axle() returns them.
const wheelbase=(front,rear,side,r)=>[[front,-side,r],[front,side,r],[-rear,-side,r],[-rear,side,r]]
export const axles={
  sedan:wheelbase(86,86,56,24), suv:wheelbase(97,97,63,29), hatch:wheelbase(70,70,53,22),
  limo:wheelbase(151,151,63,25), police:wheelbase(94,94,60,27), bus:wheelbase(166,166,84,33),
  prius:wheelbase(52,52,47,17), amg:wheelbase(57,57,47,18), combine:wheelbase(29,47,46,23),
}
// Length, width and height, as Size() returns them.
export const sizes={sedan:[282,152,126],suv:[306,166,145],hatch:[236,146,114],limo:[420,166,129],police:[298,160,144],
  bus:[540,208,230],prius:[190,136,77],amg:[190,136,72],combine:[190,136,113]}

function workshop(mesh,extra) {
  const rig=figure(mesh,'street',0,0), decals=[], turned=[]
  // Long axis forward. Pitch lifts the nose, yaw turns it to the right.
  const part=(shape,a,s,u,L,W,H,color,{pitch=0,yaw=0,glow=false,...look}={})=>
    rig.b(s/100,u/100,-a/100,L/100,H/100,W/100,color,glow,pitch,Math.PI/2-yaw,shape,look)
  // Long axis from left to right, for axles, bars and anything that rolls.
  const across=(shape,a,s,u,L,W,H,color,{roll=0,glow=false,...look}={})=>
    rig.b(s/100,u/100,-a/100,W/100,H/100,L/100,color,glow,roll,0,shape,look)
  // Between two points.
  const rod=(p,q,w,color,{shape='tube',h=w,glow=false,over=0,...look}={})=>{
    const [da,ds,du]=q.map((v,i)=>v-p[i]), l=Math.hypot(da,ds,du), m=p.map((v,i)=>(v+q[i])/200)
    rig.b(m[1],m[2],-m[0],(l+over)/100,h/100,w/100,color,glow,Math.asin(du/l),Math.atan2(da,ds),shape,look)
  }
  const chain=(points,w,color,look)=>points.slice(1).forEach((q,i)=>rod(points[i],q,w,color,{over:w*.18,...look}))
  // Lettering and checks: flat quads laid on a panel, the same at every
  // distance, so a sign never loses a stroke with the coarser meshes.
  const decal=(at,along,up,color,{glow=false,rough=.5}={})=>decals.push({at,along,up,color:channels(color),glow,rough})
  // Anything truly round is turned on a lathe: rows of [radius, distance along
  // the axis, colour of the band that follows, look]. A colour may be a list,
  // which then alternates round the circle.
  const turn=(at,axis,rows,around=24)=>turned.push({at,axis,rows,around})
  const actor=Object.assign(rig.actor,{mesh,vehicle:true,budget:5150,decals,turned},extra)
  return {...rig,actor,part,across,rod,chain,decal,turn}
}

// --- shared coachwork -------------------------------------------------

// A bumper that smiles: `lift` raises its corners, `wrap` pulls them back.
function smile(k,{a,u,half,lift,wrap,thick=9,color=chrome,look=shiny,steps=6,skin='chrome'}) {
  const points=Array.from({length:steps+1},(_,i)=>{const t=2*i/steps-1; return [a-Math.sign(a)*wrap*t*t*t*t,half*t,u+lift*t*t]})
  k.chain(points,thick*.8,color,{h:thick,skin,k:.012,...look})
  for(const p of [points[0],points.at(-1)])k.part('oval',...p,thick,thick*.85,thick*1.05,color,{skin,k:.012,...look})
}

function lamp(k,{a,s,u,d,color=warm,ring=chrome,lid,droop=.3,tilt=0,around=20}) {
  const f=Math.sign(a), r=d/2, metal=ring===chrome||ring===brass?shiny:lacquer, lit={...wet,glow:true}
  k.turn([a,s,u],[f,0,0],[[r+1,-9,ring,metal],[r+3.6,-3,ring,metal],[r+3,2.4,ring,metal],[r*.96,3.4,ring,metal],[r*.88,1,color,lit],[r*.5,4,color,lit],[0,5]],around)
  if(!lid)return
  // A heavy painted lid gives each car its own mood.
  const skin='eye lid'+s, look={skin,k:.006,...lacquer}
  k.part('oval',a-f*3,s,u+.6,20,d+10,d+10,lid,look)
  k.across('box',a,s,u-d*droop*.5-r-3+d*.32,44,d+30,d+12,lid,{cut:true,...look,roll:-Math.sign(s)*tilt})
}

// Seats for the lamps, front and rear, so no lens is ever half swallowed.
const sockets=(k,o,paint)=>{
  for(const [f,[s0,u,d,a]] of [[1,o.eyes],[-1,o.tails]]) for(const s of sides)
    k.part('tube',f*(a+16),s*s0,u,42,d+9,d+9,paint,{skin:'body',cut:true,k:.008,...lacquer})
}

function plate(k,a,u,text='#3f6fbd') {
  const f=Math.sign(a)
  k.part('box',a,0,u,2.6,30,14,brass,{skin:null,...lacquer})
  k.decal([a+f*1.6,0,u+3],[0,12,0],[0,0,1.5],text)
  k.decal([a+f*1.6,0,u-2.5],[0,9,0],[0,0,1.1],text)
}

// Drifted snow: a soft slab whose lip hangs over the edge in places.
function drift(k,a,u,L,W,H,{skin='snow',drips=[],lumps=[]}={}) {
  const look={skin,k:.05,...powder}
  k.part('soft',a,0,u,L,W,H,snow,look)
  for(const [x,y,l,w,h=H] of lumps)k.part('oval',a+x,y,u+H*.24,l,w,h,snow,look)
  for(const [x,y,l=18,h=14] of drips)k.part('oval',a+x*L/2,y*W/2,u-h*.3,Math.abs(x)>.9?9:l,Math.abs(x)>.9?l:9,h,snow,look)
}

// The bun every road car starts from. Two window openings pass right through
// the cabin, one each way, and leave four plump pillars round a glass bubble.
function coach(k,o) {
  const {R,ax,end,side,belt,top,low=15,paint,roof=paint,hood=8}=o, dark=shade(paint)
  const [back,front]=o.cabin, mid=(back+front)/2, long=front-back, body={skin:'body',k:.05,...lacquer}
  // Square-shouldered cars are two lumps a little apart, round ones a single bun.
  for(const a of o.boxy?[-o.boxy,o.boxy]:[0])k.part('soft',a,0,(low+belt)/2,2*end-4-2*Math.abs(a),2*side-14,belt-low,paint,body)
  k.part('oval',(end+front)/2-12,0,belt-7,end-front+26,2*side-26,2*hood+20,paint,body)
  k.part('oval',(back-end)/2+10,0,belt-7,end+back+26,2*side-28,2*hood+16,paint,body)
  for(const a of [ax,-ax]) for(const s of sides)
    k.part('oval',a,s*(side-20),R+11,2*R+(o.flare??38),43,2*R+(o.arch??22),paint,body)
  for(const s of sides)k.part('oval',end-34,s*o.eyes[0],o.eyes[1],50,o.eyes[2]+17,o.eyes[2]+17,paint,body)
  // Cabin
  const upper=long*(o.crown??.7), tall=top-belt, w=2*side-(o.tuck??32)
  const cabin=(inset,color,look)=>{
    k.part('soft',mid+(o.lean??0),0,top-tall*.56+inset*-.1,upper-inset*2,w-10-inset*2,tall*1.12-inset*2,color,look)
    k.part('soft',mid,0,belt+tall*.12,long-inset*2,w-inset*2,tall*.95-inset*2,color,look)
  }
  cabin(0,roof,{skin:'body',k:.07,...lacquer})
  cabin(3.2,glass,{skin:'glass',k:.07,...wet})
  const holes={skin:'body',cut:true,k:.012,...lacquer}, sill=belt+tall*.47, open=tall*(o.window??.66)
  const bays=o.bays||2, span=long*(o.reach??.74), bay=(span-(bays-1)*7)/bays
  for(let i=0;i<bays;i++)k.part('soft',mid+(o.lean??0)*.6+(i-(bays-1)/2)*(bay+7),0,sill,bay,3*side,open,roof,holes)
  k.part('soft',front+8,0,sill+1,70,w*.77,open*.94,roof,holes)
  k.part('soft',back-8,0,sill+1,70,w*.74,open*.9,roof,holes)
  // The street lights up the lower half of the glass.
  k.part('box',mid,0,belt+2,3*long,4*side,tall*.62,glint,{skin:'glass',paint:true,feather:.16})
  if(o.stripes)k.part('box',0,0,belt-46,4*end,4*side,100,paint,{skin:'body',paint:true,...lacquer})
  if(o.stripes)for(const s of sides)k.part('box',end,s*9,belt,2*(end-front)-6,9,60,ivory,{skin:'body',paint:true,...lacquer})
  // Wheel wells, a straight floor, and paint that darkens towards the road.
  for(const a of [ax,-ax]) for(const s of sides)k.across('tube',a,s*(side+2),R,2*R+11,a>0?64:52,2*R+11,ink,{skin:'body',cut:true,k:.014,...rubber})
  sockets(k,o,paint)
  k.part('box',0,0,low-20,4*end,4*side,40,ink,{skin:'body',cut:true,k:.02,...rubber})
  k.part('box',0,0,low-14,4*end,4*side,48,dark,{skin:'body',paint:true,feather:.13})
  for(const a of o.doors) for(const s of sides)
    k.part('box',a,s*(side-5),(belt+low)/2+5,2.2,30,belt-low-9,ink,{skin:'body',cut:true,k:.004,...rubber})
  // Mirrors and a rocker between the wheels.
  for(const s of sides) {
    k.part('oval',front-20,s*(side-3),belt+8,12,20,14,paint,{skin:'mirror'+s,k:.02,...lacquer})
    k.part('tube',front-19,s*(side-14),belt+3,5,5,5,paint,{skin:'mirror'+s,k:.03,...lacquer})
    k.part('soft',front-26,s*(side-3),belt+8,3,15,10,chrome,{skin:null,...shiny})
  }
  k.bone('under')
  k.part('soft',0,0,low+4,2*end-24,2*side-46,18,ink,{skin:'under',...rubber})
  k.bone('sides')
  for(const s of sides) {
    k.part('soft',0,s*(side-6),low+4,2*(ax-R-9),9,8,o.trim,{skin:'rocker'+s,...(o.trim===ink?rubber:shiny)})
    for(const a of o.handles)k.part('soft',a,s*(side-5.5),belt-13,13,5,4,o.trim===ink?chrome:o.trim,{skin:null,...shiny})
  }
}

const eyes=(k,[s0,u,d,a],look={})=>sides.forEach(s=>lamp(k,{a,s:s*s0,u,d,...look}))
const tails=(k,[s,u,d,a])=>eyes(k,[s,u,d,-a],{color:ember,around:16})

// --- the fleet --------------------------------------------------------

// Only the paints that FSnazStreetState::Populate() deals out are listed with
// each model below. tests/vehicles.test.js deals the same hand and checks.
const coats=['#e2324a','#3d92d8','#1f9685','#efe2cd','#8f4fbd','#ffbf1f']
const finish=(kind,base,list,colours=coats)=>list.map(n=>({mesh:`car/${kind}-${n}`,
  swap:[[colours[base],colours[n]],[shade(colours[base]),shade(colours[n])]]}))

function sedan(cab) {
  const n=cab?5:1, paint=coats[n], k=workshop('car/sedan-'+n,cab?{}:{coats:finish('sedan',1,[3])})
  const o={R:24,ax:86,end:134,side:73,belt:66,top:109,cabin:[-92,70],paint,trim:chrome,
    eyes:[47,52,30,131],tails:[50,51,19,130],doors:[42,-10],handles:[-1,-52]}
  coach(k,o)
  k.bone('face')
  eyes(k,o.eyes,cab?{}:{lid:paint,droop:.26,tilt:.12})
  k.part('soft',129,0,49,14,46,17,ink,{skin:'mouth',...rubber})
  for(const u of [45,53])k.part('soft',136,0,u,4,40,3.4,chrome,{skin:null,...shiny})
  smile(k,{a:135,u:23,half:62,lift:11,wrap:30,thick:11})
  for(const s of sides)k.part('oval',130,s*61,33,9,9,7,amber,{skin:null,glow:true,...wet})
  k.bone('stern')
  tails(k,o.tails)
  for(const s of sides)k.part('soft',-133,s*31,50,7,11,10,ivory,{skin:null,...wet})
  plate(k,-134,50)
  smile(k,{a:-134,u:24,half:62,lift:9,wrap:28,thick:11})
  k.bone('snow')
  if(cab)taxi(k)
  else drift(k,-12,110,104,86,12,{lumps:[[-20,12,58,46],[24,-14,44,40]],drips:[[.5,1.02],[-.1,1.03,24,18],[-.6,-1.02,22,16],[.35,-1.02],[1,.35,26,16],[-1,-.3,24,14]]})
  drift(k,-108,71,34,74,7,{skin:'boot',lumps:[[2,14,24,30]]})
  return k.actor
}

function taxi(k) {
  // Roof light, checker belt and one tree air freshener.
  k.part('soft',-10,0,114,27,70,20,ink,{skin:'sign',...lacquer})
  k.part('soft',-10,0,115,31,60,14,warm,{skin:null,glow:true,...wet})
  for(const f of sides)for(let i=-2;i<=2;i++)
    k.decal([-10+f*15.9,i*9,115+(i%2?2.7:-2.7)],[0,4.5,0],[0,0,2.7],ink)
  drift(k,-60,107,34,74,9,{drips:[[-.9,.3,24,14],[0,1,20,13],[.1,-1,16,12]]})
  for(const s of sides) {
    k.part('soft',0,s*69.4,44,108,7,16,ivory,{skin:'belt'+s,...lacquer})
    for(let i=0;i<12;i++)k.decal([i*8.4-46.2,s*73.1,44+(i%2?3.2:-3.2)],[4.2,0,0],[0,0,3.2],ink)
  }
  for(const [u,w] of [[88,11],[93,8.5],[97,6]])k.across('oval',52-(u-88)*.7,20,u,4,w,8,'#2f9e5c',{skin:'pine',k:.01,...rubber})
}

// Upright and outdoorsy: cladding, a full-size spare and somebody's tree.
function suv() {
  const paint=coats[0], k=workshop('car/suv-0',{budget:4380,coats:finish('suv',0,[1,2,4,5])})
  const o={boxy:16,R:29,ax:97,end:141,side:80,belt:78,top:121,low:22,cabin:[-128,74],crown:.86,tuck:30,paint,trim:ink,
    flare:34,arch:20,eyes:[50,60,33,139],tails:[58,64,19,138],doors:[46,-16],handles:[-7,-68],hood:9,reach:.8}
  coach(k,o)
  k.bone('face')
  eyes(k,o.eyes,{lid:paint,droop:.24,tilt:-.1})
  k.part('soft',137,0,59,12,50,20,ink,{skin:'mouth',...rubber})
  for(let i=-2;i<=2;i++)k.part('soft',143,i*9,59,4,4,17,chrome,{skin:null,...shiny})
  smile(k,{a:143,u:33,half:66,lift:9,wrap:26,thick:15,color:dusk,look:rubber,skin:'bumper'})
  for(const s of sides)k.part('soft',149,s*24,30,7,7,10,red,{skin:null,...lacquer})
  k.bone('stern')
  tails(k,o.tails)
  smile(k,{a:-141,u:32,half:66,lift:7,wrap:24,thick:13,color:dusk,look:rubber,skin:'bumper'})
  k.turn([-140,8,66],[-1,0,0],[[23,-6,tyre,rubber],[25,0,tyre,rubber],[25,7,tyre,rubber],[21,11,ink,rubber],[16,9,ivory,lacquer],[14,12,ivory,lacquer],[0,14]],22)
  k.bone('roof')
  for(const s of sides)k.chain([[42,s*47,119],[34,s*47,127],[-94,s*47,127],[-102,s*47,119]],5,ink,{skin:'rack',k:.01,...rubber})
  for(const a of [22,-34,-88])k.rod([a,-47,126],[a,47,126],5,ink,{skin:'rack',k:.01,...rubber})
  // Six feet of balsam, tied down with red twine and shedding already.
  const needles={skin:'tree',k:.02,rough:.9,fuzz:.4,clump:.012,flow:[0,0,1]}
  for(const [a,l,d,c] of [[30,54,33,pine],[-2,58,36,fir],[-38,60,32,pine],[-74,62,25,fir]])
    k.part('cone',a,3,131,l,d*1.25,d*.84,c,{...needles,yaw:Math.PI})
  k.part('tube',60,3,130,18,8,8,'#8a5636',{skin:'trunk',...rubber})
  for(const a of [30,-26])k.part('tube',a,3,130,4,46,30,red,{skin:'twine'+a,...rubber})
  drift(k,-20,122,120,78,9,{drips:[[.6,1.04,24,16],[-.5,1.04,20,14],[.1,-1.04,26,16],[-.8,-1.03],[-1,.4,26,16],[1,-.3,22,14]]})
  return k.actor
}

// Officer Pugliese's car. Very sorry about all this.
function police() {
  const paint='#eef2fb', navy='#2f5fb8', k=workshop('car/police-0',{budget:4580})
  const o={boxy:12,R:27,ax:94,end:139,side:76,belt:76,top:120,low:19,cabin:[-122,72],crown:.84,tuck:30,paint,trim:navy,
    flare:34,arch:20,eyes:[47,59,31,136],tails:[55,58,20,136],doors:[44,-16],handles:[-7,-66],hood:9,reach:.8}
  coach(k,o)
  k.bone('livery')
  for(const s of sides) {
    k.part('soft',-2,s*72,46,112,9,40,navy,{skin:'door'+s,...lacquer})
    k.turn([18,s*76.4,47],[0,s,0],[[13,-2,brass,shiny],[12.4,1,navy,lacquer],[9.4,1,[brass,navy],lacquer],[4,2.4,ivory,lacquer],[0,3]],20)
  }
  k.bone('face')
  // Lids that slope outwards, and a moustache where others have a push bar.
  eyes(k,o.eyes,{lid:navy,droop:.44,tilt:.3})
  for(const s of sides) {
    k.part('oval',138,s*13,49,13,32,15,dusk,{skin:'moustache',k:.03,yaw:s*.12,...rubber})
    k.part('soft',135,s*29,43,11,15,15,dusk,{skin:'moustache',k:.03,...rubber})
  }
  k.part('oval',142,0,58,13,17,14,navy,{skin:null,...lacquer})
  smile(k,{a:140,u:26,half:64,lift:7,wrap:26,thick:12})
  k.bone('stern')
  tails(k,o.tails)
  plate(k,-138,58)
  smile(k,{a:-139,u:27,half:64,lift:7,wrap:26,thick:12})
  k.bone('roof')
  k.part('soft',8,0,127,24,106,9,ink,{skin:'bar',...rubber})
  for(const s of sides)k.part('soft',8,s*31,136,20,42,15,s<0?ember:'#1f7bff',{skin:'lens'+s,glow:true,...wet})
  k.turn([8,0,131],[0,0,1],[[9,0,chrome,shiny],[9,7,chrome,shiny],[6,11,chrome,shiny],[0,12.5]],16)
  // The doughnut he was about to eat.
  k.turn([82,30,82],[.16,0,.987],[[5,0,'#e0a25a',rubber],[11,0,'#e0a25a',rubber],[13,4,icing,lacquer],[10.5,8,[icing,icing,ivory],lacquer],[7,8.6,icing,lacquer],[3.5,6,'#e0a25a',rubber],[3.6,1]],20)
  drift(k,-62,121,58,84,9,{drips:[[-.2,1.04,24,16],[.5,-1.04,22,15],[-1,.3,26,15]]})
  return k.actor
}

// A bubble car that takes the season personally.
function hatch() {
  const paint=coats[0], k=workshop('car/hatch-0',{coats:finish('hatch',0,[2,3,4,5])})
  const o={R:22,ax:70,end:110,side:70,belt:60,top:98,cabin:[-90,56],crown:.74,lean:-8,tuck:30,paint,roof:ivory,trim:chrome,
    flare:32,arch:22,eyes:[42,48,33,107],tails:[46,48,19,107],doors:[38,-30],handles:[-20],hood:10,reach:.7,stripes:true}
  coach(k,o)
  k.bone('face')
  eyes(k,o.eyes)
  k.turn([107,0,44],[1,0,0],[[8,-6,ember,{...wet,glow:true}],[11.5,1,ember,{...wet,glow:true}],[9.5,7.5,ember,{...wet,glow:true}],[0,11.5]],18)
  smile(k,{a:109,u:23,half:56,lift:13,wrap:26,thick:10})
  k.bone('stern')
  tails(k,o.tails)
  plate(k,-111,46)
  smile(k,{a:-110,u:23,half:56,lift:9,wrap:24,thick:10})
  k.bone('antlers')
  for(const s of sides) {
    const horn={skin:'horn'+s,k:.018,...rubber}, c='#b0713f'
    k.chain([[2,s*42,90],[0,s*50,99],[-3,s*56,107],[-2,s*55,114]],7,c,horn)
    k.rod([0,s*49,99],[10,s*53,107],6,c,horn)
    k.rod([-3,s*55,106],[-14,s*61,111],6,c,horn)
  }
  k.bone('snow')
  drift(k,-22,99,74,72,11,{lumps:[[-12,-10,40,40]],drips:[[-.6,1.04,20,14],[-.5,-1.04,22,15],[-1,.3,24,14],[1,-.4,18,12]]})
  return k.actor
}

// Black tie, half-closed eyes and room for the whole wedding.
const velvets=['#efe6d8','#2b4687','#1f6062','#322d4c','#7d3164','#86293f']
function limo() {
  const paint=velvets[3], k=workshop('car/limo-3',{budget:4870,coats:finish('limo',3,[5],velvets)})
  const o={boxy:24,R:25,ax:151,end:201,side:77,belt:69,top:116,low:16,cabin:[-162,124],crown:.88,tuck:30,paint,trim:brass,
    flare:38,arch:22,eyes:[49,53,29,198],tails:[52,53,18,198],doors:[96,30,-36,-102],handles:[42,-90],hood:8,bays:4,reach:.86}
  coach(k,o)
  k.bone('face')
  eyes(k,o.eyes,{ring:brass,lid:paint,droop:.5,tilt:.08})
  k.part('soft',196,0,52,16,40,38,brass,{skin:'grille',...shiny})
  k.part('soft',203,0,52,6,32,30,ink,{skin:'grille',...rubber})
  for(let i=-2;i<=2;i++)k.part('soft',206,i*6,52,3,2.6,27,brass,{skin:null,...shiny})
  for(const s of sides)k.part('cone',208,s*10,33,20,17,8,red,{skin:'tie',k:.012,yaw:-s*Math.PI/2,...lacquer})
  k.part('oval',210,0,33,8,9,9,red,{skin:'tie',k:.012,...lacquer})
  smile(k,{a:202,u:22,half:66,lift:9,wrap:30,thick:10,color:brass})
  k.chain([[172,0,75],[176,0,82],[170,0,88]],4,brass,{skin:'mascot',k:.02,...shiny})
  k.part('oval',170,0,89,8,8,8,brass,{skin:'mascot',k:.02,...shiny})
  k.bone('stern')
  tails(k,o.tails)
  plate(k,-202,50)
  smile(k,{a:-201,u:22,half:66,lift:8,wrap:30,thick:10,color:brass})
  k.bone('roof')
  drift(k,64,117,96,86,10,{drips:[[.4,1.04,28,16],[-.4,1.04,20,14],[.1,-1.04,24,15],[1,.3,24,14]]})
  drift(k,-96,117,86,84,10,{skin:'snow2',drips:[[.5,1.04,22,15],[-.4,-1.04,30,16],[-1,-.3,26,15]]})
  return k.actor
}

// Lorraine's M14. Unimpressed since 1994, on time since never.
function bus() {
  const marine='#2f78cf', navy='#25407f', teal='#2fd0bb', k=workshop('car/bus-0',{prop:true,budget:3780})
  const o={eyes:[62,66,36,260],tails:[66,74,23,259]}
  const body={skin:'body',k:.06,...lacquer}, hole={skin:'body',cut:true,k:.02,...lacquer}
  for(const a of [-58,58])k.part('soft',a,0,108,404,194,188,marine,body)
  k.part('soft',0,0,70,526,190,104,marine,body)
  for(const a of [166,-166]) for(const s of sides)k.part('oval',a,s*78,46,112,48,92,marine,body)
  // One warm cabin seen through a ribbon of windows.
  for(const a of [-58,58])k.part('soft',a,0,108,394,184,180,glass,{skin:'glass',k:.06,...wet})
  for(let i=0;i<5;i++)k.part('soft',-172+i*66,0,142,59,300,62,ivory,hole)
  k.part('soft',172,-60,142,60,140,62,ivory,hole)
  for(const s of sides)k.part('soft',262,s*39,140,110,72,68,ivory,hole)
  k.part('soft',-270,0,146,90,124,48,ivory,hole)
  k.part('box',0,0,173,700,300,134,ivory,{skin:'body',paint:true,...lacquer})
  k.part('box',0,0,104,700,300,5,brass,{skin:'body',paint:true,...lacquer})
  k.part('box',0,0,92,700,300,9,teal,{skin:'body',paint:true,...lacquer})
  k.part('box',0,0,104,700,300,44,'#ffc978',{skin:'glass',paint:true,feather:.24})
  for(const a of [166,-166]) for(const s of sides)k.across('tube',a,s*108,33,79,a>0?74:60,79,ink,{skin:'body',cut:true,k:.014,...rubber})
  k.part('box',0,0,-2,900,400,40,ink,{skin:'body',cut:true,k:.02,...rubber})
  k.part('box',0,0,0,900,400,74,navy,{skin:'body',paint:true,feather:.12})
  sockets(k,o,marine)
  // The kerb side has two folding doors.
  for(const a of [-52,218]) {
    k.part('box',a,110,96,60,90,152,teal,{skin:'body',paint:true,...lacquer})
    for(const s of sides)k.part('soft',a+s*13.5,110,98,24,86,146,teal,{...hole,k:.008})
    for(const s of sides)k.rod([a+s*4,a>0?80:93,72],[a+s*4,a>0?80:93,126],3.4,amber,{skin:null,...lacquer})
  }
  k.bone('under')
  k.part('soft',0,0,32,480,130,34,ink,{skin:'under',...rubber})
  k.bone('face')
  eyes(k,o.eyes,{lid:marine,droop:.3,tilt:-.04,around:22})
  k.part('soft',256,0,181,20,164,38,ink,{skin:'board',...rubber})
  smile(k,{a:258,u:34,half:84,lift:12,wrap:30,thick:16})
  for(const s of sides)k.part('oval',250,s*82,45,9,12,9,amber,{skin:null,glow:true,...wet})
  route(k,266.6,43,181,1)
  east(k,266.6,181)
  k.bone('wreath')
  for(let i=0;i<10;i++) {
    const t=i*Math.PI/5, v=t+.8
    k.rod([266,18*Math.sin(t),68+18*Math.cos(t)],[266,18*Math.sin(v),68+18*Math.cos(v)],12,i%2?fir:pine,{skin:'wreath',k:.01,rough:.9,fuzz:.4,clump:.012})
  }
  for(const s of sides)k.part('cone',273,s*8+3,50,17,14,8,red,{skin:'bow',yaw:-s*Math.PI/2,k:.01,...lacquer})
  k.part('oval',276,3,50,8,8,8,red,{skin:'bow',k:.01,...lacquer})
  k.bone('driver')
  lorraine(k)
  k.bone('stern')
  for(const s of sides) {
    lamp(k,{a:-o.tails[3],s:s*66,u:103,d:14,color:amber,around:14})
  }
  tails(k,o.tails)
  k.part('soft',-262,0,75,8,92,40,navy,{skin:'grille',...rubber})
  for(let i=0;i<4;i++)k.part('soft',-267,0,61+i*9,4,80,4,'#5b7fc4',{skin:null,...rubber})
  smile(k,{a:-258,u:34,half:84,lift:8,wrap:28,thick:14})
  k.bone('ears')
  for(const s of sides) {
    k.rod([238,s*86,170],[250,s*97,160],6,ink,{skin:'mirror'+s,k:.02,...rubber})
    k.part('soft',250,s*95,146,13,17,32,teal,{skin:'mirror'+s,k:.02,...lacquer})
    k.part('soft',243.6,s*95,146,3,12,25,chrome,{skin:null,...shiny})
  }
  k.bone('roof')
  k.part('soft',66,0,207,216,120,24,'#d8e2f0',{skin:'pack',...lacquer})
  drift(k,70,218,206,118,16,{lumps:[[-40,14,90,70],[50,-16,70,60]],drips:[[.5,1.02,34,20],[-.4,1.02,28,18],[0,-1.02,38,20],[-.8,-1.02,26,16],[1,.2,40,18],[-1,-.3,36,18]]})
  drift(k,-214,199,64,128,12,{skin:'snow2',drips:[[0,.9,24,16],[-.96,.2,40,20],[-.96,-.5,24,15]]})
  for(const a of [-80,-146])k.turn([a,0,201],[0,0,1],[[36,-6,'#c3d0e4',lacquer],[35,7,'#c3d0e4',lacquer],[29,8,ink,rubber],[27,4,[ink,'#8fa6c4'],shiny],[8,4,chrome,shiny],[7,8,chrome,shiny],[0,9]],24)
  return k.actor
}

// Lettering on a board that faces `f`. The reader's right is the bus's left.
function route(k,f,centre,u,scale,color=amber) {
  const across=f>0?-scale:scale
  strokes(k,(x,y)=>[f,centre+across*x,u+y],3.6,color,[[-30,-11,-30,11],[-30,11,-20,0],[-20,0,-10,11],[-10,11,-10,-11],
    [-1,6,4,11],[4,11,4,-11],[27,-11,27,11],[27,11,14,-4],[14,-4,31,-4]])
}
function east(k,f,u) {
  strokes(k,(x,y)=>[f,-x,u+y],3.6,amber,[[2,-9,2,9],[2,-9,14,-9],[2,0,14,0],[2,9,14,9],[20,-9,27,9],[27,9,34,-9],[23,-3,31,-3],
    [41,-9,53,-9],[41,0,53,0],[41,9,53,9],[41,0,41,9],[53,0,53,-9],[60,9,74,9],[67,9,67,-9]])
}
function strokes(k,place,width,color,list) {
  for(const [x0,y0,x1,y1] of list) {
    const p=place(x0,y0), q=place(x1,y1), d=q.map((v,i)=>(v-p[i])/2), l=Math.hypot(...d), g=(l+.22*width)/l
    k.decal(p.map((v,i)=>v+d[i]),d.map(v=>v*g),[0,-d[2]*width/2/l,d[1]*width/2/l],color,{glow:true})
  }
}

// Head and shoulders at the glass, nearly level with it: silver bob,
// cat-eye glasses, teal cardigan and no comment.
function lorraine(k) {
  const a=243, s=-40, q={skin:null}
  k.part('soft',a,s,119,16,40,24,'#2f9e9a',{...q,rough:.9,fuzz:.5,detail:'knit'})
  k.part('oval',a-1,s,143,20,31,31,'#cfd6e4',{...q,rough:.5})
  k.part('oval',a+4,s,139,18,23,25,'#e9b08e',{...q,rough:.65})
  k.part('oval',a+6,s,150,14,27,12,'#cfd6e4',{...q,rough:.5})
  for(const y of sides) {
    k.across('soft',a+13,s+y*6,140,3,10,7,'#1f7f7c',{...q,...lacquer,roll:y*.3})
    k.across('oval',a+14.4,s+y*6,140,2,6,4,ink,{...q,...wet})
  }
  k.part('soft',a+13,s,131,2,7,2,'#c73359',q)
}

// The Sunday karts leave Snazzica in the open: a 47 cm cushion, a yoke where
// her hands already are, and room behind the seat for her braid to fall.
function cockpit(k,{seat,trim,dash=ink}) {
  k.bone('cockpit')
  const hide={skin:'seat',k:.03,detail:'leather',rough:.46}
  k.part('soft',-1,0,35,46,58,12,seat,hide)
  k.part('soft',-24,0,47,13,56,30,seat,{...hide,pitch:-.16})
  for(const s of sides) {
    k.part('soft',-19,s*27,46,20,12,20,seat,hide)
    k.part('soft',-1,s*26,39,40,10,12,seat,hide)
  }
  for(const s of [-1,0,1])k.part('soft',-16.8,s*15,49,3,3,17,trim,{skin:'seat',paint:true,feather:.008,...hide,k:undefined})
  k.rod([54,0,36],[33,0,60],7,dash,{skin:'column',...rubber})
  const grip={skin:'yoke',k:.016,detail:'leather',rough:.5}
  k.rod([32,-27,57],[32,27,57],5.5,dash,grip)
  for(const s of sides)k.chain([[32,s*26,57],[31.5,s*31,61],[31,s*30,69]],7,dash,grip)
  k.part('oval',30.5,0,58,9,17,14,dash,grip)
  k.part('oval',26.6,0,58,4,9,8,trim,{skin:null,...lacquer})
}

// A bath toy of a car round that cockpit. The hollow is carved last.
function tub(k,o) {
  const {R,end,paint}=o, dark=shade(paint), body={skin:'body',k:.045,...lacquer}, ax=axles[o.kind][0][0]
  k.part('soft',0,0,25,2*end-8,88,28,paint,body)
  for(const s of sides)k.part('soft',0,s*39,34,96,20,25,paint,body)
  k.part('oval',end-26,0,33,54,86,o.nose,paint,body)
  k.part('oval',-end+27,0,36,56,84,o.rump,paint,body)
  for(const a of [ax,-ax]) for(const s of sides)k.part('oval',a,s*41,R+13,2*R+30,37,2*R+(o.arch||18),paint,body)
  k.part('soft',3,0,54,74,61,52,ink,{skin:'body',cut:true,k:.022,...rubber})
  for(const a of [ax,-ax]) for(const s of sides)k.across('tube',a,s*52,R,2*R+8,a>0?42:36,2*R+8,ink,{skin:'body',cut:true,k:.012,...rubber})
  sockets(k,o,paint)
  k.part('box',0,0,-8,4*end,300,34,ink,{skin:'body',cut:true,k:.014,...rubber})
  if(o.stripe)for(const s of sides)k.part('box',0,s*9,60,4*end,7,80,o.stripe,{skin:'body',paint:true,...lacquer})
  k.part('box',0,0,-2,4*end,300,40,dark,{skin:'body',paint:true,feather:.09})
  k.bone('under')
  k.part('soft',0,0,12,2*end-24,62,12,ink,{skin:'under',...rubber})
  for(const s of sides) {
    k.part('soft',0,s*47,14,58,8,7,o.trim,{skin:'rocker'+s,...lacquer})
    k.rod([29,s*43,42],[32,s*52,50],4,ink,{skin:'mirror'+s,k:.012,...rubber})
    k.part('oval',32,s*55,52,12,17,11,paint,{skin:'mirror'+s,k:.012,...lacquer})
    k.part('soft',26.6,s*55,52,2.4,12,7.4,chrome,{skin:null,...shiny})
  }
}

// Earnest, spotless and very pleased with its mileage.
function prius() {
  const paint='#33468f', cyan='#57cfec', leaf='#7ee04f', k=workshop('car/prius-0',{budget:5200})
  const o={kind:'prius',R:17,end:82,paint,trim:cyan,nose:30,rump:40,eyes:[29,34,25,77],tails:[31,38,15,78]}
  tub(k,o)
  k.bone('face')
  eyes(k,o.eyes,{lid:paint,droop:.12,tilt:-.24,ring:cyan})
  k.part('oval',82,0,33,7,13,9,chrome,{skin:null,...shiny})
  k.part('oval',84.6,0,33,4,8,5.4,cyan,{skin:null,...lacquer})
  smile(k,{a:82,u:16,half:40,lift:10,wrap:18,thick:8,color:cyan,look:lacquer})
  k.part('soft',46,0,47,5,66,15,glint,{skin:'screen',pitch:-.5,...wet})
  cockpit(k,{seat:'#e8f3f6',trim:cyan})
  k.bone('stern')
  tails(k,o.tails)
  plate(k,-83,32)
  smile(k,{a:-82,u:16,half:40,lift:8,wrap:18,thick:8,color:cyan,look:lacquer})
  // Bubble hatch, and a charging lead still trailing from the filler.
  k.part('oval',-57,0,48,38,68,30,glass,{skin:'hatch',...wet})
  k.part('soft',-60,0,58,28,52,11,paint,{skin:'spoiler',k:.02,...lacquer})
  for(const s of sides)k.part('oval',-61,s*27,55,22,14,12,paint,{skin:'spoiler',k:.02,...lacquer})
  k.part('soft',-75,0,58,4,26,4,ember,{skin:null,glow:true,...wet})
  drift(k,-61,63,24,44,6,{drips:[[-.9,.4,16,9],[.2,1,13,9],[-.2,-1,14,9]]})
  k.bone('mascot')
  axolotl(k,49,30,52)
  for(const [y,t] of [[-6,-.5],[6,.5]])k.part('oval',-50,-22+y,69,5,13,7,leaf,{skin:'sprout',k:.008,...lacquer})
  k.rod([-50,-22,60],[-50,-22,68],3,leaf,{skin:'sprout',k:.008,...lacquer})
  return k.actor
}

// Jess's little mint dashboard companion, with six coral gills.
function axolotl(k,a,s,u) {
  const mint='#3fe3c8', coral='#ff8a4a', q={skin:'axolotl',k:.012,rough:.45}
  k.part('oval',a,s,u+4,11,12,13,mint,q)
  k.part('oval',a+4,s,u+4,6,8,8,ivory,{skin:'axolotl',paint:true,feather:.008,rough:.45})
  k.part('oval',a,s,u+13,14,19,14,mint,q)
  for(const y of sides) {
    for(const j of [-1,0,1])k.rod([a-1,s+y*8,u+13+2*j],[a-2,s+y*13.5,u+13.5+5*j],2.8,coral,{skin:'gill'+y+j,rough:.5})
    // It keeps an eye on the driver, not the road.
    k.part('oval',a-6.2,s+y*4.4,u+14,2.6,3.6,4.4,ink,{skin:null,...wet})
    k.part('oval',a-7.4,s+y*4.4-1,u+15,1,1.3,1.4,ice,{skin:null,glow:true,...wet})
  }
}

// All eyebrows and exhaust. Idles louder than most cars drive.
function amg() {
  const paint='#7d8296', hot='#f53524', k=workshop('car/amg-0',{budget:3780})
  const o={kind:'amg',R:18,end:86,paint,trim:hot,stripe:hot,nose:27,rump:36,arch:20,eyes:[33,32,22,81],tails:[34,37,14,82]}
  tub(k,o)
  k.bone('face')
  eyes(k,o.eyes,{lid:paint,droop:.52,tilt:.42})
  k.part('soft',83,0,28,10,40,24,ink,{skin:'grille',...rubber})
  for(let i=-3;i<=3;i++)k.part('soft',88,i*5,28,2.6,2,20,chrome,{skin:null,...shiny})
  k.turn([88,0,29],[1,0,0],[[9.4,-2,chrome,shiny],[9.4,2.6,chrome,shiny],[7.2,2.6,ink,lacquer],[7,1.6,[chrome,ink,ink],shiny],[2,2.4,chrome,shiny],[0,3]],20)
  smile(k,{a:87,u:12,half:46,lift:6,wrap:16,thick:7,color:hot,look:lacquer})
  for(const s of sides)k.part('soft',80,s*34,18,12,18,9,ink,{skin:'intake'+s,...rubber})
  k.part('soft',47,0,46,5,62,12,glass,{skin:'screen',pitch:-.6,...wet})
  cockpit(k,{seat:'#a3202b',trim:'#ffe3d8'})
  k.bone('stern')
  tails(k,o.tails)
  plate(k,-86,35)
  k.part('soft',-83,0,16,10,66,11,ink,{skin:'diffuser',...rubber})
  for(const s of sides)for(const j of sides)
    k.turn([-88.5,s*27+j*5.4,16],[-1,0,0],[[4,-6,chrome,shiny],[4.9,4,chrome,shiny],[4.6,5.4,chrome,shiny],[3.6,5.2,ink,rubber],[3,0,'#ff7a2e',{...rubber,glow:true}],[0,-1]],12)
  k.part('oval',-55,0,45,32,64,26,glass,{skin:'hatch',...wet})
  // The wing is for show. So is everything else.
  for(const s of sides)k.rod([-68,s*24,42],[-74,s*26,60],5,ink,{skin:'strut'+s,...rubber})
  k.part('soft',-74,0,62,19,92,6,hot,{skin:'wing',k:.012,...lacquer})
  for(const s of sides)k.part('soft',-74,s*45,63,23,5,15,paint,{skin:'wing',k:.012,...lacquer})
  drift(k,-74,65.5,14,60,4.4,{drips:[[-.9,.3,14,7],[-.9,-.5,18,8]]})
  return k.actor
}

// Harvest festival on four wheels, with a grin made of cutter bar.
function combine() {
  const paint='#de2233', grain='#ffc23d', k=workshop('car/combine-0',{budget:4000})
  const body={skin:'body',k:.04,...lacquer}, o={eyes:[22,51,24,66],tails:[33,48,14,84]}
  k.part('soft',-10,0,30,134,70,24,paint,body)
  k.part('oval',46,0,38,46,70,34,paint,body)
  k.part('soft',-65,0,62,42,90,62,paint,body)
  for(const s of sides) {
    k.part('oval',29,s*42,37,62,30,42,paint,body)
    k.part('oval',-47,s*42,40,66,32,50,paint,body)
    k.part('soft',-10,s*36,36,70,16,20,paint,body)
  }
  k.part('soft',4,0,56,70,58,50,ink,{skin:'body',cut:true,k:.02,...rubber})
  k.part('soft',-65,0,92,30,72,40,ink,{skin:'body',cut:true,k:.02,...rubber})
  for(const a of [29,-47]) for(const s of sides)k.across('tube',a,s*54,23,55,46,55,ink,{skin:'body',cut:true,k:.012,...rubber})
  for(const s of sides)k.part('oval',48,s*22,50,42,36,36,paint,body)
  sockets(k,o,paint)
  k.part('box',-65,0,66,90,200,9,ivory,{skin:'body',paint:true,...lacquer})
  k.part('box',0,0,2,400,300,38,shade(paint),{skin:'body',paint:true,feather:.09})
  k.bone('hopper')
  k.part('oval',-65,0,86,34,76,24,grain,{skin:'grain',k:.02,rough:.7,clump:.007,flow:[0,1,0]})
  for(const [a,s,d] of [[-60,-18,19],[-70,12,22],[-58,24,15]])k.part('oval',a,s,92,d,d*1.2,14,grain,{skin:'grain',k:.02,rough:.7,clump:.007,flow:[0,1,0]})
  drift(k,-71,97,17,34,6,{lumps:[[2,9,13,14]]})
  k.bone('face')
  eyes(k,o.eyes,{lid:paint,droop:.2,tilt:-.2})
  k.part('oval',70,0,41,10,14,11,ink,{skin:null,...lacquer})
  k.bone('header')
  // Curled scoop, six-bar reel and a row of square teeth.
  const scoop={skin:'scoop',k:.02,...lacquer}
  k.part('soft',72,0,9,34,112,8,paint,scoop)
  k.part('soft',59,0,18,8,112,24,paint,scoop)
  for(const s of sides)k.part('soft',74,s*56,20,38,7,32,paint,scoop)
  for(const s of sides)k.rod([44,s*28,26],[60,s*30,18],8,ink,{skin:'arm'+s,...rubber})
  k.rod([75,-54,23],[75,54,23],6,ink,{skin:'reel',...rubber})
  for(let i=0;i<5;i++) {
    const t=i*2*Math.PI/5+.3, a=75+11.5*Math.sin(t), u=23+11.5*Math.cos(t)
    k.rod([a,-52,u],[a,52,u],4,brass,{skin:'bar'+i,...lacquer})
    for(const s of [-34,0,34])k.rod([75,s,23],[a,s,u],3,chrome,{skin:'spoke'+s,k:.006,...shiny})
  }
  for(let i=-5;i<=5;i++)k.part('soft',90,i*9.6,8.5,11,7,5,ivory,{skin:null,...lacquer})
  cockpit(k,{seat:'#3d3a5e',trim:brass})
  k.bone('stern')
  tails(k,o.tails)
  plate(k,-87,50)
  k.part('soft',-86,0,33,6,54,13,ink,{skin:'vent',...rubber})
  for(let i=-2;i<=2;i++)k.part('soft',-89,i*10,33,3,4,9,brass,{skin:null,...lacquer})
  k.bone('gear')
  for(const s of sides)k.turn([-78,s*36,90],[0,0,1],[[6,0,ink,rubber],[6,3,ink,rubber],[5,3.4,amber,{...wet,glow:true}],[4.6,9,amber,{...wet,glow:true}],[2.4,11.4,amber,{...wet,glow:true}],[0,12]],14)
  // Exhaust with a flap, and the unloading auger folded along the side.
  k.turn([-50,-38,88],[0,0,1],[[4,0,chrome,shiny],[4,12,ink,rubber],[5.4,12.6,chrome,shiny],[5.4,20,chrome,shiny],[4,22,ink,rubber],[0,20]],14)
  k.chain([[-52,38,86],[-52,50,88],[-52,58,80],[-52,59,66]],10,paint,{skin:'auger',k:.02,...lacquer})
  k.rod([-52,59,66],[-52,59,59],13,ink,{skin:'spout',...rubber})
  return k.actor
}

// Somewhere to wait for a bus that is nearly always about to come.
function pole() {
  const marine='#2f78cf', k=workshop('prop/m14-pole',{prop:true,budget:2300})
  k.turn([0,0,0],[0,0,1],[[14,0,ink,rubber],[13.6,6,'#25407f',lacquer],[8,11,'#25407f',lacquer],[6.4,22,brass,shiny],[6.8,26,brass,shiny],[4.6,28,'#ee2440',lacquer],
    ...Array.from({length:9},(_,i)=>[4.6,40+i*12,i%2?'#ee2440':ivory,lacquer]),[4.6,148,brass,shiny],[7.4,150,brass,shiny],[7.4,156,brass,shiny],[4.6,158,ink,rubber],[4.6,170]],16)
  drift(k,0,4,27,27,9,{skin:'foot',lumps:[[-4,5,14,14]]})
  k.bone('board')
  const board={skin:'board',k:.02,...lacquer}
  k.part('soft',0,0,209,11,62,90,marine,board)
  k.part('box',0,0,234,40,54,30,ink,{skin:'board',paint:true,feather:.004,...lacquer})
  k.part('box',0,0,214,40,80,3.4,'#2fd0bb',{skin:'board',paint:true,...lacquer})
  k.bone('bus')
  // A tiny M14 on both faces, delighted to be of service.
  for(const f of sides) {
    k.part('soft',f*6.5,0,190,9,40,31,ivory,{skin:'bus'+f,k:.01,...lacquer})
    k.part('box',f*6.5,0,177,20,60,14,'#2fd0bb',{skin:'bus'+f,paint:true,...lacquer})
    for(const s of sides) {
      k.part('soft',f*10,s*8.6,196,4,15,12,glass,{skin:null,...wet})
      k.part('oval',f*11,s*12.4,181,3.6,7,7,warm,{skin:null,glow:true,...wet})
    }
    k.chain([[f*11.4,-5.5,181],[f*11.8,0,178.6],[f*11.4,5.5,181]],2.2,ink,{skin:'grin'+f,k:.006,...rubber})
    route(k,f*6.2,0,234,.74)
  }
  k.bone('trim')
  k.chain([[7,-14,160],[8,-5,154],[8,5,154],[7,14,160]],7,pine,{skin:'swag',k:.012,rough:.9,fuzz:.4,clump:.008})
  for(const s of sides)k.part('cone',10,s*6,153,11,9,6,red,{skin:'bow',yaw:-s*Math.PI/2,k:.008,...lacquer})
  k.part('oval',11,0,153,5,5,5,red,{skin:'bow',k:.008,...lacquer})
  drift(k,0,254,15,58,8,{lumps:[[0,-10,13,28]],drips:[[1,.5,13,9],[-1,-.4,16,10],[.1,1,8,9]]})
  return k.actor
}

export function vehicleRigs() {
  return [sedan(false),sedan(true),suv(),hatch(),limo(),police(),bus(),prius(),amg(),combine(),pole(),...Object.keys(hubs).map(wheel)]
}

// --- wheels -----------------------------------------------------------

// Both faces match, so one wheel serves either side and spins about its axle.
const hubs={
  // Whitewalls round a polished moon cap with five slots.
  sedan:{wall:ivory,cap:(R,w)=>[[.60*R,w-1,chrome,shiny],[.5*R,w+2.4,[chrome,chrome,ink,ink],shiny],[.3*R,w+4.4,chrome,shiny],[.15*R,w+4.2,red,lacquer],[.12*R,w+6,red,lacquer],[0,w+6.6]]},
  suv:{cap:(R,w)=>[[.62*R,w-3,ink,rubber],[.58*R,w+1,[chrome,chrome,ink],shiny],[.28*R,w+2,chrome,shiny],[.24*R,w+5,chrome,shiny],[.1*R,w+6.4,ink,rubber],[0,w+6.6]]},
  hatch:{wall:ivory,cap:(R,w)=>[[.6*R,w-1,red,lacquer],[.52*R,w+2,red,lacquer],[.44*R,w+3,[chrome,red],shiny],[.24*R,w+5,chrome,shiny],[.1*R,w+6.6,chrome,shiny],[0,w+7]]},
  limo:{wall:ivory,cap:(R,w)=>[[.62*R,w-2,ink,rubber],[.58*R,w,[brass,ink],shiny],[.2*R,w+4,brass,shiny],[.12*R,w+6.4,brass,shiny],[0,w+7]]},
  police:{cap:(R,w)=>[[.6*R,w-1,chrome,shiny],[.5*R,w+1.6,[chrome,'#2f5fb8'],shiny],[.3*R,w+4,chrome,shiny],[.14*R,w+6,'#2f5fb8',lacquer],[0,w+6.8]]},
  bus:{cap:(R,w)=>[[.62*R,w-4,'#8fa6c4',shiny],[.44*R,w-1,['#8fa6c4',ink],shiny],[.3*R,w,chrome,shiny],[.26*R,w+5,chrome,shiny],[.12*R,w+6.6,chrome,shiny],[0,w+7]]},
  prius:{width:10.5,cap:(R,w)=>[[.62*R,w-1,'#57cfec',lacquer],[.52*R,w+1.6,[ivory,ivory,'#33468f'],lacquer],[.26*R,w+3.6,ivory,lacquer],[.2*R,w+5.4,'#7ee04f',lacquer],[0,w+6.4]]},
  amg:{width:10.5,cap:(R,w)=>[[.64*R,w-3,ink,rubber],[.6*R,w+.6,[chrome,ink],shiny],[.26*R,w+3,'#f53524',lacquer],[.2*R,w+5.4,'#f53524',lacquer],[0,w+6.4]]},
  combine:{width:10.5,lugs:12,cap:(R,w)=>[[.62*R,w-2,brass,lacquer],[.5*R,w+1,brass,lacquer],[.44*R,w+2,[brass,'#de2233'],lacquer],[.24*R,w+4,'#de2233',lacquer],[.14*R,w+6,'#de2233',lacquer],[0,w+6.6]]},
}
function wheel(kind) {
  const R=axles[kind][0][2], w=hubs[kind].width||12.5, {wall,cap}=hubs[kind], k=workshop(`car/${kind}-wheel`,{budget:300})
  const tread=hubs[kind].lugs?R-1.6:R, side=[[tread,w-5,tyre,rubber],[.93*R,w-1,wall||tyre,rubber],[.76*R,w,ink,rubber],[.67*R,w-1.4,chrome,shiny],[.63*R,w+.4,ink,rubber],...cap(R,w)]
  const back=side.map(([r,x],i)=>[r,-x,...(i?side[i-1].slice(2):[tyre,rubber])]).reverse()
  k.turn([0,0,0],[0,1,0],[...back,...side],22)
  // Tractor tyres. The lugs reach the rolling radius and the carcass stops short.
  const lugs=hubs[kind].lugs||0
  for(let i=0;i<lugs;i++) {
    const t=2*Math.PI*i/lugs
    k.part('soft',(R+.2)*Math.sin(t),0,(R+.2)*Math.cos(t),6,2*w-1,5,tyre,{skin:'lug'+i,pitch:-t,...rubber})
  }
  return k.actor
}

// --- from sculpted joints to finished meshes --------------------------

const details=['none','fur','knit','denim','leather','metal','gloss']
const names=['pos','nrm','rgba','attr','flow']
const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]]
const byte=v=>Math.round(127*v)

function revolve(out,{at,axis,rows,around},level) {
  const n=Math.max(8,Math.round(around*[1,.64,.4][level])), up=Math.abs(axis[2])>.9?[1,0,0]:[0,0,1], over=cross(up,axis)
  const slope=rows.slice(1).map((q,i)=>{const p=rows[i], l=Math.hypot(q[0]-p[0],q[1]-p[1])||1; return [(q[1]-p[1])/l,-(q[0]-p[0])/l]})
  // Shallow turns of the profile are rounded over and sharp ones stay crisp.
  const lean=(i,j)=>{
    const m=slope[i], o=slope[j]
    if(!o||m[0]*o[0]+m[1]*o[1]<.55)return m
    const l=Math.hypot(m[0]+o[0],m[1]+o[1])
    return [(m[0]+o[0])/l,(m[1]+o[1])/l]
  }
  for(let i=0;i+1<rows.length;i++) {
    const [r,x,paint,look]=rows[i], [q,y]=rows[i+1], ends=[[r,x,lean(i,i-1)],[q,y,lean(i,i+1)]]
    const attr=[look.glow?166:10,byte(look.rough*2),byte((look.fuzz||0)*2),details.indexOf(look.detail)]
    const put=(end,j,color)=>{
      const [radius,along,[out1,out2]]=ends[end], t=2*Math.PI*j/n, c=Math.cos(t), s=Math.sin(t)
      const spoke=up.map((v,k)=>v*c+over[k]*s)
      out.pos.push(...at.map((v,k)=>v+axis[k]*along+spoke[k]*radius))
      out.nrm.push(...spoke.map((v,k)=>byte(v*out1+axis[k]*out2)),0)
      out.rgba.push(...channels(color),look.glow?255:look.ao||235)
      out.attr.push(...attr)
      out.flow.push(...up.map((v,k)=>byte(over[k]*c-v*s)),0)
      return out.pos.length/3-1
    }
    const quad=(a,b,c,d)=>{
      if(r)out.idx.push(a,c,b)
      if(q)out.idx.push(...(r?[b,c,d]:[a,d,b]))
    }
    if(Array.isArray(paint)) {
      // The pattern keeps its count at every distance.
      const turns=5*paint.length
      for(let j=0;j<n;j++) {const color=paint[Math.floor(j*turns/n)%paint.length]; quad(put(0,j,color),put(1,j,color),put(0,j+1,color),put(1,j+1,color))}
    } else {
      const first=out.pos.length/3
      for(let j=0;j<n;j++) {put(0,j,paint); put(1,j,paint)}
      for(let j=0;j<n;j++) {const m=(j+1)%n; quad(first+2*j,first+2*j+1,first+2*m,first+2*m+1)}
    }
  }
}

function label(out,{at,along,up,color,glow,rough}) {
  const base=out.pos.length/3, n=cross(along,up), l=Math.hypot(...n), m=Math.hypot(...along)
  // A decal always looks away from the middle of its vehicle.
  const flip=n[0]*at[0]+n[1]*at[1]<0
  for(const [x,y] of [[-1,-1],[1,-1],[1,1],[-1,1]]) {
    out.pos.push(...at.map((v,i)=>v+x*along[i]+y*up[i]))
    out.nrm.push(...n.map(v=>byte((flip?-v:v)/l)),0)
    out.rgba.push(...color,255)
    out.attr.push(glow?166:10,Math.round(rough*255),0,0)
    out.flow.push(...along.map(v=>byte(v/m)),0)
  }
  out.idx.push(...(flip?[0,1,2,0,2,3]:[0,2,1,0,3,2]).map(i=>base+i))
}

// Skins overlap where they meet. Whatever ended up inside a neighbour, or
// faces the road, is never seen and goes to better use elsewhere.
function hidden(rig) {
  const skins=new Map()
  for(const [i,j] of plan(rig).joints.entries()) for(const p of j.parts) {
    const name=p.skin??'shell'+i, s=skins.get(name)||skins.set(name,[[],[],[]]).get(name)
    s[p.cut?1:p.paint?2:0].push(prepare(p))
  }
  const fields=[...skins.values()].filter(s=>s[0].length).map(s=>new Field(...s,.06))
  return (a,s,u,nu)=>u<34&&nu<-.75||fields.some(f=>{
    const x=s/100, y=u/100, z=-a/100, near=f.near(x,y,z)
    return near.adds.length>0&&f.value(near,x,y,z)<-.007
  })
}

function weld(rig,lods,level,inside) {
  const out=Object.fromEntries([...names,'idx'].map(n=>[n,[]]))
  for(const lod of lods) {
    const count=lod.pos.length/3, at=new Int32Array(count).fill(-1)
    const buried=Array.from({length:count},(_,i)=>inside(lod.pos[3*i],lod.pos[3*i+1],lod.pos[3*i+2],lod.nrm[4*i+2]/127))
    for(let t=0;t<lod.idx.length;t+=3) {
      const tri=lod.idx.subarray(t,t+3)
      if(tri.every(i=>buried[i]))continue
      for(const i of tri) {
        if(at[i]<0) {
          at[i]=out.pos.length/3
          for(const n of names) {const step=n==='pos'?3:4; for(let c=0;c<step;c++)out[n].push(lod[n][step*i+c])}
        }
        out.idx.push(at[i])
      }
    }
  }
  for(const t of rig.turned)revolve(out,t,level)
  for(const d of rig.decals)label(out,d)
  return {pos:Float32Array.from(out.pos),nrm:Int8Array.from(out.nrm),rgba:Uint8Array.from(out.rgba),
    attr:Uint8Array.from(out.attr),flow:Int8Array.from(out.flow),idx:Uint32Array.from(out.idx)}
}

// Swaps the coat and its shaded sill, and every step of the fade between.
function respray(rgba,swap) {
  const [[a,p],[b,q]]=swap.map(pair=>pair.map(channels)), d=b.map((v,i)=>v-a[i]), l=d.reduce((n,v)=>n+v*v,0)
  const out=rgba.slice()
  for(let i=0;i<out.length;i+=4) {
    const t=Math.max(0,Math.min(1,d.reduce((n,v,c)=>n+v*(rgba[i+c]-a[c]),0)/l))
    if(d.some((v,c)=>Math.abs(a[c]+t*v-rgba[i+c])>1.6))continue
    for(let c=0;c<3;c++)out[i+c]=Math.round(p[c]+(q[c]-p[c])*t)
  }
  return out
}

// One mesh for each paint a vehicle comes in. Only the colours differ.
export function vehicleMeshes(rig,joints) {
  const inside=joints.length?hidden(rig):null, lods=[0,1,2].map(n=>weld(rig,joints.map(j=>j.lods[n]),n,inside))
  return [{id:rig.mesh,lods},...(rig.coats||[]).map(c=>({id:c.mesh,lods:lods.map(l=>({...l,rgba:respray(l.rgba,c.swap)}))}))]
}
