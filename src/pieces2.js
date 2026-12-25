// The second shelf of sculpted pieces, on the same terms as pieces.js. Their
// records are in blocks/home.js and blocks/more.js.
import {cold,felt,metal,satin} from './props.js'
import {bend,berry,brass,cherry,chrome,cream,crisp,edge,enamel,fur,ink,iron,kit,oak,shiny,sides,turn,up,velvet,walnut,wood} from './pieces.js'

// The couch. Its front and back are rolls that run to the edge of the cell,
// because a roll shades the same all the way along at every level of detail,
// so three pieces become one. The cushions meet in a seam, as cushions do.
const teal='#2f7f86', deep='#256870', plush='#58b7b4'
function couch(rig,arm=0) {
  const {b,post,span,disc}=rig, cloth={...velvet,skin:null}
  const lo=arm<0?-.3:-.5, hi=arm>0?.3:.5, mid=(lo+hi)/2, wide=hi-lo
  b(0,.2,-.035,1,.22,.77,teal,false,0,0,'box',cloth)
  span([-.5,.2,.33],[.5,.2,.33],.22,.22,teal,'tube',cloth)
  span([-.5,.105,.33],[.5,.105,.33],.05,.12,deep,'tube',cloth)
  b(0,.56,-.365,1,.52,.17,teal,false,0,0,'box',cloth)
  span([-.5,.835,-.355],[.5,.835,-.355],.21,.21,teal,'tube',cloth)
  // One seat and one back cushion each, plump, with a corded edge.
  const seat={skin:'seat',...velvet,k:.02}, back={skin:'back',...velvet,k:.02}
  b(mid,.395,.115,wide-.004,.19,.66,plush,false,0,0,'soft',seat)
  b(mid,.44,.1,wide*.82,.13,.5,plush,false,0,0,'oval',seat)
  b(mid,.395,.115,wide,.022,.68,teal,false,0,0,'box',{skin:'seat',paint:true})
  b(mid,.665,-.215,wide-.004,.36,.19,plush,false,0,0,'soft',back)
  b(mid,.66,-.19,wide*.8,.28,.2,plush,false,0,0,'oval',back)
  for(const i of arm?[0]:sides) {
    b(mid+i*wide*.2,.665,-.09,.09,.09,.07,plush,false,0,0,'oval',{...back,cut:true,k:.03})
    b(mid+i*wide*.2,.665,-.108,.045,.045,.03,brass,false,0,0,'oval',shiny)
  }
  for(const i of arm?[arm]:[0]) for(const j of sides) {
    post(i*.4,0,j*.33+.01,.1,.035,brass,shiny)
    post(i*.4,.085,j*.33+.01,.02,.05,brass,shiny)
  }
  if(!arm)return
  // A scroll arm, brass studs up the front.
  b(arm*.405,.4,.03,.17,.4,.8,teal,false,0,0,'box',{...velvet,skin:'arm',k:.012})
  span([arm*.395,.585,-.42],[arm*.395,.585,.44],.21,.21,teal,'tube',{...velvet,skin:'arm',k:.012})
  disc(arm*.395,.585,.442,.08,.02,plush,cloth)
  b(arm*.395,.585,.455,.05,.05,.03,brass,false,0,0,'oval',shiny)
  for(let i=0;i<3;i++)b(arm*.405,.45-i*.085,.435,.034,.034,.024,brass,false,0,0,'oval',shiny)
}
function couchLeft(rig) {
  couch(rig,-1)
  // Somebody's grandmother's blanket, in four colours of leftover wool.
  const {b,span}=rig, wool={skin:'throw',k:.012,fuzz:.7,rough:.95,detail:'knit'}, x=-.38
  const rows=[berry,'#ffd27a','#fff1dc','#ee7a3c']
  span([x,.585,-.1],[x,.585,.24],.24,.24,berry,'tube',wool)
  b(x+.115,.5,.07,.025,.19,.34,berry,false,0,0,'box',wool)
  for(let i=0;i<8;i++)b(x,.55,-.079+i*.0425,.4,.4,.0425,rows[i%4],false,0,0,'box',{skin:'throw',paint:true,feather:.004})
  for(let i=0;i<5;i++)span([x+.115,.42,-.07+i*.07],[x+.122,.355,-.07+i*.07],.03,.03,rows[(i*2)%4],'tube',{skin:null,fuzz:.8,rough:.95})
}
function couchMiddle(rig) {
  couch(rig)
  // One mitten. The other has been missing since the last thaw.
  const {b,span}=rig, wool={skin:'mitten',k:.014,fuzz:.7,rough:.95,detail:'knit'}, red=cherry
  b(-.4,.52,.27,.13,.08,.17,red,false,0,-.35,'oval',wool)
  span([-.37,.515,.27],[-.32,.53,.3],.05,.05,red,'oval',wool)
  span([-.45,.505,.2],[-.43,.51,.225],.1,.1,'#fff1dc','tube',wool)
}
function couchRight(rig) {
  couch(rig,1)
  // A round cushion with a moon, tucked where an elbow goes.
  const {b,disc}=rig, pad={skin:'moon',k:.02,fuzz:.5,rough:.9}, flat={skin:null,fuzz:.5,rough:.9}, x=.165, y=.64
  b(x,y,-.06,.29,.29,.13,'#3b3f82',false,0,0,'oval',pad)
  disc(x-.005,y,-.002,.085,.012,'#ffd66b',flat)
  disc(x+.034,y+.02,.002,.07,.014,'#3b3f82',flat)
}

// A ledge each. The front edge is padded, because somebody complained.
const stroke={
  F:[[-1,-1],[-1,1],[1,1],null,[-1,.1],[.6,.1]],
  M:[[-1,-1],[-1,1],[0,-.2],[1,1],[1,-1]]
}
function sill({b,span,rope},letter,frame,dark,cushion,light) {
  const board={rough:.5,skin:'board',k:.006}, down={skin:'cushion',k:.03,fuzz:.7,rough:.95}
  b(0,.8,-.11,1,.1,.78,frame,false,0,0,'box',board)
  span([-.5,.8,.27],[.5,.8,.27],.12,.12,frame,'tube',board)
  b(0,.73,-.12,.92,.05,.7,dark,false,0,0,'box',{...board,skin:'under'})
  // Corbels with a curl, sized for a much larger cat.
  for(const i of sides) {
    b(i*.33,.5,-.465,.13,.5,.07,dark,false,0,0,'box',{skin:'arm'+i,k:.012,rough:.5})
    rope(bend([[i*.33,.3,-.4],[i*.33,.38,-.27],[i*.33,.55,-.2],[i*.33,.7,.06]],2),.05,dark,{skin:'arm'+i,k:.03,rough:.5})
    b(i*.33,.33,-.33,.1,.12,.12,brass,false,0,0,'oval',shiny)
  }
  // Goose down, with a dent the size of a cat.
  b(0,.885,-.1,.86,.13,.62,cushion,false,0,0,'soft',down)
  for(const i of sides)b(0,.915,-.1+i*.25,.84,.075,.11,cushion,false,0,0,'soft',down)
  for(const i of sides)b(i*.36,.915,-.1,.11,.075,.6,cushion,false,0,0,'soft',down)
  b(0,.885,-.1,.9,.02,.7,light,false,0,0,'box',{skin:'cushion',paint:true})
  for(const i of sides)for(const j of sides)b(i*.415,.885,-.1+j*.295,.06,.06,.06,light,false,0,0,'oval',{skin:null,fuzz:.9,rough:.95})
  // The brass letter that settled the argument.
  b(0,.7,.312,.2,.2,.035,brass,false,0,0,'soft',{skin:'plate',k:.01,...metal})
  let from=null
  for(const p of stroke[letter]) {
    if(p&&from)span([from[0]*.045,.7+from[1]*.055,.336],[p[0]*.045,.7+p[1]*.055,.336],.024,.024,dark,'tube',crisp)
    from=p
  }
}

// A handful of books, spines out. Each entry is a colour, a width and a height.
const spines=({b},x,y,z,list,deep=.2,lean=0)=>{
  for(const [i,[color,w,h]] of list.entries()) {
    const last=lean&&i===list.length-1
    b(x+w/2+(last?h*.12:0),y+h/2-(last?.006:0),z,w-.006,h,deep,color,false,last?-lean:0,0,'box',{skin:null,rough:.7})
    if(h>.17)b(x+w/2+(last?h*.12:0),y+h*.72,z+deep/2,w-.004,.022,.012,brass,false,last?-lean:0,0,'box',crisp)
    x+=w
  }
}

