// Birds, skaters and other residents of the city, each sculpted as one piece.
// Metres, facing +Z like everything in props.js. The game moves the ones in
// cityPropRigs() itself (SnazStreetLife, SnazRink). Those in placedProps()
// lie where src/world puts them.
import {prop,cold,metal,satin,felt,paper} from './props.js'

const up=Math.PI/2, turn=2*Math.PI, sides=[-1,1], crisp={skin:null}, gloss={skin:null,detail:'gloss',rough:.16}
const white='#f7f5ff', coal='#25202f', snow='#f4f2ff', steel='#c4d0e4'
const down={k:.03,fuzz:.6,rough:.85}, plush={k:.03,fuzz:.85,rough:.9}

// ---- Coney Island

// A herring gull who has seen how this ends. Origin between the feet, or in
// the middle of the body for the one in the air.
function gull({b,span},pose) {
  const fly=pose==='fly', peck=pose==='peck'
  const back='#9fb0cc', tip='#3f3a58', bill='#ffb548', foot='#ff8a4a'
  const y=fly?0:.205
  b(0,y,-.02,.2,.175,.3,white,false,0,0,'oval',down)
  b(0,y+(peck?-.02:.012),.075,.172,.17,.17,white,false,0,0,'oval',down)
  span([0,y+.02,-.1],[0,y+.002,-.29],.05,.13,white,'soft',down)
  const head=fly?[0,y+.035,.225]:peck?[0,.105,.255]:[0,y+.175,.1]
  span([0,y+(peck?.01:.04),peck?.1:.07],head,.105,.105,white,'tube',{...down,k:.045})
  b(...head,.128,.122,.142,white,false,0,0,'oval',{...down,k:.02})
  const [,hy,hz]=head, dip=peck?-.07:-.012, far=peck?.055:.09
  // A strong bill with a hook and the red spot every gull has.
  span([0,hy-.012,hz+.05],[0,hy-.012+dip,hz+.05+far],.046,.036,bill,'soft',{skin:'bill',k:.008,rough:.45})
  b(0,hy-.024+dip,hz+.052+far,.028,.036,.022,bill,false,0,0,'oval',{skin:'bill',k:.01,rough:.45})
  for(const i of sides) {
    b(i*.012,hy-.026+dip*.75,hz+.05+far*.75,.03,.022,.03,'#e2453f',false,0,0,'oval',{skin:'bill',paint:true,feather:.003})
    // Half shut. It has been watching you since the ticket booth.
    b(i*.05,hy+.022,hz+.034,.026,.042,.046,'#fff0a8',false,0,i*.35,'oval',gloss)
    b(i*.0585,hy+.02,hz+.043,.013,.026,.024,coal,false,0,i*.35,'oval',gloss)
    b(i*.052,hy+(i>0&&!peck&&!fly?.05:.041),hz+.035,.034,.026,.06,'#dfe2f2',false,i*(i>0?.25:-.2),i*.35,'oval',{skin:'lid',k:.004})
    if(!fly&&i>0&&!peck)span([i*.03,hy+.056,hz+.03],[i*.066,hy+.06,hz+.026],.014,.018,tip,'lock',crisp)
  }
  if(fly) {
    // A shallow M, flat enough to beat when the game scales it.
    for(const i of sides) {
      const row=[[.06,.03,.03],[.24,.075,.06],[.36,.055,.015],[.475,.02,-.075]]
      for(let n=0;n<3;n++) {
        const [a,c]=[row[n],row[n+1]]
        span([i*a[0],a[1],a[2]],[i*c[0],c[1],c[2]],.026,[.17,.145,.1][n],n<2?back:tip,n<2?'soft':'lock',{skin:'wing'+i,k:.03,fuzz:.4,rough:.8})
      }
      for(let n=0;n<4;n++)span([i*(.14+n*.07),.052,-.01-n*.004],[i*(.17+n*.08),.034,-.125+n*.004],.014,.06,n>2?tip:white,'lock',{skin:'wing'+i,k:.012,fuzz:.4})
      span([i*.028,-.05,-.12],[i*.032,-.045,-.25],.024,.034,foot,'soft',crisp)
    }
    for(const a of [-.3,0,.3])span([0,.012,-.22],[.16*Math.sin(a),.004,-.36],.018,.07,white,'lock',{...down,k:.012})
    return
  }
  for(const i of sides) {
    // Folded wings meet over the tail, black tips crossed.
    b(i*.078,y+.03,-.05,.06,.125,.25,back,false,i*.2,i*.12,'oval',{...down,skin:'wing',k:.02})
    span([i*.07,y+.03,-.11],[i*.012,y+.022,-.33],.075,.034,back,'lock',{...down,skin:'wing',k:.018})
    span([i*.036,y+.034,-.2],[-i*.02,y+.045,-.375],.034,.03,tip,'lock',{...down,skin:null})
    const step=i*(peck?.03:.012)
    span([i*.048,.13,0],[i*.05,.018,step],.021,.021,foot,'tube',crisp)
    for(const a of [-.5,0,.5])span([i*.05,.01,step-.01],[i*.05+.07*Math.sin(a),.007,step+.07*Math.cos(a)],.013,.022,foot,'cone',{skin:'foot'+i,k:.012})
    b(i*.05,.007,step+.03,.06,.01,.05,foot,false,0,0,'oval',{skin:'foot'+i,k:.012})
  }
}

