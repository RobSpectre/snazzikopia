import { cream, iron, glow, gold, snow, frost, cherry, lemon, plum, solid, mint, pine, sides, lights } from './kit.js'
import { keepsakes } from './keepsakes.js'
import { concert } from './venues.js'

export function manhattan(kit) {
  const { world, b, stripe, sign, cab, lamp, tree, snowman, bench, kiosk, garland, light }=kit
  // Keep a broad avenue and a snow-covered waterfront clear for building.
  for(const z of [14,-18,-36]) {
    const end=z===-18?30.45:33.5
    const mid=(end-33.5)/2, length=end+33.5
    stripe(mid,z,length,4.6,'#566284')
    for(let x=-32;x+.75<end;x+=3) stripe(x,z,1.5,.09,lemon,.008)
    for(const i of sides) stripe(mid,z+i*2.21,length,.12,'#9badd2',.008)
    cab(z===14?-16:25,z+1.05)
    if(z!==14) {
      for(const x of [-18,2]) {
        for(let i=-2;i<=2;i++) stripe(x+i*.6,z,.32,3.86,frost,.012)
      }
    }
  }
  stripe(2,-28,4.3,36,'#515e7d',.005)
  stripe(-18,-28,4.3,36,'#515e7d',.005)
  for(const x of [-18,2]) {
    for(let i=-44;i<=-11;i+=3) {
      if(Math.abs(i+18)>2&&Math.abs(i+36)>2) stripe(x,i,.1,1.6,lemon,.009)
    }
  }
  for(const i of [-17]) for(let j=0;j<=6;j++) stripe(i-1.8+j*.6,14,.32,3.75,snow,.013)
  for(let i=0;i<=6;i++) stripe(14.2+i*.6,14,.32,3.75,snow,.013)

  home(kit)
  brandy(kit)
  for(const p of world.places) if(p.stage) concert(kit,p)

  // Classic skyline silhouettes frame the low buildings of the square.
  skyline(kit,-29,8.6,7.4,25,'wtc')
  keepsakes(kit)
  skyline(kit,-27,-59,10.5,29,'empire')
  skyline(kit,-17,-65,6,15,'brick')
  skyline(kit,-19.35,-57,4.1,12,'glass')
  skyline(kit,17,-43.85,7,17,'glass')
  skyline(kit,9,-44.7,7.5,9,'brick')
  skyline(kit,31,0,5.8,12,'brick')
  shops(kit,8,-8,7.4,6.45,'BEETLE HOUSE','#523063','#9bffa9')
  shops(kit,26,-17.7,6,5.7,'NIGHT OWL','#384065','#ff83b9')
  shops(kit,14.85,4,7.8,5.9,'BEAUTY & ESSEX','#215358','#ffe39a')
  // A newsstand and station globes mark the Tribeca subway entrance.
  kiosk(-21,7,'NEWS','#344579')
  b(-10.7,.52,9.5,4.54,1.04,1.15,iron,solid)
  sign(-10.7,.57,10.1,4.4,.77,'Subway   1  2  3',cream,iron)
  for(const i of sides) {
    b(-10.7+i*2.21,1.1,9.9,.12,2.2,.12,iron)
    b(-10.7+i*2.21,2.3,9.9,.39,.38,.39,'#5dffae',glow)
    b(-10.7+i*2.21,2.47,9.9,.37,.11,.37,snow)
  }
  for(const [x,z] of [[-32,-15],[28,-8],[22,-31],[-16,-50],[-32,-51],[-20,10],[23,6],[12,10],[-20,-31],[4,-32],[31,16],[-32,17],[-13,17],[14,19]]) tree(x,z,3.6+Math.abs(x%3)*.72)
  for(const [x,z] of [[-17,-6.5],[0,-8],[-17,-22],[2,-21],[4,-39],[-23,17],[14.5,16.85],[-10,16.85]]) lamp(x,z,3.65,true)
  for(const x of [-26,-9,13]) bench(x,-31.5,-1)
  bench(-26,2,-1)
  bench(20,2,-1)
  snowman(6,17,'#d44456')
  kiosk(8,18,'BAGELS','#bc5333')
  kiosk(-17,-49,'SKATES','#298395')
  garland(-23,3.55,17,-10,3.55,16.85,.64)
  light(-16,2.54,17,'#ffb866',6)

  park(kit)
}

