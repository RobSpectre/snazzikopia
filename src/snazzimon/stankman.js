// Doctor Stankman, a bat-eared emergency physician in a stiff turnout coat
// that fits like a bell. Air tank and slung helmet behind, stethoscope and
// head mirror in front, and a rubber chicken where the radio should be.
import {gaze, half, ivory, plume, red, sides} from './kit.js'
import {craft, curve} from './craft.js'

const canvas={detail:'none',fuzz:.45,rough:.88}, pelt={detail:'fur',fuzz:1,rough:.9}, hide={detail:'leather',fuzz:0,rough:.42}
const velvet={detail:'none',fuzz:.8,rough:.88,clump:0}, metal={skin:null,detail:'metal',rough:.24,fuzz:0}, vinyl={detail:'none',fuzz:0,rough:.4}

export function doc(rig,coat,tape,skin) {
  const {b,bone,arm,foot,style,loft,rope,strand,bar,hoop,touch,front,back,lid}=craft(rig)
  const fur='#b4647f', shade='#743e51', lilac='#dc899f', pale='#f0b7bd', plum='#5f3049'
  const tan='#c07f4d', lining='#7d4456', boot='#4b3d5c', strap='#40334f', steel='#d3dfeb', brass='#ffb548'
  const glow={paint:true,detail:'none',fuzz:0,rough:.3}

  // Which way the cloth faces at a point, so badges and dials lie flat on it.
  // Discs and boxes seated with [rz,ry] are thin along that direction.
  const seat=(x,y,skin='body',e=.03)=>{
    const [,,z]=front(x,y,0,skin), u=(z-front(x+e,y,0,skin)[2])/e, v=(z-front(x,y+e,0,skin)[2])/e
    return {at:[x,y,z],n:[u,v,1].map(q=>q/Math.hypot(u,v,1)),turn:[Math.atan2(v,Math.hypot(u,1)),Math.atan2(u,1)-half]}
  }
  const pin=({at,n,turn},out,thick,h,d,color,shape,opts)=>
    b(at[0]+n[0]*out,at[1]+n[1]*out,at[2]+n[2]*out,thick,h,d,color,false,...turn,shape,opts)

  // Stiff canvas keeps its own shape: square shoulders, then a wide bell.
  style({...canvas,k:.045})
  loft([[0,1.12,-.01,.4,.3],[0,1.05,-.005,.55,.37],[0,.93,.005,.585,.41],[0,.8,.01,.62,.45],[0,.66,.01,.72,.54],[0,.53,.01,.82,.63]],tan,{},'soft',.26)
  b(0,.38,0,1.4,.3,1.4,tan,false,0,0,'box',{cut:true,k:.006})
  b(0,.52,.01,.72,.3,.53,lining,false,0,0,'soft',{cut:true,k:.01})
  // Reflective tape: a wide hem, a chest band and four uprights. Only the
  // bands get a white core, so the grid survives on the distant model.
  for(const i of sides) b(.205*i,.86,0,.06,.7,2,tape,false,0,0,'box',glow)
  for(const [y,h] of [[.605,.086],[.9,.08]]) {
    b(0,y,0,2,h,2,tape,false,0,0,'box',glow)
    b(0,y,0,2,.36*h,2,ivory,false,0,0,'box',glow)
  }
  const round=(a,y,lift=0)=>touch([1.6*Math.sin(a),y,1.6*Math.cos(a)],[-Math.sin(a),0,-Math.cos(a)],'body',lift)
  rope(Array.from({length:33},(_,k)=>[...round(k*Math.PI/16,.548,.004),.023]),'#a56638',{skin:'hem',k:.014},.7)
  // Storm flap with spring clasps, fastened slightly off true. The
  // stethoscope hangs where the third one popped open.
  for(let k=0;k<=8;k++) {
    const y=.585+.058*k
    b(.035-.003*k,y,front(.03,y,.004,'body')[2],.12,.085,.05,'#cf9058',false,0,0,'soft',{skin:'flap',k:.02})
  }
  for(const [y,tilt] of [[.685,.05],[.8,-.04]]) {
    const z=front(.02,y,.0,'flap')[2]
    b(.025,y,z,.13,.03,.024,strap,false,tilt,0,'box',{skin:null,...hide})
    b(-.02,y,z+.012,.034,.05,.02,steel,false,tilt,0,'box',metal)
    b(.066,y,z+.012,.03,.036,.02,brass,false,tilt,0,'box',metal)
  }
  // Bellows pocket for prescriptions, all of them half eaten.
  const pouch=front(-.235,.72,0,'body')[2]
  b(-.235,.715,pouch,.17,.14,.07,'#cf9058',false,0,-.25,'soft',{skin:'pouch',k:.01})
  b(-.235,.775,pouch+.012,.185,.05,.075,'#a56638',false,0,-.25,'soft',{skin:'pouch',k:.004})
  style({skin:null})
  b(-.255,.825,pouch+.012,.1,.09,.012,'#fff9ec',false,.12,-.25,'box')
  b(-.21,.84,pouch+.022,.018,.12,.018,'#51c9d6',false,-.1,0,'box')
  b(-.262,.845,pouch+.022,.055,.018,.01,'#7a6a90',false,.12,-.25,'box')
  // The radio. It squeaks.
  style({...hide})
  const hip=front(.2,.765,0,'body')[2]
  b(.205,.755,hip+.012,.115,.13,.085,strap,false,.05,.2,'soft',{skin:'holster'})
  style({...vinyl,k:.018})
  const bird=[[.205,.8,hip+.02,.05],[.2,.87,hip+.028,.046],[.19,.925,hip+.045,.032],[.196,.975,hip+.062,.028],[.21,1.015,hip+.07,.041]]
  rope(bird,'#ffd640',{skin:'chicken'},.4)
  bar([.21,1.01,hip+.1],[.205,.99,hip+.165],.036,.036,'#ff8a3c','lock',{skin:'chicken',k:.006})
  for(const [x,y] of [[.185,1.045],[.212,1.058],[.238,1.043]]) b(x,y,hip+.068,.036,.05,.024,red,false,0,0,'oval',{skin:'chicken',k:.006})
  b(.207,.97,hip+.108,.02,.04,.018,red,false,0,0,'oval',{skin:null})
  for(const k of sides) b(.21+.022*k,1.02,hip+.104,.016,.018,.012,'#2a1c33',false,0,0,'oval',{skin:null,detail:'gloss'})
  // Collar turned up against the cold, open at the throat.
  style({...canvas,k:.02})
  for(let k=0;k<=20;k++) {
    const t=Math.abs(k/10-1)**3, a=.5+k*(2*Math.PI-1)/20, s=Math.sin(a), c=Math.cos(a), h=.135+.03*t, r=1+.12*t
    b(.215*s*r,1.125+.012*t,.185*c*r-.005,.1,h,.046,'#cf9058',false,0,a,'soft',{skin:'collar'})
    b(.19*s*r,1.133+.012*t,.16*c*r-.005,.09,h-.024,.046,lining,false,0,a,'soft',{skin:'collar',k:.006})
  }
  // Stethoscope: over the collar, down the coat, away round the tank.
  const tube=i=>[[.13*i,1.19,-.18],[.225*i,1.215,-.02],[.21*i,1.165,.165],[.14*i,1.075,.24],[.07*i,1.015,.262],[.005,.975,.268]]
  style({...vinyl,rough:.35})
  for(const i of sides) rope(tube(i).map(([x,y,z],k)=>[...(k>2?front(x,y,.012):[x,y,z]),.021]),'#e2404f',{skin:'tube',k:.008},.7)
  const drum=seat(-.105,.845), [dx,dy,dz]=drum.at
  rope([[...front(.005,.975,.014),.021],[...front(-.02,.925,.018),.021],[...front(-.07,.915,.026),.02],[dx,dy+.055,dz+.022,.02]],'#e2404f',{skin:'tube',k:.008},.6)
  pin(drum,.02,.05,.145,.145,steel,'tube',metal)
  pin(drum,.03,.044,.108,.108,'#7f94b4','tube',metal)
  pin(drum,.034,.042,.09,.09,'#f4f8ff','tube',{...metal,detail:'none',rough:.35})
  // Air tank in its harness, with a gauge that only ever reads "phew".
  style({...vinyl,rough:.3,k:.02})
  b(0,.88,-.335,.4,.23,.225,'#ffc53d',false,half,0,'tube',{skin:'tank'})
  b(0,1.075,-.335,.22,.16,.215,'#ffc53d',false,0,0,'oval',{skin:'tank'})
  b(0,.69,-.335,.225,.14,.22,'#ffc53d',false,0,0,'oval',{skin:'tank'})
  b(0,.93,-.335,.075,.26,.27,red,false,half,0,'tube',{skin:'tank',paint:true})
  style({...hide,k:.01})
  for(const y of [.775,1.01]) b(0,y,-.32,.036,.265,.285,strap,false,half,0,'tube',{skin:'harness'+y})
  b(0,1.165,-.335,.05,.06,.06,steel,false,half,0,'tube',metal)
  b(0,1.2,-.335,.075,.045,.045,brass,false,0,0,'tube',metal)
  b(0,.93,-.455,.03,.1,.1,ivory,false,0,half,'tube',{skin:null,...vinyl})
  b(.012,.94,-.472,.012,.05,.008,red,false,-.6,0,'box',{skin:null})
  // Leather-red helmet slung low behind his right hip.
  const hat=(x,y,z)=>[-.385+1.25*(x*.9+y*-.44),.69+1.25*(y*.9+x*.44),-.3+1.25*z]
  style({...vinyl,rough:.28,k:.02})
  b(...hat(0,0,.0),.42,.055,.43,red,false,.46,0,'oval',{skin:'helmet'})
  b(...hat(0,-.012,.1),.3,.05,.36,red,false,.46,0,'oval',{skin:'helmet'})
  b(...hat(0,.06,0),.3,.27,.32,red,false,.46,0,'oval',{skin:'helmet'})
  for(const z of [-.075,0,.075]) b(...hat(0,.125,z),.04,.17,.2,'#c62840',false,.46,0,'oval',{skin:'helmet',k:.012})
  b(...hat(0,.012,0),.31,.035,.33,strap,false,.46,0,'oval',{skin:'helmet',paint:true})
  b(...hat(0,.075,-.135),.15,.165,.05,brass,false,.46,0,'box',{skin:null,...metal})
  b(...hat(0,.075,-.158),.085,.03,.014,red,false,.46,0,'box',{skin:null})
  b(...hat(0,.075,-.158),.03,.085,.014,red,false,.46,0,'box',{skin:null})

  for(const i of sides) {
    foot(i,.159,.585)
    style({...canvas,k:.03})
    loft([[.15*i,.6,0,.25,.27],[.162*i,.48,.0,.24,.27],[.17*i,.38,0,.27,.29],[.17*i,.335,0,.25,.27]],tan)
    // Fire boots: heavy toe, pull loops and a bright steel cap.
    const turn=.2*i, s=Math.sin(turn), c=Math.cos(turn), at=(u,y,v)=>[.175*i+u*c+v*s,y,v*c-u*s]
    const block=(u,y,v,w,h,d,color,shape,opts)=>b(...at(u,y,v),w,h,d,color,false,0,turn,shape,opts)
    style({...hide,k:.035})
    loft([[.17*i,.335,0,.265,.285],[.172*i,.25,-.005,.22,.24],[.175*i,.14,0,.235,.26]],boot,{skin:'boot'})
    block(0,.105,-.02,.225,.19,.225,boot,'soft',{skin:'boot'})
    block(0,.12,.09,.24,.2,.24,boot,'soft',{skin:'boot'})
    block(.006*i,.105,.19,.275,.2,.25,boot,'soft',{skin:'boot'})
    block(.006*i,.13,.2,.25,.2,.21,boot,'oval',{skin:'boot'})
    block(.008*i,.11,.36,.5,.5,.2,'#ffcf52','box',{skin:'boot',paint:true})
    block(0,-.03,.1,.7,.09,1,boot,'box',{skin:'boot',cut:true,k:.003})
    block(0,.034,-.02,.235,.07,.235,strap,'soft',{skin:'sole',k:.02})
    block(.006*i,.032,.165,.29,.064,.29,strap,'soft',{skin:'sole',k:.02})
    block(0,.02,.07,.24,.05,.02,boot,'box',{skin:'sole',cut:true,k:.006})
    b(.17*i,.335,0,.055,.3,.32,tape,false,half,0,'tube',{skin:'cuff',k:.01,...vinyl,rough:.3})
    b(.17*i,.335,0,.018,.4,.4,ivory,false,half,0,'tube',{skin:'cuff',paint:true})
    // One pull loop on the outside of each, for being in a hurry.
    rope([[.285*i,.29,.055],[.318*i,.35,.055],[.33*i,.415,.03],[.33*i,.425,-.015],[.318*i,.37,-.05],[.285*i,.29,-.055]].map(p=>[...p,.019]),red,{skin:'loop',k:.006},.7)

    arm(i,.323,1.067)
    style({...canvas,k:.035})
    loft([[.255*i,1.05,-.005,.21,.24],[.345*i,.985,0,.215,.24],[.41*i,.88,.012,.2,.22],[.445*i,.79,.03,.225,.24],[.462*i,.7,.045,.255,.265]],tan)
    b(.47*i,.64,.05,.4,.1,.4,tan,false,.12*i,0,'box',{cut:true,k:.006})
    b(.39*i,.885,.135,.25,.02,.12,tan,false,.5*i,0,'oval',{cut:true,k:.03})
    b(.425*i,.835,.14,.19,.018,.12,tan,false,.25*i,0,'oval',{cut:true,k:.028})
    b(.458*i,.735,.04,.4,.062,.4,tape,false,.16*i,0,'box',glow)
    b(.458*i,.735,.04,.4,.02,.4,ivory,false,.16*i,0,'box',glow)
    if(i>0) {
      const badge=seat(.395,.955)
      pin(badge,.004,.024,.165,.165,red,'tube',{skin:null,detail:'knit',fuzz:.5})
      pin(badge,.012,.018,.108,.038,ivory,'box',{skin:null,detail:'knit',fuzz:.5})
      pin(badge,.012,.018,.038,.108,ivory,'box',{skin:null,detail:'knit',fuzz:.5})
    }
    hoop([.464*i,.692,.046],.103,.108,.021,'#a56638',{skin:'cuff',...canvas},{n:16})
    // Big soft paws with bat thumbs.
    style({...pelt,clump:.004,k:.02})
    b(.466*i,.65,.05,.14,.14,.15,shade,false,0,0,'oval',{skin:'paw'})
    b(.473*i,.59,.062,.2,.16,.155,fur,false,.1*i,0,'oval',{skin:'paw'})
    for(const k of [-1,0,1]) rope([[(.476+.052*k)*i,.56,.075,.038],[(.482+.066*k)*i,.485,.1,.039],[(.484+.07*k)*i,.43,.135,.035]],fur,{skin:'paw',k:.005})
    rope([[.405*i,.59,.1,.04],[.375*i,.55,.15,.041],[.378*i,.515,.182,.034]],fur,{skin:'paw',k:.016})
    for(const k of [-1,0,1]) bar([(.484+.07*k)*i,.422,.15],[(.484+.072*k)*i,.378,.183],.034,.036,ivory,'lock',{skin:null,...vinyl})
  }

  style()
  bone('tail',.074,.58,-.139)
  style({...pelt})
  plume(b,[[.074,.58,-.139,.055],[.227,.379,-.299,.047],[.523,.331,-.38,.041],
    [.71,.44,-.369,.038],[.748,.655,-.305,.037],[.696,.79,-.272,.001]],
    t=>t<3.45?fur:t<3.8?tape:shade)
  bone('tailTrim',.074,.58,-.139)
  style({...pelt,clump:.004,k:.012})
  // A flame of fur: one long lick up the middle, shorter ones peeling away.
  strand([[.735,.68,-.297,.05],[.75,.77,-.297,.08],[.732,.87,-.287,.074],[.705,.97,-.272,.046],[.745,1.07,-.262,.01]],shade,{skin:'tuft'})
  for(const [u,v,t,r,color] of [[.6,.955,-.245,.043,plum],[.865,.925,-.315,.041,plum],[.775,.9,-.425,.04,shade],[.69,.93,-.15,.038,plum]])
    strand([[.742,.7,-.296,.05],[.742+.5*(u-.742),.79,-.296+.5*(t+.296),r+.014],[.742+.86*(u-.742),.79+.5*(v-.79),-.296+.88*(t+.296),r],[u,v,t,.008]],color,{skin:'tuft',k:.008,clump:.002})

  bone('head',0,1.154,0)
  // Broad terrier skull, short muzzle, plenty of cheek.
  style({...pelt,clump:.006,flow:[0,.6,-1],k:.05})
  b(0,1.49,-.035,.63,.5,.5,fur)
  b(0,1.39,.0,.55,.38,.46,fur)
  b(0,1.23,-.02,.27,.26,.25,shade,false,0,0,'oval',{k:.03})
  for(const i of sides) {
    b(.19*i,1.375,.1,.27,.23,.27,fur,false,0,0,'oval',{flow:[i,-.25,-.4]})
    // Whisker tufts sweep back from the jaw in three lengths.
    for(const [y,u,v,t,r,color] of [[1.455,.43,1.52,-.08,.054,fur],[1.385,.475,1.37,-.05,.06,lilac],[1.315,.405,1.205,-.01,.054,shade]])
      strand([[.2*i,y,.05,r],[.29*i,y-.022,.03,.95*r],[(.5*u+.5*.31)*i,.5*(y+v)-.03,.5*t,.62*r],[u*i,v,t,.008]],color,{k:.018,clump:.003,flow:[i,.1,-.3]})
    // Dark spectacles of fur make the amber eyes shine.
    b(.158*i,1.5,.24,.25,.3,.3,shade,false,.28*i,0,'oval',{paint:true,feather:.008})
  }
  b(0,1.61,.2,.1,.36,.3,pale,false,0,0,'oval',{paint:true,...velvet})
  style({...velvet,k:.03})
  b(0,1.36,.2,.27,.17,.2,pale)
  for(const i of sides) b(.072*i,1.332,.252,.165,.135,.16,pale,false,-.12*i)
  b(0,1.255,.17,.21,.11,.18,pale)
  // Delighted, mid-diagnosis.
  for(const [x,y,r] of curve([[-.15,1.312,.008],[-.095,1.275,.022],[0,1.258,.037],[.095,1.277,.024],[.155,1.322,.008]],16)) {
    const [u,v,t]=front(x,y,0,'body')
    b(u,v,t+.004,2*r,2*r,2.8*r,'#4b1734',false,0,0,'oval',{cut:true,k:.006})
  }
  style({detail:'gloss',fuzz:0,rough:.3})
  b(.01,1.238,front(0,1.25,-.045,'body')[2],.1,.045,.07,'#ff6f86',false,.06,0,'oval',{skin:'tongue'})
  for(const [x,h,lean] of [[-.034,.07,.06],[.03,.058,-.05]])
    b(x,1.312-h/2,front(x,1.32,-.032,'body')[2],h+.03,.046,.034,ivory,false,-half+lean,0,'lock',{skin:'fang'+x,rough:.2,k:.004})
  // A broad heart-shaped nose, permanently on the scent.
  const snout=front(0,1.405,-.012,'body')[2]
  for(const i of sides) b(.03*i,1.418,snout,.085,.068,.08,plum,false,.25*i,0,'oval',{skin:'nose',rough:.16,k:.012})
  b(0,1.392,snout,.06,.055,.07,plum,false,0,0,'oval',{skin:'nose',rough:.16,k:.012})
  style(null)
  let sight
  const brows=[]
  for(const i of sides) {
    const [x,y,z]=front(.152*i,1.498,.016,'body')
    sight=z+.004
    gaze(b,x,y,z,.19,.222,'#ee8626','#fff08a',i*.28,i*.06)
    rope([[.068*i,1.545,.005],[.1*i,1.592,.014],[.155*i,1.613,.018],[.212*i,1.598,.018],[.25*i,1.578,.013],[.276*i,1.588,.005]]
      .map(([u,v,r])=>[...front(u,v,.01,'body'),r]),'#40263b',{skin:'lash',k:.006,detail:'fur',fuzz:.6})
    const lift=i<0?0:.017
    brows.push([[.07,1.628,.013],[.115,1.65,.022],[.175,1.65,.023],[.228,1.626,.015],[.256,1.604,.008]].map(([u,v,r])=>[...front(u*i,v+lift,.014,'body'),r]))
  }
  // Mad-professor forelock: one big swoosh, its echo, and a cowlick behind.
  // The rest runs over the crown and down to the nape like a mane.
  style({...pelt,clump:.004,k:.014})
  const curl=(points,color,skin='hair')=>strand(points,color,{skin})
  curl([[-.1,1.66,.03,.06],[-.05,1.77,.075,.068],[.05,1.835,.08,.06],[.14,1.84,.06,.042],[.19,1.79,.045,.008]],shade)
  curl([[-.02,1.69,.0,.06],[.04,1.8,.0,.06],[.13,1.9,-.02,.046],[.225,1.915,-.03,.006]],shade)
  curl([[-.11,1.66,.0,.05],[-.12,1.77,.02,.05],[-.075,1.865,.02,.036],[-.005,1.915,.01,.006]],lilac)
  curl([[-.1,1.65,-.08,.05],[-.16,1.75,-.1,.042],[-.17,1.835,-.12,.006]],shade)
  for(const [x,u,v,t,r,color] of [[0,.05,1.26,-.31,.066,shade],[-.07,-.16,1.33,-.3,.056,plum],[.07,.19,1.36,-.29,.054,shade],[-.12,-.235,1.46,-.27,.046,shade],[.12,.255,1.5,-.25,.044,plum]])
    curl([[.6*x,1.7,-.12,.9*r],...[[x,1.6,.35],[.55*x+.45*u,1.5,.65],[.2*x+.8*u,.35*1.5+.65*v,.9]].map(([a,y,g])=>[...back(a,y,-.008,'body'),r*(1.15-.25*g)]),[u,v,t-.02,.006]],color,'mane')
  style({...hide,skin:'strap',k:.012})
  rope(Array.from({length:25},(_,k)=>{const a=k*Math.PI/12, y=1.664+.038*Math.cos(a); return [...touch([Math.sin(a),y,Math.cos(a)-.03],[-Math.sin(a),0,-Math.cos(a)],'body',.002),.016]}),strap,{},.8)
  // The mirror is flipped up on his brow, slightly off centre.
  const lamp={at:[-.095,1.748,.165],n:[-.1,.28,.95],turn:[.28,-.1-half]}
  b(-.09,1.69,.135,.045,.05,.06,'#8ea3c0',false,half,0,'tube',metal)
  pin(lamp,0,.03,.185,.185,'#8ea3c0','tube',metal)
  pin(lamp,.009,.026,.156,.156,'#f3f8ff','tube',{...metal,rough:.12})
  pin(lamp,.013,.025,.04,.04,strap,'tube',{skin:null})

  // Great satellite-dish ears. One tip has never stood up in its life.
  for(const i of sides) {
    bone(i<0?'earL':'earR',.2*i,1.62,-.04,{parent:'head'})
    style({...pelt,clump:.003,k:.03})
    const spine=curve(i<0?[[.2,1.6,-.045],[.285,1.73,-.06],[.375,1.87,-.075],[.45,1.98,-.09],[.485,2.035,-.095]]
      :[[.2,1.6,-.045],[.285,1.73,-.06],[.375,1.86,-.065],[.465,1.945,-.03],[.56,1.93,.035]],16)
    const wide=t=>.05+.27*Math.sin(Math.PI*Math.min(1,.2+.8*t))**.8*(1-.35*t)
    const each=(from,to,fn)=>{
      for(let k=from;k<=to;k++) {
        const p=spine[Math.max(0,k-1)], q=spine[Math.min(16,k+1)]
        fn(spine[k],k/16,Math.atan2(q[1]-p[1],(q[0]-p[0])*i))
      }
    }
    each(0,16,([x,y,z],t,a)=>b(x*i,y,z,.1,wide(t),.1-.055*t,t>.8?shade:fur,false,a,0,'oval',{skin:'ear'}))
    each(2,i<0?13:11,([x,y,z],t,a)=>b(x*i,y,z+.058-.022*t,.17,.7*wide(t),.095-.055*t,lilac,false,a,0,'oval',{skin:'ear',cut:true,k:.012,...velvet}))
    // Two ribs fan through the membrane, with fluff to keep out the draught.
    for(const side of sides) rope([2,6,10,13].map((k,n)=>{
      const [x,y,z]=spine[k], w=wide(k/16)*.2*side*(1-.16*n)
      return [x*i-.8*w*i,y+.6*w,z+.012-.003*n,.0125-.002*n]
    }),pale,{skin:'ear',k:.012},.6)
    for(const [x,y,u,v,r] of [[.215,1.66,.31,1.84,.03],[.25,1.65,.365,1.78,.028],[.2,1.69,.25,1.85,.024]])
      strand([[x*i,y,-.035,r],[(.7*x+.3*u)*i,.6*y+.4*v,-.005,.95*r],[(.25*x+.75*u)*i,.25*y+.75*v,.0,.6*r],[u*i,v,-.02,.008]],pale,{skin:'fluff',k:.01})
  }

  bone('lids',0,1.154,0,{parent:'head'})
  style({...pelt,fuzz:.8})
  for(const i of sides) lid(.152*i,1.498,sight,.19,.222,.28*i,fur,'#40263b')
  bone('brow',0,1.154,0,{parent:'head'})
  style({...pelt,clump:.004,k:.014})
  for(const i of sides) {
    strand(brows[i<0?0:1],'#4b2a42',{skin:'brow'+i})
  }
}