// The one from the subway steps, on its way somewhere else.
function pigeonFly({b,span}) {
  const grey='#8fa3bd', pale='#a9b9cf', dark='#5a6685', plume={k:.03,fuzz:.6,rough:.85}
  b(0,0,-.01,.145,.13,.23,grey,false,0,0,'oval',plume)
  span([0,.012,.06],[0,.04,.135],.085,.085,'#4fae9b','tube',{...plume,k:.03})
  b(0,.048,.15,.086,.08,.092,'#7187a8',false,0,0,'oval',{...plume,k:.014})
  span([0,.04,.185],[0,.03,.23],.024,.024,'#d9a08c','cone',crisp)
  for(const i of sides) {
    b(i*.038,.058,.166,.013,.03,.03,'#ff8a3c',false,0,0,'oval',gloss)
    b(i*.0425,.058,.168,.008,.016,.016,coal,false,0,0,'oval',gloss)
    const row=[[.04,.02,.02],[.16,.055,.045],[.31,.015,-.05]]
    for(let n=0;n<2;n++)span([i*row[n][0],row[n][1],row[n][2]],[i*row[n+1][0],row[n+1][1],row[n+1][2]],.022,n?.1:.13,n?dark:pale,n?'lock':'soft',{skin:'wing'+i,k:.02,fuzz:.4})
    for(let n=0;n<3;n++)span([i*(.09+n*.055),.036,-.005],[i*(.11+n*.065),.022,-.1+n*.008],.012,.05,n?dark:pale,'lock',{skin:'wing'+i,k:.012,fuzz:.4})
  }
  for(const a of [-.38,0,.38])span([0,.004,-.09],[.11*Math.sin(a),-.004,-.215],.016,.055,a?grey:dark,'lock',{...plume,k:.012})
}

// Lunch, unattended. One bite is already missing and nobody will say whose.
function sandwich({b,span,rope}) {
  const crust='#c97f35', toast='#e8a550', crumb='#ffdf9e'
  const bite=skin=>{for(const [x,z] of [[.27,.16],[.17,.19],[.3,.04]])b(x,.1,z,.17,.6,.17,crumb,false,0,0,'oval',{skin,cut:true,k:.006})}
  b(0,.034,0,.54,.062,.29,crust,false,0,0,'soft',{skin:'low',k:.01,rough:.85})
  rope(Array.from({length:23},(_,i)=>{
    const a=i*turn/22, c=Math.cos(a), s=Math.sin(a), f=1/Math.max(Math.abs(c),Math.abs(s))
    return [.278*c*f*(1+.03*Math.sin(5*a)),.084+.016*Math.sin(a*9),.152*s*f*(1+.05*Math.cos(7*a))]
  }),.021,['#5fae4e','#74c25c'],{skin:'green',k:.012,rough:.5})
  for(const [x,z,r] of [[-.17,.045,.1],[.02,.055,.105],[-.06,-.05,.1],[.16,-.05,.1]])b(x,.104,z,.034,2*r,2*r,'#e2453f',false,up,0,'tube',{skin:'red',k:.006,rough:.3})
  // One corner of cheese hangs over the side towards the boardwalk.
  span([-.1,.133,.03],[-.12,.112,.185],.018,.16,'#ffd04a','cone',{skin:'cheese',k:.01,rough:.4})
  b(0,.13,0,.46,.018,.25,'#ffd04a',false,0,0,'soft',{skin:'cheese',k:.01,rough:.4})
  b(0,.172,0,.54,.068,.29,toast,false,0,.035,'soft',{skin:'top',k:.01,rough:.85})
  b(0,.206,0,.46,.03,.21,'#f3c078',false,0,.035,'oval',{skin:'top',paint:true,feather:.03})
  for(const skin of ['low','green','red','cheese','top'])bite(skin)
}

// ---- Tribeca

