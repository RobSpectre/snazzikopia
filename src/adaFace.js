// Ada faces +Z. Her own left is +X, screen right in a front portrait.
const chalk='#fbfcf2', snow='#f9f7e9', flax='#e7dac1'
const silver='#cdcdc6', ash='#959497'
const soot='#3d373f', char='#454049', mask='#6b574d'
const coat={skin:'body',k:.024,detail:'none',fuzz:1,rough:.9}, tufts={...coat,k:.011}
const short={skin:'body',k:.018,detail:'none',fuzz:.7,rough:.85}
const wet={detail:'gloss',fuzz:0,rough:.1}

const mix=(a,b,t)=>a.map((v,i)=>v+(b[i]-v)*t)

// One combed lock of hair along a bend: root, elbow, tip. A few overlapping
// beads carry the thick part round the curve, then a single drawn-out point
// finishes it, so there is never a petal with two ends.
export function strand(b,[root,elbow,tip],width,color,opts) {
  const at=t=>mix(mix(root,elbow,t),mix(elbow,tip,t),t)
  const knots=[0,.17,.33,.47]
  opts={flow:tip.map((v,i)=>v-root[i]),...opts}
  for(let i=0;i<3;i++) strand.link(b,at(knots[i]),at(knots[i+1]),width*[.84,.98,.94][i],color,opts)
  strand.point(b,at(.29),tip,width,color,opts)
}
strand.link=(b,p,q,width,color,opts)=>{
  const [dx,dy,dz]=q.map((v,i)=>v-p[i]), length=Math.hypot(dx,dy,dz)
  b(...mix(p,q,.5),length+width*.72,width,width,color,false,
    Math.atan2(dy,Math.hypot(dx,dz)),Math.atan2(-dz,dx),'oval',{flow:[dx,dy,dz],...opts})
}
strand.point=(b,p,q,width,color,opts)=>{
  const [dx,dy,dz]=q.map((v,i)=>v-p[i])
  b(...mix(p,q,.5),Math.hypot(dx,dy,dz),width,width,color,false,
    Math.atan2(dy,Math.hypot(dx,dz)),Math.atan2(-dz,dx),'lock',{clump:width>.05?.09*width:0,...opts})
}

const looks=[-1,1].map(s=>({s,x:s*.119,y:.795+(s>0?.004:0),z:.392,turn:s*.24}))

function eye(b,{s,x,y,z,turn}) {
  const skin='eye '+s
  b(x,y,z,.148,.158,.106,'#3a2c2f',false,0,turn,'oval',{cut:true,k:.012})
  b(x,y,z,.15,.16,.108,'#2a1a1e',false,0,turn,'oval',{skin,k:.002,...wet})
  // Every ring is a clean brush line on the one glass ball. The lid line is
  // what is left of the dark base above the iris. The brown wraps round the
  // side of the ball, and the pupil looks up a little, to whoever is walking her.
  const ring=(u,v,w,h,color,glow=false,d=.13)=>b(x+u*Math.cos(turn),y+v,z-u*Math.sin(turn)+.05,w,h,d,color,glow,0,turn,'oval',{skin,paint:true,...wet})
  ring(.008*s,-.013,.148,.138,'#743d27',false,.2)
  ring(.005*s,-.016,.128,.114,'#a9643c',false,.15)
  ring(-.003*s,-.037,.09,.068,'#e09a5e')
  ring(-.002*s,.007,.074,.086,'#110f18')
  ring(-.02,.032,.031,.034,'#fffaf1',true)
  ring(.019,-.017,.014,.015,'#fffaf1',true)
}

