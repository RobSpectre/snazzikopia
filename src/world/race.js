// Condensed route follows the five-borough order, crossing the Narrows,
// Pulaski, Queensboro, Willis Avenue and Madison Avenue in turn.
export function race({world,b}) {
  world.marathon = [
    [-32,40,'Staten Island'], [-7,40,'Verrazzano Bridge'],
    [16,40,'Brooklyn'], [36,40,'Surf Avenue'], [60,40,'Greenpoint'],
    [60,28,'Pulaski Bridge'], [60,1,'Queens'], [60,-28,'Queens Plaza'],
    [42,-28,'Queensboro Bridge'], [29,-28,'Manhattan'], [29,-52,'First Avenue'],
    [29,-75,'Willis Avenue Bridge'], [29,-84,'The Bronx'], [18,-84,'East 138th Street'],
    [18,-75,'Madison Avenue Bridge'], [18,-61,'Fifth Avenue'], [5,-61,'Central Park'],
    [5,-54,'The Pond'], [-6,-54,'Finish']
  ].map(([x,z,name]) => ({x,z,name}))

  // The compass points at the current arch until the runner is within 1.8 m.
  // Show the exit early at bends, with the elbow inside that trigger and the
  // arrowhead past the side post. The dark edge reads on snow and on asphalt.
  const route=world.marathon
  for(let i=1;i<route.length-1;i++) {
    const {x,z}=route[i], prev=route[i-1], next=route[i+1]
    const dx=Math.sign(x-prev.x), dz=Math.sign(z-prev.z)
    const tx=Math.sign(next.x-x), tz=Math.sign(next.z-z)
    if(dx===tx && dz===tz) continue
    const u=x-.85*dx, v=z-.85*dz
    function stroke(a,c,e,f) {
      const ry=Math.atan2(c-f,e-a), length=Math.hypot(e-a,f-c)
      b((a+e)/2,.009,(c+f)/2,length+.34,.022,.34,'#221835',{ry})
      b((a+e)/2,.021,(c+f)/2,length+.16,.012,.16,'#3aecc7',{ry,glow:true})
    }
    stroke(x-2.6*dx,z-2.6*dz,u,v)
    stroke(u,v,u+2.65*tx,v+2.65*tz)
    for(const side of [-.56,.56])
      stroke(u+2*tx+side*dx,v+2*tz+side*dz,u+2.65*tx,v+2.65*tz)
  }
}
