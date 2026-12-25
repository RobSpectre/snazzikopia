// Staff, first half: the bartender, the ticket taker, the usher, the door
// goblin and the sound engineer. Built on the same bench as the neighbours.
import {prop} from '../props.js'
import {budget,hire} from './staffroom.js'
import {cloth,enamel,flesh,fur,leather,limbs,metal,mix,nylon,shade,sides,tailor,tint,wool} from './tailor.js'

const gold='#ffb548', cream='#fff1c9'
// Thin wire melts into one skin. As loose beads it would eat the whole budget.
const rims={skin:'eye wire',k:.002,rough:.22}

// A badger who has polished the same glass since the place opened.
export function bartender() {
  const kit=hire('staff-bartender','The bartender')
  const {b,bone,wear,lathe,tube,ring,strand,front,button}=kit
  const coat='#4a4658', pale='#fff4e6', wine='#8a2540', shirt='#fff1dc', green='#2b8261', brass='#e2a13c'
  bone('body')
  wear({...cloth,skin:'shirt'},()=>lathe([[.6,.42,.36],[.78,.45,.38],[.94,.4,.3],[1.02,.36,.325],[1.085,.345,.335]],shirt))
  wear({...cloth,skin:'vest',fuzz:.45,k:.016},()=>{
    lathe([[.5,.44,.36,.004],[.58,.52,.44,.012],[.7,.54,.47,.018],[.84,.5,.41,.008],[.95,.43,.32],[1.02,.32,.25]],wine)
    // A neckline down to the second rib.
    b(0,.95,.24,.36,.24,.4,wine,false,-Math.PI/2,0,'cone',{cut:true,k:.008})
    b(0,.62,.2,.014,.34,.2,shade(wine,.45),false,0,0,'box',{paint:true,feather:.003})
  })
  wear({...cloth,skin:'hem'},()=>ring(.512,.445,.37,.022,shade(wine,.25),{z:.004}))
  wear({...fur,skin:'neck',clump:.006},()=>tube([[0,.99,-.01,.13],[0,1.08,-.005,.15],[0,1.22,0,.15]],coat,.03))
  for(let i=0;i<4;i++)button(.026,.735-.068*i,front('vest')(.026,.735-.068*i)+.004,gold,.042)
  // His own apron, tied once and never washed on a Monday.
  wear({...cloth,skin:'apron',k:.01},()=>{
    lathe([[.24,.41,.38,.012],[.36,.43,.4,.012],[.5,.43,.37,.012],[.555,.42,.36,.012]],t=>t<.1?'#e8d7b8':cream)
    b(0,.4,-.2,.6,.4,.24,cream,false,0,0,'box',{cut:true,k:.01})
  })
  // A short thick tail, which has knocked over exactly one bottle.
  wear({...fur,skin:'tail',clump:.012,flow:[0,-.6,-1]},()=>tube([[0,.52,-.16,.07],[0,.47,-.25,.085],[0,.38,-.32,.05],[0,.33,-.35,.02]],t=>t>.6?pale:coat,.03))
  wear({...cloth,skin:'bow',rough:.4,k:.01},()=>{
    for(const s of sides) {
      strand([.01*s,1.035,.185],[.13*s,1.05,.18],.12,.05,green)
      b(.095*s,1.045,.185,.075,.1,.045,green,false,.12*s,0,'soft')
    }
    b(0,1.037,.205,.05,.052,.045,mix(green,'#ffffff',.18))
  })

  bone('head',0,1.08)
  wear({...fur,skin:'face',k:.04,clump:.006},()=>{
    b(0,1.36,-.02,.5,.44,.44,coat)
    b(0,1.27,.03,.52,.27,.38,coat)
    b(0,1.17,-.01,.37,.18,.34,coat)
    // The long snout that every badger leads with.
    b(0,1.27,.17,.26,.2,.24,coat)
    b(0,1.255,.27,.17,.135,.15,pale,false,0,0,'oval',{k:.05})
    for(const s of sides) {
      b(.215*s,1.235,.03,.17,.2,.26,pale,false,.25*s)
      b(.25*s,1.225,.0,.12,.15,.17,pale,false,.45*s)
      b(.285*s,1.185,-.01,.07,.09,.1,pale,false,.6*s,0,'oval',{k:.012})
    }
    // White from the nose to the nape, so he can be read from a rooftop.
    b(0,1.47,.0,.125,.5,.62,pale,false,0,0,'oval',{paint:true,feather:.012})
    b(0,1.29,.27,.15,.22,.3,pale,false,0,0,'oval',{paint:true,feather:.014})
    b(0,1.2,.16,.36,.13,.32,pale,false,0,0,'oval',{paint:true,feather:.018})
    for(const s of sides)b(.23*s,1.225,.08,.22,.22,.34,'#f0dccb',false,0,0,'oval',{paint:true,feather:.02})
  })
  wear({...fur,skin:'ears',clump:0,k:.012},()=>{for(const s of sides) {
    b(.2*s,1.565,-.04,.135,.15,.075,coat,false,-.35*s)
    b(.212*s,1.585,-.036,.13,.12,.07,pale,false,-.35*s,0,'oval',{paint:true,feather:.012})
    b(.196*s,1.555,-.012,.07,.085,.06,'#d98d86',false,-.35*s,0,'oval',{paint:true,feather:.01})
  }})
  const face=kit.eyes({x:.118,y:1.375,w:.14,h:.165,iris:'#7a4a22',ray:'#d99a4e',turn:.34,lid:'#5a5468',brow:pale,browY:.028,browLift:.022,browR:.015})
  kit.blush(.2,1.27,.1,'#e79a8a')
  wear({...enamel,skin:'nose',k:.012},()=>{
    b(0,1.305,.348,.1,.07,.06,'#241c30')
    b(0,1.285,.345,.05,.05,.05,'#241c30')
  })
  kit.grin({y:1.215,w:.13,h:.042,rise:.022,lean:.05})
  // Half moons in brass. He looks over them at the glass and through them at you.
  const nose=front('face'), rim=(x,y,s=1)=>[x*s,y,nose(x*s,y)+.012,.0075]
  wear({...metal,...rims},()=>{for(const s of sides) {
    tube(Array.from({length:7},(_,i)=>{const a=Math.PI*i/6; return rim(.125-.068*Math.cos(a),1.292-.062*Math.sin(a),s)}),gold,.03)
    tube([rim(.057,1.292,s),rim(.125,1.296,s),rim(.193,1.292,s)],gold,.04)
  }
    tube([rim(-.057,1.292),[0,1.322,nose(0,1.322)+.01,.0075],rim(.057,1.292)],gold,.03)
  })
  kit.lids(face)

  limbs(kit,{
    leg:s=>kit.leg(s,{color:'#3a3348',look:cloth,thigh:.17,knee:.14,calf:.14,hem:.14,low:.12,fold:false,boots:{color:'#5a2f2a',sole:'#2a1c2c',shaft:.09,fat:1.15}}),
    arm:s=>{
      const held=s>0
      const at=kit.sleeve(s,{color:shirt,garter:brass,cuff:wine,hand:coat,r:.07,
        elbow:held?[.35,.8,.06]:[.34,.77,.06],wrist:held?[.235,.91,.25]:[.14,.82,.27]})
      if(held) {
        // A coupe, held up to the light by its stem.
        wear({detail:'gloss',fuzz:0,rough:.08,skin:'coupe',k:.006},()=>{
          lathe([[.9,.075,.075,at[2]+.045,at[0]],[.912,.02,.02,at[2]+.045,at[0]],[1.0,.018,.018,at[2]+.045,at[0]],[1.02,.07,.07,at[2]+.045,at[0]],[1.055,.135,.135,at[2]+.045,at[0]],[1.075,.14,.14,at[2]+.045,at[0]]],'#d9efff')
          b(at[0],1.085,at[2]+.045,.11,.05,.11,'#8fb4d6',false,0,0,'oval',{cut:true,k:.004})
        })
      } else wear({...cloth,skin:'cloth',k:.014},()=>{
        b(at[0]+.02,at[1]+.035,at[2]+.035,.13,.07,.11,cream,false,.2,0,'soft')
        strand([at[0],at[1]+.03,at[2]+.05],[at[0]-.05,at[1]-.17,at[2]+.03],.13,.05,cream)
        strand([at[0]+.03,at[1]+.03,at[2]+.05],[at[0]+.04,at[1]-.14,at[2]+.05],.11,.05,'#f4dca6')
      })
    }
  })
  return kit.actor
}

