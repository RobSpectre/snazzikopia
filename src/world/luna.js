// The 36 rides west of Coney Island Cyclone. The entries in each row run west
// to east. Keep their order stable so a saved stamp still names the same ride.
// Inventory from lunaparknyc.com/attractions/{rides,games,dining,shops}/.
import { iron, gold, cream, lemon, snow, solid, sides, glow } from './kit.js'

const sea = '#11617a', blue = '#3082cd', berry = '#cc2853', violet = '#7545b1'
const dark = '#242440', pink = '#ff69a5', mango = '#ff852e', jade = '#13ab99'
const sky = '#67e4ff', lime = '#aff96b', mint = '#70fcd3', cocoa = '#844135'
const rainbow = [berry,mango,gold,jade,blue,violet]
const tau = 2*Math.PI
// beam() points local X from one mounting point to the other. Keep flat
// decking, cross ties and wooden trestles rectangular under the round rails.
const tube = {shape:'tube'}, neon = {shape:'tube',glow:true}
const cap = {shape:'oval'}, bulb = {shape:'oval',glow:true}

// Display name, car style, mechanism, paint, bulb colour and angular speed
// (metres/second for track cars).
const rides = [
  ['Sky Chaser','zip',rail,sea,lime,4.2],
  ['Zenobio','blade',wheel,berry,lemon,.94],
  ['Sling Shot','sling',tower,violet,pink,1.88],
  ['Thunderbolt','bolt',rail,mango,lemon,6.5],
  ['Astro Tower','astro',tower,blue,sky,1.49],
  ['Electric Eden Raceway','kart',rail,jade,lime,5.7],

  ['Clockworkz','clock',wheel,violet,gold,.71],
  ['Atlantic Aviator','biplane',roundabout,blue,lemon,.98],
  ['Steeplechase','horse',rail,berry,cream,5.2],
  ['Luna 360','moon',pendulum,sea,sky,1.25],
  ['Brooklyn Flyer','flyer',roundabout,berry,lemon,1.16],
  ['Soarin’ Eagle','eagle',rail,violet,sky,5.6],

  ['Leti’s Treasure','log',rail,sea,mint,3.6],
  ['Tony’s Express','train',rail,berry,lemon,4.6],
  ['Coney Clipper','pirate',pendulum,cocoa,gold,.88],
  ['Endeavor','sun',wheel,mango,lemon,.75],
  ['The Tickler','tickle',rail,jade,pink,4.5],
  ['Electro Spin','disk',pendulum,violet,lime,1.38],

  ['Coney Tower','balloon',tower,berry,lemon,1.08],
  ['Sky Tykes','ropes',rail,jade,lemon,2.45],
  ['Circus Coaster','circus',rail,berry,pink,3.8],
  ['Lynn’s Trapeze','trapeze',roundabout,violet,lemon,.73],
  ['Coney Island Hang Glider','glider',roundabout,sea,sky,.87],
  ['WindstarZ','kite',roundabout,jade,lime,.9],

  ['Grand Prix','race',rail,blue,lemon,3.9],
  ['Mini Mouse','mini',rail,violet,pink,3.1],
  ['Magic Bikes','cycle',roundabout,blue,mint,.69],
  ['Rainbowheel','rainbow',wheel,berry,sky,.37],
  ['Seaside Swing','bench',pendulum,jade,lemon,.81],
  ['Fire Patrol','truck',roundabout,berry,sky,.68],

  ['B&B Carousell','horses',roundabout,berry,gold,.46],
  ['Circus Candy','candy',roundabout,violet,pink,.58],
  ['Brooklyn Barge','tug',pendulum,blue,lemon,.91],
  ['Tea Party','china',roundabout,jade,pink,.6],
  ['Convoy','roadster',rail,mango,mint,2.6],
  ['Speed Boat','boat',roundabout,sea,sky,.76]
]
const games = [
  'Pyramid Smash Trade-Up','Warpzone Retro Darkade','Fried Frogs','Water Racer',
  'Whac A Mole','Whopper Waters','Luna Arcade','Hot Shots','3 Point Challenge',
  'Stinky Feet','Tube Dash Splash','Lobster Pot','Ring Toss','Pyramid Smash','Basketball EXTREME'
]
const food = ['Urban Legend','Sweet Dreams','Moonstruck','Flywheel Bar & Grill',
  'Coney’s Cones','Salt & Sizzle','Half Moon Food Court','Al Cavallino']
const shops = ['Last Stop Coney Island','Cyclone Shop']

