import {amina,carmen,dev,slice} from './people/early.js'
import {dot,ellis,murray,stavros,zuzu} from './people/late.js'
import {bea,kofi,nico} from './people/last.js'
import {rob} from './people/rob.js'

// The twelve New Yorkers who walk the streets, in the order the art
// direction lists them. The native street code picks them by id.
export const walkers=()=>[slice(),carmen(),amina(),dev(),zuzu(),murray(),dot(),ellis(),stavros(),bea(),nico(),kofi()]

// Rob keeps the pivots SnazHome.cpp poses, on the shared rig axes.
export const partner=()=>rob()
