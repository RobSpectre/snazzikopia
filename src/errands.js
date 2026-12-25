// What Snazzica is sent to look for, sculpted as one piece. Metres, facing +Z
// like everything in props.js. Source/Snazzikopia/SnazEvening.cpp puts it out
// while somebody is waiting for it, and nowhere else.
import {prop,felt,metal} from './props.js'

const fur={k:.03,fuzz:.55,rough:.88,detail:'fur'}, crisp={skin:null}, gloss={skin:null,detail:'gloss',rough:.16}
const sides=[-1,1]

// Carmen's day manager. He has a badge and a mug, and he is on his break.
function manager({b,span,post,rope}) {
  const warm='#f0913f', stripe='#c7602a', cream='#fff0dc', ink='#2b1f33', lid='#df7f33'
  const coat={...fur,skin:'cat'}
  // A cat who has settled in. Wide at the bottom, upright at the top.
  b(0,.15,-.05,.4,.3,.38,warm,false,0,0,'oval',coat)
  b(0,.28,-.02,.29,.34,.27,warm,false,0,0,'oval',coat)
  for(const i of sides) {
    b(i*.14,.12,.03,.17,.23,.29,warm,false,0,i*.2,'oval',{...coat,k:.022})
    b(i*.155,.035,.16,.09,.07,.14,cream,false,0,i*.25,'oval',{...coat,k:.016})
    span([i*.06,.27,.1],[i*.055,.045,.165],.085,.09,warm,'tube',{...coat,k:.02})
    b(i*.055,.035,.185,.085,.07,.11,cream,false,0,0,'oval',{...coat,k:.014})
  }
  b(0,.25,.105,.17,.23,.09,cream,false,0,0,'oval',{...coat,k:.03})
  for(const [y,z,w] of [[.31,-.13,.22],[.22,-.2,.28],[.12,-.225,.3]])b(0,y,z,w,.04,.09,stripe,false,0,0,'oval',{skin:'cat',paint:true,feather:.014})
  rope([[.1,.08,-.22],[.25,.06,-.17],[.32,.055,-.02],[.29,.05,.13],[.2,.05,.25],[.09,.05,.29]],.038,[warm,stripe,warm,stripe,warm,cream],{...coat,skin:'tail',k:.018})
  // The head, a little to one side. He has heard this before.
  const y=.55
  b(0,y,.03,.37,.29,.3,warm,false,.07,0,'oval',{...coat,skin:'head'})
  for(const i of sides) {
    span([i*.105,y+.085+i*.008,.02],[i*.155,y+.215+i*.012,.005],.115,.13,warm,'cone',{...coat,skin:'head',k:.02})
    span([i*.112,y+.1+i*.008,.052],[i*.15,y+.185+i*.012,.035],.05,.066,'#ffb7a0','cone',{...coat,skin:'ear'+i,k:.008})
    b(i*.045,y-.062,.17,.105,.085,.08,cream,false,0,0,'oval',{...coat,skin:'head',k:.016})
    b(i*.14,y-.045,.09,.07,.02,.09,stripe,false,i*.2,0,'oval',{skin:'head',paint:true,feather:.01})
    // Looking at her, under protest.
    b(i*.085,y+.015,.155,.075,.075,.05,'#c8e08a',false,0,i*.38,'oval',gloss)
    b(i*.08,y+.006,.18,.032,.05,.022,ink,false,0,i*.38,'oval',gloss)
    b(i*.088,y+.042,.158,.09,.05,.062,lid,false,i*-.12,i*.38,'oval',{skin:'lid',k:.004})
    for(const t of [-.018,.014])span([i*.085,y-.06+t*.4,.19],[i*.235,y-.055+t*2.2,.15],.006,.006,cream,'tube',crisp)
  }
  for(const [x,w] of [[-.05,.026],[0,.032],[.05,.026]])b(x,y+.115,.1,w,.075,.09,stripe,false,0,0,'oval',{skin:'head',paint:true,feather:.008})
  b(0,y-.028,.21,.04,.026,.024,'#e2607c',false,0,0,'oval',gloss)
  // A tie, since it is a respectable shop, and the badge.
  b(0,.4,.045,.25,.05,.23,'#2f9e8f',false,.0,0,'oval',{...felt,skin:'collar',k:.01})
  span([0,.385,.155],[.004,.235,.163],.03,.075,'#2f9e8f','lock',{...felt,skin:'tie',k:.008})
  b(0,.39,.16,.055,.045,.035,'#238074',false,0,0,'oval',{...felt,skin:'knot',k:.006})
  b(-.08,.3,.138,.095,.055,.016,'#fff6e0',false,.05,-.25,'soft',{skin:null,...metal,rough:.4})
  for(const t of [.012,-.01])b(-.082,.3+t,.148,.062,.009,.006,t>0?'#e2557a':ink,false,.05,-.25,'soft',crisp)
  // Coffee. A dollar, unless you are management.
  post(-.27,0,.16,.13,.058,'#fff1dc',{skin:'mug',detail:'gloss',rough:.2,k:.006})
  post(-.27,.127,.16,.006,.046,'#6b3f2c',crisp)
  rope([[-.325,.105,.17],[-.375,.095,.18],[-.375,.045,.18],[-.325,.03,.17]],.012,'#fff1dc',{skin:'handle',detail:'gloss',rough:.2,k:.006})
  b(-.27,.065,.215,.06,.05,.012,'#e2557a',false,0,0,'oval',crisp)
}

export const errandRigs=()=>[prop('day-manager',1600,manager)]
