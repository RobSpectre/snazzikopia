// Ada faces +Z. Her own left is +X, screen right in a front portrait.
const chalk='#fffaf1', snow='#fcf4e7', flax='#e7d6bb', fawn='#baaa97'
const silver='#d0ccc6', mist='#a9a6a0', ash='#847d79', soot='#454046'
const fur='#322c32', black='#18161e', mocha='#50413a'

// There is a single bend from the buried root to the feathered tip.
// Height and depth can differ, so the fringe lies flat against her forehead.
function tuft(b,x,y,z,u,v,w,width,color,depth=width*.74) {
  const dx=u-x,dy=v-y,dz=w-z
  b((x+u)/2,(y+v)/2,(z+w)/2,Math.hypot(dx,dy,dz),width,depth,color,false,
    Math.atan2(dy,Math.hypot(dx,dz)),Math.atan2(-dz,dx),'lock')
}

function ear(b,s) {
  // The left ear perks up with her lopsided grin. A dark fold runs down
  // each ear, with a few longer silvery hairs catching the light at the rim.
  const lift=s>0?.035:-.009
  b(s*.257,.88+lift,.198,.191,.201,.24,soot,false,.77*s)
  b(s*.304,.824+lift,.223,.158,.262,.179,black,false,.44*s)
  const tip=(x,y,z,u,v,w,r,c)=>tuft(b,s*x,y+lift,z,s*u,v+lift,w,r,c)
  tip(.246,.919,.235,.426,.789,.187,.122,soot)
  tip(.28,.886,.243,.424,.738,.215,.108,fur)
  tip(.285,.861,.254,.392,.68,.253,.119,black)
  tip(.277,.846,.242,.346,.616,.282,.102,fur)
  tip(.274,.813,.223,.308,.639,.316,.077,black)
  tip(.229,.933,.275,.38,.879,.236,.045,ash)
  tip(.266,.921,.294,.344,.83,.306,.025,mist)
  tip(.3,.863,.297,.378,.747,.291,.029,soot)
}

function eye(b,s) {
  // A curved ink lid, a warm amber rim low in the iris and a broad
  // reflection high on the pupil keep her expression legible at a distance.
  const x=s*.12, y=.808+(s>0?.005:0)
  b(x,y,.428,.155,.151,.096,black,false,-s*.085)
  b(x,y-.005,.444,.134,.134,.084,'#4a2b27')
  b(x,y-.017,.452,.124,.099,.074,'#a2603d')
  b(x,y-.022,.46,.102,.08,.066,'#d89159')
  b(x-.002,y+.008,.463,.119,.112,.064,'#110f18')
  b(x-.005,y+.018,.479,.095,.064,.035,'#272234')
  tuft(b,x-s*.032,y+.063,.442,x+s*.09,y+.034,.435,.026,black,.027)
  b(x-.022,y+.03,.496,.029,.028,.009,chalk,true)
  b(x+.017,y-.022,.493,.012,.012,.006,snow,true)
  b(x+.029,y-.033,.486,.014,.006,.005,'#ffc686',false,-.38)
}

// A short jaw proud of the upper muzzle. The incisors and the one large
// upturned canine sit entirely on Ada's left side.
function underbite(b) {
  b(.004,.597,.497,.221,.106,.187,flax)
  b(.008,.598,.541,.194,.085,.121,snow)
  for(const s of [-1,1]){
    tuft(b,s*.056,.602,.545,s*.129,.55,.527,.058,flax)
    tuft(b,s*.046,.595,.56,s*.08,.519+s*.006,.538,.052,snow)
    tuft(b,s*.022,.586,.57,s*.039,.532-s*.006,.577,.054,chalk)
    tuft(b,s*.062,.592,.577,s*.095,.544,.571,.031,snow)
  }
  tuft(b,0,.582,.56,.008,.516,.555,.054,flax)
  b(.006,.632,.564,.178,.044,.084,black,false,.07)
  b(-.05,.637,.558,.085,.018,.053,black,false,-.19)
  b(.055,.644,.554,.085,.023,.056,black,false,.27)
  b(.024,.623,.582,.121,.032,.059,'#30232b',false,.06)
  b(0,.663,.576,.013,.065,.018,black)
  const enamel='#fff2d2'
  b(.014,.633,.604,.016,.018,.014,enamel,false,.11,0,'soft')
  b(.033,.637,.603,.017,.022,.015,enamel,false,-.08,0,'soft')
  // Three overlapping sections keep the fang gently curved in profile.
  b(.058,.644,.601,.031,.046,.028,enamel,false,-.19)
  b(.06,.662,.6,.022,.036,.021,enamel,false,.08)
  b(.058,.678,.599,.011,.02,.012,enamel,false,.23)
  b(.023,.618,.594,.113,.013,.036,'#211a21',false,.05)
}

