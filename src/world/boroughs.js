import { harbour } from './harbour.js'
import { treeStand } from './shore.js'
import { marquee } from '../marquee.js'
import { iron, gold, snow, glow, frost, cream, pine, sides, solid, mint, lemon } from './kit.js'

export function boroughs(kit) {
  const {world,b,stripe} = kit
  function island(x0,z0,x1,z1,color=frost) {
    const x=(x0+x1)/2, z=(z0+z1)/2, w=x1-x0, d=z1-z0
    world.land.push({x,z,w,d})
    // Give the nine island foundations a shared visibility bound. This
    // keeps the floor away from all street cutaways and avoids a separate
    // occlusion query for each thin slab when a car turns at the water.
    const ground={batch:'island-foundations'}
    b(x,-1.06,z,w,1.6,d,'#444f70',ground)
    b(x,-.22,z,w+.035,.24,d+.032,'#7785a3',ground)
    b(x,-.063,z,w+.05,.126,d+.058,color,ground)
  }
  island(-35,-72,35,21)
  island(-78,35,-14,71)
  island(0,35,78,71,'#f2ce9e')
  island(78,-6,155,71,'#f2ce9e')
  island(155,-6,195,148,'#b6ac9b')
  island(49,-36,78,21)
  island(12,-90,45,-78)
  island(-53,7,-43,18)
  bridge(kit,17,28,14,true,'brooklyn')
  bridge(kit,-23,28,14,true,'pier')
  bridge(kit,-39,12,8,false,'pier')
  bridge(kit,-7,40,14,false,'verrazzano')
  bridge(kit,60,28,14,true,'pulaski')
  bridge(kit,42,-28,14,false,'queensboro')
  bridge(kit,29,-75,6,true,'willis')
  bridge(kit,18,-75,6,true,'madison')
  // Append after the original land rectangles so the dock generator skips
  // the former shoreline below Queensboro. Retain two metres of river.
  island(35,-24.2,47,-3.2)
  liberty(kit)
  staten(kit)
  east(kit)
  harbour(kit)
  treeStand(kit)
}

function bridge({world,b,beam,light},x,z,length,vertical,style) {
  const w=style==='pier'?4.4:7.6
  world.land.push({x,z,w:vertical?w:length,d:vertical?length:w})
  // Local +u follows the road. +v lies across its deck.
  const P=(u,h,v) => vertical?[x+v,h,z+u]:[x+u,h,z+v]
  const part=(u,y,v,du,h,dv,color,props)=>b(...P(u,y,v),vertical?dv:du,h,vertical?du:dv,color,props)
  const cable=(a,c,r,color,props)=>beam(...P(...a),...P(...c),r,color,props)
  const pier=style==='pier', stone=style==='brooklyn', arch=length>10&&!pier
  const steel=stone?'#bc8a69':pier?'#915351':style==='queensboro'?'#bba15e':'#456f94'
  part(0,-.31,0,length,.48,w,steel)
  part(0,-.04,0,length,.08,w,pier||stone?'#b17a58':'#657290')
  for(let i=.25;i<length;i+=.5) {
    const u=i-length/2
    if(pier||stone) part(u,-.016,0,.46,.04,w-.3,i%1>.5?'#d09a72':'#c68b67')
    else if(i%2<.5) part(u+.1,-.008,0,.66,.028,.09,lemon)
  }
  for(const j of sides) {
    const v=j*(w/2-.24)
    part(0,.49,v,length,.98,.22,steel,solid)
    part(0,.99,v,length+.011,.11,.28,snow)
    for(let i=.5;i<length;i+=1) {
      part(i-length/2,.57,v,.15,1.14,.29,iron)
      part(i-length/2,1.17,v,.174,.14,.19,lemon,glow)
    }
    if(!arch) continue
    const T=length*.32,H=stone?7.6:6.6
    for(const i of sides) {
      part(i*T,H/2,v,stone?1.85:.54,H,stone?.89:.52,steel,solid)
      part(i*T,H-.03,v,stone?2:.8,.3,stone?1.12:.76,snow)
      part(i*T,H+.21,v,.18,.2,.18,'#ff5533',glow)
      if(stone) {
        for(let k=0;k<3;k++) part(i*T,5+k*.62,v-j*(.5+.29*k),1.65,.72,.61,steel)
        for(let k=1;k<8;k++) part(i*T,k*.78,v,1.9,.07,.92,'#916355')
      }
      if(j===1) {
        part(i*T,H-.84,0,stone?1.76:.51,stone?1.18:.33,w-.53,steel,solid)
        part(i*T,H-.2,0,stone?1.97:.66,.19,w-.5,snow)
        if(stone) part(i*T,H+.47,0,.15,1.4,.15,iron)
      }
      cable([i*T,H-.38,v],[i*length*.5,1.15,v],.095,iron)
    }
    let prev=[-T,H-.24,v]
    for(let k=1;k<=18;k++) {
      const f=k/9-1, h=H-3.8+3.56*f*f, px=T*f
      cable(prev,[px,h,v],.105,iron)
      part(px,(1+h)/2,v,.05,h-1,.05,steel)
      part(px,h,v,.145,.145,.145,'#ffd392',glow)
      prev=[px,h,v]
    }
  }
  if(arch) light(...P(0,3,2),'#ffd398',5)
}

