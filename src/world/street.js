import { cream, iron, snow, glow, gold, cherry, solid, pine, sides } from './kit.js'
import { gymkhana } from './gymkhana.js'

export function street({b,sign,stripe,light,pick,rand,world,lamp,bench,tree,garland,snowman}) {
  // Cross-town signs. The color of the lamps changes from downtown gold
  // to the pink marquees of Broadway and the blue of the East River.
  const corner=(x,z,name,color='#ffd595',glowAt=[x,z+.63])=>{
    // One piece. The post used to step aside and leave its foot standing.
    const part=(px,y,pz,w,h,d,c,more)=>b(px,y,pz,w,h,d,c,{...more,batch:'corner '+name,whole:true})
    part(x,1.61,z,.13,3.22,.13,iron,solid)
    part(x,.28,z,.28,.56,.28,iron)
    part(x+1.02,3.08,z,2.99,.6,.15,pine)
    sign(x+1.02,3.08,z+.092,2.94,.54,name,cream,pine)
    part(x-.42,2.16,z,.52,1.32,.5,gold)
    part(x-.42,2.16,z+.25,.45,1.21,.08,iron)
    for(let j=0;j<3;j++) part(x-.42,2.55-j*.39,z+.32,.245,.245,.11,j===2?'#4ef7a4':'#615066',j===2?glow:undefined)
    part(x-.42,2.84,z,.58,.11,.58,snow)
    light(glowAt[0],2.94,glowAt[1],color,4.9)
  }
  corner(-19.7,-3.52,'N MOORE ST')
  corner(-20.6,-20.7,'HUDSON ST')
  corner(-20.5,-38.8,'11 AVE','#ff75bc')
  corner(5.18,-21.16,'E 15 ST')
  corner(26.32,-5.8,'DELANCEY ST','#fe69b8')
  corner(24,-39.18,'1 AVE','#769cff')
  // Across the street from the pawn shop, where it hides nobody. Its light
  // stays with Abracodex.
  corner(20.2,18.6,'ESSEX ST',undefined,[18,11.23])
  corner(64,16,'QUEENS','#6afdd7')
  corner(63.5,-24.2,'QUEENS PLAZA','#83bfff')
  corner(40,43.1,'SURF AVE')
  corner(-20,37.1,'STATEN ISLAND')
  corner(33,-80.5,'THE BRONX')
  // Small traces of life between destinations.
  for(const [x,z] of [[-14.3,-4.55],[-17,11],[9.83,11.54],[16.23,-2.63],[2.5,-12.42],[-15.44,-20.14],[64.1,3.76],[-29.16,43.62]]) {
    b(x,.48,z,.34,.94,.34,cherry,solid)
    b(x,.18,z,.53,.16,.53,'#8b2539')
    b(x,.9,z,.51,.13,.51,iron)
    b(x,1,z,.39,.11,.39,snow)
    b(x,.68,z,.64,.27,.23,gold)
    b(x,.57,z+.17,.23,.23,.13,iron)
  }
  const grates=[[-18,-28],[2,-4],[-22,14],[8.5,14],[-12,14],[6,-36],[30,-18],[49,40],[60,-13]]
  // The one on the East Village lot stays cold. It is somebody's floor.
  world.grates=grates.filter(([x,z])=>x!==30||z!==-18)
  for(const [x,z] of grates) {
    stripe(x,z,.81,.81,iron,.014)
    for(let i=-2;i<=2;i++) stripe(x+i*.134,z,.067,.59,'#586989',.017)
  }
  // Ten trails of boots and paws cross the snow here. They are pressed into it
  // by SnazTracks.cpp and listed in SnazTracks.h. Their dice stay in the
  // sequence, so every tree and window built after them keeps its look.
  for(let i=0;i<140;i++) rand()

  // Outer boroughs have open snowy building lots, marked by strings of lights.
  for(const [x,z,w,d] of [[-28,55,18,16],[69,3,11,22]]) {
    for(const i of sides) {
      const xx=x+i*w/2
      lamp(xx,z-d/2,4.18)
      lamp(xx,z+d/2,4.18)
      garland(xx,4,z-d/2,xx,4,z+d/2,.68,27)
      stripe(xx,z,.14,d,'#a2bcd7')
      stripe(x,z+i*d/2,w,.14,'#a2bcd7')
      light(xx,3,z+d/2,'#ffcd7b',5)
    }
    snowman(x-2.69,z-d/2-1.22)
  }
  gymkhana({b,sign,stripe})
  bench(69,16)
  bench(-29,65,-1)
  tree(-39,45,5.26)

  // Mooring posts and ice floes make the harbor legible even when snow falls.
  for(const {x,z,w,d} of world.land.slice(0,5)) {
    for(const i of sides) {
      for(let p=1.08;p<w;p+=2.27) {
        const xx=x-w/2+p,zz=z+i*(d/2+.11)
        if(world.land.slice(6).some(r=>Math.abs(xx-r.x)<r.w/2+.28&&Math.abs(zz-r.z)<r.d/2+.28)) continue
        if(z>45&&x>0&&i>0)continue
        b(xx,-.48,zz,.26,1.25,.26,'#614b62')
        b(xx,.16,zz,.29,.105,.29,snow)
      }
      for(let p=1.52;p<d;p+=3.53) {
        const xx=x+i*(w/2+.11),zz=z-d/2+p
        if(world.land.slice(6).some(r=>Math.abs(xx-r.x)<r.w/2+.28&&Math.abs(zz-r.z)<r.d/2+.28)) continue
        b(xx,-.44,zz,.27,1.18,.27,'#614b62')
        b(xx,.16,zz,.3,.092,.3,snow)
      }
    }
  }
  // SnazWater.cpp draws the ice floes. These dice used to place them, and every
  // tree and window built after this still counts on the same throws.
  for(let i=0;i<420;i++) {
    const x=rand()*172-86,z=rand()*177-96
    if(world.land.some(r=>Math.abs(x-r.x)<r.w/2+1.08&&Math.abs(z-r.z)<r.d/2+1.08))continue
    for(let k=0;k<3;k++) rand()
  }
}