export function lunaPark(kit) {
  const {world,b,stripe,sign,light} = kit
  world.attractions ??= []
  // Amber east-west lanes cross the sea-green paths to the boardwalk.
  stripe(116,32,66,62,'#82768a',.019)
  for(let row=0;row<6;row++) {
    const z=9+8*row
    stripe(116,z,65.8,2,'#67576c',.023)
    for(const s of sides) stripe(116,z+s*.91,65.8,.066,gold,.025)
    for(let i=0;i<6;i++) {
      const x=88.5+11*i
      stripe(x,z,8.85,1.66,'#453b57',.027)
      for(const s of sides) {
        b(x+s*3.8,.031,z,.36,.012,.36,row%2?mint:lemon,{ry:.785,glow:true})
        stripe(x+s*2.86,z,1.1,.066,cream,.029)
      }
    }
  }
  for(let i=0;i<5;i++) {
    const x=94+i*11
    stripe(x,25,1.3,47.9,sea,.042)
    for(const s of sides) stripe(x+s*.6,25,.08,47.9,mint,.046)
  }
  for(const [i,[name,type,build,paint,lit,speed]] of rides.entries()) {
    const x=88.5+11*(i%6), z=5+8*Math.floor(i/6)
    const id='luna_'+type
    const moving={group:id}, bright={group:id,glow:true}
    const attraction={name,kind:'ride',x,y:0,z:z+4,group:id}
    const group=(axis,y,u=x,v=z)=>world.groups.push({id,x:u,y,z:v,axis,speed})
    const board=(u,y,v)=>{attraction.seat={x:u,y,z:v}}
    const w=build===rail || build===wheel ? 8.9 : build===roundabout ? 6.35 : 7.55
    b(x,.135,z,w,.27,5.88,dark,solid)
    b(x,.29,z,w+.02,.08,5.9,type==='log'||type==='boat'?sea:paint)
    b(x,.35,z,w-.11,.04,5.76,type==='log'||type==='boat'?'#3cb9cf':'#454160')
    for(const s of sides) {
      b(x+s*(w/2-.15),.42,z,.12,.1,5.77,lit,glow)
      b(x+s*2.63,.69,z+2.86,.15,.85,.14,gold)
      b(x+s*2.63,1.21,z+2.86,.23,.23,.24,lit,bulb)
      // Low fluted rails bracket the entrance without covering the car.
      if(w>7) {
        b(x+s*(w/4+1.26),.72,z+2.9,w/2-2.58,.08,.1,gold,tube)
        for(let k=0;k<4;k++) {
          const u=x+s*(2.75+(w/2-2.89)*(k+1)/4)
          b(u,.46,z+2.9,.09,.54,.13,paint)
          b(u,.83,z+2.9,.11,.14,.13,k%2?lit:cream,bulb)
        }
      }
    }
    b(x,.89,z+2.9,5.21,.82,.19,paint)
    b(x,1.34,z+2.9,5.22,.09,.19,snow)
    sign(x,.89,z+3.01,5.06,.69,name,lit,dark)
    build({...kit,x,z,id,group,board,type,paint,lit,moving,bright,speed,attraction})
    world.attractions.push(attraction)
  }
  // At the midway the taller prize booths are behind the food carts.
  stripe(116,56.6,65.8,12.6,'#9d655f',.024)
  for(let i=0;i<126;i++) {
    stripe(83.5+i*.52,56.6,.49,12.55,['#b57a61','#c48866','#d39068'][i%3],.028)
  }
  for(const z of [50.7,56.35,62.42]) stripe(116,z,65.8,.12,cream,.03)
  let index=0
  for(const [kind,list] of [['game',games],['food',food],['shop',shops]]) {
    for(const [i,name] of list.entries()) {
      const back=index<13, x=93.55+4.42*(index%13)+(back?0:2.21), z=back?53.25:59.25
      booth(kit,x,z,kind,i,name,rainbow[(index*5)%6])
      world.attractions.push({name,kind,x,y:0,z:z+2.12,group:''})
      ++index
    }
  }
  gate(kit)
  for(const [x,z,color] of [[99,9,sky],[132,17,pink],[88,25,mint],[121,33,pink],
    [143,41,lemon],[110,49,pink],[101,56,sky],[129,56,lemon]]) light(x,2.25,z,color,5.7)
}

// A local frame for vehicle detail. Origin is the top of the floor, long
// direction along local X, depth towards guests on the promenade.
function frame(b,group,x,y,z,angle=0) {
  const c=Math.cos(angle),s=Math.sin(angle)
  return (u,v,t,w,h,d,color,props)=>b(x+c*u+s*t,y+v,z-s*u+c*t,w,h,d,color,{group,ry:angle,...props})
}

function horse(p,coat) {
  p(0,.12,0,1.03,.31,.52,coat)
  p(0,.29,0,.62,.13,.58,berry)
  p(.56,.4,0,.27,.61,.39,coat,{rz:-.25})
  p(.77,.72,0,.55,.32,.38,coat)
  p(.47,.73,0,.14,.33,.4,cocoa)
  p(-.63,.03,0,.17,.58,.19,cocoa,{rz:-.42})
  for(const s of sides) {
    p(.69,.76,.2*s,.08,.08,.036,dark)
    p(.65,.94,.115*s,.11,.19,.11,coat)
    p(.4*s,-.2,0,.15,.46,.31,coat,{rz:s*.4})
    p(.5*s,-.42,0,.19,.13,.32,gold)
  }
}

