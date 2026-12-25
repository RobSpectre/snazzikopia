import {cloth,denim,flesh,metal,shade,sides,tailor,tresses,wool} from './tailor.js'

// Rob, player two. A lamp-post with a hug: a goblin's green hat with horns, a
// big beard and a shirt full of pumpkins. He is taller than the neighbours, so
// each joint is made on the shared bench and scaled about its own pivot.
export function rob() {
  const kit=tailor('rob','Rob','')
  const {b,bone,wear,frame,lathe,tube,ring,strand,leg,arm}=kit
  const skin='#f2a67c', beard='#4b352e', dark='#33231f', grey='#978c84', ash='#6d5c53'
  const lime='#86dc23', leaf='#64b414', thread='#141018', night='#1a1d2e', mint='#44dfbc', ice='#81e8ff', rose='#f03a69', steel='#c3d5e3'
  const ember='#ef4b1b', flame='#ff8a1f'
  // One pumpkin, printed flat on the cloth. Every one of them has a grin of
  // its own, so none of them is a stamp.
  const print={paint:true,feather:.0022}
  const pumpkin=(x,y,z,r,{turn=0,tilt=0,grin=0}={})=>{
    const c=Math.cos(turn), k=Math.sin(turn), u=Math.cos(tilt), v=Math.sin(tilt)
    const dab=(i,j,w,h,color,rz=0,shape='oval')=>{
      const a=i*u-j*v, e=i*v+j*u
      b(x+a*r*c,y+e*r,z-a*r*k,w*r,h*r,.13,color,false,tilt+rz,turn,shape,print)
    }
    dab(.1,1.02,.24,.5,ember,-.4)
    dab(0,0,2.1,1.72,ember)
    dab(-.2,.08,1.1,1.42,flame)
    dab(.52,.05,.5,1.2,flame)
    dab(-.45,.26,.5,.3,thread,-.5,'soft')
    dab(.42,.28,.5,.3,thread,.5,'soft')
    dab(0,-.32,1.2,.2,thread,grin*.12,'soft')
    for(const [i,q] of [-.5,-.18,.16,.48].entries())dab(q,-.3+(i%2?.14:-.14),.2,.32,thread,(i%2?.35:-.35)+grin*.2,'soft')
  }

  bone('body')
  // A camp shirt worn loose over the jeans, open at the neck.
  wear({...cloth,skin:'shirt',rough:.7,k:.02},()=>{
    lathe([[.635,.5,.375,.004],[.7,.505,.385,.008],[.78,.52,.395,.012],[.86,.535,.4,.012],[.94,.565,.4,.01],[1.02,.6,.385,.004],[1.09,.555,.335],[1.14,.4,.285],[1.17,.27,.235]],night)
    // Two soft folds where it hangs.
    for(const s of sides)b(.19*s,.7,.1,.03,.16,.13,night,false,-.12*s)
    const grins=[[-.15,.985,.19,.082,.32,-.3],[.155,.955,.185,.084,-.32,.22],[-.09,.815,.215,.08,.15,.22],[.16,.765,.18,.078,-.4,-.25],[-.155,.69,.18,.07,.4,.14],
      [.262,.93,.03,.07,-1.35,.1],[-.262,.86,.03,.072,1.35,-.2],[.255,.74,.0,.066,-1.57,.3],[-.262,.7,-.05,.062,1.6,.1]]
    for(const [i,[x,y,z,r,turn,tilt]] of grins.entries())pumpkin(x,y,z,r,{turn:-turn,tilt,grin:i%3-1})
    const backs=[[.0,.99,-.19,.086,0,.2],[-.165,.87,-.17,.08,.45,-.25],[.16,.84,-.17,.08,-.45,.2],[0,.765,-.19,.08,0,-.2]]
    for(const [i,[x,y,z,r,turn,tilt]] of backs.entries())pumpkin(x,y,z,r,{turn:Math.PI+turn,tilt,grin:i%3-1})
    // The button band.
    b(0,.86,.215,.012,.46,.1,shade(night,.5),false,0,0,'soft',{paint:true,feather:.003})
  })
  wear({...cloth,skin:'hem',rough:.7},()=>ring(.637,.5,.375,.014,night,{z:.004}))
  // The neck of it, then a collar that lies flat to either side.
  wear({...flesh,skin:'chest',k:.02},()=>{b(0,1.1,.112,.16,.15,.12,skin);b(0,1.03,.165,.075,.1,.06,skin)})
  wear({...cloth,skin:'collar',rough:.7,k:.01},()=>{
    ring(1.142,.36,.3,.03,night,{z:-.005,from:.55,to:2*Math.PI-.55})
    for(const s of sides) {
      strand([.095*s,1.155,.12],[.03*s,1.005,.212],.085,.032,night)
      strand([.115*s,1.15,.11],[.185*s,1.045,.182],.095,.032,night)
      pumpkin(.12*s,1.085,.19,.034,{turn:.4*s,tilt:-.4*s,grin:s})
    }
  })
  wear({...metal,rough:.25},()=>{for(const [y,z] of [[.94,.214],[.85,.219],[.76,.217],[.67,.206]])b(.004,y,z,.03,.03,.02,steel)})
  wear({...denim,skin:'seat',k:.03},()=>lathe([[.58,.37,.29],[.64,.41,.32],[.7,.4,.3]],'#3f5488'))
  // Two ticket stubs nobody was meant to notice.
  wear({...cloth,rough:.7,skin:'stub1'},()=>b(.11,.605,-.165,.06,.1,.012,'#ffc45c',false,-.18,0,'soft'))
  wear({...cloth,rough:.7,skin:'stub2'},()=>b(.14,.595,-.172,.06,.1,.012,rose,false,.12,0,'soft'))
  kit.neck(skin,.1)

  bone('head',0,1.23)
  let face
  frame(1.3,0,1.23-1.3*1.08,()=>{
    face=kit.face({skin,blush:'#e77d64',iris:'#1987c4',glint:ice,eye:1.06,tall:.118,drop:.01,gap:.088,jaw:1.04,cheek:1.05,chin:1.2,nose:1.08,
      hood:.19,lash:'#2c1820',wrinkle:1,stroke:{y:1.408,color:'#5a3540',lift:.0108},
      mouth:{y:1.226,w:.148,h:.047,z:.182,lean:.08,half:{}}})
    // No bare skin shows between the lips, the moustache and the beard.
    wear({...tresses,skin:'face'},()=>b(0,1.205,.19,.225,.085,.14,beard,false,0,0,'oval',{paint:true,feather:.004}))
    // One piece of beard from ear to ear, up around the mouth, then pointed
    // clumps that comb down and forward, longest at the chin. Winter came to
    // the middle of it first.
    wear({...tresses,skin:'beard',rough:.7,fuzz:.4,k:.026,clump:0},()=>{
      tube([[-.196,1.45,.05,.019],[-.2,1.36,.05,.026],[-.2,1.28,.055,.038],[-.184,1.2,.08,.05],[-.135,1.142,.118,.056],[-.068,1.105,.148,.058],[0,1.095,.158,.06],
        [.068,1.105,.148,.058],[.135,1.142,.118,.056],[.184,1.2,.08,.05],[.2,1.28,.055,.038],[.2,1.36,.05,.026],[.196,1.45,.05,.019]],beard)
      tube([[-.135,1.19,.118,.026],[-.08,1.168,.152,.027],[0,1.158,.168,.027],[.08,1.168,.152,.027],[.135,1.19,.118,.026]],beard)
      const clumps=[[[.036,1.13,.168],[.022,.985,.19],.1],[[.1,1.145,.142],[.084,1.01,.162],.096],[[.158,1.185,.1],[.158,1.055,.118],.09],[[.194,1.25,.055],[.218,1.12,.066],.076]]
      for(const s of sides)for(const [i,[p,q,h]] of clumps.entries()) {
        const root=[p[0]*s,p[1],p[2]], tip=[q[0]*s+(s>0?.004:0),q[1]-(s>0&&i===0?.008:0),q[2]]
        strand(root,tip,h,h*.85,beard)
        // Silver on the face of every clump, less of it by the ears.
        for(const [t,w,c] of [[.12,.026,ash],[.42,.04,i<2?grey:ash],[.74,.034,i<2?grey:ash]]) {
          const at=root.map((v,k)=>v+(tip[k]-v)*t)
          b(at[0]+.016*s*(1-t),at[1],at[2]+.045,w,.085,.09,c,false,-.12*s,0,'oval',{paint:true,feather:.012})
        }
        strand([root[0]+.03*s,root[1]-.015,root[2]+.02],[tip[0]+.022*s,tip[1]+.05,tip[2]+.014],.03,.03,i<2?grey:ash)
      }
      for(const s of sides)for(const [x,y,z] of [[.05,1.12,.215],[.115,1.15,.185],[.17,1.2,.135],[.19,1.25,.105]])
        b(x*s,y,z,.026,.075,.08,ash,false,-.3*s,0,'oval',{paint:true,feather:.011})
    })
    wear({...tresses,skin:'tash',rough:.7,k:.012,clump:0},()=>{for(const s of sides)
      tube([[.004*s,1.247,.2,.016],[.04*s,1.247,.195,.02],[.08*s,1.234,.174,.018],[.108*s,1.207,.15,.017],[.122*s,1.178,.13,.016]],beard)})
    // What little hair shows is cut short below the hat.
    wear({...tresses,skin:'hair',clump:.004},()=>{
      b(0,1.38,-.07,.44,.3,.32,dark)
      for(const s of sides)b(.193*s,1.42,-.005,.05,.1,.15,dark)
      b(0,1.26,-.105,.35,.2,.2,dark)
      b(0,1.18,-.085,.27,.13,.15,dark)
    })
    // The goblin hat. Close to the head, knitted in one very loud colour.
    const dome=[[1.47,.228,.218,-.012,0],[1.54,.232,.222,-.014,0],[1.6,.215,.207,-.018,0],[1.65,.174,.17,-.024,0],[1.684,.112,.112,-.03,0],[1.698,.045,.047,-.034,0]]
    wear({...wool,skin:'beanie',k:.012},()=>{
      lathe(dome.map(([y,w,d,z,x])=>[y,2*w,2*d,z,x]),lime)
      for(let i=0;i<14;i++) {
        const a=(i+.5)*Math.PI/7
        tube(dome.map(([y,w,d,z,x],k)=>[x+Math.sin(a)*(w-.011),y,z+Math.cos(a)*(d-.011),k>4?.01:k>3?.016:.022]),lime,.018)
      }
    })
    wear({...wool,skin:'cuff',k:.012},()=>{
      lathe([[1.452,.462,.44,-.012],[1.475,.482,.46,-.012],[1.52,.486,.464,-.012],[1.55,.474,.452,-.012]],lime)
      // Stitching like the name of a very loud band. Nobody has ever been
      // able to read it, and that is how you know they are good.
      const ink=(a,y,w,h,rz)=>b(.243*Math.sin(a),y,-.012+.232*Math.cos(a),w,h,.05,thread,false,rz,a,'soft',{paint:true,feather:.0016})
      for(let i=0;i<13;i++) {
        const a=(i-6)*.125, edge=Math.abs(i-6)/6
        ink(a,1.503+.006*edge,.0125,.05+.03*edge*(i%2?.6:1),(i%2?.34:-.3)*(i<6?1:-1))
        ink(a+.05,1.505+(i%3-1)*.013,.034,.011,i%2?.5:-.45)
      }
      ink(-.42,1.481,.13,.008,.04)
      ink(.42,1.481,.13,.008,-.04)
    })
    // Horns or ears. The label did not say.
    for(const s of sides)wear({...wool,skin:'horn'+s,k:.014},()=>{
      tube([[.2*s,1.505,-.012,.05],[.258*s,1.503,-.01,.05],[.308*s,1.532,-.004,.044],[.338*s,1.588,.002,.034],[.348*s,1.65,.006,.023],[.342*s,1.703,.006,.012]],lime)
      const seam=[[.262,1.514],[.3,1.54],[.325,1.588],[.336,1.64]]
      for(const [i,[x,y]] of seam.slice(0,-1).entries()) {
        const [u,v]=seam[i+1]
        b((x+u)/2*s,(y+v)/2,.036,Math.hypot(u-x,v-y)*1.25,.0085,.07,thread,false,Math.atan2(v-y,(u-x)*s),0,'soft',{paint:true,feather:.0016})
      }
      b(.3*s,1.5,-.05,.1,.05,.05,leaf,false,.5*s,0,'oval',{paint:true,feather:.03})
    })
    kit.lids(face,[0,1.08])
  })

  for(const s of sides) {
    bone(s<0?'legL':'legR',.15*s,.66)
    frame(1.32,.0114*s,0,()=>leg(s,{color:'#3f5488',thigh:.165,knee:.128,calf:.13,hem:.118,patch:s<0?mint:undefined,
      boots:{color:'#3a2f3d',sole:'#1d1722',shaft:.19,cuff:'#231a2e',lace:lime,trim:'#ffb951',fat:1.04}}))
    bone(s<0?'armL':'armR',.32*s,1.09)
    frame(1.17,(.32-.27*1.17)*s,1.09-.98*1.17,()=>{
      arm(s,{color:night,look:{...cloth,rough:.7},hand:skin,bare:.17,grip:1.15,wide:1.12,wrist:.058,
        sleeve:()=>{
          pumpkin(.3*s,.93,.075,.052,{turn:.35*s,tilt:-.25*s,grin:s})
          pumpkin(.355*s,.885,-.005,.05,{turn:Math.PI/2*s,tilt:.2,grin:-s})
          pumpkin(.29*s,.9,-.085,.05,{turn:Math.PI-.3*s,tilt:.25*s})
        }})
    })
  }
  return kit.actor
}
