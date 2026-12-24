// Six friends from the Snazzimon Go walks. Coordinates are in metres in the
// bind pose, with +Y up and +Z toward the audience. Each prop belongs to the
// joint that carries it, including the speakers and the yacht's upper decks.
import { figure } from './figure.js'
import {gaze, lock, plume} from './creature.js'

const ink='#141426', coal='#26263a', ivory='#fff5dc', ice='#c4daf6', steel='#60748f'
const gold='#ffb548', mint='#51ffd7', blue='#49aaff', pink='#ff569b', red='#ef334b'
const sides=[-1,1], half=Math.PI/2

export const cast={
  bowery:['rave','#393664',mint,pink],
  magic:['abra','#17192e',blue,ivory],
  jim:['beetel','#2a263b','#43db72',ivory],
  shed:['basq','#2373c2',gold,red],
  picnic:['boaty','#26314d','#b7cce8',gold],
  firehouse:['doc','#a36b47','#ded663','#995570']
}

// Axial pieces rotate around local Z first, then world Y. This lets a stripe
// follow a curved forehead and a fingertip reach forward as well as down.
function sculpt(rig) {
  const {b}=rig
  function span(x,y,z,u,v,t,r,c,glow=false,shape='tube') {
    const run=Math.hypot(u-x,t-z)
    b((x+u)/2,(y+v)/2,(z+t)/2,Math.hypot(run,v-y),r,r,c,glow,
      Math.atan2(v-y,run),Math.atan2(z-t,u-x),shape)
  }
  function soft(x,y,z,w,h,d,c,rz=0,glow=false) {
    b(x,y,z,w,h,d,c,glow,rz,0,'soft')
  }
  function disc(x,y,z,r,depth,c,glow=false) {
    b(x,y,z,depth,r,r,c,glow,0,-half,'tube')
  }
  function vertical(x,y,z,w,h,d,c,glow=false) {
    b(x,y,z,h,w,d,c,glow,half,0,'tube')
  }
  function foot(i,x,y,z=0) { rig.bone(i<0?'left':'right',x*i,y,z) }
  function arm(i,x,y,z=0) { rig.bone(i<0?'armL':'armR',x*i,y,z) }
  function glint(x,y,z,r=.03) { b(x,y,z,r,r,.019,ivory,true) }
  return {...rig,span,soft,disc,vertical,arm,foot,glint}
}

export function monster({id:stop,x,z}) {
  const [id,...palette]=cast[stop]
  const rig=sculpt(figure(id,stop,x+1.16,z-.27,0,-.45))
  const build={rave,abra,beetel,basq,boaty,doc}
  build[id](rig,...palette)
  return rig.actor
}