// Elliptical and rounded rectangular paths share the same points for track
// geometry and runtime motion. Last-to-first closes the route without a pause.
function rail(k) {
  const {b,beam,board,group,x,z,id,paint,lit,type,attraction}=k
  const road=['race','kart','roadster'].includes(type)
  const ropes=type==='zip'||type==='ropes',flume=type==='log'
  const height={bolt:6.3,eagle:4.6,log:3.6,train:3.45,tickle:3.05,horse:2.8,circus:2.56,mini:1.68}[type]
  const n=ropes?12:26
  const path=Array.from({length:n},(_,i)=>{
    const a=tau*i/n, u=Math.sin(a),v=Math.cos(a)
    const radius=road||type==='tickle' ? 1-.21*Math.sin(3*a)**2 : 1
    const lift=(1-v)/2
    const crest=type==='bolt' ? Math.exp(-((a-3.78)**2)/.39)+.53*Math.exp(-((a-2.24)**2)/.33)
      : type==='log' ? Math.exp(-((a-3.55)**2)/.56) : .75+.25*Math.cos(3*a+.9)
    const y=road?.49:ropes?(type==='zip'?3.8:1.55)+lift*(type==='zip'?2.3:.8):.86+height*crest*lift
    return {x:x+3.46*u*radius,y,z:z+1.93*v*radius}
  })
  attraction.circuit=path
  const start=path[0]
  group('shuttle',start.y,start.x,start.z)
  for(const [i,p] of path.entries()) {
    const q=path[(i+1)%n],a=tau*i/n
    const {x:u,y:h,z:t}=p
    if(ropes) {
      // Hanging planks, belay cables, timber pylons and glowing safety beacons.
      beam(u,h+2.35,t,q.x,q.y+2.35,q.z,.07,lit,neon)
      beam(u,h-.09,t,q.x,q.y-.09,q.z,.09,dark,tube)
      for(let j=0;j<4;j++) {
        const f=j/4
        b(u+(q.x-u)*f,h+(q.y-h)*f-.17,t+(q.z-t)*f,.25,.09,.68,j%2?gold:cocoa,{ry:a})
      }
      const xx=u+Math.sin(a)*.76,zz=t+Math.cos(a)*.76
      b(xx,(h+2.74)/2,zz,.17,h+2.74,.17,cocoa)
      beam(xx,h+2.47,zz,u,h+2.37,t,.12,paint)
      b(xx,h+2.81,zz,.24,.23,.24,lit,bulb)
      beam(xx,h-.15,zz,u,h-.25,t,.15,paint)
      continue
    }
    if(road||flume) {
      const run=Math.hypot(q.x-u,q.z-t)
      const rot={ry:Math.atan2(t-q.z,q.x-u),rz:Math.atan2(q.y-h,run)}
      b((u+q.x)/2,(h+q.y)/2-.008+.006*(i%2),(t+q.z)/2,Math.hypot(run,q.y-h)+.12,.1,1.12,
        flume?'#62badd':'#485062',rot)
      for(const s of sides) {
        const a2=a+tau/n,dx=Math.sin(a)*s*.56,dz=Math.cos(a)*s*.56
        beam(u+dx,h+.01,t+dz,q.x+Math.sin(a2)*s*.56,q.y+.01,q.z+Math.cos(a2)*s*.56,
          .15,flume?cocoa:i%2?cream:berry)
      }
      if(road && i%2===0) b(u,h+.059,t,.24,.025,.06,lemon,{ry:a})
    } else {
      b(u,h-.1,t,.13,.15,1.09,cream,{ry:a})
      for(const s of sides) {
        const offset=s*.38
        beam(u+offset*Math.sin(a),h,t+offset*Math.cos(a),
          q.x+offset*Math.sin(a+tau/n),q.y,q.z+offset*Math.cos(a+tau/n),.135,paint,tube)
      }
    }
    if(!road) {
      // Keep the illuminated trestles to the outside of the track. On the
      // steep drops a centre support would poke through the passing car.
      const xx=u+.55*Math.sin(a),zz=t+.55*Math.cos(a)
      b(xx,h+.12,zz,.145,.18,.145,i%2?lit:cream,bulb)
      if(i%2) continue
      b(xx,h/2,zz,.14,h,.14,flume?cocoa:cream)
      const r=path[(i+2)%n]
      const end=a+2*tau/n,ex=r.x+.55*Math.sin(end),ez=r.z+.55*Math.cos(end)
      beam(xx,.38,zz,ex,r.y-.17,ez,.085,flume?cocoa:paint)
      if(h>2) beam(xx,h-.19,zz,ex,.38,ez,.085,cream)
    }
  }
  const {x:u,y:h,z:v}=start
  const rise=type==='bolt'?.52:type==='tickle'?.12:0
  const floor=h+(ropes?.04:road?.31:.35)+rise,p=frame(b,id,u,floor,v)
  if(rise) {
    p(0,-.2-rise/2,0,.87,rise,.89,dark)
    for(const s of sides) {
      p(0,-.19-rise/2,s*.46,.53,.095,.06,lit,glow)
      p(s*.38,-.26-rise,0,.18,.19,1.06,gold)
    }
  }
  p(0,-.1,0,1.48,.2,.98,flume?cocoa:paint)
  p(0,.018,0,1.17,.036,.82,dark)
  board(u,floor+.036,v)
  if(type==='horse') {
    horse(p,cream)
    board(u,floor+.36,v)
  } else if(ropes) {
    for(const s of sides) p(s*.54,1.13,0,.068,2.24,.07,gold)
    p(0,2.24,0,1.23,.13,.23,paint)
    p(0,2.32,0,.29,.12,.24,lit,bulb)
  } else {
    p(-.58,.28,0,.18,.64,.95,flume?cocoa:dark)
    for(const s of sides) {
      p(0,.15,s*.45,1.43,.31,.1,flume?cocoa:paint)
      p(.68,.16,s*.33,.16,.14,.15,lit,bulb)
      if(road) for(const j of sides) {
        p(.49*j,-.09,s*.49,.33,.4,.18,dark,cap)
        p(.49*j,-.09,s*.59,.22,.2,.06,cream,cap)
      }
      if(type==='eagle') p(-.08,.18,s*.72,.68,.09,.63,cream)
      if(type==='mini') p(.59,.55,s*.32,.23,.28,.24,pink)
      if(type==='circus') p(.52,.32,s*.28,.18,.53,.13,gold)
    }
    p(.63,.17,0,.27,.38,.88,flume?cocoa:paint)
    if(type==='train'||type==='roadster') {
      p(.69,.48,0,.41,.41,.7,dark)
      if(type==='train') {
        p(.71,.81,0,.21,.42,.23,cocoa)
        p(.71,1.04,0,.31,.14,.31,gold)
      }
    }
    if(type==='tickle'||type==='bolt') p(-.73,.39,0,.19,.13,1.36,lit,glow)
  }
  if(road) {
    for(const s of sides) {
      b(x+s*1.14,1.28,z,.11,2.14,.11,cream)
      for(let a=0;a<4;a++) for(let j=0;j<3;j++)
        b(x+s*(1.27+a*.19),2.17-j*.19,z,.19,.19,.08,(a+j)%2?cream:dark)
    }
  }
  // A bank of countdown lights distinguishes the kart circuit at night.
  if(type==='kart') {
    b(x,1.97,z,2.33,.69,.27,dark)
    for(let i=-1;i<=1;i++) b(x+i*.67,1.97,z+.16,.39,.39,.11,[berry,lemon,lime][i+1],bulb)
  }
  if(flume) for(let i=0;i<17;i++) {
    const a=i*tau/17
    b(x+Math.sin(a)*2.52,.51+.19*Math.sin(3*a)**2,z+Math.cos(a)*1.26,
      .19,.38,.22,i%3?snow:sky,{rz:.51*Math.cos(a)})
  }
}

