import { figure } from './figure.js'
import { ada } from './ada.js'
import { sweep } from './sweep.js'

const ink='#211c2b', brown='#39252c', milk='#fff6de', gold='#ffb548'
const ginger='#d57b39', apricot='#f6b785', honey='#ffce84', black='#100f1c'
const snow='#fffbee', cream='#f9e5c9', coral='#e65b78', sides=[-1,1]

// The width is perpendicular to the tuft's root-to-tip axis. Flatten the
// profile against the face for short markings and leave the ruff fuller.
function tuft(b,x,y,z,u,v,w,width,color,depth=width*.74) {
  const dx=u-x, dy=v-y, dz=w-z
  b((x+u)*.5,(y+v)*.5,(z+w)*.5,Math.hypot(dx,dy,dz),width,depth,color,false,
    Math.atan2(dy,Math.hypot(dx,dz)),Math.atan2(-dz,dx),'lock')
}

function brush(b,calico) {
  // Fleur has a finer tortoiseshell brush, Molly a plush white-tipped one.
  // The roots are buried behind the hip. Both curl back towards the head.
  const sign=calico?1:-1
  const knots=[[0,.424,-.365],[.05,.48,-.506],[.166,.549,-.594],
    [.315,.646,-.607],[.411,.778,-.56],[.444,.899,-.492],
    [.408,.979,-.427],[.331,1.007,-.393]]
  const coat=calico?[ginger,ginger,ink,ink,ginger,ginger,milk]:[ink,ginger,ink,ginger,brown,ink,apricot]
  const path=[]
  const count=(knots.length-1)*7
  for(let k=0;k<=count;k++) {
    const i=Math.min(knots.length-2,Math.floor(k/7)), t=k/7-i, u=k/count
    const [a,p,q,d]=[-1,0,1,2].map(n=>knots[Math.max(0,Math.min(knots.length-1,i+n))])
    const [x,y,z]=p.map((v,j)=>.5*(2*v+(q[j]-a[j])*t+
      (2*a[j]-5*v+4*q[j]-d[j])*t*t+(3*v-3*q[j]+d[j]-a[j])*t*t*t))
    // Ease into a round cap, not a visible flat disc. The native and
    // offline representations share these centres, bands and radii.
    const cap=Math.max(0,(u-.87)/.13)
    const radius=(calico?.076:.059)*(1-.32*u**1.7)*Math.sqrt(Math.max(.001,1-cap*cap))
    path.push([sign*x,y+(calico?.036:0)*u,z,radius,coat[i]])
  }
  sweep(b,path)
}

function ear(b,s,calico,bib) {
  const outside=s<0?ink:ginger
  const tip=s*(calico?.282:.256), height=1.158+(s<0?.002:calico?.009:-.011)
  // A single pinna rising through the crown. A second flat, warm inset
  // catches the light inside the rim. Small folded hairs sit at the base.
  tuft(b,s*.128,.863,.229,tip,height,.242,.223,outside,.156)
  tuft(b,s*.145,.937,.285,tip*.93,height-.032,.267,.126,'#bf525d',.069)
  tuft(b,s*.156,.961,.311,tip*.87,height-.064,.289,.094,'#ff9981',.036)
  tuft(b,s*.172,.944,.333,s*.219,1.042,.316,.055,bib,.039)
  tuft(b,s*.179,.941,.337,s*.237,1.004,.33,.046,calico?snow:honey,.033)
}

