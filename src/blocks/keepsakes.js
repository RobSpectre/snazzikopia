// Date-night keepsakes. Nobody can buy one. src/evening.js says who to ask,
// and a build that already holds one always loads. See shape.js for the record.
import {box,row,pair,glow,shade,piece,brass,cream,ink,oak,pine,red,walnut} from './shape.js'
import {felt,metal,prop,wobble} from '../props.js'

const keepsake = (id, name, line, parts, fields) =>
  piece(id, name, 'Keepsakes', parts, {line, mesh: 'prop/piece-' + id, solid: false, keepsake: true, ...fields})
const baubles = ['#ff3969', '#ffa833', '#46ffd6', '#ba65f3', '#faf393']
const slate = '#8fa3bd', smoke = '#5a6685', orange = '#ff8a4c', card = '#d9a56c'

export const keepsakes = [
  // Decorated by two people who are thirty centimetres tall.
  keepsake('pawtree', 'Paw-Height Tree', 'Ten ornaments, all within reach. Somebody’s reach.', [
    box(1, 2.5, 1, 14, 4, 14, pine),
    box(3, 6.5, 3, 10, 3.5, 10, '#2a8067'),
    box(5, 10, 5, 6, 2.75, 6, '#3a947a'),
    box(6.75, 0, 6.75, 2.5, 3, 2.5, walnut),
    row(5, i => box(1.4 + 2.7*i, 2.75 + 1.7*(i % 2), 14.5, 1.75, 1.75, 1.5, baubles[i], glow)),
    row(3, i => box(14.5, 2.9 + 1.6*(i % 2), 3 + 3.6*i, 1.5, 1.75, 1.75, baubles[(i + 2) % 5], glow)),
    pair(i => box(3.9 + 5*i, 6.6, 12.5, 1.6, 1.6, 1.25, baubles[(3*i + 1) % 5], glow)),
    // A paw, where a star would go.
    box(6.4, 12.75, 7.2, 3.2, 1.7, 1.6, cream),
    row(3, i => box(5.9 + 1.55*i, 14.6 + (i === 1 ? .35 : 0), 7.2, 1.1, 1.05, 1.6, cream))
  ], {light: {color: '#ffd98a', radius: 2.5, y: .3}}),

  // Dot meant to stop at the ears.
  keepsake('longhat', 'October’s Hat', 'Dot started in October. It’s still a hat.', [
    box(4, 0, 1.5, 8, 5, 8, brass),
    box(3.5, 5, 1, 9, 1, 9, shade(brass, 34)),
    box(5, 5.5, 2.5, 6, 5, 6, red),
    pair(i => box(6 + 3.4*i, 9.5, 5, .6, 6, .6, oak, {rz: i ? -.34 : .34})),
    // Over the edge, down the front, along the floor and round the corner.
    box(6.25, 6, 8, 3.5, 2, 4.5, red),
    box(6.25, 0, 10.5, 3.5, 6, 2, shade(red, -22)),
    row(4, i => box(7.35 - 2.4*i, 0, 12.5, 2.4, 1.75, 3, i % 2 ? red : shade(red, 26))),
    row(4, i => box(.15, 0, 10.1 - 2.4*i, 2.6, 1.75, 2.4, i % 2 ? red : shade(red, 26))),
    box(.25, .1, .2, 2.5, 2.4, 2.6, cream)
  ], {color: red}),

  // One foot up. He is considering it.
  keepsake('gerald', 'Gerald', 'He knows what he did.', [
    box(1, 0, 3, 14, 3, 11, shade(cream, -26)),
    box(0, 3, 2, 16, 1, 13, cream),
    box(5, 6, 4, 6, 5, 8, slate),
    box(6, 10, 8.5, 4, 3, 3.75, '#8a62b4'),
    box(6.1, 12.4, 9, 3.8, 3.2, 4, '#7187a8'),
    box(7.4, 13, 13, 1.2, 1, 1.75, '#ffb48a'),
    pair(i => box(5.75 + 3.75*i, 13.6, 10.75, .75, 1.1, 1.1, orange)),
    pair(i => box(4.25 + 6.25*i, 7, 3.25, 1.25, 3, 7, '#a9b9cf')),
    pair(i => box(4 + 6.6*i, 7.5, 5.5, 1.4, 2, 1, smoke)),
    box(6.4, 7.5, .75, 3.2, 1.5, 4, smoke),
    box(6.4, 4, 8, .9, 2, .9, orange), box(5.6, 4, 8.9, 2.5, .5, 1.9, orange),
    box(8.9, 5.5, 11, .9, .9, 1.9, orange), box(8.2, 5, 12.9, 2.3, 1.9, .5, orange)
  ], {color: slate}),

  // Thirty minutes or it’s free. It was free.
  keepsake('latepie', 'Thirty-One Minutes', 'One slice short, one minute late.', [
    box(1, 0, 3, 14, 1.25, 12.5, card),
    box(1, 1.25, 2, 14, 11.5, 1, card),
    box(1.75, 2.25, 3, 12.5, 9.75, .25, cream),
    // The paw on the lid. Marcello has never explained it.
    box(6.25, 4.5, 3.25, 3.5, 2.75, .25, red),
    row(3, i => box(5.6 + 1.8*i, 7.9 + (i === 1 ? .7 : 0), 3.25, 1.2, 1.5, .25, red)),
    [[5.5, 4.75, 5, 1.5], [3.75, 6.25, 8.5, 2.25], [3.5, 8.5, 9, 2.25]].map(([x, z, w, d]) => [
      box(x, 1.25, z, w, 1, d, '#c9762f')]),
    box(3.75, 1.25, 10.75, 4.25, 1, 2.25, '#c9762f'), box(5.5, 1.25, 13, 2.5, 1, 1.5, '#c9762f'),
    box(4.75, 1.5, 6.5, 6.5, 1.1, 4.5, '#ffc64f'), box(4.75, 1.5, 11, 3, 1.1, 1.75, '#ffc64f'),
    [[5.4, 7.2], [8.9, 7], [7, 9.1], [5.6, 11]].map(([x, z]) => box(x, 2, z, 1.6, .9, 1.6, '#c23a2e')),
    // What is left of the eighth one.
    box(11, 1.25, 12.5, 1.2, .5, 1.2, '#c9762f')
    // Paint takes the box. The cheese stays cheese.
  ], {color: card, tint: '#d9987a'}),

  // It has no steering. It never did.
  keepsake('sled', 'On Purpose', 'Zuzu says the mitten can keep it company.', [
    pair(i => box(2 + 10.5*i, 0, .5, 1.5, 1.25, 13, red)),
    pair(i => box(2 + 10.5*i, 0, 13.5, 1.5, 5.5, 1.5, red)),
    pair(i => pair(j => box(2.25 + 10.5*i, 1.25, 2.5 + 7.5*j, 1, 1.25, 1.5, shade(red, -30)))),
    row(4, i => box(1.6 + 3.3*i, 2.5, .75, 2.9, 1, 12, i % 2 ? shade(oak, -16) : oak)),
    box(1.25, 4.25, 13.25, 13.5, 1, 2, shade(red, 18)),
    // The mitten somebody left behind.
    box(6.1, 3.5, 4.5, 3.4, 1.4, 4, '#41c5aa'),
    box(9.5, 3.5, 5.25, 1.2, 1.2, 1.9, '#41c5aa'),
    box(5.8, 3.5, 2.9, 4, 1.7, 1.6, cream)
  ], {color: red}),

  // Five minutes. He asked for two more.
  keepsake('easel', 'Five-Minute Portrait', 'He caught the coat. The rest is up to the light.', [
    pair(i => box(2.6 + 9.4*i, 0, 8, 1.4, 14.5, 1.4, walnut)),
    box(7.3, 0, 1.5, 1.4, 13, 1.4, shade(walnut, -18)),
    box(6.8, 12.2, 2.9, 2.4, 1.2, 5.1, shade(walnut, -18)),
    box(1.5, 4.25, 8.75, 13, 1, 3.25, shade(walnut, 14)),
    box(2, 5.25, 9.5, 12, 10.5, .75, cream),
    // Hair behind, coat in front, and a face with nothing drawn on it.
    box(5.4, 8.6, 10.25, 5.2, 5.4, .25, '#3a2430'),
    box(6.6, 9.3, 10.5, 2.8, 3.2, .25, '#ffcbb9'),
    box(4.2, 5.9, 10.5, 7.6, 2.9, .3, '#ff6b8d'),
    box(7.2, 8.8, 10.5, 1.6, .5, .25, '#f0997c'),
    box(5.4, 12.5, 10.5, 5.2, 1.7, .3, '#3a2430'),
    box(7.5, 5.9, 10.8, 1, 2.9, .2, '#c8385f'),
    // The brush he forgot he was holding.
    box(10.6, 5.25, 11, .5, .5, 3, oak), box(10.45, 5.25, 14, .8, .8, .9, '#ff6b8d')
    // Paint takes the wood and leaves the portrait alone.
  ], {color: walnut, tint: '#855838'}),

  // Regional. He covers this counter and the one next door.
  keepsake('register', 'The Manager', 'Asleep on the keys. Everything is four dollars.', [
    box(1, 0, 1, 14, 6, 14, walnut),
    box(0, 6, 0, 16, 1, 16, shade(walnut, 26)),
    box(3, 7, 2, 10, 5, 5.5, '#ffb548'),
    box(3.5, 7, 7.5, 9, 2, 5, '#c97f2c'),
    box(4.25, 12, 3, 7.5, 3.25, 2, '#ffb548'),
    box(4.9, 12.6, 5, 6.2, 2, .25, '#9ff0c0', glow),
    row(3, i => box(4.25 + 2.9*i, 9, 11, 1.7, .4, 1.1, i === 1 ? '#c23a2e' : cream)),
    // The cat. Four staff, one chair, and he is in it.
    box(3.4, 9, 7.6, 7.6, 3, 3.3, orange),
    box(5, 11.25, 7.9, 1.1, 1, 2.7, '#d9602a'), box(7.4, 11.25, 7.9, 1.1, 1, 2.7, '#d9602a'),
    box(10.2, 9.1, 8.4, 3.2, 2.9, 3.4, shade(orange, 14)),
    pair(i => box(10.4 + 1.9*i, 12, 8.9, .9, .9, .9, '#d9602a')),
    pair(i => box(10.8 + 1.5*i, 10.6, 11.8, .9, .25, .15, ink)),
    box(2, 9, 8.2, 1.4, 1.2, 4.4, '#d9602a')
    // Paint takes the counter. The brass and the cat keep their color.
  ], {solid: true, color: walnut, tint: '#85504c'})
]

