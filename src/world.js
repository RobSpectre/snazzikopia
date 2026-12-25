import {nightSky} from './world/sky.js'
// A pocket New York. Coordinates are metres, Y up, north is -Z.
// Keep this module platform-independent. The native build bakes the same layout.
import { makeKit, smallLife } from './world/kit.js'
import { boroughs } from './world/boroughs.js'
import { manhattan } from './world/manhattan.js'
import { coneyIsland } from './world/coney.js'
import { street } from './world/street.js'
import { race } from './world/race.js'
import { lunaPark } from './world/luna.js'
import { sideshow } from './world/sideshow.js'
import { eastVillage } from './world/eastVillage.js'
import { snowbanks } from './world/snow.js'

export function createWorld() {
  const world = {
    boxes: [], signs: [], places: [], land: [], groups: [], lights: [],
    golf: { x: -53, z: 51, w: 24, d: 18 },
    marathon: [], attractions: [], cyclone: []
  }
  const kit = makeKit(world)
  const {place} = kit
  place('home', 'Tribeca', 0, 6, 'A snowy square for your next creation.')
  place('brandy', 'Brandy Library', -11, -3, 'An amber glow on North Moore Street.')
  place('coney', 'Coney Island', 33, 58, 'Winter lights on the Riegelmann Boardwalk.')
  place('golf', 'Punk Rock Mini Golf', -53, 62, 'Three chords and a putter on Staten Island.')
  place('marathon', 'NYC Marathon', -32, 40, 'Five boroughs, one finish line.', -Math.PI/2)
  place('park', 'Central Park', -6, -54, 'Snow angels, ice skates and a medal.')
  for(const [id,name,x,z,act] of [
    ['irving', 'Irving Plaza', 13, -24, 'Nekrogoblikon'],
    ['townhall', 'The Town Hall', -9, -24, 'Joel & Julia’s Advent Carolndar'],
    ['bowery', 'Bowery Ballroom', 20, -8, 'The Raveonettes'],
    ['lpr', 'Le Poisson Rouge', -26, -8, 'Angine de Poitrine'],
    ['terminal5', 'Terminal 5', -26, -42, 'Puscifer'],
    ['carnegie', 'Carnegie Hall', -9, -42, 'The Mountain Goats'],
  ]) {
    place(id,name,x,z+6.7,act,0,{act,stage:{x,y:.68,z:z+1.8,ry:0}})
  }
  place('magic', 'Beauty & Essex', 14.85, 8.3, 'Find the pawn shop on Essex Street.')
  place('jim', 'Beetle House', 8, -4.4, 'Every night is Halloween in the East Village.')
  place('shed', 'The Shed', -26, -20.8, 'The theater that rolls on wheels at Hudson Yards.')
  // Boaty is wide. He keeps his spot under the arch and she arrives by the blanket.
  place('picnic', 'Brookfield Place', -28.4, 17, 'A winter picnic under the palms.', 0, {host:[-26.84,15.93]})
  place('firehouse', 'Hook & Ladder 8', -15, 8, 'Look for the red garage on North Moore.')
  place('cyclone','Coney Island Cyclone',156,22,'Take the front seat. C changes your view. Space repeats the lap.')
  place('sideshow','Coney Island Sideshow',11,58,'Obsidian Absurd onstage at Surf Avenue. Roommates get the best seats.')
  place('luna','Luna Park',85,58,'Open the midway guide with L. All rides are on the house.')
  place('lot','East Village',28,-13,'A snowy lot by the East River. Build a home together under the lights.')
  boroughs(kit)
  manhattan(kit)
  coneyIsland(kit)
  street(kit)
  race(kit)
  sideshow(kit)
  lunaPark(kit)
  eastVillage(kit)
  smallLife(kit)
  snowbanks(kit)
  nightSky(kit)
  return world
}
