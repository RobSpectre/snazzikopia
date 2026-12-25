// What the staff share: eyes, grins and sleeves that find the surface of
// whatever animal they are given. The bench itself is tailor.js.
import {surface} from '../surface.js'
import {cloth,fine,flesh,mix,sides,tailor} from './tailor.js'

export const budget=5200
export function hire(id,name) {
  const kit=tailor(id,name,''), {b,bone,wear,tube,eye,actor}=kit
  actor.budget=budget
  const probe=skin=>surface(actor.joints.at(-1).parts,skin)
  // The height of a skin seen from the front, so nothing floats or drowns.
  const front=(skin='face')=>{const at=probe(skin); return (x,y)=>at([x,y,0],[0,0,1]).p[2]}

  // Two round dark eyes with a lit crescent. The lash is a soft arch, higher
  // over the nose than over the ear, which is what makes a face look kind.
  function eyes({x,y,w=.15,h=.17,iris,ray,turn=.25,skin='face',sink=.012,out,lash='#2a2138',lid,arch=1,line=.0105,brow,browY=.03,browR=.013,browLift=.02,browLong=1}) {
    const at=front(skin), z=out??at(x,y)-sink, marks=[]
    for(const s of sides) {
      eye(x*s,y,z,w,h,iris,ray,turn*s)
      const c=Math.cos(turn), k=Math.sin(turn)*s
      const on=(u,v,t)=>[x*s+(u*c*s+t*k)*w,y+v*h,z+(t*c-u*s*k)*w]
      if(line)wear({...fine,skin:'eye lash'+s,rough:.5},()=>tube([[-.42,.33,.13,.7],[-.2,.5,.17,.9],[.1,.52,.18,1.15],[.4,.37,.15,1.25],[.6,.3,.04,.6]]
        .map(([u,v,t,r])=>[...on(u,v*arch,t),line*r]),lash,.013))
      if(brow) {
        const top=y+h/2+browY
        const seat=(px,py)=>[px*s,py,at(px,py)+browR*.3]
        wear({skin:'brow'+s,detail:'fur',fuzz:.5,rough:.8,k:.006,clump:0},()=>tube([
          [...seat(x-.055*browLong,top+browLift),browR],[...seat(x-.005,top+browLift*.9+.006),browR*1.15],[...seat(x+.05*browLong,top-.004),browR*.7]],brow,.016))
      }
      marks.push({s,on,z})
    }
    return {x,y,z,w,h,turn,lash,lid:lid||'#6b5a55'}
  }
  function lids(face,pivot=1.08) {
    bone('lids',0,pivot,0,{parent:'head'})
    for(const s of sides) {
      const {x,y,z,w,h,turn}=face, c=Math.cos(turn), k=Math.sin(turn)*s
      wear({...flesh,skin:'lid'+s},()=>b(x*s,y,z+.004,w*1.08,h*1.05,w*.66,face.lid,false,0,turn*s))
      wear({skin:null,detail:'none',rough:.6},()=>tube([-.45,-.2,.05,.3,.5].map((u,i)=>{
        const t=.36*Math.sqrt(Math.max(0,1-(u/.62)**2))
        return [x*s+(u*c*s+t*k)*w,y+(-.02-.7*u*u)*h,z+(t*c-u*s*k)*w+.006,i===0||i===4?.004:.0075]
      }),face.lash,.016))
    }
  }
  // An open smile, fat in the middle, with teeth and a tongue laid along it.
  function grin({x=0,y,w=.15,h=.05,lean=.03,rise=.02,skin='face',teeth='#fff2dc',tongue='#ef6f7f',deep='#541c30',corner='#3a2433',out=.006,shut=false}) {
    const at=front(skin)
    const curve=(up,fat,lift,color,span)=>tube([-1,-.8,-.4,0,.4,.8,1].map(u=>{
      const r=Math.max(.0055,h*fat*Math.sqrt(1-.98*u*u)), px=u*span*w/2, py=y+rise*u*u+lean*px+h*up*Math.sqrt(1-.9*u*u)
      return [x+px,py,at(x+px,py)+lift+out-r,r]
    }),color,.012)
    wear({...fine,skin:'eye mouth',rough:.5},()=>{
      if(shut)tube([-1,-.5,0,.5,1].map(u=>{const px=u*w/2, py=y+rise*u*u+lean*px; return [x+px,py,at(x+px,py)+.001,Math.abs(u)===1?.006:.0085]}),corner,.013)
      else {
        curve(-.12,.55,.0025,deep,1)
        if(teeth)curve(.2,.22,.006,teeth,.8)
        b(x,y-h*.62,at(x,y-h*.5),w*.52,h*.62,.12,tongue,false,lean,0,'oval',{paint:true,feather:.002})
      }
      for(const s of sides)tube([[.96,0],[1.08,.35],[1.14,.8]].map(([u,v],i)=>{
        const px=u*s*w/2, py=y+rise+lean*px+v*.026
        return [x+px,py,at(x+px,py)+.001,i===1?.0072:.0055]
      }),corner,.013)
    })
  }
  const blush=(x,y,w,color,skin='face',h=w*.62)=>{const at=front(skin); wear({skin},()=>{for(const s of sides)b(x*s,y,at(x,y),w,h,.09,color,false,0,0,'oval',{paint:true,feather:.03})})}

  // An arm that bends where it is told to, and the hand at the end of it.
  function sleeve(s,{color,look=cloth,elbow:[ex,ey,ez],wrist:[wx,wy,wz],r=.066,wrap=.8,from=[.2,1.0,-.004],cuff,cuffLook=look,cuffR=1.2,hand,glove=false,reach=1,grip=1.05,drop=.03,past=.055,garter}) {
    const e=[ex*s,ey,ez], w=[wx*s,wy,wz], d=[w[0]-e[0],w[1]-e[1],w[2]-e[2]], l=Math.hypot(...d), way=d.map(v=>v/l)
    wear({...look,skin:'sleeve',k:.018},()=>tube([[from[0]*s,from[1],from[2],r*.8],[(from[0]+.055)*s,from[1]-.035,from[2],r*1.08],
      [(from[0]+.055+ex)/2*s,(from[1]-.03+ey)/2,(from[2]+ez)/2,r*1.1],[...e,r],[(e[0]+w[0])/2,(e[1]+w[1])/2,(e[2]+w[2])/2,r*.95],[...w,r*wrap]],color,.018))
    if(garter)wear({...cloth,skin:'garter',rough:.4},()=>tube([-.018,.018].map((t,i)=>{
      const m=[(from[0]+.055+ex)/2*s,(from[1]-.03+ey)/2,(from[2]+ez)/2], q=[(ex-from[0]-.055)*s,ey-from[1]+.035,ez-from[2]], n=Math.hypot(...q)
      return [...m.map((v,j)=>v+q[j]/n*t),r*1.24+.0002*i]
    }),garter,.02))
    if(cuff)wear({...cuffLook,skin:'cuff'},()=>tube([-.026,.014].map((t,i)=>[...w.map((v,j)=>v+way[j]*t),r*wrap*cuffR-.0004*i]),cuff,.02))
    const at=[w[0]+way[0]*past,w[1]+way[1]*past-drop*0,w[2]+way[2]*past]
    if(hand)kit.fist(s,at,hand,glove,reach,grip)
    return at
  }
  return {...kit,front,probe,eyes,lids,grin,blush,sleeve,actor}
}
export {mix}
