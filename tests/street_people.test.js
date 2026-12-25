import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { bounds, placed } from '../src/props.js'

const read = path => readFileSync(new URL('../'+path, import.meta.url), 'utf8')
const city = JSON.parse(read('Content/Data/City.json'))
const native = name => read('Source/Snazzikopia/SnazStreet'+name+'.h')
function rows(file, table, columns) {
  const body = native(file).split(table+'[] =')[1].split('};')[0]
  return body.split('\n').filter(line => line.includes('{{')).map(line => {
    const row = line.split('//')[0].match(/-?(?:\d*\.)?\d+/g).map(Number)
    assert.equal(row.length, columns, line)
    return row
  })
}
const walks = rows('PeopleRoutes','Walks',9)
const poles = rows('Map','Stops',4).map(row=>row.slice(2))
const lanes = rows('Map','Lanes',5)

// Check entire segments, including the space occupied by the coat and bags.
// The native data is north/east/up in cm. Routes use east/south in metres.
function footprint([n,e,u,l,w,h,color,glow,yaw=0,tilt=0]) {
  const c=Math.abs(Math.cos(tilt)), s=Math.abs(Math.sin(tilt))
  const halfHeight=(s*w+c*h)/2
  if (u+halfHeight<=5 || u-halfHeight>=193) return
  const across=c*w+s*h, a=Math.abs(Math.cos(yaw)), b=Math.abs(Math.sin(yaw))
  return [e/100,-n/100,(b*l+a*across)/200,(a*l+b*across)/200]
}
// Sculpted props are placed whole. Measure the parts they were modelled from.
const furniture = (city.props||[]).flatMap(({mesh,pos:[n,e,u],yaw,scale})=>
  placed({mesh,x:e/100,y:u/100,z:-n/100,ry:yaw,scale})).map(bounds)
const obstacles = city.regions.filter(r=>!r.sky&&!r.group).flatMap(r=>r.parts)
  .concat(city.solids,furniture.map(p=>[-100*p.z,100*p.x,100*p.y,100*p.d,100*p.w,100*p.h]))
  .map(footprint).filter(Boolean)
const actors = city.places.concat(city.rigs).map(({pos:[n,e]})=>[e/100,-n/100])

function hits([x,z], [xx,zz], [cx,cz,rx,rz], radius) {
  let from=0, to=1
  const dx=xx-x, dz=zz-z
  rx+=radius
  rz+=radius
  if (Math.max(x,xx)<cx-rx || Math.min(x,xx)>cx+rx ||
      Math.max(z,zz)<cz-rz || Math.min(z,zz)>cz+rz) return false
  for (const [d,offset,r] of [[dx,cx-x,rx],[dz,cz-z,rz]]) {
    if (!d) continue
    from=Math.max(from,offset/d-r/Math.abs(d))
    to=Math.min(to,offset/d+r/Math.abs(d))
  }
  return from<=to
}

function distance([x,z], [xx,zz], [px,pz]) {
  const dx=xx-x, dz=zz-z
  const t=Math.max(0, Math.min(1, ((px-x)*dx+(pz-z)*dz)/(dx*dx+dz*dz)))
  return Math.hypot(px-x-dx*t,pz-z-dz*t)
}

test('Each walker stays on dry pavement, clear of signs, props, encounters and storefronts',()=>{
  assert.ok(walks.length>=24)
  for (const [i,[x,z,u,v,p,q,look,pace,wait]] of walks.entries()) {
    assert.ok(look>=0 && look<12 && pace>0 && wait>=0)
    for(const [a,b] of [[[x,z],[u,v]],[[u,v],[p,q]]]) {
      const tag='route '+i+' '+a+' to '+b
      assert.ok(Math.hypot(a[0]-b[0],a[1]-b[1])>.6, tag)
      assert.ok(city.land.some(([n,e,nn,ee])=>[a,b].every(([east,south])=>
        -south*100>n+45 && -south*100<nn-45 && east*100>e+45 && east*100<ee-45)),tag+' shore')
      const hit=obstacles.find(box=>hits(a,b,box,.48))
      assert.ok(!hit,tag+' prop '+hit)
      for (const point of actors) assert.ok(distance(a,b,point)>2,tag+' actor '+point)
      for (const point of poles) assert.ok(distance(a,b,point)>.67,tag+' pole '+point)
      for (const point of [[6.15,2.1],[-33,-22],[-27,36.6]]) {
        assert.ok(!hits(a,b,[...point,1.55,1],.55),tag+' shop')
      }
    }
  }
})

test('Footpaths are separated from one another and traffic; every stop has a waiting commuter',()=>{
  const segments=walks.flatMap(([x,z,u,v,p,q],i)=>[
    {i,a:[x,z],b:[u,v]}, {i,a:[u,v],b:[p,q]}
  ])
  const apart = (a,b,c,d,r,tag)=>{
    assert.ok(Math.min(distance(a,b,c),distance(a,b,d),distance(c,d,a),distance(c,d,b))>r,tag)
    const cross=([x,z],[u,v],[p,q])=>(u-x)*(q-z)-(v-z)*(p-x)
    assert.ok(cross(a,b,c)*cross(a,b,d)>=0 || cross(c,d,a)*cross(c,d,b)>=0,tag)
  }
  for(const {i,a,b} of segments) {
    for(const {i:j,a:c,b:d} of segments) if(i<j) apart(a,b,c,d,1,'routes '+i+' and '+j)
    for(const [x,z,u,v,offset] of lanes) {
      apart(a,b,[x,z],[u,v],offset+1.35,'route '+i+' near lane '+[x,z,u,v])
    }
  }
  for(const [x,z] of poles) {
    assert.ok(walks.some(([,,u,v,,,,,wait])=>wait>3 && Math.hypot(u-x,v-z)<2.5),'no queue near '+[x,z])
  }
})