function coffinbooks(rig) {
  const {b,span,post,disc}=rig, plum='#7a3b78', dark='#4d2450', violet='#b07ae0'
  // Six planks and a lining. The shoulders do the rest.
  const line=[[-.25,.045],[-.42,.67],[-.26,.955],[.26,.955],[.42,.67],[.25,.045]]
  const lining={skin:'lining',k:.004,fuzz:.5,rough:.8}
  b(0,.5,-.41,.84,.94,.05,violet,false,0,0,'box',lining)
  for(const i of sides) {
    b(i*.565,.92,-.41,.5,.8,.4,violet,false,i*.49,0,'box',{...lining,cut:true})
    b(i*.58,.29,-.41,.5,1.2,.4,violet,false,i*-.26,0,'box',{...lining,cut:true})
  }
  line.forEach(([x,y],i)=>{
    const [u,v]=line[(i+1)%6]
    span([x,y,-.17],[u,v,-.17],.06,.56,plum,'box',{skin:'case',k:.006,rough:.45})
    span([x,y,.105],[u,v,.105],.085,.035,dark,'box',{skin:'trim',k:.004,rough:.45})
    b(x*.985,y+(y>.9?-.01:y<.1?.012:0),.13,.05,.05,.03,brass,false,0,0,'oval',shiny)
  })
  for(const [y,w] of [[.33,.62],[.62,.76]])b(0,y,-.17,w,.035,.46,dark,false,0,0,'box',{skin:null,rough:.45})
  spines(rig,-.33,.638,-.1,[['#41c5aa',.07,.22],[berry,.05,.25],['#f2b34a',.075,.2]],.28)
  spines(rig,-.29,.348,-.1,[['#5a86e0',.07,.21],[cream,.045,.24],['#ee7a3c',.075,.19],[berry,.05,.23],['#2f9f97',.07,.22],['#f2b34a',.055,.2]],.28,.28)
  // The librarian. Has been here since the first late fee.
  const bone={skin:'skull',k:.02,rough:.6}, x=.13, y=.745, z=0
  b(x,y,z,.2,.18,.2,'#fff4e4',false,0,-.15,'oval',bone)
  b(x-.01,y-.075,z+.035,.12,.08,.12,'#fff4e4',false,0,-.15,'soft',bone)
  for(const i of sides)b(x-.012+i*.042,y-.005,z+.092,.05,.06,.03,ink,false,0,0,'oval',crisp)
  b(x-.014,y-.048,z+.1,.02,.026,.02,ink,false,0,0,'oval',crisp)
  span([x-.015,y+.085,z],[x-.015,y+.1,z],.17,.17,berry,'tube',{skin:'hat',k:.004,fuzz:.5})
  b(x-.02,y+.12,z,.13,.07,.13,berry,false,0,0,'oval',{skin:'hat',k:.004,fuzz:.5})
  // Lying down, like everybody else.
  for(const [i,[c,w,t]] of [['#8a5fc0',.36,.3],['#41c5aa',.3,.27],[cherry,.33,.25]].entries()) {
    b(-.01+i*.012,.085+i*.068,-.08,w,.062,t,c,false,0,i*.09-.06,'box',{skin:null,rough:.7})
    b(-.01+i*.012,.085+i*.068,-.066,w-.03,.044,t,'#fff4e0',false,0,i*.09-.06,'box',{skin:null,rough:.9})
  }
  disc(0,.905,.128,.045,.02,'#ffd66b',crisp)
  disc(.018,.915,.134,.037,.02,dark,crisp)
}

const flame=({b},x,y,z,s)=>{
  b(x,y,z,s*.62,s,s*.62,'#ffb43c',true,0,0,'oval',{skin:'flame',k:.012})
  b(x+s*.05,y+s*.42,z,s*.6,s*.3,s*.3,'#ffb43c',true,up-.12,0,'cone',{skin:'flame',k:.012})
}
// Wax that has been going for some time.
const taper=(rig,x,y,z,h,r,color=cream)=>{
  const {b,post}=rig, wax={skin:'wax',k:.012,rough:.45}
  post(x,y,z,h,r,color,wax)
  b(x+r*.5,y+h-.004,z+r*.3,r*1.5,r*.8,r*1.5,color,false,0,0,'oval',wax)
  b(x+r*.72,y+h*.72,z+r*.62,r*.62,h*.5,r*.62,color,false,0,0,'oval',wax)
  b(x-r*.95,y+h*.82,z+r*.3,r*.55,h*.34,r*.55,color,false,0,0,'oval',wax)
}
function candelabra(rig) {
  const {b,post,span,rope}=rig, metalwork='#5b5484', iron2={skin:'iron',k:.014,rough:.4,detail:'metal'}
  for(let i=0;i<3;i++) {
    const a=i*turn/3+up, c=Math.cos(a), s=Math.sin(a)
    rope(bend([[0,.2,0],[.12*c,.15,.12*s],[.24*c,.045,.24*s],[.32*c,.03,.32*s]],2),.03,metalwork,iron2)
    b(.33*c,.035,.33*s,.09,.07,.09,metalwork,false,0,0,'oval',iron2)
  }
  post(0,.12,0,.52,.028,metalwork,iron2)
  for(const [y,s] of [[.22,.1],[.4,.12],[.56,.1]])b(0,y,0,s,s*.7,s,metalwork,false,0,0,'oval',iron2)
  b(0,.65,0,.17,.06,.17,metalwork,false,0,0,'oval',iron2)
  taper(rig,0,.67,0,.17,.045)
  flame(rig,0,.89,0,.11)
  for(let i=0;i<4;i++) {
    const a=i*up+.5, c=Math.cos(a), s=Math.sin(a), h=[.16,.1,.19,.13][i]
    rope(bend([[0,.42,0],[.15*c,.35,.15*s],[.28*c,.39,.28*s],[.31*c,.49,.31*s]],3),.022,metalwork,iron2)
    b(.31*c,.515,.31*s,.15,.05,.15,metalwork,false,0,0,'oval',iron2)
    taper(rig,.31*c,.53,.31*s,h,.04)
    flame(rig,.31*c,.53+h+.05,.31*s,.095)
  }
  // It came down for the warmth, and stayed for the drama.
  b(0,.32,.075,.07,.06,.05,ink,false,0,0,'oval',{skin:'bat',k:.01,fuzz:.7})
  for(const i of sides) {
    span([i*.02,.33,.075],[i*.12,.3,.09],.09,.02,ink,'cone',{skin:'bat',k:.01,fuzz:.7})
    b(i*.014,.328,.1,.014,.018,.01,'#ffd66b',true,0,0,'oval',crisp)
  }
}

function mirror({b,rope,spot,hoop,span}) {
  const gilt='#f2b13c', gold={skin:'frame',k:.012,...metal}, z=-.44, y=.5
  // Flat to the back of the cell, so it hangs on whatever is there.
  b(0,y,z,.05,.86,.62,gilt,false,0,up,'tube',gold)
  b(0,y,z+.055,.12,.72,.48,gilt,false,0,up,'tube',{...gold,cut:true,k:.004})
  hoop(0,y,z+.035,.275,.395,.034,'#ffcf6a',gold,{steps:22,upright:true})
  spot(0,y,z+.004,.5,.74,.02,'#b9dcec',{skin:null,rough:.08,detail:'gloss'})
  // Two streaks of light, and somebody walking past.
  for(const [i,w,l] of [[-.07,.05,.42],[.015,.022,.34]])b(i,y+.08,z+.018,w,l,.006,'#f2fbff',false,-.5,0,'box',{skin:null,rough:.1})
  b(.1,.235,z+.02,.17,.2,.014,'#6d7fae',false,0,0,'oval',{skin:'who',k:.01,rough:.4})
  for(const i of sides)span([.1+i*.05,.3,z+.02],[.1+i*.075,.39,z+.02],.07,.014,'#6d7fae','cone',{skin:'who',k:.01,rough:.4})
  // Scrolls, four of them, all slightly too much.
  const curl=(x,h,s,t)=>rope(bend([[x,h,z+.03],[x+s*.09,h+t*.05,z+.04],[x+s*.12,h+t*.0,z+.045],[x+s*.075,h-t*.02,z+.05]],3),.026,gilt,gold)
  for(const i of sides) {
    curl(i*.05,.905,i,1); curl(i*.05,.095,i,-1)
    curl(i*.25,.69,i,1); curl(i*.25,.31,i,-1)
  }
  b(0,.93,z+.045,.13,.11,.07,'#ffcf6a',false,0,0,'oval',gold)
  for(const i of [-1,0,1])b(i*.045,.955-Math.abs(i)*.012,z+.055,.035,.075,.04,'#ffcf6a',false,i*-.4,0,'oval',gold)
  b(0,.075,z+.04,.09,.08,.06,'#ffcf6a',false,0,0,'oval',gold)
}

