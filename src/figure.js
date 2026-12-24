// Metres. Shape axes are full diameters. Parts are deformed with their rigid
// parent joint in the bind pose, facing +Z with Y pointing up.
export function figure(id,stop,x,z,y=0,yaw=0,unlock=0) {
  const joints=[]
  let joint
  function bone(id,x=0,y=0,z=0) {
    joint={id,x,y,z,parts:[]}
    joints.push(joint)
  }
  bone('core')
  function b(x,y,z,w,h,d,color,glow=false,rz=0,ry=0,shape='oval') {
    joint.parts.push({x,y,z,w,h,d,color,glow,rz,ry,shape})
  }
  function eye(x,y,z,size=.08,color='#191429') {
    b(x,y,z,size,size*1.28,.032,color)
    b(x-.18*size,y+.28*size,z+.017,size*.32,size*.34,.012,'#fff6de',true)
    b(x+.22*size,y-.24*size,z+.016,size*.15,size*.15,.009,'#ffc2df')
  }
  return {bone,b,eye,actor:{id,stop,x,y,z,yaw,joints,unlock}}
}
