// The waterfront's own sculpts: three bears who came for the swim, two seals,
// a ferry and the smallest tree in the trade. Metres, facing +Z like
// everything in props.js. shorePropRigs() are moved by FSnazShore in
// SnazMotion.cpp, placedShore() lie where src/world puts them.
import {prop,cold,metal,satin} from './props.js'

const up=Math.PI/2, turn=2*Math.PI, sides=[-1,1], crisp={skin:null}, gloss={skin:null,detail:'gloss',rough:.16}
const coal='#25202f', snow='#f4f2ff', steel='#c4d0e4', brass='#ffc251'
const white='#fff7ea', shade='#eadfe0', paw='#4a4058'
const plush={k:.05,fuzz:.85,rough:.9}

// ---- Coney Island

// Everything two bears have in common. The head sits at `at`, turned by yaw
// and tipped by tilt, so that everybody can look at somebody else.
function bearHead({b,span},[x,y,z],{yaw=0,tilt=0,cap,band,eyes='open',mouth='smile'}) {
  const c=Math.cos(yaw), s=Math.sin(yaw), ct=Math.cos(tilt), st=Math.sin(tilt)
  const at=(u,v,w)=>{const h=v*ct-w*st, d=v*st+w*ct; return [x+u*c+d*s,y+h,z-u*s+d*c]}
  const o={...plush,skin:'fur'}
  const blob=(p,size,color,opts,more=0)=>b(...at(...p),...size,color,false,more,yaw,'oval',opts)
  blob([0,0,0],[.47,.42,.44],white,o)
  for(const i of sides)blob([i*.15,-.075,.09],[.2,.19,.2],white,o)
  // A long Roman nose, because this is a bear and not a bun.
  span(at(0,-.045,.13),at(0,-.075,.335),.2,.23,white,'soft',{...o,k:.06})
  blob([0,-.035,.365],[.13,.095,.075],coal,gloss)
  // Very pleased with how the queue is moving.
  if(mouth==='smile')for(const i of sides) {
    span(at(0,-.148,.322),at(i*.075,-.138,.3),.026,.03,'#6d2740','soft',crisp)
    span(at(i*.07,-.14,.302),at(i*.125,-.095,.262),.024,.03,'#6d2740','lock',crisp)
  }
  if(mouth==='brr') {
    // Every tooth is chattering.
    blob([0,-.142,.3],[.2,.085,.09],'#6d2740',{skin:null,rough:.6})
    for(let i=-2;i<=2;i++)blob([i*.034,-.128,.338-.008*i*i],[.031,.034,.02],'#fffdf4',{skin:null,rough:.3})
    for(let i=-1.5;i<=1.5;i++)blob([i*.036,-.158,.334-.008*i*i],[.03,.026,.02],'#fffdf4',{skin:null,rough:.3})
  }
  for(const i of sides) {
    if(eyes==='shut') span(at(i*.065,.068,.205),at(i*.15,.05,.178),.022,.03,coal,'lock',crisp)
    else {
      const wide=eyes==='wide'
      blob([i*.103,.055,.178],[wide?.105:.085,wide?.12:.09,.06],'#fffdf4',gloss)
      blob([i*.098,wide?.05:.045,.203],[.052,wide?.056:.06,.03],coal,gloss)
      blob([i*.098-.012,wide?.066:.062,.217],[.018,.02,.01],'#fff6de',crisp)
      // One lid says he has all day.
      if(eyes==='smug')blob([i*.103,.095,.182],[.105,.055,.075],'#e6d6d2',{skin:null,fuzz:.4})
      else span(at(i*.045,.142,.185),at(i*.155,wide?.125:.14,.158),.022,.036,'#8d7f96','lock',crisp)
    }
    blob([i*.185,-.045,.15],[.1,.07,.07],'#ffb3b3',{skin:'fur',paint:true,feather:.024})
  }
  // The cap. The ears have been folded away and are not happy about it.
  const rubber={skin:'cap',k:.02,rough:.3,detail:'gloss'}
  blob([0,.085,-.035],[.505,.37,.475],cap,rubber)
  for(const i of sides)blob([i*.19,.205,-.02],[.14,.13,.11],cap,{...rubber,k:.03})
  blob([0,-.005,-.03],[.6,.075,.6],band,{skin:'cap',paint:true,feather:.004})
  return at
}
// A pear on two short legs.
function bearBody({b,span},{lean=0,feet=[[-.17,.02],[.17,.02]],suit,stripe}) {
  const o={...plush,skin:'fur'}
  b(0,.56,-.02-lean*.2,.72,.66,.66,white,false,0,0,'oval',o)
  b(0,.9,-.02-lean*.55,.55,.5,.5,white,false,0,0,'oval',o)
  b(0,.62,-.36-lean*.2,.15,.14,.14,white,false,0,0,'oval',o)
  if(suit) {
    b(0,.72,-.02-lean*.3,.8,.5,.76,suit,false,0,0,'soft',{skin:'fur',paint:true,feather:.006})
    for(const y of [.55,.68,.81,.93])b(0,y,-.02-lean*.3,.9,.052,.9,stripe,false,0,0,'soft',{skin:'fur',paint:true,feather:.004})
  }
  for(const [x,z] of feet) {
    span([x*.95,.36,-.02],[x,.13,z],.27,.27,white,'soft',o)
    b(x,.075,z+.06,.22,.15,.31,white,false,0,0,'oval',{...o,skin:'foot'+x,k:.03})
    for(const u of [-.062,0,.062])b(x+u,.06,z+.2,.045,.05,.05,paw,false,0,0,'oval',{skin:'foot'+x,k:.008,rough:.5})
  }
}
const arm=({b,span},i,shoulder,elbow,hand,palm)=>{
  const o={...plush,skin:'arm'+i,k:.04}
  span(shoulder,elbow,.2,.2,white,'soft',o)
  span(elbow,hand,.17,.17,white,'soft',o)
  b(...hand,.18,.17,.17,white,false,0,0,'oval',o)
  if(palm)b(hand[0]+palm[0]*.075,hand[1]+palm[1]*.075,hand[2]+palm[2]*.075,.09,.09,.09,paw,false,0,0,'oval',{skin:'arm'+i,k:.01,rough:.6})
}

