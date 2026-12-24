import { figure } from './figure.js'
import { adaFace } from './adaFace.js'

const white='#fff9ef', cream='#f5e9d9', oat='#e4d8c9'
const silver='#c8c3bb', ash='#959497', slate='#66636b', pepper='#413e49'

// Keep the plume's continuous centre under the tapered outer feathers.
function lock(b,root,tip,width,color,depth=width,shape='lock') {
  const [x,y,z]=root, [u,v,w]=tip, dx=u-x, dy=v-y, dz=w-z
  const length=Math.hypot(dx,dy,dz)+(shape==='oval'?width*.65:0)
  b((x+u)/2,(y+v)/2,(z+w)/2,length,width,depth,color,false,
    Math.atan2(dy,Math.hypot(dx,dz)),Math.atan2(-dz,dx),shape)
}

function plume(b) {
  // Curl up from the rump and turn the white end forward over the saddle.
  const curl=[[0,.424,-.365],[.019,.473,-.48],[.055,.575,-.524],
    [.113,.699,-.495],[.143,.766,-.401],[.132,.792,-.287],
    [.098,.762,-.187],[.062,.694,-.108]]
  const shades=[slate,ash,silver,oat,cream,white,white]
  for(let i=0;i<7;i++) {
    const width=[.113,.124,.142,.16,.157,.135,.084][i]
    lock(b,curl[i],curl[i+1],width,shades[i],width,'oval')
  }
  for(const s of [-1,1]) {
    lock(b,[.053+s*.038,.552,-.505],[.104+s*.081,.717,-.559],.082,silver)
    lock(b,[.121+s*.025,.695,-.434],[.088+s*.098,.531,-.55],.109,oat)
    lock(b,[.138+s*.041,.748,-.37],[.136+s*.106,.56,-.414],.119,cream)
    lock(b,[.135+s*.041,.752,-.311],[.116+s*.109,.604,-.272],.099,white)
    lock(b,[.12+s*.032,.765,-.259],[.084+s*.116,.621,-.163],.11,white)
    lock(b,[.086+s*.017,.75,-.186],[.04+s*.075,.597,-.08],.082,cream)
  }
  lock(b,[.116,.728,-.443],[.166,.85,-.268],.107,cream)
  lock(b,[.127,.776,-.335],[.067,.767,-.095],.119,white)
}

function collar(b) {
  // A slanted band follows the nape above the saddle. The front hangs
  // low enough for both tags to peek out under the beard.
  const pink='#ff2689', steel='#d8e7f3', edge='#ff79b9'
  const tilt=.36, c=Math.cos(tilt), s=Math.sin(tilt)
  function band(offset,height,color,extra) {
    b(0,.568+offset*c,.18+offset*s,height,.421+extra,.47+extra,color,false,
      Math.PI/2-tilt,-Math.PI/2,'tube')
  }
  band(0,.099,'#18141e',0)
  for(const side of [-1,1]){
    band(.041*side,.019,pink,.008)
    band(.049*side,.005,edge,.009)
  }
  function spot(a) {
    return [.235*Math.sin(a),.568-.211*s*Math.cos(a),.18+.211*c*Math.cos(a)]
  }
  for(const sign of [-1,1]) for(const a of [.24,.64,1.04,1.4])
    b(...spot(a*sign),.033,.033,.033,steel)
  // One row of metal cones. The two outer spikes show in silhouette.
  for(let i=-4;i<=4;i++){
    const a=Math.PI+i*.357, [x,y,z]=spot(a)
    const dx=Math.sin(a),dy=-Math.cos(a)*s,dz=Math.cos(a)*c
    const rz=Math.asin(dy),ry=Math.atan2(-dz,dx)
    const point=(at,length,width,color,form)=>b(x+dx*at,y+dy*at,z+dz*at,
      length,width,width,color,false,rz,ry,form)
    point(.002,.021,.067,'#685d75','tube')
    point(.014,.009,.061,steel,'tube')
    const length=i%2===0?.115:.093
    point(.016+length/2,length,.055,'#e1efff','cone')
  }
  b(0,.452,.386,.022,.093,.024,'#b3b5bf')
  b(0,.419,.379,.104,.104,.023,'#124b3c')
  b(0,.42,.39,.086,.086,.011,'#19654c')
  b(0,.423,.401,.118,.033,.015,'#ffefcb',false,.11,0,'soft')
  for(const s of [-1,1]) for(const t of [-1,1])
    b(.05*s,.423+.0055*s+.014*t,.402,.037,.038,.018,'#ffefcb')
}