// Tenant of the trash cans. The origin is the foot of the can, so he looks
// out over the rim as he is and is gone 45 cm lower.
function raccoon({b,span,rope}) {
  const fur='#8d86a6', pale='#efe6f2', mask='#3a3350', y=1.12
  b(0,.8,-.02,.36,.44,.3,fur,false,0,0,'oval',plush)
  b(0,.86,.09,.24,.3,.16,pale,false,0,0,'oval',{...plush,paint:true,feather:.02})
  b(0,y,.02,.38,.31,.31,fur,false,0,0,'oval',plush)
  for(const i of sides) {
    b(i*.15,y-.06,.05,.13,.12,.15,pale,false,i*-.35,0,'oval',plush)
    b(i*.1,y+.005,.135,.19,.125,.12,mask,false,-i*.42,0,'oval',{...plush,paint:true,feather:.012})
    b(i*.085,y+.085,.13,.13,.035,.09,pale,false,i*.3,0,'oval',{...plush,paint:true,feather:.012})
    b(i*.082,y+.018,.158,.064,.082,.04,'#fff8ea',false,0,i*.3,'oval',gloss)
    b(i*.078,y+.014,.175,.04,.056,.024,coal,false,0,i*.3,'oval',gloss)
    b(i*.078-.01,y+.032,.186,.015,.017,.008,'#fff6de',true,0,0,'oval',crisp)
    b(i*.15,y+.135,-.02,.12,.13,.06,fur,false,i*-.35,0,'oval',plush)
    b(i*.15,y+.135,.008,.07,.08,.03,pale,false,i*-.35,0,'oval',{...plush,paint:true,feather:.01})
    // Both hands on whatever the game puts there (SnazStreetLife.cpp).
    span([i*.15,.9,.03],[i*.105,.915,.24],.085,.085,fur,'soft',plush)
    b(i*.098,.922,.262,.07,.055,.06,mask,false,0,0,'oval',{skin:'hand',k:.012,fuzz:.4})
  }
  b(0,y-.055,.17,.14,.1,.13,pale,false,0,0,'oval',{...plush,k:.02})
  b(0,y-.022,.238,.052,.038,.032,coal,false,0,0,'oval',gloss)
  // The lid makes a perfectly good hat.
  const hat={skin:'lid',k:.012,rough:.45}
  span([0,y+.158,-.045],[0,y+.182,-.06],.47,.47,'#4a917a','tube',hat)
  span([0,y+.18,-.058],[0,y+.215,-.08],.3,.3,'#4a917a','tube',{...hat,k:.03})
  rope(Array.from({length:7},(_,i)=>[-.06+.02*i,y+.225+.045*Math.sin(i*Math.PI/6),-.085-.03*Math.sin(i*Math.PI/6)]),.012,'#2f6b57',crisp)
  for(const [x,z,w] of [[-.13,-.1,.2],[.13,-.14,.22],[.02,-.2,.24]])b(x,y+.2-.0*z,z,w,.075,.16,snow,false,0,0,'oval',{...cold,skin:'cap',k:.04})
}

// ---- Central Park

const blade=({b,span},[x,y,z],yaw=0,color='#fff6ea',tiltUp=0)=>{
  // Boot, heel and runner, pointing along yaw from +Z.
  const s=Math.sin(yaw), c=Math.cos(yaw), t=Math.sin(tiltUp), at=(f,h)=>[x+s*f,y+h+t*f,z+c*f]
  span(at(-.05,.1),at(.1,.085),.085,.092,color,'soft',{skin:'boot'+x.toFixed(2),k:.02,rough:.5})
  span(at(-.03,.09),at(-.035,.19),.095,.095,color,'tube',{skin:'boot'+x.toFixed(2),k:.02,rough:.5})
  span(at(-.105,.02),at(.15,.02),.028,.02,steel,'soft',{skin:null,...metal})
  for(const f of [-.05,.07])span(at(f,.02),at(f,.06),.022,.018,steel,'tube',{skin:null,...metal})
}