// The same seven, sculpted for Cast.bin as prop/piece-<id>. src/cast.js adds
// them to the company. They stand on the floor of their cell and face +Z.
const up = Math.PI/2, turn = 2*Math.PI, sides = [-1, 1]
const needles = ['#114d48', '#1a5a50', '#23685a', '#347d63'], raspberry = '#c73359', cherry = '#e2255a'
const crisp = {skin: null}, shiny = {...metal, skin: null}, gloss = {skin: null, detail: 'gloss', rough: .3}
// The sculptor drops crisp shells first at a distance, smallest first. Flat
// marks are thin discs because a disc costs a seventh of a flat oval, and
// bigger things that have to be there get a skin of their own.
const keep = (skin, opts) => ({skin, k: .004, rough: .7, ...opts})
const knit = {detail: 'knit', fuzz: .5, rough: .9, k: .02}, fur = {detail: 'fur', fuzz: .9, rough: .9, k: .03}

// Four toes and a pad, turned to look at whoever is about to be blamed.
function paw({b}, x, y, z, s, color, yaw, glow = false) {
  const put = (u, v, w, h) => b(x + u*s*Math.cos(yaw), y + v*s, z - u*s*Math.sin(yaw), .26*s, h*s, w*s, color, glow, 0, up + yaw, 'tube', gloss)
  put(0, -.17, .66, .54)
  for (const [u, v, w] of [[-.41, .11, .24], [-.15, .37, .27], [.15, .37, .27], [.41, .11, .24]]) put(u, v, w, .34)
}

