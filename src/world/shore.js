// The Polar Bear Swim on the beach at Coney Island, and Nico's trees uptown.
import {alphabet, strokes} from '../marquee.js'
import {iron, gold, cream, snow, cherry, pine, walnut, hull, glow, sides} from './kit.js'

export const swim={x:32.3,z:66.4}
export const stand={x:23.3,z:-53,w:6.2,d:9}

export function polarBears({world,b,sign,prop}) {
  world.shore??=[]
  const {x,z}=swim
  // Three real bears, one paddling pool, one volunteer.
  prop('cold-pool',x,0,z,.2)
  b(x,.16,z,1.86,.32,1.86,'#ff6f9f',hull)
  world.shore.push(
    {kind:'duck',mesh:'prop/pool-duck',pos:[x,.17,z],yaw:.6,scale:1.55},
    {kind:'toe',mesh:'prop/bear-toe',pos:[x+.05,0,z-1.62],yaw:.18},
    {kind:'host',mesh:'prop/bear-host',pos:[x-2.05,0,z-.55],yaw:.55},
    {kind:'towel',mesh:'prop/bear-towel',pos:[x+2.5,0,z-1.25],yaw:.75})
  for(const [u,v] of [[.05,-1.72],[-2.05,-.55],[2.5,-1.25]])b(x+u,.75,z+v,.72,1.5,.66,cream,hull)
  // A fire that is doing much better business.
  const u=x+3.75, v=z-.1
  b(u,.2,v,.9,.4,.9,iron,hull)
  for(let i=0;i<9;i++) {
    const a=i*2*Math.PI/9
    b(u+.56*Math.cos(a),.09,v+.56*Math.sin(a),.3,.22,.25,i%2?'#8f8aa6':'#746f8f',{shape:'soft',ry:-a+.3*Math.sin(i*5)})
  }
  for(const [a,r] of [[.3,.3],[1.4,.24],[2.4,.33]])b(u,.2,v,.98,.17,.17,['#7a3f33','#8b4a38','#6b352d'][Math.round(a)%3],{shape:'tube',ry:a,rz:r})
  b(u,.12,v,.72,.12,.72,'#ff5a2a',{...glow,shape:'oval'})
  world.groups.push({id:'bonfire',x:u,y:.2,z:v,axis:'y',speed:2.4})
  // Two rings of flames and a heart. They turn, and no two are the same, so it flickers.
  for(let i=0;i<8;i++) {
    const inner=i>4, a=i*2.4, r=i===7?0:inner?.12:.25, tall=i===7?1.1:inner?.86-.09*(i%2):.5+.13*(i%3), wide=i===7?.36:inner?.27:.3
    b(u+r*Math.cos(a),.18+tall/2,v+r*Math.sin(a),tall,wide,wide,i===7?'#ffd23a':inner?'#ff9a26':['#ff5a1c','#ff7422','#f2401a'][i%3],
      {group:'bonfire',glow:true,shape:'lock',rz:Math.PI/2+(inner?.1:.24),ry:-a})
  }
  // The banner. Bunting courtesy of nobody in particular.
  const back=z-2.95
  for(const s of sides) {
    b(x+s*2.12,1.45,back,.13,2.9,.13,cream)
    b(x+s*2.12,2.96,back,.24,.24,.24,'#ffd56b',{...glow,shape:'oval',finish:'bulb'})
    b(x+s*2.12,.08,back,.46,.16,.46,'#edc392',{shape:'soft'})
    for(let k=0;k<4;k++)b(x+s*2.12,.35+k*.62,back,.14,.2,.14,cherry)
  }
  b(x,2.42,back,4.1,.76,.07,'#1c5f86')
  b(x,2.82,back,4.18,.09,.16,snow)
  sign(x,2.42,back+.05,3.94,.62,'POLAR BEAR SWIM','#fff6dc','#1c5f86')
  for(let i=0;i<9;i++)b(x-1.8+i*.45,1.93,back+.02,.2,.2,.03,['#ff6f6b','#ffd56b','#6fdcc6'][i%3],{rz:Math.PI/4})
}

export function treeStand({b,sign,prop,garland}) {
  // Nine trees and no more. The three at the back are the ones to walk round.
  const rows=[[-56.1,.7,['tree','tree-moss','tree-blue']],[-54.25,.58,['tree-moss','tree-blue','tree']],[-52.5,.46,['tree-blue','tree','tree-moss']]]
  for(const [j,[z,scale,kinds]] of rows.entries())for(const [i,kind] of kinds.entries()) {
    const x=21.35+i*1.75+(j%2?.12:-.05), size=scale+.035*Math.sin(i*4+j*3)
    if(!j)b(x,.35,z,.34,.7,.34,walnut,hull)
    prop(kind,x,0,z,i*2.1+j,size)
    // Two crossed boards each. Nobody at this stand owns a third.
    b(x,.05,z,.95*size+.25,.09,.12,'#c48866',{ry:.4+i})
    b(x,.05,z,.95*size+.25,.09,.12,'#b57a61',{ry:.4+i+Math.PI/2})
  }
  for(const s of sides)for(const z of [-57.1,-50.9]) {
    b(23.15+s*2.95,1.72,z,.12,3.44,.12,walnut)
    b(23.15+s*2.95,3.5,z,.2,.12,.2,snow)
  }
  garland(20.2,3.36,-57.1,26.1,3.36,-57.1,.4,14)
  garland(20.2,3.36,-50.9,20.2,3.36,-57.1,.5,15)
  garland(26.1,3.36,-57.1,26.1,3.36,-50.9,.5,15)
  b(23.15,2.86,-57.12,4.6,.86,.09,pine)
  b(23.15,3.33,-57.12,4.7,.1,.22,snow)
  sign(23.15,2.86,-57.06,4.4,.68,'NICO’S TREES','#ffe9b0',pine)
  // How the rows are priced.
  for(const [i,[z,text]] of [[-51.75,'FIR'],[-53.5,'FURTHER'],[-55.3,'FURTHEST']].entries()) {
    const w=.42+.11*text.length, x=26.5-w/2
    b(x,.36,z,.07,.72,.07,walnut)
    b(x,.76,z,w,.34,.05,'#3a3048')
    sign(x,.76,z+.032,w-.06,.28,text,i?'#ffffff':'#ffe29c','#3a3048')
  }
  // The pride of the house.
  const [px,pz]=[23.2,-50.15], turn=Math.PI/4, c=Math.cos(turn), unit=.034
  prop('smallest-tree',px,0,pz,turn)
  // Its tag faces the street. Marquees have no dollar sign, so this one is cut by hand.
  for(const [i,glyph] of ['040f140e051e04',alphabet['9'],alphabet['0'],alphabet['0']].entries())for(const [col,row,n] of strokes(glyph)) {
    const u=.1+((i-2)*6+.5+col+n/2)*unit, v=.46
    b(px+(u+v)*c,.36+(3-row)*unit*1.45,pz+(v-u)*c,unit*n,unit*1.45,.012,'#c4283e',{ry:turn})
  }
  b(23.2,.3,-50.15,.62,.6,.62,gold,hull)
}
