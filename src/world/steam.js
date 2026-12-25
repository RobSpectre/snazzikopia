// Where warm air leaves the city: the grates in the street and the clay pots
// on the chimneys. SnazSteam.cpp blows a few soft puffs out of each of them.
// A pot goes away with its roof when the building steps aside.
export const pot='#b5624a'

export function steam(world) {
  const out=(world.grates||[]).map(([x,z])=>({x,y:.05,z,size:1}))
  for(const p of world.boxes) {
    if(p.color!==pot || p.shape!=='tube' || p.group) continue
    // Two pots share a chimney. One of them is in use.
    if(!out.some(q=>q.roof && Math.hypot(q.x-p.x,q.z-p.z)<1.2)) out.push({x:p.x,y:p.y+.2,z:p.z,size:.8,roof:true})
  }
  return out
}