function pawtree(rig) {
  const {b, span, post, rope} = rig
  b(0, .035, 0, .74, .07, .74, raspberry, false, 0, 0, 'soft', {skin: 'skirt', ...felt})
  post(0, .02, 0, .2, .055, '#824337', {skin: 'trunk', rough: .95})
  b(0, .5, 0, .74, .4, .4, needles[0], false, up, 0, 'cone', {skin: 'tree', k: .02, fuzz: .5, rough: .9})
  const count = [9, 8, 6, 5]
  for (let i = 0; i < 4; i++) for (let j = 0; j < count[i]; j++) {
    const f = i/3, a = (j + .5*(i & 1) + .12*wobble(i, j))*turn/count[i], r = (.47 - .33*f)*(1 + .05*wobble(j, i)), y = .31 + .43*f
    span([.02*Math.cos(a), y + .07, .02*Math.sin(a)], [r*Math.cos(a), y - .12 + .05*f, r*Math.sin(a)],
      .13 - .05*f, .25 - .08*f, needles[1 + (i + j) % 3], 'lock', {skin: 'tree', k: .014, fuzz: .5, rough: .9})
  }
  span([0, .74, 0], [0, .9, 0], .15, .15, needles[2], 'cone', {skin: 'tree', k: .02, fuzz: .5, rough: .9})
  // All ten, on the side with the most traffic, as high as a cat can stand.
  for (let i = 0; i < 10; i++) {
    const a = -.42 + i*.27, low = i % 2, r = low ? .41 : .375, y = low ? .13 : .225
    b(r*Math.cos(a), y, r*Math.sin(a), .088, .0895, .088, baubles[(i*3) % 5], true, 0, 0, 'oval', gloss)
    post(r*Math.cos(a), y + .039, r*Math.sin(a), .022, .015, '#ffb548', shiny)
  }
  // One garland, up to where the interest ran out.
  rope(Array.from({length: 13}, (_, i) => {
    const a = .2 + i*.42, r = .345 - .004*i
    return [r*Math.cos(a), .355 + .008*i, r*Math.sin(a)]
  }), .011, '#ffc251', crisp)
  post(0, .8, 0, .07, .018, '#ffb548', shiny)
  paw(rig, 0, .89, 0, .185, cream, Math.PI/4, true)
}

