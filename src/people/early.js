import {cloth,denim,enamel,flesh,fur,ink,leather,limbs,metal,mix,nylon,shade,sides,tailor,tint,tresses,wool} from './tailor.js'

// Marcello, pizza rat and courier. Late with a pie.
export function slice() {
  const kit=tailor('slice','Marcello','Thirty minutes or it’s my dinner.')
  const {b,bone,wear,lathe,tube,ring,strand,leg,arm,pompom}=kit
  const coat='#e0483e', bag='#2f9e8f', pelt='#8a7a86', pale='#cdbcc0', pink='#f0a3a4', gold='#ffc45c'
  bone('body')
  wear({...nylon,skin:'coat'},()=>{
    lathe([[.5,.36,.3],[.56,.42,.35],[.61,.4,.335],[.65,.43,.36,.004],[.72,.425,.355,.006],[.76,.41,.34,.006],[.81,.44,.35],[.89,.43,.33],[.93,.44,.31],[.99,.41,.28],[1.06,.25,.22]],coat)
    b(0,.76,.18,.024,.46,.05,shade(coat,.35),false,0,0,'soft',{paint:true})
  })
  wear({...wool,skin:'hem'},()=>ring(.505,.35,.3,.028,shade(coat,.45)))
  kit.neck(pelt,.1)
  wear({...wool,skin:'scarf'},()=>{
    ring(1.065,.3,.28,.047,gold,{tilt:-.05})
    ring(1.125,.28,.26,.038,tint(gold,.3),{tilt:-.04,roll:.05})
  })
  wear(metal,()=>b(.012,.955,.176,.018,.04,.012,'#ffd98a',false,0,0,'soft'))
  // A box as wide as he is, on straps. The flap has slipped open.
  wear({...nylon,skin:'bag',k:.02,rough:.6},()=>{
    b(0,.79,-.3,.5,.47,.25,bag,false,0,0,'soft')
    b(0,.79,-.3,.47,.45,.21,bag,false,0,0,'box')
    b(0,1.02,-.3,.5,.05,.27,shade(bag,.2),false,.03,0,'soft')
    b(0,.7,-.42,.38,.2,.05,shade(bag,.12),false,0,0,'soft')
  })
  wear({...nylon,skin:'piping',rough:.35},()=>{
    b(0,.575,-.3,.505,.026,.255,'#fff0c9',false,0,0,'soft')
    b(0,.9,-.43,.42,.026,.012,'#fff0c9',false,0,0,'soft')
  })
  // The slice on the back is the shop sign.
  wear({...enamel,rough:.5},()=>{
    for(let i=0;i<7;i++)b(0,.655+.018*i,-.449,.03+.024*i,.024,.018,'#ffc45c',false,0,0,'soft')
    b(0,.79,-.449,.2,.034,.026,'#c9783f',false,0,0,'soft')
    for(const [x,y] of [[-.038,.755],[.036,.762],[.004,.715]])b(x,y,-.46,.036,.036,.01,'#d8374f')
  })
  for(const s of sides)wear({...leather,skin:'strap'},()=>tube([[.13*s,1.02,-.17,.017],[.145*s,1.045,-.02,.019],[.15*s,.96,.14,.019],[.17*s,.8,.17,.018],[.2*s,.68,.08,.016]],shade(bag,.45)))
  // The tail is long, pink and entirely unashamed.
  wear({...flesh,skin:'tail',rough:.6,k:.01},()=>tube([[0,.52,-.12,.034],[.05,.4,-.27,.032],[.2,.26,-.33,.027],[.33,.24,-.26,.023],[.38,.36,-.2,.018],[.35,.48,-.19,.013],[.38,.55,-.21,.007]],t=>mix('#c97b86',pink,t)))

  bone('head',0,1.08)
  wear({...fur,skin:'face',clump:0,flow:[0,.1,-1]},()=>{
    b(0,1.36,-.02,.42,.37,.38,pelt)
    b(0,1.28,.08,.34,.25,.3,pelt)
    b(0,1.25,.19,.2,.17,.2,pale,false,0,0,'oval',{clump:.003})
    b(0,1.245,.28,.12,.105,.14,pale,false,0,0,'oval',{clump:.002})
    for(const s of sides) {
      b(.13*s,1.25,.1,.17,.15,.18,mix(pelt,pale,.45))
      strand([.13*s,1.25,.06],[.255*s,1.2,-.02],.09,.07,mix(pelt,pale,.3))
      strand([.12*s,1.2,.05],[.2*s,1.125,0],.08,.07,pelt)
    }
    strand([0,1.52,.06],[.06,1.645,.03],.075,.075,shade(pelt,.15))
    strand([-.03,1.52,.04],[-.055,1.61,-.02],.07,.07,pelt)
    b(0,1.41,.15,.09,.2,.1,mix(pelt,pale,.6),false,0,0,'oval',{paint:true,feather:.03})
    for(const s of sides)b(.15*s,1.275,.17,.1,.07,.1,'#e58a93',false,0,0,'oval',{paint:true,feather:.03})
  })
  kit.smile({y:1.2,w:.125,h:.056,z:.292,teeth:false,lean:.06})
  // Ears like two dinner plates; one has been in a fight with a door.
  for(const s of sides) {
    wear({...fur,skin:'ear'+s,fuzz:.6,clump:0,k:.012},()=>{
      b(.235*s,1.515,-.04,.27,.27,.062,pelt,false,.2*s,-.25*s)
      b(.238*s,1.512,-.004,.2,.2,.045,pink,false,.2*s,-.25*s,'oval',{cut:true,k:.012})
      b(.232*s,1.505,-.02,.15,.15,.05,mix(pink,'#d8637a',.4),false,.2*s,-.25*s,'oval',{paint:true,feather:.03})
      if(s>0)b(.352,1.59,-.04,.05,.05,.1,pelt,false,0,0,'oval',{cut:true,k:.006})
    })
  }
  wear(enamel,()=>{
    b(0,1.285,.352,.068,.052,.05,'#e2607c')
    for(const s of sides)b(.013*s,1.194,.326,.022,.036,.014,'#fff6e0',false,0,0,'soft')
  })
  wear({skin:null,detail:'none',rough:.5},()=>{
    for(const s of sides)for(let i=0;i<3;i++)tube([[.05*s,1.25-.016*i,.32,.0032],[.14*s,1.262-.03*i,.32,.0026],[.23*s,1.27-.045*i,.27,.0015]],'#f2e6de',.03)
  })
  const face=ratEyes(kit,{y:1.375,z:.146,gap:.095})
  kit.lids(face)
  limbs(kit,{
    leg:s=>leg(s,{color:'#46557c',thigh:.165,knee:.125,calf:.12,patch:s>0?'#ffc45c':undefined,boots:{color:'#fff0dc',sole:'#e0483e',shaft:.1,lace:'#2f9e8f',fat:1.12,long:1.1}}),
    arm:s=>arm(s,{color:coat,look:nylon,cuff:shade(coat,.45),cuffLook:wool,hand:pink,puff:2,reach:s>0?1:0}),
  })
  // The pie. One slice has already been quality tested.
  bone('armR',.27,.98)
  arm(1,{color:coat,look:nylon,cuff:shade(coat,.45),cuffLook:wool,hand:pink,puff:2,reach:1})
  wear({...cloth,skin:'box',rough:.8,k:.004},()=>{
    b(.265,.79,.3,.3,.03,.3,'#f1dcb8',false,0,0,'box')
    b(.265,.955,.163,.3,.3,.02,'#f1dcb8',false,0,0,'box')
  })
  wear({...flesh,skin:'pie',k:.006,rough:.5},()=>{
    b(.265,.812,.3,.274,.036,.274,'#c9783f')
    b(.265,.815,.3,.262,.03,.262,'#cf8a48')
    b(.265,.824,.3,.225,.026,.225,'#ffcb63')
    for(let i=0;i<5;i++)b(.265+.072*Math.cos(i*1.05+1.7),.836,.3+.072*Math.sin(i*1.05+1.7),.042,.014,.042,'#d8374f')
    b(.345,.826,.355,.13,.07,.075,'#f1dcb8',false,0,-.75,'box',{cut:true,k:.003})
  })
  const actor=kit.actor
  // armR above replaced the plain one that limbs() made.
  actor.joints.splice(actor.joints.findIndex(j=>j.id==='armR'),1)
  return actor
}
// Black bead eyes set wide on fur, with the same shared reflections.
function ratEyes(kit,{y,z,gap}) {
  const turn=.42
  kit.wear({},()=>{for(const s of sides)kit.glass(gap*s,y,z,.1,.118,'#5a2f35','#c4705a',turn*s)})
  kit.wear({...tresses,skin:'brow',k:.01},()=>{
    for(const s of sides)kit.tube([[.05*s,y+.1,.18,.007],[.098*s,y+.11+(s>0?.012:0),.162,.011],[.148*s,y+.092,.13,.006]],'#4d404c')
  })
  return {skin:'#8a7a86',lash:'#2a1c2c',gap,ey:y,ez:z,w:.1,h:.118,turn,deep:'#5d4e5b'}
}