// A stocky sonic cat. Each ear cup echoes the larger woofer on its wrist.
function rave({b,bone,arm,foot,span,disc,glint},fur,aqua,rose) {
  const sky='#6cbbfa', lilac='#b094f9'
  b(0,.627,-.025,.83,.83,.655,fur)
  b(0,.645,.094,.64,.715,.514,aqua)
  b(0,.656,.117,.598,.658,.504,rose)
  b(0,.658,.143,.563,.613,.49,'#262043')
  for(const i of sides)b(.083*i,.668,.389,.048,.122,.033,aqua,true,.52*i)
  // Three bands pick up the headset colors on the back of the jacket.
  for(const i of sides) for(const [y,x,c] of [[.669,.225,lilac],[.742,.191,aqua],[.807,.157,rose]]){
    lock(b,[0,y,-.357+(y-.669)*.196],[x*i,y+.105,-.271],.045,.047,c)
  }
  for(const i of sides) {
    foot(i,.298,.51)
    b(i*.322,.354,0,.366,.504,.458,fur,false,i*.27)
    b(i*.341,.15,.087,.422,.3,.589,fur)
    b(i*.33,.314,.2,.184,.238,.074,sky,false,i*.26)
    b(i*.33,.313,.223,.136,.17,.056,aqua,false,i*.26)
    for(const k of [-1,0,1]) {
      b(.35*i+k*.132,.084,.32-.035*Math.abs(k),.12,.139,.241,ivory,false,0,k*.23)
    }
    arm(i,.378,.82)
    b(.448*i,.686,-.011,.324,.595,.41,fur,false,i*.47)
    b(.549*i,.524,.113,.342,.344,.38,sky,true)
    for(const k of [-1,0,1]) b(.534*i+.099*k,.433,.209,.132,.172,.164,fur)
    const x=.564*i
    disc(x,.676,.13,.405,.328,rose)
    disc(x,.676,.295,.407,.045,lilac,true)
    disc(x,.676,.335,.355,.056,gold)
    disc(x,.676,.366,.297,.04,ink)
    b(x,.676,.389,.227,.227,.073,'#554554')
    b(x,.676,.42,.13,.13,.075,ink)
    b(x-.02,.701,.456,.048,.025,.016,ice)
  }
  bone('tail',0,.54,-.227)
  plume(b,[[0,.54,-.227,.115],[-.149,.41,-.463,.094],[-.513,.405,-.571,.093],
    [-.798,.562,-.538,.109],[-.859,.832,-.478,.125],[-.802,1.051,-.427,.104],
    [-.69,1.165,-.398,.001]],t=>t<2.36?fur:t<2.68?rose:t<3.56?fur:t<3.89?aqua:t<4.84?lilac:sky)
  bone('tailTrim',0,.54,-.227)
  lock(b,[-.826,.932,-.456],[-1.008,1.166,-.446],.126,.172,lilac)
  lock(b,[-.83,.975,-.433],[-.89,1.265,-.414],.141,.146,sky)
  lock(b,[-.811,.965,-.368],[-.792,1.183,-.318],.081,.082,aqua)
  bone('head',0,.946,0)
  const plum='#322746', violet='#635699', lilacFur='#9483cf'
  b(0,1.239,0,.947,.821,.783,fur)
  b(0,1.117,.064,.896,.566,.673,fur)
  b(0,1.038,.199,.646,.307,.448,violet)
  for(const i of sides) {
    const tuft=(a,u,w,d,c,lit)=>lock(b,[i*a[0],a[1],a[2]],[i*u[0],u[1],u[2]],w,d,c,lit)
    // Flaring neon pinnae, three lengths of cheek ruff and a winged ear cup.
    tuft([.276,1.394,-.096],[.534,1.866,-.079],.306,.282,rose)
    tuft([.282,1.433,-.012],[.509,1.821,.003],.229,.184,plum)
    tuft([.296,1.469,.051],[.479,1.765,.052],.091,.116,gold)
    tuft([.298,1.47,.082],[.428,1.679,.129],.071,.085,aqua)
    tuft([.298,1.421,.061],[.467,1.557,.132],.087,.144,lilacFur)
    tuft([.297,1.141,.162],[.564,1.023,.187],.188,.205,fur)
    tuft([.307,1.114,.208],[.465,.933,.154],.115,.169,violet)
    tuft([.259,1.072,.25],[.336,.903,.197],.071,.118,plum)
    b(i*.456,1.245,-.014,.203,.37,.372,gold)
    // A curved cable follows the back of the head between the two ear cups.
    for(let k=0;k<6;k++) {
      const point=a=>[.481*i*Math.sin(a),1.274+.047*Math.cos(a),-.388*Math.cos(a)-.005]
      const start=point(k*.249),end=point((k+1)*.249)
      span(...start,...end,.048,plum)
      b(...start,.048,.048,.048,plum)
    }
    span(.115*i,1.315,-.393,0,1.264,-.401,.022,lilac)
    for(const [x,width,r,c] of [[.524,.092,.3,plum],[.577,.032,.243,lilac],[.595,.018,.203,ink],[.606,.013,.11,rose]])
      b(i*x,1.245,-.014,width,r,r,c,false,0,0,'tube')
    tuft([.487,1.29,-.105],[.737,1.331,-.137],.174,.159,rose)
    tuft([.51,1.276,-.096],[.668,1.266,-.124],.082,.109,lilac)
    // The eyes sit just beneath the luminous chevrons. The lower iris
    // echoes the brass trim on the wrist speakers.
    gaze(b,i*.184,1.207,.363,.235,.26,'#a7533c','#ffb851',i*.338,i*.12)
    tuft([.084,1.282,.392],[.338,1.342,.252],.061,.05,plum)
    tuft([.086,1.333,.379],[.228,1.38,.316],.037,.043,aqua,true)
    for(const [y,top,w,c] of [[1.341,1.547,.065,aqua],[1.398,1.589,.056,gold],[1.449,1.628,.046,rose]]){
      span(0,y,.393-(y-1.34)*.34,i*(.246-(y-1.34)*.9),top,.202,w,c,c===aqua)
    }
    b(i*.083,1.042,.391,.179,.109,.091,lilacFur,false,i*.145)
    tuft([.029,1.005,.428],[.159,1.018,.405],.017,.016,ink)
    tuft([.123,1.012,.419],[.109,.959,.406],.026,.029,ivory)
    tuft([.085,1.584,-.079],[.323,1.889,-.216],.133,.186,sky)
    tuft([.066,1.558,.033],[.196,1.88,-.057],.11,.125,lilac)
  }
  b(0,.996,.398,.137,.093,.056,plum)
  b(0,.972,.423,.085,.032,.02,rose)
  b(0,1.071,.44,.097,.061,.059,ink)
  glint(-.019,1.089,.461,.017)
  tuftCrest(b)
}

function tuftCrest(b) {
  lock(b,[0,1.501,-.059],[.039,2.069,-.228],.191,.251,blue)
  lock(b,[0,1.577,.066],[.025,1.945,-.132],.115,.14,'#95faff')
  lock(b,[0,1.483,.186],[.018,1.89,.073],.144,.156,pink)
  lock(b,[0,1.568,.223],[.015,1.849,.143],.048,.061,'#fac3fa')
  lock(b,[0,1.693,-.103],[.037,2.004,-.172],.04,.038,mint,true)
}

