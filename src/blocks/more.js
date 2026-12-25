// The second shelf of sculpted pieces, from src/pieces2.js. As in things.js,
// the boxes are what you bump into, stack on, and see as a ghost.
import { box, pair, row, glow, piece, iron, gold, cream, ink, walnut, oak } from './shape.js'

const thing = (id, name, category, color, line, parts, fields) =>
  piece(id, name, category, parts, { color, line, mesh: 'prop/piece-' + id, ...fields })
const lamp = (color, radius, y) => ({ use: 'lamp', light: { color, radius, y } })
const loose = { solid: false }

export const more = [
  thing('porthole', 'Porthole', 'Windows & doors', '#f2ddb4', 'For kitchens with a captain.', [
    box(0, 0, 0, 16, 16, 12.75, '#f2ddb4'), box(2, 2, 12.75, 12, 12, 1, gold), box(3.5, 3.5, 13.75, 9, 9, .5, '#ffc86a', glow)
  ], lamp('#ffd98a', 2.5, .5)),
  thing('mirror', 'Gilt mirror', 'Rooms', '#f2b13c', 'You look great. It says that to everyone.', [
    box(3, 1, .5, 10, 14, 1.25, '#f2b13c'), box(4.25, 2.5, 1.75, 7.5, 11, .25, '#b9dcec')
  ], loose),

  thing('espresso', 'Espresso machine', 'Kitchen', '#d9774a', 'Louder than the band next door.', [
    box(1.25, 0, 2.75, 13.5, 1.75, 10.5, ink), box(4.25, 1.75, 2.75, 7.5, 10, 7, '#d9774a'), box(7, 11.75, 5, 2, 3, 2, gold),
    pair(i => box(4.75 + 4.75*i, 5, 9.75, 1.75, 2.25, 4, gold)), pair(i => box(4.75 + 4.75*i, 1.75, 10.5, 1.75, 1.5, 2, cream))
  ]),
  thing('cakestand', 'Cake on a stand', 'Kitchen', '#f79ac0', 'One slice is gone. Nobody saw anything.', [
    box(5, 0, 5, 6, 1.25, 6, '#fff6ea'), box(7, 1.25, 7, 2, 4.5, 2, '#fff6ea'), box(1.75, 5.75, 1.75, 12.5, .75, 12.5, '#fff6ea'),
    box(3, 6.5, 3, 10, 5, 10, '#ffd993'), box(3, 11.5, 3, 10, 1.75, 10, '#f79ac0')
  ]),

  thing('newsbox', 'Newspaper box', 'City', '#ffc62e', 'Free, and slightly damp.', [
    box(3.25, 0, 4, 9.5, 3.25, 8, iron), box(2.25, 3.25, 3.75, 11.5, 10.5, 8, '#ffc62e'), box(3.5, 6.75, 11.75, 9, 5.75, .5, cream),
    box(2.75, 13.75, 4, 10, 1.5, 7, '#f4f2ff')
  ]),

  thing('stockings', 'Four stockings', 'Holiday', '#ff8a3c', 'One is just a tube. He insisted.', [
    box(0, 14.25, .25, 16, 1.5, 3, walnut), row(3, i => box(1 + 4*i, 7.5, 2.5, 2.75, 6.5, 2, ['#8a4fc0', '#38b8a6', '#f06a9a'][i])),
    box(13.25, 1.75, 2.5, 1.75, 12.25, 2, '#ff8a3c'), box(6.5, 0, 4.5, 8, 1.75, 2, '#ff8a3c')
    // Paint takes the shelf they hang from, not the longest stocking.
  ], { ...loose, tint: '#d19264' }),
  thing('nutcracker', 'Nutcracker', 'Holiday', '#cc2f48', 'Stern, but good with walnuts.', [
    box(4, 0, 4.75, 8, 1.25, 6.5, '#2f7a55'), box(5.5, 1.25, 6.5, 5, 4, 3, ink), box(4, 5.25, 6, 8, 4.25, 4, '#cc2f48'),
    box(6, 9.5, 6.25, 4, 3, 3.75, '#f3b995'), box(6, 12.5, 6, 4, 2.75, 4, '#2b3a67')
  ], loose),
  thing('menorah', 'Eight nights', 'Holiday', '#f2b13c', 'Eight nights and one helper.', [
    box(5, 0, 5, 6, 1.5, 6, '#f2b13c'), box(7.5, 1.5, 7.5, 1, 9.5, 1, '#f2b13c'), box(1.25, 8.75, 7.25, 6.25, 1, 1.5, '#f2b13c'),
    box(8.5, 8.75, 7.25, 6.25, 1, 1.5, '#f2b13c'), pair(i => box(1.25 + 7.25*i, 9.75, 7.5, 6.25, 3, 1, cream)),
    pair(i => box(1.25 + 7.25*i, 12.75, 7.5, 6.25, .75, 1, '#ffb43c', glow)), box(7.5, 11, 7.5, 1, 3.75, 1, '#ffb43c', glow)
    // No switch. These candles are left to burn.
  ], { ...loose, light: { color: '#ffc676', radius: 3.5, y: .85 } }),

  thing('coffinbooks', 'Coffin bookcase', 'Midnight', '#7a3b78', 'Overdue since 1893.', [
    box(1.25, 7, .75, 13.5, 6, 9, '#7a3b78'), box(3, 0, .75, 10, 7, 9, '#7a3b78'), box(3, 13, .75, 10, 2.75, 9, '#7a3b78'),
    row(3, i => box(3.75 + 3*i, 5.5, 9.75, 2.5, 3.5, .5, ['#5a86e0', '#ee7a3c', '#2f9f97'][i]))
  ]),
  thing('candelabra', 'Candelabra', 'Midnight', '#5b5484', 'Enter slowly, holding this.', [
    box(3.5, 0, 3.5, 9, 1.25, 9, '#5b5484'), box(7.25, 1.25, 7.25, 1.5, 9.5, 1.5, '#5b5484'), box(2.75, 6, 2.75, 10.5, 1, 10.5, '#5b5484'),
    pair(i => pair(j => box(3 + 8.5*i, 7, 3 + 8.5*j, 1.5, 3.25, 1.5, cream))), box(7.25, 10.75, 7.25, 1.5, 2.75, 1.5, cream),
    box(7.25, 13.5, 7.25, 1.5, 1.5, 1.5, '#ffb43c', glow)
  ], { ...loose, ...lamp('#ffc676', 4, .95) }),
  thing('tombstone', 'Plot for sale', 'Midnight', '#9a93b8', 'No fee. Quiet neighbors.', [
    box(1.5, 0, 3, 13, 1.25, 9.5, '#5a8a55'), box(3.5, 1.25, 4.25, 10, 13.75, 3.5, '#9a93b8'), box(11, 8.5, 7.75, 2.5, 4, 1, '#e2255a')
  ]),

  thing('frosting', 'Frosted top', 'Sweets', '#f79ac0', 'Goes on top of anything.', [
    box(0, 14, 0, 16, 2, 16, '#f79ac0'), box(.25, 0, .25, 15.5, 14, 15.5, '#f0c07c')
  ]),
  thing('gumdrops', 'Gumdrops', 'Sweets', '#ff9a3c', 'Someone already took the red ones.', [
    box(1, 0, 1.25, 7.25, 9.5, 7, '#ff9a3c'), box(8.75, 0, 2.25, 6.25, 7.25, 6, '#7fd36a'), box(1, 0, 8.75, 6, 6.5, 6, '#a673e8'),
    box(7.25, 0, 8.5, 3.5, 5, 3.5, '#ffd84a'), box(11, 0, 9.25, 4, 4.25, 4, '#4fd0c4')
  ], loose),
  thing('lollipop', 'Lollipop tree', 'Sweets', '#ff6fa5', 'Lick at your own risk. It’s cold out.', [
    box(2.5, 4.5, 6.75, 11, 11, 2.5, '#ff6fa5'), box(7.5, 1.5, 7.5, 1, 3, 1, cream), box(4.75, 0, 4.75, 6.5, 1.5, 6.5, '#f4f2ff')
  ], loose),

  thing('cello', 'Cello', 'Music', '#c76a32', 'Takes up a whole seat on the L.', [
    box(4.25, 1, 5.5, 7.5, 9.5, 3, '#c76a32'), box(7.5, 10.5, 5.75, 1, 5, 1.5, ink), box(4, 0, 3, 8, 1, 8, iron), box(6.25, 10.5, 7.25, 3.5, 1.25, 1.25, '#41c5aa')
  ], loose),

  thing('scratcher', 'Cactus post', 'Pets', '#3fae72', 'No thorns. The cats bring their own.', [
    box(2.5, 0, 2.5, 11, 1, 11, '#f3b8cf'), box(6, 1, 6, 4, 13, 4, '#3fae72'), pair(i => box(2.5 + 8.75*i, 6, 6.75, 2.25, 5, 2.5, '#3fae72')),
    box(6.5, 14, 6.5, 3, 1, 3, '#ff6fa5')
  ]),
  thing('heatrock', 'The Duke’s rock', 'Pets', '#8a7f9c', 'Heated, by royal request.', [
    box(1.5, 0, 2, 13, 1.25, 12, '#ff8a3c', glow), box(1, 1.25, 1.75, 14, 4.25, 12.75, '#8a7f9c'), box(5.5, 2.25, 14.5, 5.5, 2, .5, gold)
  ], lamp('#ff9a4a', 2, .2)),
  thing('yarn', 'Yarn ball', 'Pets', '#d8386a', 'Forty feet of evidence.', [
    box(3.25, .25, 3.25, 9.5, 9.75, 9.5, '#d8386a'), box(2.75, 0, 12.75, 9.5, .75, 1.75, '#d8386a'),
    pair(i => box(3 + 9.5*i, 10, 4.25, 1, 4.5, 1, oak))
  ], loose),

  thing('blossom', 'Cherry blossom', 'Nature', '#ffa9cb', 'In December. Don’t ask it how.', [
    box(1, 7.75, 3, 14, 7, 10, '#ffa9cb'), box(6, 0, 6.5, 3.5, 7.75, 3, '#8a5a4c')
  ], loose),
  thing('roses', 'Climbing roses', 'Nature', '#c73359', 'Flat against a wall. Thorns facing out.', [
    row(3, i => box(2.5 + 4.25*i, [6, 1, 11.5][i], 1.75, 3, 3, 2, '#c73359')), row(4, i => box(1.75 + 3.75*i, 0, .75, .75, 15.5, .5, '#fff1e0')),
    row(3, i => box(.25, 2 + 4.75*i, 1.25, 15.25, .75, .5, '#fff1e0'))
  ], loose),
  thing('mushrooms', 'Glow mushrooms', 'Nature', '#2fc79a', 'Not for the soup.', [
    box(.75, 9, 2, 10, 4, 9.5, '#2fc79a'), box(9.75, 5, 4.5, 6, 2.75, 6.25, '#2fc79a'), box(6, 3, 10, 4.5, 1.75, 4.5, '#2fc79a'),
    box(5, 1, 5.5, 2.5, 8, 2.5, '#f3ecd8'), box(11.25, 1, 7, 1.5, 4, 1.5, '#f3ecd8'), box(2, 0, 3, 12.5, 1, 10, '#4d7d54')
  ], { ...loose, ...lamp('#5fe8c0', 3, .75) }),
  thing('sunflowers', 'Sunflowers', 'Nature', '#ffc629', 'They face whoever is talking.', [
    box(2, 9, 8, 6, 6, 1, '#ffc629'), box(7.75, 9.75, 6.75, 5.5, 5.25, 1, '#ffc629'), box(10.5, 5.5, 10, 4, 3, 3, '#ffc629'),
    box(4.5, 0, 4.75, 7, 4.5, 7, '#5a8fd0'), pair(i => box(5 + 4*i, 4.5, 7.5, .75, 5, .75, '#3f9a5a'))
  ], loose)
]
