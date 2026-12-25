// An exclamation mark in evening dress. A tuxedo cat in an actual tuxedo,
// whose hat is a third of him. The hat's diamond and the wand tip glow.
import {front, gaze, gold, half, ink, ivory, limb, lidLine, plume, shut, sides, tuft} from './kit.js'

export function abra({b,bone,arm,foot,style,span,disc},velvet,cyan,silk) {
  const tail='#3c4784', satin='#7c8fe0', frost='#d5edff', fur='#434e8a', dark='#2a2f54', sky='#82efff', patent='#2c2440', band='#7cc6ff'
  // The skin is named, so thin parts melt into it and never pass for an eye.
  const cloth={skin:'body',detail:'none',fuzz:.45,rough:.7,k:.016}
  const sheen={detail:'leather',fuzz:0,rough:.36}
  const linen={detail:'none',fuzz:.2,rough:.75,k:.008}
  const coat={skin:'body',detail:'fur',fuzz:1,rough:.85,clump:.006,k:.024,flow:[0,1,-.5]}

  style(cloth)
  limb(b,[[0,.7,-.005,.27,.24],[0,.8,-.005,.27,.235]],dark)
  limb(b,[[0,.82,-.01,.28,.25],[0,.92,0,.27,.24],[0,1.05,0,.35,.28],[0,1.16,-.01,.33,.25]],tail)
  for(const i of sides) {
    b(.165*i,1.165,-.005,.2,.12,.22,tail,false,-.12*i)
    // Swallowtails with a cyan lining, cut long enough to sweep the snow.
    const fall=[[.085,.9,-.1,.17,.08],[.12,.74,-.16,.2,.06],[.175,.56,-.225,.2,.05],[.235,.38,-.285,.15,.045],[.29,.235,-.32,.03,.03]]
    limb(b,fall.map(([x,...p])=>[x*i,...p]),tail,{k:.01})
    limb(b,fall.slice(1).map(([x,y,z,h,d])=>[x*i,y+.02,z+.026,.84*h,.7*d]),cyan,{k:.004,...sheen})
    // Satin piping keeps the tails legible from behind.
    limb(b,fall.map(([x,y,z,h,d],k)=>[(x+.46*h)*i,y,z-.2*d,k<4?.024:.02,.024]),satin,{k:.004,...sheen})
    // The front is cut away in two points over a silk waistcoat.
    limb(b,[[.1*i,.92,.085,.13,.08],[.115*i,.83,.09,.12,.07],[.135*i,.755,.085,.03,.04]],tail,{k:.01})
  }
  style({...linen,skin:'shirt'})
  limb(b,[[0,1.14,.09,.13,.09],[0,1.0,.115,.15,.08],[0,.87,.105,.14,.07]],silk)
  for(const i of sides) limb(b,[[.035*i,.87,.112,.09,.06],[.048*i,.79,.115,.03,.04]],silk)
  for(const y of [.94,.885]) b(0,y,.153,.026,.026,.018,gold,false,0,0,'oval',{skin:null,detail:'metal'})
  // The back earns its keep: a half belt, two buttons and a deep vent.
  style({...sheen,skin:'belt',k:.006})
  limb(b,[[-.14,.9,-.09,.055,.04],[-.07,.895,-.132,.06,.034],[0,.893,-.142,.06,.034],[.07,.895,-.132,.06,.034],[.14,.9,-.09,.055,.04]],satin)
  for(const i of sides) b(.075*i,.895,-.155,.036,.036,.022,gold,false,0,0,'oval',{skin:null,detail:'metal'})
  // Wide satin lapels, notched, laid over the coat with real thickness.
  style({...sheen,skin:'lapel',k:.006})
  for(const i of sides) {
    limb(b,[[.095*i,1.2,.055,.07,.05],[.13*i,1.1,.122,.125,.038],[.09*i,.98,.155,.085,.036],[.048*i,.9,.14,.025,.03]],satin)
    limb(b,[[.085*i,1.215,.0,.09,.06],[.155*i,1.165,.09,.09,.036],[.22*i,1.15,.105,.02,.025]],satin)
    limb(b,[[.02*i,1.205,-.13,.075,.05],[.085*i,1.215,-.05,.085,.06]],satin)
  }
  // A cravat with a proper knot and three falls of linen.
  style({...linen,skin:'cravat',k:.007})
  for(const [y,z,w,h] of [[1.0,.17,.12,.11],[1.055,.185,.165,.11],[1.11,.185,.15,.1]]) {
    b(0,y,z,w,h,.07,frost)
    for(const i of sides) b(.34*w*i,y-.02,z+.018,.06,h*.85,.06,frost,false,.35*i)
  }
  b(0,1.165,.18,.1,.07,.08,silk,false,0,0,'soft')
  b(0,1.115,.232,.04,.052,.028,cyan,false,0,0,'oval',{skin:null,detail:'gloss'})

  for(const i of sides) {
    foot(i,.117,.716)
    style(cloth)
    limb(b,[[.09*i,.735,0,.17,.2],[.125*i,.6,.022,.135,.155],[.165*i,.455,.04,.1,.11],[.2*i,.33,.01,.11,.125],[.225*i,.2,0,.08,.095]],dark)
    // A satin side stripe down to the spats.
    for(const [x,y,a] of [[.17,.62,-1.3],[.215,.46,-1.29],[.26,.3,-1.37]]) b(x*i,y,.02,.2,.034,.07,satin,false,a*i,0,'box',{paint:true})
    style({...linen,skin:'spat',k:.01})
    limb(b,[[.222*i,.245,0,.13,.145],[.228*i,.17,.008,.105,.13],[.234*i,.1,.035,.13,.2]],silk)
    hoop3(b,.222*i,.25,0,.062,.07,.026,frost)
    for(const y of [.2,.15]) b(.284*i,y,.03,.02,.02,.02,gold,false,0,0,'oval',{skin:null,detail:'metal'})
    // Winkle-picker shoes: heel, sole and a toe that lifts.
    style({detail:'gloss',fuzz:0,rough:.18,skin:'shoe',k:.012})
    const turn=.3*i, run=(d,y,h,w)=>[.234*i+d*Math.sin(turn),y,-.01+d*Math.cos(turn),h,w]
    limb(b,[run(-.05,.07,.09,.11),run(.05,.075,.1,.135),run(.15,.06,.075,.125),run(.24,.06,.045,.07),run(.31,.085,.02,.022)],patent,{yaw:turn-half})
    limb(b,[run(-.05,.02,.036,.125),run(.05,.018,.03,.15),run(.15,.016,.03,.14),run(.235,.03,.026,.08)],satin,{yaw:turn-half,k:.005})

    arm(i,.204,1.173)
    const wrist=i<0?.775:1.0
    style(cloth)
    limb(b,[[.19*i,1.165,-.005,.16,.18],[.255*i,1.06,.015,.125,.135],[.315*i,.955,.05,.105,.115],[.36*i,(wrist+.95)/2,.13,.105,.11],[.39*i,wrist+.01,.2,.125,.125]],tail)
    style({...linen,skin:'cuff',k:.008})
    span(.385*i,wrist+.005,.2,.4*i,wrist-.005,.24,.15,frost)
    b(.33*i,wrist,.215,.028,.028,.028,gold,false,0,0,'oval',{skin:null,detail:'metal'})
    // White gloves. His right-hand rule: always show an empty palm.
    style({...linen,skin:'glove',k:.012})
    if(i>0) {
      b(.408,1.0,.29,.13,.155,.1,silk,false,-.13)
      for(const k of [-1,0,1]) {const s=.015*k; limb(b,[[.475+s,1.0+.046*k,.3,.05,.06],[.463+s,1.002+.046*k,.355,.044,.05],[.405+s,.998+.046*k,.372,.04,.04]],silk,{k:.005})}
      limb(b,[[.36,1.03,.28,.06,.06],[.355,1.075,.325,.05,.05],[.392,1.082,.362,.036,.036]],silk)
      style({detail:'gloss',fuzz:0,rough:.2,skin:'wand',k:.004})
      span(.37,.84,.33,.53,1.33,.33,.042,patent)
      span(.53,1.33,.33,.553,1.402,.33,.047,silk)
      span(.37,.84,.33,.355,.793,.33,.047,silk)
      for(const [u,v] of [[0,.09],[0,-.09],[.062,0],[-.062,0]])
        b(.583+u/2,1.497+v/2,.33,Math.hypot(u,v),.062,.05,cyan,true,Math.atan2(v,u),0,'cone',{skin:'spark',k:.012})
      for(const [x,y,q] of [[.665,1.59,.03],[.51,1.565,.022]]) b(x,y,.34,q,q,q,frost,true,.785,0,'box',{skin:null})
    } else {
      b(-.415,.765,.285,.13,.075,.12,silk,false,-.2)
      for(const [u,v,t,q] of [[-.535,.79,.36,.05],[-.51,.83,.405,.052],[-.452,.85,.425,.05]])
        limb(b,[[-.43,.765,.3,.055,.06],[(u-.43)/2-.012,(v+.745)/2,(t+.32)/2,.05,.052],[u,v,t,.036,.038]],silk,{k:.006})
      limb(b,[[-.37,.77,.29,.055,.055],[-.345,.815,.335,.046,.046],[-.37,.86,.365,.034,.034]],silk)
      // The coin he is about to lose.
      disc(-.44,.905,.425,.12,.022,gold)
      disc(-.44,.905,.436,.085,.012,'#ffd98a')
    }
  }

  bone('tail',0,.794,-.109)
  style({...coat,clump:.004,flow:undefined})
  plume(b,[[0,.794,-.109,.061],[.249,.641,-.322,.057],[.512,.647,-.446,.052],
    [.685,.769,-.427,.05],[.736,.974,-.356,.044],[.715,1.136,-.319,.001]],
    t=>t>3.72?silk:t>3.5?cyan:fur)
  bone('tailTrim',0,.794,-.109)
  // A spade from the deck he swears is complete.
  style({k:.018})
  limb(b,[[.735,.98,-.35,.05,.05],[.73,1.03,-.34,.15,.06],[.725,1.09,-.33,.3,.065],[.718,1.15,-.325,.2,.055],[.71,1.21,-.32,.09,.04],[.703,1.285,-.315,.012,.018]],silk,{k:.02})
  for(const i of sides) limb(b,[[.728+.06*i,1.09,-.33,.1,.06],[.735+.13*i,1.045,-.335,.1,.055],[.74+.165*i,1.0,-.34,.02,.02]],silk,{k:.02})
  b(.722,1.105,-.3,.12,.15,.04,cyan,false,.785,0,'box',{paint:true})

  bone('head',0,1.257,0)
  const skull=[0,1.42,-.005,.6,.46,.53]
  style(coat)
  b(...skull,fur)
  for(const i of sides) b(.14*i,1.335,.04,.31,.26,.37,fur)
  b(0,1.27,.02,.33,.18,.34,fur)
  style({clump:.001,k:.018,fuzz:.7,flow:[0,-1,.2]})
  b(0,1.32,.2,.2,.15,.14,silk)
  for(const i of sides) b(.055*i,1.298,.25,.125,.092,.1,silk)
  b(0,1.228,.2,.16,.085,.13,silk)
  for(const i of sides) b(.085*i,1.255,.17,.11,.1,.13,silk)
  // A goatee, waxed to a point. He is a professional.
  tuft(b,[0,1.225,.215],[.012,1.135,.3],.075,.06,silk,{clump:0,k:.012})
  // The smile of someone with a card up his sleeve, higher on one side.
  const smile={paint:true,clump:0,detail:'none',fuzz:0,rough:.5}
  limb(b,[[-.125,1.3,.22,.012,.16],[-.075,1.258,.25,.016,.14],[-.03,1.256,.28,.016,.12],[0,1.274,.29,.016,.1],[.03,1.256,.28,.018,.12],[.09,1.258,.25,.022,.14],[.155,1.325,.2,.012,.16]],'#54274d',smile)
  b(0,1.294,.3,.013,.045,.06,'#54274d',false,0,0,'oval',smile)
  b(.05,1.243,.28,.1,.05,.09,'#54274d',false,.22,0,'oval',{cut:true,k:.003,clump:0,detail:'gloss',fuzz:0})
  style({clump:undefined,detail:'gloss',fuzz:0,rough:.2,flow:undefined})
  b(0,1.335,.3,.066,.044,.05,'#f0a4bd',false,0,0,'oval',{skin:null})
  b(.052,1.228,.255,.07,.028,.05,'#e8708f',false,.2,0,'oval',{skin:'tongue'})
  b(.082,1.246,.281,.04,.026,.022,ivory,false,-half,0,'cone',{skin:null})
  for(const i of sides) {
    // Mutton chops: one solid lobe a side, combed three times, with a flick.
    style({...coat,clump:.004,k:.02,flow:undefined,skin:'chops'})
    limb(b,[[.2*i,1.435,.085,.09,.11],[.265*i,1.36,.1,.19,.15],[.3*i,1.27,.12,.2,.15],[.375*i,1.2,.125,.13,.1],[.465*i,1.225,.115,.075,.06],[.505*i,1.3,.105,.014,.018]],silk)
    b(.17*i,1.25,.16,.16,.14,.14,silk,false,-.5*i)
    for(const [n,w] of [[-.055,.013],[0,.015],[.055,.013]])
      limb(b,[[(.235+.6*n)*i,1.35+.35*n,.2,w,.05],[(.3+.55*n)*i,1.255+.5*n,.205,w,.05],[(.385+.2*n)*i,1.19+.6*n,.18,.012,.04]],'#dbe3ef',{cut:true,k:.012,clump:0})
    style(null)
    const at=[i*.133,1.415,.205,.2,.235]
    gaze(b,...at,cyan,sky,i*.36)
    style({...coat,clump:0,k:.006,flow:undefined})
    lidLine(b,...at,i*.36,dark,{thick:.13})
    lidLine(b,...at,i*.36,fur,{thick:.07,lower:true,from:.15,to:.85})
    // White brows, one of them already waiting for the applause.
    const up=i>0?.022:0, brow=(x,y,h,d)=>[x*i,y+up,front(skull,x,y)+.008,h,d]
    style({skin:'brow',k:.006,detail:'fur',fuzz:.5,clump:0,rough:.8})
    limb(b,[brow(.055,1.548,.022,.03),brow(.115,1.573,.034,.036),brow(.18,1.562,.028,.034),brow(.225,1.532,.012,.02)],silk)
  }
  // The topper leans, and sits well back so that the face gets the light.
  // Everything on it is placed by [across, up, forward] and then tipped.
  const lean=.13, back=.157, slim=.88
  const up=[Math.sin(lean),Math.cos(lean)*Math.cos(back),-Math.cos(lean)*Math.sin(back)]
  const right=[Math.cos(lean),-Math.sin(lean),0], ahead=[Math.sin(lean)*Math.sin(back),Math.cos(lean)*Math.sin(back),Math.cos(back)]
  const hat=(u,v,w=0)=>[0,1,2].map(k=>[0,1.6,-.075][k]+slim*(u*right[k]+v*up[k]+w*ahead[k]))
  const roll=Math.asin(up[1]), turn=Math.atan2(-up[2],up[0])
  const ringed=(v,h,w,c,opts)=>b(...hat(0,v),slim*h,slim*w,slim*w,c,false,roll,turn,'tube',opts)
  style({...cloth,rough:.6,skin:'hat',k:.018})
  ringed(0,.04,.76,velvet)
  for(let k=0;k<44;k++) {
    const rim=j=>{const a=j*Math.PI/22; return hat(.38*Math.cos(a),.028*Math.cos(a)**2,.38*Math.sin(a))}
    const [p,q]=[rim(k),rim(k+1)], d=[0,1,2].map(j=>q[j]-p[j]), run=Math.hypot(d[0],d[2])
    b(...[0,1,2].map(j=>(p[j]+q[j])/2),.075,.046,.046,satin,false,Math.atan2(d[1],run),Math.atan2(-d[2],d[0]),'tube',{k:.012})
  }
  for(let k=0;k<=24;k++) {
    const t=k/24, w=.43-.045*Math.sin(Math.PI*Math.min(1,t*1.3))+.165*t*t
    ringed(.02+.395*t,.024,w,velvet)
  }
  ringed(.425,.034,.592,satin,{k:.006})
  ringed(.437,.034,.515,velvet,{k:.004})
  ringed(.082,.1,.442,band,{k:.005,...sheen})
  ringed(.036,.02,.459,satin,{k:.004,...sheen}); ringed(.13,.018,.444,satin,{k:.004,...sheen})
  const gem=hat(0,.11,.232)
  for(const [u,v] of [[0,.084],[0,-.084],[.055,0],[-.055,0]])
    b(gem[0]+u/2,gem[1]+v/2,gem[2]-.08*v,Math.hypot(u,v),.087,.045,sky,true,Math.atan2(v,u),0,'cone',{skin:'gem',k:.006})
  // Somebody in the hatband thinks the coast is clear.
  style({...coat,clump:0,k:.008,skin:'rabbit',flow:undefined})
  const [rx,ry,rz]=hat(.03,.13,-.255)
  b(rx,ry-.01,rz,.15,.11,.09,silk)
  for(const i of sides) {
    limb(b,[[rx+.035*i,ry+.03,rz,.05,.04],[rx+.055*i,ry+.12,rz-.02,.062,.036],[rx+(i<0?.07:.13)*i,ry+(i<0?.21:.17),rz-.03,.02,.02]],silk)
    limb(b,[[rx+.043*i,ry+.07,rz-.024,.03,.02],[rx+.058*i,ry+.13,rz-.038,.032,.018]],'#ff9db8',{k:.003})
    b(rx+.036*i,ry+.005,rz-.041,.022,.028,.016,ink,false,0,0,'oval',{skin:null,detail:'gloss'})
  }

  for(const i of sides) {
    // No room under the brim, so his ears go round it.
    bone(i<0?'earL':'earR',i*.25,1.47,-.03,{parent:'head'})
    style({...coat,clump:.004,flow:undefined})
    limb(b,[[.22*i,1.455,-.04,.19,.13],[.36*i,1.48,-.045,.19,.1],[.475*i,1.545,-.05,.13,.07],[.55*i,1.69,-.055,.02,.025]],fur)
    limb(b,[[.32*i,1.475,.01,.1,.07],[.44*i,1.525,-.01,.09,.055],[.515*i,1.61,-.025,.03,.035]],'#c98fb4',{cut:true,k:.008,clump:0})
  }
  bone('lids',0,1.257,0,{parent:'head'})
  style({...coat,clump:0,flow:undefined})
  for(const i of sides) shut(b,i*.133,1.415,.205,.2,.235,i*.36,fur,'#1d1f3a','lid'+i)
}

// A cuff lying flat around a limb.
function hoop3(b,x,y,z,r,q,thick,color) {
  for(let k=0;k<14;k++) {
    const a=(k+.5)*Math.PI/7
    b(x+r*Math.cos(a),y,z+q*Math.sin(a),.05,thick,thick,color,false,0,Math.atan2(-q*Math.cos(a),-r*Math.sin(a)),'tube',{k:.006})
  }
}