// First in line. One toe has been in and is not going back.
function toe(rig) {
  const {b,span,rope}=rig, yellow='#ffcf3f'
  bearBody(rig,{lean:.22,feet:[[-.16,-.08]],suit:'#2f4b8f',stripe:'#fff1dc'})
  const o={...plush,skin:'fur'}
  // The brave leg, as far from the rest of him as it goes.
  span([.17,.4,.05],[.2,.36,.38],.25,.25,white,'soft',o)
  span([.2,.36,.36],[.2,.4,.62],.2,.2,white,'soft',{...o,skin:'fur'})
  b(.2,.45,.68,.21,.27,.15,white,false,0,0,'oval',{...o,skin:'toe',k:.03})
  for(const u of [-.066,0,.066])span([.2+u,.55,.69],[.2+u*1.5,.605,.71],.05,.05,paw,'oval',{skin:'toe',k:.008,rough:.5})
  // The ring came with a head of its own, which is looking forward to this.
  const ring={skin:'ring',k:.03,rough:.28,detail:'gloss'}
  rope(Array.from({length:17},(_,i)=>{const a=i*turn/16; return [.44*Math.sin(a),.62+.03*Math.cos(a),-.06+.41*Math.cos(a)]}),.105,yellow,ring)
  span([-.2,.68,.36],[-.24,.86,.42],.13,.13,yellow,'tube',ring)
  b(-.245,.93,.43,.2,.19,.2,yellow,false,0,0,'oval',ring)
  span([-.25,.92,.5],[-.265,.905,.6],.05,.1,'#ff8a3c','soft',{skin:null,rough:.35})
  for(const i of sides)b(-.247+i*.066,.965,.5-.02*i,.032,.042,.024,coal,false,0,0,'oval',gloss)
  arm(rig,-1,[-.23,1.02,-.12],[-.45,1.08,.02],[-.3,1.21,.24],[.4,.3,.6])
  arm(rig,1,[.23,1.02,-.12],[.45,1.1,.0],[.32,1.24,.22],[-.4,.3,.6])
  const at=bearHead(rig,[0,1.33,-.16],{yaw:.12,tilt:.1,cap:'#e8435f',band:'#fff1dc',eyes:'wide',mouth:'brr'})
  // Rubber flowers. The cap was his grandmother's.
  for(const [u,w,c] of [[-.13,.1,'#ffe29c'],[.09,.12,'#ffb6cf'],[-.02,-.07,'#ffe29c'],[.17,-.03,'#8fe6dd'],[-.17,-.08,'#ffb6cf']]) {
    const top=.085+.187*Math.sqrt(1-(u/.2525)**2-((w+.035)/.2375)**2), bloom={skin:'bloom'+u,k:.01,rough:.4}
    for(let n=0;n<5;n++){const a=n*turn/5; b(...at(u+.036*Math.cos(a),top-.004-u*.6*Math.cos(a)*.036,w+.036*Math.sin(a)),.056,.034,.056,c,false,0,0,'oval',bloom)}
    b(...at(u,top+.012,w),.036,.028,.036,'#ff8a3c',false,0,0,'oval',{...bloom,k:.004})
  }
}

