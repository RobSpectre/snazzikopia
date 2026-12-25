import {figure} from '../figure.js'
import {gaze,lock} from '../creature.js'
import {sweep} from '../sweep.js'
import {surface} from '../surface.js'

// A bench of sculpting tools shared by the people on the street and Rob.
// Metres, facing +Z. +X is the wearer's own left, where props are carried.
// Everything is laid out for a head pivot at 1.08, shoulders at (.27,.98)
// and hips at (.105,.5). `frame` moves the bench for somebody taller.
export const wool={detail:'knit',fuzz:.55,rough:.92,k:.012}
export const cloth={detail:'none',fuzz:.3,rough:.88,k:.012}
export const denim={detail:'denim',fuzz:.2,rough:.85,k:.01}
export const leather={detail:'leather',fuzz:0,rough:.45,k:.009}
export const nylon={detail:'none',fuzz:.05,rough:.5,k:.01}
export const flesh={detail:'none',fuzz:.15,rough:.65,k:.03}
export const tresses={detail:'fur',fuzz:.25,rough:.45,k:.014,clump:.006}
export const fur={detail:'fur',fuzz:1,rough:.9,k:.026,clump:.009}
export const metal={skin:null,detail:'metal',fuzz:0,rough:.25}
export const enamel={skin:null,detail:'gloss',fuzz:0,rough:.16}
// Lashes and mouths. Skins named `eye ...` are sculpted finer and blend by a
// hair, which costs far fewer triangles than a string of crisp beads.
export const fine={detail:'none',fuzz:0,k:.0015}
export const sides=[-1,1]
export const ink='#2a2138'

const channel=(c,i)=>parseInt(c.slice(1+2*i,3+2*i),16)
export const mix=(a,c,t)=>'#'+[0,1,2].map(i=>Math.round(channel(a,i)+(channel(c,i)-channel(a,i))*t).toString(16).padStart(2,'0')).join('')
export const shade=(c,t=.3)=>mix(c,'#2a1c3c',t)
export const tint=(c,t=.3)=>mix(c,'#fff2dc',t)

// Catmull-Rom through rows of numbers, `step` apart along `length`.
function flow(rows,step,length) {
  const out=[]
  for(let i=0;i<rows.length-1;i++) {
    const [a,p,q,d]=[-1,0,1,2].map(k=>rows[Math.max(0,Math.min(rows.length-1,i+k))])
    const n=Math.max(1,Math.ceil(length(p,q)/step))
    for(let k=0;k<n;k++) {
      const t=k/n
      out.push(p.map((v,j)=>.5*(2*v+(q[j]-a[j])*t+(2*a[j]-5*v+4*q[j]-d[j])*t*t+(3*v-3*q[j]+d[j]-a[j])*t*t*t)))
    }
  }
  return [...out,rows.at(-1).slice()]
}

