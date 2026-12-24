import { cream, gold, pine, sides, snow } from './kit.js'
import { villageBrick } from './villageBrick.js'
import { villageLights } from './villageLights.js'

export function eastVillage(kit) {
  const { stripe, light } = kit
  villageBrick(kit)
  villageLights(kit)

  // Cell centres on the native grid run north 5–19 and east 31–45.
  // Inlaid brass ticks mark every metre. No raised trim inside the outline.
  const x=38, z=-12
  stripe(x,z,15.36,15.36,pine,.009)
  stripe(x,z,15.17,15.17,gold,.013)
  stripe(x,z,15,15,'#deebf6',.017)
  for(const side of sides) {
    for(let i=-7;i<=7;i++) {
      const major=i%5===0, length=major?.38:.17, width=major?.103:.06
      const edge=side*(7.5-length/2)
      stripe(x+i,z+edge,width,length,major?pine:'#89afbd',.022)
      stripe(x+edge,z+i,length,width,major?pine:'#89afbd',.022)
    }
    for(const end of sides) {
      const u=x+side*7.5,v=z+end*7.5
      stripe(u,v,.35,.35,pine,.024)
      stripe(u,v,.24,.24,gold,.028)
      stripe(u,v,.115,.115,cream,.032)
    }
  }

  // The street meets a short run of snowy paving stones at the west gate.
  for(let i=0;i<4;i++) for(let j=0;j<4;j++) {
    stripe(27+i,-14.5+j,.98,.98,(i+j)%2?'#b5c9db':'#c4d5e2',.009)
  }
  for(const side of sides) {
    stripe(28.5,-13+side*1.88,3.94,.12,snow,.014)
    for(let j=0;j<4;j++) stripe(27+j,-13+side*1.65,.16,.16,gold,.018)
  }
  light(29.2,2.8,-13,'#ffcf92',5)
  // Light the two working positions and catch the eaves above the porch.
  light(33.4,3.5,-6.8,'#ffd3a3',5.8)
  light(38,4.4,-9.2,'#ffb478',6.2)
  light(41,3.6,-6.4,'#ffd4ac',5.3)
}