function lids(b,{s,x,y,z,turn}) {
  // Closed shells stand 4 mm proud. The lash line dips in the middle, so
  // every blink is a smile.
  b(x,y,z+.004,.16,.17,.116,flax,false,0,turn,'oval',{skin:'lid '+s,k:.004})
  b(x,y+.05,z+.03,.18,.1,.13,mask,false,-s*.14,turn,'oval',{skin:'lid '+s,paint:true,feather:.02})
  for(let i=-4;i<=4;i++) {
    const u=i*.0165, v=-.036+.0024*i*i
    b(x+u*Math.cos(turn),y+v,z-u*Math.sin(turn)+.05,.026,.0165-.0012*Math.abs(i),.13,'#2a1a1e',false,i*.13,turn,'oval',{skin:'lid '+s,paint:true,detail:'none',fuzz:0,rough:.6})
  }
}

function fringe(b) {
  // Parted off centre. The heavy side sweeps over her left brow, the light
  // one lifts away from her right. Both end outside the eyes.
  const lock=(root,elbow,tip,width,color)=>strand(b,[root,elbow,tip],width,color)
  // Back of the head: long falls from the crown to just above the collar.
  for(const s of [-1,1]) {
    const o=s*.01
    lock([s*.05,.93,.1],[s*.09,.86,-.002],[s*.085,.68+o,.012],.11,snow)
    lock([s*.12,.92,.13],[s*.2,.84,.05],[s*.196,.655-o,.07],.112,snow)
    lock([s*.02,.985,.2],[s*.066,.975,.05],[s*.06,.785+o,.0],.112,snow)
    lock([s*.07,.99,.23],[s*.18,.96,.11],[s*.19,.77-o,.062],.112,snow)
    lock([s*.16,.8,.19],[s*.24,.72,.16],[s*.226,.585+o,.15],.1,snow)
  }
  lock([0,.9,.08],[-.012,.82,-.004],[.006,.645,.022],.1,snow)
  lock([-.02,1,.24],[-.012,1.012,.09],[.01,.86,.01],.1,snow)
  // Over her left eye.
  lock([-.02,.985,.28],[.13,1.05,.31],[.262,.868,.33],.104,snow)
  lock([-.025,.99,.32],[.11,1.075,.385],[.246,.93,.392],.092,snow)
  lock([-.03,.985,.36],[.07,1.075,.44],[.19,.985,.45],.076,snow)
  lock([-.03,.97,.38],[.018,1.03,.475],[.078,.93,.482],.056,snow)
  // Over her right, shorter and lighter.
  lock([-.04,.985,.27],[-.15,1.045,.3],[-.258,.875,.32],.098,snow)
  lock([-.045,.985,.33],[-.14,1.04,.39],[-.244,.94,.382],.088,snow)
  lock([-.045,.975,.37],[-.1,1.05,.445],[-.178,.988,.448],.064,snow)
  // One stray lock falls down the parting, and a cowlick will not lie flat.
  lock([-.036,.975,.38],[-.05,.975,.482],[-.02,.868,.478],.052,snow)
  lock([-.015,.975,.28],[-.02,1.085,.3],[-.166,1.056,.285],.076,snow)
  lock([.0,.975,.24],[.0,1.05,.24],[-.1,1.07,.18],.062,snow)
  lock([.0,.955,.24],[.05,1.02,.15],[.105,.94,.01],.1,snow)
}

function cheek(b,s) {
  const o=s*.007, lock=(x,y,z,u,v,w,p,q,r,width,color)=>strand(b,[[s*x,y,z],[s*u,v,w],[s*p,q,r]],width,color)
  // Whiskers of long hair sweep back from the muzzle and frame the jaw.
  lock(.17,.79,.33,.256,.74,.33,.27,.62+o,.29,.094,snow)
  lock(.15,.745,.37,.236,.7,.372,.262,.578-o,.336,.09,snow)
  lock(.12,.715,.4,.186,.66,.42,.198,.548+o,.382,.084,snow)
  lock(.1,.69,.42,.14,.62,.44,.142,.53-o,.41,.076,snow)
  // Moustache.
  lock(.04,.712,.54,.128,.676,.576,.23,.738+o,.488,.066,snow)
  if(s<0)lock(.03,.7,.56,.1,.662,.592,.178,.7,.55,.052,snow)
  else lock(.05,.7,.55,.116,.668,.582,.186,.706,.54,.05,snow)
}