function eye(b,s,calico) {
  const x=s*(calico?.127:.132), y=.813+(s<0?.002:0)
  const yaw=s*.255, c=Math.cos(yaw), a=Math.sin(yaw)
  // All of the iris layers and reflections follow the same oblique
  // surface, including in the side view when Fleur lifts the envelope.
  function lens(u,v,w,width,height,depth,color,glow=false) {
    b(x+c*u+a*w,y+v,.424+c*w-a*u,width,height,depth,color,glow,0,yaw)
  }
  const tint=calico?['#296f64','#61c598','#b9f9a6']:['#a25c24','#f6a32e','#ffe594']
  lens(0,0,0,.174,.177,.098,'#221624')
  lens(0,-.004,.014,.155,.158,.09,tint[0])
  lens(0,-.016,.02,.147,.129,.087,tint[1])
  lens(0,-.028,.025,.127,.097,.079,tint[2])
  lens(-s*.003,.008,.031,calico?.119:.111,.135,.087,black)
  lens(-.01,.025,.06,.086,.065,.032,'#292438')
  lens(-.019,.032,.073,.032,.032,.015,snow,true)
  lens(.021,-.023,.067,.014,.014,.009,milk,true)
  // A little outer flick and asymmetric eyebrow above the dark lash line.
  tuft(b,x+s*.028,y+.061,.44,x+s*.113,y+.068,.407,.032,black,.031)
  tuft(b,x+s*.056,y+.043,.432,x+s*.114,y+.038,.403,.021,black,.026)
  const lift=s<0?.011:0
  tuft(b,x-s*.033,y+.105+lift,.44,x+s*.053,y+.092,.424,.022,
    calico?s<0?'#93462c':cream:s<0?honey:'#da9154',.022)
}

function muzzle(b,calico,bib) {
  // Fleur's bite is (0,.655,.524). Keep that spot on the lip behind the
  // two whisker pads so the opening envelope sits between her teeth.
  b(0,.642,.394,.274,.143,.211,bib)
  b(0,.656,.49,.169,.05,.073,'#472333')
  b(0,.654,.518,.052,.027,.021,'#b84e59')
  b(0,.747,.452,.114,.158,.112,bib)
  for(const s of sides) {
    b(.059*s,.698,.474,.148,.112,.156,bib,false,-s*.09)
    tuft(b,.049*s,.657,.528,.133*s,.678,.493,.013,'#602f34',.012)
    // The three hairs on one cheek leave from different rooted spots.
    // Each tapers to a fine point, just clear of the letter on the bottom.
    for(let k=0;k<3;k++) {
      const x=[.076,.103,.083][k],y=[.71,.693,.676][k],z=[.548,.536,.544][k]
      b(s*x,y,z,.011,.011,.009,calico?'#bc796d':'#a15b47')
      tuft(b,s*x,y,z,s*[.328,.358,.326][k],y+[.038,.003,-.039][k]+s*.005,
        .456-.009*k,.0085,calico?snow:milk,.007)
    }
  }
  b(0,.721,.55,.081,.046,.052,'#9e3047')
  b(0,.726,.553,.077,.04,.05,coral)
  tuft(b,0,.731,.56,0,.695,.562,.058,coral,.031)
  b(-.009,.734,.576,.025,.009,.007,'#ffd2b2',false,.09)
}

function face(b,calico,fur,bib) {
  // Keep the broad ivory blaze on Molly and the fine apricot streak on
  // Fleur. The orange brow and the opposite cheek form a diagonal pair.
  b(0,.798,.254,.585,.47,.448,fur)
  b(0,.72,.283,.555,.327,.392,fur)
  b(-.13,.886,.296,.277,.272,.288,ginger,false,.28)
  b(.141,.88,.297,.248,.285,.279,ink,false,-.27)
  b(-.224,.74,.326,.132,.213,.177,calico?ginger:ink,false,.28)
  b(.217,.746,.316,.137,.204,.214,calico?ink:ginger,false,-.29)
  if(calico)b(-.004,.856,.409,.128,.225,.122,snow,false,-.09)
  tuft(b,-.063,.986,.372,.018,.846,.489,calico?.083:.046,bib,calico?.067:.054)
  tuft(b,-.035,.962,.347,-.127,1.027,.306,.064,calico?snow:apricot,.066)
  tuft(b,.006,.95,.33,.122,1.048,.291,.068,calico?milk:ink,.067)
  for(const s of sides) {
    ear(b,s,calico,bib)
    const side=calico?snow:s<0?ginger:brown
    const rim=calico?s<0?ginger:ink:s<0?ink:ginger
    b(s*.151,.698,.309,.257,.218,.249,side)
    tuft(b,s*.188,.802,.327,s*.319,.729,.262,.092,rim,.102)
    tuft(b,s*.195,.746,.349,s*.315,.665,.327,.091,side,.079)
    tuft(b,s*.183,.701,.35,s*.269,.595,.294,.084,calico?cream:side,.077)
    tuft(b,s*.146,.686,.394,s*.239,.617,.38,.064,side,.061)
    tuft(b,s*.095,.679,.417,s*.191,.598,.379,.078,calico?cream:side,.074)
    tuft(b,s*.153,.739,.404,s*.239,.713,.397,.029,calico?'#ffb192':apricot,.022)
    eye(b,s,calico)
  }
  muzzle(b,calico,bib)
}

