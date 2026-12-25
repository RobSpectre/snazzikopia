// PNG output and a 5x7 caption face, both without dependencies.
import {crc32,deflateSync} from 'node:zlib'

const glyphs=Object.fromEntries(`A7e1111117e B7f49494936 C3e41414122 D7f41413e E7f49494941 F7f09090901 G3e4149493a H7f0808087f I417f41
J2040413f01 K7f08142241 L7f40404040 M7f0204027f N7f0408107f O3e4141413e P7f09090906 Q3e4151215e R7f09192946 S4649494931
T01017f0101 U3f4040403f V1f2040201f W3f4038403f X6314081463 Y0708700807 Z6151494543 03e5149453e 1427f40 24261514946 32141454b31
41814127f10 52745454539 63c4a494930 70171090503 83649494936 90649 .6060 -0808080808 /2010080402 %2313086462 :3636 +08083e0808`
  .split(/\s+/).map(g=>[g[0],g.slice(1).match(/../g).map(h=>parseInt(h,16))]))
glyphs['9']=[0x06,0x49,0x49,0x29,0x1e]

export function caption(image,width,x,y,text,size=2) {
  // Pale ink over the backdrop, dark ink over the snow.
  const at=(Math.max(0,y)*width+Math.max(0,x))*3
  const color=image[at]+image[at+1]+image[at+2]>400?[58,48,84]:[236,228,246]
  for(const letter of text.toUpperCase()) {
    const columns=glyphs[letter]||[0,0,0]
    columns.forEach((bits,i)=>{
      for(let row=0;row<7;row++) if(bits>>row&1) for(let v=0;v<size;v++) for(let u=0;u<size;u++) {
        const px=x+i*size+u,k=((y+row*size+v)*width+px)*3
        if(px>=0 && px<width && k>=0 && k+2<image.length) image.set(color,k)
      }
    })
    x+=(columns.length+1)*size
  }
}

export function png(image,width,height,channels=3) {
  const chunk=(type,data)=>{
    const out=Buffer.alloc(data.length+12)
    out.writeUInt32BE(data.length); out.write(type,4,'latin1'); data.copy(out,8)
    out.writeUInt32BE(crc32(out.subarray(4,data.length+8)),data.length+8)
    return out
  }
  const head=Buffer.alloc(13)
  head.writeUInt32BE(width); head.writeUInt32BE(height,4); head.set([8,channels===4?6:2,0,0,0],8)
  const rows=Buffer.alloc((width*channels+1)*height)
  for(let y=0;y<height;y++) {
    // Horizontal differences keep the soft backdrop small.
    const at=y*(width*channels+1); rows[at]=1
    for(let i=0;i<width*channels;i++) rows[at+1+i]=image[y*width*channels+i]-(i<channels?0:image[y*width*channels+i-channels])
  }
  return Buffer.concat([Buffer.from('\x89PNG\r\n\x1a\n','latin1'),chunk('IHDR',head),chunk('IDAT',deflateSync(rows,{level:4})),chunk('IEND',Buffer.alloc(0))])
}