// The hen. She paid for the hour and she is staying for the hour.
function hen(rig) {
  const {b,span,rope}=rig, red='#c9643a', light='#e58f52', cream='#ffe3bd', orange='#ffa63d', green='#2f9c6a'
  b(0,.52,-.03,.56,.54,.56,red,false,0,0,'oval',plush)
  b(0,.47,.1,.44,.46,.4,cream,false,0,0,'oval',{...plush,k:.05})
  span([0,.66,.03],[0,.92,.05],.27,.27,red,'tube',{...plush,k:.07})
  b(0,.98,.06,.31,.3,.3,red,false,0,0,'oval',plush)
  for(const i of sides) {
    // Flour-dusted flanks of overlapping feathers.
    for(let n=0;n<3;n++)span([i*(.2-.02*n),.62-.11*n,.1-.05*n],[i*(.27-.03*n),.44-.09*n,-.14-.03*n],.1,.12,n%2?light:red,'lock',{...plush,k:.018})
    // Wings straight out, every finger spread.
    span([i*.2,.68,.02],[i*.47,.8,.06],.15,.13,red,'soft',{...plush,skin:'wing'+i,k:.03})
    for(let n=0;n<4;n++)span([i*.4,.79-.02*n,.06],[i*(.64-.025*n),.93-.095*n,.09-.04*n],.06,.085,n%2?red:light,'lock',{...plush,skin:'wing'+i,k:.012})
    // Eyes that have seen the far side of the rink.
    b(i*.085,1.035,.175,.115,.135,.07,'#fffaf0',false,0,i*.35,'oval',gloss)
    b(i*.078,1.03,.209,.03,.036,.018,coal,false,0,i*.35,'oval',gloss)
    span([i*.035,1.135,.17],[i*.14,1.105,.155],.022,.026,'#7c3420','lock',crisp)
    b(i*.03,.862,.19,.05,.085,.04,'#e2333f',false,i*.15,0,'oval',{skin:'wattle',k:.012,rough:.5})
    // Knock-kneed, toes in.
    span([i*.12,.3,.02],[i*.075,.19,.04],.05,.05,orange,'tube',crisp)
    span([i*.075,.2,.04],[i*.15,.11,.0],.046,.046,orange,'tube',crisp)
    blade(rig,[i*.15,0,.0],-i*.5)
  }
  // Mid-shriek.
  span([0,.985,.19],[0,.995,.32],.07,.105,orange,'cone',{skin:'beak',k:.006,rough:.4})
  span([0,.93,.18],[0,.885,.285],.05,.09,'#ee8a2a','cone',{skin:'jaw',k:.006,rough:.4})
  b(0,.94,.2,.07,.055,.06,'#8e2438',false,0,0,'oval',crisp)
  for(const [z,h,w] of [[.11,.1,.09],[.04,.14,.1],[-.04,.11,.09]])b(0,1.13+h*.2,z,.045,h,w,'#e2333f',false,0,0,'oval',{skin:'comb',k:.02,rough:.5})
  for(let n=0;n<5;n++) {
    const a=(n-2)*.33
    span([0,.6,-.22],[.3*Math.sin(a),.94-.05*Math.abs(n-2),-.42-.04*Math.cos(a)],.08,.13,n%2?light:red,'lock',{...plush,skin:'tail',k:.014})
  }
  const knit={skin:'scarf',detail:'knit',fuzz:.6,rough:.92,k:.02}
  rope(Array.from({length:13},(_,i)=>{const a=i*turn/12; return [.175*Math.sin(a),.8+.02*Math.cos(a),.04+.175*Math.cos(a)]}),.048,green,knit)
  span([.1,.8,-.11],[.24,.76,-.42],.05,.12,green,'soft',knit)
  span([.24,.76,-.4],[.31,.83,-.62],.045,.13,'#5fd0a0','soft',knit)
}