function chest(b,calico,fur,bib) {
  // The collar and heart tag remain free of the V of lighter chest fur.
  const band=calico?'#38cbbb':'#8040ad', edge=calico?'#96ffdf':'#d398ff'
  b(0,.548,.156,.361,.246,.39,fur)
  for(const s of sides) {
    tuft(b,s*.135,.457,.234,s*.216,.331,.229,.091,calico?milk:fur,.089)
    tuft(b,s*.047,.447,.293,s*.139,.319,.281,.091,bib,.093)
    tuft(b,s*.058,.408,.298,s*.099,.269,.29,.099,calico?cream:honey,.07)
  }
  tuft(b,0,.429,.313,0,.22,.292,.127,bib,.078)
  b(0,.534,.146,.058,.365,.448,band,false,Math.PI/2,0,'tube')
  for(const s of sides) b(0,.534+s*.026,.146,.007,.368,.451,edge,false,Math.PI/2,0,'tube')
  b(0,.496,.365,.029,.079,.024,gold)
  b(0,.438,.366,.106,.105,.036,gold)
  b(0,.438,.383,.078,.077,.019,'#8c5323')
  for(const s of sides) b(s*.012,.441,.393,.028,.044,.012,gold,true,-s*.59)
}

export function mammal(id,stop,x,z,unlock=0) {
  if(id==='ada') return ada(stop,x,z,unlock)
  const calico=id==='molly'
  const {b,bone,actor}=figure(id,stop,x,z,0,calico?.28:.57,unlock)
  const fur=calico?'#fff8e6':brown, bib=calico?milk:apricot
  b(0,.39,-.064,.424,.384,.666,fur)
  b(0,.413,-.232,.427,.374,.386,fur)
  b(0,.428,.137,.403,.383,.364,fur)
  b(0,.403,.201,.316,.365,.27,bib)
  b(0,.303,-.04,.342,.18,.482,bib)
  b(-.129,.457,-.182,.183,.279,.312,ginger,false,-.21)
  b(.128,.448,-.223,.192,.312,.238,ink,false,.23)
  b(.165,.435,-.063,.103,.175,.156,ginger)
  b(-.118,.486,.068,.158,.189,.153,calico?ink:ginger)
  b(.037,.553,-.171,.166,.108,.23,calico?ginger:ink)
  for(const s of sides) {
    tuft(b,s*.151,.478,-.177,s*.197,.336,-.333,.107,s<0?ginger:ink,.132)
    tuft(b,s*.119,.513,-.012,s*.212,.34,-.094,.088,s<0&&calico?ink:ginger,.116)
    tuft(b,s*.143,.399,-.018,s*.185,.258,-.125,.077,fur,.104)
  }
  chest(b,calico,fur,bib)
  for(const s of sides) {
    for(const j of sides) {
      const px=s*.141, pz=j*.207-.052
      const sock=calico?milk:bib, coat=s===j?fur:ginger
      // Hip pivots and pad dimensions match the native planted paw solver.
      const leg=j<0?(s<0?'left':'right'):(s<0?'frontL':'frontR')
      bone(leg,px,.35,pz)
      b(px,.29,pz,j<0?.162:.145,.25,j<0?.192:.173,coat)
      b(px,.203,pz,.128,.256,.13,coat)
      b(px,.118,pz+.005,.126,.144,.135,sock)
      b(px,.063,pz+.031,.155,.124,.184,sock)
      for(const k of [-1,0,1])
        b(px+k*.044,.046,pz+.097-.009*Math.abs(k),.059,.083,.092,sock)
    }
  }
  bone('tail',0,.424,-.365)
  brush(b,calico)
  bone('head',0,.568,.174)
  face(b,calico,fur,bib)
  return actor
}