// Both brows spring up in a round arch, her right one a little higher:
// she has seen you and it is the best thing that ever happened. They ride
// 2 cm further up when she asks a question.
function brows(b,s) {
  const at=([x,y,z])=>[s*x,y+(s<0?.012:0),z-.006], color='#8d7462'
  const [inner,near,peak,far,outer]=[[.06,.908,.449],[.09,.938,.457],[.122,.95,.456],[.155,.941,.443],[.198,.9,.414]].map(at)
  // Two combed tufts parted at the top, so that they stay hair up close.
  strand.link(b,near,peak,.035,color)
  strand.link(b,peak,far,.035,color)
  strand.point(b,mix(near,peak,.4),inner,.036,color)
  strand.point(b,mix(peak,far,.5),outer,.038,color)
  strand.point(b,mix(near,peak,.7),at([.17,.955,.434]),.026,color)
}

function ears(b,bone,style) {
  // Her right ear hangs long and heavy. Her left stands up to listen and
  // folds over at the tip. Both hinge where the leather meets the skull.
  // `u` runs out from the hinge and `w` across the leather, which is turned a
  // little so that its face shows from in front as well as from the side.
  const turn=.6, place=(s,[u,y,w])=>[s*(.165+u*Math.cos(turn)-w*Math.sin(turn)),y,.225+u*Math.sin(turn)*.5+w*Math.cos(turn)]
  const flap=(s,points)=>{
    for(let i=1;i<points.length;i++) {
      const [u,y,w,wide]=points[i-1], [v,q,r,next]=points[i], [x0,y0,z0]=place(s,[u,y,w]), [x1,y1,z1]=place(s,[v,q,r])
      const ry=-s*turn, along=(x1-x0)*Math.cos(ry)-(z1-z0)*Math.sin(ry)
      b((x0+x1)/2,(y0+y1)/2,(z0+z1)/2,Math.hypot(along,q-y)+.09,.066,(wide+next)/2,soot,false,
        Math.atan2(q-y,along),ry,'oval',{k:.02,flow:[x1-x0,y1-y0,z1-z0]})
    }
  }
  const tuft=(s,root,elbow,tip,width,color)=>strand(b,[root,elbow,tip].map(p=>place(s,p)),width,color)
  bone('earL',-.18,.945,.235,{parent:'head'})
  style({...tufts,k:.014})
  flap(-1,[[-.01,.94,0,.17],[.07,.955,0,.24],[.12,.885,.01,.27],[.138,.79,.015,.26],[.14,.71,.02,.2]])
  tuft(-1,[.12,.88,-.075],[.17,.77,-.115],[.145,.6,-.11],.092,soot)
  tuft(-1,[.13,.82,-.03],[.19,.7,-.05],[.165,.525,-.045],.1,char)
  tuft(-1,[.13,.81,.035],[.195,.69,.045],[.175,.5,.03],.104,soot)
  tuft(-1,[.12,.83,.085],[.175,.72,.115],[.15,.55,.11],.092,char)
  tuft(-1,[.07,.95,.05],[.16,.92,.07],[.18,.74,.07],.084,soot)
  tuft(-1,[.05,.96,-.03],[.155,.945,-.055],[.18,.78,-.06],.084,char)
  bone('earR',.165,.955,.235,{parent:'head'})
  style({...tufts,k:.014})
  flap(1,[[-.03,.94,0,.2],[.045,1.0,0,.26],[.12,1.015,.005,.28],[.19,.955,.012,.26],[.215,.875,.02,.18]])
  tuft(1,[.15,.98,-.07],[.225,.92,-.115],[.212,.76,-.11],.092,soot)
  tuft(1,[.18,.95,-.015],[.265,.86,-.03],[.24,.69,-.03],.1,char)
  tuft(1,[.18,.94,.055],[.26,.86,.075],[.235,.72,.075],.094,soot)
  tuft(1,[.07,1.02,.04],[.17,1.07,.06],[.245,.94,.07],.08,char)
  tuft(1,[.05,1.01,-.03],[.15,1.065,-.055],[.24,.93,-.06],.08,soot)
  b(...place(1,[.13,.92,.06]),.15,.17,.1,'#8a5a62',false,-.7,-.6,'oval',{paint:true,feather:.02})
}