// Long tails and angular white spats. The second tail curls out from behind
// the coat as a spade, balancing the little light at the end of the wand.
function abra({b,bone,arm,foot,span,vertical,soft,glint},velvet,cyan,silk) {
  const shadow='#748db2', frost='#d5edff'
  b(0,.976,0,.419,.725,.339,velvet)
  b(0,.978,.13,.188,.482,.126,silk)
  b(0,1.17,.22,.096,.104,.078,cyan,true)
  for(let i=0;i<3;i++)b(0,1.039-i*.084,.199,.036,.037,.029,ink)
  for(const i of sides) {
    b(.142*i,.639,-.144,.163,.618,.156,velvet,false,i*.366)
    lock(b,[.048*i,.976,-.107],[.33*i,.354,-.219],.197,.126,velvet)
    lock(b,[.105*i,.837,-.192],[.275*i,.464,-.238],.037,.044,shadow)
    b(.082*i,1.14,-.12,.245,.079,.112,frost,false,.456*i)
    b(.118*i,1.118,.115,.105,.374,.107,silk,false,-i*.54)
    b(.14*i,1.258,.014,.35,.108,.26,shadow,false,i*.61)
    b(.079*i,1.175,.211,.159,.134,.091,velvet,false,i*.37)
  }
  for(const i of sides) {
    foot(i,.117,.716)
    span(.081*i,.755,0,.242*i,.453,.037,.138,velvet)
    b(.24*i,.458,.036,.145,.171,.149,coal)
    span(.239*i,.472,.036,.342*i,.132,0,.108,velvet)
    b(i*.329,.206,.011,.157,.273,.167,frost,false,-i*.273)
    b(i*.381,.214,.016,.091,.217,.133,silk,false,i*.436)
    b(i*.359,.081,.065,.155,.161,.337,ink,false,0,i*.38)
    arm(i,.204,1.173)
    const wrist=i<0?.76:1.021
    span(.195*i,1.16,0,.32*i,.946,.055,.139,velvet)
    b(.312*i,.944,.06,.153,.154,.159,velvet)
    span(.32*i,.954,.046,.396*i,wrist,.226,.121,velvet)
    b(.387*i,wrist,.204,.227,.206,.207,frost,false,i*.397)
    b(.404*i,wrist-.026,.283,.171,.166,.181,ink)
    for(const k of [-1,0,1]) b(.409*i+.048*k,wrist-.025,.357,.055,.087,.054,coal)
    b(.348*i,wrist+.021,.341,.072,.075,.063,velvet)
    if(i>0) {
      span(.38,.849,.33,.453,1.385,.33,.046,ink)
      span(.449,1.351,.33,.461,1.438,.33,.048,frost)
      soft(.469,1.526,.331,.095,.095,.069,cyan,.785,true)
      glint(.518,1.564,.361)
      glint(.406,1.542,.343,.022)
    }
  }
  bone('tail',0,.794,-.109)
  plume(b,[[0,.794,-.109,.061],[.249,.641,-.322,.057],[.512,.647,-.446,.05],
    [.685,.769,-.427,.055],[.736,.974,-.356,.049],[.715,1.136,-.319,.001]],
    t=>t>3.91?silk:t>3.69?cyan:velvet)
  bone('tailTrim',0,.794,-.109)
  lock(b,[.727,.99,-.334],[.663,1.279,-.281],.215,.154,silk)
  for(const i of sides) lock(b,[.725,.991,-.344],[.724+i*.131,.93,-.321],.093,.106,silk)
  soft(.72,1.047,-.254,.063,.073,.024,cyan,.785,true)
  bone('head',0,1.257,0)
  const satin='#3c496b', sky='#82efff'
  b(0,1.402,.02,.614,.512,.51,velvet)
  b(0,1.329,.088,.548,.362,.426,ink)
  b(0,1.296,.183,.315,.205,.258,satin)
  for(const i of sides) {
    const tuft=(x,y,z,u,v,t,w,d,c)=>lock(b,[x*i,y,z],[u*i,v,t],w,d,c)
    tuft(.168,1.397,-.059,.473,1.538,-.149,.173,.2,frost)
    tuft(.216,1.4,-.009,.429,1.432,-.047,.104,.136,shadow)
    tuft(.186,1.377,.02,.414,1.302,.038,.115,.175,silk)
    tuft(.197,1.346,.049,.319,1.197,.089,.127,.116,shadow)
    tuft(.211,1.372,.125,.342,1.308,.149,.107,.084,satin)
    tuft(.058,1.544,.027,.309,1.448,.216,.147,.112,satin)
    tuft(.064,1.537,.057,.211,1.456,.24,.094,.151,coal)
    gaze(b,i*.116,1.401,.269,.166,.199,cyan,sky,i*.341,i*.13)
    tuft(.046,1.468,.275,.226,1.526,.202,.032,.029,sky)
    tuft(.007,1.257,.313,.085,1.277,.293,.019,.016,ink)
    tuft(.062,1.256,.303,.052,1.217,.291,.02,.019,silk)
  }
  b(0,1.308,.309,.077,.051,.039,ink)
  glint(-.013,1.318,.326,.012)
  vertical(0,1.585,-.01,.829,.065,.728,ink)
  vertical(0,1.617,-.01,.771,.024,.674,coal)
  vertical(0,1.818,-.039,.505,.399,.48,velvet)
  vertical(0,2.026,-.039,.539,.047,.5,coal)
  vertical(0,1.666,-.039,.525,.081,.498,cyan)
  vertical(0,1.692,-.039,.526,.016,.499,sky,true)
  for(const i of sides) {
    span(0,1.984,.207,.097*i,1.831,.189,.018,cyan,true)
    span(.097*i,1.831,.189,0,1.723,.207,.016,cyan,true)
    span(.086*i,1.9,.196,-.048*i,1.777,.209,.012,frost,true)
  }
  glint(0,1.836,.212,.042)
}

