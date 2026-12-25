import {cloth,denim,enamel,flesh,fur,ink,leather,limbs,metal,mix,nylon,shade,sides,tailor,tint,tresses,wool} from './tailor.js'

// Zuzu, nine, on the way to the rink with her own marching music.
export function zuzu() {
  const kit=tailor('zuzu','Zuzu','I only fall down on purpose.')
  const {b,bone,wear,lathe,tube,ring,strand,leg,arm}=kit
  const skin='#f2bd93', suit='#f06ca8', hat='#54c6d8', cream='#fff2dc', hair='#8a4a2c'
  bone('body')
  wear({...nylon,skin:'suit',rough:.45,k:.02},()=>{
    lathe([[.42,.4,.35],[.5,.46,.4],[.58,.44,.385],[.61,.42,.37],[.66,.47,.4,.006],[.73,.46,.4,.008],[.76,.43,.375,.006],[.81,.46,.38],[.88,.44,.35],[.91,.415,.33],[.97,.42,.31],[1.02,.36,.26],[1.07,.24,.21]],suit)
    b(0,.72,.2,.026,.6,.1,shade(suit,.35),false,0,0,'soft',{paint:true,feather:.003})
  })
  wear({...cloth,skin:'belt'},()=>ring(.605,.43,.38,.02,hat))
  wear({...enamel,rough:.4},()=>{
    b(0,.605,.212,.07,.055,.022,'#ffcf5a',false,0,0,'soft')
    b(-.12,.86,.166,.066,.066,.02,'#ffcf5a',false,.2)
    b(-.12,.86,.176,.036,.036,.014,'#ff8a5c',false,.2)
  })
  kit.neck(skin)
  wear({...wool,skin:'collar'},()=>ring(1.075,.3,.28,.05,cream,{tilt:-.05}))
  // Skates tied together by the laces, one of them always swinging.
  wear({...cloth,skin:'laces'},()=>{
    tube([[-.14,.83,.23,.012],[-.16,.97,.2,.012],[-.13,1.08,.1,.012]],hat)
    tube([[.15,.74,.24,.012],[.16,.95,.2,.012],[.13,1.08,.1,.012]],hat)
  })
  for(const [x,y,r] of [[-.145,.75,.12],[.15,.655,-.16]]) {
    wear({...leather,skin:'skate'+x,rough:.35},()=>{
      b(x,y+.045,.235,.082,.12,.095,cream,false,r)
      b(x,y,.262,.084,.075,.15,cream,false,r)
      b(x,y+.1,.232,.088,.028,.1,'#e2557a',false,r,0,'soft')
    })
    wear(metal,()=>{
      b(x,y-.062,.262,.016,.022,.2,'#d8e6f2',false,0,0,'soft')
      for(const z of [.215,.305])b(x,y-.042,z,.02,.035,.026,'#a9bccb',false,0,0,'soft')
    })
  }
  bone('head',0,1.08)
  const face=kit.face({skin,blush:'#f0736a',iris:'#3f7a5a',glint:'#a5d38a',eye:1.12,jaw:1.04,cheek:1.1,chin:.8,nose:.82,brow:'#7a4028',browFat:.8,browTilt:.2,browY:-.03,
    freckle:'#c4774f',mouth:{w:.125,h:.05,lean:.05,half:{}}})
  wear({...enamel,rough:.5},()=>{
    // The plaster that explains the missing tooth.
    b(0,1.305,.238,.085,.03,.02,'#ffd98a',false,.2,0,'soft')
    b(0,1.305,.25,.022,.022,.008,'#e2557a',false,.2,0,'soft')
  })
  wear({detail:'none',fuzz:0,rough:.45,skin:'eye mouth'},()=>b(.017,1.21,.19,.02,.03,.1,'#4a1f2c',false,0,0,'box',{paint:true,feather:.001}))
  // Two bunches escaping from under a hat that fits next year.
  wear({...tresses,skin:'hair'},()=>{
    b(0,1.36,-.09,.43,.4,.32,hair)
    for(const s of sides) {
      strand([.17*s,1.44,.06],[.225*s,1.22,.09],.07,.08,hair)
      strand([.19*s,1.26,-.05],[(.31+.02*s)*s,1.035,.02+.03*s],.13,.13,mix(hair,'#d07a44',.4))
      strand([.19*s,1.27,-.09],[.27*s,1.02,-.09],.11,.11,hair)
    }
    for(const [x,u] of [[-.09,-.15],[.0,-.035],[.09,.05]])strand([x+.04,1.5,.13],[u,1.418,.185],.055,.06,mix(hair,'#d07a44',.25))
  })
  wear({...cloth,skin:'ties'},()=>{for(const s of sides)b(.21*s,1.225,-.05,.075,.05,.1,'#ffcf5a',false,.5*s)})
  wear({...wool,skin:'hat',k:.02},()=>{
    lathe([[1.46,.47,.45,-.01],[1.52,.48,.455,-.014],[1.6,.42,.4,-.022],[1.67,.28,.27,-.03],[1.705,.1,.1,-.034]],t=>t>.3&&t<.52?cream:hat)
    b(.02,1.6,-.02,.4,.05,.42,shade(hat,.12),false,.25,0,'oval',{paint:true,feather:.01})
  })
  wear({...wool,skin:'brim',k:.016},()=>{
    ring(1.468,.462,.44,.044,tint(hat,.35),{z:-.012,tilt:.03})
    ring(1.505,.455,.435,.034,tint(hat,.35),{z:-.014,tilt:.03})
  })
  kit.pompom(.01,1.765,-.04,.1,suit,tint(suit,.12))
  kit.lids(face)
  limbs(kit,{
    leg:s=>leg(s,{color:suit,look:{...nylon,rough:.45},thigh:.18,knee:.145,calf:.155,hem:.15,low:.17,boots:{color:hat,sole:cream,shaft:.2,cuff:cream,fat:1.1}}),
    arm:s=>arm(s,{color:suit,look:{...nylon,rough:.45},cuff:cream,cuffLook:wool,glove:hat,puff:2}),
  })
  return kit.actor
}

