import {figure} from './figure.js'
import {rods,spline,surface} from './surface.js'

// The Sideshow performer's sea crown, copper waves and asymmetric face
// painting follow the left-hand portrait in the supplied group photograph.
export function obsidian() {
  const {actor,b,bone,style}=figure('obsidian','sideshow',11,52.48,.697)
  const skin='#efad89', shadow='#db876b', blush='#e8806c', berry='#992043', rose='#c93a5c'
  const wine='#731c2d', red='#a9312d', copper='#ce5632', flame='#ea8048', dark='#54182a'
  const ink='#241c30', bodice='#22385c', seam='#4a6c98', blue='#106b97', deep='#17507e', tide='#19acc4'
  const mint='#68eee0', lime='#b8d87a', gold='#eaa54a', pearl='#fff4d6', coral='#e86844', glove='#4b2a4c'
  // One headliner on her own stage, on the same budget as Snazzica.
  actor.budget=25000
  const sides=[-1,1], rod=rods(b), here=()=>actor.joints.at(-1).parts
  const chain=(points,h,d,color,shape,opts,over)=>{
    for(let i=1;i<points.length;i++)rod(points[i-1],points[i],h,d,color,shape,opts,over)
  }
  // Stones stay crisp shells, so none of them melts into its setting.
  const jewel={skin:null,detail:'gloss',rough:.12,k:undefined,fuzz:0}

  // Shoulders, a long neck and collarbones.
  style({skin:'body',k:.03,fuzz:.15,rough:.65})
  rod([0,1.06,-.015],[0,1.3,.005],.142,.142,skin)
  b(0,1.085,0,.43,.2,.24,skin)
  for(const s of sides) {
    rod([s*.02,1.185,-.01],[s*.36,1.115,-.005],.12,.15,skin,'oval',undefined,.09)
    rod([s*.03,1.14,.103],[s*.22,1.15,.078],.02,.026,skin,'oval',{k:.02})
  }
  b(0,1.16,.12,.1,.05,.1,shadow,false,0,0,'oval',{paint:true,feather:.03})

  // A stage bodice on a soft, storybook figure: one smooth barrel from the
  // underarm to the hip, with boning, a busk and a shell-scalloped top.
  style({skin:'corset',k:.045,fuzz:.1,rough:.5,detail:'none'})
  b(0,1.0,-.004,.475,.25,.3,bodice,false,0,0,'soft')
  b(0,.88,-.004,.435,.3,.305,bodice)
  b(0,.765,-.005,.5,.24,.35,bodice)
  const waist=surface(here(),'corset')
  for(const s of sides) for(const a of [.62,1.3]) {
    const line=[1.05,.98,.91,.84,.78].map(y=>waist([0,y,0],[s*Math.sin(a),0,Math.cos(a)]).p)
    chain(line,.017,.017,seam,'tube',{k:.006},.004)
  }
  const hem=[]
  for(let i=0;i<=36;i++) {
    const a=i*Math.PI/18
    const {p,n}=waist([0,1.07+.02*Math.abs(Math.sin(4*a)),0],[Math.sin(a),0,Math.cos(a)])
    hem.push([p[0]+.004*n[0],p[1],p[2]+.004*n[2]])
  }
  chain(hem,.026,.026,gold,'oval',{k:.004,detail:'metal',rough:.3},.02)
  for(let i=0;i<4;i++) {
    const p=waist([0,1.015-.058*i,0],[0,0,1]).p
    b(...p,.032,.032,.022,gold,false,0,0,'oval',{...jewel,detail:'metal',rough:.25})
  }
  // Pearls at the throat, one of them a drop of sea glass.
  const throat=surface(here())
  for(let i=-5;i<=5;i++) {
    const a=i*.27, {p}=throat([0,1.178-.026*Math.cos(a),0],[Math.sin(a),.25,Math.cos(a)]), k=i?.036-.002*Math.abs(i):.05
    b(...p,k,i?k:.062,k,i?pearl:mint,false,0,0,'oval',jewel)
  }

  // Half widths of the tail: fitted over the hip and narrow at the knee.
  const profile=[[.77,.246,.182],[.7,.268,.203],[.62,.266,.205],[.53,.247,.193],[.44,.217,.173],[.36,.183,.15],[.29,.153,.13]]
  const girth=y=>{
    let i=0
    while(i<profile.length-2&&profile[i+1][0]>y)i++
    const [a,p,q]=profile[i], [c,u,v]=profile[i+1], t=Math.max(0,Math.min(1,(a-y)/(a-c)))
    return [p+(u-p)*t,q+(v-q)*t]
  }
  const water=[deep,blue,'#1487ab',tide,'#2fc3cc','#48dad2',mint]
  // A slung gold girdle with a pearl clasp.
  style({skin:'girdle',k:.004,rough:.28,detail:'metal'})
  const girdle=[]
  for(let i=0;i<=28;i++) {
    const a=i*Math.PI/14, y=.775-.045*Math.cos(a)-.018*Math.sin(a), [w,d]=girth(y)
    girdle.push([(w+.025)*Math.sin(a),y,(d+.026)*Math.cos(a)])
  }
  chain(girdle,.042,.042,gold,'oval',undefined,.03)
  for(let i=-3;i<=3;i++) {
    const a=i*.36
    rod([0,.67,.236],[.09*Math.sin(a),.685+.09*Math.cos(a),.243],.036,.036,i%2?gold:'#f6c878','oval',undefined,.012)
  }
  style(null)
  b(0,.69,.256,.074,.074,.056,mint,true,0,0,'oval',jewel)
  for(const s of sides) for(let i=1;i<4;i++) {
    const p=girdle[14+s*(14-i*2)]
    b(p[0]*1.01,p[1]-.03,p[2]*1.01,.042,.046,.042,i===2?tide:pearl,false,0,0,'oval',jewel)
  }
  // Each half of the tail is shingled with scales that stand a little proud
  // at the tip and pale towards a fan of long blades pouring onto the stage.
  for(const s of sides) {
    bone(s<0?'left':'right',s*.12,.298,0)
    style({skin:'tail',k:.02,rough:.4,detail:'none',fuzz:0})
    for(const [y,w,d] of profile) b(s*w*.4,y,0,w*1.16,.15,2*d-.03,deep)
    style({k:.003})
    for(let row=0;row<5;row++) {
      const y=.706-row*.093, [w,d]=girth(y), n=[10,10,9,8,7][row]
      for(let j=0;j<n;j++) {
        const a=(j+(row%2)*.5)*2*Math.PI/n, wide=2.5*Math.PI*(w+d)/2/n, sine=Math.sin(a)
        // The front and back seams belong to one side each.
        if(Math.abs(sine)<.01?s*Math.cos(a)<0:s*sine<0)continue
        const yaw=Math.atan2(sine/w,Math.cos(a)/d)
        b(w*sine,y,d*Math.cos(a),wide,.2,.05,water[Math.min(6,Math.round(row*1.2)+(j*5+row*3)%3%2)],false,0,yaw)
      }
    }
    style({skin:'fin',k:.006,rough:.32})
    // Solid underneath, so no triangles are spent where nobody can look.
    for(const [y,R] of [[.25,.115],[.17,.145],[.1,.18],[.075,.2]]) b(s*R*.3,y-.02,-.02,R*1.5,.12,R*2,blue,false,0,0,'oval',{k:.03})
    const blades=9
    for(let i=0;i<blades;i++) {
      const t=i/(blades-1), a=.14+t*2.86, reach=.3+.13*Math.sin(t*Math.PI)+.13*t+(i%2?.028:0)
      const at=(r,y,twist=0)=>[s*Math.sin(a+twist)*r,y,Math.cos(a+twist)*r]
      // The side blades curl up into a pair of flukes.
      const bend=.1*Math.sin(i*2.1), lift=.19*Math.sin(t*Math.PI)**3
      const line=spline([at(.115,.315),at(.135,.215),at(.19,.115,bend*.4),at(reach*.72,.052+.2*lift,bend),at(reach,.036+.03*(i%2)+lift,bend*1.5)],.055)
      line.forEach((p,k)=>{
        if(!k)return
        const u=k/(line.length-1), wide=.085+.125*Math.sin(Math.min(1,u*1.12)*Math.PI*.62)
        rod(line[k-1],p,.034,wide*(u>.95?.8:1),mint,'oval',undefined,.05)
      })
      // The ray stands up along the middle of the blade.
      if(i%2)chain(line.map(([x,y,z])=>[x,y+.013,z]).slice(1,-1),.024,.026,mint,'oval',{k:.008},.03)
    }
    // Deep water at the ankle, thinning to foam at the tips.
    b(0,.16,0,.68,.5,.68,'#2fc3cc',false,0,0,'oval',{paint:true,feather:.09})
    b(0,.2,0,.44,.44,.44,'#1487ab',false,0,0,'oval',{paint:true,feather:.09})
  }

  // Opera gloves with a rolled gold edge, a wrist jewel and a showgirl's
  // flick of the fingers.
  for(const s of sides) {
    bone(s<0?'armL':'armR',s*.39,1.15,0)
    style({skin:'body',k:.02,fuzz:.15,rough:.65})
    const arm=spline([[s*.4,1.07,-.01,.054],[s*.418,.965,-.013,.051]],.05)
    for(let i=1;i<arm.length;i++)rod(arm[i-1],arm[i],2*arm[i][3],2*arm[i][3],skin,'oval',undefined,.06)
    // A seafoam puff, gathered into a gold band, covers the shoulder.
    style({skin:'puff',k:.012,fuzz:.35,rough:.6})
    b(s*.392,1.112,-.006,.19,.19,.2,tide)
    for(let i=0;i<9;i++) {
      const a=i*2*Math.PI/9, u=Math.cos(a), v=Math.sin(a)
      rod([s*.386+u*.04,1.185,-.006+v*.044],[s*.398+u*.068,1.12,-.007+v*.074],.066,.066,tide,'oval',undefined,.05)
      rod([s*.398+u*.068,1.12,-.007+v*.074],[s*.408+u*.05,1.046,-.013+v*.055],.062,.062,tide,'oval',undefined,.04)
    }
    b(s*.408,1.02,-.012,.3,.1,.3,mint,false,0,0,'oval',{paint:true,feather:.05})
    style({skin:'glove',k:.012,fuzz:.3,rough:.55})
    const sleeve=spline([[s*.417,.975,-.013,.058],[s*.43,.9,-.008,.053],[s*.452,.81,.018,.051],[s*.47,.725,.05,.037],[s*.487,.675,.066,.038]],.025)
    for(let i=1;i<sleeve.length;i++)rod(sleeve[i-1],sleeve[i],2*sleeve[i][3],2*sleeve[i][3],glove,'oval',undefined,.045)
    const palm=[s*.508,.634,.082]
    rod(sleeve.at(-1),[s*.532,.61,.09],.078,.124,glove,'oval',undefined,.056)
    for(let f=0;f<3;f++) {
      // Three plump fingers fan out and turn up at the tips.
      const z=.134-f*.05, lift=[.075,.03,.052][f], long=[.108,.128,.104][f], fan=.022-f*.022
      const knuckle=[s*.54,.606,z], mid=[s*(.54+long*.55),.598+lift*.3,z+fan*.6], tip=[s*(.54+long),.606+lift,z+fan]
      rod(knuckle,mid,.056,.054,glove,'oval',{k:.006},.04)
      rod(mid,tip,.05,.049,glove,'oval',{k:.01},.042)
    }
    rod([s*.5,.65,.12],[s*.522,.64,.17],.052,.05,glove,'oval',{k:.012},.036)
    rod([s*.522,.64,.17],[s*.548,.662,.198],.047,.046,glove,'oval',{k:.01},.038)
    // Hem, wristband, criss-cross lacing and stones.
    style({skin:'gilt',k:.004,rough:.28,detail:'metal',fuzz:0})
    const ring=(c,r,tilt,fat)=>{
      const loop=[]
      for(let i=0;i<=14;i++) {
        const t=i*Math.PI/7
        loop.push([c[0]+r*Math.cos(t),c[1]+s*tilt*Math.cos(t)*r,c[2]+r*Math.sin(t)])
      }
      chain(loop,fat,fat,gold,'oval',undefined,fat*.7)
    }
    ring([s*.416,.982,-.013],.061,.2,.026)
    ring([s*.473,.72,.052],.041,.3,.026)
    const lace=surface(here(),'glove')
    style(null)
    for(let i=0;i<3;i++) {
      const y=.922-.064*i, x=s*(.43+.013*i), z=-.008+.017*i
      const p=lace([x,y,z],[s*.15,0,1]).p, q=lace([x,y-.031,z+.008],[s*.15,0,1]).p
      if(!i)b(...p,.044,.044,.03,mint,false,0,0,'oval',jewel)
      for(const k of sides) {
        const c=lace([x,y,z],[s*.15+k*.75,0,1]).p
        rod(c,q,.011,.011,'#c98aa8','tube',{...jewel,rough:.4})
      }
    }
    const gem=lace(palm,[s*.4,.9,.3]).p
    b(...gem,.04,.032,.036,tide,false,0,0,'oval',jewel)
  }

  // Heart-shaped stage face: real cheekbones, a small chin, a firm jaw.
  bone('head',0,1.21,0)
  style({skin:'body',k:.04,fuzz:.15,rough:.62})
  b(0,1.575,-.005,.6,.58,.55,skin)
  b(0,1.43,.045,.43,.3,.41,skin)
  b(0,1.322,.13,.16,.085,.13,skin)
  for(const s of sides) {
    b(s*.158,1.446,.135,.225,.165,.21,skin)
    b(s*.297,1.49,.0,.07,.13,.09,skin,false,0,0,'oval',{k:.015})
  }
  rod([0,1.53,.236],[0,1.465,.272],.05,.055,skin,'oval',{k:.03},.03)
  b(0,1.46,.28,.06,.05,.05,skin,false,0,0,'oval',{k:.014})
  for(const s of sides) b(s*.027,1.453,.267,.034,.03,.036,skin,false,0,0,'oval',{k:.01})
  const probe=surface(here())
  const face=(x,y)=>probe([x*.55,y,0],[x*.75,0,.28])
  for(const s of sides) {
    b(...face(s*.185,1.445).p,.15,.075,.12,blush,false,s*.35,0,'oval',{paint:true,feather:.035})
    b(...face(s*.017,1.436).p,.012,.008,.02,shadow,false,0,0,'oval',{paint:true})
  }
  b(...face(0,1.39).p,.06,.02,.05,shadow,false,0,0,'oval',{paint:true,feather:.014})

  const eye=s=>{
    const {p,n}=face(s*.138,1.522)
    return [p[0]-n[0]*.03,p[1],p[2]-n[2]*.03,s*.34,.178,.172]
  }
  for(const s of sides) {
    const [x,y,z,yaw,w,h]=eye(s), c=Math.cos(yaw), a=Math.sin(yaw)
    const lens=(u,v,t,W,H,D,color,lit=false)=>
      b(x+(u*c+t*a)*w,y+v*h,z+(t*c-u*a)*w,W*w,H*h,D*w,color,lit,0,yaw,'oval',{skin:undefined,k:undefined,fuzz:0,rough:.08,detail:'gloss'})
    lens(0,0,0,1.06,1.04,.62,'#2a1626')
    lens(0,-.03,.06,.98,.94,.56,'#fff6ea')
    lens(-s*.04,-.01,.115,.8,.88,.5,'#12505f')
    lens(-s*.04,-.1,.162,.67,.64,.4,tide)
    lens(-s*.04,-.215,.232,.5,.37,.23,mint)
    lens(-s*.04,.015,.217,.4,.5,.26,'#170f20')
    lens(-s*.04-.12,.14,.325,.19,.17,.06,'#fff8e6',true)
    lens(-s*.04+.12,-.13,.335,.09,.09,.05,'#f9faff',true)
    // Eyeshadow is a real lid: teal above, lime along the lashes.
    const hood='hood'+s
    b(x,y+.025*h,z,w*1.17,h*1.24,w*.88,tide,false,0,yaw,'oval',{skin:hood,k:.004,rough:.45})
    b(x,y+.355*h-.12,z+.02,.36,.24,.36,ink,false,s*.07,yaw,'box',{skin:hood,cut:true,k:.004})
    const lid=surface(here(),hood), edge=u=>lid([x,y+.385*h+u*s*.07*w*.5,z],[Math.sin(yaw+u*1.15),0,Math.cos(yaw+u*1.15)]).p
    const lash=[], bright=[]
    for(let i=-6;i<=6;i++) {
      lash.push(edge(i/6))
      bright.push(lid([x,y+.54*h,z],[Math.sin(yaw+i/6),.04,Math.cos(yaw+i/6)]).p)
    }
    chain(bright,.026,.03,lime,'tube',{skin:hood,paint:true,feather:.008},.004)
    chain(lash,.017,.02,ink,'oval',{skin:hood,k:.004,rough:.4},.014)
    // Three sweeping lashes at the outer corner, the last one a wing.
    for(let i=0;i<3;i++) {
      const root=edge(s*(.62+.17*i)), out=[.045,.062,.075][i]
      rod(root,[root[0]+s*out,root[1]+.05-.008*i,root[2]+.012-.02*i],.022,.018,ink,'lock',{skin:hood,k:.006,rough:.4})
    }
    // High drag brows, her own left one asking a question.
    const arch=s>0?.016:0, brow=[]
    for(let i=0;i<=8;i++) {
      const u=i/8
      brow.push(face(s*(.05+.21*u),1.674+arch*Math.sin(u*2.6)+.034*Math.sin(Math.min(1,u*.9+.08)*Math.PI*.98)-.016*u).p)
    }
    brow.forEach((p,i)=>i&&rod(brow[i-1],p,.036-.022*(i/8),.034,wine,'oval',{skin:'brow'+s,k:.008,rough:.6},.02))
  }

  // A showgirl's laugh: a berry bow over a full rose lip, with a glint of
  // teeth in between.
  const lipAt=(x,y,back=.004)=>{const {p,n}=face(x,y); return p.map((v,k)=>v-n[k]*back)}
  const lips=(points,fat,deep,color,opts,back)=>{
    // A tenth wider than drawn, with the corners up.
    const line=points.map(([x,y])=>lipAt(1.1*x,y+.009*(x/.1)**2,back)), last=line.length-1
    for(let i=1;i<=last;i++) {
      const k=.62+.38*Math.sin(Math.PI*(i-.5)/last)
      rod(line[i-1],line[i],fat*k,deep,color,'oval',opts,.02)
    }
  }
  style({skin:'mouth',k:.003,rough:.5,fuzz:0})
  lips([[-.07,1.383],[-.035,1.37],[0,1.366],[.035,1.371],[.074,1.386]],.05,.034,'#4a1026',undefined,.008)
  lips([[-.058,1.391],[-.03,1.385],[0,1.383],[.03,1.386],[.062,1.393]],.02,.034,'#fff3e2',{rough:.25},.003)
  style({skin:'lips',k:.008,rough:.36})
  lips([[-.099,1.402],[-.064,1.398],[-.024,1.402],[0,1.394],[.024,1.402],[.066,1.4],[.103,1.408]],.031,.036,berry)
  lips([[-.096,1.4],[-.062,1.365],[-.022,1.347],[.022,1.347],[.064,1.367],[.1,1.406]],.036,.04,rose)
  style({skin:'body',k:undefined,rough:.62,fuzz:.15,detail:'none'})
  b(...face(.13,1.372).p,.016,.016,.01,'#5a2630',false,0,0,'oval',{skin:null})

  // The painted wave breaks over her right temple and curls to the cheek.
  // It is laid on like icing, thin at both ends.
  const crest=spline([[-.03,1.748],[-.12,1.758],[-.2,1.732],[-.254,1.672],[-.282,1.59],[-.29,1.5],[-.277,1.42],[-.236,1.358],[-.184,1.342],[-.15,1.368]].map(([x,y])=>[x,y,0]),.026)
    .map(([x,y])=>{const {p,n}=face(x,y); return p.map((v,k)=>v-.005*n[k])})
  style({skin:'wave',k:.006,rough:.4,fuzz:0})
  crest.forEach((p,i)=>{
    const u=i/(crest.length-1), fat=.016+.022*Math.sin(Math.PI*Math.min(1,.1+u*.88))**.6
    if(i)rod(crest[i-1],p,fat,.03,u<.3?tide:blue,'oval',undefined,.016)
  })
  for(const [x,y,r] of [[.0,1.722,.026],[.036,1.738,.018],[-.192,1.385,.026],[-.222,1.302,.018]])
    b(...face(x,y).p,r,r,.014,mint,false,0,0,'oval',jewel)

  // One earring. The hermit crab in her crown has borrowed the other.
  style(null)
  const drop=(x,y,z,k)=>{
    b(x,y,z,.026*k,.026*k,.026*k,gold,false,0,0,'oval',{...jewel,detail:'metal'})
    b(x,y-.03*k,z,.036*k,.05*k,.036*k,tide,false,0,0,'oval',jewel)
    b(x,y-.068*k,z,.026*k,.026*k,.026*k,pearl,false,0,0,'oval',jewel)
  }
  drop(-.318,1.4,.05,1.25)

  // The sea crown. Fluted scallops with banded lips on a pearl band. It is a
  // joint of its own so the face keeps its triangles.
  bone('crown',0,1.21,0,{parent:'head'})
  function scallop(x,y,z,turn,size,base,lip,count) {
    style({skin:'shell'+x,k:.007,rough:.42,detail:'none',fuzz:0})
    const at=(a,r,out)=>[x+Math.sin(turn+a)*r,y+Math.cos(turn+a)*r,z+out], step=2.2/(count-1)
    b(...at(0,size*.52,0),size*1.24,size*.96,.075*size/.3+.02,base,false,-turn)
    for(let i=0;i<count;i++) {
      // Each flute fans out from the hinge and ends in its own round lobe.
      const t=2*i/(count-1)-1, a=t*1.1, long=size*(1-.13*t*t), dome=.12*size*(1-.6*t*t)
      rod(at(a,size*.1,dome*.7),at(a,long*.9,dome),step*size*.34,.045,base,'oval',undefined,.05)
      b(...at(a,long*.88,dome*.45),step*size*.86,step*size*.72,.05,base,false,-turn-a)
      rod(at(a,long*.5,dome*1.1),at(a,long*.9,dome*.8),step*size*.3,.05,base)
    }
    // The painted lip follows the lobes in one clean band.
    let last
    for(let i=0;i<=16;i++) {
      const t=i/8-1, p=at(t*1.24,size*(1.02-.13*t*t),.04*size)
      if(last)rod(last,p,size*.2,.3,lip,'tube',{paint:true},.012)
      last=p
    }
    rod(at(-Math.PI/2,size*.17,.012),at(Math.PI/2,size*.17,.012),.05,.06,lip,'oval',{k:.01},.02)
  }
  scallop(-.235,1.79,.1,-.62,.225,'#f5a063',pearl,6)
  scallop(.245,1.79,.1,.66,.215,berry,'#f4a050',6)
  scallop(.0,1.815,.165,.03,.33,coral,'#ffc49a',8)
  // Ivory turret shells, whorl on whorl, none of them quite straight.
  style({skin:'turret',k:.006,rough:.4,detail:'none'})
  for(const [x,y,z,lean,tall,fat] of [[-.085,1.95,.04,-.12,.4,.115],[.115,1.95,.04,.2,.35,.105],[-.235,1.86,.02,-.62,.33,.1],[.25,1.86,.02,.7,.3,.095]]) {
    const up=(t,out=0)=>[x+Math.sin(lean)*t*tall+Math.cos(lean)*out,y+Math.cos(lean)*t*tall-Math.sin(lean)*out,z]
    rod(up(-.05),up(1.04),fat*1.02,fat*1.02,pearl,'cone')
    for(let i=0;i<4;i++) {
      const t=.05+.2*i, w=fat*(1.16-t)
      rod(up(t+.02,-w*.36),up(t-.02,w*.36),tall*.17,w*1.04,i%2?'#e2b98c':pearl,'oval',undefined,w*.34)
    }
  }
  // Pearl band.
  style({skin:'band',k:.005,rough:.28,detail:'metal'})
  const band=[]
  for(let i=-10;i<=10;i++) {
    const a=i*.17
    band.push([.325*Math.sin(a),1.815-.03*a*a,.265*Math.cos(a)-.005])
  }
  chain(band,.05,.045,gold,'oval',undefined,.02)
  style(null)
  for(let i=1;i<20;i+=2) if(i!==9&&i!==11) {
    const [x,y,z]=band[i], k=i%4===1?.058:.046
    b(x*1.05,y,z*1.05+.008,k,k,k,i%4===1?pearl:tide,false,0,0,'oval',jewel)
  }
  style({skin:'brooch',k:.004,rough:.28,detail:'metal'})
  for(let i=0;i<10;i++) {
    const a=i*Math.PI/5
    b(.052*Math.sin(a),1.835+.058*Math.cos(a),.272,.036,.036,.034,gold)
  }
  b(0,1.835,.262,.11,.12,.04,gold)
  style(null)
  b(0,1.835,.283,.084,.094,.056,mint,true,0,0,'oval',jewel)

  // The hermit crab, a stowaway with good taste.
  style({skin:'crab',k:.006,rough:.42})
  for(let i=0;i<4;i++) b(.275+.021*i,1.868+.03*i,.19-.014*i,.112-.025*i,.088-.017*i,.108-.024*i,i%2?'#a4e6d6':'#3fb5a8',false,-.6)
  b(.235,1.85,.238,.078,.056,.06,coral)
  for(const s of sides) {
    rod([.235+s*.016,1.87,.25],[.235+s*.027,1.905,.262],.016,.016,coral,'oval',undefined,.012)
    rod([.235+s*.03,1.845,.26],[.235+s*.062,1.835,.268],.02,.02,coral,'oval',undefined,.012)
    b(.235+s*.068,1.852,.272,.042,.048,.034,'#f5794f',false,-s*.4)
  }
  style(null)
  for(const s of sides) {
    b(.235+s*.028,1.914,.264,.032,.034,.03,'#fff6ea',false,0,0,'oval',jewel)
    b(.235+s*.026,1.913,.275,.017,.02,.014,'#170f20',false,0,0,'oval',jewel)
  }
  drop(.312,1.832,.24,.8)

  // Hair hangs in ropes of three strands from an off-centre part, over a
  // dark underlayer. Every wave turns to a point at the hip.
  bone('hair',0,1.21,0,{parent:'head'})
  style({skin:'hair',k:.014,rough:.45,fuzz:.25,detail:'fur'})
  b(0,1.625,-.065,.665,.56,.57,wine)
  b(0,1.4,-.235,.6,.6,.22,dark)
  b(0,1.12,-.24,.5,.62,.15,dark)
  function rope(points,colors,twist=1.4) {
    const line=spline(points,.042), n=line.length-1
    for(let i=1;i<=n;i++) for(let j=0;j<3;j++) {
      const strand=k=>{
        const [x,y,z,r]=line[k], t=k/n, a=j*2.094+twist*t*2.2, off=.5*r*(1-.75*t*t)
        return [x+off*Math.cos(a),y,z+off*Math.sin(a)]
      }
      const p=strand(i-1), q=strand(i), r=line[i][3]*(j===1?1.05:.95)
      rod(p,q,1.22*r,1.22*r,colors[j],'oval',{k:.007,flow:q.map((v,k)=>v-p[k])},.05)
    }
  }
  const warm=[red,copper,wine], cool=[wine,red,dark], hot=[copper,flame,red]
  rope([[.05,1.83,.2,.05],[.2,1.785,.225,.07],[.315,1.65,.165,.078],[.355,1.48,.1,.078],[.325,1.31,.12,.075],[.262,1.16,.185,.07],[.3,1.0,.215,.062],[.268,.87,.2,.04],[.282,.79,.195,.012]],hot)
  rope([[.03,1.835,.17,.05],[-.17,1.83,.13,.062],[-.34,1.7,.03,.07],[-.395,1.52,-.02,.074],[-.375,1.34,.03,.072],[-.3,1.18,.14,.067],[-.335,1.03,.195,.06],[-.285,.9,.2,.042],[-.305,.82,.19,.012]],warm,-1.4)
  for(const s of sides) {
    rope([[s*.12,1.86,.03,.05],[s*.31,1.72,-.03,.08],[s*.385,1.52,-.08,.085],[s*.355,1.32,-.13,.08],[s*.4,1.13,-.17,.075],[s*.33,.95,-.2,.065],[s*.365,.8,-.18,.042],[s*.33,.7,-.18,.012]],s>0?warm:hot,s*1.5)
    rope([[s*.08,1.86,-.1,.05],[s*.23,1.74,-.26,.085],[s*.255,1.53,-.35,.088],[s*.2,1.31,-.34,.083],[s*.265,1.1,-.3,.078],[s*.2,.9,-.3,.066],[s*.25,.74,-.27,.042],[s*.2,.63,-.27,.012]],s>0?cool:warm,-s*1.5)
  }
  rope([[.02,1.86,-.12,.05],[.03,1.72,-.33,.085],[-.03,1.5,-.4,.088],[.045,1.26,-.37,.083],[-.03,1.03,-.34,.075],[.04,.82,-.32,.06],[-.01,.66,-.3,.036],[.03,.56,-.29,.012]],hot,1.5)

  bone('lids',0,1.21,0,{parent:'head'})
  for(const s of sides) {
    const [x,y,z,yaw,w,h]=eye(s), name='lid'+s
    style({skin:name,k:.004,rough:.45,detail:'none',fuzz:0})
    b(x,y,z,w*1.19,h*1.18,w*.88,tide,false,0,yaw)
    const lid=surface(here(),name), lash=[]
    for(let i=-6;i<=6;i++) lash.push(lid([x,y-.026+.03*(i/6)**2,z],[Math.sin(yaw+i*.18),0,Math.cos(yaw+i*.18)]).p)
    chain(lash,.016,.016,ink,'oval',undefined,.012)
  }
  return actor
}
