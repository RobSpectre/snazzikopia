import { figure } from './figure.js'
import { adaFace, strand } from './adaFace.js'

// One cream for every lock, so the sculpting separates them. Warmth, shade
// and markings are painted across the whole coat with soft edges.
const cream='#f7f4e5', white='#fbfcf2', oat='#dfd1ba'
const silver='#c5c4bb', ash='#959497', slate='#66636b', pepper='#413e49'
const coat={skin:'body',k:.024,detail:'none',fuzz:1,rough:.9}, tufts={...coat,k:.008}
const paw={skin:'body',k:.016,detail:'none',fuzz:.7,rough:.85}

function plume(b) {
  // A silver stalk curls up from the rump and breaks forward over the saddle
  // like a wave. The long feathers all leave the crest in the same direction
  // of travel and fall to either side, so it still reads from behind.
  const lock=(root,over,tip,width,color)=>strand(b,[root,over,tip],width,color)
  const crest=[[0,.424,-.365],[.012,.5,-.462],[.034,.615,-.512],[.054,.735,-.489],
    [.064,.81,-.411],[.063,.829,-.318],[.053,.79,-.232]]
  const girth=[.128,.13,.142,.164,.176,.166,.13]
  for(let i=0;i<6;i++) strand.link(b,crest[i],crest[i+1],girth[i],cream)
  // Back feathers first, then the two sides, then the forelock on top.
  lock([-.02,.47,-.42],[-.055,.5,-.52],[-.06,.36,-.52],.094,cream)
  lock([.03,.47,-.42],[.075,.49,-.53],[.078,.35,-.512],.09,cream)
  lock([.03,.58,-.52],[.03,.63,-.62],[.006,.5,-.636],.092,cream)
  lock([.05,.68,-.505],[.055,.75,-.632],[.07,.6,-.664],.112,cream)
  lock([.058,.76,-.46],[.05,.875,-.576],[.036,.735,-.655],.12,cream)
  for(const s of [-1,1]) {
    const x=.06, d=s*.012
    lock([.036+s*.02,.61,-.5],[.04+s*.088,.65,-.56],[.036+s*.128,.49,-.566+d],.092,cream)
    lock([.052+s*.02,.7,-.49],[x+s*.12,.76,-.57],[x+s*.168,.565,-.575-d],.114,cream)
    lock([x+s*.02,.77,-.43],[x+s*.142,.86,-.462],[x+s*.206,.63,-.475+d],.124,cream)
    lock([x+s*.02,.805,-.37],[x+s*.14,.89,-.35],[x+s*.198,.665,-.352-d],.122,cream)
    lock([x+s*.02,.815,-.32],[x+s*.108,.895,-.24],[x+s*.166,.69,-.21+d],.12,cream)
    lock([x+s*.012,.81,-.29],[x+s*.056,.885,-.166],[x+s*.092,.69,-.115-d],.112,cream)
  }
  lock([.058,.77,-.45],[.064,.925,-.44],[.07,.895,-.268],.12,cream)
  lock([.06,.82,-.36],[.066,.925,-.235],[.062,.76,-.09],.118,cream)
  b(.06,.88,-.36,.5,.2,.7,white,false,0,0,'oval',{paint:true,feather:.05})
  b(.05,.56,-.55,.5,.34,.34,silver,false,0,0,'oval',{paint:true,feather:.06})
  b(.03,.46,-.45,.36,.22,.26,ash,false,0,0,'oval',{paint:true,feather:.05})
}