// Murray, department store Santa, clocked off with half a dozen everything.
export function murray() {
  const kit=tailor('murray','Murray','Off the clock. You’re still on the nice list.')
  const {b,bone,wear,lathe,tube,ring,strand,leg,arm,button}=kit
  const skin='#f0a987', red='#cf3341', parka='#58724f', snow='#fff6e6', fluff='#e9dcc8'
  bone('body')
  wear({...wool,skin:'vest',k:.02},()=>{
    lathe([[.45,.44,.4,.02],[.54,.52,.5,.04],[.64,.54,.54,.055],[.74,.52,.5,.045],[.85,.45,.4,.025],[.95,.4,.32],[1.04,.28,.24]],t=>t<.2?red:'#f4e4cc')
    for(const s of sides)b(.115*s,.86,.2,.034,.62,.26,red,false,.05*s,0,'soft',{paint:true,feather:.003})
  })
  for(const s of sides)button(.13*s,.59,.302,'#ffcf6b',.034)
  // The parka never could do up. It hangs open around him like a barn.
  wear({...cloth,skin:'parka',k:.018},()=>{
    lathe([[.38,.62,.42,-.075],[.5,.63,.44,-.07],[.7,.6,.42,-.065],[.86,.52,.37,-.05],[.96,.47,.31,-.03],[1.02,.4,.27,-.02],[1.06,.28,.24,-.02]],parka)
    for(const s of sides)tube([[.24*s,.4,.12,.05],[.265*s,.6,.14,.052],[.235*s,.82,.15,.05],[.15*s,.99,.115,.042]],parka)
    for(const s of sides)b(.27*s,.53,.13,.12,.13,.07,shade(parka,.15),false,.05*s,0,'soft')
    b(0,.7,.29,.34,.9,.34,parka,false,0,0,'soft',{cut:true,k:.02})
  })
  wear({...fur,skin:'trim',clump:.012},()=>{
    tube([[-.17,.4,.17,.034],[-.205,.6,.195,.034],[-.18,.82,.19,.034],[-.12,.99,.155,.036],[-.17,1.07,.02,.05],[0,1.075,-.13,.06],[.17,1.07,.02,.05],[.12,.99,.155,.036],[.18,.82,.19,.034],[.205,.6,.195,.034],[.17,.4,.17,.034]],fluff,.024)
  })
  kit.neck(skin,.09)
  bone('head',0,1.08)
  const face=kit.face({skin,blush:'#e8604f',noseColor:'#ea7d66',iris:'#3d6f9a',glint:'#9fd0ea',eye:.96,cheek:1.16,jaw:1.1,nose:1.3,brow:snow,browFat:1.4,browTilt:.26,browY:-.006,lash:'#8d5146',lid:.05,wrinkle:2,
    mouth:{y:1.2,w:.112,h:.046,half:{}}})
  // It is his own moustache, and his own beard. He mentions this at interviews.
  wear({...tresses,skin:'beard',fuzz:.8,rough:.8,k:.022,clump:.008},()=>{
    b(.0,1.1,.13,.27,.17,.17,snow,false,.1)
    for(const [p,q,h,d] of [[[-.14,1.2,.1],[-.1,.98,.2],.12,.1],[[-.06,1.14,.16],[-.035,.92,.23],.13,.11],[[.03,1.13,.17],[.05,.9,.24],.13,.11],[[.1,1.13,.14],[.125,.95,.2],.12,.1],[[.15,1.16,.08],[.185,1.0,.13],.1,.09],[[0,1.09,.18],[.015,.94,.26],.1,.08]])strand(p,q,h,d,snow)
  })
  wear({...tresses,skin:'moustache',fuzz:.8,rough:.8},()=>{for(const s of sides) {
    tube([[.008*s,1.246,.205,.02],[.05*s,1.246,.2,.027],[.1*s,1.232,.175,.022],[.145*s,1.262,.14,.007]],snow)
  }})
  wear({...tresses,skin:'hair',fuzz:.7,rough:.8},()=>{
    b(0,1.37,-.1,.44,.3,.28,snow)
    for(const s of sides)for(let i=0;i<3;i++)strand([.19*s,1.42-.05*i,-.02-.03*i],[(.265-.02*i)*s,1.29-.05*i,-.01-.05*i],.08,.08,snow)
  })
  // Santa's hat goes home crushed over one eye.
  wear({...wool,skin:'hat',k:.022},()=>{
    lathe([[1.48,.42,.41,-.01],[1.55,.41,.4,-.014],[1.62,.33,.32,-.02,.02],[1.67,.22,.22,-.03,.05]],red)
    tube([[.03,1.64,-.02,.12],[.13,1.68,-.02,.088],[.235,1.63,0,.064],[.285,1.53,.02,.045],[.29,1.46,.025,.03]],red)
    b(.13,1.65,.06,.03,.12,.1,shade(red,.3),false,.8,0,'oval',{paint:true,feather:.02})
  })
  wear({...fur,skin:'brim',clump:.012},()=>ring(1.475,.425,.415,.05,snow,{tilt:.035,roll:-.02,step:.03}))
  kit.pompom(.29,1.42,.03,.055,snow,fluff)
  kit.lids(face)
  limbs(kit,{
    leg:s=>leg(s,{color:red,look:wool,thigh:.22,knee:.17,calf:.17,hem:.14,low:.19,boots:{color:'#4a3b50',sole:'#2e2338',shaft:.2,cuff:snow,fat:1.12,trim:'#8a6a70'}}),
    arm:s=>{
      arm(s,{color:parka,cuff:fluff,cuffLook:{...fur,clump:.008},hand:skin,glove:s<0?red:undefined,wide:1.12,reach:s>0?.8:0,out:s>0?.02:0})
      if(s>0)bagels()
    },
  })
  function bagels() {
    wear({...cloth,skin:'sack',rough:.75,k:.012},()=>{
      b(.3,.79,.21,.2,.24,.17,'#d9ad73',false,-.06,0,'soft')
      ring(.905,.19,.16,.013,'#c9965a',{x:.308,z:.21,wave:.05,waves:5})
      b(.3,.78,.3,.012,.2,.04,'#b98548',false,-.2,0,'oval',{cut:true,k:.008})
    })
    wear({...flesh,skin:'bagel',k:.01},()=>{
      for(const [x,y,z,t] of [[.27,.955,.21,.5],[.35,.945,.2,-.6]]) {
        b(x,y,z,.13,.13,.052,'#cc8742',false,0,t)
        b(x,y,z,.042,.042,.12,'#a8632c',false,0,t,'oval',{cut:true,k:.008})
      }
    })
    wear(enamel,()=>{
      for(let i=0;i<7;i++)b(.27+.044*Math.cos(i*.9),.957+.044*Math.sin(i*.9),.236-.018*Math.cos(i*.9),.011,.015,.008,i%2?'#fff2dc':'#4a3040')
      b(.297,.8,.296,.075,.075,.012,'#e2557a',false,0,0,'soft')
      b(.297,.8,.303,.046,.046,.01,'#fff2dc')
      b(.297,.8,.308,.018,.018,.009,'#e2557a')
    })
  }
  return kit.actor
}