// A copper-green landmark seen across the harbor from the southern promenade.
function liberty({b,beam,tree,bench,light,stripe}) {
  const x=-48,z=12
  const p=(u,y,v,...args)=>b(x+u,y,z+v,...args)
  stripe(x,z,9,9,'#abbdba')
  p(0,.36,0,5,.72,5,'#9d7567',solid)
  p(0,1.68,0,3.43,2.15,3.43,'#c39b80',solid)
  for(const i of sides) {
    for(let j=-1;j<2;j++) {
      p(i*1.73,1.68,j*.86,.075,.69,.37,iron)
      p(j*.86,1.68,i*1.73,.37,.69,.075,iron)
    }
  }
  p(0,2.89,0,3.9,.36,3.9,'#e1be91')
  p(0,3.13,0,3.45,.2,3.45,snow)
  // Copper drapery hangs in long folds from one hip to the pedestal.
  const soft={shape:'soft'}
  p(.08,5.5,0,2.1,4.9,1.6,'#2f8a78',soft)
  for(let i=0;i<14;i++) {
    const a=i*Math.PI/7+.1, u=Math.sin(a), v=Math.cos(a), deep=i%2?.92:1.04
    beam(x+u*1.36*deep,3.12,z+v*1.12*deep,x+.12+u*.86,7.95-.5*u,z+v*.62,i%2?.62:.78,
      ['#44a688','#349380','#4fb294'][i%3],soft)
  }
  beam(x-.72,5.6,z+1,x+.75,7.95,z+.8,.42,'#6bc3a4',soft)
  p(.15,8.27,0,2.56,1.3,1.42,mint,soft)
  p(.15,9.42,0,1.62,1.86,1.52,'#62c6a4',soft)
  // Calm lids, a straight nose and the smallest smile in the harbor.
  for(const i of sides) {
    p(.15+i*.33,9.42,.74,.26,.12,.09,pine,{shape:'oval'})
    p(.15+i*.33,9.53,.73,.36,.08,.12,mint,{shape:'soft',rz:-i*.12})
  }
  p(.15,9.27,.78,.17,.44,.24,mint,soft)
  p(.15,8.95,.74,.4,.09,.09,pine,{shape:'oval'})
  p(.15,9.98,0,1.92,.45,1.78,pine,soft)
  p(.15,10.24,0,2,.2,1.82,mint,soft)
  for(let i=-3;i<=3;i++) {
    const a=i*.46
    p(.15+Math.sin(a)*1.48,9.97+Math.cos(a)*1.48,0,1.1,.27,.27,mint,{rz:Math.PI/2-a,shape:'cone'})
    p(.15+.31*i*.74,10,.87,.12,.22,.09,lemon,glow)
  }
  beam(x+1.14,8.6,z,x+1.24,7.3,z+1.05,.78,mint,soft)
  p(1.28,8.12,1,1.07,1.84,.33,'#307c72',{rz:-.31})
  beam(x-.7,8.14,z,x-2.5,9.95,z,.98,'#369f81',soft)
  p(-2.34,10.7,0,.72,3,.74,'#63c29e',soft)
  p(-2.34,12.05,0,.79,.88,.79,pine)
  p(-2.34,12.54,0,1.63,.3,1.63,mint,soft)
  p(-2.34,12.89,0,1.2,.5,1.2,gold,soft)
  p(-2.34,13.75,0,1.6,.8,.9,'#ffa533',{glow:true,shape:'lock',rz:Math.PI/2})
  p(-2.29,13.75,.1,1.1,.45,.62,lemon,{glow:true,shape:'lock',rz:Math.PI/2-.22})
  light(x+2,7,z+3,'#4cfecd',9)
  bench(x,16.3,-1)
  tree(-51,16,3.5)
}