// Second in line, and delighted to stay there. After you.
function host(rig) {
  const {b,span,rope}=rig
  bearBody(rig,{lean:-.05,feet:[[-.18,.03],[.18,-.02]],suit:'#d4543f',stripe:'#ffd98a'})
  // A sweep of the arm towards the water.
  arm(rig,1,[.23,1.02,0],[.5,.9,.17],[.74,.86,.36],[.2,.9,.3])
  for(const u of [-.05,0,.05])b(.8+u*.4,.88,.43+u,.05,.05,.05,paw,false,0,0,'oval',{skin:'arm1',k:.01,rough:.5})
  // The other one holds the time.
  arm(rig,-1,[-.23,1.02,.02],[-.42,.9,.16],[-.33,1.03,.36],[0,.3,.7])
  span([-.33,1.12,.42],[-.33,1.12,.475],.19,.19,brass,'tube',{skin:'watch',k:.008,...metal})
  span([-.33,1.12,.45],[-.33,1.12,.487],.15,.15,'#fffaf0','tube',crisp)
  span([-.33,1.12,.488],[-.33,1.175,.488],.014,.012,coal,'tube',crisp)
  span([-.33,1.12,.488],[-.295,1.1,.488],.014,.012,'#e2333f','tube',crisp)
  b(-.33,1.228,.447,.04,.05,.04,brass,false,0,0,'soft',crisp)
  rope(Array.from({length:9},(_,i)=>{const f=i/8; return [-.2-.13*f,1.13-.16*Math.sin(f*Math.PI)+.05*f,.2+.22*f]}),.012,'#2c7f86',crisp)
  const at=bearHead(rig,[.02,1.35,.06],{yaw:.42,tilt:-.03,cap:'#1d9d9a',band:'#fff1dc',eyes:'smug',mouth:'smile'})
  // One racing stripe, and goggles that have never been wet.
  for(let i=0;i<5;i++)b(...at(0,.262-.016*(i-2)**2*.6,.16-i*.085),.075,.05,.12,'#fff1dc',false,0,.42,'oval',{skin:'cap',paint:true,feather:.004})
  for(const i of sides) {
    span(at(i*.085,.19,.165),at(i*.09,.197,.222),.13,.125,'#ffb03a','tube',{skin:'goggles',k:.012,rough:.35})
    span(at(i*.089,.194,.2),at(i*.092,.199,.232),.095,.09,'#7fd9ff','tube',gloss)
  }
  span(at(-.05,.19,.2),at(.05,.19,.2),.03,.03,'#ffb03a','tube',{skin:'goggles',k:.012,rough:.35})
}

// Third in line. Has remembered something at home.
function towel(rig) {
  const {b,span,post}=rig, cloth={skin:'towel',k:.045,fuzz:.75,rough:.95}, stripe={skin:'towel',paint:true,feather:.006}
  const coral='#ff7f6b', cream='#fff4df'
  for(const i of sides) {
    // Flippers, already on. It had seemed like a good idea.
    span([i*.16,.3,0],[i*.17,.1,.04],.25,.25,white,'soft',{...plush,skin:'fur'})
    span([i*.17,.05,.04],[i*.245,.03,.42],.045,.3,'#2f8fd0','soft',{skin:'flip'+i,k:.03,rough:.35})
    b(i*.17,.08,.05,.23,.15,.26,'#2f8fd0',false,0,i*.2,'oval',{skin:'flip'+i,k:.03,rough:.35})
    for(const u of [-.07,.03])span([i*(.2+u),.057,.15],[i*(.25+u*1.7),.048,.4],.02,.03,'#8fd3ff','soft',{skin:'flip'+i,k:.01,rough:.35})
  }
  b(0,.56,-.02,.74,.72,.68,coral,false,0,0,'oval',cloth)
  b(0,.88,-.01,.66,.5,.56,coral,false,0,0,'oval',cloth)
  b(0,1.08,-.03,.5,.24,.44,coral,false,0,0,'oval',cloth)
  for(const y of [.36,.56,.76,.96])b(0,y,-.02,.95,.075,.95,cream,false,0,0,'soft',stripe)
  // One end is thrown over the shoulder and both are held shut from inside.
  span([-.2,1.08,.16],[.2,.74,.33],.09,.3,coral,'soft',cloth)
  span([.2,.8,.32],[.27,.42,.34],.07,.26,coral,'soft',cloth)
  // Two paws came out for the cocoa and for nothing else.
  for(const i of sides)b(i*.09-.02,.93,.37,.14,.13,.13,white,false,0,0,'oval',{...plush,skin:'paw'+i})
  post(-.02,.89,.42,.17,.07,'#2c7f86',{skin:'mug',k:.008,rough:.35})
  b(-.02,1.055,.42,.115,.02,.115,'#7a4a38',false,0,0,'oval',crisp)
  for(const [u,w] of [[-.045,.4],[.01,.435]])b(u,1.068,w,.045,.03,.045,snow,false,0,0,'oval',crisp)
  bearHead(rig,[0,1.25,.0],{yaw:-.5,tilt:.12,cap:'#ffc23d',band:'#7b3f98',eyes:'open',mouth:'brr'})
}

