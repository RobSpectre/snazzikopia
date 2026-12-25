import { cream, gold, glow, iron, lemon, pine, sides, snow, solid } from './kit.js'

// Two adjoining East Village walk-ups. Distances on the facade run out from
// the face of the masonry, leaving the sidewalk clear below the iron stairs.
export function villageBrick(kit) {
  const { world, b, beam, garland, sign, wreath } = kit
  const front = -21.63
  const rail = '#202538'
  for (const side of sides) {
    const books = side > 0
    const x = 38.25 + side * 3.79
    const height = books ? 8.77 : 9.21
    const brick = books ? '#794044' : '#a45242'
    const trim = books ? '#275052' : '#55283a'
    const stone = books ? '#d3a48b' : '#ecc7a6'
    // The iron stairs and the awnings hang far out. They leave with their wall.
    const box = (u,y,d,w,h,t,c,p) => b(x+u,y,front+d,w,h,t,c,d+t/2>.5?{...p,overhang:true}:p)
    box(0,height/2,-1,7.58,height,2,brick,solid)
    // Staggered face brick, alternating corner courses and a dentilled cornice.
    for (let j=0;j<23;j++) {
      const y = 3.13 + j*.24
      for (const i of sides) {
        box(i*(j%2?3.54:3.61),y,.029,j%2?.46:.32,.208,.068,j%3?brick:stone)
        const u = ((j*11 + i*5 + 29)%15 - 7)*.434
        box(u,y,.008,.407,.18,.028,(j+i)%3?'#8e443e':'#b96653')
      }
    }
    box(0,height-.36,.09,7.55,.13,.29,stone)
    for(let j=-10;j<=10;j++) box(j*.35,height-.19,.16,.15,.29,.31,trim)
    box(0,height,.14,7.6,.18,.52,trim)
    box(0,height+.14,-.84,7.6,.16,2.45,snow)
    box(side*2.6,height+.37,-1.41,.78,.68,.69,brick)
    box(side*2.6,height+.65,-1.41,.9,.13,.8,stone)
    box(side*2.6,height+.724,-1.41,.88,.068,.79,snow)

    const step = books ? 2.50 : 2.73
    for(let floor=0;floor<2;floor++) {
      const landing = 3.25 + floor*step
      for(let col=-1;col<=1;col++) {
        const u = col*2.29, y = landing+1.15
        const lit = col !== (floor ? 0 : -side)
        box(u,y,.073,1.56,1.98,.12,trim)
        box(u,y,.144,1.32,1.73,.047,lit?(col?lemon:'#ffb46c'):'#385372',lit?glow:undefined)
        box(u,y,.177,.061,1.8,.06,trim)
        box(u,y+.14,.18,1.36,.075,.066,trim)
        box(u,y+.99,.14,1.84,.22,.28,stone)
        box(u,y+.99,.298,.25,.31,.077,cream)
        box(u,y-.99,.155,1.78,.14,.35,stone)
        box(u,y-.9,.18,1.72,.067,.32,snow)
        if (col===side && floor===1) wreath(x+u,y,front+.27,.84)
        if (col===side && floor===0) {
          for (let k=-1;k<=1;k++) {
            box(u+k*.32,y-.64,.24,.115,.43,.1,cream)
            box(u+k*.32,y-.36,.24,.086,.15,.084,gold,glow)
          }
        }
      }
      const center = -side*1.14
      // Iron balconies with open slats and snow caught on the top rails.
      box(center,landing,.68,4.31,.105,1.18,rail)
      box(center,landing+.81,1.23,4.31,.083,.092,rail)
      box(center,landing+.87,1.23,4.27,.052,.086,snow)
      box(center,landing+.2,1.23,4.31,.05,.07,iron)
      for(let j=-10;j<=10;j++) box(center+j*.21,landing+.42,1.23,.044,.8,.045,rail)
      for(const i of sides) {
        box(center+i*2.1,landing+.81,.68,.08,.083,1.15,rail)
        for(let j=1;j<=4;j++) box(center+i*2.1,landing+.42,.18+j*.21,.05,.8,.05,rail)
      }
      if (floor===0) {
        const first=world.boxes.length
        garland(x+center-2,landing+.76,front+1.31,x+center+2,landing+.76,front+1.31,.33,12)
        for(const p of world.boxes.slice(first)) p.overhang=true
      }
    }
    const stair = x-side*1.14
    for(const d of [.39,1.03]) {
      beam(stair-1.28,3.25,front+d,stair+1.28,3.25+step,front+d,.103,rail,{overhang:true})
      beam(stair-1.28,4.04,front+d,stair+1.28,4.04+step,front+d,.065,rail,{overhang:true})
    }
    for(let j=1;j<12;j++) {
      const u = -side*1.14 + 2.56*(j/12-.5), y = 3.25+step*j/12
      box(u,y,.71,.23,.059,.72,iron)
      if(j%2===0) box(u,y+.4,1.03,.04,.8,.044,rail)
    }

    // Recessed shop doors, striped valances, and tiny books or iced cakes.
    box(0,1.51,.088,7.43,3.02,.21,trim)
    box(0,.29,.21,7.4,.55,.11,trim)
    box(0,1.29,.22,1.27,2.4,.14,stone)
    box(0,1.26,.3,1.11,2.35,.085,trim)
    box(0,1.54,.35,.87,1.47,.04,lemon,glow)
    box(.38,.75,.39,.084,.29,.1,gold)
    wreath(x,1.6,front+.43,.74)
    for(const i of sides) {
      box(i*2.14,1.42,.23,2.61,1.81,.095,books?'#ffbb79':'#ffdb95',glow)
      box(i*2.14,1.42,.31,.075,1.81,.09,trim)
      for(let row=0;row<2;row++) {
        const y = .57+row*.62
        box(i*2.14,y,.35,2.67,.087,.27,trim)
        if(books) {
          for(let j=-6;j<=6;j++) {
            const h = .28 + ((j+6+row)%4)*.062
            box(i*2.14+j*.182,y+h/2+.04,.36,.158,h,.185,[pine,'#b73b47',iron,gold][(j+6+row)%4])
          }
        } else {
          for(const k of sides) {
            const u = i*2.14+k*.61
            box(u,y+.16,.36,.68,.24,.22,'#ac5c42')
            box(u,y+.304,.36,.715,.098,.244,cream)
            box(u,y+.395,.36,.125,.104,.121,'#cc3143')
          }
        }
      }
      box(i*2.14,.64,.502,2.69,.074,.137,snow)
    }
    box(0,2.69,.23,7.38,.69,.19,trim)
    sign(x,2.7,front+.34,6.95,.57,books?'VILLAGE BOOKS':'EAST SIDE BAKERY',cream,trim)
    for(let j=-9;j<=9;j++) {
      const c = j%2 ? cream : books ? pine : '#c73748'
      box(j*.38,2.32,.52,.38,.11,.64,c)
      box(j*.38,2.22,.806,.38,.185,.083,c)
    }
    box(0,2.405,.517,7.2,.068,.639,snow)
  }
}