// The player and four companions start in a clear nine-metre courtyard.
function home({ b, gift, tree, light, stripe, lamp, kiosk, garland, bench, snowman, pick, rand }) {
  const stone=['#d6deee','#c9d5ea','#dbe4f5','#ccd7ea','#d3e0f2']
  stripe(.5,5,20,13,'#afbed8')
  for(let x=-9;x<=10;x++) for(let z=-1;z<=11;z++) {
    const walk=x===8||x===-8||z===-1||z===11
    stripe(x,z,.989,.987,walk?'#879aba':pick(stone),.009)
    if(walk&&(x+z)%3===0) stripe(x,z,.17,.17,cream,.012)
    else if(rand()<.28) stripe(x+.26,z-.33,.36,.11,snow,.012)
  }
  tree(-5,7,4.7,true)
  b(-5,.21,7,2.23,.42,2.23,pine,solid)
  b(-5,.45,7,2.32,.08,2.32,gold)
  for(const [x,z,s,c,r] of [
    [-4.45,8.56,.62,cherry,lemon],[-5.5,8.42,.5,'#269690',snow],
    [-3.51,7.78,.77,'#de4252',gold],[-3.49,6.92,.62,'#42609b',lemon],
    [-6.11,8.31,.4,gold,cherry],[-4.14,6.02,.49,'#d92654',cream],
    [-5.91,5.59,.83,mint,snow],[-5.07,5.52,.58,gold,pine]
  ]) gift(x,z,s,c,r)
  light(-3.38,2.8,8.2,'#ffbf77',5.3)
  light(-4.36,1.67,5.26,'#ff8b96',4.8)
  light(2.5,3.2,7,'#fff4d2',7)
  bench(-7,1.6)
  // The midnight shoppers have left their last few parcels by the lamppost.
  bench(-2.05,2.39)
  b(-2.05,.59,2.44,2.3,.087,.57,snow)
  gift(-.76,2.79,.43,'#ea455c',lemon)
  lamp(4.09,7.53,3.36,true)
  light(4.32,2.79,7.65,'#ffad74',4.77)
  gift(3.26,8.06,.64,'#ca2247',gold)
  gift(3.83,8.42,.38,'#1e8485',snow)
  b(2.63,.41,8.35,.47,.82,.38,'#205458',solid)
  b(2.63,.81,8.35,.49,.07,.4,lemon)
  b(2.63,.42,8.35,.093,.83,.39,gold)
  for(const i of sides) b(2.63+i*.126,.94,8.35,.047,.24,.054,gold)
  b(2.63,1.07,8.35,.291,.04,.06,gold)
  bench(6.85,-.4)
  snowman(5.54,-.35)
  // A warm pink corner shop, boxed chocolates and a double strand of lights.
  kiosk(0,-2,'HOT COCOA','#bf3952','#6a3948')
  kiosk(3.7,-4.4,'HOLLY','#286258')
  gift(1.87,-.98,.45)
  gift(2.4,-1.18,.4,pine,snow)
  lamp(-8.5,3.1,4.1,true)
  lamp(-2.42,-1.53,4,true)
  lamp(8.56,1.5,4.4,true)
  lamp(8.56,10.21,4.1,true)
  garland(-8.5,4,3.1,-2.42,3.9,-1.53,.43,14)
  garland(-2.42,3.9,-1.53,8.56,4.3,1.5,.59,23)
  garland(8.56,4.3,1.5,8.56,4,10.21,.6,17)
  light(-.18,2.32,.02,'#ffba83',5.1)
  light(7,2.8,3,'#9ce5ff',5)
}

// The North Moore footprints end at the stoop. Carry them across the snowy
// flagstones to a woven heart in the carpet, facing the arriving player.
function libraryEntrance({ b, stripe }, x, z) {
  for(let i=-5;i<=5;i++) for(let j=0;j<2;j++) {
    const u=x+i, v=z+6.72+j*.94
    stripe(u,v,.975,.91,(i+j)%2?'#9daec8':'#afbed6',.007)
    if(Math.abs(i)>1) stripe(u+.09*(i%3),v+.22,.58,.18,snow,.011)
  }
  for(let j=0;j<7;j++) {
    const side=j%2?1:-1
    b(x+side*.13,-.005,z+9.06-j*.4,.14,.044,.24,'#8495b3',{ry:-side*.15})
  }
  const wine='#99243b'
  stripe(x,z+4.44,2.66,3.54,plum,.013)
  stripe(x,z+4.44,2.54,3.42,gold,.016)
  stripe(x,z+4.44,2.4,3.28,wine,.019)
  for(const i of sides) {
    for(let j=-4;j<=4;j++) {
      b(x+i*1.04,.014,z+4.44+j*.34,.115,.016,.115,gold,{ry:Math.PI/4})
    }
    stripe(x+i*.38,z+3.81,.5,.25,lemon,.023)
  }
  for(const [j,w] of [1.75,1.75,1.25,.75,.25].entries()) {
    stripe(x,z+4.06+j*.25,w,.25,lemon,.023)
  }
}