// Already in. Has been in all morning.
function duck({b,span}) {
  const yellow='#ffd23f', o={skin:'duck',k:.03,rough:.25,detail:'gloss'}
  b(0,.07,0,.21,.15,.27,yellow,false,0,0,'oval',o)
  span([0,.1,-.1],[0,.17,-.17],.06,.09,yellow,'cone',o)
  for(const i of sides)b(i*.095,.09,-.015,.05,.09,.16,'#ffbf2a',false,0,-i*.12,'oval',{...o,k:.015})
  b(0,.205,.06,.155,.145,.15,yellow,false,0,0,'oval',o)
  span([0,.195,.12],[0,.188,.185],.032,.075,'#ff7a33','soft',{skin:null,rough:.3})
  for(const i of sides) {
    b(i*.048,.228,.118,.026,.034,.02,coal,false,0,i*.4,'oval',gloss)
    b(i*.045,.238,.129,.009,.011,.006,'#fffdf4',true,0,0,'oval',crisp)
  }
  // It has a cap too. It is the only one here who needs it.
  b(0,.25,.045,.165,.085,.15,'#e8435f',false,0,0,'oval',{skin:'cap',k:.01,rough:.3})
}

// Two rings of air, four hundred cubes of ice and one inch of ambition.
function pool({b,span,rope}) {
  const tube=(y,r,R,colors)=>rope(Array.from({length:25},(_,i)=>{const a=i*turn/24; return [R*Math.cos(a),y,R*Math.sin(a)]}),r,colors,{skin:'ring'+y,k:.03,rough:.26,detail:'gloss'})
  tube(.1,.105,.98,['#ff6f9f','#ff6f9f','#ff6f9f','#fff3e2','#fff3e2','#fff3e2'])
  tube(.265,.095,.98,['#fff3e2','#fff3e2','#fff3e2','#46c8d8','#46c8d8','#46c8d8'])
  b(0,.2,0,1.86,.04,1.86,'#5fc4ea',false,0,0,'oval',{skin:'water',rough:.12,detail:'gloss'})
  b(0,.215,0,1.5,.03,1.5,'#8fe0f6',false,0,0,'oval',{skin:'water',k:.04,rough:.12,detail:'gloss'})
  for(const [x,z,s,r] of [[-.5,.28,.24,.4],[-.28,-.42,.28,1.1],[.42,-.36,.22,.2],[.5,.32,.25,.8],[.02,.55,.19,.5],[-.66,-.12,.18,1.3],[.12,-.68,.18,.1]])
    b(x,.25,z,s,s*.62,s*.8,'#e6f8ff',false,.14*Math.sin(x*9),r,'soft',{skin:null,rough:.1,detail:'gloss'})
}

// ---- The harbour