// One tall man. Three gulls, a trench coat and no further questions.
export function ticket() {
  const kit=hire('staff-ticket','The ticket taker')
  const {b,bone,wear,lathe,tube,ring,strand,front,button,eye}=kit
  const coat='#c9a36a', dark='#a37d48', belt='#7a4a3a', white='#f4f2ff', grey='#a9adc6', beak='#ffb548', foot='#ff8a3d', hat='#5a4038'
  const down={...fur,k:.02,clump:.004,fuzz:.7}
  bone('body')
  wear({...cloth,skin:'coat',k:.02},()=>{
    // It hangs from one gull's shoulders and bulges round the other two.
    lathe([[.17,.52,.42],[.26,.54,.45],[.42,.5,.43],[.6,.42,.36],[.7,.46,.4,.006],[.8,.5,.45,.012],[.9,.47,.4,.006],[.99,.4,.3],[1.05,.27,.24]],t=>t<.05?dark:coat)
    b(.06,.36,.22,.016,.42,.2,dark,false,.05,0,'box',{paint:true,feather:.004})
    // The vent at the back, and the gap two buttons cannot hide.
    b(0,.24,-.24,.12,.3,.2,coat,false,Math.PI/2,0,'cone',{cut:true,k:.012})
    b(0,.8,.24,.27,.215,.26,coat,false,0,0,'oval',{cut:true,k:.014})
  })
  wear({...leather,skin:'belt',k:.004},()=>ring(.6,.445,.39,.03,belt,{tilt:-.04}))
  wear({...metal,skin:'buckle',k:.004},()=>{b(.02,.59,.215,.085,.075,.03,gold,false,.06,0,'soft'); b(.02,.59,.23,.045,.036,.03,belt,false,.06,0,'soft')})
  strand([.04,.58,.2],[.19,.43,.25],.06,.028,belt)
  wear({...cloth,skin:'collar',k:.012},()=>{
    ring(1.055,.33,.29,.036,coat,{tilt:-.08,from:.42,to:2*Math.PI-.42})
    ring(1.11,.38,.34,.03,coat,{tilt:-.12,from:.62,to:2*Math.PI-.62})
    for(const s of sides)strand([.09*s,1.09,.15],[.15*s,.9,.2],.14,.045,tint(coat,.12))
  })
  for(const y of [.96,.665,.5,.37])button(.0,y,front('coat')(0,y)+.006,'#6b4430',.05)
  // Number two. He would like it noted that he asked to be the top.
  wear({...down,skin:'middle'},()=>{b(0,.8,.125,.25,.215,.25,white); b(0,.71,.1,.2,.12,.2,white)})
  for(const s of sides)eye(.055*s,.825,.226,.072,.088,'#c58a2c','#ffd36a',.3*s)
  wear({...enamel,skin:'beak2',rough:.35,k:.01},()=>{tube([[0,.787,.215,.032],[0,.783,.29,.026],[0,.765,.335,.012]],beak); tube([[0,.757,.215,.022],[0,.745,.285,.012]],'#e2932f')})
  // Number three does all the walking. His tail wanted some air.
  wear({...down,skin:'tail',k:.014},()=>{for(const [x,l] of [[-.055,.17],[0,.21],[.055,.17]])strand([x*.5,.42,-.17],[x*1.6,.4+.03*Math.abs(x)*10,-.21-l],.05,.085,x?white:grey)})

  bone('head',0,1.08)
  wear({...down,skin:'face',k:.035},()=>{
    b(0,1.375,-.005,.43,.42,.41,white)
    b(0,1.2,.0,.31,.28,.3,white)
    b(0,1.11,0,.26,.16,.26,white)
    b(0,1.5,-.13,.36,.3,.3,grey,false,0,0,'oval',{paint:true,feather:.03})
    strand([0,1.5,-.17],[.03,1.41,-.3],.1,.1,grey)
  })
  const face=kit.eyes({x:.108,y:1.385,w:.142,h:.17,iris:'#c58a2c',ray:'#ffd36a',turn:.36,lid:'#d9d6ea',brow:'#8b8fae',browY:.03,browLift:.03})
  kit.blush(.165,1.285,.1,'#f5a0a0')
  wear({...enamel,skin:'beak',rough:.32,k:.012},()=>{
    tube([[0,1.31,.16,.062],[0,1.312,.24,.056],[0,1.3,.32,.042],[0,1.262,.365,.017]],beak,.02)
    // Open, and a little too pleased with the disguise.
    tube([[0,1.232,.16,.046],[0,1.222,.24,.036],[0,1.225,.305,.016]],'#f2a03a',.02)
    b(0,1.268,.21,.082,.05,.17,'#541c30')
    b(0,1.246,.285,.045,.03,.05,'#ef6f7f')
    b(0,1.216,.285,.07,.036,.05,'#e8405a',false,0,0,'oval',{paint:true,feather:.004})
  })
  // A hat for somebody a third of his size.
  wear({...cloth,skin:'fedora',fuzz:.5,k:.012},()=>{
    const at=(x,y,z=0)=>[.035+x+.2*(y-1.6),y,-.01+z]
    b(...at(0,1.588),.31,.034,.29,hat,false,-.2)
    b(...at(0,1.655),.19,.15,.18,hat,false,-.2,0,'soft')
    b(...at(0,1.745,.01),.05,.07,.2,hat,false,-.2,0,'oval',{cut:true,k:.02})
    b(...at(0,1.618),.3,.04,.3,'#e8405a',false,-.2,0,'box',{paint:true,feather:.003})
  })
  kit.lids(face)

  limbs(kit,{
    leg:s=>{
      const x=.105*s
      wear({...enamel,rough:.5,skin:'leg',k:.014},()=>{
        tube([[x,.5,0,.03],[x,.2,-.005,.028],[x,.05,-.01,.032]],foot,.05)
        // Webbed, and the only honest thing about him.
        for(const [t,l] of [[-.42,.135],[0,.165],[.42,.135]])strand([x-.02*Math.sin(t),.036,-.03],[x+l*1.15*Math.sin(t),.018,-.01+l*1.1*Math.cos(t)],.05,.06,foot)
        b(x,.018,.045,.15,.024,.15,'#f0742c')
        strand([x,.03,-.02],[x,.015,-.09],.04,.04,foot)
      })
    },
    arm:s=>{
      const held=s>0
      const at=kit.sleeve(s,{color:coat,cuff:dark,cuffR:1.32,r:.072,wrap:.95,elbow:held?[.4,.77,.0]:[.36,.79,.0],wrist:held?[.45,.86,.16]:[.42,.62,.07]})
      wear({...down,skin:'wing',k:.012},()=>{
        // Wing tips, folded the way he thinks fingers go.
        const aim=held?[0,.12,.13]:[.03*s,-.19,.03]
        for(const [t,l] of [[-.05,.8],[0,1],[.05,.86]]) {
          const p=held?[at[0]+t,at[1]-.01,at[2]-.03]:[at[0],at[1]+.02,at[2]+t], q=p.map((v,i)=>v+aim[i]*l+(held&&i===0?t*.7:!held&&i===2?t*.8:0))
          strand(p,q,.07,.06,t===-.05?grey:white)
          strand(p.map((v,i)=>v+(q[i]-v)*.55),q.map((v,i)=>v+(v-p[i])*.12),.045,.045,'#3a3a52')
        }
      })
      if(held) {
        const [x,y,z]=[at[0]-.005,at[1]+.1,at[2]+.06], pink='#f0506e'
        wear({...enamel,skin:'roll',rough:.6,k:.006},()=>{
          b(x,y,z,.1,.17,.17,pink,false,0,0,'tube')
          b(x,y,z,.112,.07,.07,'#fff1c9',false,0,0,'tube')
          // Admit one. Admit three, if you count carefully.
          tube([[x,y-.02,z+.085,.012],[x,y-.1,z+.095,.012]],pink,.05)
        })
        wear({...enamel,rough:.6},()=>{for(let i=0;i<4;i++)b(x,y-.045-.062*i,z+.088+.012*Math.sin(i*1.4),.092,.056,.012,i%2?'#ff7d93':pink,false,.04*i,0,'box',{skin:null})})
      }
    }
  })
  return kit.actor
}