function longhat({b, span, rope, drum}) {
  drum('basket', .06, 0, -.14, .3, .21, .27, '#c98a44', {rough: .8, detail: 'knit'})
  const ring = (y, r, t, c) => rope(Array.from({length: 13}, (_, i) => [.06 + r*Math.cos(i*turn/12), y, -.14 + r*Math.sin(i*turn/12)]), t, c, {skin: 'rim' + t, k: .02, rough: .8})
  ring(.305, .272, .024, '#e0a557')
  ring(.02, .215, .02, '#8a5a30')
  b(.06, .42, -.14, .4, .38, .4, raspberry, false, 0, 0, 'oval', {skin: 'ball', ...knit})
  for (const [t, y] of [[.5, .02], [-.35, .05]])
    rope(Array.from({length: 6}, (_, i) => {
      const a = -.5 + i*.7
      return [.06 + .196*Math.cos(a)*Math.cos(t), .42 + y + .18*Math.cos(a)*Math.sin(t), -.14 + .196*Math.sin(a)]
    }), .012, '#ff6b8d', {skin: 'ball', ...knit})
  for (const i of sides) {
    span([.06 - i*.05, .5, -.14 + i*.03], [.06 + i*.17, .93, -.17 + i*.05], .024, .024, oak, 'tube', crisp)
    b(.06 + i*.172, .94, -.17 + i*.051, .055, .055, .055, i > 0 ? '#41c5aa' : '#ffb548', false, 0, 0, 'oval', gloss)
  }
  // The hat. It leaves the basket and keeps its options open.
  rope([[.06, .5, -.02], [.05, .47, .1], [.04, .33, .17], [.03, .16, .2], [.05, .08, .3], [-.04, .075, .385], [-.17, .075, .4], [-.3, .075, .36],
    [-.385, .075, .25], [-.4, .075, .11], [-.4, .075, -.04], [-.395, .075, -.18]], .076, [raspberry, raspberry, '#ff6b8d'], {skin: 'hat', ...knit, k: .03})
  b(-.39, .1, -.32, .18, .18, .18, cream, false, 0, 0, 'oval', {skin: 'pom', ...fur})
}

