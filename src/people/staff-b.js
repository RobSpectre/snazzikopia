// Staff, second half: the ride operator, the balcony attendant, the
// gatekeeper, the starter and the marshal.
import {hire} from './staffroom.js'
import {cloth,denim,enamel,fine,fur,limbs,metal,mix,nylon,shade,sides,tint,wool} from './tailor.js'

const gold='#ffb548', cream='#fff1c9', ink='#2a2138'

// The operator has worked the Cyclone so long that the wind stayed.
export function operator() {
  const kit=hire('staff-operator','The operator')
  const {b,bone,wear,lathe,tube,ring,strand,front,button}=kit
  const coat='#9c6a45', throat='#f7e0bd', scarf='#2fb3a6', red='#e8405a', blue='#35609a'
  const pelt={...fur,clump:.004,k:.03}
  bone('body')
  wear({...cloth,skin:'shirt',fuzz:.5},()=>{
    lathe([[.7,.4,.33],[.84,.41,.34],[.95,.38,.3],[1.03,.3,.25]],t=>Math.floor(t*6)%2?cream:red,.018)
  })
  wear({...denim,skin:'overalls',k:.014},()=>{
    lathe([[.46,.4,.34],[.54,.45,.385],[.66,.45,.39,.006],[.76,.42,.36,.002]],blue)
    b(0,.85,.155,.27,.2,.085,blue,false,0,0,'soft')
    for(const s of sides)tube([[.1*s,.92,.18,.024],[.135*s,1.02,.1,.024],[.13*s,1.03,-.05,.024],[.07*s,.86,-.17,.024],[.05*s,.74,-.18,.024]],blue,.035)
    b(0,.85,.19,.15,.1,.05,tint(blue,.16),false,0,0,'soft')
  })
  for(const s of sides)button(.1*s,.915,.207,gold,.044)
  // A scarf that has been on its way to New Jersey since 1927.
  wear({...wool,skin:'scarf',k:.018},()=>{
    ring(1.035,.36,.32,.052,scarf,{tilt:-.05,step:.04})
    tube([[.12,1.03,.13,.05],[.25,1.05,.12,.05],[.38,1.12,.09,.056],[.5,1.1,.05,.058],[.62,1.18,.03,.045]],t=>t>.66&&t<.84?cream:scarf,.025)
  })
  wear({...pelt,skin:'tail',flow:[.5,0,-1]},()=>tube([[0,.5,-.14,.085],[.08,.36,-.28,.085],[.22,.24,-.36,.07],[.38,.2,-.36,.045],[.5,.22,-.33,.018]],coat,.03))
  wear({...pelt,skin:'neck'},()=>tube([[0,1.0,0,.12],[0,1.2,0,.13]],coat,.04))

  bone('head',0,1.08)
  wear({...pelt,skin:'face',k:.035,flow:[1,-.1,-.4]},()=>{
    // An otter is mostly muzzle: flat on top, wide at the bottom, ears like buttons.
    b(0,1.37,-.02,.46,.36,.41,coat)
    b(0,1.255,.0,.52,.29,.4,coat)
    b(0,1.17,0,.34,.14,.28,coat)
    for(const s of sides)b(.074*s,1.232,.17,.17,.14,.15,throat,false,0,0,'oval',{k:.02})
    b(0,1.172,.12,.22,.11,.2,throat)
    b(0,1.175,.12,.5,.17,.36,throat,false,0,0,'oval',{paint:true,feather:.025})
    for(const s of sides) {
      b(.232*s,1.375,-.045,.085,.095,.06,coat,false,.3*s,0,'oval',{k:.01})
      b(.24*s,1.375,-.018,.048,.055,.03,'#e0a088',false,.3*s,0,'oval',{paint:true,feather:.008})
    }
  })
  const face=kit.eyes({x:.112,y:1.365,w:.142,h:.168,iris:'#54402a',ray:'#d9a05a',turn:.34,lid:'#a87552',brow:shade(coat,.45),browY:.022,browLift:.02,browR:.013})
  kit.blush(.17,1.275,.085,'#e98a6a')
  wear({...enamel,skin:'nose',k:.012},()=>{b(0,1.297,.248,.105,.066,.06,'#33202a'); b(0,1.272,.255,.045,.045,.04,'#33202a')})
  kit.grin({y:1.178,w:.13,h:.05,rise:.02,lean:.05})
  // Whiskers, all of them pointing at Queens.
  wear({skin:'eye whisk',detail:'none',rough:.6,k:.002},()=>{
    for(const [x,y,u,v] of [[.12,1.255,.35,1.3],[.13,1.228,.37,1.245],[.12,1.2,.34,1.185]])tube([[x,y,.225,.0075],[(x+u)/2,(y+v)/2-.012,.2,.007],[u,v,.13,.0055]],cream,.03)
    for(const [x,y,u,v] of [[-.12,1.262,.0,1.318],[-.13,1.232,-.215,1.275],[-.12,1.205,-.21,1.235]].slice(1))tube([[x,y,.21,.0075],[x-.06,y+.012,.19,.007],[u,v+.03,.15,.0055]],cream,.03)
  })
  // Cap on backwards, so there is one thing the wind cannot have.
  wear({...cloth,skin:'cap',fuzz:.4,k:.014},()=>{
    b(-.015,1.5,-.045,.45,.3,.42,cream,false,.08)
    b(-.015,1.36,-.02,.7,.2,.7,cream,false,.08,0,'box',{cut:true,k:.004})
    b(-.02,1.475,-.25,.3,.035,.24,red,false,.08,0,'soft')
    for(const x of [-.17,0,.17])b(-.02+x,1.5,-.05,.078,.4,.6,red,false,.08-.5*x,0,'soft',{paint:true,feather:.003})
    b(-.03,1.65,-.045,.05,.03,.05,red)
  })
  kit.lids(face)

  limbs(kit,{
    leg:s=>kit.leg(s,{color:blue,thigh:.17,knee:.14,calf:.145,hem:.15,low:.14,fold:false,boots:{color:'#6b4430',sole:ink,shaft:.1,fat:1.16}}),
    arm:s=>{
      const held=s>0
      const at=kit.sleeve(s,{color:t=>Math.floor(t*7)%2?cream:red,hand:coat,r:.06,grip:1.12,elbow:held?[.37,.79,.04]:[.37,.78,.02],wrist:held?[.36,.84,.23]:[.42,.63,.09],reach:held?1:0})
      if(held)wear({...metal,skin:'lever',rough:.25,k:.008},()=>{
        // The brake. It is supposed to be attached to something.
        tube([[at[0],at[1]-.13,at[2]+.02,.018],[at[0]+.01,at[1]+.02,at[2]+.035,.017],[at[0]+.05,at[1]+.2,at[2]+.03,.016]],'#cdd6ea',.05)
        b(at[0]-.002,at[1]-.14,at[2]+.02,.075,.055,.06,gold,false,0,0,'soft')
        b(at[0]+.06,at[1]+.235,at[2]+.03,.095,.095,.095,red,false,0,0,'oval',{skin:'knob',detail:'gloss',rough:.15})
      })
    }
  })
  return kit.actor
}