// Dot, eighty-one, knitting on the move and gaining.
export function dot() {
  const kit=tailor('dot','Dot','It was going to be a hat. That was October.')
  const {b,bone,wear,lathe,tube,ring,strand,leg,arm,button}=kit
  const skin='#f3c6a5', coat='#8a68b8', lemon='#ffcf5a', rose='#e2557a', white='#f6eee6'
  const stripes=t=>Math.floor(t*11)%2?rose:lemon
  bone('body')
  wear({...wool,skin:'coat',k:.018},()=>{
    lathe([[.29,.54,.48],[.36,.56,.5],[.5,.56,.5,-.005],[.66,.54,.47,-.012],[.8,.5,.43,-.018],[.92,.45,.36,-.02],[1.0,.38,.29,-.012],[1.07,.24,.21]],coat)
    b(0,.62,.22,.016,.7,.16,shade(coat,.45),false,0,0,'soft',{paint:true,feather:.003})
    for(const s of sides)b(.15*s,.55,.21,.13,.11,.05,tint(coat,.12),false,0,.4*s,'soft')
  })
  wear({...wool,skin:'hem'},()=>ring(.3,.53,.47,.03,shade(coat,.35)))
  for(const y of [.48,.62,.76])button(.0,y,.243-.12*Math.max(0,y-.6),lemon,.046)
  kit.neck(skin)
  // The scarf: round twice, over the shoulder, down the back and still going.
  wear({...wool,skin:'scarf',k:.01},()=>{
    tube(Array.from({length:21},(_,i)=>{const a=i*Math.PI/10-.4; return [.16*Math.sin(a),1.055+.03*Math.cos(a+.6),.145*Math.cos(a),.058]}),stripes)
    tube(Array.from({length:17},(_,i)=>{const a=i*Math.PI/8+.5; return [.145*Math.sin(a),1.125-.022*Math.cos(a-.4),.13*Math.cos(a)-.004,.046]}),stripes)
    tube([[.1,1.09,-.1,.055],[.17,1.0,-.2,.058],[.21,.82,-.27,.056],[.18,.6,-.3,.056],[.21,.4,-.29,.056],[.27,.22,-.33,.054],[.25,.12,-.41,.05]],stripes)
  })
  wear({...wool,skin:'fringe'},()=>{for(let i=0;i<4;i++)tube([[.225+.02*i,.12,-.42,.014],[.215+.025*i,.075,-.455,.012],[.21+.03*i,.045,-.47,.007]],i%2?rose:lemon)})
  bone('head',0,1.08)
  const face=kit.face({skin,blush:'#ef8576',iris:'#5a6fa8',glint:'#b5c9f5',eye:.94,gap:.092,cheek:1.18,jaw:.98,chin:.9,nose:1.02,brow:'#d8cfd0',browFat:1,browTilt:.2,browY:.022,wrinkle:2,
    mouth:{w:.1,open:false,lean:.03}})
  wear({...tresses,skin:'hair',fuzz:.5,rough:.65,clump:.007,k:.018},()=>{
    b(0,1.42,-.085,.45,.39,.35,white)
    for(const [p,q,h,d] of [[[.02,1.57,.1],[-.2,1.42,.13],.12,.11],[[.0,1.57,.1],[.21,1.4,.12],.13,.11],[[-.06,1.58,.08],[-.235,1.33,.05],.12,.13],[[.08,1.58,.08],[.24,1.32,.04],.12,.13]])strand(p,q,h,d,white)
  })
  // Wound like the ball of wool it is keeping company.
  wear({...tresses,skin:'bun',fuzz:.5,rough:.65,clump:0,k:.007},()=>{
    b(0,1.67,-.07,.25,.235,.24,white)
    for(const [u,v] of [[.35,.25],[-.5,.75],[1.15,-.4],[.2,1.35]])tube(Array.from({length:17},(_,i)=>{
      const a=i*Math.PI/8, x=.118*Math.cos(a), y=.118*Math.sin(a)
      return [x*Math.cos(u),1.67+.94*(y*Math.cos(v)-x*Math.sin(u)*Math.sin(v)),-.07+.96*(y*Math.sin(v)+x*Math.sin(u)*Math.cos(v)),.0155]
    }),'#e4d9e1',.03)
  })
  wear({...metal,rough:.35},()=>{
    tube([[-.17,1.75,-.03,.009],[.17,1.59,-.09,.009]],'#5bc0b5',.1)
    tube([[.17,1.76,-.04,.009],[-.16,1.6,-.1,.009]],'#5bc0b5',.1)
    b(-.175,1.753,-.03,.034,.034,.034,rose)
    b(.175,1.763,-.04,.034,.034,.034,rose)
  })
  // Round lenses, thick rims and a chain.
  wear({...enamel,rough:.25},()=>{
    for(const s of sides)tube(Array.from({length:15},(_,i)=>{const a=i*Math.PI/7; return [(.095+.069*Math.cos(a))*s,1.34+.069*Math.sin(a),.205-.028*Math.cos(a)-.004*Math.abs(Math.sin(a)),.0085]}),rose,.03)
    tube([[-.03,1.352,.232,.007],[0,1.36,.235,.007],[.03,1.352,.232,.007]],rose,.02)
    for(const s of sides)tube([[.163*s,1.35,.175,.006],[.215*s,1.36,.05,.006]],rose,.05)
  })
  kit.lids(face)
  limbs(kit,{
    leg:s=>leg(s,{color:'#d9b7a4',look:wool,thigh:.15,knee:.125,calf:.13,hem:.11,fold:true,boots:{color:'#5a4a86',sole:'#3a2f55',shaft:.15,cuff:white,long:.9}}),
    arm:s=>{
      arm(s,{color:coat,look:wool,cuff:shade(coat,.35),hand:skin,wide:1.1,reach:s>0?.75:0,out:s>0?-.02:0})
      if(s>0)wear({...wool,skin:'ball',k:.006},()=>{
        b(.262,.79,.2,.17,.17,.17,lemon)
        for(const [u,v] of [[.3,.2],[-.5,.7],[1.1,-.4],[.2,1.3]])tube(Array.from({length:13},(_,i)=>{const a=i*Math.PI/6, x=.082*Math.cos(a), y=.082*Math.sin(a); return [.262+x*Math.cos(u),.79+y*Math.cos(v)-x*Math.sin(u)*Math.sin(v),.2+y*Math.sin(v)+x*Math.sin(u)*Math.cos(v),.011]}),mix(lemon,rose,.35))
      })
    },
  })
  return kit.actor
}