function fringe(b,s) {
  const sweep=(x,y,z,u,v,w,r,c,d)=>tuft(b,s*x,y,z,s*u,v,w+s*.004,r,c,d)
  // The crown sweeps back in broad overlapping locks. Preserve the pale
  // centre part and the slightly higher brow over her raised ear.
  const lift=s*.011
  // Let the swept part continue over her crown to the nape. This side
  // is in view when Ada is bounding ahead of the isometric camera.
  sweep(.018,.983,.201,.155,.874,.052,.134,silver,.106)
  sweep(.043,.951,.128,.194,.803,.082,.122,mist,.123)
  sweep(.057,.928,.11,.108,.754,.024,.119,ash,.092)
  sweep(.031,.892,.09,.056,.696,.036,.098,mist,.085)
  sweep(.076,.852,.069,.154,.666,.084,.102,silver,.081)
  sweep(.128,.873,.109,.21,.713,.114,.11,ash,.097)
  sweep(.081,.785,.073,.126,.62,.13,.092,silver,.087)
  sweep(.022,.762,.064,.048,.607,.121,.081,mist,.076)
  sweep(.034,.997,.202,.085,.927,.076,.066,chalk,.059)
  sweep(.03,.96,.199,.229,.977,.127,.132,mist,.123)
  sweep(.031,.963,.234,.206,1.038,.221,.111,silver,.123)
  sweep(.019,.984,.265,.156,1.059+lift,.245,.086,snow,.1)
  sweep(.023,.972,.307,.233,.967+lift,.318,.116,mist,.131)
  sweep(.053,.981,.319,.172,1.017+lift,.367,.078,silver)
  sweep(.016,.944,.365,.24,.911+lift,.378,.108,ash,.13)
  sweep(.015,.953,.38,.219,.974+lift,.371,.081,silver,.095)
  sweep(.019,.938,.407,.228,.903+lift,.408,.068,fawn)
  sweep(.027,.91,.429,.256,.832+lift,.383,.065,ash,.059)
  sweep(.036,.897,.441,.204,.862+lift,.442,.048,silver,.042)
  sweep(.05,.906,.454,.174,.89+lift,.458,.019,snow)
  sweep(.027,.922,.432,.17,.943+lift,.431,.042,mist)
  sweep(.011,.966,.367,.133,1.04+lift,.382,.065,snow,.073)
  sweep(.007,.969,.386,.147,.998+lift,.404,.042,chalk)
  sweep(.009,.934,.41,.086,.923+lift,.444,.048,chalk)
  sweep(.009,.895,.44,.069,.875+lift,.461,.034,snow)
}

function cheek(b,s) {
  // The charcoal mask breaks into warm grey and blond feathers below the
  // eye. Long cheek hairs frame the muzzle without obscuring her fang.
  const sweep=(x,y,z,u,v,w,r,c,d)=>tuft(b,s*x,y,z,s*u,v,w,r,c,d)
  sweep(.169,.817,.344,.314,.753,.311,.095,soot)
  sweep(.191,.791,.361,.298,.709,.346,.076,fur)
  sweep(.178,.761,.37,.277,.666,.341,.076,mocha)
  sweep(.19,.745,.37,.285,.649,.357,.046,ash)
  sweep(.136,.711,.393,.245,.58+s*.008,.352,.103,fawn,.082)
  sweep(.142,.723,.409,.28,.67,.38,.066,flax)
  sweep(.105,.702,.424,.19,.577,.431,.081,silver)
  sweep(.118,.686,.421,.204,.553-s*.009,.407,.057,flax)
  sweep(.156,.699,.428,.252,.631,.398,.035,snow)
  sweep(.077,.717,.443,.179,.628,.461,.063,snow)
  b(s*.077,.684,.473,.176,.13,.161,flax,false,-s*.24)
  b(s*.075,.693,.49,.158,.11,.139,snow,false,-s*.22)
  sweep(.058,.708,.488,.197,.682,.473,.075,snow)
  sweep(.076,.685,.495,.186,.606,.48,.074,flax)
  sweep(.066,.687,.515,.142,.574+s*.007,.521,.066,snow)
  sweep(.067,.671,.527,.106,.57,.558,.044,chalk)
  sweep(.044,.714,.533,.184,.711,.516,.032,chalk)
  sweep(.056,.683,.544,.156,.648,.547,.025,flax)
  for(const [x,y,z] of [[.073,.701,.556],[.09,.688,.558],[.071,.682,.557]])
    b(s*x,y,z,.008,.007,.006,'#9d7b66')
  sweep(.078,.688,.555,.231,.672+s*.011,.518,.004,snow,.004)
  sweep(.081,.674,.553,.213,.614-s*.008,.532,.004,flax,.004)
}

export function adaFace(b) {
  b(0,.8,.25,.554,.446,.44,mist)
  b(0,.735,.276,.524,.335,.386,silver)
  b(0,.683,.355,.386,.247,.258,flax)
  b(-.007,.928,.321,.155,.214,.215,chalk,false,-.08)
  b(-.003,.84,.417,.093,.246,.127,snow,false,.06)
  for(const s of [-1,1]){
    ear(b,s)
    b(s*.136,.886,.32,.249,.23,.244,ash,false,-s*.32)
    b(s*.145,.798,.355,.244,.206,.185,mocha,false,-s*.25)
    b(s*.13,.798,.395,.205,.174,.124,fur,false,-s*.26)
    b(s*.174,.705,.351,.187,.169,.182,fawn)
    fringe(b,s)
    cheek(b,s)
    eye(b,s)
  }
  b(0,.748,.473,.098,.175,.101,snow)
  underbite(b)
  b(0,.709,.555,.12,.077,.071,black)
  b(0,.696,.559,.082,.069,.057,black)
  for(const s of [-1,1]){
    b(.033*s,.706,.58,.031,.022,.019,'#090910',false,-s*.36)
    b(.029*s,.722,.58,.028,.007,.011,soot,false,-s*.23)
  }
  b(-.007,.732,.578,.038,.01,.012,ash,false,.11)
}