function gerald({b, span, post}) {
  const grey = slate, pale = '#a9b9cf', dark = smoke, foot = '#ff7d5c', stone = shade(cream, -20)
  b(0, .075, 0, .84, .15, .72, stone, false, 0, 0, 'box', {skin: 'ledge', k: .02, rough: .85})
  b(0, .185, 0, .96, .08, .86, cream, false, 0, 0, 'box', {skin: 'ledge', k: .02, rough: .85})
  b(-.3, .24, -.25, .3, .07, .3, '#f4f2ff', false, 0, 0, 'soft', {skin: 'snow', rough: .85, fuzz: .35})
  // One egg with a proud chest, and nothing to say to the police.
  const s = 1.62, X = v => v*s, Y = v => .222 + v*s, Z = v => .055 + v*s
  const blob = (x, y, z, w, h, d, c, shape, opts, rz = 0, ry = 0) => b(X(x), Y(y), Z(z), w*s, h*s, d*s, c, false, rz, ry, shape, opts)
  const bar = (p, q, h, d, c, shape, opts) => span([X(p[0]), Y(p[1]), Z(p[2])], [X(q[0]), Y(q[1]), Z(q[2])], h*s, d*s, c, shape, opts)
  const plume = {k: .04, fuzz: .6, rough: .85}, sheen = {skin: 'body', paint: true, feather: .018}
  blob(0, .15, -.02, .168, .152, .235, grey, 'oval', plume)
  blob(0, .164, .05, .154, .15, .14, pale, 'oval', plume)
  bar([0, .154, -.08], [0, .128, -.255], .034, .092, grey, 'soft', plume)
  blob(0, .128, -.255, .16, .09, .062, dark, 'soft', sheen)
  bar([0, .18, .045], [0, .3, .108], .092, .092, pale, 'tube', plume)
  blob(0, .302, .11, .09, .088, .096, '#7187a8', 'oval', {...plume, k: .02})
  bar([0, .205, .058], [0, .235, .074], .2, .2, '#4fae9b', 'tube', sheen)
  bar([0, .245, .08], [0, .268, .092], .2, .2, '#9a68c4', 'tube', sheen)
  bar([0, .298, .144], [0, .286, .196], .025, .027, '#d9a08c', 'cone', crisp)
  blob(0, .309, .156, .027, .018, .02, cream, 'oval', crisp)
  for (const i of sides) {
    blob(i*.04, .316, .128, .012, .031, .031, orange, 'oval', gloss)
    blob(i*.045, .316, .131, .008, .016, .017, ink, 'oval', gloss)
    // Half a lid. He has been doing this a long time.
    blob(i*.041, .329, .127, .015, .012, .036, '#5f7494', 'oval', crisp)
    blob(i*.074, .164, -.045, .04, .102, .228, pale, 'oval', {...plume, k: .02}, i*.24, i*.16)
    for (const z of [-.062, -.1]) blob(i*.096, .155, z, .07, .092, .018, dark, 'soft', {...sheen, feather: .006}, 0, i*.12)
  }
  const toes = (x, y, z, dip) => {
    for (const a of [-.55, 0, .55]) bar([x, y, z], [x + .056*Math.sin(a), y - dip, z + .056*Math.cos(a)], .016, .019, foot, 'cone', crisp)
    bar([x, y, z], [x, y - dip*.6, z - .034], .014, .016, foot, 'cone', crisp)
  }
  bar([-.04, .09, .005], [-.044, .012, .014], .02, .02, foot, 'tube', crisp)
  toes(-.044, .011, .012, .002)
  bar([.04, .1, .03], [.058, .088, .118], .022, .02, foot, 'tube', crisp)
  bar([.058, .088, .118], [.062, .056, .15], .019, .019, foot, 'tube', crisp)
  toes(.062, .056, .15, .034)
}

