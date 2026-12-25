// The drawn surfaces of the building pieces, for pictures made outside the
// engine. tools/shade_pieces.py and tools/shade_city.py draw them in the game,
// so change both together. finishes[name](u, v, base, w, h) takes centimetres
// from the middle of a face, u to the right and v up, a colour as squared sRGB
// and the size of the face. It returns {c, shine, metal, fuzz}. Every pattern
// repeats a whole number of times in 100 cm, so neighbours line up.
const mix = (a, b, t) => a.map((v, i) => v + (b[i] - v) * t)
const mul = (a, k) => a.map(v => v * k)
const sat = v => Math.max(0, Math.min(1, v)), fr = v => v - Math.floor(v), loop = (v, n) => ((v % n) + n) % n
const hash = (i, j = 0) => fr(Math.sin(i * 12.99 + j * 78.23) * 4375.85)
const cream = [1, .86, .62], brass = [.90, .55, .12], ink = [.045, .028, .08]
const luma = c => c[0] * .3 + c[1] * .6 + c[2] * .1
// How much of a one centimetre dot lies on a line, or inside an edge.
const line = (off, half) => sat(half - Math.abs(off) + .5), fill = out => sat(.5 - out)

// Courses of pillows: brick, dressed stone and street setts.
function courses(wide, tall, vary, dark, even) {
  return (u, v, b, w = 100, h = 100) => {
    const nx = Math.max(1, Math.round(w / wide)), raw = Math.max(1, Math.round(h / tall))
    const ny = even && w === 100 && h === 100 ? Math.max(2, Math.round(raw / 2) * 2) : raw
    const y = (v / h + .5) * ny, j = Math.floor(y), x = (u / w + .5) * nx + .5 * (j & 1), i = Math.floor(x)
    const gap = Math.min((.5 - Math.abs(fr(x) - .5)) * w / nx, (.5 - Math.abs(fr(y) - .5)) * h / ny)
    return { c: mul(b, (1 + vary * (hash(loop(i, nx), j) - .5)) * (1 - dark * sat(1.6 - gap))) }
  }
}

