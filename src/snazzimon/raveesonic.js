// The bouncer who wants you to like the band. A pear of violet fur balanced
// on two fluffy bell-bottoms, with a woofer for each fist and an equaliser
// for hair. Only his chevron brows glow.
import {eyeball, front, gaze, gold, half, hoop, ivory, limb, lidLine, plume, shut, sides, tuft} from './kit.js'

export function rave({b,bone,arm,foot,style,disc,span},fur,aqua,rose) {
  const deep='#393469', soft='#9483cf', pale='#b7a6ea', lilac='#b094f9', plum='#3b2a58', puff='#1f9a98', cuff='#157174'
  // The skin is named, so thin parts melt into it and never pass for an eye.
  const coat={skin:'body',detail:'fur',fuzz:1,rough:.9,clump:.013,k:.04,flow:[0,-1,-.3]}
  const short={skin:'body',detail:'fur',fuzz:.7,rough:.85,clump:.004,k:.02}
  // Skins whose name starts with 'eye ' get a finer grid and twice the triangles.
  const vinyl={detail:'gloss',fuzz:0,rough:.24}

  style(coat)
  b(0,.52,-.03,.8,.5,.62,fur)
  b(0,.63,.03,.69,.46,.58,fur)
  b(0,.83,-.02,.5,.36,.42,fur)
  b(0,.56,.31,.5,.52,.3,soft,false,0,0,'oval',{paint:true,feather:.016})
  // A proud chest ruff spills out of the open puffer vest.
  for(const [x,y,u,v,w] of [[-.09,.9,-.13,.7,.13],[.1,.91,.12,.68,.13],[0,.88,.02,.61,.15],[-.03,.95,-.06,.77,.12]])
    tuft(b,[x,y,.17],[u,v,.345],w,.1,x<0?pale:soft,{clump:.006,k:.018})
  style({...vinyl,detail:'leather',rough:.38,clump:undefined,flow:undefined,skin:'vest',k:.012})
  for(const [y,w,h,d] of [[.945,.6,.15,.48],[.845,.72,.15,.58],[.74,.78,.15,.64],[.64,.8,.13,.66]])
    b(0,y,-.045,w,h,d,puff,false,0,0,'soft')
  for(const i of sides) b(.27*i,.93,-.02,.2,.13,.34,puff,false,-.5*i,0,'soft')
  b(0,.8,.32,.36,.66,.5,cuff,false,0,0,'oval',{cut:true})
  for(const i of sides) {
    // Three stripes on the back fold into one arrow, headset colours in order.
    for(const [y,c] of [[.86,rose],[.76,gold],[.66,lilac]])
      b(.15*i,y+.02,-.34,.36,.05,.4,c,false,-.42*i,0,'box',{paint:true})
    limb(b,[[.13*i,.985,.17,.045,.05],[.195*i,.86,.235,.04,.04],[.21*i,.72,.27,.04,.04],[.19*i,.6,.27,.045,.05]],
      gold,{skin:'zip',k:.01,detail:'metal',rough:.34})
  }
  limb(b,[[-.24,.985,-.08,.09,.1],[-.17,1.0,-.2,.1,.1],[0,1.01,-.25,.11,.1],[.17,1.0,-.2,.1,.1],[.24,.985,-.08,.09,.1]],
    cuff,{skin:'collar',k:.03,detail:'knit',fuzz:.5,rough:.9})

  for(const i of sides) {
    foot(i,.298,.51)
    style(coat)
    limb(b,[[.25*i,.5,-.01,.36,.44],[.3*i,.38,.01,.29,.34],[.325*i,.28,.01,.22,.25]],fur)
    // Raver fluffies. A pinched knee, then a bell of long strands.
    style({clump:.008,k:.016,flow:undefined})
    limb(b,[[.325*i,.31,.01,.24,.27],[.333*i,.24,.015,.33,.37],[.34*i,.17,.02,.38,.43]],lilac)
    for(let k=0;k<17;k++) {
      const a=k*2*Math.PI/17+.2, c=Math.sin(a), s=Math.cos(a), low=[.02,.06,.035][k%3]
      tuft(b,[.333*i+.13*c,.25-.05*(k%2),.012+.15*s],[.34*i+.245*c,low,.02+.27*s],.085,.1,k%2?lilac:'#a68af0')
    }
    style({detail:'none',fuzz:.55,rough:.9,clump:0,k:.006,skin:'band'})
    for(const [y,q] of [[.392,.31],[.34,.325],[.292,.33]]) b(.317*i,y,.01,q,.062,q+.03,rose,false,.05*i,0,'soft')
    style({...short,skin:'paw',k:.02})
    b(.345*i,.062,.19,.27,.125,.32,fur)
    for(const k of [-1,0,1]) b(.352*i+k*.083,.058,.335-.03*Math.abs(k),.105,.112,.145,soft,false,0,k*.2,'oval',{k:.007})

    arm(i,.378,.82)
    style({...coat,clump:.006})
    limb(b,[[.33*i,.85,-.02,.2,.24],[.42*i,.77,-.02,.23,.26],[.51*i,.67,.02,.19,.22],[.555*i,.58,.09,.2,.22]],fur)
    tuft(b,[.47*i,.72,-.08],[.6*i,.55,-.17],.13,.12,fur)
    style({...short,skin:'eye fist',k:.018,clump:0})
    b(.565*i,.51,.17,.25,.19,.25,fur)
    for(const k of [-1,0,1]) b(.565*i+.08*k,.45,.27-.02*Math.abs(k),.094,.12,.14,soft,false,0,k*.15,'oval',{k:.006})
    b(.45*i,.57,.2,.1,.13,.12,fur,false,.4*i)
    // The woofers: enamel drum, brass ring, rubber roll, a real cone.
    const x=.564*i, y=.7
    style({...vinyl,skin:'eye woofer',k:.012,clump:undefined,flow:undefined})
    disc(x,y,.13,.35,.12,plum)
    disc(x,y,.225,.43,.17,rose)
    hoop(b,x,y,.31,.197,.197,.042,gold,{detail:'metal',rough:.25,k:.004})
    hoop(b,x,y,.312,.142,.142,.05,'#4a3b66',{detail:'leather',rough:.6,k:.006})
    disc(x,y,.29,.3,.05,'#4a3b66')
    b(x,y,.262,.19,.25,.25,'#2a2146',false,0,half,'cone',{cut:true,k:.004,rough:.6})
    b(x,y,.255,.125,.125,.1,aqua,false,0,0,'oval',{skin:null})
    for(let k=0;k<4;k++) {
      const a=k*Math.PI/2+.785
      b(x+.2*Math.cos(a),y+.2*Math.sin(a),.331,.022,.021,.016,ivory,false,0,0,'oval',{skin:null,detail:'metal'})
    }
  }

  bone('tail',0,.54,-.227)
  style({...coat,clump:.008,k:.02,flow:undefined})
  plume(b,[[0,.54,-.227,.105],[-.149,.41,-.463,.09],[-.513,.405,-.571,.1],
    [-.798,.562,-.538,.115],[-.859,.832,-.478,.11],[-.802,1.051,-.427,.075],
    [-.69,1.165,-.398,.001]],t=>t<2.36?fur:t<2.68?rose:t<3.36?fur:t<3.75?aqua:fur)
  bone('tailTrim',0,.54,-.227)
  style({k:.01})
  for(const [u,v,t,w,c] of [[-1.06,1.1,-.46,.15,rose],[-.93,1.27,-.42,.17,lilac],[-.76,1.2,-.36,.14,aqua]])
    limb(b,[[-.845,.87,-.45,.13,.15],[(u-.845)/2-.02,(v+.87)/2,(t-.45)/2,w,.13],[u,v,t,.02,.03]],c)

  bone('head',0,.946,0)
  const skull=[0,1.3,-.02,.85,.67,.74]
  // Combed up and over. Fur that points straight into a face has no direction.
  style({...coat,clump:.007,flow:[0,1,-.5]})
  b(...skull,fur)
  for(const i of sides) b(.19*i,1.145,.04,.48,.41,.54,fur)
  b(0,1.06,.08,.54,.3,.5,fur)
  b(0,1.0,-.02,.42,.2,.38,deep)
  style({...short,clump:.0015,flow:[0,-1,.2]})
  b(0,1.125,.29,.3,.21,.2,soft)
  for(const i of sides) b(.078*i,1.085,.375,.175,.125,.125,soft)
  b(0,.948,.31,.2,.1,.17,soft)
  // A blush either side, so that the grin shows on so much midnight fur.
  for(const i of sides) b(.275*i,1.1,.27,.16,.1,.2,'#d978c8',false,0,0,'oval',{paint:true,feather:.03})
  const mouth={cut:true,k:.005,clump:0,detail:'gloss',fuzz:0,rough:.4}
  b(.012,.99,.385,.25,.12,.19,'#4a2348',false,.05,0,'oval',mouth)
  limb(b,[[-.205,1.125,.29,.014,.16],[-.14,1.045,.34,.02,.16],[-.06,1.022,.38,.02,.14],[0,1.03,.4,.02,.12],[.06,1.022,.38,.02,.14],[.145,1.045,.34,.022,.16],[.22,1.14,.28,.014,.16]],
    '#4a2348',{paint:true,clump:0,detail:'gloss',fuzz:0,rough:.4})
  style({clump:undefined,detail:'gloss',fuzz:0,rough:.3,flow:undefined})
  b(.012,.95,.35,.16,.06,.11,rose,false,0,0,'oval',{skin:'tongue'})
  b(-.066,1.006,.405,.06,.036,.032,ivory,false,-half,0,'cone',{skin:null})
  b(0,1.146,.428,.092,.062,.062,'#e0508e',false,0,0,'oval',{skin:'nose',rough:.15})
  const line=[skull[0],skull[1],skull[2]+.012,...skull.slice(3)]
  for(const i of sides) {
    style({...coat,clump:.006,k:.02,flow:undefined})
    // Cheek ruff, three lengths, tucked under the earcups.
    for(const [a,u,w,d,c] of [[[.33,1.09,.12],[.63,.99,.1],.17,.17,fur],[[.29,1.02,.17],[.5,.87,.17],.15,.14,fur],[[.22,.99,.22],[.31,.84,.24],.11,.1,soft]])
      tuft(b,[a[0]*i,a[1],a[2]],[u[0]*i,u[1],u[2]],w,d,c)
    style(null)
    const at=[i*.19,1.232,.3,.27,.3]
    eyeball(b,gaze,...at,i*.34,'#f08a26','#ffd467',i*.34)
    style({...short,clump:0,k:.007,flow:undefined})
    lidLine(b,...at,i*.34,deep,{thick:.12})
    lidLine(b,...at,i*.34,fur,{thick:.07,lower:true,from:.15,to:.85})
    // Chevron brows, one a little higher because he is about to be impressed.
    const up=i>0?.02:0
    const seat=(x,y)=>[i*x,y+up,front(line,x,y+up)]
    style({skin:'brow',k:.006,detail:'gloss',fuzz:0,rough:.3})
    span(...seat(.075,1.5),...seat(.165,1.545),.05,aqua,true)
    span(...seat(.165,1.545),...seat(.325,1.465),.05,aqua,true)
  }
  // The crest is an equaliser caught mid-song: five bars, no two level.
  for(const [n,top] of [3,5,4,6,4].entries()) {
    const k=n-2
    for(let j=0;j<top;j++) b(.104*k+.014*k*j,1.6+.078*j-.014*k*k,.05-.024*j,.092,.094-.004*j,.2-.014*j,
      j<2?aqua:j<4?lilac:rose,false,half-.13*k,0,'box',{skin:'crest',k:.003,detail:'none',fuzz:.6,rough:.85,clump:0})
  }
  style({...vinyl,k:.01,clump:undefined,flow:undefined})
  limb(b,[[-.47,1.35,-.07,.05,.09],[-.43,1.53,-.12,.05,.1],[-.25,1.665,-.15,.06,.11],[0,1.7,-.16,.065,.12],
    [.25,1.665,-.15,.06,.11],[.43,1.53,-.12,.05,.1],[.47,1.35,-.07,.05,.09]],gold,{skin:'band',detail:'metal',rough:.3})
  for(const i of sides) {
    b(.43*i,1.24,-.02,.12,.33,.33,plum,false,0,0,'tube',{skin:'eye cup',detail:'leather',rough:.55})
    b(.495*i,1.24,-.02,.09,.35,.35,rose,false,0,0,'tube',{skin:'eye cup',k:.012})
    b(.55*i,1.24,-.02,.07,.23,.23,plum,false,0,0,'tube',{skin:'eye cup'})
    hoop(b,.545*i,1.24,-.02,.135,.135,.032,gold,{side:true,skin:'eye cup',detail:'metal',rough:.25,k:.006})
    b(.59*i,1.24,-.02,.03,.088,.088,aqua,false,0,0,'oval',{skin:null})
  }
  // Coat check, number 001. Nobody has ever come back for it.
  b(-.5,1.45,-.13,.11,.19,.014,ivory,false,.3,0,'box',{skin:null,detail:'none',rough:.8})
  for(const [k,w] of [[-1,.012],[0,.012],[1,.008]]) b(-.503+.026*k,1.485+.008*k,-.121,w,.04,.006,rose,false,.3,0,'box',{skin:null,detail:'none'})

  for(const i of sides) {
    bone(i<0?'earL':'earR',i*.3,1.5,-.04,{parent:'head'})
    style({...coat,clump:.006,k:.03,flow:undefined})
    // His own left ear is cocked, as if somebody just said "soundcheck".
    const run=i<0?[[.27,1.44,-.04,.3,.17],[.35,1.6,-.05,.27,.13],[.43,1.75,-.06,.17,.09],[.5,1.89,-.08,.025,.03]]:
      [[.27,1.44,-.04,.31,.17],[.36,1.57,-.05,.28,.13],[.43,1.67,-.05,.23,.09]]
    limb(b,run.map(([x,...p])=>[x*i,...p]),fur)
    if(i<0)b(-.385,1.65,.025,.4,.135,.1,rose,false,-1.24,0,'oval',{cut:true,k:.008,clump:0})
    else {
      b(.335,1.52,.04,.2,.17,.1,rose,false,.98,0,'oval',{cut:true,k:.008,clump:0})
      // The top half has folded over itself, toward the music.
      limb(b,[[.42,1.69,-.03,.24,.08],[.5,1.67,.03,.2,.07],[.575,1.57,.08,.11,.055],[.61,1.46,.1,.02,.03]],fur,{yaw:-.5,k:.015})
    }
    tuft(b,[.22*i,1.49,.02],[.34*i,1.66,.05],.08,.07,pale)
  }
  bone('lids',0,.946,0,{parent:'head'})
  style({...short,clump:0})
  for(const i of sides) shut(b,i*.19,1.232,.3,.27,.3,i*.34,fur,'#2b2148','lid'+i)
}
