// A top-heavy scarab with a hedge for hair. Pinstripes over the shoulders,
// polished wing cases for coat-tails and an enormous, delighted grin. The
// pumpkin in his buttonhole is the only thing about him that glows.
import {eyeball, gold, half, ink, ivory, limb, lidLine, plume, red, shut, sides, tuft} from './kit.js'

export function beetel({b,bone,arm,foot,style},stripe,leaf,shell) {
  const face='#3f9f62', muzzle='#b8e79c', deep='#22ae5c', lime='#88ee69', moss='#1a7a4c', plum='#7b4a99', dusk='#573574', wine='#54173a'
  // The skin is named, so thin parts melt into it and never pass for an eye.
  const suit={skin:'body',detail:'none',fuzz:.45,rough:.75,k:.03,clump:undefined,flow:undefined}
  const hide={skin:'body',detail:'none',fuzz:.35,rough:.7,k:.024,clump:undefined,flow:undefined}
  const polish={detail:'gloss',fuzz:0,rough:.22}

  // Shoulders like a wardrobe, a pinched waist and a short flared skirt.
  style(suit)
  limb(b,[[0,.57,-.01,.46,.4],[0,.68,-.015,.48,.42],[0,.83,-.02,.7,.54],[0,.98,-.03,.86,.57],[0,1.09,-.03,.76,.44]],stripe)
  for(const i of sides) {
    b(.33*i,1.075,-.01,.36,.25,.38,stripe,false,-.22*i)
    limb(b,[[.13*i,.69,.12,.22,.12],[.17*i,.6,.135,.17,.11],[.2*i,.51,.12,.03,.04]],stripe)
  }
  // Pinstripes hang from the shoulders and crowd together at the waist.
  for(let k=0;k<18;k++) {
    const a=(k+.5)*Math.PI/9, x=.4*Math.sin(a), z=.27*Math.cos(a)
    b(.8*x,.8,-.02+.8*z,.95,.034,.5,shell,false,half,Math.atan2(Math.sin(a)/.4,Math.cos(a)/.27),'box',{paint:true})
  }
  // A plum waistcoat with his own ribs embroidered on it.
  style({...suit,skin:'waistcoat',k:.012})
  limb(b,[[0,1.09,.145,.36,.2],[0,.95,.175,.46,.25],[0,.8,.17,.42,.24],[0,.68,.15,.36,.2],[0,.575,.145,.16,.12]],plum)
  style({...suit,skin:'eye ribs',k:.004})
  for(const i of sides) for(const [y,w,z] of [[1.005,.125,.284],[.905,.145,.294],[.805,.12,.284]])
    limb(b,[[.012*i,y,z,.036,.034],[.075*i,y+.024,z-.01,.044,.034],[w*i,y-.006,z-.034,.034,.034],[1.08*w*i,y-.04,z-.05,.02,.024]],shell)
  limb(b,[[0,1.05,.262,.04,.034],[0,.93,.299,.046,.034],[0,.765,.284,.034,.03]],shell)
  for(const y of [.7,.635]) b(0,y,.254,.042,.042,.026,gold,false,0,0,'oval',{skin:null,detail:'metal'})
  // The collar is wide enough to hang-glide with, and it is usually popped.
  style({...suit,skin:'collar',k:.008})
  for(const i of sides) {
    limb(b,[[.14*i,1.19,.08,.14,.07],[.225*i,1.09,.2,.2,.055],[.25*i,.96,.25,.16,.05],[.2*i,.8,.25,.05,.04]],plum)
    limb(b,[[.15*i,1.2,.11,.13,.07],[.3*i,1.175,.19,.18,.055],[.44*i,1.2,.17,.1,.045],[.56*i,1.27,.13,.012,.02]],'#9a63bb')
    limb(b,[[.05*i,1.2,-.2,.16,.06],[.17*i,1.21,-.14,.17,.06],[.24*i,1.215,0,.14,.06]],plum)
  }
  // Tiny pumpkin buttonhole, lit from inside.
  style({...polish,skin:'pumpkin',k:.004})
  const px=.245, py=1.015, pz=.305
  for(const [u,w,d] of [[-.043,.065,.09],[0,.07,.1],[.043,.065,.09]]) b(px+u,py,pz,w,.115,d,'#ff8a2c')
  limb(b,[[px,py+.055,pz,.026,.026],[px+.014,py+.09,pz+.005,.018,.018]],moss)
  for(const i of sides) b(px+.029*i,py+.014,pz+.048,.026,.03,.014,'#ffe27a',true,.5*i,0,'box',{skin:null})
  b(px,py-.026,pz+.049,.062,.022,.014,'#ffe27a',true,0,0,'oval',{skin:null})
  // His diary is always open at October 86.
  style({...hide,rough:.8,skin:null})
  b(-.27,.7,.175,.115,.14,.014,ivory,false,.18,-.3,'box')
  b(-.28,.75,.182,.115,.034,.014,red,false,.18,-.3,'box')
  for(const u of [-.026,.018]) b(-.27+u,.697+u*.18,.185-u*.3,.024,.045,.008,ink,false,.18,-.3,'oval')

  // Wing cases: two polished shells, bone piping and the wing tips below.
  for(const i of sides) {
    const line=[[.12,1.14,-.2,.2,.1],[.175,1.0,-.29,.35,.16],[.21,.81,-.335,.41,.19],[.22,.62,-.335,.35,.16],[.215,.47,-.32,.2,.1],[.195,.4,-.31,.05,.05]]
    style({...hide,skin:'wing'+i,detail:'leather',rough:.4,k:.01})
    limb(b,[[.17*i,.62,-.31,.28,.05],[.26*i,.45,-.33,.26,.045],[.36*i,.29,-.36,.15,.035],[.45*i,.18,-.4,.02,.02]],lime)
    limb(b,[[.13*i,.55,-.3,.18,.045],[.13*i,.38,-.325,.15,.04],[.15*i,.25,-.35,.02,.02]],leaf)
    style({...polish,skin:'case'+i,k:.014})
    limb(b,line.map(([x,...p])=>[x*i,...p]),'#6b3f92')
    // Bone piping round each shell and one seam that follows its curve.
    limb(b,line.map(([x,y,z,h],k)=>[(x+.49*h)*i,y,z-.01,k<5?.034:.03,.045]),shell,{k:.005})
    for(let k=0;k<4;k++) {
      const [p,q]=[line[k],line[k+1]], x=p[0]+.1*p[3], v=q[0]+.1*q[3]
      b((x+v)/2*i,(p[1]+q[1])/2,-.45,Math.hypot(v-x,q[1]-p[1])*1.08,.036,.3,shell,false,Math.atan2(q[1]-p[1],(v-x)*i),0,'box',{paint:true})
    }
  }

  for(const i of sides) {
    foot(i,.19,.598)
    style(suit)
    limb(b,[[.17*i,.62,-.01,.27,.3],[.235*i,.5,.01,.26,.28],[.285*i,.38,.02,.19,.21],[.315*i,.24,.01,.2,.22]],stripe)
    for(const [x,y,a] of [[.21,.545,-1.1],[.25,.46,-1.17],[.28,.375,-1.26],[.302,.29,-1.35]]) b(x*i,y,.01,.036,.5,.5,shell,false,a*i,0,'tube',{paint:true})
    // Trouser hems that lost an argument with a sandworm.
    for(let k=0;k<9;k++) {
      const a=k*2*Math.PI/9, c=Math.sin(a), s=Math.cos(a)
      tuft(b,[.315*i+.07*c,.25,.01+.075*s],[.325*i+.13*c,k%2?.16:.105,.015+.14*s],.1,.08,stripe,{k:.01})
    }
    style({...hide,skin:'foot'})
    limb(b,[[.32*i,.2,.0,.13,.14],[.325*i,.11,-.01,.17,.2]],face)
    b(.335*i,.07,.11,.27,.14,.33,face)
    for(const k of [-1,0,1]) {
      b(.342*i+.088*k,.066,.245-.03*Math.abs(k),.11,.12,.16,face,false,0,k*.24,'oval',{k:.008})
      b(.345*i+.104*k,.05,.318-.036*Math.abs(k),.066,.06,.06,ivory,false,0,k*.3,'oval',{...polish,k:.003})
    }

    arm(i,.481,1.043)
    style(suit)
    limb(b,[[.43*i,1.075,-.005,.25,.28],[.535*i,.98,.01,.23,.25],[.62*i,.86,.04,.17,.19],[.675*i,.75,.1,.18,.19]],stripe)
    for(const [x,y,a] of [[.47,1.04,-.72],[.535,.975,-.82],[.592,.9,-.95],[.638,.82,-1.05]]) b(x*i,y,.03,.036,.5,.5,shell,false,i>0?a:Math.PI-a,0,'tube',{paint:true})
    style({...suit,skin:'cuff',k:.01})
    b(.683*i,.725,.115,.07,.23,.23,plum,false,i>0?-1.1:-Math.PI+1.1,0,'soft')
    // Big glad hands, already halfway to a hug.
    style({...hide,skin:'hand',k:.016})
    b(.71*i,.625,.17,.22,.2,.15,face,false,.3*i)
    for(const [u,v,t] of [[.025,-.17,.05],[.12,-.14,.05],[.185,-.055,.05]])
      limb(b,[[(.71+.4*u)*i,.625+.45*v,.18,.095,.1],[(.712+.8*u)*i,.625+.85*v,.175+.6*t,.088,.09],[(.715+u)*i,.625+1.12*v,.175+t,.078,.08,muzzle]],face,{k:.007})
    limb(b,[[.64*i,.65,.2,.09,.09],[.585*i,.635,.255,.082,.082],[.572*i,.6,.295,.066,.066,muzzle]],face)
  }

  bone('tail',-.06,.655,-.284)
  style({...suit,k:.01})
  plume(b,[[-.06,.655,-.284,.085],[-.26,.463,-.5,.085],[-.569,.369,-.616,.082],
    [-.812,.445,-.528,.076],[-.907,.667,-.376,.06],[-.901,.845,-.31,.001]],
    t=>t>3.7?leaf:Math.floor(t*4.4)%2?shell:stripe)
  bone('tailTrim',-.06,.655,-.284)
  style({...hide,detail:'fur',fuzz:.25,rough:.5,clump:.005,k:.012})
  limb(b,[[-.905,.68,-.375,.1,.09],[-.98,.8,-.33,.17,.11],[-.96,.94,-.28,.12,.08],[-.86,1.0,-.25,.015,.02]],leaf)
  limb(b,[[-.9,.67,-.37,.08,.08],[-.83,.76,-.32,.12,.08],[-.76,.79,-.28,.015,.02]],lime)

  bone('head',0,1.221,0)
  style({...hide,k:.03})
  b(0,1.49,.01,.65,.54,.5,face)
  b(0,1.365,.115,.56,.27,.39,muzzle)
  b(0,1.285,.12,.38,.16,.31,muzzle)
  for(const i of sides) b(.215*i,1.425,.13,.2,.17,.2,face)
  for(const i of sides) b(.142*i,1.53,.25,.3,.33,.24,plum,false,-.2*i,0,'oval',{paint:true,feather:.012})
  // A grin from ear to ear, if he had ears.
  const mouth={cut:true,k:.006,...polish,rough:.5}
  limb(b,[[-.215,1.42,.25,.025,.12],[-.13,1.352,.3,.09,.2],[0,1.318,.32,.13,.22],[.13,1.355,.3,.095,.2],[.23,1.437,.24,.025,.12]],wine,mouth)
  style({...polish,skin:'smile',k:.006})
  limb(b,[[-.15,1.385,.235,.035,.04],[0,1.366,.272,.05,.04],[.15,1.39,.235,.035,.04]],ivory)
  b(-.045,1.35,.29,.016,.06,.06,wine,false,0,0,'oval',{cut:true,k:.002})
  b(0,1.268,.255,.19,.06,.12,'#ef6078',false,0,0,'oval',{skin:'tongue'})
  style({...hide,skin:'nose',k:.012,rough:.4})
  b(0,1.45,.3,.115,.075,.09,deep)
  for(const i of sides) {
    // One pupil never quite got over 1986.
    const at=i>0?[.128,1.548,.215,.21,.23]:[-.137,1.552,.215,.245,.27]
    style(null)
    eyeball(b,stare,...at,i*.33,i*.33,i>0?.8:1.08)
    style({...hide,k:.007})
    lidLine(b,...at,i*.33,dusk,{thick:.12,skin:'rim'})
    lidLine(b,...at,i*.33,plum,{thick:.08,lower:true,from:.12,to:.88})
    style({...hide,detail:'fur',fuzz:.25,rough:.5,k:.01,skin:'brow'})
    const up=i>0?.03:0
    limb(b,[[.05*i,1.69+up,.245,.05,.06],[.14*i,1.735+up,.225,.085,.075],[.23*i,1.72+up,.175,.07,.07],[.33*i,1.76+up,.12,.012,.02]],'#125e3c')
  }
  // Seven leaf-curls, all leaning the way the wind last blew.
  style({...hide,detail:'fur',fuzz:.25,rough:.45,clump:.006,k:.014,skin:'mane'})
  b(0,1.56,-.075,.68,.52,.5,moss)
  const curls=[
    [[-.25,1.5,-.08],[-.42,1.53,-.13],[-.53,1.66,-.15],[-.46,1.8,-.12],.2,leaf],
    [[-.2,1.64,.0],[-.36,1.76,.05],[-.38,1.92,.06],[-.24,2.0,.05],.2,deep],
    [[-.09,1.7,-.08],[-.17,1.88,-.13],[-.08,2.0,-.14],[.06,1.96,-.1],.2,lime],
    [[.03,1.71,.02],[.08,1.9,.05],[.22,2.0,.05],[.36,1.93,.06],.2,leaf],
    [[.13,1.67,-.08],[.29,1.79,-.14],[.45,1.83,-.15],[.57,1.73,-.11],.2,deep],
    [[.22,1.56,.0],[.39,1.62,.03],[.54,1.6,.05],[.63,1.48,.06],.19,leaf],
    [[-.1,1.72,.1],[.0,1.82,.21],[.15,1.8,.28],[.27,1.7,.27],.15,lime]]
  for(const [p,q,r,s,w,c] of curls) {
    const run=[[...p,.8*w,.18],[...q,w,.17],[...r,.75*w,.13],[...s,.012,.018]]
    limb(b,run,c)
    // A folded midrib, like a leaf that grew here.
    limb(b,run.map(([x,y,z,h,d])=>[x,y,z+.5*d,.2*h+.004,.25*d+.008]),c===lime?leaf:lime,{k:.005,clump:0})
  }
  for(const [p,q,r,c] of [[[-.19,1.52,-.24],[-.27,1.36,-.31],[-.17,1.22,-.36],leaf],[[0,1.55,-.28],[-.03,1.36,-.37],[.09,1.2,-.41],deep],[[.19,1.54,-.23],[.2,1.38,-.31],[.33,1.26,-.35],leaf],[[-.12,1.74,-.16],[-.08,1.72,-.33],[.08,1.6,-.42],lime],[[.08,1.76,-.14],[.17,1.72,-.3],[.32,1.57,-.36],leaf]])
    limb(b,[[...p,.2,.14],[...q,.17,.12],[...r,.012,.018]],c)

  // Sideburns he has been growing since the seventies. The eighteen-seventies.
  for(const i of sides) {
    tuft(b,[.29*i,1.5,.06],[.365*i,1.29,.17],.15,.1,deep)
    tuft(b,[.27*i,1.44,.05],[.3*i,1.215,.1],.11,.09,leaf)
  }

  bone('lids',0,1.221,0,{parent:'head'})
  style(hide)
  shut(b,.128,1.548,.215,.21,.23,.33,face,'#24304a','lid1')
  shut(b,-.137,1.552,.215,.245,.27,-.33,face,'#24304a','lid-1')
}

// gaze() with a choice of pupil, because his do not agree.
function stare(b,x,y,z,w,h,yaw,pupil) {
  const c=Math.cos(yaw), s=Math.sin(yaw)
  const layer=(u,v,t,wide,high,deep,color,lit=false)=>
    b(x+(u*c+t*s)*w,y+v*h,z+(t*c-u*s)*w,wide*w,high*h,deep*w,color,lit,0,yaw)
  layer(0,0,0,1,1,.55,'#161021')
  layer(0,-.012,.069,.9,.9,.483,'#f4b52c')
  layer(0,-.11,.111,.79,.66,.419,'#fff07a')
  layer(0,.03,.149,.6*pupil,.66*pupil,.391,'#1a1030')
  layer(-.126,.161,.338,.21,.18,.064,'#fff8e6',true)
  layer(.112,-.093,.336,.091,.08,.046,'#f9faff',true)
}
