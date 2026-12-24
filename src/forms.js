// Shape codes shared by the editor bake and the offline camera.
const codes = {box:0,oval:1,tube:2,soft:3,cone:4,lock:5}
export function form(p) {
  if(p.shape) {
    if(!(p.shape in codes))throw Error('Unknown shape '+p.shape)
    return codes[p.shape]
  }
  return 0
}