// The balcony attendant brings his own height.
export function balcony() {
  const kit=hire('staff-balcony','The balcony attendant')
  const {b,bone,wear,lathe,tube,ring,strand,front,button}=kit
  const coat='#dcae72', patch='#6b4a3a', pale='#f7e2bd', velvet='#492871', mint='#4bffe9', wood='#9b5031'
  const pelt={...fur,clump:.003,k:.026}
  bone('body')
  // Property of Terminal 5. This way up, for once.
  wear({...cloth,skin:'crate',rough:.8,k:.004},()=>{
    b(0,.14,0,.5,.27,.4,'#6e372f',false,0,0,'box')
    for(const y of [.05,.14,.23]) {
      b(0,y,0,.54,.072,.44,y===.14?tint(wood,.12):wood,false,0,0,'box')
    }
  })
  wear({...enamel,rough:.7},()=>{
    for(const s of sides)b(.235*s,.14,.225,.045,.26,.02,'#7a3f2a',false,0,0,'box',{skin:null})
    // An arrow, pointing at the good seats.
    b(0,.115,.226,.03,.1,.012,cream,false,0,0,'box',{skin:null})
    for(const s of sides)b(.024*s,.165,.226,.075,.026,.012,cream,false,-.75*s,0,'box',{skin:null})
  })
  wear({...pelt,skin:'fur'},()=>{
    lathe([[.46,.3,.27],[.56,.35,.31],[.7,.33,.29],[.84,.3,.26],[.96,.24,.23],[1.06,.21,.21],[1.18,.2,.2]],coat,.02)
    b(0,.7,.13,.2,.62,.12,pale,false,0,0,'oval',{paint:true,feather:.02})
    tube([[0,.48,-.1,.045],[.05,.36,-.24,.04],[.14,.33,-.3,.032],[.25,.38,-.33,.018]],t=>t>.75?patch:coat,.03)
  })
  wear({...cloth,skin:'jacket',fuzz:.8,rough:.6,k:.012},()=>{
    lathe([[.6,.44,.38],[.7,.42,.36],[.84,.38,.32],[.95,.33,.28],[1.0,.27,.25]],velvet)
    b(0,.74,.2,.15,.8,.26,velvet,false,0,0,'oval',{cut:true,k:.01})
  })
  // Mint piping, bright enough to be found in the dark.
  wear({skin:'piping',detail:'none',rough:.5,k:.005},()=>{
    ring(.6,.445,.385,.013,mint,{from:.28,to:2*Math.PI-.28,step:.045})
    ring(1.0,.29,.27,.018,mint,{from:.4,to:2*Math.PI-.4,step:.04})
  })
  for(const s of sides)for(const y of [.86,.76,.66])button(.095*s,y,front('jacket')(.095*s,y)+.002,gold,.036)

  bone('head',0,1.08)
  wear({...pelt,skin:'face',k:.03},()=>{
    b(0,1.33,-.02,.42,.38,.37,coat)
    b(0,1.24,.03,.4,.23,.32,coat)
    b(0,1.17,0,.22,.12,.22,coat)
    b(0,1.23,.18,.18,.135,.17,pale)
    b(0,1.195,.11,.3,.12,.26,pale,false,0,0,'oval',{paint:true,feather:.02})
    for(const s of sides) {
      b(.108*s,1.33,.15,.21,.235,.2,patch,false,.24*s,0,'oval',{paint:true,feather:.014})
      b(.2*s,1.36,-.05,.075,.1,.08,patch,false,-.2*s,0,'oval',{k:.012})
    }
    strand([.0,1.49,-.02],[.03,1.6,-.05],.09,.08,patch)
    strand([-.03,1.48,-.02],[-.07,1.57,-.04],.07,.07,coat)
  })
  const face=kit.eyes({x:.102,y:1.33,w:.146,h:.172,iris:'#c0761e',ray:'#ffd36a',turn:.34,lid:'#8a6450',lash:'#241c30',brow:coat,browY:.02,browLift:.026,browR:.012,browLong:.9})
  kit.blush(.165,1.24,.08,'#ef9470')
  wear({...enamel,skin:'nose',k:.012},()=>{b(0,1.272,.256,.07,.052,.05,'#33202a'); b(0,1.256,.256,.032,.034,.036,'#33202a')})
  kit.grin({y:1.196,w:.115,h:.04,rise:.02,lean:-.04})
  kit.lids(face)

  limbs(kit,{
    leg:s=>{
      const x=.095*s
      wear({...pelt,skin:'leg'},()=>{
        tube([[.09*s,.54,0,.08],[x,.42,.01,.068],[x,.32,0,.05]],coat,.04)
        b(x,.302,.045,.1,.06,.17,patch)
      })
    },
    arm:s=>{
      const held=s>0
      const at=kit.sleeve(s,{color:velvet,look:{...cloth,fuzz:.8,rough:.6},cuff:mint,cuffR:1.12,hand:coat,r:.05,grip:.95,from:[.14,.95,0],
        elbow:held?[.31,.76,.05]:[.3,.76,.03],wrist:held?[.3,.88,.21]:[.33,.62,.1],reach:held?1:0})
      if(held) {
        // Opera glasses, for a man two metres away.
        const [x,y,z]=[at[0]+.0,at[1]+.0,at[2]+.03]
        wear({...metal,skin:'opera',rough:.25,k:.005},()=>{
          tube([[x,y-.1,z,.013],[x,y+.13,z+.01,.013],[x-.05,y+.165,z+.02,.013]],gold,.04)
          for(const i of sides) {
            b(x-.05+.056*i,y+.185,z+.02,.1,.1,.1,gold,false,0,Math.PI/2,'tube')
            b(x-.05+.056*i,y+.185,z+.075,.03,.122,.122,'#f7e2bd',false,0,Math.PI/2,'tube')
          }
        })
        wear({detail:'gloss',fuzz:0,rough:.08},()=>{for(const i of sides)b(x-.05+.056*i,y+.185,z+.092,.09,.09,.03,'#3a4a8c',false,0,0,'oval',{skin:null})})
      }
    }
  })
  return kit.actor
}