function latepie({b, span, rope}) {
  const back = shade(card, -34), tilt = -.2, slab = (x, y, z, w, h, d, c, shape, opts) => b(x, y, z, d, h, w, c, false, tilt, up, shape, opts)
  b(0, .02, .07, .9, .04, .82, card, false, 0, 0, 'box', {skin: 'box', k: .006, rough: .85})
  for (const i of sides) b(i*.435, .055, .07, .03, .09, .82, card, false, 0, 0, 'box', {skin: 'box', k: .006, rough: .85})
  b(0, .05, .465, .9, .08, .03, back, false, 0, 0, 'box', {skin: 'box', k: .006, rough: .85})
  slab(0, .47, -.395, .9, .86, .03, card, 'box', {skin: 'lid', k: .006, rough: .85})
  slab(0, .47, -.373, .82, .78, .012, cream, 'box', {skin: null, rough: .8})
  // The house mark. Nobody at the pizzeria will say whose it is.
  const lean = v => -.362 - (v - .47)*Math.tan(-tilt)
  slab(0, .43, lean(.43), .27, .22, .02, raspberry, 'tube', crisp)
  for (const [u, v, w] of [[-.16, .56, .1], [-.06, .645, .11], [.06, .645, .11], [.16, .56, .1]]) slab(u, v, lean(v), w, .14, .02, raspberry, 'tube', crisp)
  // The pie, all but an eighth of it.
  const at = (a, r) => [r*Math.cos(a), .075, .07 + r*Math.sin(a)], gap = .72, dough = {skin: 'pie', k: .02, rough: .7}
  b(0, .065, .07, .05, .66, .66, '#ffc64f', false, up, 0, 'tube', {...dough, detail: 'gloss', rough: .45})
  rope(Array.from({length: 17}, (_, i) => at(i*turn/16, .335)), .042, ['#d98a3a', '#c9762f', '#e09a48'], dough)
  b(.07, .085, -.02, .22, .03, .16, '#ffe29c', false, 0, .4, 'oval', {skin: 'pie', paint: true, feather: .03})
  b(-.12, .085, .14, .18, .03, .2, '#ffe29c', false, 0, .9, 'oval', {skin: 'pie', paint: true, feather: .03})
  span([.47*Math.cos(gap), .08, .07 + .47*Math.sin(gap)], [0, .08, .07], .5, .39, '#ffc64f', 'cone', {skin: 'pie', cut: true, k: .008})
  for (const [a, r] of [[1.8, .2], [3, .22], [4.2, .2], [5.35, .22], [3.6, .02]]) {
    const [x, y, z] = at(a, r)
    b(x, y + .022, z, .022, .1, .1, '#b8322c', false, up, 0, 'tube', {skin: null, detail: 'gloss', rough: .45})
  }
  // Crumbs, at the scene.
  for (const [a, r, w] of [[.62, .24, .03], [.8, .31, .04], [.55, .36, .024], [.88, .17, .022]]) {
    const [x, , z] = at(a, r)
    b(x, .05, z, w, w*.7, w, '#c9762f', false, 0, a, 'oval', crisp)
  }
}

