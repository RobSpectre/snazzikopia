// Stops from the previous Christmas. We tuck the details into the architecture
// so each meeting still has a recognizable setting if all labels are hidden.
import { solid, glow, iron, lemon, cream, walnut, gold, snow, pine, sides } from './kit.js'

export function keepsakes({b,sign,light,stripe,wreath,beam,tree}) {
  // Beetle House. A pair of handmade bat lanterns, a crooked attic and
  // licorice stripes frame the door.
  for(const i of sides) {
    for(let j=0;j<15;j++) b(8+i*3.42,.22+j*.41,-7.68,.43,.41,.53,j%2?cream:iron)
    const x=8+i*2.21
    b(x,5.42,-7.94,.26,.6,.16,'#2e1b3c')
    for(const j of sides) {
      b(x+j*.29,5.47,-7.93,.5,.29,.13,'#2e1b3c',{rz:j*.52})
      b(x+j*.57,5.59,-7.93,.23,.15,.17,'#2e1b3c')
      b(x+j*.07,5.55,-7.83,.07,.06,.04,'#8cff9c',glow)
    }
    b(8+i*.7,5.49,-7.93,.93,1.27,.26,iron,{rz:i*.08})
    b(8+i*.7,5.49,-7.78,.67,.97,.16,'#daa3ff',{rz:i*.08,glow:true})
  }

  // October meets December outside Beetle House.
  tree(11.67,-6.72,2.13)
  b(11,.34,-6.27,.75,.68,.72,'#ff7a24',solid)
  b(11,.73,-6.27,.17,.16,.14,pine)
  for(const i of sides) {
    b(11+i*.165,.423,-5.9,.115,.143,.06,iron,{rz:i*.29})
    b(11+i*.15,.277,-5.9,.085,.13,.055,iron)
  }
  b(11,.226,-5.91,.34,.069,.055,iron)
  // A crooked witch hat and a strand of orange lights for October 86th.
  b(11,.83,-6.27,.85,.085,.79,iron,{rz:.13})
  b(11,.97,-6.27,.48,.28,.48,iron,{rz:.13})
  b(11,.974,-6.27,.51,.1,.51,'#ad64ce',{rz:.13})
  b(10.92,1.21,-6.27,.31,.28,.32,iron,{rz:.36})
  b(10.8,1.39,-6.27,.2,.21,.2,iron,{rz:.68})
  for(let j=0;j<9;j++) {
    const a=j*2.4, r=.53-j*.04
    b(11.67+r*Math.cos(a),.72+j*.14,-6.72+r*Math.sin(a),.12,.12,.12,'#ff8038',glow)
  }
  // Beauty & Essex. The old pawn sign and a trio of golden globes.
  b(14.85,5,4.06,3.46,.83,.15,iron)
  sign(14.85,5,4.16,3.36,.75,'PAWN SHOP',lemon,iron)
  for(const i of [-1,0,1]) {
    const x=18.18+i*.44
    b(x,4.78+Math.abs(i)*.21,4.54,.42,.42,.42,'#ffd666',{rz:Math.PI/4,glow:true})
    b(x,5.33+Math.abs(i)*.12,4.54,.06,.84-Math.abs(i)*.22,.06,gold)
  }
  b(18.18,5.73,4.54,1.33,.1,.11,gold)
  b(18.18,5.73,4.26,.11,.1,.61,gold)
  // Ricky's fortieth, tucked into the pawn shop display.
  const cake=(x,y,w,h,c)=>b(12.59+x,y,4.46,w,h,.27,c)
  cake(0,.94,1.56,.08,iron)
  cake(0,1.11,1.28,.27,'#bf3157')
  cake(0,1.27,1.32,.09,cream)
  cake(0,1.4,.79,.18,'#bf3157')
  cake(0,1.51,.84,.075,cream)
  sign(12.59,1.77,4.51,.79,.44,'40',lemon,iron)
  for(const i of sides) {
    cake(i*.53,1.47,.07,.33,'#427c86')
    b(12.59+i*.53,1.73,4.46,.11,.2,.11,lemon,{shape:'oval',glow:true})
  }

  // North Moore Street. Three arched windows and a red divided carriage door.
  const fh=(u,y,v,...args)=>b(-15+u,y,4+v,...args)
  fh(0,4.05,-2.41,7.6,8.1,4.82,'#9e443f',solid)
  fh(0,2.08,-.04,7.73,4.16,.31,'#b59578')
  fh(0,1.9,.13,5.26,3.8,.27,iron)
  for(const i of sides) {
    fh(i*1.26,1.76,.24,2.45,3.52,.27,'#cc3043')
    for(const j of [-2,-1,0,1,2]) fh(i*1.26+j*.47,.78,.39,.041,1.56,.04,'#921b32')
    for(const j of sides) for(let k=0;k<2;k++) {
      fh(i*1.26+j*.48,2.11+k*.64,.396,.92,.56,.052,iron)
      fh(i*1.26+j*.48,2.11+k*.64,.417,.75,.42,.034,'#ffad54',glow)
    }
    fh(i*3.22,2.61,.33,.43,.82,.33,lemon,glow)
    fh(i*3.22,3.08,.33,.58,.12,.48,iron)
    fh(i*3.58,6.11,.03,.19,3.54,.31,'#d78964')
  }
  fh(0,4.11,.19,7.99,.24,.68,cream)
  fh(0,4.33,.41,6.29,1.09,.37,iron)
  sign(-15,4.33,4.61,6.21,.96,'HOOK & LADDER 8',lemon,'#9d2133')
  for(let i=-1;i<=1;i++) {
    const u=i*2.1
    fh(u,6.03,.11,1.53,2.21,.28,cream)
    fh(u,7.22,.11,1.12,.28,.29,cream)
    fh(u,6.03,.24,1.24,2.03,.17,iron)
    fh(u,6.09,.35,1.04,1.77,.12,'#ffb359',glow)
    fh(u,6.09,.44,.1,1.85,.12,iron)
    fh(u,6.27,.44,1.19,.09,.12,iron)
    fh(u,5.04,.31,1.72,.16,.57,snow)
  }
  fh(0,7.94,-2.41,8,.34,5.34,cream)
  fh(0,8.18,-2.41,8.14,.18,5.48,snow)
  // The long side facing the square is visible on the walk home.
  for(const i of sides) {
    const v=-2.41+i*1.16
    fh(3.82,5.98,v,.16,2.18,1.43,cream)
    fh(3.92,5.98,v,.09,1.93,1.18,'#ffb359',glow)
    fh(3.98,5.98,v,.08,1.94,.1,iron)
    fh(3.98,6.23,v,.08,.1,1.19,iron)
    fh(3.97,4.93,v,.36,.14,1.55,snow)
    fh(3.99,4.63,-2.41+i*.4,.11,6.43,.11,iron)
  }
  for(let j=0;j<15;j++) fh(3.99,1.55+j*.43,-2.41,.1,.085,.81,iron)
  wreath(-15,2.14,4.57,.98)
  light(-15,2.47,6,'#ff775e',5.8)

  // The Shed. The steel exoskeleton and tracked bogies outline a low canopy.
  const shed=(u,y,v,...args)=>b(-26+u,y,-24+v,...args)
  shed(0,2.88,-2,11.1,5.76,4,'#839fc4',solid)
  shed(0,.73,.03,10.73,1.46,.18,iron)
  for(const i of sides) {
    for(let k=0;k<3;k++) {
      const x=i*(4.87-k*.94)
      shed(x,.66,.15,.9,.9,.21,'#5d7283',{rz:.785})
      shed(x,.66,.25,.53,.53,.13,iron,{rz:.785})
      shed(x,.66,.34,.21,.21,.09,lemon,glow)
    }
    shed(0,.15,i*2-.96,13.47,.17,.16,iron)
  }
  for(let i=-2;i<=2;i++) {
    const x=-26+i*2.22
    for(const j of [-1,1]) {
      beam(x+j*1.11,1.43,-23.89,x-j*1.11,3.57,-23.89,.14,cream)
      beam(x+j*1.11,3.57,-23.89,x-j*1.11,5.71,-23.89,.14,cream)
      beam(x+j*1.11,5.77,-24,x-j*1.11,5.77,-27.95,.14,cream)
    }
    shed(i*2.22,3.57,.035,1.28,1.28,.08,i%2?'#9fe5ff':'#b1b8ff',{glow:true,rz:.785})
  }
  shed(0,2.33,.23,5.85,1.44,.28,iron)
  sign(-26,2.33,-23.61,5.69,1.34,'THE SHED',cream,iron)
  shed(0,.88,.28,4.61,.83,.21,'#a34771')
  sign(-26,.88,-23.6,4.52,.74,'LUNA LUNA',lemon,'#8e265a')
  // The certificate and their two ticket stubs in a little lit display case.
  shed(0,4.38,.22,2.23,2.22,.22,iron)
  shed(0,4.38,.35,2.04,2.03,.09,gold)
  shed(0,4.38,.41,1.86,1.85,.06,cream)
  for(let i=0;i<4;i++) shed(0,4.97-i*.18,.457,i?1.18:.8,.06,.04,i?iron:'#a34771')
  shed(.57,4.07,.49,.29,.29,.09,'#b42a51',{rz:.785})
  for(const i of sides) {
    shed(i*.46,3.77,.5,.75,.33,.08,i<0?'#eb548a':'#258583')
    for(let j=-1;j<=1;j++) shed(i*.46+.17,3.77+j*.095,.55,.035,.05,.04,cream)
  }
  light(-26,3,-22.82,'#81b0ff',6)

  // Brookfield Place. Slender trunks and a lattice of sweeping glass ribs.
  stripe(-28,16.45,11,7.86,'#c6b6b4',.014)
  for(const side of sides) {
    const x=-28+3.74*side
    b(x,1.65,14.73,.38,3.3,.38,walnut,solid)
    b(x,.31,14.73,1.28,.62,1.28,'#a36952',solid)
    for(let i=0;i<7;i++) {
      const a=i*Math.PI*2/7
      beam(x,3.1,14.73,x+1.21*Math.cos(a),3.89,14.73+1.21*Math.sin(a),.36,i%2?'#439360':pine)
      beam(x+1.21*Math.cos(a),3.86,14.73+1.21*Math.sin(a),x+1.72*Math.cos(a),3.24,14.73+1.72*Math.sin(a),.31,i%2?'#5aae7e':'#77b986')
    }
    b(-28+side*5.29,1.75,13.39,.15,3.5,.15,iron)
    beam(-28+side*5.29,3.5,13.39,-28+side*3.68,5.05,13.39,.17,iron)
    beam(-28+side*3.68,5.05,13.39,-28,5.74,13.39,.17,iron)
  }
  b(-28,4.38,13.39,6.71,1.05,.16,iron)
  sign(-28,4.38,13.49,6.57,.91,'BROOKFIELD PLACE',cream,iron)
  for(let i=-2;i<=2;i++) for(let j=0;j<4;j++) stripe(-28+i*.61,18.49+j*.61,.615,.615,(i+j)%2?'#da4963':cream,.018)
  b(-28.56,.32,19.67,.77,.64,.53,'#b78050',solid)
  b(-28.56,.68,19.67,.85,.09,.6,cream)
  // A wicker hamper and two places scooted together on the ferry-side blanket.
  for(let j=0;j<4;j++) b(-28.56,.12+j*.14,19.67,.79,.05,.55,walnut)
  for(const i of sides) b(-28.56+i*.28,.87,19.67,.065,.34,.07,walnut)
  b(-28.56,1.04,19.67,.62,.07,.07,walnut)
  for(const i of sides) {
    const x=-27.38+i*.38
    b(x,.047,19.62,.045,.59,.59,cream,{shape:'tube',rz:Math.PI/2})
    b(x,.11,19.62,.37,.096,.33,'#db994b',{ry:i*.28})
    b(x,.17,19.62,.4,.045,.36,pine,{ry:i*.28})
    b(x,.236,19.62,.37,.09,.33,lemon,{ry:i*.28})
    b(x,.19,19.05,.27,.34,.27,i<0?'#267f85':'#b3294a',{shape:'soft'})
    b(x,.364,19.05,.25,.03,.25,cream)
    b(x,.38,19.05,.19,.02,.19,walnut)
  }
  light(-28,3,16,'#ffe4ac',6)
}