// Carmen, bodega auntie, closing up. The coat is older than the bodega.
export function carmen() {
  const kit=tailor('carmen','Carmen','The cat runs the register. I just work here.')
  const {b,bone,wear,lathe,tube,ring,strand,leg,arm,button}=kit
  const coat='#e2a04a', spot='#6b3a2c', skin='#b5744a', hair='#4a2733', wine='#c0315a', teal='#3fb59a'
  bone('body')
  wear({...fur,skin:'coat',clump:0,fuzz:.8,k:.014},()=>{
    lathe([[.27,.6,.46],[.34,.585,.45],[.5,.52,.4],[.68,.46,.36,.004],[.82,.44,.35,.012],[.93,.45,.32],[1.0,.41,.28],[1.07,.24,.21]],coat)
    // Rosettes, never lined up. A dark ring and a warm middle.
    for(let i=0;i<21;i++) {
      const a=i*2.399, y=.36+.031*i, w=.59-.2*(y-.3)/.7, r=.1-.012*((i*7)%3)
      const x=Math.sin(a)*w*.49, z=Math.cos(a)*w*.385
      if(z>.1&&Math.abs(x)<.05)continue
      b(x,y,z,r*1.3,r*1.1,r*1.3,spot,false,0,0,'oval',{paint:true,feather:.007})
      b(x*1.02,y+.004,z*1.02,r*.6,r*.46,r*.6,tint(spot,.28),false,0,0,'oval',{paint:true,feather:.009})
    }
    b(0,.64,.2,.02,.76,.14,shade(coat,.55),false,0,0,'soft',{paint:true,feather:.003})
  })
  wear({...fur,skin:'trim',clump:.012,flow:[0,-1,.2]},()=>{
    ring(.285,.575,.44,.042,'#6b4152',{step:.03})
    ring(1.075,.35,.31,.07,'#6b4152',{tilt:-.06,step:.03})
  })
  for(const y of [.5,.65,.8])button(.035,y,.222-.045*(y-.5),'#ffcf6b',.042)
  kit.neck(skin)

  bone('head',0,1.08)
  const face=kit.face({skin,blush:'#e0605a',iris:'#5b3322',glint:'#d0883f',cheek:1.12,jaw:1,chin:.9,brow:'#3a2029',browTilt:.14,browFat:.9,lid:.07,
    lips:wine,mouth:{w:.112,h:.036,lean:.06,half:{}},wrinkle:1,nose:.92})
  // The rollers go in at closing time. She has never once waited to be home.
  wear({...tresses,skin:'hair',clump:.004,k:.02},()=>{
    b(0,1.41,-.08,.46,.4,.37,hair)
    tube([[-.205,1.36,.07,.045],[-.17,1.47,.12,.052],[-.02,1.525,.14,.055],[.15,1.485,.12,.052],[.205,1.37,.07,.045]],mix(hair,'#8a4550',.3))
    for(const s of sides)strand([.2*s,1.4,.03],[.215*s,1.19,.05],.06,.08,hair)
  })
  const roller=(p,q,r,c)=>{
    const at=t=>p.map((v,i)=>v+(q[i]-v)*t), skin='roller'+p.join()
    wear({...enamel,skin,rough:.45,k:.003},()=>tube([[...at(0),r*.8],[...at(1),r*.8]],c,.02))
    wear({...tresses,skin:'wound'+p.join(),clump:.003,k:.01},()=>tube([[...at(.16),r*.98],[...at(.5),r*1.06],[...at(.84),r*.98]],mix(hair,'#8a4550',.35),.018))
    wear({...enamel,skin,rough:.5},()=>{for(const t of [.045,.955])tube([[...at(t-.035),r*1.02],[...at(t+.035),r*1.02]],tint(c,.25),.012)})
  }
  const candy='#ff86b4', mint='#5fd6c0'
  roller([-.165,1.61,.055],[.165,1.61,.055],.066,candy)
  roller([-.175,1.665,-.085],[.175,1.665,-.085],.07,mint)
  roller([-.16,1.58,-.215],[.16,1.58,-.215],.064,candy)
  for(const s of sides)roller([.235*s,1.545,-.08],[.255*s,1.33,-.09],.052,s>0?candy:mint)
  wear({...metal,skin:'hoops'},()=>{for(const s of sides)tube(Array.from({length:11},(_,i)=>[.222*s,1.225+.05*Math.cos(i*.628),.01+.05*Math.sin(i*.628),.0095]),'#ffcf6b',.02)})
  kit.lids(face)
  limbs(kit,{
    leg:s=>leg(s,{color:'#5b3552',look:wool,thigh:.14,knee:.112,calf:.12,hem:.1,fold:false,boots:{color:'#9e3350',sole:'#4a2733',shaft:.19,cuff:'#6b4152',long:.95}}),
    arm:s=>{
      arm(s,{color:coat,look:{...fur,clump:0,fuzz:.8},cuff:null,glove:wine,wide:1.12,wrist:.07,
        sleeve:()=>{for(let i=0;i<9;i++) {
          const y=.95-.034*i, a=i*2.1
          if(i%2)b((.282+.004*i)*s+.07*Math.cos(a),y,.07*Math.sin(a),.075,.065,.075,spot,false,0,0,'oval',{paint:true,feather:.004})
        }}})
      wear({...fur,skin:'cuff',clump:.01},()=>b(.32*s,.655,.046,.172,.085,.165,'#6b4152'))
      if(s>0)tote()
    },
  })
  // The tote holds one manager, badge and all.
  function tote() {
    wear({...cloth,skin:'tote',k:.012},()=>{
      b(.318,.4,.09,.2,.23,.2,teal,false,0,0,'soft')
      b(.318,.505,.09,.215,.03,.215,shade(teal,.25),false,0,0,'soft')
    })
    wear({...cloth,skin:'handle'},()=>tube([[.318,.5,.17,.011],[.33,.58,.12,.011],[.338,.6,.045,.011],[.33,.58,0,.011],[.318,.5,-.005,.011]],shade(teal,.4)))
    wear({...fur,skin:'cat',clump:.005,k:.016},()=>{
      b(.318,.565,.125,.17,.145,.15,'#f0913f')
      b(.318,.54,.185,.085,.06,.06,'#fff0dc')
      for(const s of sides) {
        strand([.318+.045*s,.61,.11],[.318+.077*s,.69,.105],.066,.045,'#f0913f')
        b(.318+.05*s,.5,.195,.05,.04,.05,'#fff0dc')
      }
      b(.318,.625,.135,.026,.06,.12,'#b85f28',false,0,0,'oval',{paint:true})
    })
    for(const s of sides)kit.eye(.318+.038*s,.578,.184,.042,.046,'#4b8a4a','#c8f08a',.2*s)
    wear(enamel,()=>{
      b(.318,.549,.219,.018,.013,.013,'#e2607c')
      b(.318,.43,.194,.09,.05,.014,'#fff6e0',false,.06,0,'soft')
      b(.318,.438,.202,.065,.01,.006,'#e2557a',false,.06,0,'soft')
      b(.318,.42,.202,.05,.008,.006,ink,false,.06,0,'soft')
    })
  }
  return kit.actor
}

