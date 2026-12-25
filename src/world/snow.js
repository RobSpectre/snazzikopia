import { cherry, cream, iron } from './kit.js'

// What the ploughs left along Manhattan's streets, on the side of the road
// each entry names, with room to cross. The spots are a fixed list, so nothing
// here touches the shared dice of kit.js. They were chosen, and are still held
// by tests/city_life.test.js, to stay out of everybody's way.
const north=0, south=Math.PI, west=Math.PI/2, east=-Math.PI/2
// East and south in metres, the side, and 1 for a short one.
const banks=[
  [-1.78,11.42,north],[30.58,10.8,north],[-4.66,16.58,south],[-1.94,16.58,south],
  [.78,16.58,south],[3.5,16.58,south],[8.22,16.58,south],[24.86,16.58,south],[27.58,16.58,south],
  [-29.7,-20.58,north],[-2.62,-20.58,north],[6.54,-20.58,north],[21.26,-20.58,north],
  [20.18,-15.42,south],[-32.7,-38.58,north],[8.58,-38.58,north],[11.3,-38.58,north],[14.02,-38.58,north],
  [16.74,-38.58,north],[19.46,-38.58,north],[24.9,-38.58,north],[32.42,-38.58,north],[-32.7,-33.42,south],
  [22.42,-33.42,south],[24.94,-32.8,south],[32.26,-33.42,south],[-23.06,10.8,north,1],[-6.18,11.42,north,1],
  [30.14,11.42,north,1],[-11.38,16.58,south,1],[10.26,16.58,south,1],[32.62,16.58,south,1],[-28.86,-21.2,north,1],
  [-3.26,-21.2,north,1],[6.06,-21.2,north,1],[22.14,-21.2,north,1],[16.54,-15.42,south,1],
  [22.18,-15.42,south,1],[26.38,-39.2,north,1],[-31.26,-32.8,south,1],[-11.46,-33.42,south,1],[25.78,-33.42,south,1],
  [-1.2,-44.7,west,1],[-14.8,-40.7,east,1],[-14.8,-31.46,east,1],[-14.8,-30.02,east,1],[-14.8,-28.58,east,1]
]

export function snowbanks({b,prop}) {
  for(const [x,z,ry,short] of banks) prop(short?'bank-end':'bank',x,0,z,ry,short?1:.94+.06*Math.sin(x*3.1+z*1.7))
  // Somebody's skis. Nobody has reported a somebody.
  for(const [u,rz,h] of [[-.13,.1,1.16],[.12,-.07,1.1]]) {
    b(-4.7+u,.2+h/2,16.6,.1,h,.035,cherry,{rz})
    b(-4.7+u-rz*h*.5,.2+h*.93,16.6,.102,.13,.037,cream,{rz})
  }
  b(-4.32,.62,16.57,.03,.8,.03,iron,{rz:-.2})
  b(-4.25,.98,16.57,.05,.14,.05,cherry,{rz:-.2})
}