function porthole({b,disc,hoop,spot,span}) {
  const hull='#f2ddb4', z=.3
  b(0,.5,-.1,1,1,.8,hull,false,0,0,'box',{...crisp,rough:.4})
  for(const y of [.012,.988])b(0,y,.303,1,.024,.02,'#c9b795',false,0,0,'box',crisp)
  disc(0,.5,z+.02,.41,.07,'#8a5a2c',{skin:'ring',k:.01,...metal})
  hoop(0,.5,z+.045,.36,.36,.052,brass,{skin:'ring',k:.01,...metal},{steps:22,upright:true})
  for(let i=0;i<8;i++) {const a=(i+.5)*turn/8; b(.362*Math.cos(a),.5+.362*Math.sin(a),z+.095,.045,.045,.03,cream,false,0,0,'oval',shiny)}
  disc(0,.5,z+.035,.315,.07,'#ffc86a',crisp,true)
  // The captain is in.
  const shape=crisp, dark='#4a3560', f=z+.078
  spot(.01,.4,f,.29,.24,.016,dark,shape)
  b(.01,.27,f,.3,.1,.016,dark,false,0,0,'box',shape)
  for(const i of sides)span([.01+i*.08,.46,f],[.01+i*.118,.565,f],.11,.016,dark,'cone',shape)
  spot(.01,.605,f+.006,.34,.12,.02,'#fff4e4',shape)
  b(.01,.545,f+.012,.24,.045,.03,'#2b3a67',false,0,0,'box',shape)
  spot(.01,.575,f+.026,.045,.055,.012,brass,shape)
  for(const i of sides)spot(.01+i*.052,.42,f+.012,.04,.055,.012,'#ffd66b',shape,true)
  for(const i of sides)b(i*.46,.5,z+.01,.03,.03,.03,'#c9b795',false,0,0,'oval',shiny)
  // Hinge and dog.
  b(-.43,.5,z+.04,.07,.16,.08,brass,false,0,0,'soft',{skin:'hinge',k:.01,...metal})
  span([.36,.5,z+.05],[.46,.56,z+.08],.04,.04,brass,'tube',shiny)
}

function espresso({b,post,span,drum,hoop,disc}) {
  const copper='#d9774a', hot={skin:'tank',k:.012,...metal}, red='#c73359'
  b(0,.05,0,.82,.1,.66,ink,false,0,0,'box',{skin:'foot',k:.015,...enamel})
  b(0,.112,.17,.7,.03,.28,edge,false,0,0,'box',shiny)
  for(const i of sides)b(i*.4,.035,0,.07,.07,.5,brass,false,0,0,'soft',shiny)
  // Copper to the ceiling, in the grand manner.
  post(0,.1,-.12,.5,.235,copper,hot)
  b(0,.6,-.12,.47,.3,.47,copper,false,0,0,'oval',hot)
  for(const y of [.15,.34,.58])post(0,y,-.12,.035,.247,brass,{skin:null,...metal})
  drum('neck',0,.73,-.12,.05,.075,.045,brass,{...metal})
  // The eagle. He supervises.
  const bird={skin:'eagle',k:.014,...metal}, y=.86, z=-.12
  b(0,y-.02,z,.09,.13,.09,brass,false,0,0,'oval',bird)
  b(0,y+.065,z+.015,.065,.065,.07,'#ffd98a',false,0,0,'oval',bird)
  b(0,y+.06,z+.06,.05,.025,.025,'#ff8a3a',false,0,-up,'cone',crisp)
  for(const i of sides) {
    span([i*.02,y,z],[i*.22,y+.09,z-.02],.1,.035,brass,'cone',bird)
    span([i*.03,y-.02,z],[i*.18,y+.0,z-.02],.08,.03,brass,'cone',bird)
  }
  // Two of everything that matters.
  for(const i of sides) {
    span([i*.13,.42,.08],[i*.15,.42,.2],.075,.075,brass,'tube',shiny)
    post(i*.15,.345,.22,.1,.062,brass,shiny)
    post(i*.15,.315,.22,.04,.07,chrome,shiny)
    span([i*.15,.33,.28],[i*.15,.31,.45],.045,.045,red,'tube',{skin:null,rough:.4})
    drum('cup'+i,i*.15,.135,.22,.09,.045,.068,'#fff4e4',enamel)
    post(i*.15,.212,.22,.012,.058,'#6b3a24',crisp)
    b(i*.225,.185,.22,.06,.05,.02,'#fff4e4',false,0,0,'oval',crisp)
  }
  disc(0,.46,.12,.062,.04,cream,{skin:null,rough:.4})
  span([0,.46,.143],[.03,.49,.143],.012,.012,cherry,'box',crisp)
  hoop(0,.46,.125,.064,.064,.014,brass,{skin:'dial',k:.004,...metal},{steps:14,upright:true})
  for(const [p,q] of [[[.22,.42,0],[.35,.44,.08]],[[.35,.44,.08],[.36,.18,.15]]])span(p,q,.026,.026,chrome,'tube',shiny)
  b(.27,.42,-.03,.07,.07,.07,red,false,0,0,'oval',crisp)
}

function cakestand({b,post,span,hoop}) {
  const pink='#f79ac0', china={skin:'stand',k:.02,...enamel}, base=.4
  b(0,.045,0,.44,.11,.44,'#fff6ea',false,0,0,'oval',china)
  b(0,-.25,0,1,.5,1,'#fff6ea',false,0,0,'box',{...china,cut:true,k:.004})
  post(0,.05,0,.33,.05,'#fff6ea',china)
  b(0,.2,0,.15,.1,.15,'#8fe0d2',false,0,0,'oval',china)
  post(0,base-.05,0,.045,.42,'#fff6ea',china)
  hoop(0,base-.02,0,.415,.415,.02,'#8fe0d2',china,{steps:22})
  // Three layers. One guest could not wait.
  const cake={skin:'cake',k:.012,rough:.7}, out=(skin,color)=>b(.2,.56,.2,.36,.9,.36,color,false,0,.0,'box',{skin,cut:true,k:.003})
  post(0,base,0,.36,.29,'#ffd993',cake)
  for(const y of [.115,.235])post(0,base+y,0,.02,.35,'#fff6ea',{skin:'cake',paint:true,feather:.004})
  out('cake','#ffd993')
  // Icing over the top and down the sides, but not down the cut.
  const ice={skin:'icing',k:.022,rough:.35,detail:'gloss'}
  post(0,base+.33,0,.07,.315,pink,ice)
  for(let i=0;i<14;i++) {
    const a=i*turn/14, h=[.15,.08,.2,.12,.07,.18,.1][i%7], c=Math.cos(a), s=Math.sin(a)
    span([.3*c,base+.37,.3*s],[.305*c,base+.35-h,.305*s],.095,.065,pink,'tube',ice)
    b(.308*c,base+.35-h,.308*s,.095,.09,.07,pink,false,0,-a+up,'oval',ice)
  }
  out('icing',pink)
  for(let i=0;i<8;i++) {
    const a=i*turn/8+.4, x=.22*Math.cos(a), z=.22*Math.sin(a)
    if(x>.0&&z>.0)continue
    b(x,base+.42,z,.1,.08,.1,'#fff6ea',false,0,0,'oval',{skin:null,rough:.5})
    b(x,base+.475,z,.06,.06,.06,cherry,false,0,0,'oval',crisp)
  }
  // The evidence.
  b(.12,base+.012,.13,.05,.03,.04,'#ffd993',false,0,.5,'box',crisp)
  b(.2,base+.01,.07,.035,.025,.03,'#ffd993',false,0,1.1,'box',crisp)
}

function gumdrops({b,post}) {
  // Sugared, all but the ones that somebody licked.
  const drop=(x,z,r,h,color,i)=>{
    const skin='drop'+i, jelly={skin,k:.02,rough:.3,detail:'gloss'}
    post(x,.0,z,h*.42,r,color,jelly)
    b(x,h*.42,z,2*r,h*1.16,2*r,color,false,0,0,'oval',jelly)
    b(x,-.3,z,1,.6,1,color,false,0,0,'box',{...jelly,cut:true,k:.02})
    for(let j=0;j<7;j++) {
      const a=j*2.4+i, t=.25+.17*(j%4), c=Math.cos(t), s=Math.sin(t)
      b(x+r*c*Math.cos(a)*1.0,h*(.42+.58*s),z+r*c*Math.sin(a)*1.0,.028,.028,.028,'#ffffff',false,a,a,'box',{skin:null,rough:.5})
    }
  }
  drop(-.22,-.2,.23,.62,'#ff9a3c',0)
  drop(.24,-.17,.2,.48,'#7fd36a',1)
  drop(-.25,.24,.19,.42,'#a673e8',2)
  drop(.02,.13,.14,.32,'#ffd84a',3)
  drop(.33,.2,.13,.27,'#4fd0c4',4)
  // Where the red ones were.
  for(const [x,z,r] of [[.07,.38,.085],[.2,.39,.06]]) {
    post(x,.001,z,.008,r,'#e4506e',{skin:null,rough:.9})
    post(x,.004,z,.008,r*.72,'#f4c6d2',{skin:null,rough:.9})
  }
}