// Amina, subway cellist. The case rides the train for free, she pays.
export function amina() {
  const kit=tailor('amina','Amina','Next stop, Bach. Mind the closing cello.')
  const {b,bone,wear,lathe,tube,ring,strand,leg,arm,button}=kit
  const skin='#8d5536', scarf='#e6b04a', coat='#3d6e8f', box='#8a3f42', trim='#ffd98a'
  bone('body')
  wear({...wool,skin:'coat'},()=>{
    lathe([[.31,.47,.38],[.4,.45,.36],[.56,.4,.32],[.72,.365,.29,.004],[.84,.4,.31,.01],[.95,.41,.29],[1.02,.34,.25],[1.07,.22,.2]],coat)
    for(const x of [-.12,.12])b(x,.42,-.13,.07,.3,.1,coat)
    b(.02,.62,.17,.014,.66,.1,shade(coat,.5),false,-.03,0,'soft',{paint:true,feather:.003})
  })
  wear({...wool,skin:'hem'},()=>{
    ring(.315,.455,.365,.022,shade(coat,.35))
    ring(.715,.375,.3,.022,shade(coat,.35))
  })
  for(const y of [.58,.68,.83,.93])for(const x of [-.045,.075])button(x,y,.166-.014*Math.abs(y-.86)/.1,trim,.03)
  // Bouts, a waist, a neck and a lid that shuts. Taller than she is.
  wear({...enamel,skin:'case',rough:.3,k:.02},()=>{
    b(0,.57,-.285,.5,.46,.17,box,false,0,0,'soft')
    b(0,1.05,-.28,.4,.36,.16,box,false,0,0,'soft')
    b(0,.82,-.28,.36,.3,.155,box,false,0,0,'soft')
    for(const s of sides)b(.265*s,.835,-.28,.2,.19,.3,shade(box,.25),false,0,0,'oval',{cut:true,k:.03})
    b(0,1.33,-.275,.125,.4,.1,box,false,0,0,'soft',{k:.04})
    b(0,1.585,-.275,.15,.2,.115,box,false,0,0,'soft')
    b(0,1.68,-.28,.11,.08,.11,box)
  })
  wear({...metal,rough:.35},()=>{
    for(const s of sides)for(const [y,x] of [[.52,.245],[1.05,.196]])b(x*s,y,-.285,.026,.055,.07,trim,false,0,0,'soft')
    b(-.13,.6,-.37,.05,.035,.02,trim,false,0,0,'soft')
  })
  wear({...enamel,rough:.5},()=>{
    b(-.08,1.08,-.36,.11,.11,.016,'#f4ead9',false,.2)
    b(-.08,1.08,-.366,.07,.07,.016,'#3d6e8f',false,.2)
    b(.1,.68,-.37,.13,.075,.014,scarf,false,-.24,0,'soft')
    b(.0,.48,-.37,.09,.09,.016,'#e2557a',false,.3)
  })
  for(const s of sides)wear({...leather,skin:'strap'},()=>tube([[.13*s,1.02,-.17,.017],[.145*s,1.055,-.02,.019],[.15*s,.97,.13,.019],[.17*s,.8,.155,.018],[.19*s,.66,.06,.016]],shade(box,.4)))
  wear({...enamel,rough:.4},()=>{
    b(.158,.915,.165,.085,.055,.008,'#ffc93c',false,.5,-.1,'soft')
    b(.158,.915,.17,.07,.012,.006,'#3463b0',false,.5,-.1,'soft')
  })

  kit.neck(skin)

  bone('head',0,1.08)
  const face=kit.face({skin,blush:'#d8604f',iris:'#4a2a1e',glint:'#c07a3c',eye:1.06,cheek:1,jaw:.94,chin:.85,ears:false,brow:'#2f1d22',browTilt:.12,lash:'#1f1522',
    nose:.9,mouth:{w:.112,h:.042,lean:-.05,half:{}}})
  // One long piece of cloth: over the crown, under the chin, over a shoulder.
  wear({...cloth,skin:'hijab',fuzz:.4,k:.02},()=>{
    b(0,1.4,-.075,.49,.46,.42,scarf)
    b(0,1.33,-.13,.43,.42,.3,scarf)
    tube(Array.from({length:19},(_,i)=>{const a=i*Math.PI/9; return [.2*Math.sin(a),1.345+.208*Math.cos(a),.1-.035*Math.cos(a)-.05*Math.abs(Math.sin(a)),.043]}),scarf,.02)
    lathe([[.985,.4,.32,0],[1.04,.38,.33,.005],[1.09,.31,.3,.01],[1.14,.27,.26,.0]],scarf)
    // Drawn across under the chin, over the far shoulder, and flat down the front.
    tube([[-.19,1.2,.06,.03],[-.11,1.105,.145,.036],[.03,1.055,.165,.04],[.17,1.05,.08,.042],[.2,1.06,-.06,.034]],tint(scarf,.14))
    b(.075,.97,.166,.14,.2,.075,scarf,false,.14,.12)
    b(.095,.875,.174,.165,.2,.066,scarf,false,.14,.12)
    b(.112,.795,.178,.185,.12,.05,tint(scarf,.14),false,.14,.12)
    b(0,.985,0,.44,.02,.4,shade(scarf,.3),false,0,0,'oval',{paint:true,feather:.01})
  })
  wear({...enamel,rough:.2},()=>{
    b(-.185,1.235,.135,.034,.034,.02,'#e2557a')
    b(-.185,1.235,.146,.014,.014,.012,'#fff2dc')
  })
  kit.lids(face)
  limbs(kit,{
    leg:s=>leg(s,{color:'#5a4a78',look:cloth,thigh:.155,knee:.13,calf:.135,hem:.125,boots:{color:'#a4633c',sole:'#4d3038',shaft:.17,lace:'#ffe3a8'}}),
    arm:s=>arm(s,{color:coat,look:wool,cuff:shade(coat,.35),glove:s>0?'#e2557a':undefined,hand:skin}),
  })
  return kit.actor
}