// White chitin follows the stripes over the shoulders, belly and all the way
// down to the claws. A fan of seven overlapping tendrils frames the howl.
function beetel({b,bone,arm,foot,span},stripe,leaf,shell) {
  const moss='#107247', lime='#88ee69', shade='#473753'
  b(0,.824,-.081,.868,.87,.588,stripe)
  b(0,.595,-.258,.462,.582,.509,moss)
  for(let k=0;k<4;k++) {
    const y=.568+k*.129, w=.319+.076*k
    b(0,y,.149,w+.031,.245,.284,shade)
    b(0,y+.015,.199,w,.213,.255,shell)
  }
  for(const i of sides) {
    b(.232*i,1.103,0,.591,.405,.579,stripe,false,-i*.18)
    lock(b,[.273*i,1.063,-.233],[.064*i,.762,-.379],.095,.117,shell)
    lock(b,[.337*i,.908,-.196],[.222*i,.712,-.343],.066,.107,shell)
    for(let k=0;k<3;k++) {
      b(i*(.128+.149*k),1.117-.034*k,.039,.15,.391-.012*k,.543-.014*k,
        shell,false,-.287*i)
    }
  }
  for(const i of sides) {
    foot(i,.19,.598)
    b(.279*i,.421,-.02,.37,.615,.425,stripe,false,i*.53)
    b(.263*i,.452,.145,.138,.539,.133,shell,false,i*.526)
    b(.349*i,.194,.008,.207,.309,.32,stripe,false,i*.181)
    b(.341*i,.103,.123,.356,.205,.477,stripe)
    for(const k of [-1,0,1]) {
      b(.352*i+k*.093,.061,.317-.028*Math.abs(k),.09,.101,.193,shell,false,0,k*.179)
    }
    arm(i,.481,1.043)
    span(.438*i,1.078,.029,.666*i,.77,.073,.287,stripe,false,'oval')
    b(.565*i,.917,.164,.11,.382,.139,shell,false,-i*.589)
    b(.667*i,.749,.148,.333,.362,.378,stripe)
    b(.648*i,.765,.278,.114,.307,.147,shell,false,.19*i)
    b(.7*i,.594,.209,.285,.266,.298,shade)
    for(const k of [-1,0,1]) b(.697*i+.082*k,.513,.293,.09,.183,.115,stripe,false,.087*k)
    b(.59*i,.615,.337,.113,.155,.127,stripe,false,i*.41)
  }
  bone('tail',-.06,.655,-.284)
  plume(b,[[-.06,.655,-.284,.097],[-.26,.463,-.5,.098],[-.569,.369,-.616,.095],
    [-.812,.445,-.528,.094],[-.907,.667,-.376,.076],[-.901,.845,-.31,.001]],
    t=>t<1.4?moss:t<1.89?shell:t<2.58?stripe:t<3.06?shell:t<3.71?stripe:leaf)
  bone('tailTrim',-.06,.655,-.284)
  lock(b,[-.894,.624,-.38],[-.98,.936,-.214],.166,.117,leaf)
  lock(b,[-.913,.665,-.367],[-.797,.872,-.266],.107,.121,lime)
  bone('head',0,1.221,0)
  b(0,1.46,.038,.675,.604,.517,moss)
  // Each tendril carries a light edge and hooks back toward the forehead.
  for(let k=-3;k<=3;k++) {
    const a=k*.641, x=Math.sin(a), y=Math.cos(a)
    const hue=[leaf,'#22ae5c',moss][(k+3)%3]
    const curl=(r,s,z)=>[r*x+s*y,1.48+r*y-s*x,z]
    lock(b,curl(.18,-.091,-.035),curl(.544,.145,-.112),.253,.26,hue)
    lock(b,curl(.081,.052,-.192),curl(.346,.091,-.156),.136,.13,hue)
    b(...curl(.331,.034,.04),.221,.28,.243,leaf,false,-a)
    lock(b,curl(.387,.06,.062),curl(.236,-.099,.231),.168,.168,hue)
    lock(b,curl(.367,.029,.156),curl(.312,-.081,.204),.05,.055,lime)
  }
  b(0,1.422,.121,.619,.522,.415,'#268152')
  b(0,1.334,.213,.42,.308,.296,'#b8e79c')
  b(0,1.31,.325,.257,.223,.109,'#45132d')
  b(0,1.267,.365,.166,.072,.042,red)
  for(const i of sides) {
    gaze(b,i*.146,1.484,.308,.176,.195,gold,'#fff594',i*.39,i*.225)
    lock(b,[.065*i,1.553,.342],[.273*i,1.637,.221],.052,.053,lime)
    lock(b,[.069*i,1.39,.369],[.084*i,1.309,.385],.045,.039,shell)
    lock(b,[.071*i,1.24,.364],[.068*i,1.289,.392],.032,.03,shell)
    b(.032*i,1.433,.345,.023,.019,.026,moss)
  }
}