// A short jaw proud of the upper muzzle, on its own hinge.
function jaw(b,bone,style) {
  bone('jaw',0,.655,.36,{parent:'head'})
  style(short)
  b(0,.6,.475,.196,.092,.25,snow,false,0,0,'soft')
  b(0,.598,.54,.164,.082,.13,snow)
  b(0,.65,.49,.15,.05,.2,'#6b2637',false,0,0,'oval',{cut:true,k:.008,...wet,rough:.3})
  style(tufts)
  for(const [x,y,z,u,v,w,p,q,r,width,color] of [
    [-.08,.6,.47,-.128,.545,.496,-.136,.475,.462,.062,snow],
    [.08,.6,.47,.124,.55,.496,.14,.468,.468,.064,snow],
    [-.058,.592,.54,-.092,.54,.584,-.094,.472,.548,.06,snow],
    [.06,.592,.54,.09,.536,.584,.1,.48,.546,.06,snow],
    [-.026,.585,.568,-.044,.525,.622,-.034,.452,.58,.06,snow],
    [.024,.585,.568,.036,.528,.622,.046,.46,.582,.058,snow],
    [0,.57,.53,-.002,.52,.575,.004,.438,.536,.062,snow]])
    strand(b,[[x,y,z],[u,v,w],[p,q,r]],width,color)
  strand(b,[[.05,.606,.57],[.084,.615,.606],[.116,.55,.59]],.05,snow)
  // The soft pretzel from the boardwalk. She knows.
  style({skin:null,detail:'none',fuzz:0,rough:.6})
  b(-.078,.538,.596,.034,.024,.024,'#b9713a',false,.5,.3,'soft')
  b(-.074,.545,.607,.009,.008,.007,'#fff6de',false,.4,.2,'box')
  b(-.086,.535,.605,.007,.008,.007,'#fff6de',false,.1,.3,'box')
  // A dark lip turns up at both corners into her lopsided grin.
  style({skin:'lip',k:.008,...wet,rough:.3})
  for(const s of [-1,1]) {
    const o=s>0?.006:0
    strand.link(b,[0,.632,.594],[s*.05,.636,.588],.024,'#4a2c35')
    strand.link(b,[s*.05,.636,.588],[s*.09,.655+o*.5,.562],.022,'#4a2c35')
  }
  // Two milk teeth and one large fang, all on her left.
  const enamel='#fff2d2'
  style({skin:null,...wet,rough:.16})
  b(.014,.65,.598,.017,.03,.015,enamel,false,.09,0,'soft')
  b(.035,.652,.596,.018,.034,.016,enamel,false,-.06,0,'soft')
  strand.point(b,[.078,.612,.59],[.061,.728,.622],.041,enamel,{clump:0})
  // The tongue rests over her lip on the other side.
  style({skin:'tongue',k:.012,...wet,rough:.28})
  strand.link(b,[-.03,.642,.46],[-.034,.65,.56],.06,'#e8707f')
  b(-.036,.642,.592,.062,.034,.05,'#e8707f')
  b(-.038,.614,.608,.06,.07,.024,'#ee8290',false,.06)
  b(-.038,.622,.622,.006,.062,.014,'#c9516a',false,.06,0,'oval',{cut:true,k:.006})
}