const hide='#7287a8', belly='#d8dfec', dark='#4c5a78'
function seal(rig,pose) {
  const {b,span}=rig, o={skin:'seal',k:.06,fuzz:.25,rough:.42}
  // Tail in the air, chest out.
  span([0,.2,-.05],[0,.23,-.5],.34,.4,hide,'soft',o)
  span([0,.22,-.45],[0,.3,-.78],.2,.25,hide,'soft',o)
  for(const i of sides)span([i*.04,.3,-.76],[i*.2,.42,-1],.06,.17,dark,'soft',{...o,skin:'tail'+i,k:.03})
  b(0,.27,.02,.5,.46,.5,hide,false,0,0,'oval',o)
  span([0,.34,.05],[0,.72,.13],.38,.38,hide,'soft',o)
  b(0,.42,.2,.33,.5,.22,belly,false,0,0,'oval',{skin:'seal',paint:true,feather:.05})
  const y=pose==='rest'?.84:.88, z=pose==='rest'?.17:.14
  b(0,y,z,.38,.35,.36,hide,false,0,0,'oval',o)
  for(const [u,v,w,s] of [[-.2,.4,-.13,.1],[.16,.46,-.17,.12],[.05,.42,-.4,.1],[-.12,.36,-.42,.08],[-.13,y+.12,.02,.07],[.1,y+.15,.04,.06]])
    b(u,v,w,s,s,s,dark,false,0,0,'oval',{skin:'seal',paint:true,feather:.02})
  for(const i of sides) {
    b(i*.062,y-.065,z+.165,.135,.115,.12,belly,false,0,0,'oval',{...o,k:.02})
    b(i*.1,y+.045,z+.135,.092,.112,.07,coal,false,0,i*.45,'oval',gloss)
    b(i*.096-.014,y+.075,z+.168,.028,.03,.014,'#fffdf4',true,0,0,'oval',crisp)
    for(const n of [0,1])span([i*.09,y-.06-n*.03,z+.2],[i*.245,y-.045-n*.055,z+.17],.01,.01,'#fffaf0','tube',crisp)
    b(i*.155,y-.045,z+.11,.08,.055,.06,'#ff9fae',false,0,0,'oval',{skin:'seal',paint:true,feather:.018})
    const f={skin:'fin'+i,k:.03,fuzz:.15,rough:.42}
    // Elbows out for the applause.
    const [p,q,r]=pose==='rest'?[[i*.2,.4,.1],[i*.34,.16,.2],[i*.44,.045,.32]]:
      pose==='open'?[[i*.18,.56,.14],[i*.4,.6,.26],[i*.5,.72,.42]]:[[i*.18,.56,.14],[i*.27,.55,.34],[i*.045,.62,.47]]
    span(p,q,.13,.16,hide,'soft',f)
    span(q,r,.08,.19,dark,'soft',f)
  }
  b(0,y-.018,z+.235,.075,.052,.05,coal,false,0,0,'oval',gloss)
  if(pose!=='rest')b(0,y-.135,z+.19,.11,.08,.07,'#8e2b49',false,0,0,'oval',{skin:null,rough:.5})
}
function floe({b,span,post}) {
  const ice={skin:'ice',k:.1,rough:.25}, top={skin:'ice',k:.08,rough:.85,fuzz:.3}
  for(const [x,z,w,d,r] of [[-.35,.05,1.9,1.5,.3],[.55,-.08,1.7,1.35,-.35],[.1,.3,1.5,1.2,.9]]) {
    b(x,-.02,z,w,.36,d,'#a4d3ee',false,0,r,'soft',ice)
    b(x,.12,z,w*.92,.16,d*.92,snow,false,0,r,'soft',top)
  }
  for(const [x,z,w] of [[-1.05,-.3,.5],[1.1,-.35,.55],[.15,-.6,.6]])b(x,.2,z,w,.2,w*.7,snow,false,0,.4,'oval',{...cold,skin:'ice',k:.08})
  // Payment in advance.
  const pail={skin:'pail',k:.008,...metal}
  post(1.12,.16,-.3,.27,.14,steel,pail)
  post(1.12,.4,-.3,.035,.155,'#e2435a',pail)
  for(const [x,z,r,c] of [[1.07,-.33,.3,'#6fb0d8'],[1.17,-.27,-.35,'#8cc6e6'],[1.12,-.34,.05,'#5c9cc8']]) {
    span([x,.4,z],[x-r*.2,.6,z],.07,.05,c,'soft',{skin:'fish'+x,k:.012,rough:.25})
    for(const i of sides)span([x-r*.2,.59,z],[x-r*.2+i*.055,.68,z],.05,.02,c,'lock',{skin:'fish'+x,k:.01,rough:.25})
  }
}