// The moose. Twenty years of this. The skirt is regulation.
function moose(rig) {
  const {b,span,rope}=rig, coat='#8a5644', dark='#5f3a35', soft='#c99a7c', horn='#f0c994', red='#d44456'
  const fur={...plush,k:.04}
  // Leaning into an arabesque, so the chest is ahead of the hips.
  span([0,.7,-.05],[0,1.12,.12],.36,.34,coat,'soft',{...fur,k:.07})
  b(0,.98,.12,.4,.36,.34,coat,false,0,0,'oval',fur)
  b(0,1.02,.23,.24,.3,.14,soft,false,0,0,'oval',{...fur,paint:true,feather:.03})
  span([0,1.1,.12],[0,1.34,.2],.19,.19,coat,'tube',{...fur,k:.06})
  b(0,1.42,.22,.26,.26,.27,coat,false,0,0,'oval',fur)
  span([0,1.4,.25],[0,1.34,.44],.18,.18,soft,'tube',{...fur,k:.06})
  b(0,1.33,.46,.22,.17,.18,soft,false,0,0,'oval',fur)
  b(0,1.283,.548,.12,.02,.04,dark,false,0,0,'oval',{...fur,paint:true,feather:.004})
  for(const i of sides) {
    b(i*.052,1.36,.55,.035,.028,.02,dark,false,0,0,'oval',crisp)
    // Eyes closed. She can hear the applause.
    rope([[i*.075,1.465,.337],[i*.1,1.447,.33],[i*.13,1.452,.305]],.013,coal,crisp)
    span([i*.12,1.45,.32],[i*.168,1.44,.31],.02,.02,coal,'lock',crisp)
    b(i*.105,1.4,.33,.07,.04,.04,'#e88f86',false,0,0,'oval',{...fur,paint:true,feather:.014})
    span([i*.1,1.5,.17],[i*.25,1.47,.13],.05,.085,coat,'lock',fur)
    // Antlers like two open hands.
    const bone={skin:'horn'+i,k:.022,rough:.6,fuzz:.2}
    span([i*.07,1.52,.17],[i*.22,1.6,.13],.062,.062,horn,'tube',bone)
    b(i*.32,1.68,.1,.3,.075,.2,horn,false,i*.62,0,'oval',bone)
    for(const [u,v,w] of [[.2,1.8,.16],[.29,1.88,.13],[.39,1.9,.08],[.48,1.84,.03]])span([i*(u*.6+.12),1.68,.11],[i*u,v,w],.062,.062,horn,'soft',bone)
  }
  // One arm leads, the other is for the judges.
  for(const [i,hand,mid] of [[1,[.3,1.16,.62],[.27,1.05,.38]],[-1,[-.62,1.2,.02],[-.42,1.07,.08]]]) {
    span([i*.16,1.06,.12],mid,.11,.11,coat,'soft',{...fur,skin:'arm'+i})
    span(mid,hand,.09,.09,coat,'soft',{...fur,skin:'arm'+i,k:.03})
    b(...hand,.1,.1,.1,'#ffe3ea',false,0,0,'oval',{skin:'glove'+i,detail:'knit',fuzz:.5,k:.02})
  }
  // The skirt flies out on the turn. Two layers and a white hem.
  span([0,.66,-.06],[0,.73,-.03],.7,.66,red,'tube',{skin:'skirt',k:.05,rough:.7,fuzz:.3})
  span([0,.7,-.045],[0,.86,.02],.4,.38,red,'tube',{skin:'skirt',k:.09,rough:.7,fuzz:.3})
  rope(Array.from({length:17},(_,n)=>{const a=n*turn/16; return [.35*Math.cos(a),.67+.022*Math.sin(4*a),-.055+.33*Math.sin(a)]}),.03,'#fff0f3',{skin:'hem',k:.02,fuzz:.7})
  span([.03,.66,-.03],[.04,.38,.03],.17,.16,coat,'soft',{...fur,skin:'legR'})
  span([.04,.4,.03],[.04,.15,0],.12,.12,coat,'tube',{...fur,skin:'legR'})
  blade(rig,[.04,0,0],0)
  span([-.05,.68,-.14],[-.08,.82,-.5],.16,.15,coat,'soft',{...fur,skin:'legL'})
  span([-.08,.8,-.46],[-.08,.98,-.78],.115,.11,coat,'tube',{...fur,skin:'legL'})
  // The free skate, sole to the sky behind her.
  span([-.08,.96,-.75],[-.08,1.06,-.9],.105,.1,'#fff6ea','soft',{skin:'free',k:.02,rough:.5})
  span([-.08,1.03,-.85],[-.08,.96,-.97],.09,.085,'#fff6ea','soft',{skin:'free',k:.02,rough:.5})
  span([-.08,1.12,-.86],[-.08,1.0,-1.05],.024,.02,steel,'soft',{skin:null,...metal})
  span([0,.72,-.19],[0,.76,-.29],.09,.08,dark,'lock',fur)
  rig.bow(.16,1.6,.21,.16,red,'#a52a40',{tails:false})
}