export const finishes = {
  brick: courses(27, 11.5, .34, .5, true),
  stone: courses(52, 31, .13, .28, true),
  cobbles: courses(25, 15, .20, .3, true),
  boards(u, v, b, w = 100, h = 100) {
    if (Math.min(w, h) > 44) { // Clapboard. Each board shades the next.
      const n = Math.max(1, Math.round(h / 17)), y = (v / h + .5) * n, lap = fr(y)
      return { c: mul(b, (.94 + .13 * hash(Math.floor(y))) * (lap > .85 ? .6 : 1.04)) }
    }
    const long = w > h, along = long ? u : v, across = long ? v : u, edge = Math.min(w, h) / 2
    const ring = Math.sin((across + 3 * Math.sin(along / 19)) * 1.25)
    return { c: mul(b, (1 + ring * .06) * (edge - Math.abs(across) < 1 ? .6 : 1)) }
  },
  turf: (u, v, b) => ({ c: mul(b, .82 + .4 * hash(Math.floor(u / 1.5), Math.floor(v / 4))), fuzz: .4 }),
  knit(u, v, b) { // Two leaning legs meet in the middle of every stitch.
    const side = fr(v / 3.2) - .5, leg = Math.abs(fr(u / 2.6 - Math.abs(side) * 1.1) - .5) * 2
    return { c: mul(b, .62 + .5 * (1 - leg)), fuzz: .4 }
  },
  metal: (u, v, b, w = 100, h = 100) => ({ c: mul(b, (.92 + .14 * hash(Math.floor(v / 1.5))) * (1.1 - .25 * (v / h + .5))), metal: 1 }),
  gloss(u, v, b, w = 100, h = 100) {
    if (Math.min(w, h) <= 40) return { c: b, shine: 1 }
    // Slabs of marble and ice are veined. The game bends its veins with a noise picture.
    const a = u * Math.PI / 50, d = v * Math.PI / 50
    const bend = Math.sin(a + 2 * d) + .6 * Math.sin(3 * a - d + 1) + .3 * Math.sin(5 * d + 2 * a)
    const vein = sat(1 - Math.abs(Math.sin(a + bend * .8 + .7)) * 9) * .7 + sat(1 - Math.abs(Math.sin(d - a + bend * .7)) * 14) * .35
    return { c: mul(b, 1.02 * (1 - .34 * vein)), shine: 1 }
  },
  drift: (u, v, b) => ({ c: b }),

  tile(u, v, b) { // 8 x 8 glazed squares
    const n = 12.5, i = Math.floor(u / n), j = Math.floor(v / n)
    const gap = Math.min(.5 - Math.abs(fr(u / n) - .5), .5 - Math.abs(fr(v / n) - .5)) * n, g = line(gap, .62)
    const joint = mix(mix(b, cream, .72), mul(b, .42), sat((luma(b) - .3) * 4))
    return { c: mix(mul(b, .88 + .2 * hash(i, j)), joint, g), shine: g < .5 ? 1 : 0 }
  },
  hex(u, v, b) { // White penny hexes, with a flower every half metre
    const sx = 100 / 12, sy = 101.035 / 7, y = v * 1.01035
    const a = [u - sx * Math.round(u / sx), y - sy * Math.round(y / sy)]
    const d = [u - sx * (Math.floor(u / sx) + .5), y - sy * (Math.floor(y / sy) + .5)]
    const p = Math.hypot(...d) < Math.hypot(...a) ? d : a, mx = u - p[0], my = y - p[1]
    const rim = 4.1667 - Math.max(Math.abs(p[0]), Math.abs(p[0]) * .5 + Math.abs(p[1]) * .8660254)
    const near = (x, z) => Math.hypot(x - 50 * Math.round(x / 50), z - 101.035 * Math.round(z / 101.035))
    const q = Math.min(near(mx, my), near(mx - 29.1667, my - 50.5175)), on = q < 2 ? brass : q < 10 ? b : [.93, .84, .72]
    return { c: mix(mul(on, .9 + .16 * hash(loop(Math.round(mx * .24), 24), loop(Math.round(my * .13857), 14))), [.23, .19, .25], .85 * line(rim, .42)), shine: 1 }
  },
  herring(u, v, b) { // Parquet, three to one
    const X = (u + 50) * .12, Y = (v + 50) * .12, i = Math.floor(X), j = Math.floor(Y), k = loop(i - j, 6), along = k < 3
    const id = along ? [i - k, j] : [i, j - (5 - k)], L = along ? [fr(Y), (k + fr(X)) / 3] : [fr(X), (5 - k + fr(Y)) / 3]
    const h = hash(loop(id[0], 12) * 3 + 7, loop(id[1], 12))
    const joint = Math.max(line((.5 - Math.abs(L[0] - .5)) * 8.333, .34), line((.5 - Math.abs(L[1] - .5)) * 25, .34))
    const grain = Math.sin((L[0] * 9 + Math.sin(L[1] * 7 + h * 9) * .8) * 2.2 + h * 20)
    return { c: mul(b, (.70 + .52 * h + .05 * grain) * (1 - .62 * joint)) }
  },
  plaid(u, v, b) {
    const band = t => { const p = fr(t / 50 + .25) * 50; return { wide: line(p - 15, 9), thin: line(p - 36, 1), gilt: line(p - 15, 1.15) } }
    const a = band(u), c = band(v), over = fr((u + v) / 2.5) < .5 ? 1 : 0, x = .35 + .65 * over, y = 1 - .65 * over
    const dark = mul(b, .24)
    let o = mix(mix(b, dark, .52 * a.wide), dark, .52 * c.wide)
    o = mix(o, cream, .80 * Math.max(a.thin * x, c.thin * y))
    o = mix(o, brass, .72 * Math.max(a.gilt * x, c.gilt * y))
    return { c: mul(o, .89 + .22 * over), fuzz: .5 }
  },
  quilt(u, v, b) { // Buttoned diamonds
    const p = (u + v) / 25, q = (u - v) / 25, m = Math.max(Math.abs(fr(p) - .5), Math.abs(fr(q) - .5)) * 2
    const cu = Math.round(p), cv = Math.round(q), d = Math.hypot(u - (cu + cv) * 12.5, v - (cu - cv) * 12.5)
    if (d < 2.2) return { c: brass, metal: 1 }
    return { c: mul(b, 1.14 - .72 * m ** 7 + .16 * (.5 - fr(p)) + .10 * (.5 - fr(q))), fuzz: .4 }
  },
  cable(u, v, b) { // Two braids to a face and moss stitch between
    const x = (fr(u / 50 + .5) - .5) * 50, t = v * Math.PI * .08, slope = Math.cos(t) * 1.66, swing = Math.sin(t) * 6.6 * (slope > 0 ? 1 : -1)
    const k = 1 / Math.hypot(1, slope), near = (x - swing) * k, under = (x + swing) * k, A = 1 - near * near / 20, C = 1 - under * under / 20
    const stitch = Math.abs(fr(v * .24 + Math.abs(A > 0 ? near : under) * .20) - .5) * 2, yarn = .84 + .26 * stitch
    if (A > 0) return { c: mul(b, (.62 + .52 * Math.sqrt(A)) * yarn * (1 - near * .03)), fuzz: .6 }
    if (C > 0) return { c: mul(b, (.42 + .46 * Math.sqrt(C)) * yarn * (1 - under * .03)), fuzz: .6 }
    const rib = 1 - Math.abs(Math.abs(x) - 14) / 1.7
    return { c: mul(b, rib > 0 ? .80 + .34 * Math.sqrt(rib) : .66 + .13 * Math.sin(u * Math.PI / 2) * Math.sin(v * Math.PI / 2)), fuzz: .6 }
  },
  terrazzo(u, v, b) {
    const chips = [cream, [.42, .04, .14], [.85, .42, .08], [.05, .32, .28], ink]
    let o = b
    for (const n of [8, 14]) for (let k = 0; k < 4; ++k) {
      const s = 100 / n, i = Math.floor(u / s - .5) + k % 2, j = Math.floor(v / s - .5) + (k >> 1)
      const a = hash(loop(i, n) + n, loop(j, n) + n), c = hash(loop(j, n) + n + 31, loop(i, n) + n + 31)
      const x = u - (i + .3 + .4 * a) * s, y = v - (j + .3 + .4 * c) * s, S = Math.sin(a * 6.283), C = Math.cos(a * 6.283)
      const X = Math.abs(x * C + y * S), Y = Math.abs(y * C - x * S)
      o = mix(o, chips[Math.floor(fr(a * 7.7 + c) * 5)], fill(Math.max(X * (1 + c), Y * 1.2, (X + Y) * .82) - s * .32 * (.55 + .6 * c)))
    }
    return { c: o, shine: 1 }
  },
  tin(u, v, b) { // A bead, a frame and a flower, pressed into sheet metal
    const x = (fr(u / 50) - .5) * 50, y = (fr(v / 50) - .5) * 50, X = Math.abs(x), Y = Math.abs(y), m = Math.max(X, Y), r = Math.hypot(x, y)
    const bead = 1 - Math.hypot((fr(Math.min(X, Y) / 4.375) - .5) * 4.375, m - 17.5) / 1.9
    const up = Math.max(1 - Math.abs(m - 22) / 2.2, 1 - Math.abs(r - 9 - 4.5 * Math.cos(8 * Math.atan2(y, x))) / 2, 1 - r / 3.2, bead)
    return { c: mul(b, (.46 + .80 * sat(up * 1.25)) * (1 - .5 * line(25 - m, .4)) + .08 * (y - x) / 50), metal: 1 }
  },
  paper(u, v, b) { // Moons and stars in gold foil, half dropped
    const n = 100 / 3, strip = Math.floor(u / 25), x = (fr(u / 25) - .5) * 25, y = (fr(v / n + .5 * (strip & 1)) - .5) * n
    let foil = fill(Math.max(Math.hypot(x, y - 4) - 6.6, 5.5 - Math.hypot(x + 3.2, y - 5.6)))
    for (const [px, py, s] of [[-3, 6.4, 3.4], [7.2, -8.8, 3.4], [-6.6, -8, 2.6]])
      foil = Math.max(foil, fill((Math.sqrt(Math.abs(x - px) / s) + Math.sqrt(Math.abs(y - py) / s) - 1) * s * .6))
    return { c: mix(mul(b, 1 - .18 * line((fr(u / 50) - .5) * 50, .3)), [.95, .62, .22], foil) }
  },
  glassbrick(u, v, b) {
    const x = (fr(u / 50) - .5) * 50, y = (fr(v / 50) - .5) * 50, m = Math.max(Math.abs(x), Math.abs(y)), mortar = fill(22.8 - m)
    const wave = .5 + .5 * Math.sin(x * .52 + Math.sin(y * .251) * 1.15), rim = sat((m - 15.5) / 7), sheen = sat(1 - Math.abs(x - y * .6 + 6) / 5)
    return { c: mix(mix(mul(b, .60 + .55 * wave), [.78, .95, 1], .5 * rim * rim + .34 * sheen), [.55, .58, .66], mortar), shine: mortar < .5 ? 1 : 0 }
  },
  ribs: (u, v, b) => ({ c: mul(b, .80 + .34 * Math.sin(u * Math.PI * .16)), metal: 1 }),
  candy(u, v, b) {
    const k = fr((u + v) / 50 + .25) * 35
    return { c: mix(b, [1, .90, .80], Math.max(line(k - 15.05, 6.3), line(k - 25.2, 1.05))), shine: 1 }
  },
  icing(u, v, b) { // Gingerbread with piped sugar
    const wave = (v - 9 * Math.sin(u * Math.PI * .04)) / Math.hypot(1, 1.13 * Math.cos(u * Math.PI * .04))
    const edge = (Math.abs(v) - 37.5 - 3.4 * Math.abs(Math.sin(u * Math.PI * .08))) / Math.hypot(1, .85 * Math.cos(u * Math.PI * .08))
    const sugar = line(Math.min(Math.abs(wave), Math.abs(edge)), 1.75), i = Math.floor(u / 25)
    const sweet = fill(Math.hypot((fr(u / 25) - .5) * 25, Math.abs(v) - 24) - 2.7)
    if (sweet > .5) return { c: [[.75, .03, .09], [.05, .50, .30], [.95, .50, .06], [.35, .10, .60]][loop(i + (v > 0 ? 0 : 2), 4)], shine: 1 }
    return { c: mix(mul(b, .88 + .24 * hash(Math.floor(u / 2.5), Math.floor(v / 2.5))), [1, .93, .84], sugar), shine: sugar > .5 ? 1 : 0 }
  },
  leopard(u, v, b) {
    const s = 100 / 6
    let o = b
    for (let k = 0; k < 4; ++k) {
      const i = Math.floor(u / s - .5) + k % 2, j = Math.floor(v / s - .5) + (k >> 1), h = hash(loop(i, 6), loop(j, 6) + 9), g = hash(loop(j, 6) + 4, loop(i, 6))
      const x = u - (i + .3 + .4 * h) * s, y = v - (j + .3 + .4 * g) * s, a = Math.atan2(y, x), r = Math.hypot(x * (1 + .3 * g), y)
      const R = 5.2 + 1.2 * Math.sin(3 * a + h * 9)
      o = mix(o, mul(b, .52), fill(r - R * .6))
      o = mix(o, ink, fill(Math.abs(r - R * .76) - R * .24) * sat((Math.sin(a * 2 + h * 20) + .72) * 4 + .5))
    }
    return { c: o, fuzz: .8 }
  }
}