// Basquiatrix's suit is a collage of hand-drawn marks, a miniature crown
// across the chest and mismatched balloon shoes. Four bells catch the light.
function basq({b,bone,arm,foot,span,glint},azure,honey,ruby) {
  const teal='#24b793', dark='#273253', plum='#d62777', paper='#fff9ec'
  b(0,.803,0,.663,.824,.469,ink)
  b(-.115,.834,.042,.432,.587,.416,azure,false,-.376)
  b(.131,.746,.059,.367,.559,.431,plum,false,-.61)
  b(0,.847,.245,.3,.241,.118,ink)
  const crown=[[-.127,.889],[-.095,.799],[.09,.799],[.125,.899],[.05,.85],[0,.94],[-.046,.85],[-.127,.889]]
  for(let k=1;k<crown.length;k++) {
    const [x,y]=crown[k-1],[u,v]=crown[k]
    span(x,y,.302,u,v,.302,.022,honey)
  }
  // Painted scraps and a second little crown on the back of the coat.
  b(.08,.831,-.143,.406,.408,.228,plum,false,-.64)
  b(-.116,.759,-.126,.324,.313,.238,azure,false,.43)
  b(0,.853,-.209,.356,.243,.131,ink)
  for(let k=1;k<crown.length;k++) {
    const [x,y]=crown[k-1],[u,v]=crown[k]
    span(x,y,-.274,u,v,-.274,.021,paper)
  }
  for(const i of sides) {
    b(.191*i,1.106,0,.484,.298,.457,i>0?teal:honey,false,-i*.317)
    b(.285*i,1.055,.132,.186,.408,.237,i>0?ruby:ink,false,i*.389)
    b(.124*i,1.091,.221,.254,.45,.171,i>0?honey:azure,false,i*.596)
    b(.227*i,.919,.26,.064,.067,.064,honey,true)
    b(.157*i,.914,-.109,.167,.386,.212,i>0?honey:teal,false,i*.405)
    b(.228*i,.759,-.137,.052,.055,.057,honey)
    b(.321*i,1.068,.245,.095,.022,.043,ivory,false,i*.73)
    b(.309*i,1.057,.249,.129,.027,.038,ink,false,-i*.9)
    b(.137*i,.713,.271,.146,.033,.044,ink,false,i*.83)
    b(.161*i,.736,.279,.078,.033,.036,paper,false,-i*.553)
  }
  for(const i of sides) {
    const shoe=i<0?ruby:azure, leg=i<0?honey:ink
    foot(i,.183,.643)
    b(.233*i,.452,-.036,.403,.639,.428,leg,false,i*.438)
    b(.242*i,.387,.036,.376,.36,.382,i>0?honey:ruby)
    b(.158*i,.601,.125,.276,.269,.183,i>0?teal:honey,false,-.21)
    // Crossed ink strokes wrap the mismatched knees.
    for(const [x,y,w,angle] of [[.14,.623,.175,-.24],[.165,.556,.216,1.19],
      [.267,.429,.247,-.61],[.291,.396,.209,.838],[.28,.342,.208,-.35]]) {
      b(x*i,y,.217,w,.037,.038,i>0&&y>.5?ivory:ink,false,i*angle)
    }
    b(.311*i,.189,.044,.254,.209,.267,ink)
    b(.334*i,.121,.087,.384,.237,.513,shoe,false,0,i*.379)
    for(let k=-1;k<=1;k++)b(.383*i+.124*k,.119,.297-.049*Math.abs(k),.184,.212,.234,shoe)
    arm(i,.346,1.051)
    b(.438*i,.92,0,.189,.422,.226,shoe,false,.407*i)
    b(.445*i,.95,.108,.097,.031,.04,ink,false,-.291*i)
    b(.455*i,.913,.112,.091,.036,.034,teal,false,.768*i)
    b(.488*i,.838,.046,.192,.213,.241,honey)
    b(.503*i,.795,.091,.179,.173,.216,ink)
    b(.534*i,.731,.136,.257,.127,.236,paper,false,.36*i)
    b(.559*i,.635,.178,.213,.207,.204,ivory)
    b(.477*i,.662,.252,.099,.154,.1,paper,false,i*.366)
    for(const k of [-1,0,1])b(.564*i+.066*k,.568,.215,.089,.177,.127,paper,false,.191*k)
  }
  bone('head',0,1.178,0)
  b(0,1.462,-.032,.749,.692,.625,dark)
  b(0,1.449,.084,.683,.645,.594,paper)
  for(const i of sides) {
    const cap=i<0?azure:ruby, rise=i<0?0:.084
    b(.28*i,1.699+rise,-.07,.552,.331,.476,cap,false,i*.445)
    b(.462*i,1.731+rise,-.067,.378,.274,.327,cap,false,-i*.346)
    lock(b,[.548*i,1.802+rise,-.058],[.693*i,1.459,.045],.175,.196,cap)
    lock(b,[.208*i,1.742+rise,.159],[.514*i,1.784+rise,.099],.078,.096,i<0?teal:plum)
    lock(b,[.537*i,1.732+rise,.105],[.637*i,1.593,.076],.036,.055,paper)
    b(.69*i,1.461,.039,.152,.156,.156,honey)
    b(.692*i,1.438,.113,.072,.018,.02,ink,false,i*.617)
    glint(.669*i,1.495,.109,.028)
    gaze(b,.143*i,1.504,.354,.166,.192,i<0?azure:plum,i<0?mint:'#ff9baf',i*.332,-i*.038)
    lock(b,[.104*i,1.59,.327],[.154*i,1.689,.278],.048,.045,ink)
    lock(b,[.211*i,1.556,.318],[.271*i,1.565,.279],.028,.038,ink)
    lock(b,[.155*i,1.424,.35],[.175*i,1.384,.348],.04,.036,ink)
    lock(b,[.097*i,1.323,.359],[.236*i,1.388,.307],.039,.046,ink)
  }
  b(0,1.326,.343,.334,.155,.081,ink)
  b(0,1.29,.373,.183,.066,.037,red)
  b(0,1.419,.382,.165,.161,.163,'#c91434')
  glint(-.033,1.456,.452,.042)
}