// Fat, orange and never in a hurry. Bow at +Z, waterline at zero.
function ferryHull({b,span,rope}) {
  const orange='#f57f33', deep='#d9612a', boot='#b83a3f', tyre='#2b2740'
  const o={skin:'hull',k:.16,rough:.34,detail:'gloss'}, paint={skin:'hull',paint:true,feather:.006}
  b(0,.42,-.35,2.42,1.3,4.5,orange,false,0,0,'soft',o)
  b(0,.5,1.35,2.18,1.18,2.5,orange,false,0,0,'oval',o)
  b(0,.82,1.75,1.75,.62,2.1,orange,false,0,0,'oval',{...o,k:.2})
  b(0,.0,0,3.4,.44,7,boot,false,0,0,'box',paint)
  b(0,.25,0,3.4,.07,7,'#fff4e0',false,0,0,'box',paint)
  // The rub rail, all the way round, and the deck inside it.
  const edge=[]
  for(let i=0;i<=28;i++) {
    const a=i*turn/28, c=Math.cos(a), s=Math.sin(a)
    edge.push([1.22*Math.sign(c)*Math.abs(c)**.55,1.02+.13*Math.max(0,s)**3,s>0?.2+2.58*s**.9:.2-2.72*Math.abs(s)**.42])
  }
  rope(edge,.085,'#fff4e0',{skin:'rail',k:.05,rough:.5})
  b(0,1.02,-.3,2.3,.1,4.7,'#e0a26a',false,0,0,'soft',{skin:'deck',k:.03,rough:.7})
  b(0,1.1,1.45,1.8,.13,2.1,'#e0a26a',false,0,0,'oval',{skin:'deck',k:.06,rough:.7})
  for(const i of sides) {
    // Old tyres. Tribeca parks by ear.
    for(const z of [-2,-.85,.3,1.35]) {
      const x=i*(z>1?1.13:1.27)
      span([x-i*.09,.56,z],[x+i*.05,.56,z],.52,.52,tyre,'tube',{skin:'tyre'+i+z,k:.02,rough:.85})
      span([x+i*.02,.56,z],[x+i*.062,.56,z],.24,.24,deep,'tube',{skin:null,rough:.6})
    }
    // Two sleepy lamps for eyes. It is that kind of boat.
    b(i*.53,.8,2.47,.44,.45,.32,'#fffaf0',false,0,i*.24,'oval',gloss)
    b(i*.52,.77,2.6,.23,.27,.12,coal,false,0,i*.24,'oval',gloss)
    b(i*.52-.05,.85,2.655,.075,.08,.03,'#fff6de',true,0,0,'oval',crisp)
    b(i*.53,.985,2.46,.49,.16,.37,deep,false,i*-.2,i*.24,'oval',{skin:null,rough:.34,detail:'gloss'})
    // An anchor nobody has needed yet.
    span([i*1.02,.62,1.98],[i*1.05,.34,1.96],.06,.06,steel,'tube',{skin:'anchor'+i,k:.02,...metal})
    for(const s of sides)span([i*1.05,.34,1.96],[i*1.03,.45,1.96+s*.15],.05,.06,steel,'lock',{skin:'anchor'+i,k:.02,...metal})
  }
  // The wreath hangs under the eyes, which makes it a nose or a moustache.
  const n=9
  for(let i=0;i<n;i++) {
    const a=i*turn/n
    b(.2*Math.cos(a),.42+.2*Math.sin(a),2.63-.05*Math.sin(a),.17,.16,.15,i%2?'#23685a':'#347d63',false,0,0,'oval',{skin:'wreath',k:.03,fuzz:.6,rough:.9})
    if(i%3===1)b(.2*Math.cos(a),.42+.2*Math.sin(a),2.72-.05*Math.sin(a),.06,.06,.05,'#ffd56b',false,0,0,'oval',crisp)
  }
  for(const i of sides)b(i*.075,.21,2.72,.14,.1,.08,'#e2333f',false,i*.45,0,'oval',{skin:'bow',k:.012,...satin})
  // Snow has found the foredeck.
  for(const [x,z,w,d] of [[-.45,1.75,.7,.5],[.35,1.95,.8,.5],[.05,2.2,.6,.35]])b(x,1.13,z,w,.16,d,snow,false,0,0,'oval',{...cold,k:.09})
}

// ---- Uptown