function lollipop(rig) {
  const {b,post,rope,bow,disc}=rig, pink='#ff6fa5', milk='#fff1dc', y=.63
  b(0,.045,0,.44,.13,.42,'#f4f2ff',false,0,0,'oval',{...cold,skin:'snow'})
  b(-.12,.05,.1,.2,.1,.18,'#f4f2ff',false,0,0,'oval',{...cold,skin:'snow'})
  b(0,-.25,0,1,.5,1,'#f4f2ff',false,0,0,'box',{...cold,skin:'snow',cut:true,k:.005})
  const stick={skin:'stick',k:.004,rough:.35,detail:'gloss'}
  post(0,.02,0,.36,.034,milk,stick)
  for(let i=0;i<5;i++)b(0,.09+i*.062,0,.12,.022,.12,pink,false,.5,0,'box',{skin:'stick',paint:true,feather:.003})
  // One line, round and round, to the edge.
  const candy={skin:'candy',k:.01,rough:.2,detail:'gloss'}
  disc(0,y,0,.355,.13,pink,candy)
  b(0,y,0,.71,.71,.19,pink,false,0,0,'oval',candy)
  for(const s of sides) {
    const line=[]
    for(let i=0;i<=30;i++) {const a=i*.42, r=.02+.3*i/30; line.push([r*Math.cos(a)*s,y+r*Math.sin(a),s*(.087-.03*(r/.32)**2)])}
    rope(line,.028,milk,{skin:'swirl'+s,k:.008,rough:.2,detail:'gloss'})
  }
  // Quality control.
  for(const [x,h] of [[.33,.9],[.38,.8],[.25,.98]])b(x,h,0,.17,.17,.9,milk,false,0,0,'oval',{skin:'candy',cut:true,k:.004})
  bow(0,.3,.05,.32,'#41c5aa','#1f8f7c',{tilt:.3})
}

function frosting({b}) {
  const sponge='#f0c07c', pink='#f79ac0', soft={skin:null,rough:.8}
  b(0,.45,0,.96,.9,.96,sponge,false,0,0,'box',soft)
  for(const y of [.27,.56])b(0,y,0,.972,.055,.972,'#fff3e0',false,0,0,'box',soft)
  // Flat on top, because something always goes on top.
  b(0,.945,0,1,.11,1,pink,false,0,0,'box',{skin:null,rough:.42})
  const ice={skin:'icing',k:.018,rough:.3,detail:'gloss'}
  for(let f=0;f<4;f++) {
    const c=[0,1,0,-1][f], s=[1,0,-1,0][f]
    for(let i=0;i<5;i++) {
      const u=-.4+i*.2, h=[.2,.34,.14,.42,.24,.3,.17][(i+f*2)%7]
      const x=c*.462+s*u, z=s*.462-c*u
      b(x,.9-h/2,z,c?.07:.12,h,c?.12:.07,pink,false,0,0,'soft',ice)
      b(x,.9-h,z,c?.07:.125,.12,s?.07:.125,pink,false,0,0,'oval',ice)
    }
  }
  // Sprinkles, thrown from a height.
  const colors=['#ffd84a','#41c5aa','#ffffff','#a673e8',cherry]
  for(let i=0;i<16;i++) {
    const a=i*2.399, r=.09+.027*i
    b(r*Math.cos(a)*.95,.996,r*Math.sin(a)*.95,.06,.012,.02,colors[i%5],false,0,i*1.7,'box',crisp)
  }
}

function blossom({b,rope,span,post}) {
  const bark='#8a5a4c', wood2={skin:'trunk',k:.03,rough:.8}, pink='#fb7fb1'
  // Bent, the way you get after a lot of wind.
  rope(bend([[.1,.06,.02],[.03,.16,.0],[-.09,.3,-.02],[-.07,.44,0],[.05,.54,.02]],2),.06,bark,wood2)
  for(const [x,z] of [[.23,.09],[.02,.12],[.18,-.11]])span([.1,.08,.02],[x,.02,z],.07,.07,bark,'cone',wood2)
  span([-.08,.38,-.01],[-.27,.52,.05],.06,.06,bark,'tube',wood2)
  span([.03,.52,.02],[.19,.62,.04],.055,.055,bark,'tube',wood2)
  span([.0,.5,0],[-.04,.68,-.1],.055,.055,bark,'tube',wood2)
  const cloud=(x,y,z,s,i)=>{
    const puff={skin:'cloud'+i,k:.035,fuzz:.7,rough:.9}
    b(x,y,z,.36*s,.27*s,.34*s,pink,false,0,0,'oval',puff)
    for(let j=0;j<6;j++) {
      const a=j*turn/6+i, r=.14*s
      b(x+r*Math.cos(a),y-.02*s+.035*s*(j%2),z+r*Math.sin(a),.2*s,.17*s,.2*s,j%3?pink:'#ff9ec6',false,0,0,'oval',puff)
    }
    b(x+.02*s,y+.1*s,z,.23*s,.16*s,.22*s,'#ffa6cb',false,0,0,'oval',puff)
    // A few that you can count.
    for(let j=0;j<4;j++) {
      const a=j*1.7+i*.8+.3, c=Math.cos(a), q=Math.sin(a)
      b(x+.17*s*c,y+.07*s,z+.17*s*q,.07,.05,.07,'#fff4f8',false,0,0,'oval',{skin:null,rough:.7})
      b(x+.2*s*c,y+.085*s,z+.2*s*q,.026,.026,.026,'#ffcb4a',false,0,0,'oval',crisp)
    }
  }
  cloud(-.24,.62,.05,.95,0)
  cloud(.2,.72,.05,1.12,1)
  cloud(-.03,.83,-.14,.86,2)
  for(const [x,z,r] of [[-.3,.2,.4],[-.1,.33,1.2],[.3,.3,2],[.36,-.05,.1],[-.38,-.1,.9],[-.2,-.3,2.4]])
    b(x,.012,z,.07,.016,.05,'#ffb9d4',false,0,r,'oval',crisp)
}

function roses({b,rope,span}) {
  const white='#fff1e0', z=-.44, slat={skin:null,rough:.6}
  for(const x of [-.36,-.12,.12,.36])b(x,.49,z,.045,.96,.035,white,false,0,0,'box',slat)
  for(const y of [.14,.38,.62,.86])b(0,y,z+.03,.96,.045,.03,white,false,0,0,'box',slat)
  const vine={skin:'vine',k:.01,rough:.7}, green='#2f8a56'
  rope(bend([[-.3,.01,z+.07],[-.18,.2,z+.07],[-.33,.42,z+.075],[-.14,.62,z+.07],[-.26,.86,z+.07],[-.05,.94,z+.07]],3),.022,green,vine)
  rope(bend([[.28,.01,z+.07],[.36,.24,z+.07],[.13,.42,z+.075],[.33,.64,z+.07],[.18,.88,z+.07]],3),.022,green,vine)
  rope(bend([[-.18,.2,z+.07],[.02,.24,z+.075],[.13,.42,z+.075]],3),.018,green,vine)
  const leaf=(x,y,a,s=1)=>b(x,y,z+.095,.15*s,.085*s,.03,'#4cb079',false,a,.2,'oval',{skin:null,rough:.5})
  for(const [x,y,a] of [[-.36,.26,.6],[-.05,.33,-.5],[-.4,.55,2.4],[-.03,.68,.4],[.42,.38,.8],[.02,.5,2.6],[.4,.76,.5],[.06,.8,-.4],[-.34,.94,.3],[.22,.13,2.5]])leaf(x,y,a)
  // Outer petals, inner petals, and a twist.
  const rose=(x,y,s,color,i)=>{
    const petal={skin:'rose',k:.008,rough:.55,fuzz:.2}, f=z+.12
    for(let j=0;j<5;j++) {const a=j*turn/5+i; b(x+.055*s*Math.cos(a),y+.055*s*Math.sin(a),f,.13*s,.13*s,.09*s,color,false,0,0,'oval',petal)}
    b(x,y,f+.04*s,.13*s,.13*s,.09*s,'#f0587c',false,0,0,'oval',{...petal,skin:'heart'})
    b(x+.012*s,y+.008*s,f+.05*s,.07*s,.07*s,.09*s,'#ff9ab0',false,0,0,'oval',{skin:'heart',paint:true,feather:.006})
  }
  rose(-.2,.47,1.15,berry,0); rose(.25,.52,1.25,berry,1); rose(-.12,.79,1.05,berry,2); rose(.3,.2,1,berry,3); rose(-.29,.12,.9,berry,4); rose(.2,.88,.9,berry,5); rose(-.4,.72,.75,berry,6)
}