// The gatekeeper sells wristbands and has two obvious places to keep them.
export function gate() {
  const kit=hire('staff-gate','The gatekeeper')
  const {b,bone,wear,lathe,tube,ring,strand,front,button}=kit
  const hide='#a9786a', pad='#f0cdb5', tusk='#fff4d6', capColor='#1f7f9c', coat='#d8334f', tape='#ffe14d'
  const hidden={detail:'none',fuzz:.2,rough:.6,k:.035}
  bone('body')
  wear({...cloth,skin:'coat',fuzz:.5,k:.02},()=>{
    lathe([[.24,.62,.52,.0],[.34,.7,.6,.015],[.52,.76,.66,.03],[.7,.73,.63,.028],[.86,.62,.5,.01],[.98,.48,.38],[1.05,.36,.32]],coat,.02)
    b(0,.3,.33,.05,.3,.3,coat,false,Math.PI/2,0,'cone',{cut:true,k:.01})
    b(.03,.7,.3,.018,.8,.3,shade(coat,.4),false,0,0,'box',{paint:true,feather:.004})
  })
  wear({...cloth,skin:'hem',fuzz:.5},()=>ring(.245,.615,.515,.026,gold,{step:.05}))
  const chest=front('coat')
  for(const s of sides)for(const y of [.86,.72,.58])button(.105*s+.01,y,chest(.105*s+.01,y)+.004,gold,.06)
  wear({...cloth,skin:'collar',k:.012},()=>{ring(1.05,.42,.38,.045,coat,{tilt:-.08,from:.5,to:2*Math.PI-.5,step:.045}); ring(1.085,.43,.39,.018,gold,{tilt:-.08,from:.5,to:2*Math.PI-.5,step:.045})})
  // He measures everything. He has measured you.
  wear({skin:'tape',detail:'none',rough:.45,k:.004},()=>{
    ring(1.0,.52,.44,.022,tape,{tilt:-.06,from:.38,to:2*Math.PI-.38,step:.05})
    for(const s of sides)tube([.97,.86,.72,.6].slice(0,s>0?4:3).map((y,i)=>[(.1+.035*i)*s,y,chest((.1+.035*i)*s,y)+.012,.021]),tape,.03)
  })
  wear({...enamel,rough:.6},()=>{for(const s of sides)for(let i=0;i<(s>0?6:4);i++) {const y=.93-.06*i, x=(.1+.035*(.97-y)/.115)*s; b(x,y,chest(x,y)+.032,i%2?.024:.036,.011,.012,ink,false,0,0,'box',{skin:null})}})

  bone('head',0,1.08)
  wear({...hidden,skin:'face'},()=>{
    b(0,1.36,-.02,.5,.42,.44,hide)
    b(0,1.22,.02,.56,.28,.42,hide)
    b(0,1.13,0,.42,.16,.36,hide)
    b(0,1.33,.17,.2,.16,.14,hide)
    for(const s of sides)b(.088*s,1.212,.19,.205,.165,.2,pad,false,.12*s,0,'oval',{k:.014})
    b(0,1.13,.15,.18,.085,.16,tint(hide,.2),false,0,0,'oval',{k:.02})
  })
  const face=kit.eyes({x:.122,y:1.375,w:.138,h:.156,iris:'#54402a',ray:'#c98a5a',turn:.36,lid:'#8f6257',brow:'#6d4238',browY:.0,browLift:.022,browR:.017})
  kit.blush(.205,1.285,.085,'#e8806a')
  wear({...enamel,skin:'nose',k:.014},()=>{b(0,1.292,.272,.105,.07,.065,'#4a2a35'); b(0,1.268,.275,.05,.05,.05,'#4a2a35')})
  kit.grin({y:1.135,w:.1,h:.032,rise:.008,lean:.0,teeth:null,out:.004,corner:shade(hide,.4)})
  // Prepaid through the end of Christmas. He is wearing the unclaimed ones.
  const bands=['#ff4f8b','#ffd23f','#3fd0c0','#7f6bff','#ff8a3d']
  wear({skin:'tusk',detail:'gloss',fuzz:0,rough:.3,k:.008},()=>{for(const s of sides)tube([[.092*s,1.19,.25,.034],[.1*s,1.08,.285,.03],[.105*s,.98,.295,.022],[.1*s,.925,.29,.008]],tusk,.02)})
  wear({skin:'bands',detail:'none',rough:.4,k:.002},()=>bands.forEach((c,i)=>{
    const s=i%2?1:-1, y=1.105-.042*Math.floor(i/2)-(i%2?.012:0)
    b(.1*s,y,.281+.004*Math.floor(i/2),.03,.092-.005*Math.floor(i/2),.092-.005*Math.floor(i/2),c,false,Math.PI/2,0,'tube')
  }))
  // Whiskers as stiff as a new broom.
  wear({skin:'eye whisk',detail:'none',rough:.6,k:.002},()=>{for(const s of sides)for(const [y,v] of [[1.235,1.262],[1.2,1.195]])tube([[.15*s,y,.262,.0075],[.27*s,(y+v)/2,.24,.006],[.34*s,v-.01,.2,.0055]],tusk,.04)})
  wear({...cloth,skin:'cap',fuzz:.4,k:.012},()=>{
    b(.01,1.565,-.035,.5,.12,.46,capColor,false,-.09)
    b(.0,1.53,-.02,.075,.42,.4,capColor,false,Math.PI/2-.09,0,'tube')
    b(0,1.507,.17,.3,.028,.16,ink,false,-.05,0,'oval')
  })
  wear({...metal,skin:'badge',rough:.28,k:.006},()=>{
    b(0,1.516,-.02,.024,.436,.416,gold,false,Math.PI/2-.09,0,'tube')
    b(.004,1.55,.19,.075,.08,.03,gold,false,-.09)
  })
  kit.lids(face)

  limbs(kit,{
    leg:s=>kit.leg(s,{color:'#3a3348',look:cloth,thigh:.2,knee:.18,calf:.17,hem:.16,low:.12,fold:false,boots:{color:'#5a2f2a',sole:ink,shaft:.08,fat:1.45,long:1.12}}),
    arm:s=>{
      // Both flippers out, at the width of a fairly large handpurse.
      const at=kit.sleeve(s,{color:coat,look:{...cloth,fuzz:.5},cuff:gold,cuffR:1.2,r:.08,elbow:[.43,.77,.08],wrist:[.37,.76,.3]})
      wear({...hidden,skin:'flipper',k:.02},()=>{
        b(at[0]-.005*s,at[1]+.03,at[2]+.03,.075,.17,.18,hide,false,.05*s)
        b(at[0]-.01*s,at[1]+.075,at[2]+.09,.06,.1,.12,hide,false,.05*s)
        b(at[0]-.035*s,at[1]+.03,at[2]+.03,.05,.13,.14,pad,false,0,0,'oval',{paint:true,feather:.015})
      })
    }
  })
  return kit.actor
}

