// Basquiatrix, the critic who loves everything. A paint-smeared canvas suit
// with one gold leg and one gold sleeve, a felt crown across the chest, clown
// shoes and two great hat horns that end in polished brass bells.
import {gaze, half, ivory, lock, mint, sides} from './kit.js'
import {craft, curve as curveOf} from './craft.js'

const canvas={detail:'none',fuzz:.45,rough:.88}, felt={detail:'knit',fuzz:.6,rough:.92}
const kid={detail:'leather',fuzz:0,rough:.4}, dry={detail:'none',fuzz:.12,rough:.62}

export function basq(rig,azure,honey,ruby) {
  const {b,bone,arm,foot,style,loft,rope,cord,bar,hoop,front,back,brush,patch,stitch,bell,lid,touch}=craft(rig)
  const teal='#24b793', plum='#d62777', paper='#fff9ec', line='#33243f', cloth='#2f80d0', deep='#1c5a9c'
  const right=i=>i<0

  // Baggy one-piece, gathered at the neck and widest at the hips.
  style({...canvas,k:.035})
  loft([[0,1.15,-.02,.25,.23],[0,1.06,-.01,.43,.32],[0,.94,.01,.5,.38],[0,.8,.025,.58,.44],[0,.69,.015,.61,.44],[0,.6,0,.5,.38]],cloth)
  // Patches are sewn over the canvas, so each one has an edge you can feel.
  patch(.155,.685,.29,.2,plum,{turn:-.08})
  patch(-.2,.655,.16,.13,teal,{turn:.18})
  patch(.14,.87,.25,.24,honey,{from:back,turn:.1})
  patch(-.14,.68,.27,.2,ruby,{from:back,turn:-.1})
  style({...canvas,k:.01})
  b(0,.56,.2,.4,.014,.3,deep,false,0,0,'oval',{cut:true,k:.012})
  stitch([[.02,.775],[.155,.775],[.295,.755]],ivory,{cross:true})
  stitch([[.012,.76],[.012,.69],[.02,.6]],ivory,{cross:true})
  stitch([[-.12,.735],[-.2,.732],[-.275,.7]],ivory)
  stitch([[.02,.985],[.14,.985],[.255,1.0]],ivory,{from:back,cross:true})
  stitch([[-.02,.775],[-.14,.785],[-.27,.8]],ivory,{from:back,cross:true})
  // The crown: a wet swash of ink, then three points of thick yellow felt.
  style(canvas)
  brush([[-.25,.86,.03],[-.12,.89,.075],[.06,.9,.08],[.19,.93,.045],[.25,.97,.016]],line,{skin:'body'})
  brush([[-.23,.98,.014],[-.1,1.0,.04],[.1,1.0,.04],[.2,1.02,.014]],line,{skin:'body'})
  brush([[-.215,.84,.016],[-.22,.77,.011],[-.216,.725,.014]],line,{skin:'body'})
  style({...felt,skin:'crown',k:.012})
  for(const [x,h,lean] of [[-.13,.15,.16],[0,.19,0],[.13,.15,-.16]]) {
    const z=front(x,.88,0,'body')[2]+.002, u=x-Math.sin(lean)*h
    b((x+u)/2,.835+h/2,z,h,.14,.07,honey,false,Math.PI/2+lean,0,'cone')
    b(u,.835+h*.96,z+.004,.046,.046,.046,honey)
  }
  for(let k=-4;k<=4;k++) b(k*.0415,.835,front(k*.0415,.85,-.008,'body')[2],.062,.072,.052,honey,false,0,0,'soft')
  for(const x of [-.115,0,.115]) b(x,.835,front(x,.85,.018,'body')[2],.03,.03,.022,[ruby,teal,plum][Math.round(x*9)+1],false,.78,0,'soft',{skin:null,detail:'gloss',rough:.2})
  brush([[.2,1.03,.03],[.05,1.0,.05],[-.12,1.02,.04],[-.22,.97,.02]],line,{from:back,skin:'body'})
  // Lost and found, with a reward for reading it.
  style({skin:null,...canvas})
  cord([[.05,1.1,-.17],[.03,.99,-.235],[.0,.905,-.25]],.006,ruby)
  b(0,.845,-.262,.2,.105,.014,paper,false,.05,0,'box')
  const type=[[[0,1],[.5,0],[1,1]],[[0,0],[1,0],[1,1],[0,1],[0,0]],[[0,1],[.25,0],[.5,.7],[.75,0],[1,1]],
    [[1,1],[0,1],[0,.5],[.8,.5],[0,.5],[0,0],[1,0]],[[0,1],[0,0],[1,0]],[[1,1],[0,1],[0,.55],[1,.45],[1,0],[0,0]]]
  type.forEach((glyph,n)=>glyph.slice(1).forEach(([u,v],k)=>{
    const [s,t]=glyph[k], at=(p,q)=>[.074-.028*n-.017*p,.828+.034*q-.0025*n+.004,-.2705]
    bar(at(s,t),at(u,v),.0055,.0055,line,'tube',{skin:null})
  }))
  // A jester's collar: two rows of pennants draped over the shoulders.
  style({...felt,k:.008})
  const pennant=(a,y,w,color,skin)=>{
    const x=Math.sin(a), z=Math.cos(a), at=(v,lift)=>touch([x,v,z],[-x,0,-z],'body',lift)
    const root=[x*.1,1.155,z*.085-.015], bend=at(1.075,.03), tip=at(y,.03)
    const line=curveOf([root,bend,tip],7)
    line.forEach(([u,v,t],k)=>b(u,v,t,w*(1-k/7.6),.075,.05,color,false,0,a,'soft',{skin,k:.02}))
    return tip
  }
  const fan=[teal,ruby,honey,teal,ruby,honey,teal,ruby], round=k=>(k-3.5)*Math.PI/4
  for(let k=0;k<8;k++) pennant(round(k)+Math.PI/8,1.04,.17,k%2?line:'#54406b','under'+k%2)
  for(let k=0;k<8;k++) {
    const near=k===3||k===4, [x,y,z]=pennant(round(k),near?1.045:.975,near?.2:.24,fan[k],'petal'+k%2)
    if(!near)bell([x*1.04,y-.035,z*1.04],.034)
  }
  style({...felt})
  hoop([0,1.165,-.01],.135,.125,.038,paper,{skin:'neck'},{n:18})

  for(const i of sides) {
    const leg=right(i)?honey:cloth, shade=right(i)?'#d98a35':deep, shoe=right(i)?ruby:teal
    foot(i,.183,.643)
    style({...canvas,k:.035})
    // Clown trousers belly out at the knee, then crumple into the cuff.
    loft([[.15*i,.66,-.005,.27,.34],[.185*i,.55,0,.32,.36],[.222*i,.42,.02,.37,.37],[.236*i,.31,.02,.34,.35],[.24*i,.235,.005,.22,.24]],leg)
    b(.24*i,.29,.02,.42,.022,.42,shade,false,.12*i,0,'oval',{cut:true,k:.02})
    b(.2*i,.5,-.1,.4,.018,.3,shade,false,-.35*i,0,'oval',{cut:true,k:.016})
    b(.232*i,.425,.1,.22,.2,.25,right(i)?cloth:honey,false,-.14*i,.12*i,'soft',{k:.004})
    if(right(i)) {
      stitch([[-.33,.5],[-.23,.53],[-.13,.5]],ivory,{cross:true})
      stitch([[-.33,.36],[-.24,.335],[-.14,.36]],ivory,{cross:true})
    } else {
      brush([[.17,.49,.013],[.3,.37,.017]],line,{skin:'body'})
      brush([[.3,.485,.017],[.18,.36,.012]],line,{skin:'body'})
      stitch([[.13,.33],[.125,.44],[.15,.53]],ivory)
    }
    style({...felt})
    hoop([.245*i,.205,0],.115,.12,.036,right(i)?teal:ruby,{skin:'cuff'},{n:18,lift:a=>.008*Math.sin(3*a)})
    // Long shoes with a proper last: heel block, pinched waist, bulbous toe.
    const yaw=.36*i, c=Math.cos(yaw), s=Math.sin(yaw)
    const at=(u,y,v)=>[.25*i+u*c+v*s,y,v*c-u*s-.02]
    const block=(u,y,v,w,h,d,color,shape,opts)=>b(...at(u,y,v),w,h,d,color,false,0,yaw,shape,opts)
    style({...kid,k:.04})
    block(0,.14,-.02,.2,.23,.22,shoe,'oval',{skin:'shoe'})
    block(0,.125,.12,.21,.19,.24,shoe,'oval',{skin:'shoe'})
    block(.012*i,.14,.28,.33,.25,.29,shoe,'oval',{skin:'shoe'})
    block(.012*i,.115,.31,.35,.17,.27,shoe,'soft',{skin:'shoe'})
    block(.012*i,.14,.425,.36,.4,.18,ivory,'soft',{skin:'shoe',paint:true})
    block(0,-.03,.17,.6,.1,.8,shoe,'box',{skin:'shoe',cut:true,k:.004})
    block(0,.04,-.05,.225,.075,.21,line,'soft',{skin:'sole',k:.03})
    block(0,.045,.1,.19,.045,.25,line,'soft',{skin:'sole',k:.03})
    block(.012*i,.035,.29,.375,.07,.33,line,'soft',{skin:'sole',k:.03})
    block(.012*i,.055,.29,.37,.016,.325,'#ffe2ad','soft',{skin:null})
    // A generous bow, one loop always larger than the other.
    style({...felt})
    for(const [k,n] of [[-1,1],[1,.8]]) {
      const loop=[[0,.25,.2],[.07*n*k,.305,.2],[.135*n*k,.295,.205],[.125*n*k,.245,.225],[.05*n*k,.235,.215],[0,.25,.205]]
      rope(loop.map(([u,y,v])=>[...at(u,y,v),.0185]),paper,{skin:'bow',k:.008})
      rope([[0,.25,.21],[.05*k,.252,.25],[.085*n*k,.24,.3+.02*k]].map(([u,y,v])=>[...at(u,y,v),.015]),paper,{skin:'bow',k:.008})
    }
    block(0,.255,.215,.056,.052,.05,honey,'soft',{skin:'bow',k:.004})

    arm(i,.346,1.051)
    const sleeve=right(i)?cloth:honey, fold=right(i)?deep:'#d98a35'
    style({...canvas,k:.03})
    loft([[.27*i,1.055,-.005,.18,.2],[.36*i,.99,0,.21,.22],[.425*i,.89,.015,.215,.225],[.462*i,.8,.035,.24,.245],[.478*i,.735,.05,.2,.2],[.485*i,.7,.06,.13,.13]],sleeve)
    b(.4*i,.9,.115,.28,.02,.14,fold,false,.55*i,0,'oval',{cut:true,k:.026})
    b(.44*i,.85,.125,.2,.018,.13,fold,false,.3*i,0,'oval',{cut:true,k:.024})
    if(right(i)) {
      b(-.41,.94,.05,.12,.13,.2,ruby,false,-.3,-.3,'soft',{k:.004})
      stitch([[-.36,1.0],[-.42,1.005],[-.46,.97]],ivory)
    } else {
      brush([[.36,1.03,.01],[.42,1.0,.016],[.36,.965,.016],[.45,.93,.014],[.41,.9,.008]],plum,{skin:'body'})
    }
    // Loose white gloves, still wet at the fingertips.
    style({fuzz:.35,rough:.8,k:.022})
    hoop([.487*i,.695,.062],.078,.078,.031,paper,{skin:'glove',k:.012},{n:16})
    b(.497*i,.615,.085,.165,.18,.135,paper,false,.12*i,0,'oval',{skin:'glove'})
    b(.507*i,.57,.1,.175,.12,.13,paper,false,.1*i,0,'soft',{skin:'glove'})
    for(const k of [-1,0,1]) {
      const wet=right(i)?[ruby,honey,azure][k+1]:[teal,plum,honey][k+1], x=.51*i+.064*k
      rope([[x-.004*k,.575,.095,.033],[x+.008*k,.505,.115,.037],[x+.012*k,.452,.145,.035],[x+.008*k,.428,.178,.03]],t=>t>.78?wet:paper,{skin:'glove',k:.006})
    }
    rope([[.435*i,.63,.115,.034],[.398*i,.58,.165,.036],[.396*i,.535,.2,.031]],paper,{skin:'glove',k:.018})
    for(const k of [-1,0,1]) brush([[.505*i+.045*k,.652,.004],[.51*i+.05*k,.6,.0065]],line,{skin:'glove'})
  }

  bone('head',0,1.178,0)
  // Broad cheeks over a small chin, with a brow plane under the hat.
  style({...dry,k:.06})
  b(0,1.475,-.02,.65,.54,.57,paper)
  for(const i of sides) b(.165*i,1.372,.095,.33,.29,.34,paper)
  b(0,1.262,.1,.27,.17,.27,paper)
  b(0,1.36,-.08,.5,.36,.4,paper)
  for(const i of sides) {
    b(.247*i,1.345,.27,.17,.12,.2,'#ffb3a1',false,-.2*i,0,'oval',{paint:true,feather:.035})
    b(.146*i,1.462,.3,.13,.34,.3,i<0?'#43bfae':'#ec5fa2',false,-.05*i,0,'oval',{paint:true})
  }
  // An open, wobbly smile that climbs higher on one side.
  const smile=[[-.158,1.335,.007],[-.12,1.297,.022],[-.055,1.268,.036],[.02,1.262,.042],[.085,1.28,.036],[.14,1.325,.02],[.172,1.37,.007]]
  for(const [x,y,r] of curveOf(smile,30)) {
    const [u,v,t]=front(x,y,0,'body')
    b(u,v,t+.004,2*r,2*r,Math.max(.03,3.1*r),'#4b1734',false,0,0,'oval',{cut:true,k:.006})
  }
  style(dry)
  const tongue=front(.018,1.262)
  b(tongue[0],1.247,tongue[2]-.012,.1,.044,.07,'#ff6f86',false,.08,0,'oval',{skin:'tongue',detail:'gloss',rough:.35})
  const tooth=front(-.03,1.3)
  b(tooth[0],1.292,tooth[2]-.03,.044,.042,.024,ivory,false,.08,0,'soft',{skin:null,detail:'gloss',rough:.25})
  b(...front(0,1.378,-.028),.16,.15,.14,ruby,false,0,0,'oval',{skin:'nose',...felt})
  style(null)
  for(const i of sides) {
    const [x,y,z]=front(.142*i,1.436,.02,'body')
    gaze(b,x,y,z,.172,i<0?.214:.202,i<0?'#2f8fe0':'#b32a80',i<0?mint:'#ff9bd0',i*.3,-i*.04)
    // The heavy brushed upper lid carries the expression.
    rope([[.062*i,1.484,.003],[.088*i,1.53,.012],[.142*i,1.55,.016],[.2*i,1.534,.016],[.236*i,1.5,.01],[.262*i,1.496,.004]]
      .map(([u,v,r])=>{const p=front(u,v,.012,'body'); return [...p,r]}),line,{skin:'lash',k:.006,detail:'gloss',rough:.3})
    for(const [u,v,s,t] of [[.232,1.474,.272,1.462],[.225,1.404,.262,1.384]])
      brush([[u*i,v,.008],[s*i,t,.003]],line,{skin:'body',n:8})
  }
  // Short twists of hair escape all the way round the brim.
  style({fuzz:.45,rough:.7,detail:'knit',k:.01})
  b(0,1.44,-.12,.6,.42,.44,'#3b2a45',false,0,0,'oval',{skin:'hair'})
  for(const [a,l,y] of [[-1.95,.17,1.5],[-1.5,.2,1.53],[1.52,.17,1.53],[1.95,.22,1.5],[2.35,.18,1.48],[2.72,.24,1.47],[-3.12,.2,1.46],[-2.75,.23,1.47],[-2.33,.2,1.49]]) {
    const x=Math.sin(a), z=Math.cos(a), tip=1.1+.25*Math.abs(Math.sin(5*a))
    const root=[.27*x,y,.24*z-.02,.046]
    rope([root,[.36*x,y-.05,.325*z-.02,.05],[.385*x*tip**.3,y-.05-l*.55,.345*z-.02,.043],[.4*x*tip**.3,y-.06-l,.37*z-.02,.024]],t=>t>.8?teal:'#463250',{skin:'hair',k:.012})
  }
  // Two-colour cap on a fat rolled band, tipped back from the forehead.
  style({...felt,k:.03})
  const brow=a=>.075*Math.cos(a)
  for(const i of sides) {
    b(.12*i,1.665,-.085,.5,.39,.57,i<0?azure:ruby,false,0,0,'oval',{skin:'cap',k:.012})
    b(.19*i,1.705,-.06,.34,.27,.34,i<0?azure:ruby,false,0,0,'oval',{skin:'cap',k:.03})
    b(.1*i,1.58,-.165,.46,.25,.4,i<0?azure:ruby,false,0,0,'oval',{skin:'cap',k:.02})
  }
  // Trimmed on the slant of the band, which sits lower at the back.
  b(0,1.391,.012,1.2,.4,1,azure,false,.237,-half,'box',{skin:'cap',cut:true,k:.004})
  rope([[0,1.64,.24,.022],[0,1.76,.16,.022],[0,1.835,.02,.022],[0,1.845,-.12,.022],[0,1.77,-.3,.022],[0,1.6,-.37,.022]],honey,{skin:'piping',k:.01})
  hoop([0,1.585,-.035],.335,.31,.05,t=>Math.floor(t*14)%2?paper:honey,{skin:'band',k:.02},{n:42,lift:brow})
  // The working brush lives behind his ear, still loaded with plum.
  style({skin:null})
  const reach=t=>[-.352-.1*t,1.45+.11*t,-.24+.6*t]
  bar(reach(-.1),reach(.72),.032,.032,'#ffd08a','tube',{rough:.4})
  bar(reach(.7),reach(.84),.046,.046,'#d3dfeb','tube',{detail:'metal',rough:.25})
  style({...felt})
  bar(reach(.8),reach(1.2),.09,.075,plum,'lock',{skin:'bristle'})
  lock(b,[0,1.67,.27],[0,1.79,.175],.03,.05,honey)

  for(const i of sides) {
    const hue=i<0?azure:ruby, band=i<0?teal:plum, up=i<0?0:.055
    bone(i<0?'earL':'earR',.2*i,1.72+up*.3,-.06,{parent:'head'})
    style({...felt})
    const stripe=t=>t>.62&&t<.74||t>.86&&t<.94?band:hue
    rope([[.17*i,1.7+up*.3,-.06,.15],[.32*i,1.79+up*.8,-.055,.136],[.47*i,1.805+up,-.045,.112],[.592*i,1.735+up,-.025,.084],
      [.652*i,1.615+up,.0,.058],[.668*i,1.51+up,.03,.036]],stripe,{skin:'horn'},.32)
    // Quick white marks: a zigzag on one side, an arrow on the other.
    const chalk=i<0?[[[-.42,1.86,.01],[-.37,1.79,.01],[-.33,1.86,.01],[-.28,1.79,.01],[-.24,1.85,.01]]]
      :[[[.24,1.83,.01],[.34,1.85,.01],[.46,1.85,.01]],[[.4,1.9,.01],[.46,1.85,.01],[.4,1.8,.01]]]
    for(const stroke of chalk) brush(stroke,paper,{skin:'horn',n:26})
    hoop([.67*i,1.515+up,.032],.036,.036,.016,paper,{skin:'knot'},{n:10})
    bell([.674*i,1.445+up,.036],.066)
  }

  bone('lids',0,1.178,0,{parent:'head'})
  style(dry)
  for(const i of sides) lid(.142*i,1.436,.285,.172,.21,i*.3,i<0?'#8fd4e8':'#f3a7cf',line)
  bone('brow',0,1.178,0,{parent:'head'})
  style({...felt})
  for(const i of sides) {
    const y=i<0?1.592:1.61
    rope([[.09*i,y-.012,.3,.009],[.14*i,y+.012,.288,.019],[.2*i,y+.004,.262,.015],[.232*i,y-.02,.24,.007]],line,{skin:'brow'})
  }
}
