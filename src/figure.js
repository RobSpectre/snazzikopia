// Metres. Shape axes are full diameters. Parts are deformed with their rigid
// parent joint in the bind pose, facing +Z with Y pointing up.
//
// The bake sculpts the parts of a joint into one skin (see sculpt/index.js).
// Any part can say how through a last options object, or through style(),
// which applies to every later part until it is changed:
//   skin    group that melts together. null keeps a separate crisp shell
//   k       blend radius in metres
//   cut     carve this shape out of its skin instead of adding it
//   paint   only recolour the skin inside this shape, with a soft `feather`
//   fuzz, rough, detail   surface: 0 vinyl to 1 fur, 0 gloss to 1 matte, and
//           none|fur|knit|denim|leather|metal|gloss
//   clump, flow   height of sculpted fur tufts and the way they are combed
const known=new Set(['skin','k','cut','paint','feather','fuzz','rough','clump','flow','detail'])
export function figure(id,stop,x,z,y=0,yaw=0,unlock=0) {
  const joints=[]
  let joint, look={}
  function check(opts) {
    for(const key in opts) if(!known.has(key))throw Error('Unknown sculpting option '+key)
    return opts
  }
  // Extra fields such as {parent:'head'} travel with the joint.
  function bone(id,x=0,y=0,z=0,extra) {
    joint={id,x,y,z,parts:[],...extra}
    joints.push(joint)
  }
  // Merges into the current style. Pass undefined for a field to drop it and
  // null to go back to the inferred defaults.
  function style(opts) {
    look=opts?{...look,...check(opts)}:{}
    for(const key in look) if(look[key]===undefined)delete look[key]
  }
  bone('core')
  function b(x,y,z,w,h,d,color,glow=false,rz=0,ry=0,shape='oval',opts) {
    joint.parts.push({x,y,z,w,h,d,color,glow,rz,ry,shape,...look,...(opts&&check(opts))})
  }
  function eye(x,y,z,size=.08,color='#191429') {
    b(x,y,z,size,size*1.28,.032,color)
    b(x-.18*size,y+.28*size,z+.017,size*.32,size*.34,.012,'#fff6de',true)
    b(x+.22*size,y-.24*size,z+.016,size*.15,size*.15,.009,'#ffc2df')
  }
  return {bone,b,eye,style,actor:{id,stop,x,y,z,yaw,joints,unlock}}
}
