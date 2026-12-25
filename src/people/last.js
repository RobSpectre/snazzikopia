import {cloth,denim,enamel,flesh,fur,ink,leather,limbs,metal,mix,nylon,shade,sides,tailor,tint,tresses,wool} from './tailor.js'

// Bea, pigeon lady. The hat is a landing strip.
export function bea() {
  const kit=tailor('bea','Bea','Don’t mind Gerald. He thinks he’s the hat.')
  const {b,bone,wear,lathe,tube,ring,strand,leg,arm,button}=kit
  const skin='#e8b08d', cape='#6f8f86', hat='#d8627c', grey='#cfc3c9', gold='#ffcf6b'
  bone('body')
  wear({...wool,skin:'dress'},()=>lathe([[.26,.42,.38],[.4,.38,.34],[.62,.32,.28],[.8,.32,.27]],'#5e4a78'))
  wear({...wool,skin:'dresshem'},()=>ring(.268,.41,.37,.022,hat,{wave:.03,waves:9}))
  // The cape falls in deep organ-pipe folds from a yoke at the shoulders.
  wear({...wool,skin:'cape',k:.022},()=>{
    lathe([[.5,.6,.48,-.02],[.6,.575,.455,-.02],[.76,.53,.41,-.016],[.9,.49,.35,-.01],[.98,.42,.29],[1.04,.31,.24],[1.08,.22,.2]],cape)
    for(let i=0;i<11;i++) {
      const a=.42+i*(2*Math.PI-.84)/10, x=Math.sin(a), z=Math.cos(a)
      tube([[x*.3,.5,z*.24-.02,.036],[x*.28,.66,z*.22-.018,.028],[x*.24,.84,z*.18-.014,.012]],i%2?cape:tint(cape,.1))
    }
    b(0,.66,.25,.14,.5,.24,cape,false,0,0,'oval',{cut:true,k:.04})
  })
  wear({...wool,skin:'capehem'},()=>ring(.505,.63,.505,.018,gold,{z:-.02,from:.3,to:2*Math.PI-.3,wave:.03,waves:10}))
  wear({...wool,skin:'capelet'},()=>ring(1.055,.33,.27,.045,shade(cape,.25),{tilt:-.05}))
  wear(enamel,()=>{
    b(0,.985,.165,.075,.06,.03,gold)
    b(0,.985,.18,.036,.03,.016,hat)
  })
  kit.neck(skin)
  bone('head',0,1.08)
  const face=kit.face({skin,blush:'#e56f66',iris:'#5f7f4e',glint:'#c4dc92',eye:1.02,cheek:1.05,jaw:.95,chin:.95,nose:1.16,brow:'#a8979f',browFat:1,browTilt:.18,browY:-.002,wrinkle:1,lid:.07,
    mouth:{w:.125,h:.045,lean:-.05,half:{}}})
  wear({...tresses,skin:'hair',fuzz:.5,rough:.7,clump:.008,k:.018},()=>{
    b(0,1.36,-.09,.44,.36,.32,grey)
    for(const s of sides) {
      tube([[.17*s,1.47,.07,.04],[.225*s,1.38,.06,.045],[.215*s,1.27,.05,.044],[.25*s,1.19,.03,.036],[.225*s,1.13,.05,.018]],grey)
      tube([[.16*s,1.4,-.1,.05],[.22*s,1.27,-.08,.05],[.21*s,1.15,-.07,.04],[.25*s,1.08,-.05,.016]],mix(grey,'#8d7c8c',.4))
    }
    tube([[0,1.35,-.2,.07],[.02,1.2,-.2,.06],[-.02,1.1,-.17,.03]],grey)
  })
  wear({...wool,skin:'hat',fuzz:.45,k:.02},()=>{
    lathe([[1.47,.42,.41,-.01],[1.54,.41,.4,-.012],[1.6,.34,.33,-.016],[1.635,.2,.2,-.018]],hat)
    // The front turns up, or nobody would ever see who feeds them.
    b(0,1.476,-.02,.7,.035,.77,hat,false,.16,-Math.PI/2)
    ring(1.476,.74,.68,.02,tint(hat,.2),{z:-.02,wave:.025,waves:3,roll:-.03,tilt:.16})
  })
  wear({...cloth,skin:'ribbon',rough:.5},()=>{
    ring(1.51,.42,.41,.022,gold,{z:-.01})
    strand([.18,1.51,.12],[.33,1.56,.13],.1,.04,gold)
    strand([.18,1.51,.12],[.32,1.48,.17],.09,.04,gold)
  })
  kit.pigeon(-.25,1.502,.1,-.3,1.25)
  kit.pigeon(.26,1.478,-.06,.9,1.1,{body:'#b9a49c',neck:'#a06bc4'})
  kit.pigeon(.02,1.612,-.02,.25,1.2,{body:'#a5a0b8',neck:'#5fb8a2',hat})
  kit.lids(face)
  limbs(kit,{
    leg:s=>leg(s,{color:'#a65a78',look:wool,thigh:.14,knee:.115,calf:.12,hem:.105,boots:{color:'#7a5236',sole:'#43303a',shaft:.19,lace:gold,cuff:cape}}),
    arm:s=>{
      arm(s,{color:'#5e4a78',look:wool,cuff:hat,cuffLook:wool,hand:skin,reach:s>0?.7:0,out:s>0?.015:0})
      if(s>0) {
        wear({...cloth,skin:'seed'},()=>{
          b(.3,.735,.2,.17,.19,.15,'#f1dcb8',false,-.05,0,'soft')
          ring(.835,.15,.13,.014,'#d9b98a',{x:.3,z:.2})
          b(.3,.735,.27,.11,.08,.05,'#5fb8a2',false,-.05,0,'soft',{paint:true,feather:.002})
        })
        kit.pigeon(.3,.82,.2,-.2,.72,{body:'#dcd3de',neck:'#a06bc4'})
      }
    },
  })
  return kit.actor
}