// The starter ran it himself once. He expects to finish by spring.
export function starter() {
  const kit=hire('staff-starter','The starter')
  const {b,bone,wear,lathe,tube,ring,strand,front}=kit
  const skin='#9cbf7a', deep='#6f9455', shell='#7a5a34', scute='#a57c46', rim='#fff1c9', band='#ff5a5f', shoe='#54c6d8'
  const hide={detail:'none',fuzz:.15,rough:.7,k:.03}
  bone('body')
  wear({...hide,skin:'belly'},()=>{
    lathe([[.36,.42,.38,.02],[.5,.52,.46,.03],[.68,.5,.46,.04],[.84,.42,.38,.02],[.94,.32,.3],[1.0,.25,.24]],'#f0dfae',.025)
    for(const y of [.47,.6])b(0,y,.26,.7,.014,.2,'#d9bf85',false,0,0,'box',{paint:true,feather:.004})
  })
  wear({...hide,skin:'shell',rough:.35,k:.02},()=>{
    b(0,.7,-.13,.7,.82,.54,shell)
    b(0,.7,.16,1,1,.32,shell,false,0,0,'box',{cut:true,k:.02})
    // Cream lines round every plate. Each one is a mile, more or less.
    const at=kit.probe('shell')
    for(const [u,v] of [[0,.0],[0,.52],[0,-.52],[.62,.27],[-.62,.27],[.62,-.27],[-.62,-.27],[.52,.78],[-.52,.78],[.5,-.78],[-.5,-.78]]) {
      const p=at([0,.7,-.13],[.75*u,.8*v,-1+.35*Math.abs(u)]).p
      b(...p,.19,.19,.19,rim,false,0,0,'oval',{paint:true,feather:.004})
      b(...p,.15,.15,.15,scute,false,0,0,'oval',{paint:true,feather:.004})
    }
  })
  wear({...hide,skin:'edge',rough:.4,k:.01},()=>tube(Array.from({length:17},(_,i)=>{const a=i*Math.PI/8; return [.335*Math.sin(a),.7+.395*Math.cos(a),.0,.034]}),rim,.05))
  // Number one. He was the only one there when they gave them out.
  wear({...enamel,rough:.7},()=>{
    const z=front('belly')(0,.7)+.008
    b(0,.71,z,.28,.215,.014,'#fff6ee',false,-.03,0,'box')
    b(0,.798,z+.006,.28,.045,.01,band,false,-.03,0,'box')
    b(.006,.695,z+.01,.042,.115,.01,ink,false,-.03,0,'box')
    b(-.018,.735,z+.01,.045,.026,.01,ink,false,.7,0,'box')
    b(.004,.64,z+.01,.095,.022,.01,ink,false,-.03,0,'box')
  })
  wear({...hide,skin:'neck'},()=>tube([[0,.92,.02,.115],[0,1.02,.05,.1],[0,1.16,.05,.1]],skin,.03))

  bone('head',0,1.08)
  wear({...hide,skin:'face',k:.035},()=>{
    b(0,1.33,.01,.43,.44,.43,skin)
    b(0,1.215,.08,.43,.22,.36,skin)
    b(0,1.13,.05,.23,.14,.23,skin)
    b(0,1.235,.225,.26,.19,.17,skin)
    b(0,1.17,.12,.34,.12,.3,tint(skin,.35),false,0,0,'oval',{paint:true,feather:.02})
    for(const s of sides) {
      // Laugh lines. There has been time.
      for(const i of [0,1])b(.215*s,1.285-.035*i,.1,.09,.012,.09,deep,false,(-.25-.3*i)*s,0,'oval',{paint:true,feather:.004})
      b(.028*s,1.29,.31,.018,.024,.03,shade(skin,.6),false,0,0,'oval',{paint:true,feather:.002})
    }
  })
  const face=kit.eyes({x:.115,y:1.322,w:.138,h:.155,iris:'#7a4a22',ray:'#e2a85a',turn:.36,lid:'#7fa35f',brow:'#fff6ee',browY:.02,browLift:.026,browR:.02,browLong:1.1,line:.0085})
  kit.blush(.168,1.235,.085,'#f09a78')
  kit.grin({y:1.192,w:.19,h:.045,rise:.032,lean:.02,teeth:null,corner:deep})
  wear({...wool,skin:'band',k:.014},()=>{
    ring(1.474,.345,.345,.03,band,{z:.005,tilt:.03,step:.04})
    ring(1.5,.31,.31,.024,rim,{z:.003,tilt:.03,step:.04})
  })
  kit.lids(face)

  limbs(kit,{
    leg:s=>{
      const x=.12*s
      wear({...hide,skin:'leg'},()=>tube([[.105*s,.5,.02,.1],[x,.34,.03,.1],[x,.17,.01,.092]],skin,.04))
      wear({...wool,skin:'sock'},()=>ring(.165,.17,.17,.026,rim,{x,z:.01,step:.04}))
      kit.boot(s,{color:shoe,sole:'#fff6ee',shaft:.08,fat:1.45,long:1.25,trim:band})
    },
    arm:s=>{
      const watch=s>0
      const at=kit.sleeve(s,{color:skin,look:hide,hand:skin,grip:1.15,r:.06,wrap:.9,from:[.215,.93,.0],elbow:watch?[.4,.75,.06]:[.4,.77,.06],wrist:watch?[.35,.8,.25]:[.36,.86,.24]})
      wear({...wool,skin:'wristband'},()=>tube([[.36*s,at[1]-.028,.19,.072],[.355*s,at[1]-.018,.225,.072]],band,.02))
      if(watch) {
        // A stopwatch with a very relaxed second hand.
        const [x,y,z]=[at[0]-.01,at[1]+.085,at[2]+.05]
        wear({...metal,skin:'watch',rough:.25,k:.006},()=>{
          b(x,y,z,.05,.17,.17,gold,false,0,-Math.PI/2+.0,'tube')
          b(x,y+.1,z,.034,.04,.034,gold,false,0,0,'soft')
        })
        wear({...enamel,rough:.4},()=>{
          b(x,y,z+.024,.012,.132,.132,'#fff6ee',false,0,-Math.PI/2,'tube')
          b(x+.012,y+.018,z+.033,.012,.056,.008,ink,false,-.6,0,'box')
          b(x-.014,y-.002,z+.033,.036,.01,.008,band,false,.1,0,'box')
        })
      } else {
        // A party popper. The rules say bang. He says hooray.
        const p=[at[0]+.0,at[1]-.02,at[2]+.02], q=[at[0]-.03,at[1]+.2,at[2]+.1], on=t=>p.map((v,i)=>v+(q[i]-v)*t)
        wear({...cloth,skin:'popper',rough:.5,k:.004},()=>tube([[...on(-.05),.02],[...on(.3),.036],[...on(.65),.055],[...on(1),.075]],t=>Math.floor(t*5)%2?'#fff6ee':'#f03a69',.018))
        wear({skin:'curls',detail:'none',rough:.6,k:.004},()=>{
          for(const [u,v,w,c] of [[-.14,.1,.03,'#ffce3a'],[-.05,.17,.06,'#3fd0c0'],[.06,.15,.02,'#7f6bff'],[.13,.07,.06,'#ff8a3d']]) {
            const [x,y,z]=on(.98)
            tube([[x+u*.25,y,z,.013],[x+u*.6,y+v*.7,z+w*.4,.013],[x+u*.9,y+v,z+w,.013],[x+u*1.2,y+v*.75,z+w*1.1,.013],[x+u*1.05,y+v*.5,z+w*1.2,.011]],c,.03)
          }
        })
      }
    }
  })
  return kit.actor
}