function collar(b,style) {
  // A slanted band follows the nape above the saddle. The front hangs
  // low enough for both tags to peek out under the beard.
  const pink='#ff2689', steel='#d8e7f3', edge='#ff79b9'
  const tilt=.36, c=Math.cos(tilt), s=Math.sin(tilt)
  const leather={skin:'collar',k:.003,detail:'leather',fuzz:0,rough:.42}, metal={skin:null,detail:'metal',fuzz:0,rough:.25}
  function band(offset,height,color,extra) {
    b(0,.568+offset*c,.18+offset*s,height,.421+extra,.47+extra,color,false,
      Math.PI/2-tilt,-Math.PI/2,'tube')
  }
  // Neck fur wells up inside the ring instead of showing a flat lid.
  b(0,.568+.052*c,.18+.052*s,.17,.392,.43,cream,false,Math.PI/2-tilt,-Math.PI/2)
  style(leather)
  // Thick saddle leather between two rolled raspberry edges.
  band(0,.09,'#241c30',.004)
  for(const side of [-1,1]){
    band(.039*side,.021,pink,.018)
    band(.0485*side,.004,edge,.011)
  }
  style(metal)
  function spot(a) {
    return [.235*Math.sin(a),.568-.211*s*Math.cos(a),.18+.211*c*Math.cos(a)]
  }
  // Hardware points straight out of the leather, `at` metres beyond it.
  function rivet(a,at,length,width,color,form) {
    const [x,y,z]=spot(a), dx=Math.sin(a), dy=-Math.cos(a)*s, dz=Math.cos(a)*c
    b(x+dx*at,y+dy*at,z+dz*at,length,width,width,color,false,Math.asin(dy),Math.atan2(-dz,dx),form)
  }
  for(const sign of [-1,1]) for(const a of [.26,.62,.98,1.34]) rivet(a*sign,.001,.022,.034,steel,'tube')
  // One row of metal cones. The two outer spikes show in silhouette.
  for(let i=-4;i<=4;i++){
    const a=Math.PI+i*.357
    rivet(a,.008,.024,.063,'#8d829b','tube')
    const length=i%2===0?.124:.1
    rivet(a,.02+length/2,length,.052,'#e1efff','cone')
  }
  // The bone hangs from a round enamel tag.
  b(0,.47,.392,.012,.05,.03,'#b9c4d2',false,0,0,'tube')
  b(0,.415,.392,.026,.118,.118,'#ffb548',false,0,Math.PI/2,'tube')
  b(0,.415,.397,.024,.104,.104,'#1f7558',false,0,Math.PI/2,'tube',{detail:'gloss',rough:.16})
  style({skin:'eye bone',k:.008,detail:'none',fuzz:0,rough:.4})
  b(0,.417,.413,.1,.04,.028,'#ffefcb',false,.11,0,'soft')
  for(const s of [-1,1]) for(const t of [-1,1])
    b(.052*s-.0018*t,.417+.0057*s+.0185*t,.413,.046,.046,.03,'#ffefcb')
  style()
}

function leg(b,s,j) {
  const px=s*.141, pz=j*.207-.052, back=j<0
  b(px,.291,pz,back?.152:.135,.226,back?.179:.148,cream,false,0,0,'oval',{clump:.008})
  b(px,.172,pz-(back?.016:.006),.136,.25,.14,cream)
  b(px,.1,pz+.004,.114,.13,.122,cream)
  // SnazPets plants this pad on the ground, together with the claws below.
  b(px,.054,pz+.024,.131,.106,.156,cream,false,0,0,'oval',{k:.012})
  for(const k of [-1,0,1]) {
    b(px+k*.041,.044,pz+.071-.009*Math.abs(k),.05,.07,.062,cream,false,0,k*.22,'oval',{k:.007})
    b(px+k*.034,.031,pz+.097-.011*Math.abs(k),.017,.021,.031,pepper,false,0,0,'oval',{skin:null,detail:'gloss',fuzz:0,rough:.2})
    b(px+k*.038,.008,pz+.07-.009*Math.abs(k),.026,.02,.03,'#6b525c',false,0,0,'oval',{paint:true})
  }
  b(px,.002,pz+.014,.066,.024,.06,'#6b525c',false,0,0,'oval',{paint:true})
  for(const k of [-1,1])
    b(px+k*.0215,.064,pz+.098,.007,.062,.05,'#c4b2a2',false,0,k*.16,'oval',{cut:true,k:.005})
  // Feathering: a bell of fur over each foot and a long fringe behind.
  const lock=(x,y,z,u,v,w,p,q,r,width,color)=>strand(b,[[px+s*x,y,pz+z],[px+s*u,v,pz+w],[px+s*p,q,pz+r]],width,color)
  b(px+s*.03,.23,pz+.02,.1,.12,.12,back?ash:silver,false,0,0,'oval',{paint:true,feather:.03})
  lock(.034,.225,-.03,.072,.155,-.036,.074,.046,-.046,.062,cream)
  lock(.036,.225,.02,.07,.15,.036,.07,.054,.046,.058,cream)
  lock(0,.215,.045,.004,.15,.084,-.006,.074,.092,.06,cream)
  lock(-.036,.2,.02,-.066,.14,.03,-.062,.052,.03,.054,cream)
  lock(-.02,.215,-.04,-.026,.155,-.092,-.03,.05,-.1,.06,cream)
  lock(.02,.24,-.05,.03,.18,-.107,.03,.082,-.116,.064,cream)
}