// The mole. He cannot see the rink, only that it is not dirt.
function mole(rig) {
  const {b,span,rope}=rig, fur='#5b5277', pink='#ff9d9d', knit={detail:'knit',fuzz:.6,rough:.92}
  const mustard='#ecab4c', stripe='#2c7f86'
  b(0,.42,-.06,.42,.5,.4,mustard,false,0,0,'oval',{...knit,skin:'jumper',k:.04})
  for(const y of [.33,.45,.57])b(0,y,-.06,.5,.045,.5,stripe,false,0,0,'oval',{...knit,skin:'jumper',paint:true,feather:.006})
  span([0,.6,-.02],[0,.76,.05],.3,.3,fur,'soft',{...plush,k:.06})
  b(0,.77,.06,.34,.3,.32,fur,false,0,0,'oval',plush)
  span([0,.75,.14],[0,.72,.29],.17,.17,'#7d7399','soft',{...plush,k:.05})
  b(0,.735,.325,.085,.07,.06,pink,false,0,0,'oval',gloss)
  for(const i of sides) {
    // Prescription goggles.
    span([i*.078,.825,.17],[i*.086,.828,.222],.13,.13,'#ffcf5a','tube',{skin:'rim',k:.008,rough:.35})
    span([i*.084,.827,.2],[i*.088,.829,.234],.1,.1,'#8fe6dd','tube',gloss)
    b(i*.07,.848,.235,.03,.022,.012,'#fffdf2',true,.5,0,'oval',crisp)
    b(i*.055,.655,.262,.024,.034,.016,'#fff8ea',false,0,0,'box',crisp)
    for(const h of [0,.03])span([i*.06,.72+h*.4,.28],[i*.18,.7+h*1.8,.27],.007,.007,coal,'tube',crisp)
    span([i*.19,.55,-.02],[i*.165,.62,.29],.13,.13,mustard,'soft',{...knit,skin:'arm'+i,k:.03})
    b(i*.16,.655,.36,.12,.1,.11,pink,false,0,0,'oval',{skin:'paw'+i,k:.014,rough:.6})
    for(const n of [-1,0,1])span([i*.16+n*.035,.675,.375],[i*.16+n*.042,.64,.445],.032,.032,pink,'lock',{skin:'paw'+i,k:.012,rough:.6})
    span([i*.1,.26,-.06],[i*.115,.14,-.03],.13,.13,'#42609b','soft',{skin:'leg'+i,k:.03,detail:'denim'})
    blade(rig,[i*.115,0,-.03],i*.12,'#c73359')
  }
  rope(Array.from({length:11},(_,i)=>{const a=i*Math.PI/10; return [.165*Math.cos(a),.83,.1-.19*Math.sin(a)]}),.02,'#3a3350',{skin:'strap',k:.01,rough:.6})
  // A hat somebody made him. Somebody had one and a half balls of wool.
  b(0,.915,-.0,.3,.17,.29,'#c73359',false,.1,0,'oval',{...knit,skin:'hat',k:.03})
  b(.02,1.01,-.02,.1,.1,.1,'#ffe3ea',false,0,0,'oval',{skin:'bobble',...felt})
}
// He pushes it, it holds him up. Neither of them would call it dancing.
function chair({b,span,post}) {
  const red='#c94a4f', wood={skin:'chair',k:.008,rough:.55}
  for(const i of sides) {
    span([i*.17,.012,.42],[i*.15,.38,.44],.034,.034,red,'tube',wood)
    span([i*.17,.012,.8],[i*.15,.36,.78],.034,.034,red,'tube',wood)
    span([i*.15,.36,.44],[i*.165,.63,.405],.036,.036,red,'tube',wood)
    span([i*.165,.17,.43],[i*.165,.17,.79],.022,.022,red,'tube',wood)
  }
  b(0,.38,.61,.4,.045,.4,'#e8b06a',false,0,0,'soft',{skin:'seat',k:.01,rough:.6})
  for(const y of [.53])b(0,y,.42,.31,.045,.022,red,false,0,0,'soft',wood)
  b(0,.63,.402,.38,.07,.034,red,false,0,0,'soft',wood)
  // His cocoa rides along.
  post(.05,.403,.64,.09,.042,'#fff1c9',{skin:'mug',k:.006,...paper})
  b(.05,.492,.64,.07,.014,.07,'#7a4a38',false,0,0,'oval',crisp)
  b(.05,.5,.64,.034,.022,.034,snow,false,0,0,'oval',crisp)
}

