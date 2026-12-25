// Captain Boaty McBoatface, a tugboat on four puppy legs. The bow is his
// muzzle: a brass bell for a nose over a rope fender moustache and an open
// grin. The moving head joint is the bridge, buttoned up as a captain's cap,
// with two party-popper deck guns where a puppy keeps its ears.
import {gaze, half, ivory, lock, mint, sides} from './kit.js'
import {craft, curve} from './craft.js'

const enamel={detail:'none',fuzz:0,rough:.46}, wool={detail:'knit',fuzz:.6,rough:.92}
const pelt={detail:'none',fuzz:.9,rough:.92}, brassy={skin:null,detail:'metal',rough:.22}

export function boaty(rig,hull,deck,brass) {
  const {b,bone,arm,foot,style,rope,cord,bar,hoop,touch,front,lid}=craft(rig)
  const navy='#4562ab', keel='#7f8bb4', port='#f44355', plank='#22305f', night='#3a3d66', wood='#ffd9a0'
  const pink='#ff7fa6', hemp='#f1d09a', hemp2='#c98f56'

  // Hull stations from the stern to a bluff, upswept bow: a tub-sided
  // topside over a rounded belly that hangs low between the legs.
  style({...enamel,k:.05})
  const stations=[[-.7,.84,.46,.96],[-.5,1.1,.39,.96],[-.2,1.22,.35,.96],[.1,1.22,.35,.96],[.38,1.12,.35,.98],[.6,.94,.36,1.03],[.76,.68,.38,1.08]]
  for(const [z,w,low,top] of curve(stations,13)) {
    b(0,(top+.6)/2,z,w,top-.6,.36,navy,false,0,0,'soft')
    b(0,low+.27,z,.95*w,.54,.34,navy)
  }
  // A deck well inside the bulwark.
  for(const [z,w] of [[-.42,.92],[-.1,1.06],[.2,1.0],[.45,.74]]) b(0,1.0,z,w-.03,.22,.56,wood,false,0,0,'soft',{cut:true,k:.01})
  // Painted strakes and a red boot-top over the keel.
  const band=(y,h,color)=>b(0,y,0,2.4,h,2.6,color,false,0,0,'box',{paint:true})
  band(.42,.3,keel)
  band(.596,.066,port)
  band(.642,.026,ivory)
  for(const y of [.735,.85]) band(y,.03,plank)
  const sheer=a=>.945+.12*Math.max(0,Math.cos(a))**2.2
  const round=(a,y,lift=0)=>touch([1.9*Math.sin(a),y,.05+1.9*Math.cos(a)],[-Math.sin(a),0,-Math.cos(a)],'body',lift)
  // A fat padded rail runs right round the bulwark.
  const rail=Array.from({length:41},(_,k)=>[...round(k*Math.PI/20,sheer(k*Math.PI/20),-.012),.046])
  rope(rail,deck,{skin:'rail',k:.02,...enamel},.6)

  // The grin is carved into the bow planks.
  for(const [x,y,r] of curve([[-.29,.76,.012],[-.22,.68,.036],[-.115,.627,.066],[.01,.606,.08],[.13,.628,.066],[.24,.69,.036],[.31,.78,.012]],26)) {
    const [u,v,t]=front(x,y,0,'body')
    b(u,v,t+.004,2*r,2*r,2.7*r,'#54193f',false,0,0,'oval',{cut:true,k:.008})
  }
  const lick=front(.01,.6,0,'body')
  b(.02,.57,lick[2]-.024,.26,.1,.14,'#ff7d93',false,.05,0,'oval',{skin:'tongue',detail:'gloss',rough:.35})
  // Bow pudding: a rope fender, brushed into two smooth lobes with a curl.
  style({detail:'none',fuzz:.5,rough:.9,clump:.006,skin:'pudding',k:.02})
  for(const i of sides) for(const [x,y,r] of curve([[.05,.865,.062],[.13,.84,.088],[.23,.815,.09],[.335,.82,.07],[.425,.868,.05],[.455,.94,.036],[.41,.985,.027],[.365,.955,.02]],36)) {
    const [u,v,z]=front(x*i,y,0,'body')
    b(u,v,z+.55*r,1.7*r,2*r,1.8*r,hemp)
  }
  // Ship's bell for a nose.
  const [,,bow]=front(0,.96,0,'body')
  style({...brassy})
  b(0,1.015,bow+.055,.15,.13,.15,brass)
  b(0,.975,bow+.055,.06,.19,.19,brass,false,half,0,'tube')
  b(0,.952,bow+.055,.03,.225,.225,'#d98a35',false,half,0,'tube')
  b(0,.925,bow+.055,.055,.05,.055,'#8a4a35')
  b(-.035,1.045,bow+.115,.036,.026,.014,'#fff3c8',false,.5)
  for(const i of sides) {
    // Glowing portholes sit where freckles would.
    for(const [a,y] of [[.95*i,.85],[1.26*i,.845]]) {
      const p=round(a,y), out=[Math.sin(a),0,Math.cos(a)]
      const face=(lift,size,depth,color,glow,opts)=>b(p[0]+out[0]*lift,y,p[2]+out[2]*lift,depth,size,size,color,glow,0,a-half,'tube',{skin:null,...opts})
      face(-.004,.128,.045,brass,false,{detail:'metal',rough:.25})
      face(.012,.088,.03,'#ffe8a6',true)
    }
    // Old tyres on lanyards keep the dock at arm's length.
    for(const [a,y] of [[1.72*i,.77],[2.23*i,.78]]) {
      const [x,,z]=round(a,y,.05), c=Math.cos(a), s=Math.sin(a)
      const ring=k=>[x+Math.sin(k)*.095*c,y+Math.cos(k)*.095,z-Math.sin(k)*.095*s]
      rope(Array.from({length:13},(_,k)=>[...ring(k*Math.PI/6),.041]),'#4b4c78',{skin:'tyre',k:.01,detail:'leather',rough:.7},.7)
      cord([[x,y+.08,z],[...round(a,.945,.03)]],.008,hemp,{},2)
    }
  }
  // The ensign is a picnic blanket on a jaunty staff.
  style({skin:null})
  cord([[0,.93,-.74],[0,1.16,-.83],[0,1.45,-.9]],.017,wood,{},3)
  b(0,1.465,-.905,.055,.055,.055,brass,false,0,0,'oval',brassy)
  style({...wool,skin:'ensign',k:.004})
  for(let i=0;i<4;i++) for(let j=0;j<3;j++) {
    const x=.035*Math.sin(1.1*i), turn=Math.atan(-.035*1.1*Math.cos(1.1*i)/.086)
    b(x,1.385-.09*j-.013*i*i,-.935-.086*i,.04,.108,.112,(i+j)%2?ivory:port,false,0,turn,'box')
  }

  // Stubby puppy legs in the same blue as the deck, with big socks.
  for(const i of sides) for(const j of sides) {
    const z=.348*j
    if(j<0)foot(i,.338,.481,z)
    else arm(i,.338,.481,z)
    const fur='#8fabdf', turn=(j>0?.24:.12)*i, s=Math.sin(turn), c=Math.cos(turn), rear=j<0?1:0
    style({...pelt,k:.045})
    b(.35*i,.44,z-.015*rear,.3+.03*rear,.32,.32+.05*rear,fur)
    b(.362*i,.3,z-.025*rear,.25,.26,.265,fur)
    b(.37*i,.2,z-.02*rear,.222,.2,.225,fur)
    const at=(u,y,v)=>[.372*i+u*c+v*s,y,z+v*c-u*s]
    style({...pelt,k:.03})
    b(...at(0,.105,.03),.28,.21,.31,ivory,false,0,turn,'oval',{skin:'paw'})
    b(...at(0,.088,.1),.31,.165,.27,ivory,false,0,turn,'oval',{skin:'paw'})
    for(const k of [-1,0,1]) b(...at(.098*k,.078,.21-.03*k*k),.118,.135,.145,ivory,false,0,turn+.2*k,'oval',{skin:'paw',k:.012})
    b(.37*i,-.05,z,.8,.1,1,ivory,false,0,0,'box',{skin:'paw',cut:true,k:.012})
    // A knitted cuff in port red or starboard green, as the rules require.
    style({...wool})
    hoop([.368*i,.205,z-.01],.115,.117,.03,i<0?port:'#35cfae',{skin:'cuff'},{n:16})
  }

  bone('head',0,.968,0)
  // Wheelhouse with soft corners, wider at the deck than at the roof.
  style({...enamel,rough:.55,k:.05})
  b(0,1.13,.075,.86,.4,.86,ivory,false,0,0,'soft')
  b(0,1.27,.07,.8,.36,.8,ivory,false,0,0,'soft')
  b(0,.94,.07,1.2,.1,1.2,ivory,false,0,0,'box',{cut:true,k:.004})
  for(const i of sides) b(.3*i,1.075,.46,.19,.11,.24,'#ffb09a',false,-.12*i,0,'oval',{paint:true,feather:.035})
  // Weathered blue skirting board, and a proper little door aft.
  b(0,.96,0,2,.075,2,navy,false,0,0,'box',{paint:true})
  b(0,1.13,-.36,.27,.36,.2,'#5f86cf',false,0,0,'soft',{k:.004,skin:'door'})
  b(0,1.21,-.462,.03,.12,.12,brass,false,0,half,'tube',brassy)
  b(0,1.21,-.472,.028,.082,.082,'#ffe8a6',true,0,half,'tube',{skin:null})
  b(.08,1.1,-.468,.032,.032,.032,brass,false,0,0,'oval',brassy)
  style(null)
  let sight
  for(const i of sides) {
    const [x,y,z]=front(.17*i,1.215,.03,'body')
    sight=z+.004
    gaze(b,x,y,z,.235,.275,'#12a9b5',mint,.12*i,-.03*i)
    // Heavy, kindly upper lids.
    rope([[.055*i,1.27,.006],[.1*i,1.322,.015],[.17*i,1.345,.019],[.245*i,1.325,.018],[.292*i,1.28,.012],[.32*i,1.268,.005]]
      .map(([u,v,r])=>[...front(u,v,.012,'body'),r]),night,{skin:'lash',k:.006,detail:'gloss',rough:.3})
  }
  // The roof is his captain's cap: glossy peak, a band of lit windows,
  // then a soft blue crown that has clearly been sat on.
  style({detail:'gloss',fuzz:0,rough:.22,k:.02})
  for(const [x,y,z] of curve([[-.37,1.395,.33],[-.26,1.385,.485],[0,1.377,.555],[.26,1.385,.485],[.37,1.395,.33]],14))
    b(x*.96,y,z-.03,.17,.042,.2,night,false,-.16*x,Math.atan2(x,.5),'soft',{skin:'peak'})
  style({...wool,k:.02})
  b(0,1.45,.06,.27/1.7,.8,.8,navy,false,half,0,'tube',{skin:'band'})
  for(let k=-2;k<=2;k++) {
    const a=k*.42, x=Math.sin(a)*.4, z=.06+Math.cos(a)*.4
    b(x,1.458,z,.114,.098,.08,brass,false,0,a,'box',{skin:'band',paint:true,detail:'metal',rough:.3,fuzz:0})
    b(x+Math.sin(a)*.002,1.458,z+Math.cos(a)*.002,.08,.062,.03,'#ffe8a6',true,0,a,'box',{skin:null})
  }
  hoop([0,1.527,.06],.4,.4,.026,brass,{skin:'braid',detail:'knit',fuzz:.2,rough:.5},{n:26})
  style({...wool,k:.05})
  b(.015,1.605,.075,.98,.17,.96,deck,false,-.03,0,'soft',{skin:'crown'})
  b(-.03,1.64,.03,.8,.23,.78,deck,false,.05,0,'oval',{skin:'crown'})
  // Anchor badge, front and centre.
  style({...brassy})
  const pin=(x,y)=>front(x,y,.008,'crown')
  bar(pin(0,1.545),pin(0,1.655),.026,.026,brass,'tube')
  bar(pin(-.042,1.634),pin(.042,1.634),.022,.022,brass,'tube')
  hoop(pin(0,1.676),.02,.02,.01,brass,{...brassy},{n:7,upright:true})
  const arc=k=>pin(.066*Math.sin(-1.3+k*.433),1.614-.066*Math.cos(-1.3+k*.433))
  for(let k=0;k<6;k++) bar(arc(k),arc(k+1),.026,.026,brass,'tube',{},.01)
  // Raked funnel with a cotton-wool puff, and the masthead light.
  style({...enamel,k:.004})
  const stack=t=>[0,1.62+.25*t,-.19-.07*t]
  bar(stack(0),stack(.62),.2,.21,navy,'tube',{skin:'funnel'})
  bar(stack(.34),stack(.6),.207,.217,port,'tube',{skin:'funnel'})
  bar(stack(.6),stack(.86),.2,.21,ivory,'tube',{skin:'funnel'})
  bar(stack(.86),stack(1.02),.235,.245,night,'tube',{skin:'funnel'})
  style({detail:'fur',fuzz:1,rough:.95,clump:.008,flow:[0,1,-.2],k:.03})
  for(const [x,y,z,r] of [[0,1.885,-.27,.085],[.06,1.915,-.3,.07],[-.055,1.92,-.31,.062],[.012,1.95,-.33,.052]]) b(x,y,z,2*r,1.8*r,2*r,'#f3efff',false,0,0,'oval',{skin:'puff'})
  style({skin:null})
  cord([[0,1.73,.15],[0,1.86,.145]],.014,night,{},2)
  b(0,1.9,.145,.07,.08,.07,'#ffe8a6',true)
  b(0,1.945,.145,.03,.085,.085,brass,false,half,0,'tube',brassy)
  lock(b,[0,1.955,.145],[0,1.995,.145],.03,.03,brass)
  // Life rings on both wings, port and starboard colours.
  for(const i of sides) {
    const wing=touch([1.5*i,1.17,.05],[-i,0,0],'body',.026)[0]
    hoop([wing,1.17,.05],.112,.112,.041,t=>Math.floor(t*16+1)%4<2?(i<0?port:'#35cfae'):ivory,{...enamel,skin:'ring',k:.004},{n:16,upright:'x'})
  }

  for(const i of sides) {
    bone(i<0?'earL':'earR',.4*i,1.6,-.02,{parent:'head'})
    style({...enamel,k:.03})
    b(.43*i,1.62,-.02,.25,.17,.27,navy,false,-.2*i,0,'oval',{skin:'turret'})
    b(.43*i,1.585,-.02,.07,.27,.29,deck,false,half-.2*i,0,'tube',{skin:'turret',k:.01})
    // Twin poppers flare towards the muzzle and are loaded with confetti.
    for(const k of sides) {
      const root=[(.43+.055*k)*i,1.645,.02], tip=[(.505+.095*k)*i,1.915-.012*k,.36]
      const on=t=>root.map((v,n)=>v+(tip[n]-v)*t)
      const stripe=k>0?pink:'#5ec8ff'
      for(let n=0;n<=16;n++) {
        const t=n/16, r=.038+.022*t
        bar(on(t-.045),on(t+.045),2*r,2*r,Math.floor(t*5.6)%2?ivory:stripe,'tube',{skin:'popper'+k,k:.003})
      }
      bar(on(.97),on(1.06),.155,.155,brass,'tube',{skin:'popper'+k,k:.006,detail:'metal',rough:.3})
      const u=on(1.065)
      const pops=[[0,.03,mint],[-.035,-.012,port],[.034,-.02,'#ffd34d'],[.004,-.042,ivory],[-.03,.034,pink],[.04,.022,'#5ec8ff']]
      for(const [x,y,color] of pops) b(u[0]+x,u[1]+y,u[2]-.5*y,.036,.036,.036,color,false,0,0,'soft',{skin:'confetti'+k,k:.003,...wool})
    }
    const p=[.6*i,1.9,.385]
    cord([p,[.655*i,1.93,.42],[.67*i,1.88,.44],[.64*i,1.85,.43],[.655*i,1.8,.44],[.69*i,1.79,.42]],.011,i<0?mint:pink,{},9)
  }

  bone('lids',0,.968,0,{parent:'head'})
  style({...enamel,rough:.55})
  for(const i of sides) lid(.17*i,1.215,sight,.235,.28,.12*i,'#ffe9cf',night)
  // Windscreen wipers do the work of eyebrows.
  bone('brow',0,.968,0,{parent:'head'})
  style({detail:'leather',rough:.45})
  for(const i of sides) {
    const y=i<0?1.418:1.436
    rope([[.075*i,y-.012,.6,.013],[.13*i,y+.014,.592,.02],[.2*i,y+.014,.568,.02],[.265*i,y-.012,.53,.012]],night,{skin:'wiper'+i})
  }
}