// Dev, dog walker, one lap over his limit and three passengers up.
export function dev() {
  const kit=tailor('dev','Dev','Five walked, three carried. Fair deal.')
  const {b,bone,wear,lathe,tube,ring,strand,leg,arm}=kit
  const skin='#a8663f', coat='#7fae4e', sling='#f08a5d', hair='#33232f'
  function pup(x,y,z,size,{coat:fur1,ear,muzzle='#fff0dc',asleep=false,turn=0,tip=0}) {
    const c=Math.cos(turn), k=Math.sin(turn)
    const at=(u,v,t)=>[x+(u*c+t*k)*size,y+v*size,z+(t*c-u*k)*size]
    wear({...fur,skin:'pup'+x,clump:.005,k:.014},()=>{
      b(...at(0,0,0),.19*size,.17*size,.17*size,fur1,false,tip,turn)
      b(...at(0,-.025,.07),.1*size,.08*size,.08*size,muzzle,false,tip,turn)
      b(...at(0,.05,.06),.035*size,.1*size,.08*size,muzzle,false,tip,turn,'oval',{paint:true,feather:.008})
      for(const s of sides)strand(at(.07*s,.05,0),at(.125*s,-.07,.02),.075*size,.05*size,ear)
      if(!asleep)for(const s of sides)b(...at(.055*s,-.088,.075),.062*size,.05*size,.07*size,muzzle)
    })
    wear(enamel,()=>b(...at(0,-.008,.112),.034*size,.026*size,.024*size,'#3a2433'))
    if(asleep)wear({skin:null,rough:.6},()=>{for(const s of sides)tube([[...at(.025*s,.02,.082),.0035],[...at(.045*s,.03,.078),.004],[...at(.065*s,.02,.068),.0035]],'#3a2433',.012)})
    else for(const s of sides)kit.eye(...at(.044*s,.022,.073),.042*size,.048*size,'#4a2b27','#b8703f',turn+.2*s)
  }
  bone('body')
  wear({...nylon,skin:'coat',rough:.6},()=>{
    lathe([[.46,.43,.35],[.52,.45,.365],[.6,.42,.34],[.7,.41,.33],[.82,.43,.34],[.93,.42,.31],[1.0,.37,.27],[1.07,.23,.21]],coat)
    b(0,.72,-.1,.42,.05,.2,shade(coat,.18),false,.05,0,'oval',{paint:true,feather:.01})
  })
  wear({...cloth,skin:'hem'},()=>ring(.465,.42,.34,.022,shade(coat,.4)))
  // Hood down, one occupant.
  wear({...nylon,skin:'hood',k:.024,rough:.6},()=>{
    tube([[-.19,1.06,.05,.05],[-.2,1.09,-.1,.062],[-.1,1.06,-.24,.075],[.08,1.06,-.24,.075],[.2,1.09,-.1,.062],[.19,1.06,.05,.05]],coat)
    b(0,1.0,-.2,.3,.22,.2,coat)
    b(0,1.12,-.19,.24,.12,.16,shade(coat,.4),false,0,0,'oval',{cut:true,k:.012})
  })
  pup(-.03,1.125,-.235,.86,{coat:'#d9c0a0',ear:'#a97a52',asleep:true,turn:Math.PI+.25,tip:.35})
  wear({...cloth,skin:'sling',k:.02},()=>{
    b(0,.77,.2,.36,.2,.2,sling,false,.05)
    b(0,.73,.17,.4,.15,.2,sling)
    tube([[-.19,.8,.17,.045],[-.08,.845,.3,.022],[.08,.85,.3,.022],[.2,.81,.17,.045]],tint(sling,.2))
    tube([[-.19,.79,.13,.04],[-.18,.92,.14,.036],[-.1,1.03,.08,.034],[0,1.075,-.05,.034]],sling)
    tube([[.19,.79,.13,.04],[.2,.9,.12,.036],[.19,1.02,.03,.034],[.1,1.06,-.08,.034]],sling)
    for(const x of [-.09,.04])b(x,.72,.285,.02,.1,.05,shade(sling,.3),false,.3,0,'oval',{cut:true,k:.014})
  })
  pup(-.088,.9,.235,1,{coat:'#3f3745',ear:'#2f2838',turn:-.25,tip:.1})
  pup(.092,.915,.23,1.02,{coat:'#c98448',ear:'#8a4f30',turn:.2,tip:-.12})
  // Five leads, five colours, one waist.
  wear({...cloth,skin:'leads',k:.003},()=>{
    ;['#e2557a','#ffcf5a','#54c6d8'].forEach((c,i)=>ring(.545+.036*i,.462,.378,.0165,c,{tilt:.016*(i%2?1:-1),roll:.012*(i-1)}))
    tube([[-.2,.56,.1,.014],[-.265,.42,.11,.014],[-.24,.34,.13,.014],[-.19,.42,.17,.014],[-.17,.55,.15,.014]],'#e2557a')
  })
  wear(metal,()=>b(-.215,.33,.14,.03,.05,.018,'#d8e2ee',false,.3,0,'soft'))

  kit.neck(skin)

  bone('head',0,1.08)
  const face=kit.face({skin,blush:'#d56a55',iris:'#4a2b22',glint:'#c98a4a',jaw:.94,chin:.85,brow:hair,browTilt:.12,browFat:1.15,mouth:{w:.142,h:.055,lean:.03,half:{}}})
  wear({...tresses,skin:'hair',k:.018,clump:.008},()=>{
    b(0,1.445,-.08,.45,.33,.36,hair)
    // A thick quiff in unequal waves, swept to his right.
    for(const [p,q,h,d,c] of [
      [[.19,1.45,.05],[-.03,1.64,.16],.15,.15,0],[[.1,1.48,.1],[-.14,1.625,.17],.14,.14,.25],[[-.02,1.5,.1],[-.25,1.545,.12],.13,.13,0],
      [[.2,1.45,-.03],[.09,1.69,.05],.15,.16,.15],[[.05,1.55,0],[-.15,1.69,.04],.15,.17,.1],[[-.12,1.53,0],[-.29,1.62,0],.12,.15,0],
      [[-.17,1.45,.03],[-.235,1.3,.08],.08,.09,0],[[.18,1.45,.03],[.235,1.3,.07],.08,.09,0],
      [[0,1.45,-.22],[-.07,1.22,-.2],.14,.1,0],[[.1,1.45,-.2],[.11,1.21,-.17],.13,.1,.2],[[-.12,1.45,-.18],[-.17,1.23,-.13],.12,.1,.1]])strand(p,q,h,d,mix(hair,'#7a4a55',c*2))
  })
  wear({...cloth,skin:'band'},()=>ring(1.475,.435,.405,.022,'#e2557a',{z:-.012,tilt:.02}))
  kit.lids(face)
  limbs(kit,{
    leg:s=>leg(s,{color:'#5b6a92',thigh:.17,knee:.135,calf:.135,patch:s<0?'#f08a5d':undefined,boots:{color:'#c98448',sole:'#5a3a3c',shaft:.19,cuff:'#fff0dc',lace:'#ffcf5a'}}),
    arm:s=>arm(s,{color:coat,look:{...nylon,rough:.6},cuff:shade(coat,.4),cuffLook:cloth,hand:skin}),
  })
  return kit.actor
}