// The ice machine. He passed the test on the ninth attempt and has a cap.
function machine({b,span,post,rope}) {
  const teal='#2f9c95', deep='#1d6c72', cream='#fff1d6', tyre='#2b2740', gold='#ffc251'
  const shell={skin:'hull',k:.03,rough:.35}
  b(0,.42,.02,.94,.42,1.36,teal,false,0,0,'soft',shell)
  b(0,.27,.02,1,.09,1.42,cream,false,0,0,'soft',{skin:'belt',k:.02,rough:.4})
  // The snow tank, high at the front, with tonight's harvest showing.
  b(0,.78,.36,.84,.44,.66,cream,false,0,0,'soft',{skin:'tank',k:.03,rough:.35})
  b(0,.64,.36,.88,.07,.7,teal,false,0,0,'soft',{skin:'tank',paint:true,feather:.004})
  for(const [x,z,w] of [[-.18,.3,.42],[.16,.42,.44],[.02,.2,.4]])b(x,1.0,z,w,.17,.34,snow,false,0,0,'oval',{...cold,skin:'heap',k:.07})
  for(const i of sides) {
    for(const z of [-.42,.44]) {
      span([i*.4,.19,z],[i*.53,.19,z],.38,.38,tyre,'tube',{skin:'tyre',k:.012,rough:.9})
      span([i*.51,.19,z],[i*.545,.19,z],.2,.2,gold,'tube',{skin:null,rough:.4})
    }
    b(i*.27,.5,.705,.16,.16,.06,'#fff3c4',true,0,0,'oval',crisp)
    span([i*.27,.5,.67],[i*.27,.5,.71],.2,.2,gold,'tube',{skin:'lamp',k:.006,rough:.3})
    // A painted snowflake on each flank.
    for(let n=0;n<3;n++)span([i*.424,.8+.1*Math.sin(n*Math.PI/3),.36+.1*Math.cos(n*Math.PI/3)],[i*.424,.8-.1*Math.sin(n*Math.PI/3),.36-.1*Math.cos(n*Math.PI/3)],.026,.026,teal,'tube',crisp)
  }
  // A towel drags behind and leaves new ice.
  b(0,.09,-.72,1.02,.14,.12,deep,false,0,0,'soft',{skin:'mop',k:.02})
  b(0,.03,-.8,.98,.045,.18,'#dff4ff',false,0,0,'soft',{skin:'towel',k:.02,rough:.3})
  span([.36,.62,-.6],[.36,.98,-.6],.028,.028,steel,'tube',{skin:null,...metal})
  b(.36,1.02,-.6,.1,.1,.1,'#ffa03c',true,0,0,'oval',crisp)
  // The seat and the wheel.
  b(0,.66,-.42,.5,.1,.42,'#c73359',false,0,0,'soft',{skin:'seat',k:.02,detail:'leather',rough:.45})
  b(0,.82,-.61,.48,.36,.09,'#c73359',false,0,0,'soft',{skin:'seat',k:.02,detail:'leather',rough:.45})
  span([0,.72,-.02],[0,.93,-.13],.036,.036,tyre,'tube',crisp)
  rope(Array.from({length:13},(_,i)=>{const a=i*turn/12; return [.13*Math.cos(a),.95+.1*Math.sin(a),-.14+.075*Math.sin(a)]}),.016,tyre,{skin:'wheel',k:.006,rough:.5})
  // The driver. Eyes on the ice.
  const fur='#8d86a6', pale='#efe6f2', mask='#3a3350', y=1.27, z=-.38
  b(0,.92,z,.32,.42,.28,'#2c4f8c',false,0,0,'oval',{skin:'coat',k:.03,fuzz:.35})
  for(const h of [.86,.98])b(0,h,z+.142,.035,.035,.02,gold,false,0,0,'oval',crisp)
  b(0,y,z+.02,.34,.28,.28,fur,false,0,0,'oval',plush)
  b(0,y-.045,z+.155,.13,.095,.12,pale,false,0,0,'oval',{...plush,k:.02})
  b(0,y-.018,z+.217,.048,.036,.03,coal,false,0,0,'oval',gloss)
  for(const i of sides) {
    b(i*.13,y-.055,z+.05,.12,.11,.14,pale,false,i*-.35,0,'oval',plush)
    b(i*.092,y+.005,z+.125,.13,.088,.09,mask,false,-i*.42,0,'oval',{...plush,paint:true,feather:.01})
    b(i*.072,y+.012,z+.148,.05,.052,.034,'#fff8ea',false,0,i*.3,'oval',gloss)
    b(i*.07,y+.008,z+.163,.03,.036,.02,coal,false,0,i*.3,'oval',gloss)
    // Very seriously.
    span([i*.03,y+.038,z+.155],[i*.12,y+.062,z+.13],.022,.03,mask,'lock',crisp)
    b(i*.14,y+.1,z-.01,.1,.12,.055,fur,false,-i*.4,0,'oval',plush)
    span([i*.14,1,z+.04],[i*.12,.97,-.17],.09,.09,'#2c4f8c','soft',{skin:'sleeve'+i,k:.02,fuzz:.35})
    b(i*.12,.975,-.145,.07,.07,.07,mask,false,0,0,'oval',{skin:'paw'+i,k:.012})
  }
  const cap={skin:'cap',k:.016,rough:.6}
  b(0,y+.135,z+.005,.29,.1,.27,'#2c4f8c',false,0,0,'oval',cap)
  b(0,y+.18,z-.01,.33,.075,.31,'#2c4f8c',false,0,0,'oval',cap)
  b(0,y+.11,z+.15,.23,.022,.13,coal,false,0,0,'oval',{skin:'peak',rough:.25})
  b(0,y+.15,z+.145,.06,.05,.025,gold,false,0,0,'oval',crisp)
  // The tail hangs over the seat, rings and all.
  for(let n=0;n<5;n++)span([.05+n*.055,.93-.03*n*n*.5,-.66-.035*n],[.115+n*.055,.915-.03*(n+1)**2*.5,-.69-.035*n],.15-.012*n,.15-.012*n,n%2?mask:fur,'soft',{...plush,skin:'tail',k:.012})
}