export function ada(stop,x,z,unlock=0) {
  const {b,bone,actor,style}=figure('ada',stop,x,z,0,-.46,unlock)
  style(coat)
  b(0,.388,-.052,.413,.371,.667,cream,false,0,0,'oval',{clump:.012,flow:[0,-.35,-1]})
  b(0,.4,.12,.4,.39,.35,cream,false,0,0,'oval',{clump:.01,flow:[0,-1,.1]})
  b(0,.4,-.24,.4,.36,.36,cream,false,0,0,'oval',{clump:.012,flow:[0,-.6,-1]})
  b(0,.53,.14,.33,.24,.28,cream)
  b(0,.485,-.12,.33,.2,.44,cream)
  // The saddle is painted over the back, so its edge dissolves into the cream.
  b(0,.1,-.06,.66,.34,.96,oat,false,0,0,'oval',{paint:true,feather:.075})
  b(0,.38,.34,.36,.4,.24,white,false,0,0,'oval',{paint:true,feather:.05})
  b(0,.6,-.17,.62,.5,.72,ash,false,0,0,'oval',{paint:true,feather:.05})
  b(.012,.61,-.18,.54,.41,.62,slate,false,0,0,'oval',{paint:true,feather:.045})
  b(-.03,.64,-.19,.4,.3,.5,pepper,false,0,-.12,'oval',{paint:true,feather:.045})
  style(tufts)
  // Combed from the spine: `a` runs from 0 on the back to 1 half way down the
  // ribs, and every lock lies on the one below it like thatch.
  const flank=(s,a,z,out)=>[s*(.198+out)*Math.sin(a*1.5708),.4+(.182+out)*Math.cos(a*1.5708),z]
  const comb=(s,a,z,t,v,width,color,out=.03)=>strand(b,[flank(s,a,z,-.012),flank(s,a*.42+t*.58,z*.5+v*.5,out*1.25),flank(s,t,v,out*1.1)],width,color)
  for(const s of [-1,1]) {
    const odd=s*.013
    // The skirt hangs straight and hides the tops of the legs.
    const hang=(z,v,y,width,color)=>strand(b,[[s*.168,.375,z],[s*.226,.3,(z+v)/2],[s*.214,y,v]],width,color)
    hang(.08+odd,.035,.165,.092,cream)
    hang(.005,-.055,.122-odd,.104,cream)
    hang(-.075-odd,-.15,.158,.094,cream)
    hang(-.15,-.24,.118+odd,.11,cream)
    hang(-.235+odd,-.35,.16,.1,cream)
    comb(s,.8,.1-odd,1.2,.01,.092,cream)
    comb(s,.72,.01,1.3,-.11+odd,.108,cream)
    comb(s,.78,-.075+odd,1.16,-.2,.092,cream)
    comb(s,.72,-.16,1.3,-.305-odd,.112,cream)
    comb(s,.82,-.255,1.14,-.41,.098,cream)
    comb(s,.46,.055,.92,-.06+odd,.106,cream,.038)
    comb(s,.4,-.03-odd,1.02,-.165,.112,cream,.038)
    comb(s,.5,-.12,.86,-.255-odd,.096,cream,.036)
    comb(s,.42,-.195+odd,1.0,-.365,.114,cream,.038)
    comb(s,.1,.02,.62,-.1,.106,cream,.036)
    comb(s,.16,-.08+odd,.7,-.225,.108,cream,.036)
    comb(s,.1,-.17,.55,-.325+odd,.104,cream,.036)
    // Shoulders and breast fan away from the tag, clear of both front legs.
    strand(b,[[s*.14,.47,.17],[s*.236,.4,.15],[s*.232,.235,.105]],.106,cream)
    strand(b,[[s*.12,.45,.23],[s*.2,.37,.262],[s*.206,.205,.23]],.104,cream)
    strand(b,[[s*.075,.43,.27],[s*.132,.35,.33],[s*.14,.185,.296]],.102,cream)
    strand(b,[[s*.05,.36,.28],[s*.058,.29,.338],[s*.048+odd,.155,.3]],.098,cream)
    // Breeches on the back of the thighs.
    strand(b,[[s*.09,.43,-.36],[s*.15,.36,-.448],[s*.142,.19,-.438]],.106,cream)
  }
  strand(b,[[.005,.37,.29],[.01,.31,.352],[-.012,.18,.33]],.1,cream)
  strand(b,[[-.05,.4,-.38],[-.06,.33,-.452],[-.05,.2,-.43]],.09,cream)
  strand(b,[[.05,.4,-.38],[.05,.33,-.452],[.062,.21,-.43]],.09,cream)
  comb(-1,.05,-.04,-.1,-.17,.1,cream,.036)
  comb(1,.06,-.15,-.06,-.29,.1,cream,.036)
  collar(b,style)
  for(const s of [-1,1]) for(const j of [-1,1]) {
    bone(j<0?(s<0?'left':'right'):(s<0?'frontL':'frontR'),s*.141,.35,j*.207-.052)
    style(paw)
    leg(b,s,j)
  }
  bone('tail',0,.424,-.365)
  style({...tufts,k:.012})
  plume(b)
  bone('head',0,.568,.174)
  adaFace({b,bone,style})
  return actor
}