// Z-axis wheels carry their gondolas on independent, counter-rotating pins.
function wheel({world,b,beam,board,group,x,z,id,paint,lit,type,moving,bright,speed,attraction}) {
  const spoke={...moving,...tube}, strip={...bright,...tube}, lamp={...bright,...bulb}
  const n={blade:2,clock:4,rainbow:6,sun:8}[type]
  const radius=type==='blade'?3.71:type==='sun'?3.05:3.28
  const y=radius+1.43
  group('z',y)
  for(const s of sides) {
    beam(x+s*2.5,.37,z-1.29,x,y,z-1.29,.39,paint,tube)
    beam(x+s*2.5,.37,z-1.07,x,y,z-1.07,.086,lit,neon)
    beam(x+s*2.5,.37,z+1.55,x,y,z+1.55,.23,dark,tube)
    for(let j=1;j<7;j++) b(x+s*2.5*j/7,y-(y-.37)*j/7,z+1.7,.13,.13,.1,lit,bulb)
  }
  b(x,y,z,.28,.28,3.24,iron)
  b(x,y,z+1.72,1.11,1.11,.16,paint,{rz:.785})
  b(x,y,z+1.85,.56,.56,.12,lit,bulb)
  if(type==='clock') {
    b(x,y,z+1.94,1.19,1.19,.18,dark,cap)
    for(let i=0;i<12;i++) {
      const a=tau*i/12
      b(x+.51*Math.sin(a),y+.51*Math.cos(a),z+2.06,.085,.14,.12,gold,{rz:-a,glow:true})
    }
    beam(x,y,z+2.17,x-.22,y+.17,z+2.17,.08,cream,neon)
    beam(x,y,z+2.17,x+.32,y+.23,z+2.17,.065,mint,neon)
  }
  const pt=(a,r,d)=>[x+r*Math.sin(a),y-r*Math.cos(a),z+d]
  for(let i=0;i<n;i++) {
    const a=i*tau/n,next=(i+1)*tau/n
    const c=type==='rainbow'?rainbow[i]:i%2?paint:berry
    const [u,v]=pt(a,radius,0)
    const car=id+'_car'+i
    world.groups.push({id:car,parent:id,x:u,y:v,z,axis:'z',speed:-speed})
    if(!i) {
      attraction.group=car
      board(u,v-.4,z)
    }
    beam(x,y,z-.91,...pt(a,radius,-.91),n===2?.44:.23,paint,spoke)
    beam(x,y,z-.75,...pt(a,radius,-.75),.09,lit,strip)
    if(n>2) {
      for(const r of [radius,radius*.76])
        beam(...pt(a,r,-.91),...pt(next,r,-.91),.11,r===radius?paint:cream,spoke)
      beam(...pt(a,radius,-.91),...pt(next,radius*.76,-.91),.075,gold,spoke)
      for(let j=0;j<6;j++) {
        const f=j/6
        b(u+(x+radius*Math.sin(next)-u)*f,v+(y-radius*Math.cos(next)-v)*f,z-.79,
          .12,.13,.12,j%2?lit:cream,lamp)
      }
    }
    if(type==='clock') {
      for(let j=0;j<4;j++) {
        const t=a+j*tau/16
        b(...pt(t,1.26,-.55),.27,.46,.22,gold,{...moving,rz:t})
        b(...pt(t,.89,-.56),.47,.37,.16,cream,{...moving,rz:t})
      }
    }
    if(type==='blade') {
      for(let j=0;j<11;j++) b(...pt(a,.61+.29*j,-.62),.21,.13,.13,j%2?lit:pink,lamp)
      b(...pt(a,radius,-.9),1.5,.51,.22,berry,{...moving,rz:a})
    }
    const p=frame(b,car,u,v,z)
    p(0,0,-.62,.19,.22,.74,iron)
    p(0,-.55,0,1.55,.3,1.17,c)
    p(0,-.25,-.52,1.5,.53,.14,dark)
    p(0,-.11,.57,1.56,.07,.11,lit,glow)
    for(const s of sides) {
      p(s*.7,-.27,0,.14,.33,1.14,c)
      if(type==='rainbow') {
        p(s*.68,.51,0,.062,1.67,.071,gold)
        p(s*.49,1.76,0,.45,.91,1.01,c)
      }
    }
    if(type==='rainbow') {
      p(0,1.48,0,1.06,.37,.92,cream)
      p(0,1.92,0,.53,1.26,1.08,c)
      p(0,2.27,0,1.14,.3,.84,lit,glow)
    }
  }
}

function tower({b,beam,x,z,id,paint,lit,type,group,board}) {
  const sling=type==='sling'
  const y=type==='astro'?9.4:8.35
  group('lift',0)
  const span=sling?2.6:.56
  for(const s of sides) {
    for(const t of sides) b(x+s*span,y/2,z+t*.36,.21,y,.23,paint)
    b(x+s*span,y/2,z+.5,.095,y,.067,lit,glow)
    for(let i=0;i<10;i++) {
      const h=.29+i*(y-.39)/10
      beam(x+span*s,h,z-.35,x+span*s,h+.76,z+.35,.105,gold,tube)
      b(x+s*span,h,z,.29,.14,.92,i%2?cream:paint)
      if(!sling) beam(x+span*s,h,z-.34,x-span*s,h+.73,z-.34,.079,cream,tube)
    }
    b(x+s*span,y,z,.54,.59,1.06,paint)
    b(x+s*span,y+.46,z,.29,.38,.38,lit,bulb)
    if(sling) {
      // The spindles slide up the rails beside the launch pod.
      const cable={group:id}
      b(x+s*span,2.38,z,.42,.47,1.03,cream,cable)
      beam(x+s*span,2.38,z,x+s*1.21,1.12,z,.12,gold,{...cable,...tube})
    }
  }
  if(!sling) {
    const balloon=type==='balloon'
    for(let i=0;i<12;i++) {
      const a=tau*i/12
      b(x+Math.sin(a)*.96,y-.33,z+Math.cos(a)*.96,.49,.65,.23,i%2?paint:cream,{ry:a})
      b(x+Math.sin(a)*1.08,y-.47,z+Math.cos(a)*1.08,.145,.14,.12,lit,bulb)
      if(balloon) {
        beam(x+Math.sin(a)*.62,y,z+Math.cos(a)*.62,
          x+Math.sin(a)*1.31,y+1.49,z+Math.cos(a)*1.31,.34,i%2?cream:berry)
        beam(x+Math.sin(a)*1.31,y+1.49,z+Math.cos(a)*1.31,
          x+Math.sin(a)*.36,y+2.46,z+Math.cos(a)*.36,.39,i%2?cream:berry)
      }
    }
    b(x,y+1,z,.18,2,.18,cream)
    b(x,y+(balloon?2.55:1.81),z,.82,.82,.5,lit,{rz:.785,glow:true})
  }
  const v=sling?z:z+1.14,p=frame(b,id,x,.89,v)
  p(0,-.14,0,2.73,.28,1.21,paint)
  p(0,-.04,.61,2.67,.11,.09,lit,glow)
  p(0,.44,-.53,2.65,.98,.19,dark)
  p(0,.46,.53,2.74,.1,.09,gold,tube)
  for(const s of sides) {
    p(s*1.29,.26,0,.18,.49,1.14,paint)
    p(s*.49,.18,0,.09,.34,1.03,gold)
    if(sling) {
      p(s*1.29,1.14,0,.16,1.86,.16,berry)
      p(s*.67,2.13,0,1.39,.16,.16,lit,neon)
    }
  }
  board(x,.89,v)
}