// ---- Winter streets

// What the plough left behind. The road is on the +Z side, where the salt is.
function bank({b},half,lumps) {
  const ice={...cold,k:.09}
  for(const [x,z,w,h,d] of lumps)b(x,h*.34,z,w,h*1.32,d,snow,false,0,0,'oval',ice)
  for(const [x,z,w,h,d] of lumps.slice(0,3))b(x+.1*w,h*.98,z+.05,w*.4,h*.16,d*.4,'#ffffff',false,0,0,'oval',{...ice,paint:true,feather:.05})
  b(0,.03,.2,2*half+.4,.16,.2,'#afbed8',false,0,0,'box',{...ice,paint:true,feather:.05})
  b(0,-.5,0,2*half+2,1,3,snow,false,0,0,'box',{...ice,cut:true,k:.005})
}

// Two cats made of snow, by somebody who has clearly met two cats.
function snowCats({b,span}) {
  const ice={...cold,k:.035}, twig='#6b4636'
  for(const [x,z,lean,skin] of [[-.24,0,.12,'a'],[.25,.05,-.1,'b']]) {
    const s=skin==='a'?1:.92, own={...ice,skin}, at=(u,v,w)=>[x+u*s,v*s,z+w*s]
    b(x,.12*s,z-.04,.36*s,.27*s,.44*s,snow,false,0,0,'oval',own)
    b(...at(.02,.25,.12),.26*s,.23*s,.23*s,snow,false,lean,0,'oval',own)
    // One tail each, wrapped the way they do when they are waiting for you.
    for(let i=0;i<5;i++) {
      const a=2.6-i*.5, c=skin==='a'?-1:1
      span(at(c*.2*Math.sin(a),.05,-.02-.24*Math.cos(a)),at(c*.2*Math.sin(a-.5),.05,-.02-.24*Math.cos(a-.5)),.085*s,.085*s,'#e3ecfa','tube',own)
    }
    for(const i of sides) {
      span(at(.02+i*.075,.315,.11),at(.02+i*.105,.415,.1),.05*s,.085*s,snow,'cone',{...own,k:.012})
      b(...at(.02+i*.052,.268,.222),.034*s,.04*s,.02,coal,false,0,0,'oval',gloss)
      for(const h of [0,.024])span(at(.02+i*.05,.215+h*.5,.225),at(.02+i*.19,.2+h*1.8,.2),.009,.009,twig,'tube',crisp)
    }
    b(...at(.02,.234,.236),.032*s,.024*s,.02,'#ff9db4',false,0,0,'oval',crisp)
  }
  // The shorter one has been given a ribbon and has not forgiven it.
  for(let i=0;i<9;i++) {
    const a=i*turn/8-.4
    if(i<8)span([.26+.105*Math.sin(a),.155,.135+.1*Math.cos(a)],[.26+.105*Math.sin(a+turn/8),.155,.135+.1*Math.cos(a+turn/8)],.034,.034,'#d44456','tube',{skin:'ribbon',k:.01,...satin})
  }
  for(const i of sides)b(.265+i*.045,.15,.245,.075,.05,.035,'#d44456',false,i*.4,0,'oval',{skin:'ribbon',k:.008,...satin})
  b(0,-.5,0,2,1,2,snow,false,0,0,'box',{...ice,skin:'a',cut:true,k:.005})
  b(0,-.5,0,2,1,2,snow,false,0,0,'box',{...ice,skin:'b',cut:true,k:.005})
}

export const placedProps=()=>[
  prop('snow-cats',1800,snowCats),
  prop('sandwich',900,sandwich),
  prop('bank',500,r=>bank(r,1.2,[[-.72,0,1,.33,.44],[-.05,-.02,1.02,.36,.45],[.66,.01,1.06,.3,.42],[.3,.09,.6,.24,.3],[-.42,.1,.6,.2,.3],[1.08,-.02,.4,.2,.34],[-1.12,.03,.36,.18,.3]])),
  prop('bank-end',500,r=>bank(r,.55,[[-.16,0,.8,.3,.45],[.24,.02,.64,.21,.4],[.02,.08,.5,.2,.3]])),
]

export const cityPropRigs=()=>[
  prop('gull-stand',1400,r=>gull(r,'stand')),
  prop('gull-peck',1300,r=>gull(r,'peck')),
  prop('gull-fly',1400,r=>gull(r,'fly')),
  prop('pigeon-fly',1300,pigeonFly),
  prop('raccoon-can',2400,raccoon),
  prop('skater-hen',2800,hen),
  prop('skater-moose',2800,moose),
  prop('skater-mole',2600,mole),
  prop('rink-chair',900,chair),
  prop('ice-machine',3000,machine),
]