// Four legs carry the twin-hulled ferry. The moving head joint is the bridge,
// complete with brass stacking lights, radar mast and two twin-barrel turrets.
function boaty({b,bone,arm,foot,span,soft,vertical},hull,deck,brass) {
  const gun='#414b66', silver='#93aabb', sea='#286384', port='#f44355'
  b(0,.647,0,1.14,.691,1.47,gun)
  b(0,.758,.062,1.246,.495,1.613,hull)
  b(0,.91,.062,1.247,.115,1.672,deck)
  b(0,.786,.519,.752,.335,.814,hull)
  b(0,.935,.552,.727,.089,.77,deck)
  b(0,.762,.88,.159,.17,.083,gun)
  span(0,.823,.936,0,.67,.936,.024,brass)
  span(-.05,.785,.936,.05,.785,.936,.019,brass)
  for(const i of sides) {
    span(0,.67,.938,.071*i,.718,.939,.023,brass)
    const stern=x=>[x*i,.744,.062-.807*Math.sqrt(.997-(x/.623)**2)]
    for(let k=0;k<6;k++)span(...stern(k*.075),...stern((k+1)*.075),.036,port)
    b(i*.427,.491,-.013,.478,.32,1.139,hull)
    b(i*.427,.543,.078,.48,.277,1.097,silver)
    b(i*.427,.547,.111,.493,.096,1.119,gun)
    for(let k=0;k<5;k++) {
      const x=.145+k*.091, z=[.9,.84,.753,.621,.472][k]
      b(x*i,.841,z,.095,.094,.107,steel)
      b(x*i,.841,z+.042,.065,.066,.059,brass,true)
    }
  }
  for(const i of sides)for(const j of sides) {
    const z=.348*j
    if(j<0)foot(i,.338,.481,z)
    else arm(i,.338,.481,z)
    b(.35*i,.341,z,.253,.432,.287,gun,false,.215*i)
    b(.38*i,.22,z,.203,.269,.232,hull)
    b(.386*i,.108,z+.059,.281,.216,.327,silver)
    for(const k of [-1,0,1])b(.389*i+.077*k,.063,z+.201,.085,.101,.197,ice,false,0,k*.186)
  }
  bone('head',0,.968,0)
  vertical(0,1.006,.004,.959,.135,1.314,deck)
  vertical(0,1.17,.043,.977,.245,1.253,ink)
  b(0,1.305,.03,1.055,.104,1.311,deck)
  vertical(0,1.386,.036,.779,.137,.968,sea)
  b(0,1.464,.02,.897,.137,1.132,ivory)
  vertical(0,1.528,0,.552,.122,.611,hull)
  b(0,1.588,0,.693,.15,.772,deck)
  vertical(0,1.741,-.044,.049,.245,.049,gun)
  soft(0,1.795,-.044,.31,.038,.05,silver)
  b(0,1.876,-.045,.085,.093,.091,brass,true)
  for(const i of sides) {
    gaze(b,.189*i,1.18,.624,.203,.224,'#15bdbe',mint,.473*i,-.053*i)
    lock(b,[.246*i,1.245,.63],[.52*i,1.316,.245],.078,.067,deck)
    lock(b,[0,1.071,.675],[.096*i,1.096,.66],.022,.025,mint)
    for(let k=0;k<3;k++) b((.068+.102*k)*i,1.395,[.519,.466,.368][k],.068,.099,.054,ink)
    b(.414*i,1.343,.162,.067,.064,.074,i<0?port:mint,true)
    // Port and starboard life rings attached below the radar deck.
    for(let k=0;k<12;k++) {
      const a=k*Math.PI/6, c=a+Math.PI/6
      span(.493*i,1.128+.106*Math.cos(a),.104+.106*Math.sin(a),
        .493*i,1.128+.106*Math.cos(c),.104+.106*Math.sin(c),.049,k%3?port:ivory)
    }
    for(let k=0;k<3;k++) b((.062+.103*k)*i,1.173,[-.581,-.542,-.486][k],
      .068,.112,.069,k===2?sea:deck,false,0,-i*k*.28)
    soft(.366*i,1.428,-.21,.311,.386,.344,gun,-i*.19)
    soft(.423*i,1.585,-.151,.354,.234,.359,hull,-i*.19)
    for(const k of sides) {
      const x=.422*i+.079*k
      span(x,1.591,-.053,x+.061*i,1.991,.556,.087,gun)
      span(x+.057*i,1.961,.51,x+.062*i,2.004,.576,.099,silver)
      span(x+.061*i,1.988,.553,x+.063*i,2.011,.587,.069,ink)
    }
  }
}

// Firehouse turnout coat, air tank, shoulder radio and broad reflective tape.
function doc({b,bone,arm,foot,span,vertical,soft,glint},coat,tape,skin) {
  const leather='#452e3b', shade='#743e51', khaki='#cb915c', plum='#672e47'
  b(0,.838,0,.648,.749,.393,coat)
  soft(0,.883,-.217,.483,.507,.167,leather)
  vertical(0,.89,-.303,.233,.55,.23,steel)
  for(const y of [.71,1.051])vertical(0,y,-.303,.244,.053,.242,ink)
  vertical(0,.752,-.303,.238,.03,.236,tape)
  for(const y of [.864,.949]) {
    b(0,y,-.42,.085,.091,.024,ivory)
    b(0,y,-.433,.044,.047,.017,steel)
  }
  b(0,1.172,-.303,.219,.14,.215,red)
  vertical(0,.748,0,.65,.083,.419,tape)
  vertical(0,.608,0,.642,.081,.412,ink)
  soft(0,.617,.206,.136,.084,.035,steel)
  soft(0,.617,.229,.078,.054,.015,ink)
  span(0,.661,.211,0,1.053,.196,.024,leather)
  for(const i of sides) {
    soft(.171*i,.906,.164,.185,.138,.089,khaki)
    soft(.171*i,.94,.218,.18,.045,.025,coat)
    soft(.218*i,.961,.188,.077,.507,.06,ink,-i*.14)
    b(.105*i,1.089,.114,.122,.27,.168,khaki,false,-i*.54)
    b(.234*i,1.027,.229,.065,.103,.041,i<0?red:ice)
    b(.23*i,1.074,.221,.106,.099,.074,ink)
    glint(.236*i,1.094,.254)
  }
  for(const i of sides) {
    foot(i,.159,.585)
    b(.164*i,.424,0,.271,.488,.331,coat)
    b(.17*i,.309,.088,.246,.277,.238,leather)
    vertical(.17*i,.207,0,.267,.055,.345,tape)
    b(.17*i,.113,.045,.259,.215,.433,ink)
    soft(.169*i,.041,.047,.254,.064,.422,coal)
    soft(.182*i,.471,.142,.174,.149,.065,khaki)
    arm(i,.323,1.067)
    b(.364*i,.939,0,.249,.469,.315,coat,false,.325*i)
    b(.391*i,1.006,.098,.125,.107,.094,red)
    b(.432*i,.737,.049,.226,.347,.248,khaki,false,.164*i)
    for(const k of [-1,1])vertical(.449*i,.696+.046*k,.054,.237,.041,.254,tape)
    vertical(.448*i,.61,.045,.232,.082,.245,ink)
    b(.453*i,.52,.055,.186,.209,.215,skin)
    b(.391*i,.516,.142,.077,.139,.112,plum,false,.361*i)
    for(const k of [-1,0,1]) {
      b(.459*i+.058*k,.449,.099,.067,.172,.081,shade,false,.134*k)
      b(.466*i+.061*k,.377,.129,.049,.077,.062,ivory)
    }
  }
  bone('tail',.074,.58,-.139)
  plume(b,[[.074,.58,-.139,.055],[.227,.379,-.299,.047],[.523,.331,-.38,.041],
    [.71,.44,-.369,.038],[.748,.655,-.305,.037],[.696,.79,-.272,.001]],
    t=>t<3.56?plum:t<3.92?tape:shade)
  bone('tailTrim',.074,.58,-.139)
  lock(b,[.747,.652,-.309],[.657,.935,-.258],.161,.117,skin)
  for(const i of sides) lock(b,[.696,.797,-.29],[.724+.129*i,.69-.033*i,-.268],.091,.089,skin)
  bone('head',0,1.154,0)
  const lilac='#dc899f', coral='#ff8398'
  b(0,1.253,0,.294,.34,.279,shade)
  b(0,1.457,0,.651,.6,.519,skin)
  b(0,1.349,.123,.476,.332,.363,shade)
  b(0,1.33,.276,.273,.169,.105,ink)
  b(0,1.294,.317,.159,.067,.034,red)
  for(const i of sides) {
    const fur=(x,y,z,u,v,t,h,d,c)=>lock(b,[i*x,y,z],[i*u,v,t],h,d,c)
    fur(.218,1.535,-.044,.492,2.046,-.127,.269,.195,skin)
    fur(.243,1.569,.006,.47,2.009,-.052,.191,.111,plum)
    fur(.283,1.632,.069,.438,1.908,-.035,.078,.067,lilac)
    fur(.218,1.557,.029,.41,1.644,.083,.079,.147,coral)
    fur(.196,1.423,.088,.424,1.468,.054,.152,.171,skin)
    fur(.197,1.41,.097,.357,1.326,.11,.121,.13,lilac)
    b(.164*i,1.412,.186,.207,.15,.159,skin,false,.381*i)
    gaze(b,.142*i,1.493,.238,.187,.214,'#f59944','#fced90',i*.318,i*.192)
    fur(.049,1.561,.271,.285,1.665,.092,.069,.065,shade)
    fur(.078,1.587,.292,.268,1.658,.106,.035,.034,lilac)
    fur(.091,1.382,.322,.078,1.294,.338,.047,.051,ivory)
    fur(.102,1.274,.314,.106,1.317,.323,.026,.031,ivory)
    b(.034*i,1.419,.302,.081,.069,.069,plum)
    b(.037*i,1.418,.333,.025,.022,.018,ink)
    fur(.03,1.698,.168,.186,1.787,.051,.086,.093,shade)
    fur(.044,1.633,-.158,.277,1.531,-.147,.096,.101,shade)
    fur(.049,1.604,-.21,.189,1.467,-.203,.068,.075,lilac)
  }
  lock(b,[0,1.703,.118],[.074,1.867,-.004],.105,.126,lilac)
  lock(b,[0,1.77,.084],[-.026,1.637,.248],.1,.091,shade)
  b(0,1.462,.25,.093,.111,.118,skin)
}

