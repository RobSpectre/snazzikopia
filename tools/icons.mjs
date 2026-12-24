// node tools/icons.mjs  (Node 22+)
// A small night-light for Jessica. Draw every size directly from the ticket's
// seven-column heart. At dock and taskbar sizes favor clean, whole pixels.
import { mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { fileURLToPath } from 'node:url'
import { crc32, deflateSync } from 'node:zlib'

function draw(n) {
  const pixels = Buffer.alloc(n*n*4)
  const small = n <= 48
  const unit = n / 128
  const sampleCount = n >= 256 ? 2 : 4
  // A dark enamel backplate with clipped midnight skyline and a berry halo.
  const edge = small ? Math.max(1, Math.round(n*.058)) : n*.094
  const radius = n*.181
  const dist = (x,y) => {
    const a = Math.abs(x-n/2) - (n/2-edge-radius)
    const b = Math.abs(y-n/2) - (n/2-edge-radius)
    return Math.hypot(Math.max(0,a),Math.max(0,b)) + Math.min(0,Math.max(a,b)) - radius
  }
  for(let y=0; y<n; y++) for(let x=0; x<n; x++) {
    const i=(y*n+x)*4
    const d=dist(x+.5,y+.5)
    if(d>n*.09) continue
    let coverage = d<-.73 ? 1 : 0
    if(Math.abs(d)<=.73) {
      for(let sy=0; sy<sampleCount; sy++) for(let sx=0; sx<sampleCount; sx++)
        if(dist(x+(sx+.5)/sampleCount,y+(sy+.5)/sampleCount)<=0) coverage+=1/(sampleCount**2)
    }
    const a = (x+.5)/n, b=(y+.5)/n
    const shadow = small ? 0 : .36*Math.exp(-(Math.max(0,dist(x+.5,y+.5-.024*n))**2)/(.00124*n*n))
    const alpha = coverage+(1-coverage)*shadow
    if(alpha<=0) continue
    const halo = Math.exp(-10*((a-.5)**2+(b-.535)**2))
    const shine = Math.max(0,1-Math.abs(d+.005*n)/(.008*n))*(1-b)
    const ink = coverage/alpha
    pixels[i]=Math.round(ink*(38+72*halo+60*shine))
    pixels[i+1]=Math.round(ink*(16+9*halo+58*shine))
    pixels[i+2]=Math.round(ink*(47+32*halo+24*(1-b)+78*shine))
    pixels[i+3]=Math.round(255*alpha)
  }
  function box(x,y,w,h,rgb) {
    const left=Math.max(0,Math.round(x*unit)), top=Math.max(0,Math.round(y*unit))
    const endX=Math.min(n, Math.round((x+w)*unit)), endY=Math.min(n, Math.round((y+h)*unit))
    for(let py=top;py<endY;py++) for(let px=left;px<endX;px++) {
      const i=(py*n+px)*4
      if(pixels[i+3]!==255) continue
      pixels[i]=rgb>>16
      pixels[i+1]=(rgb>>8)&255
      pixels[i+2]=rgb&255
    }
  }
  // New York in silhouette, with two different rows of apartment windows.
  if(n>=64) {
    const tower=0x211330
    const heights=[84,78,89,95,92,100,106,103,96,86,79,92,84,81]
    heights.forEach((y,i)=>{
      const x=9+i*8
      box(x,y,8,116-y,tower)
      for(let j=0;y+4+4*j<110;j++) {
        if(i>0 && i<13 && (3*i+j)%5===0) box(x+2,y+3+4*j,2,2,0xffbf65)
        if(i>0 && i<12 && (i+2*j)%5===1) box(x+5,y+3+4*j,2,2,0xc877af)
      }
    })
    box(102,74,6,13,tower)
    box(103,70,4,6,tower)
    box(104,64,2,8,tower)
    box(104,64,2,2,0xff5891)
  }
  // Each row spans the same 7 x 6 stepped outline as the in-game ticket.
  function heart(y, colors) {
    const cell=small ? 12 : 10
    const start=64-3.5*cell
    box(start+cell,y,2*cell,cell,colors[0])
    box(start+4*cell,y,2*cell,cell,colors[0])
    for(let row=1; row<=5;row++) {
      const inset=Math.max(0,row-2)
      box(start+cell*inset,y+row*cell,(7-2*inset)*cell,cell,colors[row])
    }
  }
  const y0=small ? 25 : 29
  heart(y0+7, [0xcf2167,0xb91150,0xb91150,0x950b49,0x950b49,0x810e49])
  heart(y0, [0xff89ac,0xff719f,0xff5891,0xff4082,0xf72370,0xe31966])
  if(!small) {
    box(39,29,20,2,0xffc4cb)
    box(69,29,20,2,0xffc4cb)
    box(29,39,10,2,0xff97ad)
    box(89,39,10,2,0xff97ad)
    box(29,41,2,18,0xff97ad)
    box(43,35,10,5,0xfff2d0)
    box(37,40,6,7,0xfff2d0)
    box(92,53,7,6,0xf2327b)
    box(82,63,7,6,0xe32371)
    box(72,73,7,6,0xd51a67)
    box(62,83,7,6,0xc91461)
  } else {
    box(39,33,12,7,0xfff2d0)
    if(n>=24) box(33,40,6,7,0xfff2d0)
  }
  function star(x,y,r,color) {
    box(x-r/2,y-3.5*r,r,7*r,color)
    box(x-3.5*r,y-r/2,7*r,r,color)
    box(x-r*1.5,y-r*1.5,3*r,3*r,color)
  }
  if(n>=64) {
    star(95,26,2.5,0x73f5d3)
    star(25,69,1.75,0xffbc49)
    star(21,35,1.25,0xfff2d0)
    box(100,59,2,2,0x73f5d3)
    box(43,84,2,2,0xfff2d0)
    box(76,97,2,2,0xff5891)
    box(56,21,2,2,0xffbc49)
  } else if (n>=24) {
    const pixel=1/unit, X=Math.round(102*unit), Y=Math.round(23*unit)
    box((X-1)*pixel,Y*pixel,3*pixel,pixel,0x73f5d3)
    box(X*pixel,(Y-1)*pixel,pixel,3*pixel,0x73f5d3)
  }
  return pixels
}

function word(n) {
  const out=Buffer.alloc(4)
  out.writeUInt32BE(n)
  return out
}

function png(n, rgba) {
  const chunk=(name,bytes=Buffer.alloc(0))=>{
    const data = Buffer.concat([Buffer.from(name),bytes])
    return Buffer.concat([word(bytes.length), data, word(crc32(data))])
  }
  const scanlines=Buffer.alloc(n*(n*4+1))
  for(let y=0; y<n; ++y) {
    const offset=y*(n*4+1)
    scanlines[offset]=1 // PNG Sub filter
    for(let x=0; x<4*n; ++x) {
      const p=y*4*n+x
      scanlines[offset+1+x]=rgba[p]-(x<4 ? 0 : rgba[p-4])
    }
  }
  const header=Buffer.concat([word(n),word(n),Buffer.from([8,6,0,0,0])])
  return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',header),
    chunk('sRGB',Buffer.from([0])),chunk('IDAT',deflateSync(scanlines,{level:9})),chunk('IEND')])
}