// The usher works three houses in one night and has met nobody at any of them.
export function usher() {
  const kit=hire('staff-usher','The usher')
  const {b,bone,wear,lathe,tube,ring,strand,front,button}=kit
  const navy='#2f3554', belly='#fff6ea', yellow='#ffc14f', orange='#ff8a4a', red='#b3263f'
  const sleek={detail:'fur',fuzz:.45,rough:.55,k:.03,clump:0}
  bone('body')
  wear({...sleek,skin:'pear'},()=>{
    lathe([[.05,.44,.4,.0],[.13,.6,.54,.01],[.28,.7,.64,.02],[.46,.69,.62,.02],[.66,.6,.53,.01],[.84,.49,.42],[1.0,.41,.36],[1.12,.38,.34],[1.2,.34,.32]],navy,.02)
    // A tail exactly long enough to sweep an aisle.
    strand([0,.2,-.24],[0,.05,-.43],.13,.2,navy)
    b(0,.4,.32,.54,.76,.36,belly,false,0,0,'oval',{paint:true,feather:.012})
    b(0,.86,.24,.3,.5,.3,belly,false,0,0,'oval',{paint:true,feather:.012})
  })
  // A short red jacket. It has never once closed.
  wear({...cloth,skin:'jacket',fuzz:.5,k:.012},()=>{
    lathe([[.74,.61,.54,.005],[.82,.55,.48],[.93,.49,.42],[1.02,.44,.38],[1.07,.38,.34]],red)
    b(0,.88,.24,.26,.6,.36,red,false,0,0,'oval',{cut:true,k:.012})
  })
  wear({...metal,skin:'braid',rough:.3,k:.008},()=>{
    ring(.745,.615,.545,.02,gold,{z:.005,from:.5,to:2*Math.PI-.5})
    ring(1.075,.415,.375,.022,gold,{from:.45,to:2*Math.PI-.45})
  })
  wear({...metal,skin:'epaulette',rough:.3,k:.01},()=>{for(const s of sides) {
    b(.24*s,1.02,-.005,.16,.055,.18,gold,false,-.42*s,0,'soft')
    for(let i=-1;i<2;i++)b(.312*s,.968,.052*i-.005,.04,.08,.044,'#e2932f',false,0,0,'soft')
  }})
  for(const y of [.72,.58,.44])button(0,y,front('pear')(0,y)+.004,gold,.062)

  bone('head',0,1.08)
  wear({...sleek,skin:'face'},()=>{
    b(0,1.33,-.01,.47,.42,.42,navy)
    b(0,1.17,0,.42,.24,.37,navy)
    // The face is a heart, with a sunrise at either ear.
    for(const s of sides) {
      b(.1*s,1.355,.17,.2,.24,.26,belly,false,-.2*s,0,'oval',{paint:true,feather:.008})
      b(.2*s,1.215,.08,.15,.19,.26,yellow,false,.5*s,0,'oval',{paint:true,feather:.022})
    }
    b(0,1.225,.17,.24,.17,.26,belly,false,0,0,'oval',{paint:true,feather:.012})
    b(0,1.445,.16,.05,.12,.2,navy,false,0,0,'oval',{paint:true,feather:.01})
  })
  const face=kit.eyes({x:.108,y:1.355,w:.136,h:.166,iris:'#3f6f9c',ray:'#8fd0ee',turn:.38,lid:'#e6dccd',brow:navy,browY:.02,browLift:.02,browR:.012})
  kit.blush(.155,1.262,.085,'#ff9f8a')
  wear({...enamel,skin:'beak',rough:.3,k:.012},()=>{
    tube([[0,1.285,.165,.052],[0,1.288,.24,.045],[0,1.27,.31,.018]],orange,.02)
    tube([[0,1.228,.165,.04],[0,1.222,.225,.03],[0,1.226,.27,.012]],'#ee7436',.02)
    b(0,1.253,.205,.075,.035,.12,'#541c30')
    b(0,1.236,.245,.04,.022,.05,'#ef6f7f')
  })
  wear({...cloth,skin:'cap',fuzz:.5,k:.008},()=>{
    const at=(x,y,z=0)=>[.02+x-.16*(y-1.5),y+.16*x,-.01+z]
    b(...at(0,1.575),.13,.25,.25,red,false,Math.PI/2+.16,0,'tube')
    b(...at(0,1.63),.05,.225,.225,red,false,Math.PI/2+.16,0,'tube')
  })
  wear({...metal,skin:'capband',rough:.28,k:.006},()=>{
    b(.02,1.532,-.01,.036,.264,.264,gold,false,Math.PI/2+.16,0,'tube')
    b(.012,1.665,-.01,.05,.05,.05,gold)
    // The strap has given up on finding a chin.
    const at=kit.probe('face')
    tube([-1,-.8,-.55,-.3,0,.3,.55,.8,1].map(u=>{const a=1.5*u, q=at([0,1.5-.355*Math.cos(a*.98)-.01,.02],[Math.sin(a),-.0,.62*Math.cos(a)]).p; return [q[0]*1.02,q[1],q[2]+.004,.0085]}),gold,.03)
  })
  kit.lids(face)

  limbs(kit,{
    leg:s=>{
      const x=.13*s
      wear({...enamel,skin:'foot',rough:.5,k:.02},()=>{
        tube([[.105*s,.5,0,.05],[x,.16,.02,.05],[x,.06,.04,.055]],orange,.05)
        b(x,.036,.1,.19,.07,.26,orange,false,0,.22*s)
        for(const i of [-1,0,1])b(x+.06*i+.03*s,.032,.21,.07,.06,.1,orange,false,0,.22*s+.2*i)
      })
    },
    arm:s=>{
      const held=s>0, way=held?[[.235,.95,0,.052],[.34,.86,.05,.075],[.37,.77,.16,.07],[.33,.76,.27,.045]]:[[.235,.95,0,.052],[.35,.83,.04,.078],[.4,.68,.12,.07],[.385,.6,.19,.04]]
      wear({...sleek,skin:'flipper',k:.02},()=>{
        for(const [x,y,z,r] of [...way.keys()].flatMap(i=>i<3?[0,.5].map(t=>way[i].map((v,k)=>v+(way[i+1][k]-v)*t)):[way[i]]))b(x*s,y,z,r*1.5,r*2.5,r*2.2,navy,false,.35*s)
        b(way[3][0]*s*.86,way[3][1]-.01,way[3][2]-.04,.1,.16,.16,belly,false,.35*s,0,'oval',{paint:true,feather:.02})
      })
      if(held) {
        // A torch, for finding seats and making entrances.
        const [x,y,z]=[.29,.79,.26]
        wear({...metal,skin:'torch',rough:.3,k:.006},()=>{
          rod(b,[x,y+.01,z-.1],[x-.03,y+.05,z+.1],.062,'#6d7396')
          rod(b,[x-.03,y+.05,z+.1],[x-.042,y+.066,z+.17],.105,gold)
        })
        rod(b,[x-.042,y+.066,z+.168],[x-.044,y+.07,z+.18],.088,'#ffe29c',true)
      } else wear({...cloth,rough:.7},()=>{
        for(const [i,c] of [cream,'#ffd8dc',cream].entries())b(-.345+.012*i,.665+.014*i,.21+.03*i,.17,.23,.02,c,false,.12-.07*i,-.25,'box',{skin:null})
        b(-.32,.7,.283,.11,.035,.012,red,false,-.02,-.25,'box',{skin:null})
        b(-.322,.66,.284,.07,.018,.012,'#8b7f98',false,-.02,-.25,'box',{skin:null})
      })
    }
  })
  return kit.actor
}
// A plain bar between two points.
function rod(b,[x,y,z],[u,v,w],d,color,glow=false) {
  b((x+u)/2,(y+v)/2,(z+w)/2,Math.hypot(u-x,v-y,w-z),d,d,color,glow,Math.atan2(v-y,Math.hypot(u-x,w-z)),Math.atan2(z-w,u-x),'tube',glow?{skin:null}:undefined)
}

