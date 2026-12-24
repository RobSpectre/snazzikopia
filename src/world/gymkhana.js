import { cream, glow, sides, snow } from './kit.js'

// Staten Island, across from Sunday Service. Face north at (-28,60.75).
// All paint lies below the karts' tire marks. Every prop is cosmetic so the
// snow still accepts blocks and even the combine can brush through a cone.
export function gymkhana({b,sign,stripe}) {
  const ink='#291942', pink='#ff357b', mint='#36edcb'
  const cx=-28

  // Suspend the timing board from the two existing corner lamps. Keep
  // 2.65 m clear underneath, even when the car slides wide of the rings.
  b(cx,3.6,47.24,9.56,1.9,.26,ink)
  b(cx,3.62,47.4,9.39,1.71,.09,pink,glow)
  sign(cx,3.62,47.46,8.37,1.58,'GYMKHANA',cream,ink)
  b(cx,4.59,47.24,9.72,.12,.44,snow)
  b(cx,2.7,47.4,8.37,.09,.09,mint,glow)
  for(const side of sides) {
    const x=cx+side*4.45
    for(const y of [3.15,3.64])
      b(cx+side*6.85,y,47.15,4.25,.068,.068,ink,{ry:side*.05})
    b(cx+side*6.12,3.06,47.19,.18,.21,.18,mint,glow)
    b(cx+side*7.58,3.06,47.11,.18,.21,.18,pink,glow)
    b(x,3.62,47.47,.43,1.58,.12,ink)
    for(const [i,color] of [pink,cream,mint].entries())
      b(x,4.1-.48*i,47.56,.29,.29,.17,color,{shape:'oval',glow:true})
  }

  // A checkered start and a lane for one car. Leave the snow exposed.
  stripe(cx,59,3.7,.87,ink,.021)
  for(let i=-4;i<=4;i++) stripe(cx+i*.4,59+(i%2?.2:-.2),.4,.4,cream,.028)
  for(const side of sides) stripe(cx+side*1.77,60.72,.15,2.59,ink,.021)

  // The cone axis in the native mesh is the author's +X. Stand it upright
  // and fit a reflective collar and a snow-white bobble on its tip.
  function cone(x,z) {
    b(x,.047,z,.56,.094,.56,ink,{shape:'soft'})
    b(x,.385,z,.64,.44,.44,'#ff5626',{shape:'cone',rz:Math.PI/2})
    b(x,.391,z,.117,.258,.258,cream,{shape:'tube',rz:Math.PI/2,glow:true})
    b(x,.68,z,.115,.115,.115,snow,{shape:'oval'})
  }
  for(const side of sides) cone(cx+side*2.1,59)
  for(let i=0;i<3;i++) cone(cx+(i%2?.57:-.82),56.5-i*3)

  // Twin drift circles with opposing arrows. Follow either side of the
  // slalom, then cross the gap to make a figure eight.
  for(const side of sides) {
    const x=cx+4*side, z=53.5, r=2.87
    cone(x,z)
    for(let i=0;i<12;i++) {
      if(i===3 || i===9) continue
      const a=i*Math.PI/6
      b(x+r*Math.cos(a),.011,z+r*Math.sin(a),1.04,.022,.22,ink,{ry:Math.PI/2-a})
    }
    for(const end of sides) for(const wing of sides) {
      const turn=-side*end
      const u=x+turn*.07, v=z+end*r+wing*.218, ry=turn*wing*.64
      b(u,.011,v,1.08,.022,.41,ink,{ry})
      b(u,.026,v,.92,.008,.19,side<0?pink:mint,{ry,glow:true})
    }
  }
}
