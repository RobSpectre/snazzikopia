// Six friends from the Snazzimon Go walks. Coordinates are in metres in the
// bind pose, with +Y up and +Z toward the audience. Each prop belongs to the
// joint that carries it, including the speakers and the yacht's upper decks.
import { figure } from './figure.js'
import {blue, gold, ivory, mint, pink, red, sculpt} from './snazzimon/kit.js'
import {rave} from './snazzimon/raveesonic.js'
import {abra} from './snazzimon/abracodex.js'
import {beetel} from './snazzimon/beeteljim.js'
import {basq} from './snazzimon/basquiatrix.js'
import {boaty} from './snazzimon/boaty.js'
import {doc} from './snazzimon/stankman.js'

export {band} from './snazzimon/bands.js'

export const cast={
  bowery:['rave','#4a4585',mint,pink],
  magic:['abra','#2d3358',blue,ivory],
  jim:['beetel','#3a3350','#43db72',ivory],
  shed:['basq','#2373c2',gold,red],
  picnic:['boaty','#26314d','#b7cce8',gold],
  firehouse:['doc','#a36b47','#ded663','#995570']
}

// Each waits a step to the side of where she arrives, unless the place says where.
export function monster({id:stop,x,z,host=[x+1.16,z-.27]}) {
  const [id,...palette]=cast[stop]
  const rig=sculpt(figure(id,stop,...host,0,-.45))
  const build={rave,abra,beetel,basq,boaty,doc}
  build[id](rig,...palette)
  return rig.actor
}