function tombstone({b,span,disc,post,lean}) {
  const stone2='#9a93b8', rock={skin:'stone',k:.02,rough:.85}, t=-.09
  b(0,.05,-.02,.86,.1,.62,'#5a8a55',false,0,0,'soft',{skin:'turf',k:.03,fuzz:.8,rough:.95})
  b(.03,.09,-.12,.7,.12,.34,'#7f789e',false,t*.4,0,'box',rock)
  b(.02,.39,-.12,.58,.6,.19,stone2,false,t,0,'box',rock)
  b(.052,.68,-.12,.19,.58,.58,stone2,false,t,up,'tube',rock)
  // A house, carved with some optimism. Still available.
  const f=.008, line=(p,q,w=.026)=>span([...p,f],[...q,f],w,.012,'#4f4870','box',crisp)
  line([-.115,.575],[.05,.71]); line([.05,.71],[.19,.55]); line([-.07,.6],[-.095,.38]); line([.16,.575],[.135,.355]); line([-.095,.38],[.135,.355])
  b(.03,.43,f,.07,.12,.014,'#4f4870',false,t,0,'box',crisp)
  line([-.23,.7],[-.17,.6],.014); line([-.17,.6],[-.22,.52],.014)
  // The agent's rosette.
  const satinRed={skin:'rosette',k:.006,...satin}
  for(const i of sides)span([.24+i*.02,.7,.02],[.24+i*.075,.5+.03*i,.045],.075,.018,'#98173e','box',{skin:null,...satin})
  for(let i=0;i<10;i++) {const a=i*turn/10; b(.24+.075*Math.cos(a),.72+.075*Math.sin(a),.02,.075,.075,.045,cherry,false,0,0,'oval',satinRed)}
  disc(.24,.72,.04,.062,.05,cream,{skin:null,rough:.5})
  // Percent sign: the only number anybody reads.
  for(const i of sides)b(.24+i*.026,.72-i*.022,.068,.024,.024,.012,berry,false,0,0,'oval',crisp)
  span([.215,.69,.067],[.265,.75,.067],.01,.01,berry,'box',crisp)
  for(const [x,z,h,r] of [[-.3,.2,.13,.2],[-.24,.23,.17,-.1],[-.34,.12,.1,.4],[.34,.16,.13,-.3],[.28,.23,.1,.1],[.38,.05,.15,-.2]])
    span([x,.05,z],[x+r*.15,.07+h,z],.05,.03,'#6fa863','cone',{skin:null,rough:.9})
  // Fresh flowers. Somebody is very keen.
  for(const [x,z,c] of [[-.12,.24,'#ffd84a'],[-.04,.27,'#ff8fc0'],[.05,.245,'#ffffff']]) {
    span([x*.6,.08,.2],[x,.17,z],.018,.018,'#3f7d4a','tube',crisp)
    b(x,.19,z,.075,.06,.075,c,false,0,0,'oval',{skin:null,rough:.7})
    b(x,.215,z+.008,.03,.03,.03,'#a5682c',false,0,0,'oval',crisp)
  }
}

function scratcher({b,post,rope,span}) {
  const green='#3fae72', pale='#6fd094', rope2={skin:'cactus',k:.025,fuzz:.55,rough:.95}
  post(0,0,0,.055,.36,'#e8a0bd',{skin:'foot',k:.015,fuzz:.8,rough:.95})
  b(0,.055,0,.64,.05,.64,'#f3b8cf',false,0,0,'oval',{skin:'foot',k:.015,fuzz:.8,rough:.95})
  post(0,.05,0,.7,.13,green,rope2)
  b(0,.75,0,.26,.24,.26,green,false,0,0,'oval',rope2)
  const arm=(s,y,h)=>rope(bend([[s*.08,y,0],[s*.24,y+.01,0],[s*.29,y+.1,0],[s*.29,y+h,0]],2),.072,green,rope2)
  arm(-1,.42,.24); arm(1,.3,.3)
  // Wound by hand, badly at the bottom.
  for(let i=0;i<13;i++)b(0,.09+i*.062,0,.5-(i>10)*.2,.026,.5,pale,false,.06*(i%3-1),0,'box',{skin:'cactus',paint:true,feather:.006})
  for(const [x,y] of [[-.29,.5],[-.29,.57],[-.29,.64],[.29,.4],[.29,.47],[.29,.54]])b(x,y,0,.2,.022,.2,pale,false,0,0,'box',{skin:'cactus',paint:true,feather:.006})
  // One pink flower, on top where nobody can reach it. They have tried.
  for(let i=0;i<6;i++) {const a=i*turn/6; span([.02*Math.cos(a),.865,.02*Math.sin(a)],[.13*Math.cos(a),.93,.13*Math.sin(a)],.09,.04,'#ff6fa5','oval',{skin:'flower',k:.01,rough:.6})}
  b(0,.905,0,.075,.06,.075,'#ffd84a',false,0,0,'oval',crisp)
  // Where the work gets done.
  for(const [x,y,l,a] of [[.03,.27,.14,.3],[-.05,.22,.12,-.5],[.07,.19,.1,.8],[-.02,.33,.1,-.9]])
    span([x,y,.13],[x+l*Math.sin(a),y-l*.7,.2],.018,.018,pale,'cone',{skin:null,rough:.95})
  // A mouse on a string. He signed something.
  span([-.29,.47,.05],[-.29,.25,.13],.01,.01,cream,'tube',crisp)
  const m={skin:'mouse',k:.012,fuzz:.8,rough:.9}
  b(-.29,.2,.13,.11,.14,.1,'#b9b0cc',false,0,0,'oval',m)
  b(-.29,.265,.145,.09,.08,.085,'#b9b0cc',false,0,0,'oval',m)
  for(const i of sides) {
    b(-.29+i*.045,.3,.14,.055,.055,.02,'#ff9ab8',false,0,0,'oval',crisp)
    b(-.29+i*.02,.27,.188,.016,.02,.012,ink,false,0,0,'oval',crisp)
  }
}

function heatrock({b,post,span,disc}) {
  const rock='#8a7f9c', hot='#ff8a3c', slab={skin:'rock',k:.03,rough:.85}
  // It glows from underneath. So would you.
  b(0,.03,0,.8,.05,.72,hot,true,0,0,'soft',{skin:'glow',k:.02})
  b(-.03,.19,-.02,.86,.24,.78,rock,false,0,.1,'soft',slab)
  b(.1,.17,.06,.72,.22,.72,rock,false,0,-.35,'soft',slab)
  b(-.18,.16,.12,.5,.2,.5,rock,false,0,.6,'soft',slab)
  b(0,.63,0,1.4,.6,1.4,rock,false,0,0,'box',{...slab,cut:true,k:.02})
  b(0,-.24,0,1.4,.6,1.4,rock,false,0,0,'box',{...slab,cut:true,k:.02})
  // Worn smooth in the shape of a very long nap.
  b(0,.33,0,.62,.05,.56,'#b3a6bf',false,0,0,'oval',{skin:'rock',paint:true,feather:.05})
  for(const [x,z,r,l] of [[-.14,.405,.12,.2],[.2,.4,-.3,.16],[.405,.1,1.4,.2],[-.405,-.05,1.75,.18]])
    b(x,.11,z,l,.022,.05,hot,true,.25*Math.sin(x*20),r,'box',crisp)
  // By appointment.
  b(.02,.2,.42,.34,.13,.03,'#8a5a2c',false,0,0,'soft',{skin:'plate',k:.004,...metal})
  b(.02,.2,.432,.3,.095,.03,brass,false,0,0,'soft',{skin:'plate2',k:.004,...metal})
  const c='#7a3b78', f=.45
  b(.02,.18,f,.11,.024,.01,c,false,0,0,'box',crisp)
  for(const i of [-1,0,1])span([.02+i*.04,.19,f],[.02+i*.048,.232-(i?.008:0),f],.036,.01,c,'cone',crisp)
  for(const i of sides)b(.02+i*.125,.2,f,.018,.018,.012,'#fff1c9',false,0,0,'oval',crisp)
  // A small cushion for the head, with tassels. Not negotiable.
  const pad={skin:'pad',k:.02,...velvet}
  b(-.22,.355,-.2,.3,.09,.26,berry,false,0,.35,'soft',pad)
  for(const i of sides) for(const j of sides) {
    const x=i*.15, z=j*.13, q=.35
    b(-.22+x*Math.cos(q)+z*Math.sin(q),.35,-.2+z*Math.cos(q)-x*Math.sin(q),.045,.045,.045,brass,false,0,0,'oval',{skin:null,...satin})
  }
}

