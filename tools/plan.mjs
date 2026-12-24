// Run with node tools/plan.mjs after baking City.json. The poster reads the
// same centimetre coordinates, speeds and bank angles as the native ride.
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs'

const city=JSON.parse(readFileSync(new URL('../Content/Data/City.json',import.meta.url),'utf8'))
const ride=city.cyclone.map(([north,east,up,speed,bank])=>({
  x:-north/100,y:-east/100,h:up/100,v:speed/100,bank
}))
const at=i=>ride[(i+ride.length)%ride.length]
let length=0, seconds=0, drop=0
for (const [i,p] of ride.entries()) {
  const q=at(i+1), d=Math.hypot(p.x-q.x,p.y-q.y,p.h-q.h)
  Object.assign(p,{i,s:length})
  length+=d
  seconds+=2*d/(p.v+q.v)
  drop=Math.max(drop,Math.asin((p.h-q.h)/d)*180/Math.PI)
}
const ft=m=>m/.3048
const feet=Math.round(ft(length)), time=Math.round(seconds)
const highest=rows=>rows.reduce((a,b)=>a.h>b.h?a:b)
const crest=highest(ride)
const fans=ride.filter((p,i)=>(p.x-at(i-1).x)*(at(i+1).x-p.x)<0)
if (fans.length!==6 || feet!==2640) throw Error('Check plan annotations against the new course.')
const [,ocean,surf,inner,north,final]=fans
const camel=highest(ride.slice(inner.i,north.i))
// Resolve overpasses by actual track height at each projected intersection.
function crossings() {
  const result=[]
  for(let i=0;i<ride.length;i++) {
    const a=at(i), b=at(i+1), dx=b.x-a.x, dy=b.y-a.y
    for(let j=i+2;j<ride.length;j++) {
      const c=at(j), d=at(j+1), ex=d.x-c.x, ey=d.y-c.y, det=dx*ey-dy*ex
      const f=((c.x-a.x)*ey-(c.y-a.y)*ex)/det
      const g=((c.x-a.x)*dy-(c.y-a.y)*dx)/det
      if(f>=0 && f<1 && g>=0 && g<1) result.push({
        x:a.x+f*dx,y:a.y+f*dy,s:c.s+g*(d.s-c.s),h:c.h+g*(d.h-c.h),
        above:a.h+f*(b.h-a.h)>c.h+g*(d.h-c.h)?i:j,i,j
      })
    }
  }
  return result
}
const bridges=crossings()
const crossing=bridges.find(({i,j})=>i>crest.i&&i<ocean.i&&j>ocean.i&&j<surf.i)
const tunnel=ride.find(p=>p.i>final.i && p.s>length-24)
const caption=[
  [at(0),'Start & finish',474,706],
  [crest,'Lift crest',779,282],
  [ocean,'Ocean turn',1562,282],
  [crossing,'Crossover',1040,282],
  [surf,'Surf Avenue turn',141,706],
  [camel,'Camelback',1015,706],
  [final,'Final fan',1416,706],
  [tunnel,'Brake tunnel',463,282]
]

const plum='#25142c',ink='#381e36',paper='#fdf0d3',gold='#ffc153',pink='#ff7b9b'
const colors=['#ffb534','#ff7257','#eb4a8f']
const shade=p=>p.s<surf.s?colors[0]:p.s<north.s?colors[1]:colors[2]
const parts=[]
const add=s=>parts.push(s)
const fmt=n=>Number(n.toFixed(2))
const pt=(x,y)=>fmt(x)+','+fmt(y)
const text=(x,y,str,size,color=paper,weight=700,align='start',extra='')=>add(
  `<text x="${x}" y="${y}" font-size="${size}" fill="${color}" font-weight="${weight}" text-anchor="${align}" ${extra}>${str.replaceAll('&','&amp;')}</text>`)
const label=(x,y,str,color=paper,anchor='start',size=18)=>text(x,y,str,size,color,800,anchor,'letter-spacing="2.4"')
const path=(d,stroke,width=1,fill='none',extra='')=>add(
  `<path d="${d}" stroke="${stroke}" stroke-width="${width}" fill="${fill}" ${extra}/>`)
const line=(x,y,u,v,stroke,width=1,extra='')=>path('M'+pt(x,y)+'L'+pt(u,v),stroke,width,'none',extra)
const circle=(x,y,r,fill,stroke='none',width=0)=>add(
  `<circle cx="${fmt(x)}" cy="${fmt(y)}" r="${r}" fill="${fill}" stroke="${stroke}" stroke-width="${width}"/>`)