export function tailor(id,name,line) {
  const rig=figure(id,'street',0,0)
  Object.assign(rig.actor,{name,line})
  let now={}, place={s:1,x:0,y:0}
  function style(look) {
    rig.style(null)
    const {s}=place, scaled={...look}
    for(const key of ['k','clump','feather']) if(scaled[key])scaled[key]*=s
    rig.style(scaled)
  }
  // Everything made inside `make` is cut from this material.
  function wear(look,make) {
    const was=now
    style(now={...now,...look})
    make()
    style(now=was)
  }
  function frame(s,x,y,make) {
    const was=place
    place={s,x,y}
    style(now)
    make()
    place=was
    style(now)
  }
  const b=(x,y,z,w,h,d,color,glow=false,rz=0,ry=0,shape='oval',opts)=>{
    const {s}=place
    rig.b(x*s+place.x,y*s+place.y,z*s,w*s,h*s,d*s,color,glow,rz,ry,shape,opts)
  }
  const bone=(id,x,y,z=0,extra)=>rig.bone(id,x,y,z,extra)
  const hue=(color,t)=>typeof color==='function'?color(t):color

  // A garment turned on a wheel. Rows are [y,width,depth,z,x] going up.
  function lathe(rows,color,step=.011) {
    const full=rows.map(([y,w,d,z=0,x=0])=>[y,w,d,z,x]), low=full[0][0], tall=full.at(-1)[0]-low
    const rings=flow(full,step,(p,q)=>Math.abs(q[0]-p[0])+.4*Math.abs(q[1]-p[1]))
    for(const [i,[y,w,d,z,x]] of rings.entries()) {
      const span=Math.max(Math.abs((rings[i+1]||rings[i])[0]-y),Math.abs(y-(rings[i-1]||rings[i])[0]),.004)
      b(x,y,z,span*1.25,Math.max(.01,w),Math.max(.01,d),hue(color,(y-low)/tall),false,Math.PI/2,0,'tube')
    }
  }
  // A tapering tube through [x,y,z,radius], sampled finely enough to melt.
  function tube(points,color,step=.014) {
    const rows=flow(points,step,(p,q)=>Math.hypot(q[0]-p[0],q[1]-p[1],q[2]-p[2]))
    sweep(b,rows.map(([x,y,z,r],i)=>[x,y,z,Math.max(.002,r),hue(color,i/(rows.length-1))]))
  }
  // A rolled hem, a collar or a strap that closes on itself.
  function ring(y,w,d,r,color,{x=0,z=0,tilt=0,roll=0,wave=0,waves=6,from=0,to=2*Math.PI,step=.024}={}) {
    const n=Math.max(10,Math.ceil((to-from)*(w+d)/4/step)), points=[]
    for(let i=0;i<=n;i++) {
      const a=from+(to-from)*i/n, u=Math.sin(a), v=Math.cos(a), swell=1+wave*Math.cos(waves*a)
      points.push([x+u*w/2*swell,y+tilt*v*d/2+roll*u*w/2,z+v*d/2*swell,r])
    }
    sweep(b,points.map(p=>[...p,hue(color,0)]))
  }
  const strand=(from,to,h,d,color)=>lock(b,from,to,h,d,color)

  // ---- anatomy
  // Boots with a sole that has thickness, a heel and a little toe spring.
  function boot(s,{color='#3f303a',sole=shade(color,.4),shaft=.21,cuff,lace,long=1,fat=1,trim}={}) {
    const x=.105*s
    wear({...leather,skin:'sole'},()=>{
      b(x,.026,.03*long,.108*fat,.052,.17*long,sole,false,0,0,'soft')
      b(x,.027,-.045,.106*fat,.054,.09,sole,false,0,0,'soft')
      b(x,.036,.106*long,.122*fat,.072,.16*long,sole)
    })
    wear({...leather,skin:'boot',k:.024},()=>{
      b(x,.07,.115*long,.124*fat,.096,.14,color)
      b(x,.086,.05*long,.112*fat,.1,.16,color)
      b(x,.09,-.022,.11*fat,.13,.13,color)
      if(shaft>.1)lathe([[.07,.11*fat,.13,-.012,x],[.13,.1*fat,.114,-.016,x],[shaft,.124*fat,.132,-.012,x]],color)
      b(x,.075,.112*long,.125*fat,.014,.16,shade(color,.3),false,0,0,'oval',{paint:true})
    })
    if(cuff)wear({...wool,skin:'cuff'},()=>ring(shaft,.122*fat,.13,.02,cuff,{x,z:-.012,step:.02}))
    if(lace)wear({...enamel,rough:.6},()=>{
      for(let i=0;i<3;i++)b(x,.115+.032*i,.062-.018*i,.066,.011,.02,lace,false,(i%2?.22:-.22)*s,0,'soft')
    })
    if(trim)wear({...leather,skin:'trim'},()=>b(x,.05,.055*long,.126*fat,.013,.23*long,trim,false,0,0,'soft'))
  }
  // A leg with a thigh, a knee and a calf. `fold` breaks the cloth at the shin.
  function leg(s,{color,look=denim,thigh=.17,knee=.128,calf=.134,hem=.12,low=.16,fold=true,patch,boots,paint}={}) {
    const x=.105*s
    wear({...look,skin:'leg'},()=>{
      lathe([[low,hem,hem*1.06,-.012,x],[low+.09,calf,calf*1.05,-.016,x],[.31,knee,knee*1.02,.008,x],[.42,thigh,thigh*1.04,.006,x],[.53,thigh*.98,thigh,0,x]],color)
      if(fold) {
        b(x+.006*s,low+.045,.012,hem*1.12,.036,hem*1.16,color,false,.16*s)
        b(x-.004*s,low+.085,-.004,hem*1.1,.028,hem*1.12,color,false,-.2*s)
        b(x,.3,.05,knee*.75,.06,.05,typeof color==='string'?tint(color,.12):color)
      }
      if(patch)b(x,.315,.09,.075,.075,.09,patch,false,.12*s,0,'soft',{paint:true,feather:.003})
      paint?.(x)
    })
    if(boots!==null)boot(s,boots)
  }
  // Shoulder, elbow, wrist, then the hand. Returns the wrist so that a prop
  // can be put in it. `reach` bends the forearm to carry something.
  function arm(s,{color,look=cloth,cuff=shade(color),cuffLook=look,hand,glove,wide=1,wrist=.052,bare=0,reach=0,out=0,puff=0,sleeve,grip=1}={}) {
    const e=[(.31+out*.6)*s,.79,-.016+reach*.05], w=[(.32+out-reach*.058)*s,.665+reach*.115,.045+reach*.19]
    wear({...look,skin:'sleeve'},()=>{
      tube([[.205*s,1.0,-.004,.045],[.244*s,.972,-.004,.066*wide],[.282*s,.9,-.01,.071*wide],[...e,.061*wide],[(e[0]+w[0])/2,(e[1]+w[1])/2,(e[2]+w[2])/2,.058*wide],[...w,wrist]],bare?hand:color)
      if(bare)tube([[.205*s,1.0,-.004,.05],[.244*s,.974,-.004,.073*wide],[.284*s,.905,-.008,.079*wide],[.3*s,.98-bare,-.013,.079*wide]],color)
      else {
        // Cloth bunches on the inside of a bend and pulls tight outside it.
        b(e[0]-.006*s,e[1]+.022,e[2]+.012,.128*wide,.042,.128*wide,color,false,.34*s)
        b(e[0]-.004*s,e[1]-.024,e[2]+.014,.118*wide,.036,.12*wide,color,false,-.18*s)
        for(let i=0;i<puff;i++)b((.282+.014*i)*s,.94-.075*i,-.008,.178*wide,.074,.172*wide,color,false,.2*s,0,'soft')
      }
      sleeve?.(e,w)
    })
    if(cuff&&!bare)wear({...cuffLook,skin:'cuff'},()=>{
      const d=[w[0]-e[0],w[1]-e[1],w[2]-e[2]], l=Math.hypot(...d), [u,v,t]=d.map(q=>q/l)
      tube([[w[0]-u*.02,w[1]-v*.02,w[2]-t*.02,wrist*1.17],[w[0]+u*.018,w[1]+v*.018,w[2]+t*.018,wrist*1.13]],cuff,.012)
    })
    const at=[w[0],w[1]-(reach?.03:.072),w[2]+(reach?.062:.012)]
    fist(s,at,glove||hand,!!glove,reach,grip)
    return {wrist:w,hand:at}
  }
  // A mitten palm, three finger ridges and a thumb with somewhere to go.
  function fist(s,[x,y,z],color,gloved=false,reach=0,grip=1) {
    if(grip!==1) {
      // A bigger hand grows from the wrist, on a bench of its own.
      const {s:size,x:u,y:v}=place, k=size*grip, wrist=y+.05
      return frame(k,u+(x*size-x*k),v+(wrist*size-wrist*k),()=>fist(s,[x,y,z/grip],color,gloved,reach))
    }
    wear({...(gloved?wool:flesh),skin:'hand',k:.012},()=>{
      b(x,y,z,.084,.112,.104,color)
      for(let i=0;i<3;i++) {
        if(reach>.4)b(x-.031+.031*i,y+.012,z+.05,.036,.04,.06,color)
        else b(x-.008*s,y-.054+.005*Math.abs(i-1),z-.031+.032*i,.056,.07,.037,color,false,-.18*s)
      }
      b(x-.038*s,y+.012,z+.047,.042,.08,.042,color,false,.4*s,.3*s)
      if(!gloved)b(x,y-.06,z+.012,.09,.05,.1,mix(color,'#e07a68',.35),false,0,0,'oval',{paint:true,feather:.02})
    })
  }

  // White, rim, iris, lit crescent, pupil and two lights, both on the same
  // side of either eye. The bake melts them into one curved surface.
  function glass(x,y,z,w,h,iris,glint,turn,rim='#2a1c2c',full=false) {
    const c=Math.cos(turn), k=Math.sin(turn), g=Math.min(w,h*.86), inward=-Math.sign(x)*.025
    const layer=(u,v,t,width,height,depth,color,lit=false)=>
      b(x+u*c*w+t*k*g,y+v*h,z+t*c*g-u*k*w,width*g,height*g,depth*g,color,lit,0,turn)
    style({})
    b(x,y,z,w,h,w*.5,'#f6eddd',false,0,turn)
    // A full iris leaves white only in the two corners, which is a warm look.
    // A small one shows white all round, which is a startled one.
    if(full) {
      layer(inward,-.02,.1,.87,1.05,.36,rim)
      layer(inward,-.025,.125,.79,.98,.34,iris)
    } else {
      layer(inward,-.01,.1,.88,.95,.36,rim)
      layer(inward,-.015,.125,.8,.87,.34,iris)
    }
    layer(inward,-.12,.155,.6,.54,.3,glint)
    layer(inward,.0,.2,.46,.52,.24,'#1d1326')
    layer(inward-.13,.17,.275,.25,.25,.1,'#fff8e6',true)
    layer(inward+.13,-.12,.265,.11,.11,.08,'#f9faff',true)
    style(now)
  }

  // One head, sculpted as planes: brow, cheekbones, jaw and a definite chin.
  // All of the character is in the numbers.
  function face({skin,blush='#ec7f6b',jaw=1,cheek=1,chin=1,nose=1,noseColor=mix(skin,blush,.28),long=0,ears=true,
    iris='#6b4128',glint='#c98a4a',eye=1,gap=.09,brow='#3a2a30',browY=0,browTilt=.1,browFat=1,raise=.008,lash='#2a1c2c',lid=0,
    mouth={},lips,wrinkle=0,freckle,tired=0,
    // Rob's own: eyes lower and rounder, a real upper lid and one-piece brows.
    drop=0,tall=.124,hood=0,full=hood>0,stroke}) {
    const deep=mix(skin,'#a8483f',.34)
    const ey=1.345-drop, ez=.166, w=.098*eye, h=tall*eye, turn=.3
    wear({...flesh,skin:'face'},()=>{
      b(0,1.385,-.018,.424,.41,.4,skin)
      b(0,1.275,.03,.352*jaw,.25,.312,skin)
      b(0,1.165-long,.112,.15*chin,.08,.1,skin)
      b(0,1.4,.13,.27,.075,.1,skin)
      b(0,1.205,.088,.2,.125,.17,skin)
      for(const s of sides)b(.112*s,1.262,.118,.142*cheek,.128*cheek,.13,skin)
      b(0,1.318,.186,.05,.11,.06,skin)
      b(0,1.29,.21,.07*nose,.06*nose,.074*nose,noseColor,false,0,0,'oval',{k:.018})
      for(const s of sides)b(.026*nose*s,1.282,.194,.04*nose,.038*nose,.05*nose,noseColor,false,0,0,'oval',{k:.012})
      if(ears)for(const s of sides) {
        b(.211*s,1.318,-.018,.05,.102,.07,skin,false,-.16*s,0,'oval',{k:.012})
        b(.232*s,1.318,.004,.026,.056,.034,deep,false,-.16*s,0,'oval',{cut:true,k:.008})
      }
      for(const s of sides) {
        b(.135*s,1.262,.17,.108,.076,.12,mix(skin,blush,.62),false,0,0,'oval',{paint:true,feather:.034})
        // The lower lid pushes up a little, as it does in a real smile.
        b(gap*s,ey-h*.6,ez+.006,w*.92,.022,.04,mix(skin,'#ffffff',.08),false,.1*s,turn*s,'oval',{k:.012})
        if(tired)b(gap*s,ey-h*.72,ez+.012,w*.8,.02,.05,deep,false,0,0,'oval',{paint:true,feather:.012})
        if(lid)b(gap*s,ey+h*(.56-.34*lid),ez+.003,w*1.17,h*.46,w*.76,mix(skin,deep,.2),false,-.2*s,turn*s,'oval',{k:.006})
        for(let i=0;i<wrinkle;i++)b((.165+.012*i)*s,ey-.012-.018*i,.13,.05,.006,.05,deep,false,(-.3-.25*i)*s,0,'oval',{cut:true,k:.004})
      }
      if(freckle)for(const s of sides)for(let i=0;i<4;i++)b((.078+.025*(i%3))*s,1.282-.014*(i%2),.2,.011,.011,.07,freckle,false,0,0,'oval',{paint:true,feather:.002})
    })
    smile({deep,lips,...mouth})
    for(const s of sides) {
      // A sliver of white at both sides, then the shared glass eye.
      const c=Math.cos(turn), k=Math.sin(turn)*s
      const on=(u,v,t)=>[gap*s+(u*c+t*k)*w,ey+v*h,ez+(t*c-u*k)*w]
      glass(gap*s,ey,ez,w,h,iris,glint,turn*s,lash,full)
      if(hood)upper(s,{skin,deep,gap,ey,ez,w,h,turn,lash},hood)
      else wear({...fine,skin:'eye lash'+s,rough:.6},()=>{
        const top=.5-.3*lid, edge=.34-.34*lid
        // Under a heavy lid the lash is the lid's own edge. It covers the outer half
        // only: seen from the street camera, the inner half would be a frown.
        if(lid)tube([[-.02,.05,.29,.004],[.16,.045,.29,.0074],[.42,.11,.22,.0088],[.64,.23,.1,.0057]].map(([u,v,t,r])=>[...on(u*s,edge+v,t),r]),lash,.009)
        else tube([[...on(-.36*s,top*.9,.2),.0057],[...on(-.16*s,top*1.06,.27),.0062],[...on(.1*s,top*1.08,.28),.0078],[...on(.44*s,top*.76,.2),.0086],[...on(.64*s,top*.6+.05,.1),.0057]],lash,.009)
      })
      if(stroke)arch(s,gap,stroke)
      else wear({...tresses,skin:'brow'+s,clump:.003,k:.008},()=>{
        const y=ey+h*.5+.036+browY+(s>0?raise:0)
        tube([[(gap-.044)*s,y+.006+browTilt*.06,.2,.0085*browFat],[(gap-.006)*s,y+.016+browTilt*.02,.198,.0122*browFat],[(gap+.036)*s,y+.008-browTilt*.04,.18,.0105*browFat],[(gap+.066)*s,y-.014-browTilt*.06,.156,.006]],brow,.012)
      })
    }
    now={}
    style(now)
    return {skin,lash,gap,ey,ez,w,h,turn,deep}
  }
  // An upper lid that covers the top `share` of the eye. Its dark edge is a
  // shallow arch, because a straight one looks tired and a sloping one sad.
  function upper(s,{skin,deep,gap,ey,ez,w,h,turn,lash},share) {
    const line=ey+h*(.5-share), tone=mix(skin,deep,.22), round=.105
    wear({...flesh,skin:'upper'+s,k:.003},()=>{
      b(gap*s,ey,ez+.003,w*1.13,h*1.07,w*.76,tone,false,0,turn*s)
      const trim=(up,opts)=>b(gap*s+.004*s,line+up-round,ez+.04,.4,2*round,2*round,lash,false,0,turn*s-Math.PI/2,'tube',{fuzz:0,rough:.5,...opts})
      trim(.0066,{paint:true,feather:.001})
      trim(0,{cut:true,k:.002})
    })
  }
  // A brow in one solid stroke that follows the forehead. Its inner end sits
  // below the peak, which lies two thirds of the way out.
  function arch(s,gap,{y,color,long=.08,r=.0112,rise=.0077,lift=0,proud=.0077}) {
    const probe=surface(rig.actor.joints.at(-1).parts,'face'), {s:size,x:u,y:v}=place
    const up=s>0?lift:0
    wear({...tresses,skin:'brow'+s,clump:0,k:.006,fuzz:.35,rough:.6},()=>tube([[0,0,.8],[.3,.62,1.04],[.66,1,1],[.87,.55,.84],[1,-.1,.55]].map(([t,h,fat])=>{
      const x=s*(gap-.47*long+t*long), at=y+up+rise*h
      return [x,at,(probe([x*size+u,at*size+v,0],[0,0,1]).p[2])/size+proud-r*fat,r*fat]
    }),color,.009))
  }
  // A grin is a dark half moon set into the lips: a flattened bead whose top
  // is scooped away, then teeth and a tongue in paint. A shut mouth is a line.
  function smile({y=1.213,w=.13,h=.04,z=.163,lean=.05,open=true,teeth=true,tongue='#e06a76',deep='#7a3036',lips,half}={}) {
    const front=x=>z+.0265-3.6*x*x
    if(half) {
      // One polished half moon, dark all through. Its top edge is the smile,
      // the teeth are a single band under it and the tongue rests below.
      const {top=.006,band=.016,bend=.115,out=.007,cave='#4a1f2c'}=half, c=Math.cos(lean), k=Math.sin(lean), low=h+top
      const on=(u,v)=>[u*c-v*k,y+u*k+v*c]
      const disc=(v,R,color,opts)=>b(...on(0,v+R),front(0),.2,2*R,2*R,color,false,0,-Math.PI/2,'tube',opts)
      if(lips)wear({...flesh,skin:'lips',rough:.35,k:.006},()=>b(...on(0,top-.001),front(0)+out-.041,w+.022,2*low+.022,.076,lips,false,lean))
      wear({...fine,skin:'eye mouth',rough:.45},()=>{
        b(...on(0,top),front(0)+out-.036,w,2*low,.072,cave,false,lean)
        b(...on(0,-h*.92),front(0)+out-.036,w*.5,h*.75,.2,tongue,false,lean,0,'oval',{paint:true,feather:.001})
        disc(-band,bend,'#fff2dc',{paint:true,feather:.001})
        disc(0,bend,cave,{cut:true})
      })
      if(lips)wear({...flesh,skin:'lips',rough:.35,k:.006},()=>disc(.008,bend,lips,{cut:true}))
      return
    }
    if(lips)wear({...flesh,skin:'lips',rough:.35,k:.01},()=>{
      for(const s of sides)b(.021*s,y+.012,z+.012,.056,.025,.034,lips,false,(.2*s)+lean)
      b(0,y-.014,z+.01,w*.6,.032,.038,lips,false,lean)
    })
    // The open grin is a crescent, fat in the middle, with teeth and tongue
    // laid along it. Tubes keep the outline clean at any triangle budget.
    const curve=(up,fat,out,color,span=.93)=>tube([-1,-.8,-.4,0,.4,.8,1].map(u=>{
      const r=Math.max(.0057,h*fat*Math.sqrt(1-.98*u*u)), x=u*span*w/2
      return [x,y+.022*u*u+lean*x+h*up*Math.sqrt(1-.9*u*u),front(x)+(lips?.004:0)+out-r,r]
    }),color,.008)
    if(open)wear({...fine,skin:'eye mouth',rough:.5},()=>{
      curve(-.12,.52,.0075,'#571d2f',1)
      if(teeth)curve(.14,.24,.0105,'#fff2dc',.84)
      curve(-.4,.2,.0095,tongue,.55)
    })
    else wear({...fine,skin:'eye mouth',rough:.7},()=>
      tube([-1,-.55,0,.55,1].map(u=>[u*w/2,y+.017*u*u+lean*u*w/2,front(u*w/2)+(lips?.006:0),Math.abs(u)===1?.0057:.0064]),deep,.01))
    wear({...fine,skin:'eye mouth',rough:.7},()=>{
      for(const s of sides)tube([[(w/2-.004)*s,y+.014+lean*s*w/2,front(w/2)-.003,.0057],[(w/2+.007)*s,y+.021+lean*s*w/2,front(w/2+.007)-.001,.0062],[(w/2+.012)*s,y+.033+lean*s*w/2,front(w/2+.012)-.004,.0057]],deep,.01)
    })
  }
  // Closed shells, 4 mm proud. The lash line curves up so a blink is a smile.
  function lids({skin,lash,gap,ey,ez,w,h,turn,deep},pivot=[0,1.08]) {
    bone('lids',...pivot,0,{parent:'head'})
    for(const s of sides) {
      const c=Math.cos(turn), k=Math.sin(turn)*s
      wear({...flesh,skin:'lid'+s},()=>b(gap*s,ey,ez+.002,w*1.2,h*1.08,w*.82,mix(skin,deep,.16),false,0,turn*s))
      wear({skin:null,detail:'none',rough:.6},()=>tube([-.5,-.25,0,.25,.5].map((u,i)=>{
        const t=.4*Math.sqrt(Math.max(0,1-(u/.62)**2))
        return [gap*s+(u*c+t*k)*w,ey+(.02-.75*u*u)*h,ez+(t*c-u*k)*w,i===0||i===4?.004:.0065]
      }),lash,.012))
    }
  }
  const neck=(color,r=.086)=>wear({...flesh,skin:'neck'},()=>tube([[0,.98,-.02,r*1.2],[0,1.08,-.012,r],[0,1.2,.0,r]],color))
  const button=(x,y,z,color,r=.022)=>wear({...enamel,rough:.35},()=>{
    b(x,y,z,r,r,r*.55,color)
    b(x,y,z+r*.24,r*.42,r*.42,r*.2,shade(color,.5))
  })
  function pompom(x,y,z,r,color,second=tint(color,.35)) {
    wear({...fur,skin:'pom',clump:.012,flow:[0,1,.1]},()=>{
      b(x,y,z,r*2,r*1.9,r*2,color)
      for(let i=0;i<9;i++) {
        const a=i*2.4, v=1-2*(i+.5)/9, q=Math.sqrt(1-v*v)
        b(x+Math.cos(a)*q*r*.72,y+v*r*.7,z+Math.sin(a)*q*r*.72,r*.75,r*.72,r*.75,i%3?color:second)
      }
    })
  }
  // A small plump pigeon, for shoulders and hat brims.
  function pigeon(x,y,z,turn=0,size=1,{body='#8f93ad',neck='#5fb8a2',hat}={}) {
    const c=Math.cos(turn), k=Math.sin(turn)
    const at=(u,v,t)=>[x+(u*c+t*k)*size,y+v*size,z+(t*c-u*k)*size]
    const put=(u,v,t,w,h,d,color,roll=0,shape='oval',opts)=>b(...at(u,v,t),w*size,h*size,d*size,color,false,roll,turn,shape,opts)
    wear({skin:'pigeon'+x,detail:'fur',fuzz:.5,rough:.7,k:.014,clump:0},()=>{
      put(0,.052,-.01,.088,.088,.13,body)
      put(0,.1,.036,.056,.075,.056,neck)
      put(0,.136,.046,.056,.052,.058,mix(body,'#4a4a70',.35))
      put(0,.05,-.086,.05,.024,.08,shade(body,.35))
      for(const s of sides)put(.041*s,.058,-.022,.024,.058,.1,tint(body,.3),.1*s)
    })
    wear(enamel,()=>{
      put(0,.13,.08,.014,.014,.032,'#f0b25c')
      for(const s of sides) {
        put(.024*s,.142,.06,.015,.017,.01,'#ff8a3d')
        put(.026*s,.142,.064,.008,.009,.008,ink)
      }
    })
    if(hat)wear({...wool,skin:'birdhat'},()=>{
      put(0,.154,.044,.1,.016,.1,hat,.08)
      put(0,.17,.042,.056,.04,.056,hat,.08)
    })
  }
  // The glass eye every creature in the game shares.
  const eye=(x,y,z,w,h,iris,rim,turn=0)=>{
    style({})
    gaze(b,x,y,z,w,h,iris,rim,turn)
    style(now)
  }
  return {rig,b,bone,wear,frame,lathe,tube,ring,strand,boot,leg,arm,fist,face,lids,neck,glass,smile,button,pompom,pigeon,eye,actor:rig.actor}
}

// The two calls every walker makes: joints at the pivots the street code uses.
export function limbs(kit,make) {
  for(const s of sides) {
    kit.bone(s<0?'legL':'legR',.105*s,.5)
    make.leg(s)
    kit.bone(s<0?'armL':'armR',.27*s,.98)
    make.arm(s)
  }
}
