import { cyclone } from './cyclone.js'
import { polarBears } from './shore.js'
import { iron, pine, gold, cream, cherry, snow, glow, lemon, sides, solid, lights } from './kit.js'

export function coneyIsland(kit) {
  const {b,sign,stripe,bench,lamp,kiosk,garland,light,pick,tree,snowman,flock,prop} = kit
  // Surf Avenue parallels the broad planked boardwalk and winter beach.
  stripe(39,45,78,20,'#c9bcae')
  stripe(39,40,78,4.35,'#606f8a',.006)
  for(let x=1;x<78;x+=3) stripe(x,40,1.61,.11,lemon,.009)
  stripe(39,58.5,78,7,'#896158')
  for(let i=0;i<156;i++) {
    const x=.25+i*.5
    for(const j of sides) stripe(x,58.5+j*1.75,.476,3.47,pick(['#c68863','#d2916c','#d19774','#d5986d']),.009)
    if(i%4===0) {
      stripe(x,55.25,.073,.074,iron,.012)
      stripe(x,61.75,.073,.074,iron,.012)
    }
  }
  for(let i=0;i<11;i++) {
    const x=2+i*7.35
    if(i!==4&&i!==5) bench(x+1.64,61.39,-1)
    lamp(x,61.36,3.36)
    if(i>0&&i!==5) garland(x-7.35,3.31,61.36,x,3.31,61.36,.61,14)
    if(i%2===0) light(x,2.54,60.76,i%4===0?'#ffa065':'#7bc3ff',5.3)
  }
  wonderWheel(kit)
  parachute(kit)
  cyclone(kit)
  oceanEnd(kit)
  kiosk(16.5,52.6,'HOT DOGS','#25805f')
  kiosk(21,52.6,'LEMONADE','#cc3447')
  kiosk(5,52.6,'FUNNEL CAKE','#963f84')
  kiosk(48,53.4,'SALT TAFFY','#318faf')
  kiosk(54,53.4,'COTTON CANDY','#d4577d')
  // An arrow of bulbs leads east to the midway and the big coaster.
  for(const s of sides) {
    b(66+s*3.91,1.9,49.51,.38,3.8,.38,cherry,solid)
    b(66+s*3.91,2.02,49.72,.14,3.41,.09,lemon,glow)
    b(66+s*3.91,.54,49.51,.73,1.08,.73,iron)
    b(66+s*3.91,1.09,49.51,.81,.11,.81,gold)
    for(let j=0;j<5;j++) b(72.28-j*.24,4.33+s*j*.216,49.88,.26,.26,.17,lemon,glow)
    for(let j=-12;j<=12;j++) b(66+j*.37,4.33+s*1.12,49.82,.17,.17,.19,j%2?lemon:'#ff6473',glow)
    kit.beam(72.28,4.33,49.68,71.31,4.33+s*.86,49.68,.27,cherry)
  }
  b(66,4.33,49.51,9.49,2.38,.48,cherry)
  b(66,5.58,49.51,9.66,.17,.61,snow)
  sign(66,4.78,49.78,9.12,.94,'CYCLONE',cream,cherry)
  sign(66,3.78,49.78,9.12,.9,'LUNA PARK',lemon,iron)
  light(66,3.2,50.3,'#ff7b72',6.8)
  bench(59.1,49.68,1)
  bench(74.1,49.68,1)
  lamp(56.5,49.7,3.89,true)
  lamp(77.1,49.7,3.89,true)
  for(const x of [12,28,47,71]) tree(x,36.8,3.86)
  // On the beach the winter lifeguard is made of snow.
  snowman(41,64,'#b93b45')
  for(const x of [7,24,42,68]) {
    b(x,1.41,66,.16,2.82,.16,cream,solid)
    for(let i=0;i<8;i++) {
      const a=i*Math.PI/4
      b(x+Math.sin(a)*.9,2.39,66+Math.cos(a)*.9,.84,.25,1.31,i%2?cream:cherry,{ry:a})
    }
    b(x,2.61,66,1.44,.26,1.44,snow)
    b(x,2.84,66,.23,.29,.23,cherry)
    b(x-1.18,.45,66.76,1.28,.91,.93,'#7c9bb3',solid)
    b(x-1.18,.94,66.76,1.39,.15,.99,snow)
    b(x-1.18,1.54,67.12,1.25,1.17,.1,cherry)
    sign(x-1.18,1.54,67.19,1.14,.99,'NYC',cream,cherry)
  }
  for(let i=0;i<119;i++) {
    stripe(1+kit.rand()*76,62.4+kit.rand()*8,.11+kit.rand()*.53,.07+kit.rand()*.22,pick(['#efbd82','#fae0b5','#dea97b']),.004)
  }
  // Ada has counted an unattended sandwich and all twelve of its admirers.
  const gulls=[[-6.4,-1.52],[-6,-.52],[-5.41,-1.79],[-5.21,-.32],[-4.39,-1.2],
    [-5.32,1.17],[-6.42,.67],[5,1.4],[5.7,1],[3.8,-1.41],[4.51,-1.88],[4,-.73]]
  // They face it, give or take, so that nobody can say they were staring.
  const lunch=[27.4,57]
  flock('gull',33,58,gulls.map(([u,v],i)=>({x:33+u,z:58+v,pose:i%3===1?'peck':'stand',
    ry:Math.atan2(lunch[0]-33-u,lunch[1]-58-v)+.9*Math.sin(i*2.3)})),lunch)
  prop('sandwich',lunch[0],.012,lunch[1],.35)
  // Souvenir photo arch at the central entrance.
  for(const i of sides) {
    b(33+i*5.56,1.93,54.54,.43,3.86,.45,'#2c859b',solid)
    b(33+i*5.56,2.08,54.77,.13,3.2,.07,lemon,glow)
  }
  b(33,3.9,54.54,11.83,1.47,.48,iron)
  b(33,3.9,54.81,11.68,1.32,.14,'#ffa253',glow)
  sign(33,3.9,54.91,11.52,1.14,'CONEY ISLAND',cream,'#b73153')
  for(let i=-12;i<=12;i++) b(33+i*.466,4.69,54.77,.18,.18,.18,i%2?lemon:'#ff8799',glow)
  light(33,3.1,55.7,'#ff6f97',5.8)
  polarBears(kit)
}