function sled({b, span, rope, post}) {
  const wool = {skin: 'mitten', ...knit}
  for (const i of sides) {
    const x = i*.33
    rope([[x, .035, -.46], [x, .03, -.2], [x, .03, .08], [x, .04, .27], [x, .1, .39], [x, .21, .44], [x, .32, .41], [x, .35, .33]], .026, cherry, {skin: 'runner' + i, k: .012, detail: 'gloss', rough: .3})
    for (const z of [-.3, .14]) {
      post(x, .04, z, .13, .02, shade(cherry, -40), gloss)
      b(x, .16, z, .07, .025, .07, '#ffb548', false, 0, 0, 'box', shiny)
    }
  }
  for (const z of [-.3, .14]) b(0, .175, z, .76, .035, .07, shade(oak, -34), false, 0, 0, 'box', keep('bars', {rough: .6}))
  for (let i = 0; i < 4; i++) b(-.255 + .17*i, .21, -.08 + .012*wobble(i), .148, .036, .8 - (i % 3 ? 0 : .07), i % 2 ? '#c27c40' : oak, false, 0, 0, 'box', keep('slat' + i, {rough: .55}))
  span([-.35, .335, .34], [.35, .335, .34], .035, .035, cherry, 'tube', keep('bar', {detail: 'gloss', rough: .3}))
  // The rope, which is the only steering anybody asked for.
  rope([[-.3, .335, .34], [-.28, .27, .24], [-.2, .245, .14], [-.07, .24, .1], [.09, .24, .13], [.22, .25, .18], [.29, .28, .26], [.3, .335, .34]], .011, cream, {skin: null, rough: .9})
  // One mitten. It was left on purpose too.
  b(.03, .275, -.12, .19, .1, .23, '#41c5aa', false, 0, -.35, 'soft', wool)
  b(.075, .275, -.02, .17, .095, .15, '#41c5aa', false, 0, -.35, 'oval', wool)
  b(-.085, .27, -.06, .09, .075, .13, '#41c5aa', false, 0, .55, 'oval', wool)
  b(-.02, .28, -.25, .205, .115, .08, cream, false, 0, -.35, 'soft', {skin: 'cuff', ...knit})
  b(.055, .325, -.1, .06, .03, .06, raspberry, false, 0, 0, 'oval', {skin: 'heart', ...knit})
  b(-.25, .235, -.35, .19, .06, .17, '#f4f2ff', false, 0, .3, 'soft', {skin: 'snow', rough: .85, fuzz: .35})
}

function easel({b, span}) {
  const flat = (x, y, w, h, c, z = .2, d = .012) => b(x, y, z, d, h, w, c, false, 0, up, 'tube', {skin: null, rough: .75})
  const beam = {skin: null, rough: .55}
  for (const i of sides) span([i*.36, .015, .17], [i*.12, .945, .05], .05, .045, walnut, 'box', beam)
  span([0, .02, -.44], [0, .93, .03], .045, .04, shade(walnut, -22), 'box', beam)
  b(0, .3, .25, .84, .045, .15, shade(walnut, 18), false, 0, 0, 'box', beam)
  b(0, .3, .325, .84, .07, .025, shade(walnut, 30), false, 0, 0, 'box', beam)
  b(0, .62, .18, .68, .6, .03, '#fff4d8', false, 0, 0, 'box', {skin: null, rough: .9})
  b(0, .935, .165, .12, .07, .09, '#ffb548', false, 0, 0, 'box', shiny)
  // The hair first, then a face with nothing on it, then the coat. Four
  // minutes went on the coat.
  flat(0, .7, .3, .34, '#3a2430')
  for (const i of sides) flat(i*.115, .59, .125, .3, '#3a2430')
  flat(0, .55, .075, .12, '#f0b09f', .205)
  flat(0, .665, .19, .23, '#ffcbb9', .211)
  flat(0, .775, .2, .09, '#3a2430', .217)
  b(0, .42, .206, .46, .2, .02, '#ff6b8d', false, 0, 0, 'box', crisp)
  for (const i of sides) flat(i*.075, .5, .13, .055, '#ff9fb4', .218)
  b(0, .4, .218, .022, .15, .012, '#c8385f', false, 0, 0, 'box', crisp)
  // A signature, a brush, and the pot he keeps the brush in.
  b(.25, .375, .2, .1, .012, .012, ink, false, 0, 0, 'box', crisp)
  b(-.36, .365, .26, .1, .09, .09, '#41c5aa', false, up, 0, 'tube', gloss)
  span([-.36, .39, .26], [-.42, .6, .29], .016, .016, oak, 'tube', crisp)
  b(-.428, .63, .294, .03, .07, .03, raspberry, false, .25, 0, 'oval', {skin: null, fuzz: .4})
  span([.1, .335, .27], [.33, .34, .29], .016, .016, oak, 'tube', crisp)
  b(.08, .337, .268, .06, .026, .026, '#ff6b8d', false, 0, 0, 'oval', {skin: null, fuzz: .4})
}

