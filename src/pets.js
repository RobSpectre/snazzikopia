import {figure} from './figure.js'
import {gaze, lock} from './creature.js'
import {sweep} from './sweep.js'
export {mammal} from './cats.js'

const ink='#191429', milk='#fff6de', coral='#ff7545', gold='#ffb548', butter='#ffd586'

// The tail starts at the boardwalk. A second coil rests on the first, then
// two tangent cubic bends take the neck up into the moving head socket.
// Distances along the centreline keep the rings the same width on both coils.
function coil(b) {
  const path=[]
  let distance=0
  function ring(x,y,z,r) {
    const p=path.at(-1)
    if(p)distance+=Math.hypot(x-p[0],y-p[1],z-p[2])
    const t=(distance+.144)%.673
    const shade=t<.31?coral:t<.45?ink:t<.545?butter:ink
    path.push([x,y,z,r,shade])
  }
  const smooth=t=>t<=0?0:t>=1?1:t*t*(3-2*t)
  for(let k=0;k<=460;k++) {
    const turn=k*1.65/460, a=turn*2*Math.PI-1.31
    const r=.835-.306*smooth(turn/.235)-.09*smooth((turn-.7)/.49)
    const radius=.001+.103*smooth(turn/.209)
    const y=radius+.181*smooth((turn-.646)/.471)+.119*smooth((turn-1.414)/.36)
    ring(Math.sin(a)*r-.043,y,Math.cos(a)*r+.016,radius)
  }
  function bend(p1,p2,end){
    const start=path.at(-1)
    for(let k=1;k<=37;k++){
      const t=k/37, s=1-t
      const xyz=end.map((v,j)=>s*s*s*start[j]+3*s*t*(s*p1[j]+t*p2[j])+t*t*t*v)
      ring(...xyz)
    }
  }
  bend([-.05,.4,-.46,.104],[-.138,.555,-.358,.103],[-.094,.665,-.216,.099])
  bend([-.05,.775,-.074,.095],[.173,.762,-.072,.087],[.18,.918,.021,.08])
  sweep(b,path)
}

export function snake() {
  const {b,bone,actor}=figure('spook','golf',-51.82,61.92,0,-.46,8)
  b(.18,.88,0,.168,.167,.162,ink)
  bone('coil')
  coil(b)
  bone('head',.18,.872,0)
  b(.18,.998,.096,.406,.304,.357,ink)
  b(.18,.998,.213,.364,.214,.302,'#282038')
  b(.18,.938,.203,.366,.113,.313,butter)
  b(.18,.939,.303,.28,.081,.131,'#ffe7a6')
  for(const s of [-1,1]) {
    gaze(b,.18+s*.122,1.034,.272,.133,.151,'#bc5821',gold,s*.562)
    b(.18+s*.041,1.011,.358,.017,.015,.014,'#513847')
    lock(b,[.18+s*.125,1.105,.169],[.18+s*.028,1.112,.237],.045,.049,butter)
    lock(b,[.18, .948,.37],[.18+s*.123,.967,.34],.012,.013,'#632c31')
    b(.18+s*.137,.966,.318,.023,.019,.022,coral)
    b(.18+s*.156,.972,.289,.014,.013,.016,milk)
  }
  // A red and cream saddle wraps over the crown.
  b(.18,1.05,.004,.351,.195,.193,coral)
  b(.18,1.137,.062,.047,.028,.085,milk)
  bone('tongue',.18,.947,.36)
  b(.18,.947,.439,.181,.022,.023,'#e84258',false,0,-Math.PI/2,'tube')
  for(const s of [-1,1]) {
    lock(b,[.18,.947,.517],[.18+s*.059,.965,.627],.019,.021,'#ff6693')
  }
  return actor
}
