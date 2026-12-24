import { figure } from './figure.js'

// The Sideshow performer's sea crown, copper waves and asymmetric face
// painting follow the left-hand portrait in the supplied group photograph.
export function obsidian() {
  const {actor,b,bone}=figure('obsidian','sideshow',11,52.48,.697)
  const skin='#efad89', shadow='#db876b', berry='#992043'
  const hair='#731c2d', red='#a9312d', dark='#49172a', copper='#ce5632'
  const ink='#191428', midnight='#132744', blue='#106b97', tide='#19acc4'
  const mint='#68eee0', gold='#eaa54a', pearl='#fff4d6', coral='#e86844'
  const sides=[-1,1]
  function stroke([x,y,z],[u,v,t],size,color) {
    const flat=Math.hypot(u-x,t-z)
    b((x+u)/2,(y+v)/2,(z+t)/2,Math.hypot(flat,v-y)+size*.52,size,size,color,
      false,Math.atan2(v-y,flat),Math.atan2(z-t,u-x),'tube')
  }

  // The low belt and sequin skirt continue all the way around the back so
  // the surface catches each stage lamp in turn during her second act.
  b(0,1.178,0,.212,.291,.196,skin)
  b(0,1.112,0,.746,.177,.312,skin)
  b(0,.946,0,.561,.475,.379,midnight)
  b(0,.79,0,.613,.179,.409,ink)
  b(0,.779,0,.614,.082,.417,gold)
  b(0,.772,.212,.129,.131,.043,gold)
  b(0,.772,.234,.092,.094,.049,mint,true)
  b(0,.536,0,.682,.594,.427,midnight)
  b(0,.343,0,.535,.371,.356,blue)
  for(const side of sides) {
    b(side*.182,1.044,.148,.253,.146,.103,ink,false,side*.14)
    stroke([side*.264,1.154,.077],[side*.203,1.042,.176],.025,midnight)
    b(side*.116,1.074,.19,.228,.025,.025,gold,false,side*.287)
    b(side*.105,.813,.197,.141,.03,.028,gold,false,side*.254)
    b(side*.179,.826,.169,.049,.043,.046,pearl)
  }
  const scales=['#068eaf','#31cfcb','#1497b4','#2baccd','#05779a']
  for(let row=0;row<5;row++) {
    const width=[.224,.274,.321,.337,.31][row]
    const depth=[.162,.184,.21,.218,.193][row]
    for(let j=0;j<9;j++) {
      const a=(j+(row%2)*.5)*2*Math.PI/9
      b(width*Math.sin(a),.291+row*.101,depth*Math.cos(a),.656*width,.152,.058,
        scales[(j+3*row)%scales.length],false,0,a)
    }
  }
  for(const side of sides) {
    bone(side<0?'left':'right',side*.12,.298,0)
    b(side*.129,.161,0,.192,.291,.253,midnight)
    b(side*.169,.09,.053,.264,.158,.384,blue)
    for(let i=0;i<3;i++) b(side*(.163+.071*i),.078,.103-i*.054,.142,.119,.32,
      [tide,'#22c1c0',blue][i],false,side*.083,-side*(.12+.27*i))
    b(side*.143,.177,.016,.191,.038,.264,gold)

    bone(side<0?'armL':'armR',side*.39,1.15,0)
    const x=side*.391
    b(x,1.043,0,.171,.307,.195,skin)
    b(x,.919,0,.154,.175,.168,skin)
    b(x,.795,.01,.157,.31,.18,'#462538')
    b(x,.916,.007,.155,.064,.171,ink)
    // Crossed mesh strips, rhinestones and a ring on the opera gloves.
    for(let j=0;j<4;j++) {
      const y=.709+j*.052
      for(const k of sides) b(x,y,.089,.122,.01,.016,ink,false,k*.577)
      b(x+side*(j%2?.034:-.034),y+.014,.099,.021,.021,.021,j%2?mint:pearl,true)
    }
    b(x,.673,.018,.147,.055,.162,gold)
    b(x,.609,.019,.148,.165,.165,ink)
    b(x-side*.062,.614,.072,.063,.099,.058,'#3f2543',false,-side*.38)
    b(x,.598,.101,.054,.049,.029,tide,true)
  }

  bone('head',0,1.21,0)
  // Underlayer and flowing locks behind the shoulders. The off-centre part
  // sweeps away from the blue scrollwork and falls across her other temple.
  b(0,1.33,-.238,.785,1.163,.368,dark)
  b(0,1.592,-.067,.782,.714,.64,hair)
  for (const side of sides) {
    for(let i=0;i<5;i++) {
      const x=side*(.327+.035*Math.cos(2.5*i+side)), y=1.639-i*.19
      b(x,y,-.153,.216,.404,.441,i%2?dark:hair,false,side*.22*Math.cos(i*3))
      if(i%2===0) b(x,y,-.345,.127,.322,.129,red,false,side*.31*Math.sin(i+1))
    }
    b(side*.153,1.257,-.383,.283,1.061,.155,hair,false,-side*.084)
    b(side*.344,1.448,.014,.079,.147,.099,skin)
    b(side*.353,1.372,.05,.053,.07,.044,pearl)
  }
  b(0,1.535,.018,.706,.675,.602,skin)
  // All small face details follow the actual surface of the cheek sphere.
  const face=(x,y)=>.018+.301*Math.sqrt(Math.max(.002,1-(x/.353)**2-((y-1.535)/.3375)**2))
  const detail=(x,y,w,h,d,color,layer=0,angle=0,lit=false)=>{
    b(x,y,face(x,y)+layer,w,h,d,color,lit,angle,Math.asin(x/.379))
  }
  for(const side of sides) {
    const x=side*.14
    detail(side*.191,1.421,.135,.049,.012,'#e68b75',.001,side*.083)
    detail(x,1.534,.203,.106,.046,'#39b9be',.007,side*.156)
    detail(x,1.523,.183,.088,.04,'#b8d87a',.02,side*.13)
    detail(x,1.494,.168,.114,.067,ink,.015,side*.083)
    detail(x,1.489,.158,.093,.056,'#fff9ef',.031,side*.073)
    detail(x-side*.009,1.492,.094,.101,.036,'#24525d',.049)
    detail(x-side*.009,1.497,.07,.086,.028,ink,.061)
    detail(x-side*.009-.014,1.518,.022,.026,.012,pearl,.076,0,true)
    detail(x-side*.009+.021,1.48,.012,.014,.009,mint,.076)
    detail(x,1.54,.172,.026,.03,ink,.044,side*.112)
    detail(side*.224,1.548,.106,.028,.026,ink,.033,side*.408)
    detail(side*.216,1.56,.082,.015,.019,ink,.027,side*.68)
    detail(side*.136,1.613,.16,.037,.03,dark,.012,side*.2)
    detail(side*.224,1.616,.093,.024,.025,dark,.011,-side*.313)
  }
  detail(0,1.431,.07,.06,.058,'#f4b28c',.006)
  detail(.001,1.405,.041,.013,.011,shadow,.019)
  detail(.009,1.343,.131,.059,.041,berry,.009,-.054)
  detail(.009,1.326,.094,.03,.038,'#cc3655',.019)
  for(const side of sides) detail(.008+side*.029,1.361,.082,.033,.034,berry,.014,-side*.325)
  detail(.009,1.348,.097,.013,.02,'#5a112c',.034)
  detail(.024,1.333,.035,.009,.017,'#ff9092',.038)

  // A painted wave along the left temple, curling down toward the cheek.
  const point=([x,y])=>[x,y,face(x,y)+.011]
  const paint=(curve,width,color)=>{
    for(let i=1;i<curve.length;i++) stroke(point(curve[i-1]),point(curve[i]),width,color)
  }
  detail(-.218,1.674,.1,.087,.017,'#a8c990',.001,.484)
  detail(-.166,1.727,.1,.066,.018,'#7dcebf',.001,.341)
  paint([[-.222,1.619],[-.261,1.636],[-.275,1.666],[-.248,1.692],[-.204,1.677],
    [-.203,1.65],[-.227,1.641],[-.241,1.653],[-.229,1.663]],.01,midnight)
  paint([[-.253,1.687],[-.218,1.731],[-.169,1.736],[-.15,1.713],[-.165,1.695],
    [-.185,1.708],[-.173,1.718]],.0085,'#1c486c')
  paint([[-.276,1.66],[-.307,1.591],[-.303,1.52],[-.277,1.463],
    [-.245,1.445],[-.223,1.465],[-.246,1.478],[-.25,1.461]],.007,midnight)
  for(let j=0;j<4;j++) detail(-.284+j*.037,1.638+.025*j,.016,.018,.013,pearl,.015)

  for(const side of sides) {
    for(let i=0;i<4;i++) {
      const x=side*((side<0?.333:.312)+.018*Math.sin(i*3)), y=1.618-i*.19
      const curl=side*(i%2?-.23:.25)
      const z=side<0?.049:.163
      b(x,y,z,.146,.322,.206,i%2?hair:red,false,curl)
      b(x-side*.012,y+.023,z+.093,.038,.208,.033,i%2?red:copper,false,curl)
    }
  }
  b(.177,1.767,.176,.452,.168,.176,red,false,-.418)
  b(.159,1.779,.251,.333,.058,.061,copper,false,-.388)
  b(-.103,1.807,.116,.393,.13,.184,hair,false,.29)

  // Ivory turret shells rise behind three fluted scallops. Each whorl
  // overlaps its neighbour and narrows towards the spire.
  for(const side of sides) {
    for(const outer of [false,true]) {
      const a=side*(outer?.872:.193), step=outer?.043:.064
      const root=outer?.212:.086
      for(let i=0;i<6;i++) {
        const w=.113-.019*i
        b(.025+side*root+Math.sin(a)*step*i,(outer?1.94:2.021)+Math.cos(a)*step*i,
          .013,w,step*1.55,w,i%2?pearl:'#e7c197',false,-a)
      }
    }
  }
  function shell(x,y,z,rotation,size,base,flute,count) {
    const s=Math.sin(rotation), c=Math.cos(rotation)
    b(x+s*size*.4,y+c*size*.4,z,size*1.01,size*.92,.104,base,false,-rotation)
    for(let i=-count;i<=count;i++) {
      const a=rotation+i*.895/count, length=size*(.965-.179*Math.abs(i)/count)
      b(x+Math.sin(a)*length*.51,y+Math.cos(a)*length*.51,z+.043,
        size*.106,length,.052,i%2?flute:base,false,-a)
      if(i%2===0 && count>2) b(x+Math.sin(a)*length*.92,y+Math.cos(a)*length*.92,z+.07,
        .025,.025,.025,pearl)
    }
  }
  shell(-.22,1.802,.078,-.584,.215,'#f5a063',pearl,2)
  shell(.233,1.815,.08,.632,.208,berry,'#f4a050',2)
  shell(-.098,1.873,.117,-.309,.264,coral,'#ffb389',3)
  shell(.089,1.845,.15,.158,.331,'#8e342e','#e37a4d',4)
  b(0,1.822,.123,.734,.089,.24,gold)
  for(let i=-5;i<=5;i++) {
    const a=i*.239
    b(.337*Math.sin(a),1.835-.048*a*a,.232*Math.cos(a)+.047,
      .066,.072,.077,i%3?pearl:tide,i%3===0)
  }
  b(.041,1.87,.248,.135,.143,.085,gold)
  b(.041,1.872,.282,.086,.107,.052,mint,true)
  return actor
}
