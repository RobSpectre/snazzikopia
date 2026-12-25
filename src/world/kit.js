// Shared drawing tools. Solids are simple axis-aligned hulls. Fine detail and
// ground inlays are visual only, so small trim cannot snag Snazzica's feet.
// Street furniture is sculpted once in ../props.js and placed here by name.
// Each piece keeps a hidden solid, which the bake uses for collision alone.
import {awnings} from '../props.js'

export const snow = '#f2f5ff', frost = '#d4e3f1', plum = '#45283c', iron = '#25364b'
export const cream = '#fff1c9', gold = '#ecab4c', walnut = '#824337', cherry = '#cc3448'
export const pine = '#1b574c', mint = '#48bda6', aqua = '#69ceef', lemon = '#ffe29c'
export const lights = ['#ffb448','#ff6670','#78edce','#fff2a6','#72c8ff']
export const solid = { solid: true }, glow = { glow: true }, hull = { solid: true, hidden: true }
export const sides = [-1,1]

// The member of a small set that looks most like the requested paint.
const channels=c=>[1,3,5].map(i=>parseInt(c.slice(i,i+2),16))
function closest(color,set) {
  const want=channels(color)
  const far=c=>channels(c).reduce((n,v,i)=>n+(v-want[i])**2,0)
  return Object.keys(set).reduce((a,b)=>far(set[b])<far(set[a])?b:a)
}
const papers={cherry:'#cc3448',mint:'#48bda6',gold:'#ecab4c',blue:'#42609b',teal:'#269690'}
const hats={snowman:iron,'snowman-berry':'#b93b45','snowman-pine':pine,'snowman-plum':'#974284'}

// Downtown's smaller residents. Every spot is clear of the footpaths, traffic,
// bus stops, meeting points and the marathon; tests/street_people.test.js and
// tests/world.test.js check them along with the rest of the furniture.
export function smallLife({hydrant,trash,mailbox,pigeons}) {
  for(const [x,z,ry] of [[-3,-.2,.1],[-8.3,18.5,-.08],[12.1,16.9,.05]])mailbox(x,z,ry)
  for(const [x,z,ry] of [[-7.6,5.3,-.2],[-2.6,-5,.1],[-9.1,16.5,.5],[15.4,16.5,-.4],[-15.3,-4.8,.2]])hydrant(x,z,ry)
  for(const [x,z,ry] of [[-4.8,.7,.4],[6.3,19.7,1.9],[-18.6,7,-.7],[21,3,.2],[-28.4,2,2.6]])trash(x,z,ry)
  for(const [x,z,n] of [[-7,3.5,5],[20,4.4,4],[-20.1,4.8,5],[-8.1,-29.3,3]])pigeons(x,z,n)
}