function yarn({b,span,rope}) {
  const wool={skin:'ball',k:.006,fuzz:.7,rough:.95,detail:'knit'}, red='#d8386a', light='#f0668e', y=.33, r=.31
  b(0,y,0,2*r,2*r,2*r,red,false,0,0,'oval',wool)
  // Wound in three directions, as tradition and one cat demand.
  const wrap=(a,t,o,c)=>{
    const u=[Math.cos(a),0,-Math.sin(a)], v=[Math.sin(a)*Math.sin(t),Math.cos(t),Math.cos(a)*Math.sin(t)], n=[Math.sin(a)*Math.cos(t),-Math.sin(t),Math.cos(a)*Math.cos(t)]
    const q=Math.sqrt(r*r-o*o)+.008
    rope(Array.from({length:17},(_,i)=>{const s=i*turn/16; return [0,1,2].map(k=>(k===1?y:0)+q*(Math.cos(s)*u[k]+Math.sin(s)*v[k])+o*n[k])}),.021,c,wool)
  }
  for(const [a,t] of [[.5,.35],[2.2,-.5],[1.2,1.25]]) for(const o of [-.1,-.04,.02,.08])wrap(a,t,o,o===.02?light:red)
  // The loose end. It gets everywhere.
  rope(bend([[.2,.13,.2],[.3,.03,.3],[.2,.024,.42],[-.02,.024,.39],[-.18,.024,.43],[-.34,.024,.36],[-.4,.024,.22],[-.3,.024,.18]],3),.02,red,{skin:'tail',k:.006,fuzz:.7,rough:.95})
  for(const [p,q,c] of [[[-.24,.2,.12],[.33,.86,-.24],'#f3c98b'],[[.26,.22,.14],[-.31,.9,-.2],'#f3c98b']]) {
    span(p,q,.03,.03,c,'tube',{skin:null,...wood})
    b(q[0],q[1],q[2],.075,.075,.075,'#41c5aa',false,0,0,'oval',{skin:null,...enamel})
  }
  // What it is going to be, one day.
  const knit={skin:'work',k:.01,fuzz:.7,rough:.95,detail:'knit'}
  b(-.2,.7,-.1,.2,.2,.05,light,false,.5,.3,'soft',knit)
  for(const t of [-.05,.02])b(-.2+t*.5,.7+t,-.1,.3,.03,.2,'#fff1dc',false,.5,.3,'box',{skin:'work',paint:true})
}

function cello({b,span,post,rope,disc}) {
  const amber='#c76a32', dark='#7a3a22', body={skin:'body',k:.03,detail:'gloss',rough:.28}, t=.1
  // Leans back a little, like anybody who has carried it upstairs.
  const at=(y,z=0)=>[0,y,z-t*(y-.1)]
  for(const [y,w,h] of [[.27,.5,.4],[.52,.4,.32]])b(0,y,-t*(y-.1),.15,h,w,amber,false,0,up,'tube',body)
  b(0,.4,-t*.3,.36,.3,.15,amber,false,0,0,'box',body)
  for(const i of sides)b(i*.255,.43,-t*.33,.16,.15,.5,amber,false,0,0,'oval',{...body,cut:true,k:.012})
  b(0,.66,-t*.56+.02,.07,.16,.08,dark,false,0,0,'box',crisp)
  // Belly details: tailpiece, bridge, f-holes.
  const f=y=>-t*(y-.1)+.082
  b(0,.2,f(.2)+.012,.075,.19,.02,ink,false,0,0,'box',crisp)
  b(0,.36,f(.36)+.016,.15,.045,.03,'#f0c07c',false,0,0,'box',crisp)
  for(const i of sides) {
    span([i*.095,.31,f(.31)],[i*.075,.43,f(.43)],.02,.012,ink,'box',crisp)
    b(i*.1,.305,f(.305),.035,.035,.014,ink,false,0,0,'oval',crisp)
    b(i*.07,.435,f(.435),.03,.03,.014,ink,false,0,0,'oval',crisp)
  }
  span([0,.45,f(.45)+.012],[0,.88,f(.88)-.02],.05,.024,ink,'box',crisp)
  span([0,.6,-.07],[0,.92,-.1],.045,.05,dark,'box',crisp)
  for(const i of [-1.5,-.5,.5,1.5])span([i*.014,.28,f(.28)+.03],[i*.01,.88,f(.88)-.004],.006,.006,'#fff1c9','box',crisp)
  rope([[0,.9,-.09],[0,.95,-.105],[0,.965,-.075],[0,.94,-.06],[0,.925,-.075]],.027,dark,{skin:'scroll',k:.006,detail:'gloss',rough:.3})
  for(const i of sides) for(const y of [.86,.91])span([i*.015,y,-.09],[i*.08,y,-.09],.026,.026,ink,'tube',crisp)
  // Dressed for the platform.
  const scarf={skin:'scarf',k:.015,fuzz:.7,rough:.95,detail:'knit'}, teal2='#41c5aa'
  b(0,.7,-.055,.17,.09,.17,teal2,false,.1,0,'soft',scarf)
  span([.05,.69,.03],[.13,.5,.09],.09,.035,teal2,'box',scarf)
  for(const y of [.55,.61])b(.1,y,.07,.2,.022,.12,'#fff1dc',false,.4,0,'box',{skin:'scarf',paint:true})
  // Stand, spike, and the bow, on its break.
  const iron2={skin:null,...metal}
  for(const [x,z] of [[-.27,.2],[.27,.2],[0,-.33]])span([0,.13,-.08],[x,.02,z],.03,.03,edge,'tube',iron2)
  post(0,0,0,.1,.012,chrome,shiny)
  span([.33,.02,.13],[.2,.74,-.02],.022,.022,dark,'tube',{skin:null,...wood})
  span([.35,.03,.15],[.225,.73,0],.008,.014,'#fff6ea','box',crisp)
  b(.33,.09,.14,.04,.07,.035,ink,false,.18,0,'box',crisp)
}

function mushrooms({b,span,post,rope}) {
  const mint='#2fc79a', stalk='#f3ecd8', y0=.05
  b(0,.03,0,.8,.13,.7,'#4d7d54',false,0,0,'oval',{skin:'moss',k:.03,fuzz:.9,rough:.95})
  b(.2,.04,.14,.42,.13,.36,'#5a8f5c',false,0,0,'oval',{skin:'moss',k:.03,fuzz:.9,rough:.95})
  b(0,-.25,0,1.2,.5,1.2,'#4d7d54',false,0,0,'box',{skin:'moss',cut:true,k:.005})
  const one=(x,z,h,r,lean,i,face)=>{
    const u=x+lean, cap={skin:'cap'+i,k:.012,rough:.35}
    rope(bend([[x,y0,z],[x+lean*.2,h*.45,z],[u,h,z]],2),r*.27,stalk,{skin:'stem'+i,k:.015,rough:.7})
    b(u,h,z,2*r,r*1.25,2*r,mint,false,-lean*1.5,0,'oval',cap)
    b(u,h-r*.72,z,3*r,r*1.2,3*r,mint,false,-lean*1.5,0,'box',{...cap,cut:true,k:.02})
    // The light is under the cap, where a small person would want it.
    b(u,h-r*.1,z,1.72*r,.035,1.72*r,'#7dffd0',true,-lean*1.5,0,'oval',crisp)
    for(let j=0;j<6;j++) {
      const a=j*2.4+i, q=.2+.62*(j/6)
      b(u+r*q*Math.cos(a),h+r*.3,z+r*q*Math.sin(a),r*(.34-.03*j),r,r*(.34-.03*j),'#f4fffb',true,0,0,'oval',{...cap,paint:true,feather:.006})
    }
    if(face) {
      for(const s of sides)b(u-.01+s*.035,h*.56,z+r*.27,.026,.034,.02,ink,false,0,0,'oval',crisp)
      b(u-.01,h*.5,z+r*.28,.03,.014,.014,'#c7806a',false,0,0,'oval',crisp)
      for(const s of sides)b(u-.01+s*.065,h*.51,z+r*.225,.03,.02,.02,'#f4a8a0',false,0,0,'oval',crisp)
    }
  }
  one(-.1,-.08,.66,.31,-.05,0,true)
  one(.24,-.02,.4,.2,.06,1)
  one(.02,.27,.24,.145,-.02,2)
  // Somebody small lives round the back, and has put a door on it.
  b(-.115,.16,.0,.085,.15,.03,'#c73359',false,0,0,'soft',crisp)
  b(-.09,.155,.022,.016,.016,.012,brass,false,0,0,'oval',crisp)
}

