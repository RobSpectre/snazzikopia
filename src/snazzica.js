import {figure} from './figure.js'

// A glossy toy portrait. Facial planes, catchlights, earrings and the
// copper locks belong to the head so the silhouette survives a head tilt.
export function snazzica(){
  const {actor,b,bone}=figure('hero','home',0,6,0,.785)
  const skin='#ffc49d', shadow='#d98469', ivory='#fff4d8', red='#c73359', wine='#8e1d44'
  const hair='#992e1b', copper='#d5662c', caramel='#ffad66', dark='#5d211b'
  const black='#170e1e', coal='#34233b', plum='#5b3552', knit='#e2255a', gold='#ffb957'
  const sides=[-1,1]
  function thread(a,c,w,col,lit=false){
    const [dx,dy,dz]=c.map((v,i)=>v-a[i]),run=Math.hypot(dx,dz)
    b(...c.map((v,i)=>(v+a[i])/2),Math.hypot(run,dy)+w*.56,w,w,col,lit,Math.atan2(dy,run),Math.atan2(-dz,dx),'tube')
  }
  function line(path,width,col,lit=false){for(let j=1;j<path.length;j++)thread(path[j-1],path[j],width,col,lit)}
  function hoop(x,y,z,r,w,col,tilt=0){
    line(Array.from({length:17},(_,i)=>[x+r*Math.cos(i*Math.PI/8),y+r*Math.sin(i*Math.PI/8),z+tilt*Math.cos(i*Math.PI/8)]),w,col)
  }
  // Skater dress, embroidered tee, silver buckles, crossbody bag.
  b(0,.904,0,.483,.477,.318,black,false,0,0,'soft')
  b(0,.661,0,.575,.197,.388,coal,false,0,0,'soft')
  b(0,.603,0,.592,.072,.401,black,false,0,0,'soft')
  b(0,.768,0,.504,.062,.355,plum,false,0,0,'soft')
  b(0,.778,.188,.113,.065,.029,gold,false,0,0,'soft')
  b(0,.778,.202,.071,.037,.014,black,false,0,0,'soft')
  for(const s of sides){
    b(.038*s,.962,.168,.079,.127,.021,knit,false,-.59*s)
    b(s*.192,1.025,.115,.096,.275,.067,coal,false,.38*s)
    for(let j=0;j<3;j++)b(s*(.155+.02*j),.989+j*.053,.16,.022,.022,.022,ivory)
  }
  line([[-.215,1.12,.15],[-.098,.976,.199],[.18,.752,.194],[.268,.711,.133]],.041,'#58304b')
  b(.272,.666,.129,.197,.188,.149,black,false,-.09,0,'soft')
  b(.272,.69,.2,.185,.094,.024,plum,false,-.09,0,'soft')
  b(.272,.656,.22,.05,.051,.014,gold)
  b(0,1.145,0,.203,.269,.197,skin)
  b(0,1.128,0,.46,.14,.363,wine,false,.076)
  b(0,1.153,.02,.449,.108,.368,knit,false,-.098)
  b(-.207,1.011,-.12,.127,.37,.094,red,false,-.24)
  b(-.212,1.105,.118,.119,.131,.108,knit)
  for(const s of sides){
    bone(s<0?'left':'right',.139*s,.63,0)
    b(.139*s,.429,0,.17,.474,.201,'#50354d')
    b(.139*s,.214,0,.197,.271,.221,black,false,0,0,'soft')
    b(.139*s,.112,.056,.215,.17,.344,coal,false,0,0,'soft')
    b(.139*s,.047,.053,.228,.09,.346,black,false,0,0,'soft')
    b(.139*s,.326,0,.204,.053,.23,plum)
    for(let j=0;j<3;j++)b(.139*s,.208+j*.037,.114,.114,.016,.017,'#fb6688',false,s*(j===1?-.17:.17))
    bone(s<0?'armL':'armR',s*.263,1.063,0)
    b(s*.306,.922,0,.144,.356,.17,skin,false,.18*s)
    b(s*.278,1.016,0,.194,.232,.235,coal,false,.19*s)
    b(s*.297,.973,.008,.198,.148,.238,black,false,.19*s)
    b(s*.342,.766,.025,.128,.238,.143,skin,false,-.03*s)
    b(s*.342,.706,.03,.14,.066,.155,black,false,0,0,'soft')
    for(let j=0;j<3;j++)b(s*(.311+j*.03),.707,.107,.017,.026,.013,gold)
    b(s*.341,.625,.043,.137,.156,.158,skin)
    b(s*.292,.644,.103,.075,.095,.08,skin,false,.41*s)
    // Seat the three studs along the tilted, curved shoulder seam.
    for(const j of [-1,0,1]){
      const arc=Math.cos(.48*j)
      b(s*(.278+.04*arc),1.016+.102*arc,.1175*Math.sin(.48*j),.041,.033,.041,ivory)
    }
    // Tattoo foliage, a stem and a little old-school black rose.
    const ink='#39324c'
    b(.333*s,.837,.104,.073,.066,.017,ink)
    b(.333*s,.837,.113,.032,.027,.006,'#ab737c')
    thread([.345*s,.84,.1],[.323*s,.756,.099],.011,ink)
    for(let j=0;j<3;j++)b(s*(j%2?.313:.352),.81-.022*j,.104,.046,.015,.008,ink,false,s*(j%2?-.54:.62))
  }
  bone('head',0,1.177,0)
  // One tilted surface from forehead to chin, with no cheek seams.
  b(0,1.522,-.065,.747,.689,.608,dark)
  b(0,1.46,.044,.48,.608,.635,skin,false,.34,-Math.PI/2)
  b(0,1.58,-.127,.763,.623,.516,hair)
  b(0,1.493,-.208,.679,.547,.35,dark)
  // A little six-sided coffin on a short, angled chain. Keep the rim on
  // the front plane and the cross slightly proud of the black enamel.
  function earring(s) {
    const silver='#d3dfeb', enamel='#120f1c', tilt=.072*s+.046
    const pendant=(x,y,z)=>[.319*s+x*Math.cos(tilt)-y*Math.sin(tilt),
      1.232+x*Math.sin(tilt)+y*Math.cos(tilt),z]
    b(s*.313,1.315,.109,.026,.026,.024,silver)
    thread([s*.313,1.315,.109],pendant(0,.057,.145),.009,silver)
    const rim=[[-.018,.057],[.018,.057],[.035,.026],[.02,-.057],[-.02,-.057],[-.035,.026]]
    for(let i=0;i<8;i++){
      const y=.057-(i+.5)*.114/8
      const half=.035-(y>.026?.017*(y-.026)/.031:.015*(.026-y)/.083)
      b(...pendant(0,y,.145),half*2,.01425,.016,enamel,false,tilt,0,'box')
    }
    line([...rim,rim[0]].map(([x,y])=>pendant(x,y,.155)),.0065,silver)
    b(...pendant(0,.001,.156),.008,.058,.005,silver,false,tilt,0,'box')
    b(...pendant(0,.013,.156),.031,.008,.005,silver,false,tilt,0,'box')
  }
  for(const s of sides){
    b(s*.306,1.354,.057,.104,.17,.106,skin)
    earring(s)
    // Author locks from a buried root to a sharp tip, mirrored through the
    // centre part. The sculpted ridge follows the same path as the strand.
    const lock=([x,y,z],[u,v,t],h,d,color)=>{
      const dx=(u-x)*s,dy=v-y,dz=t-z,run=Math.hypot(dx,dz)
      b((x+u)*s*.5,(y+v)*.5,(z+t)*.5,Math.hypot(run,dy),h,d,color,false,
        Math.atan2(dy,run),Math.atan2(-dz,dx),'lock')
    }
    const auburn='#84271f', russet='#b74224', ginger='#ed813e'
    // Sweep the nape upwards to expose the centre seam and both hair ties.
    b(.155*s,1.546,-.235,.385,.606,.325,hair,false,-.43*s)
    lock([.05,1.326,-.284],[.319,1.835,-.199],.186,.194,russet)
    lock([.046,1.38,-.352],[.288,1.771,-.252],.098,.107,copper)
    lock([.092,1.466,-.387],[.199,1.653,-.336],.024,.033,ginger)
    lock([.241,1.373,-.16],[.361,1.812,-.14],.154,.207,russet)
    lock([.283,1.443,-.216],[.369,1.786,-.152],.063,.142,copper)
    b(.31*s,1.785,-.069,.278,.107,.312,wine,false,.61*s)
    b(.312*s,1.797,-.068,.289,.085,.318,knit,false,.61*s)
    // Each knot has a single small shadow core. Interlocking sweeps wrap
    // around its front, crown and back, with short, broken bands of light.
    const bx=.36, by=1.895+.006*s, bz=-.071
    b(bx*s,by,bz,.276,.258,.267,auburn,false,.48*s)
    const knot=([x,y,z],[u,v,t],h,d,color)=>lock(
      [bx+x,by+y,bz+z],[bx+u,by+v,bz+t],h,d,color)
    for(const f of sides){
      knot([-.07,-.047,.023*f],[.122,.097,.057*f],.182,.228,hair)
      // A ribbon sweeps over the crown, curling back across the turn
      // below it. Split its reflection into two crisp, unequal wedges.
      knot([-.108,.016,.071*f],[.104,.104,.06*f],.109,.164,russet)
      knot([-.098,.035,.104*f],[.097,.115,.041*f],.077,.109,copper)
      knot([-.076,.059,.141*f],[.043,.107,.093*f],.029,.038,ginger)
      knot([-.055,.061,.155*f],[.015,.092,.128*f],.016,.022,caramel)
      knot([.081,.083,.063*f],[-.067,-.038,.135*f],.096,.122,russet)
      knot([.075,.081,.105*f],[-.061,-.027,.148*f],.053,.064,copper)
      knot([.056,.071,.134*f],[-.014,.026,.163*f],.019,.027,ginger)
      knot([-.103,-.031,.065*f],[.126,.077,.034*f],.12,.154,russet)
      knot([-.088,-.067,.088*f],[.132,.033,.071*f],.071,.126,copper)
      knot([-.062,-.083,.094*f],[.111,-.017,.075*f],.05,.079,russet)
      knot([-.054,-.032,.137*f],[.029,.014,.152*f],.026,.021,ginger)
      knot([-.027,-.035,.144*f],[.012,-.01,.149*f],.014,.018,caramel)
      knot([.052,.075,.046*f],[.125,-.108,.003*f],.126,.143,russet)
      knot([.103,.059,.065*f],[.148,-.048,.032*f],.052,.071,copper)
    }
    knot([-.08,.053,-.044],[.097,.089,.11],.121,.157,hair)
    knot([-.069,.097,-.069],[.053,.123,.085],.068,.119,copper)
    knot([-.054,.117,-.043],[.022,.146,.043],.034,.058,ginger)
    knot([.019,.052,-.079],[.14,.113,-.101],.09,.092,russet)
    knot([.078,.037,-.034],[.179,.036,-.121],.065,.076,copper)
    // A slightly staggered curtain fringe, broad at the part and tapering
    // to fine tips beside the brow. Leave the lower lids and cheeks bare.
    b(.158*s,1.724,.006,.447,.293,.462,hair,false,-s*.37)
    b(.325*s,1.559,-.027,.151,.362,.373,hair,false,-.112*s)
    const flick=.018*s
    lock([.032,1.746,.064],[.438,1.648,.011],.201,.32,russet)
    lock([.026,1.778,.137],[.402,1.51,.135],.184,.261,hair)
    lock([.014,1.79,.173],[.368,1.502+flick,.215],.151,.198,russet)
    lock([.018,1.778,.201],[.285,1.575+flick,.243],.128,.147,hair)
    lock([.049,1.792,.216],[.318,1.603+flick,.244],.077,.127,russet)
    lock([.029,1.794,.237],[.343,1.561-flick,.231],.078,.101,copper)
    lock([.021,1.765,.244],[.249,1.604+flick,.26],.067,.089,russet)
    lock([.058,1.743,.268],[.218,1.625-flick,.27],.042,.045,copper)
    lock([.099,1.739,.286],[.199,1.677+flick,.283],.014,.017,ginger)
    if(s<0){
      lock([.018,1.786,.195],[.086,1.611,.251],.061,.087,hair)
      lock([.016,1.767,.229],[.079,1.64,.263],.035,.055,copper)
    }else{
      lock([.043,1.819,.155],[.333,1.677,.222],.071,.102,russet)
      lock([.094,1.81,.197],[.302,1.7,.232],.033,.051,ginger)
    }
    lock([.057,1.799,.267],[.224,1.696+flick,.293],.036,.039,ginger)
    lock([.104,1.766,.277],[.179,1.719+flick,.296],.019,.024,caramel)
    lock([.098,1.716,.209],[.228,1.606+flick,.243],.059,.087,hair)
    lock([.286,1.683,.096],[.398,1.225,.073],.133,.181,hair)
    lock([.297,1.631,.157],[.365,1.334+flick,.192],.103,.118,copper)
    lock([.311,1.577,.201],[.352,1.412,.218],.033,.042,ginger)
    lock([.303,1.563,.175],[.286,1.369+flick,.193],.056,.072,russet)
    lock([.357,1.503,.082],[.387,1.271,.136],.064,.101,russet)
    // Lined almond eyes and a lifted outer corner.
    const x=.137*s,y=1.438
    b(x,y+.018,.263,.185,.105,.038,black,false,s*.132,s*.35)
    b(x,y,.267,.167,.107,.043,ivory,false,s*.099,s*.35)
    b(x-.004*s,y+.004,.289,.096,.107,.03,'#412b2c')
    b(x-.004*s,y+.002,.302,.082,.094,.02,'#678274')
    b(x-.006*s,y+.014,.312,.058,.075,.012,black)
    b(x-.023,y+.035,.321,.027,.029,.009,ivory,true)
    b(x+.012,y-.014,.322,.011,.012,.008,'#b7ebdc',true)
    b(s*.216,1.481,.238,.105,.017,.016,black,false,s*.44,s*.42)
    b(s*.136,1.542,.254,.16,.029,.023,dark,false,s*.172,s*.38)
    b(s*.217,1.546,.207,.054,.017,.019,dark,false,-.39*s,s*.39)
  }
  b(0,1.382,.28,.064,.11,.047,skin)
  b(0,1.348,.296,.08,.046,.053,'#f6ab83')
  b(-.026,1.339,.319,.02,.009,.011,shadow)
  hoop(-.036,1.325,.314,.018,.0058,'#ffe9b6',-.006)
  // Half smile, asymmetric outer corners and gloss.
  b(.006,1.277,.269,.137,.036,.026,wine,false,.088)
  b(.003,1.261,.263,.106,.033,.021,red,false,.05)
  for(const s of sides)b(s*.025,1.283,.28,.065,.026,.014,wine,false,-s*.16+.08)
  b(.073,1.288,.262,.046,.015,.016,wine,false,.475)
  b(-.008,1.26,.275,.045,.009,.006,'#ff8592')
  return actor
}
