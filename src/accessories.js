// What the pets put on when Snazzica buys an outfit: earmuffs with Snow Day, a
// stage bow with Encore, a bow tie with Midnight Gala. Everybody has their own,
// sculpted in place on their own head, so SnazPets.cpp hangs it on the joint
// it belongs to without any numbers. The cats' bow ties sit on the collar and
// stay on the body. Ada's would drown in her beard, so it is tied to the beard
// and moves with her jaw. All the rest nods along with the head.
import {figure} from './figure.js'

const ice='#63d6ea', seam='#1f77a0', cream='#fff9e1', pink='#ed2b83', crease='#b81d66'
const night='#5a43b0', dusk='#3b2a80', gold='#ffc251', ink='#2b1d3a', sides=[-1,1]
const plush={fuzz:1,rough:.92,k:.005,clump:.004}, felt={fuzz:.45,rough:.85,k:.006}, satin={rough:.45,fuzz:.2,k:.012}

// Where each of them keeps their head. The same pivots as in cats.js, ada.js
// and pets.js, because the mesh hangs on that joint with no offset.
const heads={fleur:[0,.568,.174],molly:[0,.568,.174],ada:[0,.568,.174],spook:[.18,.872,0]}

function piece(set,pet,at,build) {
  const {b,bone,style,actor}=figure('prop/wear-'+set+'-'+pet,'',0,0)
  bone('wear',...at,{parent:'head'})
  const span=([x,y,z],[u,v,w],h,d,color,shape='tube',opts,glow=false)=>
    b((x+u)/2,(y+v)/2,(z+w)/2,Math.hypot(u-x,v-y,w-z),h,d,color,glow,
      Math.atan2(v-y,Math.hypot(u-x,w-z)),Math.atan2(z-w,u-x),shape,opts)
  build({b,span,style})
  return Object.assign(actor,{prop:true,budget:1300})
}

// Two pompoms on a sprung band. `x,y,z` is the middle of the left one from the
// centre line, `top` how high the band goes and `back` how far it leans.
function earmuffs(pet,{x,y,z,r,top,back=0,mid=0,droop=0,wide=.044,strap=cream,puff=ice}) {
  return piece('snow',pet,heads[pet],({b,span})=>{
    const end=s=>[mid+s*x,y+s*droop,z], n=14
    const on=t=>{
      const a=Math.PI*t, s=-Math.cos(a), low=(end(-1)[1]*(1-t)+end(1)[1]*t)
      return [mid+x*.97*Math.sign(s)*Math.abs(s)**.86,low+(top-low)*Math.sin(a)**.8,z+back*Math.sin(a)]
    }
    for(let i=0;i<n;i++) {
      const p=on(i/n), q=on((i+1)/n), grow=v=>v.map((c,k)=>c+(c-(v===p?q:p)[k])*.16)
      span(grow(p),grow(q),.026,wide,strap,'tube',{skin:'band',detail:'knit',...felt})
    }
    for(const s of sides) {
      const [u,v,w]=end(s), skin='puff'+s
      b(u,v,w,r*1.6,r*1.84,r*1.84,puff,false,0,0,'oval',{skin,...plush})
      // Lumps of yarn all over, and a few loose ends.
      for(let i=0;i<20;i++) {
        const a=i*2.39996, c=.97-1.6*i/19, e=Math.sqrt(1-c*c), d=[s*c,e*Math.cos(a),e*Math.sin(a)]
        const g=r*(.7+.07*Math.sin(i*4.1)), f=r*(.62+.08*Math.sin(i*2.7))
        b(u+d[0]*g,v+d[1]*g,w+d[2]*g,f,f,f,puff,false,0,0,'oval',{skin,...plush})
      }
    }
  })
}

// Two full loops, a knot and two tails, tied by somebody with strong opinions.
function ribbon({b,span},[x,y,z],s,{tilt=0,turn=0,lean=0,main,dark,trim,tails=true,deep=.5}) {
  const c=Math.cos(turn), n=Math.sin(turn), ct=Math.cos(tilt), st=Math.sin(tilt)
  // u runs along the bow, v up it, w out of it towards whoever is looking.
  const on=(u,v,w)=>{const p=u*ct-v*st, q=u*st+v*ct, o=w-q*lean; return [x+(p*c+o*n)*s,y+q*s,z+(o*c-p*n)*s]}
  for(const i of sides) {
    const big=i>0?1:.93, skin='loop'+i
    for(const [k,h] of [[-1,.36],[1,.36],[0,.5]])
      span(on(i*.05,k*.05,0),on(i*(k?.98:1.04)*big,k*.27*big,.02),h*s,deep*s,main,'soft',{skin,...satin})
    // The hollow of the loop, and one fold running out of the knot.
    for(const k of [-1,1])span(on(i*.14,k*.03,deep*.5),on(i*.72,k*.2,deep*.52),.075*s,.2*s,dark,'lock',{skin,cut:true,k:.01})
    if(trim)span(on(i*1.02*big,-.42*big,.02),on(i*1.02*big,.42*big,.02),.13*s,deep*1.1*s,trim,'soft',{skin:'trim'+i,...satin})
    if(tails) {
      span(on(i*.05,-.02,.05),on(i*(i>0?.52:.36),i>0?-.72:-.86,.1),.2*s,.34*s,i>0?main:dark,'soft',{skin:'tail'+i,...satin})
      if(trim)span(on(i*(i>0?.4:.24),-.75,.1),on(i*(i>0?.66:.5),-.62,.1),.07*s,.36*s,trim,'soft',{skin:'tail'+i,...satin})
    }
  }
  b(...on(0,0,deep*.18),.3*s,.36*s,(deep+.12)*s,trim||dark,false,tilt,turn,'soft',{skin:'knot',...satin})
}
const bow=(pet,at,size,look)=>piece('encore',pet,heads[pet],kit=>ribbon(kit,at,size,{main:pink,dark:crease,trim:ink,...look}))
const tie=(pet,at,size,look)=>piece('gala',pet,pet==='spook'?heads.spook:pet==='ada'?[0,.655,.36]:[0,0,0],
  kit=>ribbon(kit,at,size,{main:night,dark:dusk,trim:gold,tails:false,...look}))

export const accessoryRigs=()=>[
  earmuffs('spook',{mid:.18,x:.212,y:1.03,z:-.015,r:.092,top:1.285,back:.015,droop:-.022}),
  earmuffs('fleur',{x:.238,y:.835,z:.145,r:.078,top:1.07,back:-.055}),
  earmuffs('molly',{x:.278,y:.84,z:.14,r:.085,top:1.08,back:-.055,strap:seam}),
  earmuffs('ada',{x:.215,y:1.005,z:.25,r:.09,top:1.145,back:-.03,droop:.014,strap:seam}),
  bow('spook',[.352,1.115,.015],.125,{tilt:-.12,turn:1.0,lean:.45}),
  bow('fleur',[.07,1.06,.25],.125,{tilt:-.16,turn:.15,lean:.3}),
  bow('molly',[.085,1.07,.25],.13,{tilt:-.16,turn:.15,lean:.3}),
  bow('ada',[.05,1.1,.27],.135,{tilt:-.12,turn:.1,lean:.3}),
  tie('spook',[.18,.792,.212],.145,{lean:.35}),
  tie('fleur',[0,.505,.375],.142,{lean:.5}),
  tie('molly',[0,.495,.405],.15,{lean:.5}),
  tie('ada',[0,.5,.6],.13,{lean:.25})
]
