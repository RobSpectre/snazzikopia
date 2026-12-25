// Finds one character by id and loads only the modules it needs, so a
// half-edited file elsewhere in the cast does not stop this one rendering.
import {existsSync} from 'node:fs'

const source=name=>new URL('../../src/'+name,import.meta.url)
const load=name=>import(source(name))
const mark={x:0,z:0}

const people={
  'hero-snow':async()=>(await load('snazzica.js')).outfits()[0],
  'hero-encore':async()=>(await load('snazzica.js')).outfits()[1],
  'hero-gala':async()=>(await load('snazzica.js')).outfits()[2],
  hero:async()=>(await load('snazzica.js')).snazzica(),
  fleur:async()=>(await load('cats.js')).mammal('fleur','home',0,0),
  molly:async()=>(await load('cats.js')).mammal('molly','home',0,0),
  ada:async()=>(await load('ada.js')).ada('coney',0,0),
  spook:async()=>(await load('pets.js')).snake(),
  obsidian:async()=>(await load('obsidian.js')).obsidian(),
}

async function monsters() {
  const {cast,monster,band}=await load('snazzimon.js')
  return {monster:id=>{
    const stop=Object.keys(cast).find(k=>cast[k][0]===id)
    return stop && monster({id:stop,...mark})
  },band:(stop,wing)=>band({id:stop,stage:{x:0,y:0,z:0}},wing)}
}

// Any of these may export records, arrays, or builders of either. Files that
// nobody has written yet are skipped.
const files=['people.js','props.js','pieces.js','pieces2.js','blocks/keepsakes.js','staff.js','fans.js','cityprops.js','accessories.js','errands.js','shoreprops.js']
async function shelf(file) {
  if(!existsSync(source(file))) return []
  const found=[]
  const collect=(value,name)=>{
    if(typeof value==='function') {
      if(value.length) return
      try { value=value() } catch(e) { console.warn(file,name,e.message); return }
    }
    if(Array.isArray(value)) value.forEach((v,i)=>collect(v,name+i))
    else if(value?.joints) found.push({...value,id:value.id||name,export:name})
    else if(value && typeof value==='object')
      for(const [k,v] of Object.entries(value)) if(v?.joints || typeof v==='function') collect(v,k)
  }
  for(const [name,value] of Object.entries(await load(file))) collect(value,name)
  return found
}
const plain=id=>String(id).toLowerCase().replace(/^(prop|walker)\//,'')

export async function find(id) {
  if(people[id]) return people[id]()
  const wing=/^([a-z0-9]+)-(-?[01])$/.exec(id)
  if(wing) return {...(await monsters()).band(wing[1],Number(wing[2])),id}
  for(const file of files) {
    const hit=(await shelf(file)).find(r=>[r.id,r.mesh,r.export].some(n=>n && plain(n)===plain(id)))
    if(hit) return hit
  }
  const beast=(await monsters()).monster(id)
  if(beast) return beast
  throw Error(`Unknown rig ${id}. Try: ${(await names()).join(' ')}`)
}

export async function names() {
  const all=Object.keys(people)
  try {
    const {cast}=await load('snazzimon.js')
    all.push(...Object.values(cast).map(c=>c[0]))
    for(const stop of ['irving','bowery','townhall','lpr','terminal5','carnegie']) for(const n of [-1,0,1]) all.push(`${stop}-${n}`)
  } catch(e) { console.warn('snazzimon.js:',e.message) }
  for(const file of files) {
    try { all.push(...(await shelf(file)).map(r=>r.id)) } catch(e) { console.warn(file,e.message) }
  }
  return all
}