function staten({b,sign,stripe,tree,lamp,light,kiosk,garland,bench,cab,world}) {
  const {x,z,w,d}=world.golf
  const purple='#7e3d8d', pink='#ff509d', ink='#27213f', lime='#93ffb0'
  stripe(x,z,w+.35,d+.35,purple)
  stripe(x,z,w,d,'#298176',.007)
  // Street art wall, amplifier stacks, two old guitars and a checkerboard trim.
  b(x,1.86,z-9.6,25.2,3.72,.71,ink,solid)
  for(const i of sides) b(x+i*9.55,3.76,z-9.6,6.2,.13,.83,snow)
  b(x,4.26,z-9.57,12.7,1.86,.49,ink)
  b(x,4.26,z-9.29,12.56,1.73,.11,pink,glow)
  sign(x,4.26,z-9.22,12.23,1.43,'PUNK ROCK MINI GOLF',pink,ink)
  for(let i=-28;i<=28;i++) {
    b(x+i*.44,.6,z-9.19,.44,.44,.19,i%2?cream:ink)
    b(x+i*.44,1.04,z-9.19,.44,.44,.19,i%2?ink:cream)
  }
  for(let i=-10;i<=10;i++) {
    const hh=.23+1.72*(1+Math.sin(i*2.05))*.43
    b(x+i*.54,2.42,z-9.19,.22,hh,.125,i%3?pink:lime,glow)
  }
  for(const i of sides) {
    const xx=x+10.13*i
    for(const j of sides) {
      b(xx+j*.44,1.67,z-9.21,.88,.93,.24,pink)
      b(xx+j*.36,2.32,z-9.19,.57,.76,.31,pink)
      b(xx+j*.23,1.63,z-9.045,.13,.13,.15,ink)
    }
    b(xx,2,z-9.085,1.32,.45,.16,pink)
    b(xx,3.53,z-9.03,.38,3.61,.28,lime,glow)
    b(xx,1.98,z-9,.67,.53,.11,ink)
    b(xx,4.94,z-9.01,.52,1.17,.265,purple)
    for(let j=0;j<7;j++) b(xx,2.56+j*.25,z-8.89,.4,.07,.09,ink)
    for(let j=0;j<3;j++) b(xx,4.68+j*.29,z-9.01,.72,.115,.2,lemon)
    for(let j=0;j<4;j++) {
      const zz=z+8-j*4.8
      b(x+i*13,.62,zz,1.14,1.24,1.1,ink,solid)
      b(x+i*13,.55,zz+.57,.83,.83,.05,purple,{rz:.785})
      b(x+i*13,.56,zz+.6,.43,.43,.05,iron,{rz:.785})
      b(x+i*13,1.08,zz+.56,.76,.06,.065,pink,glow)
      // Snow on the amplifier, brass corners and all four knobs at eleven.
      b(x+i*13,1.29,zz,1.18,.1,1.14,snow)
      for(let k=0;k<4;k++) b(x+i*13-.3+k*.2,1.18,zz+.57,.1,.1,.07,gold,{shape:'oval'})
      for(const s of sides) b(x+i*13+s*.53,.1,zz+.52,.14,.2,.12,gold)
    }
    for(let j=0;j<2;j++) {
      const zz=z+8-j*16
      lamp(x+i*13,zz-1.5,3.6)
      light(x+i*12,3,zz,i<0?pink:lime)
    }
    garland(x+i*13,3,42,x+i*13,3,57.5,.72,20,[pink,pink,lime])
  }
  light(x,3,43,pink,7)
  kiosk(-68,64,'PICKS & PUTTS',purple,ink)
  kiosk(-47,66,'FRIES',pink,ink)
  lamp(-59,64,3.8,true)
  lamp(-39,61)
  bench(-58,68,-1)
  bench(-54,68,-1)
  // Open waterfront on the east side for large player builds.
  cab(-36,38)
  for(let i=0;i<7;i++) tree(-75+i*1.22,38+3*i,4+i%4)
  for(let i=0;i<4;i++) tree(-18-3*i,66+i%2,4+i%3)
}