// Original amplifier imps. Stage colors carry through to the drum skins,
// glowing visors and instruments. Each room gets its own silhouette.
const venues={
  irving:['#abf46a','#81d7e2'], bowery:[pink,mint], townhall:[red,ivory],
  lpr:[ivory,red], terminal5:['#b583ff',mint], carnegie:[gold,ivory]
}

export function band({id,stage:{x,y,z}},n) {
  const drum=n===0, [trim,light]=venues[id]
  const rig=sculpt(figure(drum?'drums':'guitar',id,x+n*2.04,z+(drum?-.45:.382),y,-n*.2))
  const {b,bone,span,arm,soft,glint}=rig
  for(const i of sides) {
    b(i*.151,.327,0,.194,.525,.236,coal,false,i*.135)
    b(i*.181,.116,.069,.264,.232,.361,ink)
    soft(i*.181,.056,.076,.26,.055,.352,trim)
  }
  b(0,.779,0,.559,.706,.391,n>0?trim:coal)
  soft(0,.622,0,.552,.092,.41,ink)
  for(const i of sides)b(.102*i,1,.148,.132,.297,.105,n>0?ink:trim,false,-.437*i)
  b(0,.94,.211,.119,.114,.048,light,true)
  bone('head',0,1.093,0)
  const flip=n>0?-1:1, fur=n>0?'#3c3356':drum?'#382a43':'#252236'
  const iris=n>0?light:trim, sparkle=n>0?trim:light
  b(0,1.382,0,.729,.644,.582,fur)
  b(0,1.242,.112,.463,.324,.358,coal)
  b(0,1.25,.281,.205,n<0?.143:.079,.043,ink)
  if(n<0)b(0,1.214,.3,.123,.055,.021,pink)
  b(0,1.317,.294,.061,.041,.028,ink)
  glint(-.012,1.326,.307,.01)
  for(const i of sides) {
    const tuft=(x,y,z,u,v,t,h,d,c)=>lock(b,[x*i,y,z],[u*i,v,t],h,d,c)
    const tip=drum?1.687:n>0?1.863:1.762
    tuft(.248,1.479,-.018,.497,tip,-.097,.231,.196,trim)
    tuft(.284,1.511,.047,.463,tip-.035,-.013,.126,.094,light)
    tuft(.226,1.377,.074,.432,1.299,.038,.138,.186,fur)
    tuft(.21,1.336,.076,.372,1.212,.066,.102,.114,trim)
    gaze(b,.15*i,1.406,.26,.201,.226,iris,sparkle,.324*i,drum?.196*i:-.055*i)
    tuft(.064,1.495,.278,.243,1.553+(n===i?.042:0),.218,.043,.053,trim)
    tuft(.062,n<0?1.294:1.269,.301,.085,n<0?1.228:1.211,.3,.035,.03,ivory)
  }
  switch(id) {
    case 'irving':
      for(const i of sides) {
        lock(b,[.16*i,1.59,-.04],[.271*i,1.919,-.119],.152,.176,ice)
        lock(b,[.16*i,1.614,.023],[.225*i,1.783,.001],.069,.072,ivory)
      }
      lock(b,[.014*flip,1.626,.067],[-.128*flip,drum?1.847:1.968,-.036],.183,.22,trim)
      lock(b,[0,1.7,.059],[.028*flip,1.549,.267],.141,.194,trim)
      break
    case 'bowery':
      for(const i of sides) {
        b(.363*i,1.365,0,.124,.285,.309,light,false,0,0,'tube')
        b(.422*i,1.365,0,.062,.219,.232,ink,false,0,0,'tube')
        b(.452*i,1.365,0,.025,.122,.131,trim,true,0,0,'tube')
      }
      b(0,1.622,.021,.584,.248,.467,'#975478',false,.17*flip)
      lock(b,[.1*flip,1.68,.138],[-.243*flip,1.534,.228],.17,.176,trim)
      lock(b,[.153*flip,1.695,.112],[-.055*flip,1.521,.256],.112,.125,'#e798cf')
      break
    case 'townhall':
      b(.041*flip,1.717,0,.468,.413,.445,trim,false,-.514*flip)
      lock(b,[.058*flip,1.814,.011],[.328*flip,1.734,.075],.196,.23,trim)
      b(0,1.605,0,.682,.145,.567,ivory)
      b(.32*flip,1.726,.081,.166,.161,.168,ivory)
      for(const i of sides)lock(b,[-.145*flip,1.634,.223],[-.146*flip+.084*i,1.748,.212],.072,.08,'#57cb91')
      b(-.14*flip,1.658,.244,.059,.062,.054,red)
      break
    case 'lpr':
      b(-.055*flip,1.663,0,.654,.237,.546,red,false,.217*flip)
      b(0,1.581,.023,.594,.108,.483,ink)
      lock(b,[.019*flip,1.743,-.05],[.087*flip,1.842,-.084],.073,.082,coal)
      for(const i of sides)lock(b,[.029*i,1.302,.304],[.171*i,1.321,.281],.052,.048,ivory)
      break
    case 'terminal5':
      for(const k of [-1,0,1]) {
        const x=.226*k, y=k?1.843:drum?2.061:1.994
        lock(b,[.092*k,1.609,.012],[x,y,-.092],.162,.301,light)
        lock(b,[.091*k,1.652,.129],[x*.896,y-.065,.013],.064,.071,trim)
      }
      lock(b,[.079*flip,1.67,.134],[-.069*flip,1.521,.273],.081,.092,light)
      break
    case 'carnegie':
      for(const i of sides) {
        lock(b,[.206*i,1.57,-.07],[.193*i,1.918,-.141],.123,.155,ivory)
        lock(b,[.171*i,1.568,.129],[.037*i,1.764,.17],.109,.129,trim)
      }
      b(0,1.706,.004,.379,.227,.313,trim)
      lock(b,[0,1.687,.133],[.063*flip,1.533,.283],.137,.156,gold)
      break
  }
  if(drum)drumSet(rig,trim,light)
  else guitar(rig,n,trim,light)
  for(const i of sides) {
    const x=i*(drum?.398:i<0?.242:.346), h=drum?.925:i<0?.73:1.007
    arm(i,.309,1.029)
    b(.304*i,1.003,.041,.21,.213,.218,coal)
    span(.301*i,1.047,0,.38*i,.888,.112,.181,coal)
    b(.38*i,.888,.112,.183,.191,.201,coal)
    span(.38*i,.888,.11,x,h,.39,.134,trim)
    b(x,h,.432,.17,.167,.179,ivory)
    b(x-.052*i,h+.032,.488,.077,.08,.071,ice)
    if(drum)span(.373*i,.83,.43,.502*i,1.306,.388,.031,ivory)
    else for(const k of [-1,0,1])b(x+.04*k,h-.018,.51,.032,.08,.038,ivory,false,-.44)
  }
  return rig.actor
}

