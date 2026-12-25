import {gold, iron, cream, lemon, glow, solid, sides, snow} from './kit.js'

// A little Surf Avenue theater. Folded wings, a scalloped pelmet, turquoise
// footlights and a gilded proscenium around the shell-crown act.
export function sideshow({b,sign,light,beam}) {
  const x=11, z=51.35, red='#bd234c', burgundy='#651b45', teal='#37d6c7', ink='#211533'
  b(x,.333,z,8.34,.666,5.3,ink,solid)
  b(x,.565,z,8.53,.174,5.37,gold)
  b(x,.64,z,8.55,.094,5.42,'#693545')
  b(x,3.42,z-2.51,8.5,5.9,.24,ink,solid)
  for(let i=-8;i<=8;i++){
    const h=1.75+.5*Math.cos(i*.82)
    b(x+i*.45,3.06,z-2.36,.156,h, .15,'#35547b')
    b(x+i*.45,3.07,z-2.24,.03,h+.18,.1,teal,glow)
    b(x+i*.45,.364,z+2.66,.17,.17,.052,i%2?teal:lemon,glow)
  }
  for(const i of sides){
    b(x+i*4,2.59,z,.37,4.96,5.25,burgundy,solid)
    b(x+i*3.98,2.59,z+2.64,.29,4.96,.34,gold)
    for(let j=0;j<4;j++){
      const u=(3.73-j*.235)*i
      b(x+u,2.86,z+2.37,.247,4.41,.33,j%2?red:burgundy)
      b(x+u,2.08,z+2.55,.25,.18,.08,gold)
    }
    for(let j=0;j<13;j++)b(x+i*3.98,.95+j*.33,z+2.83,.13,.13,.07,lemon,glow)
    for(let j=0;j<4;j++){
      const a=i*(j*.31+.25)
      beam(x+i*.95,1.36,z-1.95,x+i*1.03+1.8*Math.sin(a),3.9+.8*Math.cos(a),z-1.95,.082,gold)
    }
    light(x+i*2.22,2.74,z+1.79,i<0?'#ffa483':'#68e2ff',6.7)
  }
  b(x,5.74,z,8.66,1.77,5.55,red,solid)
  // Set back from the fascia, so the drooping edge clears the lettering.
  b(x,6.68,z-.2,8.98,.16,5.44,snow)
  // A scallop shell of lights over the door, with a pearl where it opens.
  for(let i=-4;i<=4;i++){
    const a=i*.33, r=2.35-.07*i*i
    beam(x+.2*Math.sin(a),6.78,z+1.9,x+r*Math.sin(a),6.78+r*Math.cos(a),z+1.75,.62,i%2?'#ff8a6e':'#ffd9b8',{shape:'lock'})
    b(x+(r+.12)*Math.sin(a),6.8+(r+.12)*Math.cos(a),z+1.85,.17,.17,.17,i%2?teal:lemon,glow)
  }
  b(x,7,z+2.2,.6,.6,.5,'#fff4d6',{shape:'oval',glow:true})
  for(let i=-9;i<=9;i++){
    b(x+i*.445,4.94,z+2.65,.43,.64+.35*Math.cos(i*1.4),.22,i%2?red:burgundy)
    b(x+i*.445,6.53,z+2.87,.179,.186,.071,i%2?teal:lemon,glow)
  }
  sign(x,6.13,z+2.8,8.58,.63,'CONEY ISLAND SIDESHOW',cream,red)
  sign(x,5.39,z+2.81,8.58,.76,'OBSIDIAN ABSURD',teal,ink)
  b(x,2.75,z-1.85,1.26,1.26,.075,iron,{rz:Math.PI/4})
  for(let j=0;j<14;j++){
    const a=j*Math.PI/7
    b(x+Math.sin(a)*.96,2.75+Math.cos(a)*.96,z-1.8,.137,.137,.08,gold,glow)
  }
  light(x,4,z+3.22,'#ff6ab8',6)
}