// Forty centimetres of tree, a velvet cushion and a price tag with a string
// that could lift it.
function smallestTree({b,span,rope}) {
  const wood='#8b4a38', gild='#ffc251', velvet='#b8357f', green=['#2c8465','#3fa377','#62c48f']
  b(0,.23,0,.56,.46,.5,wood,false,0,0,'soft',{skin:'plinth',k:.01,rough:.6})
  for(const y of [.05,.44])b(0,y,0,.66,.08,.6,gild,false,0,0,'soft',{skin:'trim',k:.01,...metal})
  b(0,.545,0,.6,.17,.54,velvet,false,0,0,'soft',{skin:'cushion',k:.05,fuzz:.9,rough:.7})
  b(0,.63,0,.26,.08,.24,'#8a2464',false,0,0,'oval',{skin:'cushion',paint:true,feather:.04})
  for(const i of sides)for(const j of sides) {
    b(i*.29,.545,j*.26,.07,.07,.07,gild,false,0,0,'oval',{skin:null,...metal})
    span([i*.3,.52,j*.27],[i*.32,.42,j*.29],.05,.05,gild,'cone',{skin:null,fuzz:.5})
  }
  // It is doing its best.
  span([0,.6,0],[.012,.82,0],.03,.03,wood,'tube',{skin:'stem',k:.01})
  span([.012,.8,0],[.075,1.0,.01],.022,.022,wood,'tube',{skin:'stem',k:.01})
  for(const [n,[y,r,m]] of [[.71,.15,6],[.8,.12,5],[.89,.085,4]].entries())for(let i=0;i<m;i++) {
    const a=i*turn/m+n*.7, x=.012+(y-.8)*.2
    span([x,y+.02,0],[x+r*Math.cos(a),y-.05,r*Math.sin(a)],.035,.06,green[(i+n)%3],'lock',{skin:'needles',k:.014,fuzz:.6,rough:.9})
  }
  span([.05,.93,.005],[.13,.985,.02],.03,.04,green[2],'lock',{skin:'needles',k:.014,fuzz:.6})
  // One bauble, and it is winning.
  span([.13,.985,.02],[.145,.945,.03],.008,.008,gild,'tube',crisp)
  b(.147,.905,.03,.085,.085,.085,'#f02f5c',false,0,0,'oval',{skin:null,detail:'gloss',rough:.12})
  // The tag.
  const tag={skin:'tag',k:.012,rough:.7}, y=.36, z=.44
  // src/world/shore.js prints the price on it.
  b(.1,y,z,.94,.52,.035,'#fff1cf',false,0,0,'box',tag)
  b(-.43,y,z,.35,.35,.035,'#fff1cf',false,.785,0,'box',tag)
  b(-.5,y,z+.015,.09,.09,.03,gild,false,0,0,'oval',{skin:null,...metal})
  rope([[-.5,y,z+.03],[-.53,y+.18,z],[-.36,y+.34,z-.16],[-.1,y+.36,z-.34],[.01,y+.3,z-.42]],.011,'#e8d4a8',crisp)
}

// ---- Staten Island