function drumSet({bone,b,disc,vertical,span,soft},trim,light) {
  bone('kit')
  disc(0,.421,.439,.807,.401,ink)
  disc(0,.421,.644,.792,.059,steel)
  disc(0,.421,.681,.709,.031,trim)
  disc(0,.421,.699,.619,.024,ink)
  soft(0,.421,.717,.224,.224,.034,light,.785,true)
  soft(0,.421,.734,.113,.113,.038,coal,.785)
  for(const i of sides) {
    span(.691*i,.039,.294,.691*i,1.224,.294,.037,steel)
    b(.691*i,.031,.294,.224,.06,.304,coal)
    b(.686*i,1.171,.319,.479,.052,.431,gold,false,-i*.111)
    b(.679*i,1.203,.316,.129,.067,.124,'#d87e33')
    vertical(.479*i,.659,.387,.337,.302,.342,trim)
    for(const k of sides)vertical(.479*i,.66+k*.139,.387,.36,.045,.359,ice)
    b(.478*i,.668,.555,.059,.207,.045,steel)
  }
}

function guitar({bone,b,soft,span},n,trim,light) {
  const body=n===1?ink:trim, wood='#b6784f', angle=.436
  bone('guitar',0,.801,.352)
  b(-.228,.691,.347,.412,.47,.152,body,false,angle)
  for(const i of sides)b(-.068,.78+i*.102,.354,.282,.206,.147,body,false,angle)
  b(-.169,.721,.411,.293,.302,.069,ivory,false,angle)
  soft(.219,.911,.373,.798,.102,.089,wood,angle)
  soft(.564,1.071,.377,.183,.136,.091,body,angle)
  for(const k of [-1,0,1])b(.559+.045*k,1.149+.021*k,.389,.036,.052,.044,ice,false,angle)
  for(const k of [-1,1])soft(-.154+.044*k,.728+.019*k,.449,.029,.16,.021,ink,angle)
  for(let k=0;k<4;k++)soft(.113+k*.08,.86+k*.037,.418,.01,.093,.013,ice,angle)
  for(const k of [-1,1])span(-.257,.686+k*.016,.465,.602,1.09+k*.016,.44,.009,light)
  for(const k of [-1,1])b(-.172+.061*k,.536,.406,.044,.045,.028,gold)
}