function oceanEnd({b,stripe,bench,garland,lamp,light,snowman}) {
  stripe(175,135,40,26,'#edc392')
  stripe(175,125.5,40,7,'#98685f',.008)
  for(let j=0;j<92;j++) {
    const x=155+(j+.5)*40/92
    stripe(x,125.5,.408,7,j%3?'#c18867':'#d39c75',.012)
    for(const s of sides) stripe(x,125.5+s*2.9,.075,.08,iron,.014)
  }
  for(let j=0;j<=5;j++) {
    const x=156.25+j*7.5
    lamp(x,128.6,3.9)
    if(j) {
      garland(x-7.5,3.88,128.6,x,3.88,128.6,.68,17)
      bench(x-3.75,128.26,-1)
      light(x,3,127.86,j%2?'#fea477':'#82d4ff',6.7)
    }
  }
  // A heart outlined in seashells in the otherwise quiet winter sand.
  for(let i=0;i<76;i++) {
    const a=2*Math.PI*i/76
    const x=175+5.44*Math.sin(a)**3
    const z=138+.34*(13*Math.cos(a)-5*Math.cos(2*a)-2*Math.cos(3*a)-Math.cos(4*a))
    b(x,.08,z,.24,.16,.2,i%4===0?'#ff9c79':cream,{ry:a,glow:true})
  }
  snowman(165,135,cherry)
  snowman(184,135,pine)
  for(let j=0;j<40;j++) {
    stripe(155.5+j,147.5-.26*Math.cos(j*.5),1,.7,'#fff3dd',.013)
    b(155.5+j,-.65,149.4+Math.sin(j*.61),.96,.08,.17,'#4a7597')
  }
  stripe(194.56,58,.88,128,'#717588')
}