// Open-front lounge with backlit bottles and a table set for two.
function brandy({b,sign,stripe,wreath,lamp,light,pick,garland}) {
  const x=-11, z=-12.5
  const dark='#4c2224', oak='#9b5031', tan='#b4673e'
  const p=(u,y,v,...args)=>b(x+u,y,z+v,...args)
  stripe(x,-9.6,10.8,6.6,dark)
  for(let i=-10;i<=10;i++) stripe(x+i*.5,-9.6,.474,6.4,i%2?'#884631':'#733632',.008)
  libraryEntrance({b,stripe},x,z)
  p(0,3,0,10.9,6,.62,'#915039',solid)
  p(0,6.05,0,11.2,.27,.87,cream)
  p(0,6.24,0,11.4,.17,1,snow)
  p(0,4.83,.44,10.42,1.58,.24,plum)
  p(0,4.83,.57,10.21,1.47,.12,gold)
  sign(x,4.83,z+.644,9.97,1.31,'BRANDY LIBRARY',lemon,dark)
  p(0,3.84,.86,10.52,.15,1.56,dark)
  p(0,3.92,1.61,10.5,.094,.1,lemon,glow)
  for(let i=-2;i<=2;i++) {
    const u=i*1.92
    if(i===0) {
      p(0,1.85,.34,1.78,3.69,.12,dark)
      wreath(x,2.5,z+.63,1.12)
      continue
    }
    p(u,1.8,.34,1.75,3.63,.16,'#fca347',glow)
    for(let j=0;j<4;j++) {
      const h=.46+.8*j
      p(u,h,.58,1.93,.122,.57,dark)
      for(let k=-2;k<=2;k++) {
        const c=pick(['#692f25','#934120','#d04618','#692621','#336058','#a4490f'])
        const dy=pick([.31,.42,.37])
        p(u+k*.313,h+.07+dy/2,.54,.226,dy,.226,c)
        p(u+k*.313,h+.147+dy,.54,.122,.181,.125,c)
        p(u+k*.313,h+.21,.66,.203,.16,.018,cream)
      }
    }
  }
  for(let i=0;i<6;i++) p((i-2.5)*1.92,2,.63,.14,3.65,.54,oak)
  for(const i of sides) {
    p(i*5.1,1.8,2.58,.55,3.6,5.12,dark,solid)
    p(i*5.1,3.72,2.58,.66,.26,5.25,tan)
    p(i*5.1,3.96,2.58,.71,.22,5.31,snow)
    p(i*5.1,2.65,5.23,.39,.64,.26,lemon,glow)
    p(i*5.1,3.01,5.23,.51,.09,.35,gold)
    for(let j=0;j<3;j++) {
      // Divided amber transoms read from both the booth and the street.
      const v=1.27+j*1.49
      for(const wall of [4.77,5.42]) {
        const face=wall+(wall<5?-.09:.09)
        p(i*wall,2.1,v,.14,2.34,1.24,oak)
        p(i*face,2.1,v,.05,1.92,1.12,'#e28743',glow)
        p(i*face,2.52,v,.12,.09,1.18,dark)
        p(i*face,2.81,v,.12,.52,.075,dark)
      }
      p(i*5.54,1.06,v,.34,.13,1.38,snow)
    }
    // Two places on the same side, just as the bartender remembers.
    const shared=i<0,depth=shared?2.28:1.45
    p(i*3.8,.34,4.12,1.48,.68,depth,oak,solid)
    p(i*4.29,.91,4.12,.51,1.18,depth-.027,tan)
    p(i*3.56,.69,4.12,.95,.17,depth-.22,tan)
    for(const j of sides) p(i*3.8,.83,4.12+j*(depth/2-.06),1.44,.36,.24,tan)
    if(shared) for(const j of sides) {
      const v=4.12+j*.5
      p(-3.96,1.07,v,.27,.61,.72,'#862333',{rz:-.14,shape:'soft'})
      p(-3.82,1.07,v,.05,.083,.083,gold,{shape:'oval'})
    }
    p(i*2.36,.41,4.12,.92,.82,depth-.46,dark,solid)
    p(i*2.36,.88,4.12,1,.11,depth-.25,gold)
    if(shared) for(const j of sides) {
      const v=4.12+j*.69
      p(-2.51,.954,v,.45,.038,.46,cream)
      p(-2.51,1.091,v,.24,.23,.24,'#ac501c')
      p(-2.51,1.234,v,.25,.06,.25,lemon,glow)
      p(-2.11,.983,v,.2,.09,.29,cherry,{ry:j*.25})
    }
    p(i*2.36,1.17,4.12,.09,.64,.09,dark)
    p(i*2.36,1.48,4.12,.51,.42,.51,'#ffb665',glow)
    p(i*2.36,1.7,4.12,.4,.06,.4,lemon)
    p(i*4.67,.44,5.8,.72,.88,.72,iron,solid)
    p(i*4.67,.81,5.8,.79,.11,.79,gold)
    p(i*4.67,1.17,5.8,.87,.78,.87,pine)
    p(i*4.67,1.63,5.8,.58,.21,.58,'#2b8261')
    p(i*4.67,1.74,5.8,.61,.11,.61,snow)
    for(const j of sides) {
      p(i*4.67+j*.22,1.35+j*.1,6.24,.16,.16,.16,cherry,{shape:'oval'})
      p(i*4.67+j*.12,1.24-j*.12,6.24,.11,.11,.11,gold,glow)
    }
    light(x+i*2.6,2.35,z+2.8,'#ff9734',5.4)
  }
  p(0,.54,1.41,9.63,1.08,.76,oak,solid)
  p(0,1.13,1.41,9.82,.19,.96,dark)
  p(0,.85,1.81,9.65,.07,.06,gold)
  for(let j=-3;j<=3;j++) {
    p(j*1.34,.47,1.8,1.21,.57,.05,dark)
    p(j*1.34,.47,1.83,1.09,.45,.04,'#7f3a29')
  }
  for(const u of [-1.21,1.21]) {
    p(u,1.32,1.59,.23,.25,.23,cream)
    p(u,1.47,1.59,.19,.065,.2,oak)
    p(u,.41,2.46,.18,.82,.18,iron,solid)
    p(u,.84,2.46,.65,.17,.65,tan)
  }
  garland(-16.25,5.9,-11.78,-5.75,5.9,-11.78,.29,24,[lemon])
  lamp(-5,-5,3.3)
}