// Nico, line cook, taking a tree home to an apartment that has not met it.
export function nico() {
  const kit=tailor('nico','Nico','The tree is six feet. The ceiling isn’t.')
  const {b,bone,wear,lathe,tube,ring,strand,leg,arm}=kit
  const skin='#c98458', bomber='#c4527e', green='#2f8a5e', hair='#2f2230', cream='#fff2dc'
  bone('body')
  wear({...nylon,skin:'bomber',rough:.4,k:.018},()=>{
    lathe([[.52,.38,.32],[.58,.45,.38],[.68,.46,.39],[.78,.45,.37],[.88,.46,.35],[.96,.43,.3],[1.02,.36,.26],[1.07,.24,.21]],bomber)
    b(0,.76,.19,.02,.42,.1,shade(bomber,.5),false,0,0,'soft',{paint:true,feather:.003})
    for(const [y,r] of [[.63,.16],[.69,-.2]])for(const s of sides)b(.14*s,y,.16,.17,.02,.09,bomber,false,r*s,.4*s)
  })
  wear({...wool,skin:'rib'},()=>{
    ring(.53,.37,.31,.036,shade(bomber,.45))
    ring(1.06,.26,.24,.038,shade(bomber,.45),{tilt:-.04})
  })
  wear({...enamel,rough:.5},()=>{
    b(-.13,.87,.155,.085,.085,.02,'#ffcf5a',false,.1)
    b(-.13,.875,.166,.05,.032,.012,cream)
    b(-.13,.855,.166,.034,.024,.012,cream,false,0,0,'soft')
  })
  // Chef's whites under the jacket, and the towel nobody took back.
  wear({...cloth,skin:'apron'},()=>{
    b(0,.49,.13,.3,.17,.07,cream,false,0,0,'soft')
    tube([[-.17,.55,.13,.02],[-.2,.44,.12,.03],[-.18,.33,.13,.026]],'#54c6d8')
  })
  // Five feet of netted fir riding on his own left shoulder.
  const at=t=>[.12+.24*t,.72+1.1*t,-.12-.2*t]
  wear({...fur,skin:'tree',fuzz:.5,rough:.85,k:.016,clump:.01,flow:[.2,1,-.2]},()=>{
    tube([[...at(-.1),.08],[...at(.05),.15],[...at(.2),.165],[...at(.35),.145],[...at(.55),.115],[...at(.75),.08],[...at(.9),.045],[...at(1),.014]],t=>mix('#1f6a50',green,Math.min(1,t*1.4)))
    for(let i=0;i<22;i++) {
      const t=.02+.041*i, a=i*2.4, r=(.16-.12*Math.max(0,t-.15))*.8, [x,y,z]=at(t)
      strand([x+Math.cos(a)*r*.6,y,z+Math.sin(a)*r*.6],[x+Math.cos(a)*(r+.045)+.03,y+.12,z+Math.sin(a)*(r+.045)-.02],.06,.06,i%3?green:'#58ad75')
    }
  })
  wear({...cloth,skin:'trunk',rough:.9},()=>tube([[...at(-.26),.034],[...at(-.05),.036]],'#8a5a3c'))
  wear({...cloth,skin:'net',rough:.6},()=>{for(const [t,r] of [[.1,.168],[.32,.155],[.54,.123],[.74,.088]]) {
    const [x,y,z]=at(t)
    tube(Array.from({length:15},(_,i)=>{const a=i*Math.PI/7; return [x+r*Math.cos(a)*.98,y-.2*r*Math.cos(a),z+r*Math.sin(a),.0115]}),cream,.035)
  }})
  wear({...enamel,rough:.4},()=>{
    const [x,y,z]=at(.4)
    b(x-.02,y-.03,z+.17,.085,.055,.01,'#ffcf5a',false,.3,0,'soft')
  })
  kit.neck(skin)
  bone('head',0,1.08)
  const face=kit.face({skin,blush:'#dd6a55',iris:'#54402a',glint:'#b99a58',jaw:.94,cheek:1.04,chin:.85,nose:1.02,brow:hair,browFat:1.1,browTilt:.16,browY:-.016,raise:.012,
    mouth:{w:.122,h:.046,lean:.09,half:{}}})
  // A thin moustache he is still deciding about.
  wear({...tresses,skin:'moustache',clump:0,k:.008},()=>{for(const s of sides)tube([[.008*s,1.246,.186,.0085],[.045*s,1.246,.182,.012],[.084*s,1.235,.166,.005]],hair)})
  wear({...tresses,skin:'hair',clump:.008},()=>{
    b(0,1.38,-.085,.44,.34,.33,hair)
    for(const [p,q,h,d] of [[[-.16,1.46,.06],[-.225,1.27,.08],.08,.1],[[.17,1.46,.06],[.225,1.28,.07],.08,.1],[[.0,1.36,-.21],[.03,1.17,-.19],.12,.1],[[-.1,1.36,-.19],[-.13,1.18,-.14],.11,.1],[[.12,1.36,-.19],[.14,1.2,-.13],.11,.1]])strand(p,q,h,d,hair)
  })
  wear({...cloth,skin:'bandana',k:.02},()=>{
    lathe([[1.475,.45,.43,-.012],[1.53,.44,.42,-.016],[1.59,.36,.35,-.022],[1.635,.2,.2,-.026]],'#54c6d8')
    ring(1.478,.44,.42,.026,'#54c6d8',{z:-.012,tilt:.035})
    b(0,1.5,-.235,.07,.06,.06,'#3aa3b8')
    strand([0,1.5,-.23],[-.12,1.36,-.29],.08,.04,'#54c6d8')
    strand([.01,1.5,-.23],[.07,1.33,-.3],.08,.04,'#54c6d8')
    // A white border, since dots this small would break into chips.
    lathe([[1.512,.452,.432,-.014],[1.53,.45,.43,-.016]],cream)
  })
  kit.lids(face)
  limbs(kit,{
    leg:s=>leg(s,{color:'#f0e6da',look:cloth,thigh:.17,knee:.145,calf:.15,hem:.15,low:.13,boots:{color:'#4b3b52',sole:'#e9dcc8',shaft:.1,fat:1.16},
      paint:x=>{for(let i=0;i<4;i++)for(let j=0;j<6;j++)if((i+j)%2) {
        const a=j*Math.PI/3+.3
        b(x+.08*Math.sin(a),.17+.09*i,.08*Math.cos(a),.075,.09,.075,'#54506e',false,0,0,'box',{paint:true,feather:.002})
      }}}),
    arm:s=>{
      // The left arm is over the tree, holding on for both of them.
      if(s<0)arm(s,{color:bomber,look:{...nylon,rough:.4},cuff:shade(bomber,.45),cuffLook:wool,hand:skin,wide:1.1})
      else {
        wear({...nylon,skin:'sleeve',rough:.4,k:.016},()=>tube([[.205,1.0,-.004,.045],[.25,.97,.0,.078],[.325,.875,.05,.08],[.375,.835,.1,.066],[.37,.9,.14,.06],[.33,.975,.12,.054]],bomber))
        wear({...wool,skin:'cuff'},()=>tube([[.337,.965,.123,.063],[.312,1.0,.11,.06]],shade(bomber,.45)))
        kit.fist(1,[.29,1.035,.095],skin,false,.5)
      }
    },
  })
  return kit.actor
}

