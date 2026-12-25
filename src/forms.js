// Shape codes shared by the editor bake and the offline camera.
const codes = {box:0,oval:1,tube:2,soft:3,cone:4,lock:5}
export function form(p) {
  if(p.shape) {
    if(!(p.shape in codes))throw Error('Unknown shape '+p.shape)
    return codes[p.shape]
  }
  return 0
}
// Closed eyes and other expressions wait inside the head until the game shows
// one, so a picture with every joint in it would wear them all at once.
export const masked=id=>/^(lids|mood)/.test(id)
// The joints an offline render poses. Its eyes are open, carving and paint are
// left to the sculptor, and whatever hangs from the head turns with it.
export function puppet(rig) {
  const joints=rig.joints.filter(j=>!masked(j.id)).map(j=>({...j,parts:j.parts.filter(p=>!p.cut&&!p.paint)}))
  const head=joints.find(j=>j.id==='head')
  return joints.filter(j=>j.parent!=='head'||!head.parts.push(...j.parts))
}