function sunflowers({b,span,rope,drum,post,hoop}) {
  const blue='#5a8fd0', yellow='#ffc629', stemc='#3f9a5a'
  drum('pail',0,0,0,.28,.16,.225,blue,{rough:.3,detail:'metal'})
  hoop(0,.275,0,.222,.222,.017,'#86b4e6',{skin:'lip',k:.004,rough:.3,detail:'metal'},{steps:18})
  post(0,.235,0,.02,.205,'#4a2e2c',{skin:null,rough:1})
  hoop(0,.2,.0,.235,.235,.008,'#dbe8f6',{skin:'wire',k:.004,rough:.3,detail:'metal'},{from:.05,to:.45,steps:8})
  const bloom=(stem,x,y,z,r,yaw,pitch,i)=>{
    rope(bend(stem,3),.022,stemc,{skin:'stem'+i,k:.012,rough:.7})
    // Two rows of petals round a face the size of a biscuit.
    const n=[Math.sin(yaw)*Math.cos(pitch),Math.sin(pitch),Math.cos(yaw)*Math.cos(pitch)], u=[Math.cos(yaw),0,-Math.sin(yaw)]
    const v=[n[1]*u[2]-n[2]*u[1],n[2]*u[0]-n[0]*u[2],n[0]*u[1]-n[1]*u[0]]
    const on=(a,q,o)=>[x,y,z].map((c,k)=>c+q*(Math.cos(a)*u[k]+Math.sin(a)*v[k])+o*n[k])
    for(let j=0;j<11;j++) {
      const a=j*turn/11, p=on(a,r*.38,0), q=on(a,r*(1.02-.08*(j%2)),.02)
      span(p,q,r*.46,.028,j%2?yellow:'#ffb21f','oval',{skin:'petals'+i,k:.008,rough:.6})
    }
    const c=on(0,0,.01), d=on(0,0,.045)
    span(c,d,r*.98,r*.98,'#6b3a24','tube',{skin:null,rough:.95})
    span(d,on(0,0,.052),r*.6,r*.6,'#8f5530','tube',{skin:null,rough:.95})
  }
  bloom([[-.06,.24,0],[-.14,.44,-.02],[-.16,.6,-.04],[-.17,.7,-.03]],-.18,.73,.03,.215,-.35,.25,0)
  bloom([[.05,.24,-.04],[.12,.5,-.1],[.13,.7,-.13],[.14,.77,-.12]],.15,.79,-.06,.19,.25,.35,1)
  // This one has heard the story before.
  bloom([[.08,.24,.05],[.2,.42,.08],[.27,.5,.13],[.3,.46,.2]],.295,.43,.235,.165,.5,-.75,2)
  for(const [p,q] of [[[-.12,.4,0],[-.32,.46,.08]],[[.09,.42,-.07],[.3,.36,-.2]],[[-.04,.3,.05],[-.12,.34,.27]]])span(p,q,.12,.025,'#4cb079','oval',{skin:null,rough:.5})
}

function newsbox({b,span,post,lean}) {
  const yellow='#ffc62e', dark='#3a3358', paint={skin:'box',k:.015,rough:.3,detail:'gloss'}
  b(0,.03,0,.6,.06,.5,dark,false,0,0,'box',{skin:null,rough:.5})
  for(const i of sides)b(i*.2,.13,0,.07,.18,.3,dark,false,0,0,'box',crisp)
  b(0,.52,-.02,.72,.62,.52,yellow,false,0,0,'box',paint)
  b(0,.845,-.03,.74,.05,.54,yellow,false,0,0,'soft',{...paint,skin:'lid'})
  // Today's front page: a very good dog.
  b(0,.6,.245,.58,.36,.03,dark,false,0,0,'box',{skin:'door',k:.01,rough:.4})
  b(0,.6,.262,.5,.3,.012,'#fff6e2',false,0,0,'box',{skin:null,rough:.9})
  b(0,.715,.27,.44,.045,.008,dark,false,0,0,'box',crisp)
  for(const [x,y,w] of [[-.12,.655,.2],[-.12,.62,.2],[-.12,.585,.16],[-.12,.55,.2],[-.12,.515,.13]])b(x-.1+w/2,y,.27,w,.013,.008,'#8b7f98',false,0,0,'box',crisp)
  b(.115,.585,.27,.17,.17,.008,'#9fd0e6',false,0,0,'box',crisp)
  b(.115,.575,.278,.1,.11,.014,'#e9e2ea',false,0,0,'oval',crisp)
  for(const i of sides) {
    b(.115+i*.05,.575,.282,.035,.085,.014,'#5a5068',false,i*.25,0,'oval',crisp)
    b(.115+i*.02,.59,.288,.014,.016,.008,ink,false,0,0,'oval',crisp)
  }
  b(.115,.565,.29,.022,.016,.01,ink,false,0,0,'oval',crisp)
  b(.115,.545,.29,.02,.024,.008,'#ff7f9c',false,0,0,'oval',crisp)
  // Handle, coin slot, and a rate card nobody has updated.
  span([-.13,.37,.27],[.13,.37,.27],.045,.045,chrome,'tube',shiny)
  for(const i of sides)span([i*.13,.37,.22],[i*.13,.37,.27],.04,.04,chrome,'tube',shiny)
  b(.27,.8,.25,.1,.05,.03,chrome,false,0,0,'soft',shiny)
  b(-.361,.55,-.02,.012,.26,.34,'#ff5f6d',false,0,0,'box',crisp)
  b(-.366,.55,-.02,.014,.07,.24,'#fff6e2',false,0,0,'box',crisp)
  // Snow, settled, and one paper that got out.
  const snow2={...cold,skin:'snow',k:.04}
  b(-.03,.895,-.04,.66,.1,.46,'#f4f2ff',false,0,0,'soft',snow2)
  b(.12,.93,-.08,.36,.09,.3,'#f4f2ff',false,0,0,'oval',snow2)
  lean(.36,.18,.21,.2,.27,.035,-1.25,'#fff6e2',{skin:'loose',k:.008,rough:.9})
  lean(.36,.26,.202,.16,.03,.05,-1.25,dark,{skin:'loose',paint:true})
}

function nutcracker({b,post,span,drum,disc,rope}) {
  const red='#cc2f48', navy='#2b3a67', gloss={rough:.3,detail:'gloss'}, skin2='#f3b995', white='#fffaf0'
  b(0,.03,0,.5,.06,.42,'#2f7a55',false,0,0,'box',{skin:'base',k:.01,...gloss})
  b(0,.065,0,.44,.02,.36,brass,false,0,0,'box',crisp)
  for(const i of sides) {
    // Boots, trousers, and arms kept strictly at his sides.
    b(i*.085,.1,.035,.125,.08,.19,ink,false,0,0,'soft',{skin:'boots',k:.01,...enamel})
    post(i*.085,.09,0,.13,.06,ink,{skin:'boots',k:.01,...enamel})
    post(i*.085,.22,0,.13,.062,white,{skin:'legs',k:.004,...gloss})
    b(i*.215,.45,0,.095,.27,.115,red,false,i*.09,0,'soft',{skin:'arms',k:.01,...gloss})
    b(i*.232,.3,.01,.085,.075,.095,white,false,0,0,'oval',{skin:'legs',k:.004,...gloss})
    b(i*.225,.345,.005,.11,.03,.125,brass,false,0,0,'box',crisp)
    b(i*.2,.585,0,.15,.045,.15,brass,false,0,0,'oval',{skin:'epaulettes',k:.004,...metal})
    for(let j=0;j<4;j++)b(i*.25-i*.012*Math.abs(j-1.5),.555,-.05+j*.034,.016,.05,.022,brass,false,0,0,'box',crisp)
  }
  b(0,.46,0,.34,.27,.24,red,false,0,0,'soft',{skin:'coat',k:.015,...gloss})
  b(0,.35,0,.35,.09,.25,red,false,0,0,'soft',{skin:'coat',k:.015,...gloss})
  b(0,.375,0,.36,.042,.262,ink,false,0,0,'box',{skin:null,...enamel})
  b(0,.375,.13,.07,.06,.02,brass,false,0,0,'box',shiny)
  for(const y of [.44,.5])for(const i of sides) {
    b(i*.06,y,.12,.03,.03,.02,brass,false,.78,0,'box',shiny)
  }
  for(const y of [.44,.5])b(0,y,.115,.12,.012,.02,brass,false,0,0,'box',crisp)
  // The face. Mostly teeth and beard.
  b(0,.68,0,.24,.2,.21,skin2,false,0,0,'soft',{skin:'head',k:.015,rough:.4})
  const wool={skin:'beard',k:.02,fuzz:.8,rough:.95}
  b(0,.57,.09,.19,.13,.09,white,false,0,0,'oval',wool)
  b(0,.52,.11,.11,.1,.07,white,false,0,0,'oval',wool)
  for(const i of sides) {
    b(i*.115,.67,-.01,.07,.17,.18,white,false,0,0,'oval',{...wool,skin:'hair'})
    span([i*.012,.665,.12],[i*.105,.685,.095],.04,.04,white,'lock',{skin:'moustache',k:.008,fuzz:.7,rough:.9})
    b(i*.052,.725,.103,.042,.046,.02,'#ffffff',false,0,0,'oval',crisp)
    b(i*.052,.722,.112,.022,.028,.014,navy,false,0,0,'oval',crisp)
    b(i*.055,.757,.105,.06,.016,.02,white,false,i*-.25,0,'box',crisp)
    b(i*.085,.69,.098,.045,.035,.02,'#f08a7a',false,0,0,'oval',crisp)
  }
  b(0,.705,.12,.045,.055,.05,'#ee9f7c',false,0,0,'oval',crisp)
  b(0,.63,.125,.085,.036,.02,ink,false,0,0,'box',crisp)
  for(let i=0;i<4;i++)b(-.03+i*.02,.635,.134,.016,.024,.01,'#ffffff',false,0,0,'box',crisp)
  // Hat, with a plume he polishes.
  post(0,.775,0,.175,.115,navy,{skin:'hat',k:.01,...gloss})
  post(0,.945,0,.02,.13,navy,{skin:'hat',k:.01,...gloss})
  post(0,.775,0,.03,.12,brass,{skin:null,...metal})
  b(0,.785,.1,.17,.02,.09,ink,false,0,0,'soft',{skin:null,...enamel})
  disc(0,.865,.115,.038,.02,brass,shiny)
  b(0,.925,.115,.045,.1,.045,red,false,0,0,'oval',{skin:null,fuzz:.9,rough:.95})
  // Tonight's opponent.
  b(.2,.115,.13,.09,.085,.08,'#b07a48',false,0,0,'oval',{skin:'nut',k:.006,rough:.8})
  b(.2,.115,.13,.12,.012,.12,'#7a4a2c',false,.3,0,'box',{skin:'nut',paint:true})
}