// The first hole's throne, 2.7 by 3 metres of plinth not included. The putting
// rules know it only as a rectangle, so it may look however it likes.
function throne({b,span,rope,drum,actor}) {
  const china='#f3f4ff', shadow='#cfd3ee', gild='#ffc251', velvet='#8a2f9c', plum='#5d1f73', red='#e2333f'
  const o={skin:'china',k:.07,rough:.14,detail:'gloss'}, gold={skin:null,...metal}
  // The foot, the bowl and a rim fit for a frightlord.
  b(0,.16,.02,.94,.3,1.36,china,false,0,0,'soft',o)
  b(0,.5,.0,.72,.6,.98,china,false,0,0,'oval',{...o,k:.12})
  span([0,.42,-.2],[0,.86,-.95],.55,.62,china,'soft',{...o,k:.12})
  b(0,.88,.24,1.62,.92,1.86,china,false,0,0,'oval',{...o,k:.1})
  b(0,1.62,.24,3,.84,3,china,false,0,0,'box',{skin:'china',k:.02,cut:true})
  b(0,1.17,.24,1.2,.5,1.42,china,false,0,0,'oval',{skin:'china',k:.05,cut:true})
  b(0,.99,.24,1.24,.06,1.46,'#46c8d8',false,0,0,'oval',{skin:'water',rough:.1,detail:'gloss'})
  rope(Array.from({length:21},(_,i)=>{const a=i*turn/20; return [.73*Math.sin(a),1.22,.24+.84*Math.cos(a)]}),.1,velvet,{skin:'seat',k:.03,fuzz:.7,rough:.8})
  // The lid is up, as it should not be. Buttoned velvet, like any good throne.
  b(0,1.8,-.6,1.3,1.24,.2,gild,false,0,0,'oval',{skin:'lid',k:.03,...metal})
  b(0,1.8,-.54,1.1,1.04,.2,velvet,false,0,0,'oval',{skin:'quilt',k:.03,fuzz:.7,rough:.8})
  for(const [x,y] of [[0,1.8],[-.25,1.99],[.25,1.99],[-.25,1.61],[.25,1.61]])b(x,y,-.44,.1,.1,.06,gild,false,0,0,'oval',gold)
  // The tank, its lid and the handle everybody is too polite to mention.
  b(0,1.42,-1.0,1.84,1.5,.62,china,false,0,0,'soft',{...o,skin:'tank'})
  b(0,2.16,-1.0,2.02,.17,.76,china,false,0,0,'soft',{...o,skin:'tanklid',k:.03})
  b(0,2.06,-1.0,1.9,.06,.68,gild,false,0,0,'soft',{skin:'trim',k:.01,...metal})
  b(-.72,1.86,-.68,.17,.17,.12,gild,false,0,0,'oval',gold)
  span([-.72,1.86,-.6],[-.42,1.79,-.57],.08,.08,gild,'soft',gold)
  // A crown, because Spookerton asked whether there was one.
  drum('crown',0,2.24,-1,.2,.36,.42,gild,metal)
  for(let i=0;i<7;i++) {
    const a=i*turn/7+.22, c=Math.sin(a), s=Math.cos(a)
    span([.39*c,2.36,-1+.39*s],[.46*c,2.62,-1+.46*s],.09,.2,gild,'soft',{skin:'crown',k:.03,...metal})
    b(.465*c,2.65,-1+.465*s,.13,.13,.13,i%2?'#ff3685':'#3aecc7',false,0,0,'oval',{skin:null,detail:'gloss',rough:.15})
  }
  b(0,2.42,-1,.62,.3,.62,plum,false,0,0,'oval',{skin:'cap',fuzz:.7,rough:.8})
  // Gilded feet. It has never gone anywhere either.
  for(const i of sides)for(const z of [.52,-.5])b(i*.42,.09,z,.27,.2,.32,gild,false,0,i*.4,'oval',{skin:'paw'+i+z,k:.02,...metal})
  // The sceptre, in use.
  drum('plunger',.3,.99,.42,.27,.29,.13,red,{rough:.4})
  span([.3,1.22,.42],[.36,2.1,.36],.085,.085,'#d99a4e','tube',{skin:null,rough:.5})
  b(.364,2.14,.357,.17,.17,.17,gild,false,0,0,'oval',gold)
  // His Majesty's rubber duck is not taking questions.
  b(-.25,1.13,.45,.42,.3,.5,'#ffd23f',false,0,.5,'oval',{skin:'duck',k:.03,rough:.25,detail:'gloss'})
  b(-.19,1.39,.55,.31,.3,.31,'#ffd23f',false,0,.5,'oval',{skin:'duck',k:.03,rough:.25,detail:'gloss'})
  span([-.13,1.36,.67],[-.08,1.35,.77],.06,.15,'#ff7a33','soft',{skin:null,rough:.3})
  for(const i of sides)b(-.135+i*.082,1.44,.655-i*.045,.055,.07,.045,coal,false,0,.5,'oval',gloss)
  // Royal stationery, two-ply.
  span([.92,1.52,-.98],[1.2,1.52,-.98],.07,.07,gild,'tube',gold)
  span([.98,1.52,-.98],[1.27,1.52,-.98],.4,.4,'#fff7ea','tube',{skin:'roll',k:.02,rough:.9})
  span([1.125,1.46,-.79],[1.125,.72,-.77],.27,.035,'#fff7ea','soft',{skin:'roll',k:.02,rough:.9})
  span([1.26,1.52,-.98],[1.285,1.52,-.98],.15,.15,shadow,'tube',crisp)
  // Drawn larger than it stands, so that the crown fits in the picture.
  for(const part of actor.joints.at(-1).parts)for(const n of 'xyzwhd')part[n]*=.8
}

export const shorePropRigs=()=>[
  prop('ferry-hull',3900,ferryHull),
  prop('bear-toe',2800,toe), prop('bear-host',2800,host), prop('bear-towel',2700,towel), prop('pool-duck',700,duck),
  prop('seal-rest',1700,r=>seal(r,'rest')), prop('seal-open',1700,r=>seal(r,'open')), prop('seal-shut',1700,r=>seal(r,'shut')),
  prop('seal-floe',1500,floe), prop('golf-throne',2900,throne)
]
export const placedShore=()=>[prop('cold-pool',2200,pool), prop('smallest-tree',2500,smallestTree)]
