import { cream, glow, gold, iron, sides, snow } from './kit.js'
import { pane } from './rooftops.js'

// The backs and the ends of the two walk-ups in villageBrick.js. She sees them
// from her own lot as soon as she turns the camera. Everything hangs on the
// wall, no deeper than the railing of the bridge allows, and nothing is solid.
export function villageBacks(kit) {
  const { b, garland, sign } = kit
  const back = -23.63
  for (const side of sides) {
    const books = side > 0
    const x = 38.25 + side*3.79, height = books ? 8.77 : 9.21
    const trim = books ? '#275052' : '#55283a', stone = books ? '#d3a48b' : '#ecc7a6'
    const wall = (u,y,d,w,h,t,c,p) => b(x+u,y,back-d,w,h,t,c,p)
    const end = (y,v,d,w,h,t,c,p) => b(x+side*(3.79+d),y,back+1+v,t,h,w,c,p)
    // A window: frame, bar, stone above, stone and snow below.
    const window = (put,...at) => {
      put(...at,.05,1.2,1.62,.1,trim)
      put(...at,.09,1.02,1.44,.05,'#ffd58f',pane)
    }
    const ledge = (put,u,y,flip) => {
      const p = (v,h,d,...rest) => flip ? put(y+h,u+v,d,...rest) : put(u+v,y+h,d,...rest)
      p(0,.92,.07,1.44,.2,.16,stone)
      p(0,-.9,.1,1.4,.13,.24,stone)
      p(0,-.81,.11,1.34,.07,.22,snow)
    }
    for (const y of [4.1,6.6]) {
      for (const u of [-2.45,0,2.45]) { window(wall,u,y); ledge(wall,u,y) }
      window(end,y,0); ledge(end,0,y,true)
    }
    // The way out for flour and for unsold poetry.
    const door = side*1.3
    wall(door,1.12,.05,1.3,2.24,.1,stone)
    wall(door,1.06,.08,1.06,2.1,.1,trim)
    wall(door,1.62,.14,.6,.62,.03,'#ffd58f',pane)
    wall(door+.38,1.02,.16,.08,.22,.07,gold)
    wall(door,2.42,.17,1.6,.1,.34,trim)
    wall(door,2.5,.17,1.56,.09,.32,snow)
    wall(door-side*1.02,2.06,.13,.16,.26,.16,'#fff0b8',glow)
    wall(door-side*1.02,2.25,.13,.24,.08,.24,iron)
    // Rain comes down the outside, like everything else in the East Village.
    const pipe = -side*3.45
    wall(pipe,height/2-.1,.1,.13,height-.4,.13,iron,{shape:'tube'})
    for (const y of [1.2,3,5,7.2]) wall(pipe,y,.08,.24,.08,.16,'#51617a')
    wall(pipe,height-.3,.14,.4,.32,.26,iron)
    wall(pipe,height-.11,.14,.4,.07,.26,snow)
    // The gas meters, and what the fuse box thinks of the gas meters.
    for (const i of [0,1]) {
      wall(-side*(.55+i*.5),1.5,.1,.36,.46,.18,'#7d8da0')
      wall(-side*(.55+i*.5),1.58,.2,.2,.16,.02,cream)
      wall(-side*(.55+i*.5),.62,.08,.07,1.3,.07,'#7d8da0',{shape:'tube'})
    }
    // Somebody lives here, and somebody else lives with them.
    const at = books ? [2.45,4.1] : [-2.45,4.1]
    const cat = (u,y,w,h,p) => wall(at[0]+u,at[1]+y,.125,w,h,.02,'#231c38',p)
    cat(0,-.5,.44,.42,{shape:'oval'})
    cat(0,-.34,.3,.42,{shape:'oval'})
    cat(0,-.08,.34,.28,{shape:'oval'})
    for (const i of sides) {
      cat(i*.115,.08,.11,.15,{shape:'cone'})
      wall(at[0]+i*.068,at[1]-.07,.14,.05,.045,.01,books?'#ffd34d':'#9bffa9',glow)
    }
    if (books) sign(x+at[0],2.75,back-.09,1.7,.34,'NO CATS',cream,trim,Math.PI)
    else garland(x-3,2.86,back-.16,x+3.4,2.86,back-.16,.22,14)
  }
}