// The door goblin has the keys, the list and an opinion about your coat.
export function doorGoblin() {
  const kit=hire('staff-doorgoblin','The door goblin')
  const {b,bone,wear,lathe,tube,ring,strand,front}=kit
  const skin='#8fbf4d', deep='#5f8a34', light='#b9dc74', puff='#6a3fa0', scarf='#ff9f3f', boots='#3a2f45'
  bone('body')
  wear({...cloth,skin:'trousers'},()=>lathe([[.3,.4,.35],[.42,.46,.4],[.52,.44,.38]],'#4d4763'))
  // Five warm tubes with a goblin in the middle.
  wear({...nylon,skin:'puffer',rough:.38,k:.012},()=>{
    for(const [y,w,d] of [[.47,.54,.47],[.57,.6,.52],[.67,.62,.54],[.77,.58,.5],[.865,.5,.42]])b(0,y,.005,w,.125,d,y>.7&&y<.8?tint(puff,.14):puff)
    lathe([[.45,.44,.38],[.88,.4,.34]],puff,.03)
    b(0,.66,.27,.02,.5,.16,shade(puff,.45),false,0,0,'box',{paint:true,feather:.004})
  })
  wear({...metal,skin:'zip'},()=>b(0,.8,front('puffer')(0,.8)+.008,.03,.055,.02,gold,false,0,0,'soft'))
  wear({...wool,skin:'scarf',k:.02},()=>{
    ring(.93,.44,.4,.062,scarf,{tilt:-.06,step:.04})
    tube([[.09,.93,.2,.05],[.14,.82,.27,.055],[.15,.68,.3,.06],[.155,.6,.3,.05]],t=>t>.72&&t<.88?cream:scarf,.03)
  })
  // Six keys on one ring. One opens the door. He enjoys finding out which.
  const [kx,ky,kz]=[.3,.5,.12]
  wear({...metal,skin:'eye ring',k:.002,rough:.25},()=>tube(Array.from({length:13},(_,i)=>{const a=i*Math.PI/6; return [kx+.02+.05*Math.cos(a),ky+.12*Math.sin(a),kz+.105*Math.cos(a),.011]}),'#e2a13c',.03))
  wear({...metal,rough:.28},()=>{for(let i=0;i<6;i++) {
    const t=(i-2.5)/2.5, x=kx+.03+.036*(i%2), y=ky-.125+.05*t*t, z=kz+.115*t, c=[gold,'#dfe6f4','#e2932f','#ffd36a','#dfe6f4','#ff8a3d'][i], lean=.25*t
    b(x,y-.012,z,.062,.062,.024,c,false,Math.PI/4,Math.PI/2,'box')
    b(x,y-.085,z+lean*.06,.02,.12,.024,c,false,0,0,'box')
    b(x,y-.12,z+lean*.08+.02,.02,.036,.036,c,false,0,0,'box')
  }})

  bone('head',0,1.08)
  // The head sits low, where the scarf can reach it.
  wear({...flesh,skin:'face',k:.035},()=>{
    b(0,1.185,-.01,.56,.36,.44,skin)
    b(0,1.08,.03,.58,.22,.4,skin)
    for(const s of sides)b(.17*s,1.075,.13,.18,.15,.16,light)
    b(0,1.115,.235,.12,.115,.14,skin,false,0,0,'oval',{k:.02})
    b(0,1.112,.275,.13,.1,.09,'#d98a5a',false,0,0,'oval',{paint:true,feather:.03})
    for(const s of sides) {
      // Ears that hear a grudge from two floors up.
      tube([[.24*s,1.17,-.03,.075],[.36*s,1.215,-.05,.078],[.48*s,1.27,-.08,.045],[.57*s,1.33,-.11,.012]],skin,.03)
      b(.38*s,1.222,.02,.27,.085,.1,'#d98a7a',false,.42*s,.22*s,'oval',{paint:true,feather:.012})
    }
  })
  wear({...metal,skin:'eye loops',k:.002,rough:.22},()=>{for(const x of [.4,.46])tube(Array.from({length:9},(_,i)=>{const a=i*Math.PI/4; return [x+.004*Math.sin(a),1.17+.6*(x-.4)+.034*Math.cos(a),-.055+.034*Math.sin(a),.0085]}),gold,.02)})
  const face=kit.eyes({x:.125,y:1.222,w:.145,h:.16,iris:'#c47a1c',ray:'#ffe069',turn:.34,lid:deep,brow:'#3f5c2c',browY:.018,browLift:.03,browR:.017})
  kit.blush(.2,1.09,.1,'#e58a5a')
  kit.grin({y:1.022,w:.26,h:.06,rise:.05,lean:.03,teeth:null,corner:deep})
  // Two teeth, working from home.
  const lip=front('face')
  wear({skin:'eye tusk',detail:'none',rough:.35,k:.002},()=>{for(const [x,h] of [[-.065,.05],[.06,.038]])tube([[x,.995,lip(x,1)+.008,.013],[x*1.04,.995+h,lip(x,1.02)+.012,.006]],cream,.012)})
  wear({...fur,skin:'tuft',clump:0,k:.014},()=>{for(const [x,u,v,w] of [[-.05,-.12,1.45,-.04],[0,.02,1.5,.0],[.05,.13,1.44,-.02],[0,-.02,1.43,-.12]])strand([x,1.33,-.02],[u,v,w],.09,.07,x?'#7fc44c':'#abf46a')})
  kit.lids(face)

  limbs(kit,{
    leg:s=>{
      const x=.115*s
      wear({...cloth,skin:'leg'},()=>tube([[x,.5,0,.085],[x,.3,0,.082],[x,.15,-.01,.08]],'#4d4763',.05))
      frameBoot(kit,s,boots)
    },
    arm:s=>{
      const held=s>0
      const at=kit.sleeve(s,{color:'#ffd36a',cuff:puff,cuffLook:wool,cuffR:1.3,hand:skin,grip:1.2,r:.062,from:[.2,.9,0],
        elbow:held?[.38,.7,.06]:[.38,.7,.04],wrist:held?[.32,.74,.24]:[.3,.76,.23]})
      if(held) {
        // The list. Three red ticks, and one name he is still thinking about.
        const o={skin:null,rough:.7}, tilt=-.35, put=(u,v,w,h,c,lift=0,roll=0,opts=o)=>b(at[0]-.07+u*Math.cos(tilt)+lift*Math.sin(tilt),at[1]+.1+v,at[2]+.075-u*Math.sin(tilt)+lift*Math.cos(tilt)-v*.12,w,h,.016,c,false,roll,tilt,'box',opts)
        put(0,0,.25,.33,'#8a5a3c')
        put(0,-.01,.212,.275,'#fff6df',.012)
        put(0,.145,.1,.045,'#cdd6ea',.018,0,{...metal})
        for(let i=0;i<4;i++) {
          put(.03,.085-.058*i,.105,.016,'#8b7f98',.022)
          if(i<3) {
            put(-.068,.08-.058*i,.014,.026,'#e8405a',.024,.7)
            put(-.052,.088-.058*i,.014,.044,'#e8405a',.024,-.6)
          }
        }
      } else {
        wear({skin:'pencil',rough:.5,k:.003},()=>{
          tube([[at[0]+.02,at[1]+.13,at[2]-.02,.014],[at[0],at[1]+.02,at[2]+.05,.014],[at[0]-.0,at[1]-.02,at[2]+.08,.014]],'#e8405a',.06)
          tube([[at[0]-.0,at[1]-.02,at[2]+.08,.013],[at[0]-.005,at[1]-.045,at[2]+.098,.004]],cream,.02)
        })
      }
    }
  })
  return kit.actor
}
// Big soft boots with room for bigger socks.
function frameBoot(kit,s,color) {
  const {b,wear,ring}=kit, x=.12*s
  wear({...leather,skin:'boot',k:.03},()=>{
    b(x,.1,-.01,.17,.19,.17,color)
    b(x*1.06,.075,.09,.185,.14,.23,color,false,0,.18*s)
    b(x*1.06,.02,.05,.18,.045,.32,shade(color,.4),false,0,.18*s,'soft')
  })
  wear({...wool,skin:'cuff'},()=>ring(.18,.17,.17,.026,'#ff9f3f',{x,z:-.01,step:.04}))
}
// The sound engineer. Every loose thing at Le Poisson Rouge is taped down,
// and a few of them are him.
export function sound() {
  const kit=hire('staff-sound','The sound engineer')
  const {b,bone,wear,lathe,tube,ring,strand,front}=kit
  const coat='#8d8ba3', mask='#453f5c', pale='#f3ead8', hoodie='#2f8f86', tape='#ffe14d', cans='#ff4b65', jeans='#4a5488'
  const pelt={...fur,clump:.004,k:.03}
  const strip={skin:'tape',detail:'none',fuzz:0,rough:.4,k:.003}
  bone('body')
  wear({...cloth,skin:'hoodie',fuzz:.5,k:.02},()=>{
    lathe([[.5,.42,.36],[.56,.5,.43],[.7,.52,.45,.01],[.84,.49,.4,.006],[.96,.43,.33],[1.03,.33,.27]],hoodie)
    b(0,.64,.21,.3,.17,.12,tint(hoodie,.07),false,0,0,'soft')
  })
  wear({...cloth,skin:'hem'},()=>ring(.505,.43,.37,.024,shade(hoodie,.25)))
  wear({...cloth,skin:'hood',fuzz:.5,k:.03},()=>{ring(1.03,.36,.33,.05,hoodie,{tilt:.05,z:-.02}); b(0,1.0,-.2,.32,.2,.14,hoodie)})
  wear({...enamel,skin:'cords',rough:.6},()=>{for(const s of sides)tube([[.06*s,1.0,.17,.011],[.065*s,.92,.21,.011],[.06*s,.85-.02*s,.225,.015]],cream,.03)})
  // The tail has a beat of its own: four bands to the bar.
  wear({...pelt,skin:'tail',flow:[0,.3,-1]},()=>tube([[0,.5,-.17,.075],[.04,.42,-.3,.1],[.14,.42,-.43,.115],[.25,.54,-.5,.11],[.31,.69,-.5,.085],[.33,.8,-.47,.03]],
    t=>t>.9||Math.floor(t*8.6)%2===1?mask:coat,.022))
  // Headphones, round the neck between songs and also during them.
  wear({detail:'gloss',fuzz:0,rough:.25,skin:'cans',k:.008},()=>{
    tube([[-.19,1.02,.1,.022],[-.23,1.08,-.06,.022],[-.14,1.12,-.2,.022],[0,1.13,-.235,.022],[.14,1.12,-.2,.022],[.23,1.08,-.06,.022],[.19,1.02,.1,.022]],'#2a2138',.035)
    for(const s of sides) {
      b(.175*s,.965,.17,.08,.155,.155,cans,false,.15*s,-.9*s,'tube')
      b(.19*s,.965,.2,.05,.1,.1,'#2a2138',false,.15*s,-.9*s,'oval')
    }
  })
  wear({...pelt,skin:'neck'},()=>tube([[0,1.0,-.01,.13],[0,1.2,0,.14]],coat,.04))

  bone('head',0,1.08)
  wear({...pelt,skin:'face',k:.035},()=>{
    b(0,1.335,-.02,.5,.4,.42,coat)
    b(0,1.24,.03,.54,.24,.36,coat)
    b(0,1.17,0,.34,.14,.3,coat)
    b(0,1.235,.17,.22,.16,.2,pale)
    for(const s of sides) {
      strand([.17*s,1.28,.02],[.34*s,1.2,-.02],.17,.14,coat)
      // The mask first, then the brow that makes it friendly.
      b(.135*s,1.315,.13,.25,.16,.3,mask,false,-.38*s,0,'oval',{paint:true,feather:.012})
      b(.13*s,1.43,.13,.2,.055,.24,pale,false,-.22*s,0,'oval',{paint:true,feather:.012})
      b(.24*s,1.2,.06,.17,.1,.24,pale,false,.3*s,0,'oval',{paint:true,feather:.018})
    }
    b(0,1.42,.17,.055,.2,.2,mask,false,0,0,'oval',{paint:true,feather:.012})
    b(0,1.225,.2,.24,.17,.25,pale,false,0,0,'oval',{paint:true,feather:.012})
    for(const s of sides) {
      strand([.17*s,1.46,-.04],[.245*s,1.65,-.05],.15,.075,coat)
      strand([.18*s,1.48,-.015],[.236*s,1.6,-.022],.085,.05,pale)
    }
  })
  const face=kit.eyes({x:.122,y:1.325,w:.142,h:.166,iris:'#4f8f5a',ray:'#b4e08a',turn:.36,lid:mask,lash:'#1d1830',browY:.02})
  wear({...enamel,skin:'nose',k:.012},()=>{b(0,1.275,.262,.085,.06,.055,'#241c30'); b(0,1.258,.262,.04,.04,.04,'#241c30')})
  kit.grin({y:1.198,w:.135,h:.045,rise:.022,lean:-.05})
  // He went to hold an ear down for a second.
  wear(strip,()=>{
    tube([[-.165,1.585,.012,.02],[-.215,1.585,.03,.022],[-.27,1.565,.0,.02]],tape,.03)
    b(-.205,1.53,.022,.13,.036,.05,tape,false,.5,0,'soft')
  })
  kit.lids(face)

  limbs(kit,{
    leg:s=>{
      kit.leg(s,{color:jeans,thigh:.18,knee:.145,calf:.145,hem:.14,low:.12,fold:false,boots:{color:'#e8405a',sole:cream,shaft:.08,fat:1.18}})
      if(s>0)wear(strip,()=>{for(const [y,t] of [[.21,.3],[.285,-.25],[.36,.28]])ring(y,.168,.172,.021,tape,{x:.105,z:-.005,tilt:t*.6,roll:t*.35,step:.035})})
    },
    arm:s=>{
      const held=s>0
      const at=kit.sleeve(s,{color:hoodie,cuff:shade(hoodie,.25),hand:mask,r:.068,look:{...cloth,fuzz:.5},elbow:held?[.37,.78,.05]:[.36,.78,.0],wrist:held?[.33,.86,.25]:[.4,.62,.06],reach:held?1:0})
      if(held) {
        // The roll that ran out, still on the job as a bracelet.
        const [x,y,z]=[.345,.845,.2]
        wear({...strip,skin:'roll',rough:.5},()=>tube(Array.from({length:11},(_,i)=>{const a=i*Math.PI/5; return [x+.088*Math.cos(a),y+.088*Math.sin(a),z+.02*Math.cos(a),.02]}),'#d9b98a',.03))
        wear(strip,()=>tube([[at[0]-.02,at[1]+.04,at[2]+.03,.018],[at[0]-.05,at[1]+.0,at[2]+.07,.018],[at[0]-.045,at[1]-.1,at[2]+.08,.018],[at[0]-.02,at[1]-.17,at[2]+.06,.016]],tape,.025))
      } else wear(strip,()=>{for(const [t,r] of [[.25,.08],[.7,.074]]) {
        const p=[-.365-.035*t,.76-.13*t,.0+.055*t]
        b(...p,.05,2*r,2*r,tape,false,Math.PI/2+.3*(t<.5?1:-1),0,'tube')
      }})
    }
  })
  return kit.actor
}