function east({world,b,prop,tree,lamp,kiosk,garland,stripe,bench,cab,sign,snowman,light}) {
  // Queens Plaza, a yard left clear for building and an elevated 7 train.
  for(let i=0;i<7;i++) {
    const t=i*8-32
    b(52,2.4,t,.47,4.8,.72,iron,solid)
    b(52,4.23,t,3.8,.59,.58,iron)
    for(const side of sides) b(52+side,3.69,t,.23,2,.32,iron,{rz:-side*.81})
  }
  // A borough that says so. Nothing here is solid, and it faces the camera.
  const welcome=(x,z,name,line,ink,board,lift=0)=>{
    for(const s of sides) {
      b(x+s*2.05,.95+lift/2,z-.09,.15,1.9+lift,.15,iron)
      b(x+s*2.05,3.17+lift,z,.2,.2,.2,'#fff0b8',glow)
    }
    b(x,2.27+lift,z,4.5,1.56,.14,board)
    b(x,3.09+lift,z,4.62,.12,.3,snow)
    b(x,1.46+lift,z,4.56,.07,.2,gold)
    sign(x,2.5+lift,z+.1,4.1,.86,name,ink,board)
    sign(x,1.8+lift,z+.1,3.6,.34,line,cream,board)
  }
  b(52,4.57,-7,3.84,.39,56,'#637f9e')
  for(const i of sides) {
    b(52+i*.77,4.88,-7,.15,.22,56,iron)
    b(52+i*1.84,4.47,-7,.09,.08,56,'#b394fe',glow)
  }
  // The 7. It comes in, waits, and leaves, on the line that SnazMotion.cpp
  // runs it along. The viaduct reaches from -35 to 21 and the three cars are
  // 26.7 metres long, so neither end ever leaves the track.
  const rides={group:'seven'}
  world.groups.push({id:'seven',x:52,y:4.99,z:-4,axis:'path',speed:5,rails:true,
    path:[[52,-4],[52,6],[52,-4],[52,-18]],waits:[5,6,5,6]})
  for(let i=0;i<3;i++) {
    const z=-13+i*9
    b(52,6.18,z,3,2.35,8.7,'#a5b7ca',rides)
    b(52,7.42,z,3.02,.13,8.71,snow,rides)
    b(52,6.49,z,3.02,.99,8.75,iron,rides)
    b(52,5.83,z,3.04,.24,8.738,'#925acc',rides)
    for(const j of sides) {
      for(let k=-3;k<=3;k++) b(52+j*1.52,6.51,z+k*1.13,.05,.71,.91,k===0?iron:lemon,{...glow,...rides})
      for(const p of marquee({x:52+j*1.54,y:6.51,z,w:.92,h:.86,text:'7',color:cream,bg:'#9928dd',ry:j*Math.PI/2}))
        b(p.x,p.y,p.z,p.w,p.h,p.d,p.color,{...rides,ry:p.ry,glow:!!p.glow})
      b(52+j*.72,6.51,z+4.38,1,.77,.03,'#6798bf',rides)
      b(52+j*1.08,5.46,z+4.37,.29,.19,.06,lemon,{...glow,...rides})
    }
  }
  stripe(60,-6,5.8,54,'#647698')
  stripe(59,-28,20,5.8,'#647698',.005)
  for(let i=-32;i<=19;i+=3) stripe(60,i,.09,1.54,lemon,.011)
  for(let i=0;i<6;i++) {
    lamp(56.4,16-i*8)
    if(i%2===0) tree(75.8,13-8*i,5.54)
  }
  cab(72,-33)
  kiosk(67,-17,'HOT KNISH','#197b9a')
  kiosk(72,-17,'CHESTNUTS','#c84448')
  bench(66,-21)
  bench(71,-21)
  lamp(64.2,-23,3.5,true)
  light(65,2.8,-18,'#ffaf6c',6)
  snowman(65,18,'#974284')
  welcome(69,-9.9,'QUEENS','PLENTY OF ROOM','#ffd34d','#7b3f98',.65)
  // Somebody with two cats was here before her.
  prop('snow-cats',71.3,0,15.6,.5)
  // The Bronx. Keep the return turn clear on the south side of the market.
  kiosk(17,-88,'PASTELITOS','#cf4448')
  kiosk(21,-88,'ABUELA’S','#187b76')
  kiosk(25,-88,'CAFÉ','#813d72')
  kiosk(29,-88,'COQUITO','#038389')
  garland(15,4,-87,31,4,-87,.83,24)
  for(const x of [15,31]) lamp(x,-87,4,true)
  light(23,3,-85,'#ffca87',8)
  bench(25,-79,-1)
  for(let i=0;i<3;i++) tree(34+i*3,-87+i*.85,i+4)
  snowman(39,-81)
  welcome(23,-89.25,'THE BRONX','BRING A COAT','#7ff0d0','#1f5f63',2.35)
}