// Eight fixed outer cars, sixteen inner cars. Each carriage counter-rotates
// about its own suspension pin so the floor stays level while the rim turns.
function wonderWheel({world,b,sign,beam,light}) {
  const x=33,y=10.2,z=48
  const axis='z',speed=.12
  world.groups.push({id:'wheel',x,y,z,axis,speed})
  const steel='#e0caac',dark='#26536a',turquoise='#1bb7b4'
  const ring={group:'wheel'},lit={group:'wheel',glow:true}
  const point=(r,a,offset)=>[x+r*Math.cos(a),y+r*Math.sin(a),z+offset]
  b(x,.29,z,19.6,.58,5.8,dark,solid)
  b(x,.63,z,19.65,.12,5.91,turquoise)
  for(let i=-11;i<=11;i++) {
    b(x+i*.86,.96,z+2.81,.11,1.18,.12,iron)
    b(x+i*.86,1.57,z+2.81,.15,.19,.16,lights[(i+11)%lights.length],glow)
  }
  b(x,1.28,z+2.81,19.38,.08,.18,gold)
  const firstSupport=world.boxes.length
  for(const side of sides) {
    for(const i of sides) {
      beam(x+i*3.45,.62,z+side*2.26,x,y,z+side*1.83,.55,dark)
      beam(x+i*3.45,.62,z+side*2.56,x,y,z+side*2.14,.14,lemon,glow)
    }
    b(x,4.28,z+side*2.09,4.47,.32,.34,dark)
    b(x,y,z+side*2.01,2,2,.38,turquoise,{rz:.7854})
    b(x,y,z+side*2.27,1.77,1.77,.26,'#ff7093',glow)
    b(x,y,z+side*2.49,1.36,1.36,.24,dark)
  }
  b(x,y,z,.58,.58,4.91,iron)
  b(x,y,z+2.64,6.16,1.22,.23,dark)
  sign(x,y,z+2.79,6.07,1.13,'WONDER WHEEL',lemon,dark)
  // The fixed trestles and nameplate cut away with the moving wheel.
  // They remain separate from the rotating hierarchy.
  for(let i=firstSupport;i<world.boxes.length;i++)world.boxes[i].cutaway='wheel'
  world.signs.at(-1).cutaway='wheel'
  for(let i=0;i<24;i++) {
    const angle=i*Math.PI/12,next=(i+1)*Math.PI/12
    for(const side of sides) {
      const v=side*1.13
      beam(...point(8.56,angle,v),...point(8.56,next,v),.19,turquoise,ring)
      beam(...point(7.89,angle,v),...point(7.89,next,v),.14,steel,ring)
      beam(...point(8.56,angle,v),...point(7.89,next,v),.105,dark,ring)
      beam(...point(4.8,angle,v),...point(4.8,next,v),.13,steel,ring)
      beam(...point(8.56,angle,v),...point(6.42,next,v),.1,turquoise,ring)
      beam(...point(4.8,angle,v),...point(6.42,next,v),.1,turquoise,ring)
      beam(...point(.38,angle,v),...point(4.8,angle,v),.13,steel,ring)
      for(let j=0;j<4;j++) {
        const a=angle+j*Math.PI/48
        b(...point(8.6,a,v*1.09),.17,.18,.21,j%2?lemon:'#ff535d',lit)
      }
      for(let j=1;j<6;j++) b(...point(j*.79,angle,v*1.07),.15,.17,.15,i%3?lemon:'#60dfff',lit)
    }
    const r=i%3===0?8.07:i%3===1?6.41:5.28
    const [cx,cy]=point(r,angle,0),id='car'+i
    world.groups.push({id,x:cx,y:cy,z,axis,speed:-speed,parent:'wheel'})
    const c=['#1da877','#cf3748','#3c74ce'][i%3]
    const car=(u,h,v,w,height,d,color,emissive=false)=>b(cx+u,cy+h,z+v,w,height,d,color,{group:id,glow:emissive})
    car(0,.02,0,.16,.16,2.44,iron)
    car(0,-.16,0,1.03,.19,1.72,c)
    car(0,-.65,0,.85,.77,1.43,lemon,true)
    car(0,-1.08,0,1,.52,1.62,c)
    car(0,-1.35,0,1.04,.06,1.66,cream)
    for(const j of sides) for(const k of sides) car(j*.44,-.54,k*.76,.122,.69,.14,iron)
  }
  light(x,1.76,z+3.82,'#79ebff',7.8)
}

function parachute({b,beam,light}) {
  const x=10.4,z=47.4,c='#dd4047',lit='#ff8552',steel='#982e49'
  b(x,.32,z,5.8,.64,5.8,iron,solid)
  for(const i of sides) for(const j of sides) {
    const p=(h,u=0,v=0)=>[x+i*(2.15-h*.078)+u,h,z+j*(2.15-h*.078)+v]
    beam(...p(.61),...p(16),.23,c)
    // The lowest lamp steps aside with its leg, or it hangs over the sideshow stage alone.
    const [lx,,lz]=p(8.305), leg={batch:[Math.floor(lx/6),Math.floor(lz/6),1].join(',')}
    for(let k=0;k<7;k++) {
      const h=.87+k*2.09
      beam(...p(h),...p(h+2.09,-i*(4.3-(h+2.09)*.156)),.09,steel)
      beam(...p(h),...p(h+2.09,0,-j*(4.3-(h+2.09)*.156)),.09,steel)
      b(...p(h),.34,.29,.34,lit,k?glow:{...glow,...leg})
    }
  }
  b(x,15.61,z,2.06,1.28,2.06,c)
  const at=(i,r,h)=>[x+r*Math.sin(i*Math.PI/6),h,z+r*Math.cos(i*Math.PI/6)]
  for(let i=0;i<12;i++) {
    beam(...at(i,.91,16),...at(i,5.06,15.86),.27,c)
    beam(...at(i,.91,13.69),...at(i,5.06,15.86),.16,c)
    beam(...at(i,5.06,15.86),...at(i+1,5.06,15.86),.27,c)
    beam(...at(i,5.06,16.08),...at(i+1,5.06,16.08),.11,i%2?lemon:lit,glow)
    b(...at(i,5.06,16.32),.21,.46,.21,lemon,glow)
  }
  light(x,3,z+2.4,lit,6)
}