// The marshal has the medals. He is almost sure he has the medals.
export function marshal() {
  const kit=hire('staff-marshal','The marshal')
  const {b,bone,wear,lathe,tube,ring,strand,front}=kit
  const coat='#b4603a', pale='#f7dfc0', vest='#d8ff4a', silver='#e6ecf5', sleeve='#35609a', dark='#7a3a24'
  const pelt={...fur,clump:.004,k:.03}
  bone('body')
  // A coat cut for somebody much taller. It comes down to his knees.
  wear({...nylon,skin:'vest',rough:.45,k:.012},()=>{
    lathe([[.24,.52,.44],[.4,.5,.43],[.6,.46,.4,.004],[.78,.44,.37],[.92,.4,.32],[1.01,.32,.26]],vest,.02)
    for(const y of [.36,.6])b(0,y,0,1,.062,1,silver,false,0,0,'box',{paint:true,feather:.003,rough:.2})
    b(0,.6,.3,.018,.9,.3,shade(vest,.45),false,0,0,'box',{paint:true,feather:.003})
    b(0,1.0,.22,.24,.18,.3,vest,false,-Math.PI/2,0,'cone',{cut:true,k:.008})
  })
  wear({...pelt,skin:'neck'},()=>{lathe([[.8,.34,.28],[.95,.33,.27],[1.05,.26,.24],[1.18,.25,.25]],pale,.03)})
  // The tail is the only part of him that is not in a hurry.
  wear({...pelt,skin:'tail',clump:.01,flow:[0,1,-.2]},()=>tube([[0,.42,-.18,.06],[0,.36,-.34,.1],[0,.5,-.5,.135],[0,.76,-.52,.15],[0,1.02,-.4,.15],[0,1.26,-.36,.145],[0,1.44,-.45,.12],[0,1.46,-.58,.07],[0,1.38,-.62,.03]],t=>mix(coat,'#f2b878',Math.max(0,1.6*t-.7)),.035))
  wear({...cloth,skin:'ribbon',rough:.5,k:.004},()=>{for(const [x,y,c] of [[-.09,.72,'#f03a69'],[.0,.66,'#3f7fd0'],[.09,.74,'#2b8261']]) {
    const at=front('vest')
    for(const s of sides)tube([[.12*s,1.0,.12,.013],[(.1*s+x)/2+.02*s,.88,at((.1*s+x)/2,.88)+.008,.013],[x,y+.04,at(x,y+.04)+.012,.013]],c,.035)
  }})
  wear({...metal,rough:.22},()=>{for(const [x,y,c] of [[-.09,.7,gold],[.0,.64,'#dfe6f4'],[.09,.72,'#e2932f']]) {
    const z=front('vest')(x,y)+.022
    b(x,y,z,.03,.125,.125,c,false,0,Math.PI/2,'tube',{skin:'medal'+x})
    b(x,y,z+.012,.06,.06,.02,tint(c,.35),false,0,0,'oval',{skin:'medal'+x,k:.003})
  }})

  bone('head',0,1.08)
  wear({...pelt,skin:'face',k:.03},()=>{
    b(0,1.35,-.02,.42,.38,.4,coat)
    b(0,1.25,.03,.4,.24,.34,coat)
    b(0,1.17,0,.27,.13,.26,coat)
    // Both cheeks are full. He says it is nothing.
    for(const s of sides) {
      b(.158*s,1.2,.105,.235,.21,.23,s>0?mix(coat,pale,.35):mix(coat,pale,.35),false,0,0,'oval',{k:.022})
      strand([.14*s,1.48,-.05],[.205*s,1.68,-.08],.13,.07,coat)
      strand([.18*s,1.62,-.075],[.225*s,1.76,-.1],.055,.045,dark)
      strand([.148*s,1.5,-.024],[.198*s,1.63,-.052],.07,.04,'#f0a98a')
    }
    b(0,1.235,.19,.15,.12,.14,pale)
    b(0,1.17,.13,.24,.12,.26,pale,false,0,0,'oval',{paint:true,feather:.016})
  })
  const face=kit.eyes({x:.106,y:1.375,w:.148,h:.176,iris:'#33251f',ray:'#b0703a',turn:.36,lid:'#d58a60',brow:dark,browY:.022,browLift:.03,browR:.013})
  wear({...enamel,skin:'nose',k:.01},()=>b(0,1.275,.262,.062,.048,.045,'#4a2433'))
  // Two front teeth, plainly in charge.
  wear({...fine,skin:'eye mouth',rough:.5},()=>{
    const at=front('face')
    b(0,1.182,at(0,1.182)+.0,.09,.05,.03,'#541c30')
  })
  wear({...enamel,rough:.4},()=>{for(const s of sides)b(.017*s,1.176,front('face')(0,1.18)+.018,.032,.05,.016,'#fff6e2',false,0,0,'soft',{skin:null})})
  kit.lids(face)

  limbs(kit,{
    leg:s=>{
      const x=.105*s
      wear({...pelt,skin:'leg'},()=>{
        tube([[x,.5,0,.085],[x,.3,0,.075],[x,.12,-.02,.06]],coat,.04)
        b(x,.04,.06,.13,.08,.29,dark)
        for(const i of [-1,0,1])b(x+.036*i,.034,.18,.045,.05,.07,dark)
      })
    },
    arm:s=>{
      // A place for the next medal, the moment he thinks of one.
      const held=s>0
      const at=kit.sleeve(s,{color:sleeve,look:wool,cuff:shade(sleeve,.3),hand:coat,r:.058,elbow:held?[.35,.8,.05]:[.35,.79,.05],wrist:held?[.22,.87,.24]:[.27,.93,.2]})
      if(held)wear({...enamel,skin:'acorn',rough:.45,k:.008},()=>{
        b(at[0]-.02,at[1]+.055,at[2]+.03,.095,.115,.095,'#c98a4a',false,.15)
        b(at[0]-.012,at[1]+.105,at[2]+.03,.118,.06,.118,'#6b4430',false,.15)
        b(at[0]-.008,at[1]+.145,at[2]+.03,.02,.04,.02,'#6b4430',false,.15)
      })
    }
  })
  return kit.actor
}