function icns(images) {
  const sizes = {icp4:16, icp5:32, icp6:64, ic07:128, ic08:256, ic09:512,
    ic10:1024, ic11:32, ic12:64, ic13:256, ic14:512}
  const entries=Object.entries(sizes).map(([tag,n])=>
    Buffer.concat([Buffer.from(tag),word(images[n].length+8),images[n]]))
  return Buffer.concat([Buffer.from('icns'),word(8+entries.reduce((sum,e)=>sum+e.length,0)),...entries])
}

// Small Windows entries use uncompressed BGRA with a 1-bit transparency mask.
// The 256 image uses the PNG format understood by modern Windows.
function dib(n) {
  const rgba=draw(n), stride=Math.ceil(n/32)*4
  const end=40+4*n*n, bytes=Buffer.alloc(end+stride*n)
  bytes.writeUInt32LE(40,0)
  bytes.writeUInt32LE(n,4)
  bytes.writeUInt32LE(n*2,8)
  bytes.writeUInt16LE(1,12)
  bytes.writeUInt16LE(32,14)
  bytes.writeUInt32LE(4*n*n,20)
  for(let y=0;y<n;y++) for(let x=0;x<n;x++) {
    const pos=40+(y*n+x)*4, src=((n-y-1)*n+x)*4
    bytes[pos]=rgba[src+2]
    bytes[pos+1]=rgba[src+1]
    bytes[pos+2]=rgba[src]
    bytes[pos+3]=rgba[src+3]
    if(!rgba[src+3]) bytes[end+stride*y+(x>>3)]|=128>>(x%8)
  }
  return bytes
}

function ico(images) {
  const sizes=[16,24,32,40,48,64,256]
  const directory=Buffer.alloc(6+16*sizes.length)
  directory.writeUInt16LE(1,2)
  directory.writeUInt16LE(sizes.length,4)
  let next=directory.length
  const entries=sizes.map((n,i)=>{
    const bytes=n===256?images[n]:dib(n)
    const entry=6+16*i
    directory[entry]=directory[entry+1]=n%256
    directory.writeUInt16LE(1,entry+4)
    directory.writeUInt16LE(32,entry+6)
    directory.writeUInt32LE(bytes.length,entry+8)
    directory.writeUInt32LE(next,entry+12)
    next+=bytes.length
    return bytes
  })
  return Buffer.concat([directory,...entries])
}

function save(path,bytes) {
  const output=fileURLToPath(new URL('../'+path,import.meta.url))
  mkdirSync(dirname(output),{recursive:true})
  writeFileSync(output,bytes)
}
const art=Object.fromEntries([16,32,64,128,256,512,1024].map(n=>[n,png(n,draw(n))]))
save('Build/Mac/Application.icns',icns(art))
save('Build/Windows/Application.ico',ico(art))
save('Build/Linux/Application.png',art[512])
save('Previews/Icon.png',art[1024])

// Modern Xcode can select an asset catalog independently of the ICNS file.
const catalog='Resources/Mac/Assets.xcassets'
const info={author:'xcode',version:1}
const images=[]
for(const pts of [16,32,128,256,512]) {
  const size=pts+'x'+pts
  for(const scale of [1,2]) {
    const filename='Snazzikopia-'+size+(scale===2?'@2x':'')+'.png'
    save(catalog+'/AppIcon.appiconset/'+filename,art[pts*scale])
    images.push({filename,idiom:'mac',size,scale:scale+'x'})
  }
}
save(catalog+'/Contents.json',JSON.stringify({info},null,2)+'\n')
save(catalog+'/AppIcon.appiconset/Contents.json',JSON.stringify({images,info},null,2)+'\n')