// Ellis, chess hustler, three moves ahead and freezing.
export function ellis() {
  const kit=tailor('ellis','Ellis','Five minutes, one dollar, no crying.')
  const {b,bone,wear,lathe,tube,ring,strand,leg,arm,button}=kit
  const skin='#6e4330', coat='#b98043', hat='#2f6b63', cream='#f4e4c4', wine='#a83a4c'
  bone('body')
  wear({...wool,skin:'coat',fuzz:.35},()=>{
    lathe([[.2,.44,.36],[.3,.43,.35],[.5,.385,.31],[.7,.36,.285,.004],[.84,.41,.31,.008],[.95,.43,.29],[1.01,.38,.25],[1.07,.23,.2]],coat)
    for(const x of [-.1,.1])b(x,.33,-.13,.07,.36,.1,coat)
    b(-.02,.44,.16,.016,.64,.14,shade(coat,.55),false,.02,0,'soft',{paint:true,feather:.003})
    b(0,.4,-.17,.014,.42,.1,shade(coat,.55),false,0,0,'soft',{paint:true,feather:.003})
  })
  // Peaked lapels, folded over, with a felt collar.
  wear({...wool,skin:'lapel',k:.008},()=>{
    for(const s of sides) {
      tube([[.13*s,1.09,.06,.032],[.1*s,.99,.14,.04],[.055*s,.86,.165,.03],[.012*s,.76,.158,.012]],tint(coat,.16))
      strand([.09*s,.97,.15],[.2*s,1.035,.12],.08,.035,tint(coat,.16))
    }
    ring(1.075,.3,.25,.034,shade(coat,.4),{tilt:-.06})
  })
  wear({...wool,skin:'scarf'},()=>{
    ring(1.09,.25,.22,.042,wine,{tilt:-.04})
    tube([[.02,1.04,.13,.045],[.0,.93,.16,.045],[-.01,.84,.165,.03]],wine)
  })
  for(const [x,y] of [[-.075,.71],[.065,.71],[-.075,.6],[.065,.6]])button(x,y,.158+.012*(y<.65),'#5a3324',.032)
  kit.neck(skin)
  bone('head',0,1.08)
  const face=kit.face({skin,blush:'#b85548',iris:'#6a3f22',glint:'#d59a50',eye:.98,jaw:.94,chin:.85,nose:1.12,brow:'#e0d6d0',browFat:1.1,browTilt:.16,browY:-.008,raise:.012,lid:.06,wrinkle:1,lash:'#241722',
    mouth:{y:1.21,w:.118,h:.044,lean:.1,half:{}}})
  // Salt all the way round, trimmed close, with one corner of the mouth ahead of you.
  const salt='#d3c8c4'
  wear({...tresses,skin:'beard',fuzz:.6,rough:.85,clump:.004,k:.02},()=>{
    b(0,1.15,.1,.17,.085,.13,salt)
    for(const s of sides)tube([[.2*s,1.35,.045,.018],[.186*s,1.27,.08,.026],[.145*s,1.195,.108,.034],[.06*s,1.15,.13,.036]],salt)
  })
  wear({...tresses,skin:'moustache',fuzz:.5,rough:.8,clump:0,k:.008},()=>{
    for(const s of sides)tube([[.006*s,1.25,.187,.0085],[.04*s,1.252,.184,.0125],[.076*s,1.243,.17,.0085],[.098*s,1.252,.152,.0045]],salt)
  })
  wear({...tresses,skin:'hair',fuzz:.6,rough:.85,clump:.004},()=>{
    b(0,1.38,-.07,.44,.3,.32,'#5b4a50')
    for(const s of sides)b(.19*s,1.4,.03,.05,.13,.09,'#a99a98')
  })
  // A stingy brim, pinched crown and one retired bishop.
  wear({...wool,skin:'hat',fuzz:.4,k:.014},()=>{
    lathe([[1.485,.43,.44,-.01],[1.53,.425,.43,-.01],[1.62,.385,.385,-.012],[1.68,.34,.35,-.014],[1.715,.24,.26,-.014]],hat)
    b(0,1.735,-.014,.09,.1,.3,hat,false,0,0,'oval',{cut:true,k:.03})
    for(const s of sides)b(.11*s,1.67,.15,.1,.1,.08,hat,false,0,0,'oval',{cut:true,k:.03})
    b(0,1.482,-.005,.58,.034,.57,hat,false,.1,-Math.PI/2)
    ring(1.488,.55,.56,.0145,tint(hat,.15),{z:-.005,roll:-.015,tilt:.1})
  })
  wear({...cloth,skin:'ribbon',rough:.5},()=>ring(1.525,.425,.43,.026,cream,{z:-.01}))
  wear({...enamel,rough:.3},()=>{
    b(.19,1.525,.135,.05,.02,.05,'#fff2dc')
    b(.19,1.565,.135,.03,.07,.03,'#fff2dc')
    b(.19,1.605,.135,.046,.056,.046,'#fff2dc')
    b(.19,1.637,.135,.016,.018,.016,wine)
    b(.2,1.612,.158,.03,.007,.012,wine,false,.9)
  })
  kit.lids(face)
  limbs(kit,{
    leg:s=>leg(s,{color:'#54506e',look:cloth,thigh:.15,knee:.125,calf:.13,hem:.125,low:.1,boots:{color:'#7a4632',sole:'#38262f',shaft:.12,long:1.1,trim:'#c98a5a'}}),
    arm:s=>{
      arm(s,{color:coat,look:{...wool,fuzz:.35},cuff:shade(coat,.4),glove:s>0?undefined:wine,hand:skin})
      if(s>0)board()
    },
  })
  // A folding board, clamped under the arm with the good pieces inside.
  function board() {
    wear({...enamel,skin:'board',rough:.45,k:.003},()=>{
      b(.405,.745,.02,.036,.31,.33,'#5a3324',false,-.05,0,'box')
      b(.405,.745,.02,.05,.28,.3,cream,false,-.05,0,'box')
      for(let i=0;i<4;i++)for(let j=0;j<4;j++)if((i+j)%2)b(.41,.64+.07*i,-.0925+.075*j,.09,.07,.075,'#7a3b3b',false,-.05,0,'box',{paint:true,feather:.001})
    })
    wear(metal,()=>b(.404,.9,.03,.05,.03,.05,'#ffcf6b',false,0,0,'soft'))
  }
  return kit.actor
}