function register({b, span, post, rope}) {
  const gold = '#ffb548', warm = '#ff9a55', stripe = '#d9602a'
  b(0, .19, 0, .88, .38, .84, walnut, false, 0, 0, 'box', {skin: null, rough: .55})
  b(0, .41, 0, 1, .06, .98, shade(walnut, 30), false, 0, 0, 'box', {skin: null, rough: .45})
  b(0, .03, 0, .92, .06, .88, shade(walnut, -30), false, 0, 0, 'box', crisp)
  for (const i of sides) b(i*.21, .2, .42, .34, .24, .025, shade(walnut, 14), false, 0, 0, 'box', {skin: null, rough: .5})
  // Everything on this counter is brass, except the management.
  b(0, .55, -.14, .62, .24, .4, gold, false, 0, 0, 'soft', {skin: 'till', k: .03, ...metal})
  b(0, .5, .13, .6, .14, .3, '#d98f35', false, 0, 0, 'soft', {skin: 'till', k: .03, ...metal})
  b(0, .8, -.2, .5, .24, .14, gold, false, 0, 0, 'soft', {skin: 'sign', k: .02, ...metal})
  b(0, .805, -.125, .4, .13, .02, '#9ff0c0', true, 0, 0, 'box', crisp)
  // Four dollars. It is always four dollars.
  const lit = '#1f5f57', key = (p, q) => span([p[0], p[1], -.113], [q[0], q[1], -.113], .018, .008, lit, 'box', crisp)
  key([-.115, .855], [-.115, .757]); key([-.165, .79], [-.095, .79]); key([-.13, .853], [-.165, .79])
  b(-.055, .762, -.113, .018, .018, .008, lit, false, 0, 0, 'box', crisp)
  for (const x of [.03, .13]) {
    b(x, .806, -.113, .008, .098, .068, lit, false, 0, up, 'tube', crisp)
    b(x, .806, -.109, .008, .056, .028, '#9ff0c0', true, 0, up, 'tube', crisp)
  }
  post(.34, .56, -.14, .15, .016, shade(gold, -40), shiny)
  b(.34, .72, -.14, .06, .06, .06, raspberry, false, 0, 0, 'oval', gloss)
  for (let i = 0; i < 5; i++) b(-.22 + .11*i, .565, .235, .065, .035, .05, i === 3 ? raspberry : cream, false, 0, 0, 'box', gloss)
  // The manager, reviewing the day.
  b(-.03, .645, .07, .46, .2, .27, warm, false, 0, 0, 'oval', {skin: 'cat', ...fur})
  b(-.14, .65, .06, .26, .21, .27, warm, false, 0, 0, 'oval', {skin: 'cat', ...fur})
  for (const x of [-.18, -.08, .02]) b(x, .74, .06, .035, .1, .24, stripe, false, .1, 0, 'oval', {skin: 'cat', paint: true, feather: .012})
  b(.2, .65, .13, .2, .165, .18, warm, false, 0, .35, 'oval', {skin: 'cat', ...fur, k: .02})
  b(.235, .615, .205, .1, .07, .06, cream, false, 0, .35, 'oval', {skin: 'cat', ...fur, k: .015})
  for (const i of sides) {
    span([.2 + i*.05, .7, .125 - i*.02], [.2 + i*.075, .775, .115 - i*.03], .06, .07, stripe, 'cone', {skin: 'cat', ...fur, k: .012})
    // Shut. He can hear the drawer.
    span([.2 + i*.04 + .03, .66, .213 - i*.012], [.2 + i*.075 + .028, .652, .2 - i*.022], .01, .012, ink, 'tube', crisp)
  }
  b(.248, .636, .235, .022, .016, .016, '#ff8f9c', false, 0, .35, 'oval', crisp)
  for (const x of [.08, .15]) b(x, .585, .245, .06, .05, .1, cream, false, 0, 0, 'oval', {skin: 'cat', ...fur, k: .015})
  rope([[-.25, .63, .06], [-.33, .59, .14], [-.33, .53, .25], [-.27, .47, .33], [-.17, .465, .36]], .032, [warm, warm, warm, stripe], {skin: 'tail', ...fur, k: .02})
}

const made = {pawtree, longhat, gerald, latepie, sled, easel, register}
// Ten glass balls, a pie and a cat cost a little more than the rest.
let rigs
export const keepsakeRigs = () => rigs ??= Object.entries(made).map(([id, build]) => prop('piece-' + id, {pawtree: 3000, latepie: 2100, register: 2300}[id] ?? 1700, build))