export function ada(stop,x,z,unlock=0) {
  const {b,bone,actor}=figure('ada',stop,x,z,0,-.46,unlock)
  b(0,.388,-.052,.413,.371,.667,cream)
  b(0,.391,-.235,.42,.366,.389,oat)
  b(0,.416,.129,.401,.386,.346,white)
  b(0,.394,.211,.321,.368,.271,white)
  b(0,.339,-.046,.36,.266,.536,cream)
  b(0,.525,.168,.333,.258,.284,cream)
  b(-.018,.482,-.126,.397,.242,.524,ash)
  b(.037,.461,-.246,.368,.248,.341,slate)
  b(-.042,.493,.037,.321,.193,.209,silver)
  b(-.103,.513,-.202,.167,.157,.294,slate,false,0,.14)
  b(.061,.536,-.087,.167,.124,.289,pepper,false,0,-.22)
  b(-.024,.574,-.179,.109,.082,.235,ash,false,0,-.42)
  for(const s of [-1,1]) {
    // Broken gray patches give way to longer cream fur along the ribs.
    const colors=s<0?[ash,slate,pepper,silver,ash]:[slate,ash,silver,slate,silver]
    const sweep=(x,y,z,u,v,w,r,c,d)=>lock(b,[s*x,y,z],[s*u,v,w],r,c,d)
    sweep(.123,.496,-.25,.204,.339,-.413,.114,colors[0],.121)
    sweep(.143,.497,-.205,.222,.255,-.31,.125,colors[1],.137)
    sweep(.128,.51,-.124,.208,.321,-.216,.115,colors[2],.125)
    sweep(.139,.496,-.06,.229,.279,-.141,.12,colors[3],.139)
    sweep(.119,.509,.038,.208,.343,-.009,.109,colors[4],.152)
    sweep(.153,.422,-.27,.222,.217,-.389,.089,cream,.094)
    sweep(.152,.393,-.165,.199,.196,-.291,.09,cream,.115)
    sweep(.163,.379,-.082,.221,.19,-.158,.082,white,.108)
    sweep(.157,.384,.027,.203,.202,-.046,.089,cream,.129)
    // The breast fans away from the tag, clear of both front legs.
    sweep(.051,.42,.265,.137,.259,.31,.124,cream,.117)
    sweep(.043,.434,.281,.055,.208,.319,.099,white,.106)
    sweep(.129,.439,.181,.227,.255,.137,.101,white,.133)
    sweep(.137,.436,-.322,.195,.24,-.384,.107,cream)
  }
  collar(b)
  for(const s of [-1,1]) for(const j of [-1,1]) {
    const px=s*.141, pz=j*.207-.052
    bone(j<0?(s<0?'left':'right'):(s<0?'frontL':'frontR'),px,.35,pz)
    b(px,.291,pz,j<0?.152:.135,.226,j<0?.179:.148,cream)
    b(px,.163,pz,.112,.247,.117,white)
    b(px+.047*s,.162+j*.029,pz+.014,.032,.052,.047,s===j?ash:silver,false,s*.26)
    b(px,.054,pz+.024,.131,.106,.156,cream)
    for(const k of [-1,0,1])
      b(px+k*.034,.031,pz+.097-.011*Math.abs(k),.017,.021,.031,pepper)
  }
  bone('tail',0,.424,-.365)
  plume(b)
  bone('head',0,.568,.174)
  adaFace(b)
  return actor
}