export function makeKit(world) {
  world.props??=[]
  world.flocks??=[]
  // Reset the seed so every build places snow and decorations consistently.
  let seed = 121925
  const rand = () => (seed = Math.imul(1664525, seed) + 1013904223 >>> 0) / 4294967296
  const pick = list => list[Math.floor(rand()*list.length)]

  function b(x,y,z,w,h,d,color,props) {
    const bulb=props?.glow && w<.39 && h<.39 && d<.39 && Math.max(w,d,h)<Math.min(w,d,h)*1.65
    world.boxes.push({x,y,z,w,h,d,color,...(bulb?{shape:'oval',finish:'bulb'}:null),...props})
  }
  function prop(name,x,y,z,ry=0,scale=1) { world.props.push({mesh:'prop/'+name,x,y,z,ry,scale}) }
  function light(x,y,z,color,radius=5) { world.lights.push({x,y,z,color,radius}) }
  function sign(x,y,z,w,h,text,color=cream,bg=iron,ry=0) {
    world.signs.push({x,y,z,w,h,text,color,bg,ry})
  }
  function place(id,name,x,z,description,yaw=0,extras={}) {
    world.places.push({id,name,x,z,yaw,description,...extras})
  }
  function stripe(x,z,w,d,color,top=.004) {
    b(x,top-.016,z,w,.032,d,color)
  }
  // Beam between two points on a vertical plane. Angle order Y then Z.
  function beam(x,y,z,u,v,t,r,color,props) {
    const run = Math.hypot(u-x,t-z)
    b((x+u)/2,(y+v)/2,(z+t)/2, Math.hypot(run,v-y)+.01,r,r,color,
      {ry:Math.atan2(z-t,u-x),rz:Math.atan2(v-y,run),...props})
  }
  function garland(x,y,z,u,v,t,drop,n=20,bulbs=lights) {
    let px=x,py=y,pz=z
    for(let i=1;i<=n;i++) {
      const f=i/n, xx=x+(u-x)*f, zz=z+(t-z)*f, yy=y+(v-y)*f-4*f*(1-f)*drop
      beam(px,py,pz,xx,yy,zz,.05,pine)
      b(xx,yy-.09,zz,.135,.18,.135,bulbs[i%bulbs.length],glow)
      px=xx;py=yy;pz=zz
    }
  }
  function lamp(x,z,h=3.5,decorated=false) {
    b(x,h/2,z,.15,h,.15,iron,hull)
    prop(decorated?'lamp-wreath':'lamp',x,0,z,0,h/3.5)
  }
  function wreath(x,y,z,size) { prop('wreath',x,y,z,0,size) }
  function gift(x,z,s=.6,color=cherry,ribbon=lemon,y=0) {
    b(x,y+.43*s,z,s,s*.86,s,color,hull)
    // The parcel with green ribbon is badly wrapped and smells of biscuits.
    const kind=color===gold&&ribbon===pine?'bone':closest(color,papers)
    // Nobody lines parcels up with a ruler.
    prop('gift-'+kind,x,y,z,.35*Math.sin(x*7.1+z*3.3),s)
  }
  function tree(x,z,h=4,festive=false) {
    const tint=pick(['tree','tree-blue','tree-moss'])
    b(x,h*.16,z,h*.13,h*.32,h*.13,walnut,hull)
    if(festive)prop('tree-festive',x,0,z,0,h/4.7)
    else {
      const turn=2*Math.PI*Math.abs(Math.sin(x*1.7+z*2.9))
      prop(tint,x,0,z,turn,h/4)
      // The wind has banked snow against the roots of most of them.
      if(Math.sin(x*3.1+z*5.7)>-.3)drift(x+.16*Math.sin(turn),z+.16*Math.cos(turn),turn,.17*h)
    }
  }
  function bench(x,z,reverse=1) {
    b(x,.5,z,2.28,.14,.66,walnut,hull)
    prop('bench',x,0,z,reverse<0?Math.PI:0)
  }
  function snowman(x,z,hat=iron) {
    b(x,.5,z,1,1,1,snow,hull)
    prop(closest(hat,hats),x,0,z,.16*Math.sin(x+z))
  }
  function kiosk(x,z,label,hue) {
    b(x,.54,z,3.35,1.08,1.72,walnut,hull)
    prop('kiosk',x,0,z)
    prop('awning-'+closest(hue,awnings),x,0,z)
    sign(x,2.98,z+.06,2.83,.55,label,cream,hue)
  }
  function cab(x,z) {
    b(x,.54,z,3.56,.72,1.62,'#ffb02f',hull)
    prop('taxi',x,0,z)
    sign(x+.1,1.69,z+.31,.8,.24,'TAXI',iron,lemon)
  }
  // Small life. Nothing here is taller than a mailbox.
  function hydrant(x,z,ry=0) {
    b(x,.36,z,.42,.72,.42,cherry,hull)
    prop('hydrant',x,0,z,ry)
  }
  function trash(x,z,ry=0) {
    b(x,.45,z,.62,.9,.62,pine,hull)
    prop('trash',x,0,z,ry)
  }
  function mailbox(x,z,ry=0) {
    b(x,.6,z,.56,1.2,.56,'#42609b',hull)
    prop('mailbox',x,0,z,ry)
  }
  function drift(x,z,ry=0,scale=1,long=false) { prop(long?'drift-long':'drift',x,0,z,ry,scale) }
  // Birds are not furniture. The game stands them on these points, lets them
  // loose and brings them back, so they are listed here and never placed.
  function flock(kind,x,z,birds,target) {
    world.flocks.push({kind,home:[x,z],points:birds.map(b=>[b.x,0,b.z]),poses:birds.map(b=>b.pose),
      turns:birds.map(b=>b.ry),scales:birds.map(b=>b.scale||1),...(target?{target}:{})})
  }
  // A committee of pigeons around some crumbs. The first one has the bagel.
  function pigeons(x,z,n=5) {
    flock('pigeon',x,z,Array.from({length:n},(_,i)=>{
      const a=i*2.4+x, r=.24+.17*Math.sqrt(i)
      return {pose:['strut','peck','loaf','peck','loaf'][i%5],x:x+r*Math.cos(a),z:z+r*Math.sin(a),
        ry:i%5===1||i%5===3?-a-Math.PI/2:a*1.7,scale:1.2+.12*Math.sin(i*5+z)}
    }))
  }
  return { world, b, light, sign, place, stripe, beam, garland, lamp, wreath, gift, tree, bench, snowman, kiosk, cab,
    hydrant, trash, mailbox, drift, pigeons, flock, prop, rand, pick }
}