function shops({b,sign,garland,light,pick},x,z,w,h,label,tint,neon) {
  const p=(u,y,v,...args)=>b(x+u,y,z+v,...args)
  p(0,h/2,-1.73,w,h,3.46,tint,solid)
  p(0,h-.23,-1.73,w+.4,.31,3.79,iron)
  p(0,h+.02,-1.73,w+.46,.21,3.87,snow)
  p(0,2,-.02,w-.36,3.86,.2,iron)
  for(const i of sides) {
    const side=w/4+.31
    p(side*i,1.54,.15,w/2-1.28,2.25,.21,'#ffc676',glow)
    p(side*i,1.54,.27,.07,2.28,.08,plum)
    p(side*i,2,.26,w/2-1.21,.11,.12,plum)
    p(side*i,.41,.29,w/2-1.24,.18,.3,cream)
    for(let k=0;k<4;k++) {
      p(side*i+(k-1.5)*.37,.71,.28,.34,.46,.16,pick([tint,plum,lemon,cherry]))
    }
    for(let k=0;k<2;k++) {
      p(i*(w/2+.02),1.7,-.9-k*1.61,.14,2.06,1.14,iron)
      p(i*(w/2+.09),1.7,-.91-k*1.61,.07,1.69,.83,lemon,glow)
    }
  }
  p(0,1.27,.22,1.27,2.54,.17,tint)
  p(0,1.63,.33,1.08,1.53,.1,'#ffc472',glow)
  p(-.41,1.11,.41,.12,.12,.12,gold)
  p(0,3.92,.25,w+.03,1.14,.44,iron)
  p(0,3.92,.49,w-.15,1.07,.09,neon,glow)
  sign(x,3.92,z+.55,w-.32,.94,label,neon,iron)
  for(let i=-7;i<8;i++) p(i*w/15,3,.61,w/15,.29,1.24,i%2?cream:tint)
  garland(x-w*.48,2.96,z+1.24,x+w*.48,2.96,z+1.24,.23,13)
  if(h>6.95) for(let i=-1;i<=1;i++) {
    const u=i*1.92
    p(u,5.94,.07,1.39,1.98,.12,iron)
    p(u,5.94,.17,1.13,1.77,.12,i===1?'#516483':lemon,i!==1?glow:undefined)
    p(u,5.97,.22,.08,1.75,.09,iron)
    p(u,5.02,.22,1.49,.22,.51,snow)
  }
  light(x,2.8,z+1.63,neon,5.55)
}

