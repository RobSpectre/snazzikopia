import { iron, lemon, plum, sides, snow } from './kit.js'

export const pane={glow:true,finish:'window'}

// The camera looks down, so a roof is the biggest thing a building shows. A
// chimney, a lit skylight and a vent, all resting on the snow at height y.
// Nothing here is solid.
export function rooftop({b},x,y,z,w,d,brick,trim,skylight=true) {
  const p=(u,h,v,...args)=>b(x+u,y+h,z+v,...args)
  const u=-w*.31, v=-d*.2
  p(u,.62,v,.92,1.24,.72,brick,{finish:'brick'})
  p(u,1.25,v,1.1,.16,.9,trim)
  p(u,1.39,v,1.06,.14,.86,snow)
  for(const i of sides) {
    p(u+i*.24,1.6,v,.38,.26,.26,'#b5624a',{shape:'tube',rz:Math.PI/2})
    p(u+i*.24,1.81,v,.07,.32,.32,plum,{shape:'tube',rz:Math.PI/2})
  }
  p(w*.36,.22,-d*.28,.46,.44,.46,iron)
  p(w*.36,.52,-d*.28,.66,.14,.66,snow)
  if(!skylight)return
  const long=Math.min(2.7,w*.36), a=w*.1, c=d*.08
  p(a,.34,c,long,.68,1.16,trim)
  for(const i of sides) {
    p(a,.37,c+i*.59,long-.2,.5,.05,lemon,pane)
    p(a+i*(long/2+.01),.37,c,.05,.5,.94,lemon,pane)
  }
  p(a,.75,c,long+.22,.2,1.4,snow)
}
