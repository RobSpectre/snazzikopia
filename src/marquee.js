// A shared five-pixel-wide letterpress alphabet for the illuminated street signs.
export const alphabet={
  A:'0e11111f111111',B:'1e11111e11111e',C:'0f10101010100f',D:'1e11111111111e',
  E:'1f10101e10101f',F:'1f10101e101010',G:'0e11101711110e',H:'1111111f111111',
  I:'0e04040404040e',J:'0702020212120c',K:'11121418141211',L:'1010101010101f',
  M:'111b1515111111',N:'11191513111111',O:'0e11111111110e',P:'1e11111e101010',
  Q:'0e11111115120d',R:'1e11111e141211',S:'0f10100e01011e',T:'1f040404040404',
  U:'1111111111110e',V:'111111110a0a04',W:'1111111515150a',X:'11110a040a1111',
  Y:'11110a04040404',Z:'1f01020408101f','0':'0e11131519110e','1':'040c040404040e',
  '2':'0e11010204081f','3':'1e01010e01011e','4':'02060a121f0202','5':'1f10101e01011e',
  '6':'0e10101e11110e','7':'1f010204080808','8':'0e11110e11110e','9':'0e11110f01010e',
  '&':'0c12120c15120d','’':'04040800000000', '.':'00000000000606','-':'0000001f000000','!':'04040404040004',
}
// Runs of lit bulbs in one letter: [column, row from the top, length].
export const strokes=glyph=>Array.from({length:7},(_,j)=>{
  const row=parseInt(glyph.slice(j*2,j*2+2),16), runs=[]
  for(let col=0;col<5;col++) if(row&(16>>col)) {
    const start=col
    while(col<4&&row&(8>>col))col++
    runs.push([start,j,col-start+1])
  }
  return runs
}).flat()
export function marquee(sign) {
  const {x,y,z,w,h,text,color,bg,ry=0}=sign
  const boxes=[{x,y,z,w,h,d:.014,color:bg,ry}]
  const letters=text.normalize('NFD').replace(/[\u0300-\u036f]/g,'').toUpperCase()
  const unit=Math.min(h*.76/7,w*.94/(letters.length*6-1))
  const scaleY=Math.min(h*.76/7,unit*1.51)
  const paint=color.slice(1).match(/../g).some(c=>parseInt(c,16)>150)
  for(let i=0;i<letters.length;i++) {
    const character=alphabet[letters[i]]
    if(letters[i]===' ')continue
    if(!character)throw new Error('Unsupported marquee letter '+letters[i])
    for(let j=0;j<7;j++) {
      const row=parseInt(character.slice(j*2,j*2+2),16)
      for(let col=0;col<5;col++){
        if(!(row&(16>>col)))continue
        const start=col
        while(col<4&&row&(8>>col))col++
        const u=((i-letters.length/2)*6+1+(start+col)/2)*unit
        boxes.push({x:x+u*Math.cos(ry)+.011*Math.sin(ry),y:y+(3-j)*scaleY,
          z:z-u*Math.sin(ry)+.011*Math.cos(ry),w:unit*(col-start+1),h:scaleY,d:.006,ry,color,glow:paint})
      }
    }
  }
  return boxes
}