function skyline({b,pick,rand},x,z,w,h,style) {
  const stone=style==='empire', brick=style==='brick', wtc=style==='wtc'
  const base=stone?'#ad8a7e':brick?'#945457':'#406a94'
  const trim=stone?'#e6bf92':brick?'#663544':'#72a7c4'
  const dark=brick?'#502c3d':'#23395d'
  const p=(u,y,v,...args)=>b(x+u,y,z+v,...args)
  const n=Math.floor(h/2.48), m=Math.max(2,Math.floor(w/1.58))
  p(0,h/2,0,w,h,w,base,solid)
  for(const i of sides) {
    for(let j=0;j<n;j++) {
      const y=(j+.5)*h/n
      for(let k=0;k<m;k++) {
        const u=(k+.5)*w/m-w/2
        for(const off of [true,false]) {
          const lit=rand()>.42, tone=lit?pick(brick||stone?[lemon,'#ffae60','#ffda95']:['#738fff','#87e7ff',lemon]):dark
          const width=w/m*(brick?.55:.74)
          p(off?u:i*(w/2+.01),y,off?i*(w/2+.01):u,off?width:.065,h/n*.65,off?.065:width,tone,lit?glow:undefined)
        }
      }
    }
    for(let k=0;k<=m;k++) {
      const u=k*w/m-w/2
      p(u,h/2,i*w/2,.125,h-.07,.145,trim)
      p(i*w/2,h/2,u,.145,h-.07,.125,trim)
    }
  }
  for(let j=0;j<n;j++) p(0,j*h/n+.1,0,w+.14,.21,w+.14,trim)
  p(0,h-.18,0,w+.38,.38,w+.38,trim)
  p(0,h+.08,0,w+.41,.16,w+.41,snow)
  if(brick) {
    // Tenement fire escape and rooftop water tank.
    for(let j=1;j<n;j++) {
      const y=j*h/n
      p(0,y,w/2+.48,3.1,.16,.98,iron)
      p(0,y+.9,w/2+.97,3.1,.095,.11,iron)
      for(let i=-4;i<=4;i++) p(i*.35,y+.45,w/2+.96,.085,.9,.085,iron)
      if(j<n-1) p(0,y+h/n*.5,w/2+.27,.19,3.36,.13,iron,{rz:j%2?.63:-.63})
    }
    for(const i of sides) for(const j of sides) p(.6+i*.8,h+.75,j*.8,.16,1.5,.16,iron)
    p(.6,h+2.32,0,2.3,2.33,2.3,'#966350')
    for(let i=0;i<3;i++) p(.6,h+1.46+i*.85,0,2.36,.14,2.36,iron)
    for(let i=0;i<3;i++) p(.6,h+3.66+i*.24,0,2.61-i*.75,.25,2.61-i*.75,snow)
    return
  }
  const tiers=stone?5:wtc?2:1
  for(let i=0;i<tiers;i++) {
    const d=w*(.86-i*.142)
    p(0,h+1.02+i*2,0,d,1.96,d,base)
    p(0,h+1.5+i*2,0,d+.03,.66,d+.03,stone?(i%2?cherry:'#51edb9'):'#99cfff',glow)
    p(0,h+2+i*2,0,d+.18,.14,d+.18,snow)
  }
  if(stone||wtc) {
    p(0,h+2*tiers+2.4,0,.31,4.8,.31,trim)
    p(0,h+2*tiers+5,0,.22,.42,.22,'#ff375c',glow)
  }
}

function park({stripe,tree,lamp,light,bench,garland,snowman,b}) {
  stripe(-1,-60,30,22,snow)
  // A glassy skating pond with islands of snowy grass and ice scratches.
  stripe(-7,-63,13,8,'#91cadf',.007)
  stripe(-7,-63,15,6,'#91cadf',.008)
  for(let i=0;i<12;i++) stripe(-12+i,-61-(i*3.2)%4,1+i%3*.53,.085,'#c1ecfb',.011)
  for(const [x,z,h] of [[-17,-69,4],[-13,-69,5],[-4,-68,4],[7,-69,7],[10,-68,6],[12,-66,3],[12,-53,4],[2,-68,3],[-16,-62,3],[-12,-56,4],[-1,-58,3],[12,-57,4],[24,-61,4],[33,-64,5],[23,-70,6],[33,-69,4]]) tree(x,z,h)
  for(const x of [-10,-5]) bench(x,-58)
  snowman(1,-66)
  for(const x of [-14,0]) lamp(x,-68,4.3,true)
  garland(-14,4,-68,0,4,-68,1.15,24)
  light(-7,3,-65,'#6ec3ff',7)
  b(9,.24,-64,2.9,.48,1.5,'#8b5c51',solid)
  b(9,.58,-64,3.1,.22,1.6,snow)
}