function menorah(rig) {
  const {b,post,hoop}=rig, gold='#f2b13c', gilt={skin:'brass',k:.012,...metal}, top=.6
  post(0,0,0,.045,.2,gold,gilt)
  post(0,.04,0,.035,.14,gold,gilt)
  b(0,.09,0,.14,.1,.14,gold,false,0,0,'oval',gilt)
  post(0,.08,0,top-.02,.024,gold,gilt)
  for(const y of [.2,.32,.44])b(0,y,0,.085,.06,.085,'#ffcf6a',false,0,0,'oval',gilt)
  // Eight arms of one height, and the helper above them.
  for(const r of [.105,.205,.305,.405])hoop(0,top,0,r,r*1.05,.019,gold,gilt,{from:.5,to:1,steps:8+Math.round(r*10),upright:true})
  const colors=['#fff6e2','#6f9fe8']
  for(let i=-4;i<=4;i++) {
    const x=i*.1+(i?Math.sign(i)*.005:0), y=i?top:top+.09
    b(x,y+.005,0,.085,.04,.085,'#ffcf6a',false,0,0,'oval',gilt)
    b(x,y+.1,0,.032,.17,.032,colors[Math.abs(i)%2],false,0,0,'box',{skin:null,rough:.45})
    flame(rig,x,y+.215,0,.07)
  }
  // A small star where the arms meet.
  for(const a of [0,1])for(let j=0;j<3;j++) {
    const p=j*turn/3+up+a*Math.PI, q=p+turn/3
    rig.span([.055*Math.cos(p),.32+.055*Math.sin(p),.05+a*.006],[.055*Math.cos(q),.32+.055*Math.sin(q),.05+a*.006],.014,.012,'#ffe2a0','box',shiny)
  }
}

function stockings({b,span,rope,post,paw}) {
  const z=-.41, wool={fuzz:.7,rough:.95,detail:'knit',k:.02}
  b(0,.93,z,1,.09,.16,walnut,false,0,0,'box',{skin:null,...wood})
  b(0,.985,z,1,.03,.18,oak,false,0,0,'box',{skin:null,...wood})
  // Three proper stockings, and one that is technically a tube.
  const sock=(x,h,tilt,color,cuff,skin)=>{
    const s={skin,...wool}
    span([x,.8,z+.12],[x+tilt,.8-h,z+.13],.135,.09,color,'tube',s)
    b(x+tilt+.055,.8-h-.02,z+.135,.21,.125,.1,color,false,.12,0,'oval',s)
    b(x+tilt+.135,.8-h-.01,z+.135,.075,.11,.12,cuff,false,0,0,'oval',{skin,paint:true})
    b(x+tilt-.045,.8-h-.02,z+.135,.075,.1,.12,cuff,false,0,0,'oval',{skin,paint:true})
    b(x,.81,z+.12,.17,.1,.12,cuff,false,0,0,'soft',{skin:skin+'cuff',fuzz:.9,rough:.95,k:.02})
    post(x,.85,z+.1,.06,.012,brass,shiny)
  }
  sock(-.38,.24,.0,'#8a4fc0','#ffd3f0','plum')
  sock(-.13,.3,.01,'#38b8a6','#fff6ea','mint')
  sock(.13,.27,-.005,'#f06a9a','#fff6ea','rose')
  // Moon, star, bone: it was that or name tags.
  const badge={skin:null,rough:.7}
  b(-.375,.66,z+.17,.07,.07,.014,'#ffd66b',false,0,0,'oval',badge); b(-.36,.67,z+.176,.055,.055,.014,'#8a4fc0',false,0,0,'oval',badge)
  for(let i=0;i<3;i++)span([-.127-.036*Math.cos(i*1.047+.5),.62-.036*Math.sin(i*1.047+.5),z+.172],[-.127+.036*Math.cos(i*1.047+.5),.62+.036*Math.sin(i*1.047+.5),z+.172],.014,.014,'#ffd66b','tube',crisp)
  span([.095,.64,z+.172],[.16,.66,z+.172],.024,.018,'#fff6ea','tube',badge)
  for(const [x,y] of [[.09,.655],[.098,.625],[.157,.675],[.165,.645]])b(x,y,z+.172,.034,.034,.02,'#fff6ea',false,0,0,'oval',badge)
  // His. All of it.
  const tube=bend([[.38,.82,z+.12],[.385,.6,z+.12],[.375,.35,z+.13],[.37,.13,z+.15],[.3,.055,z+.24],[.12,.055,z+.32],[-.06,.055,z+.29]],3)
  rope(tube,.055,Array.from({length:18},(_,i)=>['#ff8a3c','#ff8a3c','#3a2d4a'][i%3]),{skin:'long',...wool,k:.012})
  b(.38,.82,z+.12,.17,.1,.13,'#fff6ea',false,0,0,'soft',{skin:'longcuff',fuzz:.9,rough:.95,k:.02})
  post(.38,.86,z+.1,.05,.012,brass,shiny)
  // Garland along the shelf.
  for(let i=0;i<11;i++)b(-.45+i*.09,.955-.018*Math.sin(i*1.3),z+.1,.11,.06,.07,i%2?'#2f8a56':'#24704a',false,(i%3-1)*.3,0,'oval',{skin:'garland',k:.012,fuzz:.6,rough:.9})
  for(const [x,c] of [[-.25,cherry],[0,'#ffd66b'],[.25,cherry]])b(x,.945,z+.145,.045,.045,.045,c,false,0,0,'oval',{skin:null,...enamel})
}

const made={
  'couch-left':[1700,couchLeft],couch:[1600,couchMiddle],'couch-right':[1700,couchRight],
  'sill-fleur':[1500,rig=>sill(rig,'F','#8040ad','#5b2c86','#d398ff','#f0d9ff')],
  'sill-molly':[1500,rig=>sill(rig,'M','#38cbbb','#1f8f8b','#96ffdf','#ffffff')],
  coffinbooks:[1560,coffinbooks],candelabra:[1500,candelabra],mirror:[1400,mirror],porthole:[1300,porthole],
  espresso:[1560,espresso],cakestand:[1560,cakestand],gumdrops:[1400,gumdrops],lollipop:[1560,lollipop],frosting:[1560,frosting],
  blossom:[1560,blossom],roses:[1600,roses],tombstone:[1560,tombstone],scratcher:[1500,scratcher],heatrock:[1300,heatrock],
  yarn:[1500,yarn],cello:[1560,cello],mushrooms:[1500,mushrooms],sunflowers:[1560,sunflowers],newsbox:[1500,newsbox],
  nutcracker:[1600,nutcracker],menorah:[1600,menorah],stockings:[1650,stockings]
}

let shelf
export const pieceRigs2=()=>shelf??=Object.entries(made).map(([id,[budget,build]])=>kit(id,budget,build))