function pendulum({b,beam,group,board,x,z,id,paint,type,lit,moving,bright}) {
  const boat=type==='pirate'||type==='tug',y=type==='pirate'?4.45:3.98
  const w=boat?4.12:type==='bench'?2.72:3.43
  group('swing',y)
  for(const s of sides) {
    for(const t of sides) {
      beam(x+s*2.17,.37,z+t*1.58,x,y,z+t*1.58,.26,paint,tube)
      if(t===1) beam(x+s*2.17,.37,z+1.73,x,y,z+1.73,.082,lit,neon)
      beam(x,y,z+t*.83,x+s*w*.4,1.14,z+t*.83,.1,gold,{...moving,...tube})
    }
    b(x,y,z+s*1.58,.76,.76,.26,lit,{rz:.785,...bulb})
    b(x,y,z+s*1.75,.39,.39,.15,paint,cap)
  }
  b(x,y,z,.27,.27,3.4,iron)
  const floor=boat?1.39:1.15
  const p=frame(b,id,x,floor,z)
  p(0,-.18,0,w,.36,1.72,paint)
  p(0,-.44,0,w-.76,.18,1.3,dark)
  for(const s of sides) {
    p(0,-.21,s*.9,w,.12,.09,lit,neon)
    p(0,.25,s*.79,w,.13,.1,cream,tube)
    if(boat) {
      p(s*w*.5,.04,0,.48,.59,1.66,paint,{rz:s*.57})
      p(s*w*.5,.39,0,.54,.14,1.68,gold)
      p(0,-.36,s*.81,w-.26,.12,.13,cream)
      for(let j=-3;j<=3;j++) {
        p(.51*j,-.22,s*.96,.22,.22,.07,dark,cap)
        p(.51*j,-.22,s,.12,.12,.06,j%2?gold:cream,bulb)
      }
    }
  }
  for(let i=-3;i<=3;i++) p(i*w/7,.02,.78,.1,.52,.12,dark)
  if(type==='pirate') {
    p(-1.18,1.19,0,.12,2.46,.13,cocoa)
    for(let i=0;i<4;i++) p(-1.24-.09*i,1.96-i*.25,0,.31+.18*i,.25,.08,cream)
    p(-1.57,2.32,0,.77,.39,.08,dark)
    p(-1.58,2.32,.07,.22,.22,.08,snow,{rz:.78})
  } else if(type==='tug') {
    p(-1.12,.55,0,1.03,1.14,1.27,cream)
    p(-1.12,.82,.66,.79,.41,.1,sea)
    p(-1.12,1.18,0,1.23,.16,1.37,berry)
    p(-1.12,1.48,0,.39,.44,.38,dark)
  } else if(type==='bench') {
    p(0,.28,-.36,w,.52,.21,cream)
    p(0,.53,-.36,w,.08,.24,lit,glow)
  } else {
    for(let i=0;i<12;i++) {
      const a=i*tau/12
      p(1.44*Math.sin(a),.09,.96*Math.cos(a),.43,.32,.32,i%2?paint:dark,{ry:a})
      p(1.44*Math.sin(a),.29,.96*Math.cos(a),.28,.11,.24,lit,{ry:a,glow:true})
      if(type==='moon') b(x+Math.cos(a)*.68,y-.66+Math.sin(a)*.68,z-.88,.28,.28,.14,lit,{...bright,...bulb})
    }
  }
  board(x,floor,z)
}