// Stavros, building super. He salted that.
export function stavros() {
  const kit=tailor('stavros','Stavros','I salted that. Walk like you trust me.')
  const {b,bone,wear,lathe,tube,ring,strand,leg,arm,button}=kit
  const skin='#d99468', blue='#46649c', vest='#f08c36', hair='#4a3a40', steel='#c3d2de'
  bone('body')
  wear({...denim,skin:'overalls',k:.018},()=>{
    lathe([[.43,.42,.35],[.54,.47,.42,.02],[.65,.48,.44,.03],[.76,.48,.42,.026],[.9,.47,.37,.01],[.98,.42,.31],[1.04,.3,.24]],t=>t<.56?blue:'#e9d9bd')
    b(0,.8,.2,.24,.24,.13,blue,false,0,0,'soft')
  })
  for(const s of sides) {
    wear({...denim,skin:'brace'},()=>tube([[.1*s,.9,.215,.024],[.13*s,1.0,.12,.026],[.12*s,1.045,-.02,.026]],blue))
    button(.1*s,.885,.255,'#ffcf6b',.036)
  }
  // Padded waistcoat, bright enough for a snow plough to respect.
  wear({...nylon,skin:'vest',rough:.55,k:.016},()=>{
    lathe([[.55,.5,.42,-.02],[.6,.535,.45,-.018],[.66,.52,.435,-.018],[.72,.545,.45,-.016],[.78,.53,.435,-.016],[.84,.55,.43,-.018],[.9,.53,.4,-.02],[.96,.5,.345,-.02],[1.02,.4,.28,-.02],[1.06,.28,.24,-.02]],vest)
    b(0,.8,.32,.8,1,.5,vest,false,0,0,'box',{cut:true,k:.004})
    b(0,.69,-.2,.6,.045,.3,'#fff2c0',false,0,0,'soft',{paint:true,feather:.002})
  })
  // A bound edge, straight along the hem and up both fronts.
  wear({...cloth,skin:'binding',rough:.6},()=>{
    ring(.562,.515,.43,.018,'#fff2c0',{z:-.02,from:1.12,to:2*Math.PI-1.12})
    // Where the shell meets the cut at z=.07, one row for each of its own.
    const edge=[[.562,.515,.43,-.02],[.6,.535,.45,-.018],[.66,.525,.44,-.018],[.72,.545,.45,-.016],[.78,.535,.44,-.016],[.84,.55,.43,-.018],[.9,.53,.4,-.02],[.96,.5,.345,-.02],[1.02,.4,.28,-.02]]
    for(const s of sides)tube(edge.map(([y,w,d,z])=>[s*w/2*Math.sqrt(1-((.07-z)/(d/2))**2),y,.07,.018]),'#fff2c0',.03)
  })
  wear({...wool,skin:'collar'},()=>ring(1.055,.31,.27,.04,shade(vest,.35),{tilt:-.05}))
  kit.neck(skin,.095)
  // Every door on the block, on one ring. These are the three that work.
  wear({...metal,skin:'keyring'},()=>tube(Array.from({length:15},(_,i)=>[.285,.5+.06*Math.cos(i*Math.PI/7),.1+.06*Math.sin(i*Math.PI/7),.0105]),'#ffcf6b',.03))
  for(const [a,c] of [[-.55,'#ffcf6b'],[0,'#f2a93c'],[.55,'#ffcf6b']]) {
    const y=.5-.06*Math.cos(a), z=.1+.06*Math.sin(a), k=Math.sin(a*.8), d=Math.cos(a*.8), on=(u,v)=>[.297,y-u*d-v*k,z+u*k-v*d]
    wear({...metal,skin:'key'+a,k:.003},()=>{
      b(...on(.012,0),.02,.05,.05,c)
      tube([[...on(.03,0),.0095],[...on(.1,0),.0085]],c,.02)
      for(const u of [.072,.095])b(...on(u,.016),.016,.013,.026,c,false,0,0,'soft')
    })
  }
  // Shovel strapped across his back, blade up, ready before the weather is.
  wear({...leather,skin:'handle',rough:.6},()=>{
    tube([[.24,.3,-.24,.019],[-.12,1.26,-.27,.019]],'#c98b4e',.05)
    tube([[.205,.26,-.24,.017],[.3,.295,-.24,.017]],'#7a4a38',.05)
  })
  wear({...metal,skin:'blade',rough:.35,k:.012},()=>{
    b(-.2,1.45,-.285,.3,.36,.036,steel,false,.36,0,'soft')
    b(-.195,1.45,-.262,.23,.3,.04,steel,false,.36,0,'soft',{cut:true,k:.02})
    b(-.135,1.29,-.275,.05,.12,.05,'#8fa4b5',false,.36)
  })
  wear({...fur,skin:'snow',clump:0,fuzz:.2},()=>b(-.255,1.605,-.28,.25,.06,.07,'#f7f4ff',false,.36))
  bone('head',0,1.08)
  const face=kit.face({skin,blush:'#d9604c',iris:'#4d3524',glint:'#b07a40',eye:.9,jaw:1.12,cheek:1.12,chin:1.1,nose:1.42,brow:hair,browFat:1.45,browTilt:.24,browY:0,raise:.012,lash:'#6a3a2c',lid:.07,wrinkle:1,
    mouth:{y:1.198,w:.118,h:.044,half:{}}})
  wear({...tresses,skin:'moustache',clump:.005,k:.018},()=>{for(const s of sides) {
    tube([[.004*s,1.248,.2,.026],[.05*s,1.246,.196,.034],[.1*s,1.232,.17,.027],[.155*s,1.25,.13,.008]],hair)
  }})
  wear({...tresses,skin:'hair',clump:.006},()=>{
    b(0,1.375,-.08,.43,.28,.3,hair)
    for(const s of sides)tube([[.194*s,1.46,.03,.03],[.197*s,1.37,.04,.027],[.196*s,1.3,.052,.014]],mix(hair,'#b9a9a4',.25))
  })
  // A flat cap that has outlived three boilers.
  wear({...wool,skin:'cap',fuzz:.5,k:.02},()=>{
    lathe([[1.47,.44,.43,-.01],[1.51,.47,.46,-.005]],'#6b5a6e')
    b(0,1.545,.01,.52,.14,.54,'#7d6a80',false,.05)
    b(0,1.5,.19,.36,.05,.2,'#6b5a6e')
    b(.01,1.62,0,.05,.03,.05,'#6b5a6e')
    for(const x of [-.13,0,.13])b(x,1.56,.02,.008,.3,.7,shade('#7d6a80',.35),false,-x*1.5,0,'soft',{paint:true,feather:.002})
  })
  kit.lids(face)
  limbs(kit,{
    leg:s=>leg(s,{color:blue,thigh:.19,knee:.155,calf:.155,hem:.145,patch:s>0?tint(blue,.3):undefined,boots:{color:'#c08a4a',sole:'#4b3340',shaft:.17,lace:'#8a4a38',fat:1.14}}),
    arm:s=>arm(s,{color:'#e9d9bd',look:wool,cuff:shade('#e9d9bd',.3),glove:'#8a5a3c',hand:skin,wide:1.16,wrist:.058}),
  })
  return kit.actor
}
