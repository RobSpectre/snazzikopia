// The little orange ferry, and two regulars on a floe off Tribeca. Nothing
// here is solid and nothing is an attraction. The group follows its path in
// SnazMotion.cpp, whose rules are in SnazVoyage.h.
import {marquee} from '../marquee.js'
import {iron, gold, snow, glow, sides} from './kit.js'

export const waterline=-1.03
// East and south in metres: two straights and two half circles, clockwise on
// the map, about a metre between points. A lap takes 52 seconds.
const west=-13.5, east=5.5, middle=28.6, radius=3
export const ferry={speed:1.1,half:[3,1.4],path:[
  ...Array.from({length:19},(_,i)=>[west+i*(east-west)/19,middle-radius]),
  ...Array.from({length:10},(_,i)=>{const a=i*Math.PI/10; return [east+radius*Math.sin(a),middle-radius*Math.cos(a)]}),
  ...Array.from({length:19},(_,i)=>[east-i*(east-west)/19,middle+radius]),
  ...Array.from({length:10},(_,i)=>{const a=i*Math.PI/10; return [west-radius*Math.sin(a),middle+radius*Math.cos(a)]})
]}
export const floe={x:2.4,z:22.6}

export function harbour(kit) {
  const {world,b}=kit
  world.shore??=[]
  const [x,z]=ferry.path[0]
  world.groups.push({id:'ferry',x,y:waterline,z,axis:'path',speed:ferry.speed,path:ferry.path})
  // Bow to the east. u runs forward, h up from the water and v to starboard.
  const part=(u,h,v,w,t,d,color,props)=>b(x+u,waterline+h,z+v,w,t,d,color,{group:'ferry',...props})
  const cabin='#fff1da', orange='#f57f33', pane='#ffe29c', soft={shape:'soft'}
  // Main deck.
  part(-.25,1.62,0,3.9,1.02,1.86,cabin)
  part(-.25,1.17,0,3.96,.16,1.92,orange)
  part(-.25,2.02,0,3.96,.12,1.92,orange)
  part(-.2,2.17,0,4.35,.16,2.2,'#d9612a')
  // Upstairs, where the good seats are.
  part(-.1,2.66,0,2.7,.86,1.52,cabin)
  part(-.1,3.02,0,2.76,.1,1.58,orange)
  part(-.05,3.15,0,3.05,.14,1.82,'#d9612a')
  part(-.05,3.27,0,2.9,.14,1.66,snow)
  for(const s of sides) {
    for(let i=0;i<5;i++)part(-1.85+i*.8,1.63,s*.95,.56,.52,.06,pane,{glow:true,finish:'window'})
    for(let i=0;i<4;i++)part(-1.12+i*.68,2.68,s*.78,.46,.44,.06,pane,{glow:true,finish:'window'})
    // A rail round the promenade, with a lamp at every post.
    for(let i=0;i<8;i++) {
      const u=-2.25+i*.6
      part(u,2.44,s*1.03,.05,.42,.05,'#fff8ec')
      if(i%2)part(u,2.7,s*1.03,.12,.12,.12,i%4===1?'#ffd56b':'#ff7a5c',{...glow,shape:'oval',finish:'bulb'})
    }
    part(-.15,2.6,s*1.03,4.3,.05,.06,'#fff8ec')
    part(-1.95,2.3,s*.99,.42,.14,.2,snow,soft)
    part(1.72,2.3,s*.97,.5,.13,.24,snow,soft)
    // Life rings.
    for(const u of [-2.02,1.52]) {
      part(u,2.68,s*.86,.3,.3,.05,'#ff5b45',{shape:'oval'})
      part(u,2.68,s*.875,.15,.15,.05,cabin,{shape:'oval'})
    }
    // Foam along the bow, and a wake that closes behind her.
    for(const [u,v,w,d] of [[2.62,.72,.5,.26],[2.1,1.06,.62,.28],[1.45,1.27,.56,.2],[.75,1.33,.42,.14],
      [-2.75,1.12,.6,.3],[-3.4,.92,.66,.32],[-4.05,.7,.5,.26],[-4.6,.46,.36,.2]])
      part(u,.02,s*v,w,.09,d,u>0?'#e4f5ff':'#cfeaf8',{shape:'oval',ry:s*(u>0?.45:-.3)})
  }
  for(const [u,w,d] of [[-3.05,.6,1.1],[-3.75,.5,.62],[-4.4,.34,.34]])part(u,.03,0,w,.1,d,'#eaf8ff',{shape:'oval'})
  // The bridge looks ahead and the last window looks back.
  for(const v of [-.5,0,.5]) {
    part(1.28,2.7,v,.06,.46,.42,pane,{glow:true,finish:'window'})
    part(1.72,1.63,v*1.15,.06,.52,.46,pane,{glow:true,finish:'window'})
  }
  part(-2.22,1.55,0,.06,.86,.56,iron)
  part(-2.25,1.72,0,.06,.36,.36,pane,{glow:true,finish:'window'})
  // Funnel, black with an orange band and a cap of snow.
  part(-.72,3.72,0,.92,.62,.62,'#2b2740',{shape:'tube',rz:Math.PI/2+.09})
  part(-.74,3.86,0,.24,.66,.66,orange,{shape:'tube',rz:Math.PI/2+.09})
  part(-.8,4.2,0,.52,.16,.52,snow,soft)
  part(.8,3.95,0,.05,1.3,.05,iron)
  part(.8,4.62,0,.15,.15,.15,'#ff5a4d',{...glow,shape:'oval',finish:'bulb'})
  part(.8,4.3,0,.05,.05,.7,iron)
  // Her name, in boxes, because painted signs stay on land.
  for(const s of sides)for(const p of marquee({x:.18,y:3.6,z:s*.62,w:1.55,h:.36,text:'MARMALADE',color:'#ffe9b0',bg:'#7b3324',ry:s>0?0:Math.PI}))
    b(x+p.x,waterline+p.y,z+p.z,p.w,p.h,p.d,p.color,{group:'ferry',ry:p.ry,...(p.glow?{glow:true}:{})})
  for(const s of sides)for(const u of [-.5,.86])part(u,3.45,s*.6,.06,.3,.05,gold)
  // The hull is sculpted and hangs on the group, facing the bow.
  const aboard=(mesh,u,h,v,yaw,scale=1)=>world.shore.push({kind:'rider',group:'ferry',mesh:'prop/'+mesh,pos:[x+u,waterline+h,z+v],yaw,scale})
  aboard('ferry-hull',0,0,0,Math.PI/2)
  // Two passengers with the best view in the harbour. One came prepared.
  aboard('fan-poncho',1.62,2.25,-.42,Math.PI/2-.2,1.1)
  aboard('fan-caroler',1.6,2.25,.42,Math.PI/2-.75,1.05)

  // Two seals, a floe and a pail of herring. They show the rail their best
  // side, which is also the one the camera sees.
  world.shore.push({kind:'floe',mesh:'prop/seal-floe',pos:[floe.x,waterline+.02,floe.z],yaw:0},
    {kind:'seal',mesh:'prop/seal-rest',pos:[floe.x-.48,waterline+.2,floe.z+.12],yaw:1.95,scale:1.08},
    {kind:'seal',mesh:'prop/seal-rest',pos:[floe.x+.42,waterline+.2,floe.z-.02],yaw:1.35,scale:.84})
}
