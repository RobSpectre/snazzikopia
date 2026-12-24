// Shared drawing tools. Solids are simple axis-aligned hulls. Fine detail and
// ground inlays are visual only, so small trim cannot snag Snazzica's feet.
export const snow = '#f2f5ff', frost = '#d4e3f1', plum = '#45283c', iron = '#25364b'
export const cream = '#fff1c9', gold = '#ecab4c', walnut = '#824337', cherry = '#cc3448'
export const pine = '#1b574c', mint = '#48bda6', aqua = '#69ceef', lemon = '#ffe29c'
export const lights = ['#ffb448','#ff6670','#78edce','#fff2a6','#72c8ff']
export const solid = { solid: true }, glow = { glow: true }
export const sides = [-1,1]

export function makeKit(world) {
  // Reset the seed so every build places snow and decorations consistently.
  let seed = 121925
  const rand = () => (seed = Math.imul(1664525, seed) + 1013904223 >>> 0) / 4294967296
  const pick = list => list[Math.floor(rand()*list.length)]

  function b(x,y,z,w,h,d,color,props) {
    const bulb=props?.glow && w<.39 && h<.39 && d<.39 && Math.max(w,d,h)<Math.min(w,d,h)*1.65
    world.boxes.push({x,y,z,w,h,d,color,...(bulb?{shape:'oval'}:null),...props})
  }
  function light(x,y,z,color,radius=5) { world.lights.push({x,y,z,color,radius}) }
  function sign(x,y,z,w,h,text,color=cream,bg=iron,ry=0) {
    world.signs.push({x,y,z,w,h,text,color,bg,ry})
  }
  function place(id,name,x,z,description,yaw=0,extras={}) {
    world.places.push({id,name,x,z,yaw,description,...extras})
  }
  function stripe(x,z,w,d,color,top=.004) {
    b(x,top-.016,z,w,.032,d,color)
  }
  // Beam between two points on a vertical plane. Angle order Y then Z.
  function beam(x,y,z,u,v,t,r,color,props) {
    const run = Math.hypot(u-x,t-z)
    b((x+u)/2,(y+v)/2,(z+t)/2, Math.hypot(run,v-y)+.01,r,r,color,
      {ry:Math.atan2(z-t,u-x),rz:Math.atan2(v-y,run),...props})
  }
  function garland(x,y,z,u,v,t,drop,n=20,bulbs=lights) {
    let px=x,py=y,pz=z
    for(let i=1;i<=n;i++) {
      const f=i/n, xx=x+(u-x)*f, zz=z+(t-z)*f, yy=y+(v-y)*f-4*f*(1-f)*drop
      beam(px,py,pz,xx,yy,zz,.05,pine)
      b(xx,yy-.09,zz,.135,.18,.135,bulbs[i%bulbs.length],glow)
      px=xx;py=yy;pz=zz
    }
  }
  function lamp(x,z,h=3.5,decorated=false) {
    b(x,h/2,z,.15,h,.15,iron,solid)
    b(x,.27,z,.34,.54,.34,iron)
    b(x,.55,z,.37,.08,.37,gold)
    b(x,h-.44,z,.54,.12,.54,iron)
    b(x,h-.12,z,.4,.54,.4,'#ffe8a6',glow)
    for(const i of sides) for(const j of sides) b(x+i*.2,h-.12,z+j*.2,.048,.557,.048,iron)
    b(x,h+.18,z,.62,.12,.62,iron)
    b(x,h+.27,z,.56,.09,.56,snow)
    b(x,h+.38,z,.22,.16,.22,iron)
    b(x,h+.5,z,.09,.14,.09,gold)
    if(decorated) {
      wreath(x,h-.98,z+.11,.66)
      b(x,h-.98,z,.96,.12,.16,iron)
    }
  }
  function wreath(x,y,z,size) {
    for(let i=0;i<12;i++) {
      const a=i*Math.PI/6
      b(x+size*.4*Math.cos(a),y+size*.4*Math.sin(a),z,size*.25,size*.25,i%2?.14:.158,i%2?pine:'#2c8057')
      if(i%3===0) b(x+size*.4*Math.cos(a),y+size*.4*Math.sin(a),z+.1,.09,.09,.08,gold,glow)
    }
    for(const i of sides) {
      b(x+i*size*.12,y-size*.33,z+.14,size*.21,size*.18,.1,cherry,{rz:i*.3})
      b(x+i*size*.12,y-size*.5,z+.14,size*.1,size*.25,.08,cherry,{rz:i*.45})
    }
    b(x,y-size*.37,z+.17,size*.15,size*.14,.14,'#ff6565')
  }
  function gift(x,z,s=.6,color=cherry,ribbon=lemon,y=0) {
    b(x,y+.43*s,z,s,s*.86,s,color,solid)
    b(x,y+.8*s,z,s*1.06,s*.2,s*1.06,color)
    for(const i of sides) {
      b(x,y+.46*s,z,s*(i===1?.15:1.075),s*.926,s*(i===1?1.075:.15),ribbon)
      b(x+i*.16*s,y+1.03*s,z,s*.32,s*.18,s*.16,ribbon,{rz:i*.36})
    }
  }
  function tree(x,z,h=4,festive=false) {
    const trunk=world.boxes.length
    const tint = pick([['#114d48','#206551','#347d63'],['#194959','#276060','#40806c'],['#105849','#1e6c50','#288966']])
    b(x,h*.16,z,h*.13,h*.32,h*.13,walnut,solid)
    const n=festive ? 7:4
    for(let i=0;i<n;i++) {
      const f=i/n, w=h*(.51-.406*f), level=h*(.21+f*.72), dh=h*.85/n
      const color=tint[Math.floor(f*3)]
      // Stepped cross-shaped branches, a snowy cap and alternating lower sprigs.
      for(const j of sides) {
        const sx=w*(j===1?1:.58), sz=w*(j===1?.58:1)
        b(x,level+dh/2+j*.01,z,sx,dh,sz,color)
        b(x,level+dh+j*.01,z,sx+.035,dh*.21,sz+.035,snow)
        if(festive) {
          b(x+j*sx*.33,level+dh*.22,z+j*sz*.23,sx*.25,dh*.7,sz*.528,tint[(i+1)%3])
          b(x+j*sx*.33,level+dh*.53,z+j*sz*.23,sx*.25+.028,dh*.12,sz*.528+.02,snow)
        }
      }
      if(festive) {
        b(x,level+dh*.41,z,w*.815,dh*.88,w*.81,color)
        b(x,level+dh*.855,z,w*.82,dh*.19,w*.82,snow)
        const count=Math.ceil(6*w)
        for(let j=0;j<count;j++) {
          const a=2*Math.PI*(j+i*.33)/count, r=w*.51+.035
          const xx=x+r*Math.cos(a), zz=z+r*Math.sin(a)
          const yy=level+dh*(.48+.25*Math.sin(a*4+i))
          const s=j%3===0?.225:.14
          b(xx,yy,zz,s,s,s,lights[(j+i)%lights.length],glow)
          if(j%3===0) b(xx,yy+.14,zz,.07,.1,.07,gold)
        }
      }
    }
    if(festive) {
      const y=h*1.075
      b(x,y,z,.28,1.26,.28,lemon,glow)
      b(x,y,z,1.26,.28,.28,lemon,glow)
      b(x,y,z,.78,.78,.29,gold,{rz:Math.PI/4,glow:true})
      b(x,y,z,.4,.4,.4,'#fff6ce',glow)
    }
    // Culling the upper branches alone used to leave a stump with a
    // square lid. Keep the crown, snow and trunk in one camera cutaway.
    for(let i=trunk;i<world.boxes.length;i++)world.boxes[i].batch='pine-'+trunk
  }
  function bench(x,z,reverse=1) {
    for(const i of sides) {
      b(x+i*.84,.27,z,.14,.54,.64,iron)
      b(x+i*.84,.55,z-reverse*.26,.14,.91,.13,iron)
    }
    b(x,.5,z,2.28,.14,.66,walnut,solid)
    for(let i=0;i<2;i++) b(x,.72+i*.21,z-reverse*.3,2.28,.18,.09,'#b56b4a')
    b(x,1.05,z-reverse*.3,2.29,.08,.12,snow)
  }
  function snowman(x,z,hat=iron) {
    b(x,.5,z,1,1,1,snow,solid)
    b(x,1.31,z,.76,.68,.76,snow)
    b(x,1,z,.88,.15,.9,cherry)
    b(x+.18,.8,z+.53,.18,.57,.09,cherry)
    b(x,1.65,z,1,.1,1,hat)
    b(x,1.9,z,.6,.45,.6,hat)
    b(x,1.76,z,.61,.15,.61,cherry)
    for(const i of sides) {
      b(x+i*.19,1.4,z+.39,.1,.1,.075,iron)
      b(x+i*.63,.79,z,.49,.08,.08,walnut,{rz:i*.58})
    }
    b(x,1.26,z+.48,.115,.115,.28,'#ef843c')
    for(let i=0;i<3;i++) b(x,.24+i*.235,z+.5,.1,.1,.1,iron)
  }
  function kiosk(x,z,label,hue,chassis=walnut) {
    b(x,.54,z,3.35,1.08,1.72,chassis,solid)
    b(x,1.1,z,3.55,.15,1.89,cream)
    b(x,.48,z+.87,3.22,.65,.04,hue)
    for(const i of sides) for(const j of sides) b(x+i*1.54,1.84,z+j*.7,.125,1.53,.125,chassis)
    for(let i=-5;i<=5;i++) {
      b(x+i*.335,2.48,z,.335,.24,2.21,i%2?hue:cream)
      b(x+i*.335,2.32,z+1.06,.335,.15,.1,i%2?hue:cream)
    }
    b(x,2.68,z,3.78,.16,2.22,snow)
    b(x,2.98,z,2.92,.64,.09,chassis)
    sign(x,2.98,z+.06,2.83,.55,label,cream,hue)
    for(let i=-3;i<=3;i++) {
      b(x+i*.36,1.32,z+.4,.2,.29,.2,i%3?cream:hue)
      b(x+i*.36,1.47,z+.4,.15,.04,.15,walnut)
    }
  }
  function cab(x,z) {
    const yellow='#ffb02f'
    b(x,.54,z,3.56,.72,1.62,yellow,solid)
    b(x+.1,1.19,z,1.95,.57,1.48,'#344d64')
    b(x+.1,1.51,z,2.14,.12,1.55,yellow)
    b(x+.1,1.69,z,.84,.27,.6,iron)
    sign(x+.1,1.69,z+.31,.8,.24,'TAXI',iron,lemon)
    for(const i of sides) {
      b(x+i*1.78,.33,z,.095,.15,1.66,iron)
      b(x+.1,1.19,z+i*.75,.105,.6,.08,yellow)
      b(x,.6,z+i*.81,1.42,.13,.05,iron)
      for(const j of sides) {
        b(x+i*1.16,.3,z+j*.8,.65,.6,.23,iron)
        b(x+i*1.16,.3,z+j*.921,.31,.31,.04,'#9cbac8')
        b(x+i*1.77,.65,z+j*.55,.08,.24,.33,i>0?'#ff514d':lemon,glow)
      }
    }
  }
  return { world, b, light, sign, place, stripe, beam, garland, lamp, wreath, gift, tree, bench, snowman, kiosk, cab, rand, pick }
}
