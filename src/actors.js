import {cast,monster,band} from './snazzimon.js'
import {mammal,snake} from './pets.js'
import {obsidian} from './obsidian.js'
import {snazzica} from './snazzica.js'

export function actors(world) {
  return [snazzica(),mammal('fleur','home',-1.15,6.15),mammal('molly','home',1,5.66),
    mammal('ada','coney',34.17,57.8,5),snake(),
    ...world.places.filter(p=>cast[p.id]).map(monster),
    ...world.places.filter(p=>p.stage).flatMap(p=>[-1,0,1].map(n=>band(p,n))),obsidian()]
}
