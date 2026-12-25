import { snow, frost, lemon } from './kit.js'

// What a box is made of. The bake adds a number to its row and one shader draws
// brick, windows and planks on the flat faces, so detail costs no triangles.
// Ids below seven belong to the sculpted cast. b(...,{finish:'brick'}) chooses
// one, {finish:'none'} keeps bare paint, and anything else goes by its color.
// Drawn finishes, seven and up, need the flat faces of a box. The building
// pieces own 20 to 33 and tools/shade_pieces.py draws them. The part's paint
// carries the id in its alpha, so nothing above 63 can be stored.
const finishes={none:0,knit:2,denim:3,leather:4,metal:5,gloss:6,
  window:7,brick:8,stone:9,boards:10,cobbles:11,drift:12,turf:13,bulb:14,water:15,chase:16,
  tile:20,hex:21,herring:22,plaid:23,quilt:24,cable:25,terrazzo:26,tin:27,paper:28,glassbrick:29,
  ribs:30,candy:31,icing:32,leopard:33}
export function finishId(name) {
  if(!(name in finishes))throw Error('Unknown finish '+name)
  return finishes[name]
}
const paints={
  brick:['#945457','#794044','#a45242','#9e443f','#853b4a','#855757','#a55c4e','#bf7455','#915039','#384065','#673c4c'],
  stone:['#ad8a7e','#b59578','#bc8a69','#c39b80','#9d7567','#d6deee','#c9d5ea','#dbe4f5','#ccd7ea','#d3e0f2','#879aba',
    '#9daec8','#afbed6','#b5c9db','#c4d5e2','#c6b6b4','#c9bcae','#82768a','#67576c','#453b57'],
  siding:['#523063','#215358','#651b45'],
  boards:['#c68863','#d2916c','#d19774','#d5986d','#c18867','#d39c75','#d09a72','#c68b67','#884631',
    '#733632','#966350','#9b5031','#915351','#b57a61','#c48866','#d39068','#242440'],
  cobbles:['#566284','#515e7d','#606f8a','#647698','#657290'],
  drift:[frost,snow,'#f2ce9e','#edc392','#b6ac9b','#deebf6','#afbed8'],
  gloss:['#91cadf'], knit:['#99243b'], turf:['#298176'],
}
const byPaint=new Map(Object.entries(paints).flatMap(([name,list])=>list.map(c=>[c,name])))
// Lamplight, a television or two, and rooms where everyone is out.
const panes=new Set([lemon,'#ffae60','#ffda95','#738fff','#87e7ff','#ffc676','#ffc472','#ffb46c','#ffbb79','#ffdb95',
  '#e28743','#ffb359','#ffad54','#502c3d','#23395d','#385372','#516483'])

const thin=p=>Math.min(p.w,p.d), wide=p=>Math.max(p.w,p.d)

// Loose snow on a roof, rail or sill is a slab with nothing to stand on.
// Ground cover and anything solid keeps its exact flat top.
export function cap(p) {
  return p.color===snow && !p.glow && !p.solid && !p.shape && !p.batch && !p.sky && !p.finish
    && p.h<=.36 && p.y-p.h/2>.1 && p.h<wide(p) && thin(p)>.045
}
function name(p) {
  if(p.finish)return p.finish
  if(p.shape||p.sky||p.hidden)return 'none'
  if(panes.has(p.color) && !p.rz && p.h>=.4 && wide(p)>=.38 && thin(p)<=.24)return 'window'
  if(p.glow)return 'none'
  const kind=byPaint.get(p.color)
  // Snow and sand lie on the ground. Everything else may stand up.
  if(kind==='drift' && (p.y+p.h/2>.1 || Math.min(p.w,p.d)<1.5))return 'none'
  if(kind==='siding')return p.h>1.2?'boards':'none'
  return kind||'none'
}
export function finish(p) {
  return finishId(name(p))
}
