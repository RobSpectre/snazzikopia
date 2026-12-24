import { iron, pine, snow, gold, cherry, lemon, glow, sides, solid } from './kit.js'

// Only rails and pier caps are solid. The southwest corner and west entrance
// stay open, and no strand passes over the editable parcels.
export function villageLights(kit) {
  const { b, beam, sign } = kit
  const bulbs = ['#ffc260','#ff5868','#fff0aa','#64edc4','#ffa3b9']
  function pier(x,z,lantern=false) {
    b(x,.075,z,.47,.15,.47,iron)
    for(let j=0;j<4;j++) {
      const y=.15+.16*j
      b(x,y+.08,z,.394,.16,.394,j%2?'#ac5147':'#854044')
      b(x,y+.154,z,.402,.018,.402,'#d0876a')
    }
    b(x,.837,z,.51,.094,.51,iron,solid)
    b(x,.922,z,.49,.08,.49,snow)
    if(lantern) {
      b(x,.984,z,.26,.07,.26,iron)
      b(x,1.105,z,.18,.18,.18,lemon,{glow:true,shape:'soft'})
      b(x,1.22,z,.285,.055,.285,iron)
      b(x,1.269,z,.24,.054,.24,snow)
      b(x,1.31,z,.076,.06,.076,gold)
    }
  }

  // Local u runs along the rail, v points toward the visible bulbs.
  function fence(x,z,alongZ,count,length,offset,endPier=true) {
    const point=(u,y,v)=>alongZ?[x+offset*v,y,z+u]:[x+u,y,z+offset*v]
    const bar=(u,y,w,h,d,color,props)=>b(...point(u,y,0),alongZ?d:w,h,alongZ?w:d,color,props)
    const span=length/count
    for(let i=0;i<=count;i++) {
      const start=i*span
      if(i<count || endPier) pier(...(alongZ?[x,z+start]:[x+start,z]),alongZ && i%2===0)
      if(i===count) break
      const mid=start+span/2
      bar(mid,.167,span-.38,.076,.105,iron)
      bar(mid,.751,span-.38,.09,.135,iron,solid)
      bar(mid,.826,span-.39,.064,.14,snow)
      for(let j=1;j<=9;j++) {
        const u=start+.2+j*(span-.4)/10
        bar(u,.45,.053,.58,.06,iron)
        if(j%4===1) bar(u,.658,.092,.065,.094,gold)
      }
      let last=point(start+.19,.77,.133)
      for(let j=1;j<=6;j++) {
        const t=j/6, u=start+.19+t*(span-.38), y=.77-1.04*t*(1-t)
        const next=point(u,y,.133)
        beam(...last,...next,.067,pine)
        if(j<6) b(...point(u,y-.091,.133),.125,.16,.125,bulbs[(j+i)%5],glow)
        last=next
      }
    }
  }
  fence(46.2,-19.48,true,5,15.63,-1,false)
  fence(31.3,-3.85,false,5,14.9,1)
  fence(29.95,-10.16,true,2,5.36,1)

  // A two-sided enamel street sign above the first west panel.
  const x=29.95, z=-8.82
  for(const s of sides) {
    b(x,1.78,z+s*1.34,.135,1.78,.135,iron)
    b(x,2.58,z+s*1.34,.184,.072,.184,gold)
    b(x,2.706,z+s*1.34,.15,.15,.15,lemon,glow)
  }
  b(x,2.26,z,.142,.55,2.63,iron)
  b(x,2.564,z,.17,.067,2.62,snow)
  for(const s of sides) {
    sign(x+s*.077,2.26,z,2.46,.45,'EAST VILLAGE',lemon,pine,s*Math.PI/2)
    b(x,2.26+s*.245,z,.158,.024,2.49,gold)
  }
  b(x,1.923,z,.085,.18,.085,gold)
  for(let j=0;j<16;j++) {
    const a=j*Math.PI/8, y=1.47+.38*Math.sin(a), u=z+.38*Math.cos(a)
    b(x,y,u,.194,.207,.207,j%2?pine:'#328261')
    if(j%2===0) for(const s of sides)
      b(x+s*.108,y,u,.089,.09,.09,bulbs[(j/2)%5],glow)
  }
  for(const s of sides) {
    b(x,1.17,z+s*.133,.26,.17,.2,cherry)
    b(x,1.037,z+s*.09,.246,.15,.09,'#b72545')
  }
  b(x,1.15,z,.292,.13,.126,'#ff6365')
}