export function adaFace({b,bone,style}) {
  style(coat)
  b(0,.805,.235,.5,.42,.42,snow,false,0,0,'oval',{clump:.008,flow:[0,-.4,-1]})
  b(0,.9,.27,.4,.24,.34,snow)
  b(0,.71,.3,.42,.27,.3,snow)
  style(short)
  for(const s of [-1,1]) {
    b(s*.13,.715,.37,.2,.17,.17,snow)
    b(s*.06,.69,.5,.13,.105,.13,snow,false,-s*.12)
  }
  b(0,.705,.47,.19,.13,.2,snow,false,0,0,'soft')
  b(0,.77,.44,.1,.17,.14,snow)
  b(0,.88,.4,.16,.16,.12,snow)
  // Cream gathers under the ears and cheeks. The blaze and muzzle stay palest.
  for(const s of [-1,1])b(s*.26,.66,.27,.26,.36,.34,flax,false,0,0,'oval',{paint:true,feather:.06})
  b(0,.74,.5,.24,.4,.3,chalk,false,0,0,'oval',{paint:true,feather:.05})
  // Pewter hair over the nape and her right brow, painted so it dissolves.
  b(-.01,.83,.02,.62,.44,.34,silver,false,0,0,'oval',{paint:true,feather:.05})
  b(-.02,.86,-.01,.34,.4,.26,ash,false,0,0,'oval',{paint:true,feather:.055})
  b(-.19,.98,.33,.32,.26,.42,ash,false,.5,0,'oval',{paint:true,feather:.045})
  b(.24,.99,.24,.16,.16,.22,silver,false,-.5,0,'oval',{paint:true,feather:.045})
  for(const s of [-1,1])b(s*.13,.6,.53,.13,.13,.16,'#e3c6a2',false,0,0,'oval',{paint:true,feather:.04})
  // A warm mask gathers round each eye and fades before it reaches the cheek.
  for(const {s,x,y,z} of looks)
    b(x-s*.004,y+.004,z+.02,.166,.186,.2,mask,false,s*.12,0,'oval',{paint:true,feather:.02})
  for(const e of looks) {
    eye(b,e)
    // Real lids: two shells the ball looks out between. The upper one is
    // thick and stays well open. The lower one is pushed up by her grin.
    const {x,y,z,turn}=e, lid={skin:'rim '+e.s,k:.005}
    b(x,y+.061,z-.022,.17,.132,.112,'#ab9581',false,e.s*.04,turn,'oval',lid)
    b(x,y-.036,z-.015,.158,.128,.11,flax,false,e.s*.1,turn,'oval',lid)
  }
  style(tufts)
  fringe(b)
  for(const s of [-1,1]) cheek(b,s)
  // Roof of the mouth, seen when the jaw drops.
  b(0,.638,.47,.13,.05,.2,'#4a1f2c',false,0,0,'oval',{cut:true,k:.008,...wet,rough:.3})
  // Big soft nose with real nostrils.
  // It is watched as closely as the eyes are, so it borrows their fine grain.
  style({skin:'eye nose',k:.014,...wet,rough:.2})
  b(0,.745,.578,.118,.066,.072,'#292229')
  b(0,.722,.582,.078,.062,.058,'#292229')
  for(const s of [-1,1]) {
    b(s*.03,.735,.59,.052,.05,.05,'#292229')
    b(s*.034,.727,.612,.027,.019,.03,'#0f0c13',false,s*.4,0,'oval',{cut:true,k:.006})
  }
  b(0,.706,.612,.006,.05,.02,'#0f0c13',false,0,0,'oval',{cut:true,k:.005})
  // The corners of her grin stay up on the cheeks when the jaw drops.
  style({skin:'lip',k:.008,...wet,rough:.3})
  for(const s of [-1,1]) strand.link(b,[s*.088,.66,.572],[s*.132,.704,.532],.021,'#4a2c35')
  jaw(b,bone,style)
  ears(b,bone,style)
  bone('brow',0,.795,.392,{parent:'head'})
  style({...tufts,skin:'brow'})
  for(const s of [-1,1]) brows(b,s)
  bone('lids',0,.795,.392,{parent:'head'})
  style({...short,k:.004})
  for(const e of looks) lids(b,e)
}
