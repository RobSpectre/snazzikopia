// Everyone and everything the sculptor makes, in the order they are baked.
// tools/bake.mjs writes them to Cast.bin. tests/sculpt.test.js builds the same
// list to notice an edit that was never baked.
import {actors} from './actors.js'
import {outfits} from './snazzica.js'
import {partner as roommate,walkers as pedestrians} from './people.js'
import {propRigs} from './props.js'
import {pieceRigs} from './pieces.js'
import {keepsakeRigs} from './blocks/keepsakes.js'
import {vehicleRigs} from './vehicles.js'
import {existsSync} from 'node:fs'

// Files that come and go with the cast. One that isn't there adds nobody.
const guests=async(file,name)=>existsSync(new URL(file,import.meta.url))?(await import(file))[name]??(()=>[]):()=>[]
const [more,people,fans,crowd,city,shore,charms,errands]=await Promise.all([['./pieces2.js','pieceRigs2'],['./staff.js','staff'],
  ['./fans.js','fanRigs'],['./fans.js','crowd'],['./cityprops.js','cityPropRigs'],
  ['./shoreprops.js','shorePropRigs'],['./accessories.js','accessoryRigs'],
  ['./errands.js','errandRigs']].map(q=>guests(...q)))

export function company(world) {
  const crew=actors(world), walkers=pedestrians(), partner=roommate(), wings=new Map()
  for(const rig of crew) if(!rig.mesh && crew.some(r=>r!==rig && r.stop===rig.stop && /^(guitar|drums)$/.test(rig.id) && /^(guitar|drums)$/.test(r.id))) {
    // The three musicians share ids. Stage left, the drummer, stage right.
    const n=wings.get(rig.stop)??-1
    rig.mesh=rig.stop+'-'+n
    wings.set(rig.stop,n+1)
  }
  // Whoever works at a stop: {id, name, posts} and a figure, under `actor` or in the record itself.
  const staff=people().map(({actor,...p})=>({...actor,...p}))
  const props=[...propRigs(),...pieceRigs(),...more(),...fans(),...city(),...shore(),...charms(),...errands(),...keepsakeRigs()]
  const cast=[...crew,...outfits(),...walkers.map(w=>({walker:true,...w})),{...partner,id:partner.id||'rob'},
    ...staff,...props.map(p=>({prop:true,...p})),...vehicleRigs()]
  return {crew,walkers,partner,staff,crowd:crowd(),cast}
}