function roundabout(k) {
  const {b,beam,board,group,x,z,id,paint,lit,type,moving,bright}=k
  const ornate=['horses','trapeze','candy'].includes(type)
  const swing=type==='trapeze'||type==='flyer'||type==='candy'
  const wing=['biplane','glider','kite','cycle'].includes(type)
  const n=swing?8:wing||type==='china'||type==='truck'?4:6
  const floor={flyer:4.8,trapeze:1.76,biplane:2.68,glider:1.95,kite:2.34,cycle:1.08}[type]??.85
  const top=floor+(ornate||swing?2.49:1.49),r=swing?2.44:2.04
  group('y',0)
  b(x,top/2,z,.65,top,.65,paint)
  for(let j=0;j<6;j++) b(x,.49+(top-.69)*j/6,z,.73,.18,.73,j%2?lit:gold,glow)
  b(x,top,z,1.38,.6,1.38,paint,{...moving,...cap})
  b(x,top+.43,z,.57,.36,.57,lit,{...bright,...bulb})
  const crown=frame(b,id,x,top+.57,z)
  if(type==='china') {
    crown(0,.47,0,1.21,.83,1.01,cream)
    crown(0,.91,0,.98,.12,.84,pink)
    crown(0,1.05,0,.24,.17,.24,gold)
    crown(.78,.49,0,.72,.26,.31,cream,{rz:.59})
    crown(-.89,.52,0,.18,.6,.24,gold)
    for(const s of sides) crown(-.75,.52+s*.27,0,.44,.13,.22,gold)
  } else if(type==='truck') {
    crown(0,.66,0,.78,1.39,.81,berry)
    crown(0,.91,0,1.32,.39,.41,berry)
    for(const s of sides) crown(s*.69,.91,0,.21,.49,.53,dark)
    crown(0,1.26,0,.99,.14,.9,cream)
    crown(0,1.53,0,.42,.38,.41,sky,glow)
  } else if(type==='boat') {
    crown(0,.83,0,.61,1.67,.6,cream)
    crown(0,.73,0,.65,.49,.64,berry)
    crown(0,1.69,0,1.16,.14,1.12,iron)
    crown(0,2.03,0,.71,.54,.72,lemon,glow)
    crown(0,2.37,0,.98,.16,.96,berry)
    crown(0,2.55,0,.5,.22,.52,berry)
  }
  if(ornate||swing) {
    for(let i=0;i<24;i++) {
      const a=tau*i/24,point=(d,h)=>[x+d*Math.sin(a),h,z+d*Math.cos(a)]
      const c=type==='candy'?rainbow[i%6]:i%2?cream:paint
      beam(...point(.23,top+.68),...point(2.4,top-.04),.35,c,moving)
      b(...point(1.82,top+.095),.62,.14,1.22,c,{...moving,ry:a})
      b(...point(2.4,top-.06),.66,.34,.26,c,{...moving,ry:a})
      b(...point(2.55,top-.09),.13,.13,.11,lit,{...bright,...bulb})
      if(type==='horses') {
        b(...point(2.48,.62),.69,.39,.57,paint,{...moving,ry:a})
        b(...point(2.48,.66),.21,.12,.66,lit,{...bright,ry:a})
      }
    }
    b(x,top+.93,z,.11,.81,.11,gold,moving)
    if(type==='candy') {
      for(let i=0;i<12;i++) {
        const a=tau*i/12
        crown(.39*Math.sin(a),1.04+.39*Math.cos(a),0,.22,.34,.21,i%2?pink:cream,{rz:-a,glow:true})
      }
      crown(0,1.04,0,.49,.49,.22,berry)
    } else b(x+.34,top+1.23,z,.7,.32,.09,berry,moving)
  }
  for(let i=0;i<n;i++) {
    const a=i*tau/n,u=x+r*Math.sin(a),v=z+r*Math.cos(a)
    const h=wing ? floor+Math.sin(a)*.47 : floor
    const p=frame(b,id,u,h,v,a)
    const c=i%2?rainbow[(i+2)%6]:paint
    if(!swing) beam(x,wing?top-.87:h-.23,z,u,h-.24,v,.19,gold,{...moving,...tube})
    p(0,-.1,0,swing?1.21:1.48,.2,.94,c)
    p(0,-.05,.47,1.14,.09,.08,lit,glow)
    if(swing) {
      p(0,.29,-.39,1.19,.57,.13,c)
      for(const s of sides) {
        p(s*.5,1.12,0,.047,2.37,.057,cream)
        p(s*.5,.24,0,.13,.31,.87,gold)
      }
      if(type==='candy') {
        p(0,.71,-.42,.74,.74,.14,pink,{rz:.785})
        p(0,.71,-.53,.4,.4,.13,cream)
      }
    } else if(type==='horses') {
      horse(p,i%2?cream:'#dc9151')
      p(-.6,1.19,0,.074,2.46,.08,gold)
    } else if(type==='china') {
      for(let j=0;j<8;j++) {
        const t=j*tau/8
        p(.62*Math.sin(t),.22,.62*Math.cos(t),.51,.54,.16,j%2?cream:pink,{ry:a+t})
        p(.64*Math.sin(t),.52,.64*Math.cos(t),.57,.095,.18,gold,{ry:a+t})
      }
      p(.93,.28,0,.43,.32,.1,cream)
      p(.92,.28,.07,.19,.14,.07,c)
    } else if(wing) {
      p(-.61,.27,0,.18,.66,.95,dark)
      p(.69,.16,0,.39,.31,.64,c)
      if(type==='biplane') {
        p(0,-.12,0,.41,.15,1.96,cream)
        p(.97,.21,0,.08,.82,.1,gold)
        p(-.82,.49,0,.22,.49,.2,berry)
      } else {
        for(const s of sides) {
          p(s*.49,1,0,.065,2,.08,gold)
          p(s*.39,2.06,0,.83,.16,1.64,s>0?cream:c,{rz:-s*.15})
        }
        if(type==='cycle') for(const s of sides) {
          p(s*.57,.22,.51,.42,.42,.14,dark,{rz:.78,...cap})
          p(s*.57,.22,.59,.22,.22,.13,lit,bulb)
        }
        if(type==='kite') p(-.72,1.96,0,.54,.21,.24,pink)
      }
    } else if(type==='truck') {
      p(0,.14,0,1.56,.28,.94,berry)
      p(-.54,.51,0,.42,.68,.94,berry)
      p(-.54,.76,.48,.34,.24,.08,sky)
      p(-.53,.97,0,.2,.26,.28,sky,glow)
      for(const s of sides) {
        p(.52*s,-.1,.46,.39,.4,.13,dark,cap)
        p(.52*s,-.1,.54,.17,.18,.07,cream,cap)
      }
    } else {
      p(.72,.09,0,.26,.29,.63,cream)
      for(const s of sides) p(0,.12,.43*s,1.43,.24,.13,c)
      p(-.62,.27,0,.19,.4,.76,cream)
    }
    if(i===0) board(u,h+(type==='horses'?.36:type==='truck'?.28:0),v)
  }
}

