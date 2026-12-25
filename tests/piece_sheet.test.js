import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {createHash} from 'node:crypto'
import {inflateSync} from 'node:zlib'

const read=path=>readFileSync(new URL('../'+path,import.meta.url))
const city=JSON.parse(read('Content/Data/City.json'))
const listed=[...city.blocks,...city.kits],Cell=144
// The open tin and the wet paint come last. SnazShelfHUD.inl counts on both.
const printed=[...listed,{id:'paint-tin'},{id:'paint-wet'}]

// The purse picks a picture by position, so a sheet from another bake would
// put one piece's name under another piece's picture.
test('Pieces.png has one picture for every piece and kit, in the order of City.json',()=>{
  const file=read('Content/Data/Art/Pieces.png'),chunks={}
  for(let at=8;at<file.length;at+=file.readUInt32BE(at)+12) {
    const type=file.toString('latin1',at+4,at+8)
    ;(chunks[type]||=[]).push(file.subarray(at+8,at+8+file.readUInt32BE(at)))
  }
  const [width,height]=[file.readUInt32BE(16),file.readUInt32BE(20)]
  const order=chunks.tEXt?.map(b=>b.toString('latin1').split('\0')).find(([key])=>key==='Order')?.[1]
  assert.equal(order,createHash('sha1').update(listed.map(b=>b.id).join(' ')).digest('hex'),'run node tools/pieces.mjs after the bake')
  assert.deepEqual([width,height,file[24],file[25]],[16*Cell,Math.ceil(printed.length/16)*Cell,8,6])
  const rows=inflateSync(Buffer.concat(chunks.IDAT)),pixels=Buffer.alloc(width*height*4)
  for(let y=0;y<height;y++) {
    const from=y*(width*4+1)
    assert.equal(rows[from],1,'tools/look/image.mjs writes left-filtered rows')
    for(let i=0;i<width*4;i++) pixels[y*width*4+i]=rows[from+1+i]+(i<4?0:pixels[y*width*4+i-4])
  }
  for(const [n,{id}] of printed.entries()) {
    const [x,y]=[n%16*Cell,Math.floor(n/16)*Cell],alpha=(u,v)=>pixels[((y+v)*width+x+u)*4+3]
    let covered=0,rim=0
    for(let v=0;v<Cell;v++) for(let u=0;u<Cell;u++) covered+=alpha(u,v)>127
    for(let u=0;u<Cell;u++) rim=Math.max(rim,alpha(u,0),alpha(u,Cell-1),alpha(0,u),alpha(Cell-1,u))
    assert.ok(covered/Cell**2>.05 && covered/Cell**2<.85,`${id} covers ${covered/Cell**2}`)
    assert.ok(rim<8,`${id} touches the edge of its cell`)
  }
})

test('every shelf of the purse is listed, and fits on one page',()=>{
  const source=read('Source/Snazzikopia/SnazShelf.cpp').toString()
  const order=[.../Order\[\]=\{([^}]*)\}/.exec(source)[1].matchAll(/TEXT\("([^"]*)"\)/g)].map(m=>m[1])
  const shelves=new Set(city.blocks.map(b=>b.category))
  for(const shelf of shelves) {
    assert.ok(order.includes(shelf),`${shelf} has a place in SnazShelf.cpp`)
    const count=city.blocks.filter(b=>b.category===shelf).length
    if(shelf!=='Letters') assert.ok(count<=15,`${shelf} holds ${count}, a page holds 15`)
  }
  // The little picture in front of each shelf is one of its own.
  const covers=read('Source/Snazzikopia/SnazShelfHUD.inl').toString().match(/Covers\[\]\[2\]=\{([\s\S]*?)\};/)[1]
  for(const [,shelf,id] of covers.matchAll(/\{TEXT\("([^"]*)"\),TEXT\("([^"]*)"\)\}/g))
    if(shelves.has(shelf)) assert.equal(city.blocks.find(b=>b.id===id)?.category,shelf,`${id} stands for ${shelf}`)
})
