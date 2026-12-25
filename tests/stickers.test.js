import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {inflateSync} from 'node:zlib'
import {staff} from '../src/staff.js'

const read=path=>readFileSync(new URL('../'+path,import.meta.url))

// The HUD picks a cell by number, so a missing or shifted portrait would put
// one friend's name under another friend's face.
test('the sticker sheet has one cut-out portrait for every face the HUD names',()=>{
  const file=read('Content/Data/Art/Stickers.png')
  const [width,height]=[file.readUInt32BE(16),file.readUInt32BE(20)]
  assert.deepEqual([width,height,file[24],file[25]],[1280,1792,8,6])
  const data=[]
  for(let at=8;at<file.length;at+=file.readUInt32BE(at)+12)
    if(file.toString('latin1',at+4,at+8)==='IDAT') data.push(file.subarray(at+8,at+8+file.readUInt32BE(at)))
  const rows=inflateSync(Buffer.concat(data)),alpha=(x,y)=>pixels[(y*width+x)*4+3],pixels=Buffer.alloc(width*height*4)
  for(let y=0;y<height;y++) {
    const from=y*(width*4+1)
    assert.equal(rows[from],1,'tools/stickers.mjs writes left-filtered rows')
    for(let i=0;i<width*4;i++) pixels[y*width*4+i]=rows[from+1+i]+(i<4?0:pixels[y*width*4+i-4])
  }
  const source=read('Source/Snazzikopia/SnazStickers.inl').toString()
  const faces=/enum EFace[^{]*\{([^}]*)Friend,/.exec(source)[1].split(',').map(s=>s.trim()).filter(Boolean)
  assert.match(source,/Outfit=Friend\+6, Kart=Outfit\+3, Staff=Kart\+3/)
  const names=/Crew\[\]=\{([^}]*)\}/.exec(source)[1].match(/"[^"]+"/g).map(s=>s.slice(1,-1))
  assert.deepEqual(names,staff().map(a=>a.name),'staff faces are printed in the order of src/staff.js')
  assert.equal(faces.length+6+3+3+names.length,35)
  for(let cell=0;cell<35;cell++) {
    const [x,y]=[cell%5*256,Math.floor(cell/5)*256]
    let covered=0
    for(let v=0;v<256;v+=4) for(let u=0;u<256;u+=4) covered+=alpha(x+u,y+v)>250
    assert.ok(covered/4096>.12 && covered/4096<.8,`cell ${cell} covers ${covered/4096}`)
    for(const [u,v] of [[0,0],[255,0],[0,255],[255,255]]) assert.equal(alpha(x+u,y+v),0,`cell ${cell} has a clear corner`)
  }
  // Same order on both sides.
  const list=/friends=\[([^\]]*)\]/.exec(read('tools/stickers.mjs'))[1]+','
  const order=/\.\.\.\[('hero'[^\]]*?)\.\.\.friends\]/.exec(read('tools/stickers.mjs'))[1]+list
  assert.deepEqual(order.match(/'\w+'/g).map(s=>s.slice(1,-1)),faces.map(f=>f.toLowerCase()))
})