// Prize tables use an open front so the targets, plush toys and counters can
// be seen from a standing visitor's position and the overhead camera.
function booth({b,sign},x,z,kind,i,name,paint) {
  // Tile edges run through these rows. Each booth goes by the tile of its
  // middle, so no half of an awning and no bear stays behind in the air.
  const part=frame(b,undefined,x,0,z)
  const p=(u,y,v,w,h,d,color,props)=>part(u,y,v,w,h,d,color,
    {batch:[Math.floor(x/6),Math.floor(z/6),y>1.6||h>2?1:0].join(','),...props})
  const game=kind==='game',shop=kind==='shop'
  const lit=[lemon,pink,mint][i%3], top=game?3.27:2.89
  p(0,.47,0,3.72,.94,1.86,dark,solid)
  p(0,.56,.94,3.57,.59,.06,paint)
  p(0,.96,0,3.88,.11,2.02,cream)
  p(0,top/2,-.84,3.75,top,.17,shop?sea:dark)
  for(const s of sides) {
    p(1.78*s,top/2,.76,.16,top,.17,paint)
    p(1.78*s,1.94,.87,.074,1.69,.074,lit,glow)
    p(1.73*s,1.98,0,.18,2.04,1.63,paint)
    p(1.7*s,top+.36,.67,.17,.36,.18,gold)
    p(1.7*s,top+.66,.67,.29,.29,.29,lit,{rz:.785,glow:true})
  }
  for(let j=-5;j<=5;j++) {
    const c=j%2?paint:cream
    p(j*.357,top-.44,.05,.356,.18,2.32,c)
    p(j*.357,top-.58,1.16,.355,.21,.1,c)
    p(j*.357,top-.69,1.17,.16,.13,.085,j%2?lit:lemon,glow)
    p(j*.3,.54,.99,.14,.14,.04,j%2?lit:gold,{rz:.785,glow:true})
  }
  p(0,top-.01,.72,4.04,.77,.52,paint)
  p(0,top+.41,.7,4.07,.08,.57,snow)
  sign(x,top,z+1,3.93,.65,name,cream,dark)
  // Tiny prize bears on the top shelf, with a Santa hat on every third one.
  if(game) {
    for(const j of sides) {
      const u=j*.87,c=[gold,pink,mint][(i+j+1)%3]
      p(u,top+.62,.73,.41,.37,.33,c)
      p(u,top+.93,.73,.48,.37,.39,c)
      p(u,top+.86,.93,.23,.12,.06,cream)
      for(const s of sides) {
        p(u+s*.2,top+1.11,.73,.14,.18,.19,c,{rz:-s*.32})
        p(u+s*.1,top+.97,.94,.057,.069,.04,dark)
        p(u+s*.23,top+.66,.76,.15,.19,.18,c,{rz:s*.43})
      }
      if((i+j)%3===0) {
        p(u,top+1.12,.73,.54,.08,.42,snow)
        p(u,top+1.24,.73,.39,.17,.38,berry)
        p(u+.11,top+1.41,.73,.24,.19,.33,berry)
        p(u+.25,top+1.49,.73,.16,.16,.18,snow)
      }
    }
  }
  if(game) targets(p,i,paint)
  else if(shop) souvenirs(p,i)
  else treats(p,i,paint)
}

function targets(p,i,c) {
  if(i===0||i===13) {
    for(let row=0;row<3;row++) for(let col=0;col<3-row;col++) {
      const u=(col-1+row/2)*.61,v=1.24+row*.46
      p(u,v,0,.48,.42,.46,i===13?cream:berry)
      p(u,v,.24,.46,.16,.04,i===13?berry:gold)
    }
    for(const s of sides) p(s*1.24,1.23,.66,.32,.32,.31,lemon,{rz:.785})
  } else if(i===1||i===6) {
    for(let j=-1;j<=1;j++) {
      const c=[pink,mint,sky][j+1]
      p(j,1.69,-.18,.87,1.36,.76,violet)
      p(j,1.98,.21,.76,.59,.06,iron)
      p(j,2.34,.22,.77,.1,.08,c,glow)
      p(j,1.62,.38,.89,.14,.44,blue)
      p(j-.21,1.74,.46,.08,.18,.09,berry)
      for(let k=-1;k<=1;k++) p(j+k*.18,1.96+.11*((j+k)%2),.26,.13,.13,.07,c,glow)
    }
  } else if(i===7||i===8||i===14) {
    const n=i===8?3:i===7?2:1
    for(let j=0;j<n;j++) {
      const u=(j-(n-1)/2)*1.06
      p(u,2.04,-.65,.99,.76,.1,cream)
      p(u,1.99,-.58,.53,.39,.05,mango)
      p(u,1.99,-.54,.38,.27,.04,dark)
      p(u,1.81,-.18,.65,.07,.07,berry)
      for(const s of sides) {
        p(u+s*.31,1.81,-.38,.07,.07,.48,berry)
        p(u+s*.22,1.62,-.24,.05,.31,.05,snow)
      }
    }
    for(let j=-1;j<=1;j++) {
      p(j*.78,1.21,.62,.38,.38,.38,mango)
      p(j*.78,1.21,.82,.05,.36,.04,cocoa)
    }
  } else if(i===2||i===4||i===9) {
    // Frogs, moles and striped socks on the counter.
    for(let j=-2;j<=2;j++) {
      const u=j*.6,v=1.21+.16*(j%2===0)
      p(u,1.06,.08,.54,.09,.68,iron)
      p(u,v,.08,.39,.37,.44,i===2?jade:i===4?cocoa:cream)
      if(i===9) {
        p(u,v+.28,.08,.33,.46,.33,pink)
        p(u,v,.34,.35,.32,.3,berry)
      } else for(const s of sides) {
        p(u+s*.13,v+.17,.21,.12,.15,.14,cream)
        p(u+s*.13,v+.18,.29,.07,.08,.05,dark)
      }
    }
  } else if(i===11||i===12) {
    for(let j=-2;j<=2;j++) {
      const u=j*.57
      if(i===12) {
        p(u,1.34,.03,.19,.61,.19,j%2?jade:blue)
        p(u,1.72,.03,.11,.2,.11,gold)
        p(u,1.86,.03,.15,.08,.15,cream)
      }
      for(let k=0;k<6;k++) {
        const a=k*tau/6
        p(u+.19*Math.cos(a),1.18,.19*Math.sin(a),.09,i===11?.31:.07,.23,i===11?berry:lemon,{ry:-a})
      }
    }
  } else {
    for(let j=-1;j<=1;j++) {
      const color=[sky,pink,lemon][j+1]
      p(j,1.8,-.61,.61,1.56,.15,sea)
      p(j,1.83,-.47,.19,1.37,.16,color,glow)
      const v=1.93+j*.24
      if(i===10) {
        for(let k=0;k<8;k++) {
          const a=k*tau/8
          p(j+.23*Math.cos(a),v+.23*Math.sin(a),-.28,.15,.2,.14,k%2?berry:cream,{rz:a})
        }
      } else if(i===5) {
        p(j,v,-.32,.51,.52,.17,c)
        p(j,v,-.22,.27,.28,.08,cream)
        p(j,v,-.14,.13,.15,.09,berry)
      } else {
        p(j,v,-.32,.49,.23,.16,c)
        p(j,v+.19,-.29,.18,.22,.19,cream)
        p(j+.16,v+.18,-.3,.14,.11,.16,gold)
      }
      p(j,1.24,.46,.26,.46,.38,blue)
      p(j,1.49,.37,.17,.17,.73,gold)
      p(j,1.49,-.08,.09,.09,.62,sky,glow)
    }
  }
}