// Kofi, marathoner. The race was in November.
export function kofi() {
  const kit=tailor('kofi','Kofi','Mile nineteen. Is that cocoa?')
  const {b,bone,wear,lathe,tube,ring,strand,leg,arm}=kit
  const skin='#5f3a2a', foil='#aebbd4', orange='#ff6a3d', lime='#d8f04a', cream='#fff2dc', hair='#2f2230'
  bone('body')
  wear({...cloth,skin:'vest'},()=>{
    lathe([[.42,.34,.29],[.5,.36,.31],[.6,.33,.27],[.72,.34,.27,.004],[.84,.37,.28,.008],[.95,.37,.26],[1.02,.3,.23],[1.06,.22,.2]],t=>t<.26?orange:'#54c6d8')
    b(0,.74,.05,.5,.03,.4,cream,false,.0,0,'soft',{paint:true,feather:.002})
  })
  wear({...cloth,skin:'waist'},()=>{
    ring(.585,.335,.275,.017,shade(orange,.3))
    ring(.425,.35,.3,.016,cream)
  })
  // Bib 26.3, which is the joke and also the distance.
  wear({...enamel,rough:.6},()=>{
    b(-.005,.79,.166,.215,.155,.014,cream,false,.03,0,'soft')
    b(-.005,.852,.174,.215,.03,.008,orange,false,.03,0,'soft')
    const bars={2:[[0,.026,.04,.01],[.016,.013,.01,.026],[0,0,.04,.01],[-.016,-.013,.01,.026],[0,-.026,.04,.01]],
      6:[[0,.026,.04,.01],[-.016,0,.01,.052],[0,0,.04,.01],[.016,-.013,.01,.026],[0,-.026,.04,.01]],
      3:[[0,.026,.04,.01],[.016,0,.01,.052],[0,0,.036,.01],[0,-.026,.04,.01]]}
    ;[[2,-.072],[6,-.018],[3,.06]].forEach(([n,x])=>{for(const [u,v,w,h] of bars[n])b(x+u,.782+v,.176,w,h,.008,ink,false,0,0,'box')})
    b(.022,.757,.176,.012,.012,.008,ink,false,0,0,'box')
  })
  kit.neck(skin)
  // One sheet of foil, crumpled into planes, knotted under the chin.
  wear({detail:'metal',fuzz:0,rough:.22,skin:'foil',k:.01},()=>{
    lathe([[.32,.74,.52,-.09],[.42,.7,.5,-.09],[.6,.61,.45,-.08],[.78,.53,.4,-.06],[.92,.48,.34,-.035],[1.0,.41,.29,-.02],[1.06,.29,.25,-.01]],foil,.014)
    for(let i=0;i<15;i++) {
      const a=.62+i*(2*Math.PI-1.24)/14, x=Math.sin(a), z=Math.cos(a), c=['#dfe6f2','#aebbd4','#ffffff'][i%3], r=i%3===1?.02:.031
      tube([[x*.385,.31,z*.27-.09,r],[x*.335,.52,z*.24-.085,r*.9],[x*.275,.76,z*.2-.06,r*.62],[x*.225,.93,z*.16-.03,.01]],c)
    }
    b(0,.6,.24,.42,.9,.5,foil,false,0,0,'soft',{cut:true,k:.012})
  })
  wear({detail:'metal',fuzz:0,rough:.22,skin:'knot'},()=>{
    b(0,1.03,.13,.07,.06,.055,foil)
    strand([0,1.03,.13],[.09,.94,.18],.06,.04,foil)
    strand([0,1.03,.13],[-.08,.95,.18],.05,.04,foil)
  })
  bone('head',0,1.08)
  const face=kit.face({skin,blush:'#b04c40',iris:'#5a3420',glint:'#cf8f4a',eye:1.05,jaw:.96,cheek:1.02,chin:.95,nose:1.1,brow:hair,browFat:1,browTilt:.12,browY:-.026,lash:'#20141f',
    mouth:{w:.14,h:.055,lean:.02,half:{}}})
  // Curls, every one of them pushed up by the headband.
  wear({...tresses,skin:'hair',fuzz:.8,rough:.9,clump:0,k:.012},()=>{
    b(0,1.41,-.065,.44,.33,.36,hair)
    b(0,1.58,-.025,.44,.28,.42,hair)
    for(let i=0;i<44;i++) {
      const v=.97-i*.0235, a=i*2.3999, q=Math.sqrt(Math.max(0,1-v*v)), r=.066+.011*(i%3)
      b(.215*q*Math.sin(a),1.565+.15*v,-.025+.205*q*Math.cos(a),r,r,r,i%4===1?'#43323f':i%4===3?'#3a2b39':hair)
    }
  })
  wear({...cloth,skin:'band'},()=>{
    ring(1.468,.442,.418,.022,lime,{z:-.012,tilt:.012})
    ring(1.5,.446,.42,.022,lime,{z:-.012,tilt:.012})
  })
  kit.lids(face)
  limbs(kit,{
    leg:s=>{
      const x=.105*s
      wear({...flesh,skin:'leg',k:.02},()=>{
        lathe([[.13,.07,.076,-.014,x],[.2,.088,.1,-.024,x],[.26,.098,.11,-.022,x],[.32,.09,.094,-.004,x],[.35,.098,.105,.008,x],[.44,.125,.13,.004,x],[.53,.14,.145,0,x]],skin)
        b(x,.338,.045,.07,.07,.05,mix(skin,'#b04c40',.35))
        // Shorts, tape on the good knee, and one long sock.
      })
      wear({...cloth,skin:'shorts'},()=>{
        lathe([[.4,.182,.19,0,x],[.46,.176,.184,0,x],[.53,.16,.17,0,x]],orange)
        ring(.402,.172,.18,.012,cream,{x})
      })
      wear({...wool,skin:'sock'},()=>lathe(s>0?[[.1,.086,.1,-.014,x],[.2,.1,.112,-.024,x],[.275,.112,.122,-.022,x]]:[[.1,.086,.1,-.014,x],[.17,.098,.108,-.02,x]],t=>t>.72?orange:cream))
      kit.boot(s,{color:lime,sole:cream,shaft:.08,lace:orange,long:1.16,fat:1.08,trim:orange})
    },
    arm:s=>{
      arm(s,{color:'#54c6d8',hand:skin,bare:.16,wide:.86,wrist:.044,reach:s>0?.75:0})
      wear({...wool,skin:'wristband'},()=>s>0?0:ring(.69,.105,.105,.018,orange,{x:-.319,z:.038}))
      if(s>0)cocoa()
    },
  })
  function cocoa() {
    wear({...enamel,skin:'cup',rough:.6,k:.004},()=>{
      lathe([[.735,.085,.085,.228,.285],[.87,.115,.115,.228,.285]],t=>t>.3&&t<.75?'#c9783f':cream)
      ring(.872,.106,.106,.01,cream,{x:.285,z:.228})
      b(.285,.872,.228,.1,.02,.1,'#6b3a2c')
    })
    wear({...enamel,rough:.7},()=>{for(const [x,z] of [[.27,.215],[.3,.24],[.288,.205]])b(x,.888,z,.032,.028,.032,'#fff6ee',false,.3,.4,'soft')})
  }
  return kit.actor
}