const spark=(x,y,r,color)=>path('M'+[[0,-1],[.22,-.22],[.85,0],[.22,.22],[0,1],[-.22,.22],[-.85,0],[-.22,-.22]].map(([u,v])=>pt(x+u*r,y+v*r)).join('L')+'Z','none',0,color)
const serif='font-family="Georgia, Liberation Serif, Times New Roman, serif"'
const plan=p=>[235+(p.x+.08)*12.4,489+(p.y+177)*12.4]
const chart=p=>[152+p.s*1616/length,1034-ft(p.h)*2.57]
const poly=(points,project)=>'M'+points.map(p=>pt(...project(p))).join('L')
const badge=(x,y,index,fill,stroke,fg)=>{
  circle(x,y,16,fill,stroke,2)
  text(x,y+6.8,String(index+1),19,fg,900,'middle')
}
add(`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1920 1200" width="1920" height="1200" role="img" aria-labelledby="title desc">
<title id="title">Snazzikopia • Coney Island Cyclone</title>
<desc id="desc">Hand-fitted recreation of the Cyclone. The annotated plan shows three successive passes with north to the left. The elevation profile plots the 2,640 feet of game track in travel order. A lap takes one minute and fifty seconds.</desc>
<defs>
  <pattern id="truss" width="25" height="32" patternUnits="userSpaceOnUse">
    <path d="M0 0H25V32H0ZM0 0L25 32M0 32L25 0" fill="none" stroke="#a34f65" stroke-width="1.15"/>
  </pattern>
  <pattern id="grid" width="62" height="62" patternUnits="userSpaceOnUse" x="235" y="303">
    <path d="M0 62V0H62" fill="none" stroke="#dabd92" stroke-width="1.2"/>
  </pattern>
</defs>
<g font-family="Lato, Helvetica Neue, Arial, sans-serif">
<rect width="1920" height="1200" fill="${plum}"/>
<rect x="24" y="24" width="1872" height="1152" rx="34" fill="none" stroke="${gold}" stroke-width="2"/>
<rect x="34" y="34" width="1852" height="1132" rx="25" fill="none" stroke="#976049" stroke-width="1"/>
`)
for(const x of [60,1860]) for(const y of [60,1140]) spark(x,y,13,gold)
text(93,79,'Snazzikopia',38,paper,700,'start',serif+' font-style="italic"')
spark(306,66,11,pink)
label(334,73,'CONEY ISLAND    /    BROOKLYN',gold,'start',17)
// Individually drawn marquee letters, double struck in rose and cream.
const alphabet={
  C:'M70 0H14L0 14V68L14 82H70V53H50V63H22V19H50V29H70Z',
  Y:'M0 0H23L36 27L49 0H72L47 48V82H25V48Z',
  L:'M0 0H22V63H46V50H68V82H0Z',
  O:'M14 0H58L72 14V68L58 82H14L0 68V14ZM22 19V63H50V19Z',
  N:'M0 0H22L51 44V0H72V82H50L21 38V82H0Z',
  E:'M0 0H69V19H22V32H60V50H22V63H69V82H0Z'
}
for(const [offset,fill] of [[5,'#cc3969'],[0,paper]]) {
  add(`<g transform="translate(${94+offset} ${95+offset}) scale(1.18 .93)" fill="${fill}" fill-rule="evenodd">`)
  for(const [i,c] of [...'CYCLONE'].entries()) add(`<path d="${alphabet[c]}" transform="translate(${i*82} 0)"/>`)
  add('</g>')
}
for(const [x,value,name] of [
  [1040,feet.toLocaleString('en-US')+' ft','TRACK LENGTH'],
  [1360,Math.floor(time/60)+':'+String(time%60).padStart(2,'0'),'ONE LAP'],
  [1668,drop.toFixed(1)+'°','FIRST DROP']
]) {
  text(x,121,value,67,paper,700,'middle',serif)
  label(x,158,name,gold,'middle',18)
}
for(const x of [860,1210,1510]) {
  line(x,64,x,97,'#ac7657',1.8)
  line(x,123,x,156,'#ac7657',1.8)
  spark(x,110,9,pink)
}
// The course is drawn at equal north/south and east/west scales.
path('M70 205H1850L1868 223V723L1850 741H70L52 723V223Z','none',0,paper)
label(88,247,'01  /  TRACK PLAN',plum,'start',21)
for(const [i,name] of ['FIRST PASS','SECOND PASS','THIRD PASS'].entries()) {
  const x=497+i*255
  line(x,239,x+45,239,ink,12)
  line(x,239,x+45,239,colors[i],7)
  label(x+58,245,name,plum,'start',16)
}
line(1333,242,1457,242,plum,2.6)
for(const x of [1333,1395,1457]) line(x,235,x,247,plum,2)
text(1470,247,'10 m',18,plum)
path('M1665 240l41 -10 -9 10 9 10Z','none',0,plum)
line(1690,240,1724,240,plum,2)
label(1735,247,'NORTH',plum,'start',17)
add('<rect x="86" y="305" width="1748" height="364" fill="url(#grid)"/>')
const loop=[...ride,{...ride[0],s:length}]
const passes=[[0,surf.i],[surf.i,north.i],[north.i,ride.length]]
add('<g stroke-linejoin="round">')
path(poly(loop,plan)+'Z',ink,13.4)
for(const [a,b] of passes) path(poly(loop.slice(a,b+1),plan),shade(ride[a]),8.3)
for (const {above} of bridges) {
  const d=poly(ride.slice(above-4,above+6),plan)
  path(d,ink,13.4)
  path(d,shade(ride[above]),8.3)
}
add('</g>')
for (const i of [13,62,144,198,257,301,383,462,520,575,666,718,803,886,940,995,1062,1127]) {
  const [x,y]=plan(at(i)),[u,v]=plan(at(i+1))
  const angle=Math.atan2(v-y,u-x)*180/Math.PI
  path('M13 0L-10 -9L-6 0L-10 9Z',ink,2,paper,`transform="translate(${pt(x,y)}) rotate(${fmt(angle)})" stroke-linejoin="round"`)
}
for(const [[p,title,x,y],index] of caption.map((row,i)=>[row,i])) {
  const [u,v]=plan(p), t=y<400?1:-1
  const d='M'+pt(x,y+t*16)+'L'+pt(x,y+t*25)+'L'+pt(u,v-t*20)+'L'+pt(u,v)
  path(d,paper,5)
  path(d,ink,1.75)
  circle(u,v,8,paper,ink,3)
  circle(u,v,3,ink)
  badge(x,y,index,plum,plum,paper)
  text(x+27,y+7,title,22,plum,800)
}
label(88,792,'02  /  RAIL ELEVATION',paper,'start',21)
label(1829,792,'DISTANCE FROM STATION   /   FEET',gold,'end',16)
for (const h of [0,25,50,75]) {
  const y=1034-h*2.57
  line(152,y,1768,y,'#754659',1.3,'stroke-dasharray="4 6"')
  text(133,y+6,h+' ft',17,paper,700,'end')
}
for(let j=0;j<=6;j++) {
  const x=152+1616*j/6
  line(x,835,x,1040,'#754659',1.2)
  text(x,1066,(feet*j/6).toLocaleString('en-US'),18,paper,700,'middle')
}
const under=poly(loop,chart)+'L1768 1034H152Z'
path(under,'none',0,'#52293d')
path(under,'none',0,'url(#truss)')
for(const [a,b] of passes) {
  path(poly(loop.slice(a,b+1),chart),shade(ride[a]),5.5,'none','stroke-linejoin="round"')
}
line(152,1034,1768,1034,paper,1.75)
for (const [[p],i] of caption.map((row,i)=>[row,i])) {
  const [x,y]=chart(p),top=y-(i===1?24:33), tagX=i===0?x+19:x
  line(x,y,tagX,top,paper,1.9)
  circle(x,y,5.2,paper,plum,1.5)
  badge(tagX,top,i,plum,shade(p),paper)
}
line(88,1087,1832,1087,'#a16862',1.5,'stroke-dasharray="5 7"')
text(91,1136,'Hand-fitted recreation',31,gold,700,'start',serif+' font-style="italic"')
text(442,1133,'The game fits Luna Park’s published 2,640 ft of track into a shorter footprint. Intermediate hills and banking are estimated.',21,paper,500)
add('</g>\n</svg>\n')
mkdirSync(new URL('../Previews/',import.meta.url),{recursive:true})
writeFileSync(new URL('../Previews/Cyclone-plan.svg',import.meta.url),parts.join('\n'))
console.log('Plotted',ride.length,'rail samples over',length.toFixed(3),'m and',seconds.toFixed(2),'s.')