// Brandy Library's table for two, with both stools on the same side. A round
// top on a brass pedestal, one candle and two mugs that touch.
export const tableTwo=()=>prop('table-two',2600,({b,post,span,rope})=>{
  const wood={skin:'top',rough:.35,k:.008}, brass={skin:'brass',detail:'metal',rough:.28,k:.01}, oxblood='#8a2540'
  post(0,.655,0,.05,.42,'#9b5031',wood)
  post(0,.69,0,.018,.385,'#b9683c',{...wood,skin:'inlay'})
  post(0,.663,0,.03,.436,'#e2a13c',{...brass,skin:'edge',k:.004})
  post(0,.06,0,.6,.04,'#c98a35',brass)
  post(0,.3,0,.07,.062,'#e2a13c',brass)
  post(0,0,0,.05,.21,'#c98a35',brass)
  post(0,.035,0,.05,.12,'#e2a13c',brass)
  // The candle has been burning since a quarter past seven.
  post(0,.7,-.13,.02,.075,'#e2a13c',{...brass,skin:'dish'})
  post(0,.71,-.13,.12,.034,'#fff4dc',{skin:'wax',rough:.5,k:.012})
  b(.026,.755,-.105,.022,.07,.022,'#fff4dc',false,0,0,'oval',{skin:'wax',k:.012})
  b(0,.862,-.13,.036,.07,.036,'#ffd27a',true,0,0,'oval',{skin:null})
  // Two mugs, close enough to be holding handles.
  for(const [x,color,rim] of [[-.085,'#c73359','#ffe29c'],[.085,'#2b8261','#ffe29c']]) {
    const mug={skin:'mug'+x,detail:'gloss',rough:.2,k:.006}
    post(x,.706,.14,.1,.056,color,mug)
    post(x,.79,.14,.018,.058,rim,mug)
    b(x,.812,.14,.086,.05,.086,'#fff6ee',false,0,0,'oval',{skin:'foam'+x,rough:.8})
    const s=Math.sign(x)
    rope([[x+.05*s,.775,.14],[x+.088*s,.77,.15],[x+.09*s,.735,.152],[x+.05*s,.728,.14]],.012,color,mug)
  }
  // A folded card. Both names are on it, on the same side.
  span([.24,.7,.03],[.26,.775,0],.12,.014,'#fff4dc','box',{skin:null,rough:.7})
  for(const s of sides) {
    const x=.235*s, z=.62, seat={skin:'seat'+s,detail:'leather',rough:.42,k:.02}
    b(x,.475,z,.36,.1,.36,oxblood,false,0,0,'oval',seat)
    post(x,.435,z,.045,.165,oxblood,seat)
    post(x,.428,z,.022,.174,'#e2a13c',{...brass,skin:'band'+s})
    b(x,.523,z,.034,.02,.034,'#e2a13c',false,0,0,'oval',{skin:null,detail:'metal',rough:.3})
    for(let i=0;i<4;i++) {
      const a=Math.PI/4+i*Math.PI/2
      span([x+.09*Math.cos(a),.43,z+.09*Math.sin(a)],[x+.145*Math.cos(a),.0,z+.145*Math.sin(a)],.034,.034,'#6e372f','tube',{skin:'legs'+s,rough:.5,k:.006})
    }
  }
})