function souvenirs(p,i) {
  // Stitched ears, striped sweaters and a row of wrapped souvenirs.
  for(let j=-1;j<=1;j++) {
    const u=j*1.02,c=[pink,gold,sky][j+1]
    p(u,1.34,.41,.69,.66,.58,c)
    p(u,1.38,.41,.14,.77,.64,cream)
    if(i===0) {
      p(u,1.92,-.25,.63,.59,.5,c)
      p(u,1.84,.05,.23,.13,.11,cream)
      for(const s of sides) {
        p(u+s*.24,2.28,-.24,.17,.19,.22,c,{rz:-s*.25})
        p(u+s*.15,1.98,.04,.081,.096,.08,dark)
      }
    } else {
      p(u,1.95,-.2,.52,.73,.17,c)
      p(u,2.21,-.2,.92,.23,.17,c)
      p(u,2.01,-.095,.5,.14,.08,cream)
    }
  }
}

function treats(p,i,c) {
  p(0,1.43,-.52,3.16,.1,.43,cream)
  for(let j=-3;j<=3;j++) {
    p(j*.41,1.73,-.5,.19,.49,.19,j%2?c:cream)
    p(j*.41,1.99,-.5,.15,.12,.15,gold)
  }
  for(let j=-1;j<=1;j++) {
    const u=j*.96
    p(u,1.07,.43,.86,.09,.76,cream)
    if(i===4) {
      p(u,1.27,.45,.32,.34,.32,gold)
      p(u,1.58,.45,.49,.36,.49,[mint,cream,pink][j+1])
      p(u,1.82,.45,.31,.21,.31,snow)
      p(u+.05,1.97,.44,.13,.11,.13,berry)
    } else if(i===1) {
      for(let k=0;k<4;k++) p(u,1.19+k*.13,.41,.62-k*.06,.13,.63-k*.06,k%2?cream:gold)
      p(u,1.77,.41,.27,.14,.25,snow)
      p(u+.08,1.93,.41,.13,.18,.16,berry)
    } else if(i===3||i===6&&j===0) {
      for(const [n,col] of [gold,cocoa,lime,berry,gold].entries())
        p(u,1.16+.12*n,.45,n===4?.53:.64,.125,.61,col)
    } else if(i===6||i===2) {
      p(u,1.33,.41,.53,.42,.41,berry)
      p(u,1.47,.41,.56,.11,.44,cream)
      for(let k=-2;k<=2;k++) p(u+k*.11,1.66+.07*(k%2),.41,.09,.43,.13,i===2?mango:gold,{rz:-k*.14})
    } else if(i===7) {
      p(u,1.19,.43,.71,.15,.64,mango)
      for(const s of sides) p(u+s*.17,1.28,.42+.1*s,.16,.05,.16,berry)
    } else if(i===0) {
      p(u,1.39,.4,.46,.59,.47,gold)
      p(u,1.73,.4,.53,.17,.53,cream)
      p(u+.29,1.39,.41,.16,.35,.18,cream)
    } else {
      p(u,1.21,.46,.71,.16,.44,gold)
      p(u,1.34,.46,.81,.17,.21,berry)
      p(u,1.44,.46,.62,.07,.11,lemon)
    }
  }
}

function gate({b,beam,sign,light,garland}) {
  // A moonlit proscenium and two illuminated pinwheels facing the boardwalk.
  const x=87.16,z=52.48
  for(const s of sides) {
    const u=x+s*3.22
    b(u,2.38,z,.72,4.76,.87,berry,solid)
    b(u,2.12,z+.46,.42,4.19,.09,cream)
    b(u,2.19,z+.52,.19,4.04,.07,pink,glow)
    b(u,.43,z,1.04,.86,1.04,dark)
    b(u,.95,z,1.1,.19,1.1,gold)
    b(u,4.85,z,.92,.44,.96,sea)
    b(u,5.25,z,.43,.48,.43,gold)
    for(let i=0;i<12;i++) {
      const t=tau*i/12
      beam(u,5.96,z,u+Math.cos(t)*.76,5.96+Math.sin(t)*.76,z,.12,i%2?gold:pink,tube)
      b(u+Math.cos(t)*.76,5.96+Math.sin(t)*.76,z,.19,.19,.19,i%2?mint:lemon,bulb)
    }
    b(u,5.96,z+.17,.51,.51,.21,lemon,{rz:.785,...bulb})
    beam(x+s*2.96,2.91,z,x+s*1.68,3.86,z,.24,berry)
    beam(x+s*2.96,2.91,z+.14,x+s*1.68,3.86,z+.14,.084,lemon,glow)
  }
  b(x,4.3,z,6.54,1.51,.83,berry)
  b(x,4.3,z+.45,6.36,1.32,.13,gold)
  sign(x,4.3,z+.54,6.17,1.2,'Luna Park',cream,'#a52b53')
  sign(x,3.19,z+.5,3.93,.53,'Coney Island',mint,sea)
  for(const s of sides) for(let j=-10;j<=10;j++)
    b(x+j*.31,4.3+s*.73,z+.5,.13,.13,.16,j%2?lemon:mint,bulb)
  for(let j=0;j<19;j++) {
    const a=Math.PI*j/18
    b(x+Math.cos(a)*2.14,5.09+Math.sin(a)*1.52,z,.34,.38,.46,j%2?sea:blue,{rz:a})
    b(x+Math.cos(a)*2.14,5.09+Math.sin(a)*1.52,z+.28,.16,.16,.15,cream,bulb)
    b(x+Math.cos(a)*1.59,5.04+Math.sin(a)*1.09,z,.38,.54,.29,dark)
  }
  // A crescent of bulbs under the crown.
  for(let i=0;i<13;i++) {
    const a=1.02+i*.36
    b(x+Math.cos(a)*.56,5.66+Math.sin(a)*.56,z+.34,.21,.19,.13,lemon,bulb)
  }
  b(x+.28,5.7,z+.36,.29,.29,.16,pink,{rz:.785,glow:true})
  garland(x-2.8,3.4,z,x+2.8,3.4,z,.78,18)
  light(x,3,z+1.13,'#ff857b',6.35)
}
