import { solid, glow, sides, cream, gold, iron, snow, lemon } from './kit.js'
import { rooftop } from './rooftops.js'

// From the sidewalk all six stages have the same playable footprint. Behind
// each one the venue, performance and marquee have their own architecture.
const venues = {
  irving:    ['#853b4a','#ca3558','#dcff55','#ffd951'],
  bowery:    ['#855757','#502742','#ff499b','#ffd7db'],
  townhall:  ['#a55c4e','#831d32','#ffedac','#89ffcb'],
  carnegie:  ['#bf7455','#993147','#ffd59c','#fff0d1'],
  lpr:       ['#332339','#912349','#ff4b65','#ededff'],
  terminal5: ['#3e4762','#492871','#a578ff','#4bffe9']
}
// Two hex colors, some of the way from the first to the second.
const mix=(a,b,t)=>'#'+[1,3,5].map(i=>Math.round(parseInt(a.slice(i,i+2),16)*(1-t)+parseInt(b.slice(i,i+2),16)*t)
  .toString(16).padStart(2,'0')).join('')
export function concert({b,sign,beam,light,garland,wreath}, {id,name,act,stage}) {
  const {x,y,z:cz}=stage,z=cz-1.8
  const [bricks,velvet,neon,bulb]=venues[id]
  const black='#241b30'
  const p=(u,h,v,...args)=>b(x+u,h,z+v,...args)
  const classical=id==='carnegie'||id==='townhall'
  const hallHeight=classical?6.92:5.9
  p(0,hallHeight/2,-1.68,12,hallHeight,3.36,bricks,solid)
  p(0,hallHeight-.18,-1.68,12.38,.29,3.71,black)
  p(0,hallHeight+.05,-1.68,12.51,.19,3.85,snow)
  for(let i=-12;i<=12;i++) p(i*.5,hallHeight-.46,.07,.18,.26,.22,classical?cream:velvet)
  if(id!=='carnegie')for(const i of sides) rooftop({b},x+i*3.1,hallHeight+.12,z-1.95,5.4,2.9,bricks,black,i>0)
  // A three-metre-deep platform leaves room for the band and their instruments.
  p(0,y/2,1.65,10,y,3.3,black,{...solid,finish:'boards'})
  p(0,.26,3.32,9.99,.31,.13,velvet)
  p(0,.54,3.36,9.99,.066,.08,neon,glow)
  for(let i=-8;i<=8;i++) p(i*.54,.26,3.425,.12,.12,.073,bulb,glow)
  p(0,1.99,.03,9.58,2.75,.19,black)
  for(const i of sides) {
    for(let j=0;j<3;j++) {
      p(i*(4.68-j*.36),2,.17+j%2*.09,.43,3.59,.35,j%2?bricks:velvet)
    }
    // Stage monitors, two bass drivers and a light on either wing.
    p(i*4.34,1.74,1.52,1.02,2.09,.84,iron,solid)
    // The drivers share the box's cutaway tile, or the lower ones would hang
    // in the air when the hall steps aside.
    const stack={batch:[Math.floor((x+i*4.34)/6),Math.floor((z+1.52)/6),1].join(',')}
    for(let j=0;j<2;j++) {
      p(i*4.34,1.21+j*.96,1.957,.71,.71,.087,black,{...stack,rz:Math.PI/4})
      p(i*4.34,1.21+j*.96,2.02,.42,.42,.058,velvet,{...stack,rz:Math.PI/4})
      p(i*4.34,1.21+j*.96,2.06,.15,.15,.083,neon,{...stack,...glow})
    }
    p(i*4.34,2.94,1.52,.62,.37,.67,black)
    p(i*4.34,2.94,1.86,.48,.21,.057,bulb,glow)
    p(i*5.42,2.39,.14,.68,4.78,.6,classical?cream:iron)
    p(i*5.42,2.11,.48,.16,3.43,.122,neon,glow)
    p(i*5.42,4.01,id==='townhall'?.4:.54,.46,.33,.23,bulb,glow)
    p(i*5.42,.21,.18,.87,.42,.79,black)
    p(i*5.42,4.65,.18,.88,.34,.82,black)
    for(let j=0;j<4;j++) {
      p(i*6.02,2.16,-.49-.79*j,.05,3.61,.38,black)
      p(i*6.057,2.16,-.49-.79*j,.04,3.48,.17,(j%2)?bulb:neon,glow)
    }
  }
  // Distinct sets refer to the show's mood without depicting real performers.
  switch(id) {
    case 'carnegie':
      // A set-back recital room above the long arcade. The dark reveals and
      // shared sill keep its small amber panes distinct from the hall below.
      p(0,7.68,-1.73,7.91,1.43,2.65,bricks)
      p(0,7.18,-.36,8.16,.21,.49,cream)
      p(0,8.4,-1.73,8.21,.21,2.96,cream)
      p(0,8.56,-1.73,8.34,.13,3.05,snow)
      for(let i=-2;i<=2;i++) {
        const u=i*1.52
        p(u,7.78,-.34,1.19,1.02,.18,cream)
        p(u,7.75,-.22,.97,.93,.11,black)
        for(const s of sides) p(u+s*.218,7.74,-.15,.32,.69,.05,gold,glow)
      }
      for(let i=-3;i<=3;i++) {
        p(1.52*i,5.9,.11,1.36,1.47,.26,cream)
        p(1.52*i,6.59,.11,1.01,.22,.26,cream)
        p(1.52*i,5.94,.24,1.08,1.34,.13,black)
        p(1.52*i,6.53,.22,.77,.33,.17,black)
        p(1.52*i,5.95,.33,.89,1.2,.12,lemon,glow)
        p(1.52*i,6.04,.41,.081,1.37,.11,black)
      }
      for(let i=-13;i<=13;i++) {
        const h=1.39+(1+Math.cos(i*1.21))*.62
        p(i*.264,y+h/2,.25,.184,h,.19,gold)
        p(i*.264,y+h-.22,.36,.132,.12,.08,lemon,glow)
      }
      break
    case 'townhall':
      // A low pediment directly over the columns, with a gilded oculus.
      for(let i=0;i<6;i++) p(0,7.15+i*.19,-.39,10.95-i*1.85,.21,1.12,bricks)
      for(const s of sides) {
        beam(x,8.27,z+.24,x+s*5.72,7.07,z+.24,.23,cream)
        beam(x,8.43,z+.24,x+s*5.72,7.23,z+.24,.12,snow)
      }
      p(0,7.55,.25,.93,.93,.23,gold,{shape:'oval'})
      p(0,7.55,.35,.65,.65,.17,black,{shape:'oval'})
      p(0,7.55,.45,.37,.37,.12,bulb,{rz:Math.PI/4,glow:true})
      for(let i=-4;i<=4;i++) {
        p(i*1.21,6.04,.12,.36,1.47,.43,cream)
        p(i*1.21,6.55,.16,.54,.18,.56,gold)
      }
      for(let i=1;i<=24;i++) {
        const u=((i-1)%8-3.5)*.875,h=1.16+Math.floor((i-1)/8)*.891
        p(u,h,.17,.77,.78,.11,i%3?'#0d7058':'#b24447')
        p(u,h,.26,.091,.77,.11,bulb,glow)
        p(u,h+.08,.25,.74,.095,.11,bulb,glow)
      }
      wreath(x,6.22,z+.58,1.74)
      garland(x-5.61,6.51,z+.58,x+5.61,6.51,z+.58,.31,24)
      break
    case 'irving':
      // Twin blade lights and a stepped crown repeat the diamonds on stage.
      for(const s of sides) {
        for(let j=0;j<3;j++) {
          const u=s*(5.53-j*.35),h=2.38-j*.44
          p(u,4.86+h/2,-.04,.36,h,.79,velvet)
          p(u,4.86+h/2,.39,.13,h-.18,.11,neon,glow)
          p(u,4.87+h,-.04,.38,.1,.84,snow)
        }
      }
      p(0,5.74,.02,3.41,.99,.6,velvet)
      p(0,6.26,.02,3.46,.1,.68,snow)
      for(const s of [-1,0,1]) {
        const size=s===0?1.23:.69
        p(s*1.35,5.89,.38,size,size,.23,black,{rz:Math.PI/4})
        p(s*1.35,5.89,.53,size*.73,size*.73,.09,s?bulb:neon,{rz:Math.PI/4,glow:true})
      }
      for(let i=-4;i<=4;i++){
        const v=1.26+Math.abs(i)*.36
        p(i*.67,v,.29,.34,.59,.1,neon,{rz:Math.PI/4,glow:true})
        p(i*.67,2.65,.19,.12,.88,.08,velvet)
      }
      for(const i of sides) {
        for(let j=0;j<5;j++) {
          p(i*5.91,1.2+j*.97,.21,.14,.78,.34,neon,glow)
          p(i*(2.78+j*.66),5.43,.18,.46,.39,.14,bulb,glow)
        }
      }
      break
    case 'bowery':
      // A winged Art Deco fan, and the arched lintel facing Delancey.
      for(let i=-3;i<=3;i++) {
        const h=2.26-Math.abs(i)*.48,u=i*.9
        p(u,5.33+h/2,-.24,.9,h,1.21,velvet)
        p(u,5.33+h/2,.39,.12,h-.18,.08,gold)
        p(u,5.33+h,-.24,.92,.14,1.28,snow)
        beam(x,5.24,z+.48,x+u,5.14+h,z+.48,.091,i%2?bulb:neon,glow)
      }
      for(let i=-5;i<=5;i++) {
        beam(x,.71,z+.22,x+i*.65,3.19-Math.abs(i)*.11,z+.22,.099,i%2?neon:bulb,glow)
        p(i*.87,5.3+(5-Math.abs(i))*.12,.14,.91,.19,.28,gold)
      }
      for(const i of sides) p(i*5.37,5.38,.05,.74,.98,.45,cream)
      break
    case 'lpr':
      // The club's red fish swims in its own little rooftop aquarium.
      p(0,6.2,-.14,5.68,1.94,.96,black)
      p(0,7.21,-.14,5.8,.12,1.1,snow)
      p(.04,6.18,.4,2.34,1.14,.14,neon,{shape:'oval',glow:true})
      for(const s of sides) {
        p(-1.36,6.18+s*.19,.42,.97,.33,.13,neon,{rz:-s*.5,glow:true})
        p(-.12,6.18+s*.51,.4,.79,.26,.1,neon,{rz:-s*.47,glow:true})
      }
      p(.7,6.28,.49,.22,.22,.09,black,{shape:'oval'})
      for(const [u,h,r] of [[1.51,6.22,.15],[1.94,6.51,.23],[1.61,6.86,.31]])
        p(u,h,.41,r,r,.11,bulb,{shape:'oval',glow:true})
      for(let i=-4;i<=4;i++) for(let j=0;j<=2;j++) {
        p(i*.76,1.14+j*.81,.18,.75,.8,.09,(i+j)%2?cream:black)
        p(i*.76,1.14+j*.81,.28,.32,.32,.12,(i+j)%2?black:neon,{glow:(i+j)%2===0,rz:.785})
      }
      for(const i of sides) p(i*5.41,4.98,.2,.75,.71,.25,neon,{rz:.785,glow:true})
      break
    case 'terminal5':
      // An open steel lighting gantry with a single giant numeral.
      for(const h of [6.12,7.42]) p(0,h,-.16,11.79,.18,.49,iron)
      for(let i=-4;i<=4;i++) {
        const a=i*1.29
        for(const s of sides)
          beam(x+a-.645,6.77+s*.65,z-.15,x+a+.645,6.77-s*.65,z-.15,.13,iron)
        if(Math.abs(i)>1) p(a,7.42,.1,1.04,.11,.1,bulb,glow)
      }
      p(0,6.65,.11,2.29,2.48,.27,black)
      for(let i=-1;i<=1;i++) p(0,6.65+i*.81,.31,1.49,.28,.14,bulb,glow)
      for(const s of sides) p(s*.605,6.65-s*.405,.31,.28,.55,.14,bulb,glow)
      for(let i=-4;i<=4;i++) {
        const s=(i+4)%2?1:-1
        p(i*.77,2.08,.25,.22,2.46,.13,s>0?neon:bulb,{rz:.2*s,glow:true})
      }
      for(let i=-5;i<=5;i++) {
        p(i*1.01,5.36,.12,.96,.47,.2,black)
        p(i*1.01,5.36,.24,.71,.23,.09,neon,glow)
      }
      break
  }
  const wide=id==='townhall'?11.52:10.27
  p(0,4.21,.29,wide+.34,1.96,.43,black)
  p(0,4.21,.53,wide+.15,1.88,.09,neon,glow)
  sign(x,4.64,z+.6,wide,.87,name.toUpperCase(),neon,black)
  sign(x,3.77,z+.61,wide,.85,act,black,cream)
  for(let i=-13;i<=13;i++) p(i*wide/27,3.22,.57,.147,.13,.19,bulb,{...glow,finish:'chase'})
  // A neutral key from the front lets a goblin stay green and a guitar red.
  // The neon comes from behind, as an edge. Keep blue no lower than green in
  // the key: SnazLook.cpp turns warm whites into amber street light.
  light(x+2.27,2.97,cz+1.9,'#f1eeff',5.5)
  light(x-1.6,3.4,cz-.5,mix(neon,'#ece8ff',.45),4.5)
}
