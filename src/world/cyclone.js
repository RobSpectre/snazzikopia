import { cream, cherry, iron, gold, lemon, snow, solid, sides } from './kit.js'

// Reconstructed from the NYC landmark site plan and aerial (pp. 12–13),
// https://s-media.nyc.gov/agencies/lpc/lp/1636.pdf, and NYC's 2024 orthos.
// This is a hand-fitted spline, not a survey. The operator gives 2,640 feet
// https://lunaparknyc.com/rides/coney-island-cyclone/ while the RCDB lists a
// longer track. Use the operator's length and RCDB's 75 ft rail crest, 85 ft
// sign, 58.6 degree drop and 1:50 duration. https://rcdb.com/222.htm
const path = [
  // Platform heading north, initial right turn, chain lift and first plunge.
  [174,25], [172,16], [170.8,10.6], [171,6], [176,2.4], [181,3.7], [184.4,8], [184.4,15],
  [183.6,39], [182.8,61], [177.9,75], [177.3,88], [172,104], [164,121],
  // High left fan at the ocean end, return under the lift, high right fan at Surf Ave.
  [162,129], [165,138], [172,142], [181,141.5], [186.6,136], [187,127],
  [185,114], [183.8,94], [185.2,74], [165,44], [165,17], [163,8], [166,1.5],
  [174,-2.6], [183,-1.8], [190.5,4], [191.5,14],
  // First camelback, low southern right fan inside the first turn.
  [190.5,49], [190.2,77], [188,105], [185.8,125],
  [183,136], [175,141], [166,136], [164,128], [171,118], [180,95],
  // Second camelback, airtime hill and lower right fan over the loading loop.
  [172,82], [171,65], [172,50], [169.7,16], [166,8], [171,2.5], [179,.7],
  // Short hops, the inset southern turnaround and left bend into the brake tunnel.
  [186,5], [188,16], [186.9,51], [187.2,78], [184.4,106],
  [181,116], [172,123], [164,120], [162,106], [167,94], [176,76],
  [178,64], [178,50], [176,34]
]

// Elevation knots are tied to the horizontal control polygon. Intermediate
// hills are estimates, adjusted for the headroom of the miniature passengers.
const profile = [
  [0,2], [5,1.55], [6,1.55], [9,22.86], [11.15,1.12], [14.3,18.6], [18.5,17.8],
  [22.65,1.35], [26,21.3], [28,20.9], [30.8,1.6],
  [31.8,13.2], [32.9,1.52], [34.4,12.6], [37.3,9.5],
  [38.65,1.45], [41.35,15.4], [42.8,7.3], [43.55,9.8], [44.15,5.8],
  [46.2,12], [48.3,11.9], [49.8,2], [50.5,7.8], [51.3,1.6], [51.87,6.2],
  [52.35,3.5], [54,7.3], [56,6.9], [57,3.2], [59.5,7.8], [61,2.3], [62,2]
]

const rad = Math.PI/180
const northSouthScale = .814909036
const distance = (a,b) => Math.hypot(a.x-b.x,a.y-b.y,a.z-b.z)
const clamp = (x,lo,hi) => Math.min(hi,Math.max(lo,x))

function height(s,knots) {
  const i=knots.findIndex(([end])=>end>s)
  if (i<1) return profile[0][1]
  const [a,start]=knots[i-1], [b,end]=knots[i]
  if (i===4) {
    // Circular crest and larger pull-out tangent to the first straight drop.
    const theta=58.6*rad, g=Math.tan(theta), top=7.5
    const bottom=(b-a-(start-end)/g)/Math.tan(theta/2)-top
    const u=s-a, v=b-s
    if (u<top*Math.sin(theta)) return start-top+Math.sqrt(top**2-u**2)
    if (v<bottom*Math.sin(theta)) return end+bottom-Math.sqrt(bottom**2-v**2)
    return start+top*(1/Math.cos(theta)-1)-g*u
  }
  // Cosine grade transitions smoothly join the remaining climbs and drops.
  const t=(s-a)/(b-a), ease=i===3?.16:.34
  const ramp=f=>.5*(f-ease/Math.PI*Math.sin(Math.PI*f/ease))
  const integral=t<ease?ramp(t):t>1-ease?1-ease-ramp(1-t):t-ease/2
  return start+(end-start)*integral/(1-ease)
}

function samples() {
  const dense=[], resolution=200, count=1140
  const at=i=>path[(i+path.length)%path.length]
  for (let i=0; i<path.length; ++i) {
    const [a,b,c,d]=[at(i-1),at(i),at(i+1),at(i+2)]
    for (let j=0; j<resolution; ++j) {
      const t=j/resolution, u=1-t
      const axis=k=>(u**3*a[k]+(4-6*t*t+3*t**3)*b[k]+(4-6*u*u+3*u**3)*c[k]+t**3*d[k])/6
      // North/south scale fitted to 804.672 m including the vertical profile.
      dense.push({x:axis(0),z:22+(axis(1)-25)*northSouthScale,k:i+t})
    }
  }
  dense.push({...dense[0],k:path.length})
  let run=0, length=0
  for (const [i,p] of dense.entries()) {
    if (i) run+=Math.hypot(p.x-dense[i-1].x,p.z-dense[i-1].z)
    p.s=run
  }
  const knots=profile.map(([k,y])=>[dense[Math.round(k*resolution)].s,y])
  for (const [i,p] of dense.entries()) {
    p.y=height(p.s,knots)
    // Round the short bunny hills for a two-axle car. The weighted moving
    // average is measured along the ground, independent of knot spacing.
    if (p.k>33 && p.k<60) {
      let sum=0, weights=0
      for (let k=-12;k<=12;k++) {
        const weight=Math.exp(-.5*(k/5.4)**2)
        sum+=weight*height(p.s+k*.5,knots)
        weights+=weight
      }
      p.y+=(sum/weights-p.y)*clamp(Math.min(p.k-33,60-p.k),0,1)
    }
    if (i) length+=distance(dense[i-1],p)
    p.d=length
  }
  // Equal three-dimensional intervals keep the wheelbase constant on slopes.
  const track=[]
  let j=1
  for (let i=0; i<count; i++) {
    const d=length*i/count
    while (dense[j].d<d) j++
    const a=dense[j-1], b=dense[j], f=(d-a.d)/(b.d-a.d)
    const mix=k=>a[k]+f*(b[k]-a[k])
    track.push({x:mix('x'),y:mix('y'),z:mix('z'),k:mix('k')})
  }
  return track
}

function dynamics(track) {
  const n=track.length, at=i=>track[(i+n)%n]
  for (const [i,p] of track.entries()) {
    const a=at(i-1), b=at(i+1)
    const dx=b.x-a.x, dz=b.z-a.z, run=Math.hypot(dx,dz)
    p.yaw=Math.atan2(dz,dx)
    p.pitch=Math.atan2(b.y-a.y,run)
    p.step=distance(p,b)
    p.turn=((b.z+a.z-2*p.z)*dx-(b.x+a.x-2*p.x)*dz)/(run*p.step**2)
    const curve=(a.y+b.y-2*p.y)/p.step**2
    const drive=p.k<6?2.5:p.k<9?2.2:p.k>60?2.5:26.8
    p.speed=Math.min(drive,Math.sqrt(11/Math.abs(p.turn)),Math.sqrt((curve<0?9.5:26)/Math.abs(curve)))
  }
  // Anticipate brakes and draw speed from lost height. A low-speed drive
  // keeps the train moving over the estimated crests even in tight turns.
  for (let i=n-1; i>=0; --i) {
    const p=track[i]
    p.speed=Math.min(p.speed,Math.sqrt(at(i+1).speed**2+2*p.step*5.5))
  }
  for (let i=1; i<n; ++i) {
    const p=track[i], prev=track[i-1]
    const energy=prev.speed**2+19.62*(prev.y-p.y)-prev.step*(.23+.0014*prev.speed**2)
    const drive=Math.min(7.5**2,prev.speed**2+2*prev.step*2)
    p.speed=Math.min(p.speed,Math.sqrt(Math.max(energy,drive)))
  }
  const seconds=track.reduce((sum,p,i)=>sum+2*p.step/(p.speed+at(i+1).speed),0)
  for (const p of track) {
    p.speed*=seconds/110
    p.tilt=clamp(.73*Math.atan2(p.turn*p.speed**2,9.81),-30*rad,30*rad)
  }
  for (const [i,p] of track.entries()) {
    let bank=0
    for (let j=-6; j<=6; ++j) bank+=at(i+j).tilt*(7-Math.abs(j))/49
    p.bank=bank/rad
    // Local right and up match the car transform. A positive bank lowers
    // the right wheel rather than rotating around a fixed horizontal axis.
    const co=Math.cos(p.yaw), si=Math.sin(p.yaw), climb=Math.sin(p.pitch)
    const right=[-si,0,co], up=[-co*climb,Math.cos(p.pitch),-si*climb]
    const cos=Math.cos(bank), sin=Math.sin(bank)
    p.right=right.map((v,k)=>v*cos-up[k]*sin)
    p.up=up.map((v,k)=>v*cos+right[k]*sin)
  }
}

// Transverse and vertical offsets in the banked rail frame, in metres.
const local=(p,r,h)=>[p.x,p.y,p.z].map((v,i)=>v+r*p.right[i]+h*p.up[i])
const timber='#e6d9bd', mahogany='#833e32', red='#c42538'
const rail={shape:'tube'}, bulb={shape:'oval',glow:true}
function rails({b,beam},track) {
  for (const [i,p] of track.entries()) {
    const q=track[(i+1)%track.length]
    beam(...local(p,-1.2,-.23),...local(p,1.2,-.23),.19,i%4?'#ac6749':'#cb8958')
    for (const side of sides) {
      beam(...local(p,.65*side,-.079),...local(q,.65*side,-.079),.159,'#85393c',rail)
      if (i%2===0) {
        const end=track[(i+2)%track.length]
        const edge=(w,h,r,color,props)=>beam(...local(p,w*side,h),...local(end,w*side,h),r,color,props)
        edge(.78,-.392,.235,mahogany)
        const walk=p.k>=6 && (p.k<9.1 || (side>0 && p.k<11.6))
        const fence=walk?1.71:1.15, high=walk?.83:.43
        if (walk) {
          for (let j=0;j<3;j++) edge(1.09+.233*j,-.16,.223,j===1?'#cb8a52':'#b1784e')
          edge(fence,.37,.105,'#dc4c32',rail)
        }
        edge(fence,high,.098,walk?'#e04729':red,rail)
        beam(...local(p,side*fence,-.19),...local(p,side*fence,high+.045),.091,walk?cream:red,walk?undefined:rail)
        if (i%6===0) b(...local(p,fence*side,high+.12),.132,.14,.132,lemon,bulb)
      }
    }
    if (p.k>=6 && p.k<9) beam(...local(p,0,-.073),...local(q,0,-.073),.135,i%2?iron:gold)
  }
}

function trestles({b,beam},track) {
  // The crossing tracks share a structure. Lift each bent's lower beam
  // above the highest track directly underneath it, leaving a portal for
  // the cars, riders and trailing camera. The lower deck has its own bents.
  const frames=[]
  const inDoorway=(x,z)=>x<172.25 && z>19.8 && z<24.2
  for (let i=0; i<track.length; i+=4) {
    const p=track[i]
    let floor=.2
    for (const q of track) {
      if (Math.abs(p.k-q.k)<1 || p.y-q.y<2.25 || (p.x-q.x)**2+(p.z-q.z)**2>3.6**2) continue
      floor=Math.max(floor,q.y+3.64)
    }
    if (inDoorway(p.x,p.z)) floor=Math.max(4.47,floor)
    const top=p.y-.58-Math.abs(p.right[1])*1.22
    const cross=(r,y)=>[p.x-r*Math.sin(p.yaw),y,p.z+r*Math.cos(p.yaw)]
    const posts={}
    frames.push({floor,top,cross,posts})
    // Saddle the sloped deck on level crossheads.
    beam(...cross(-1.24,top),...cross(1.24,top),.23,cream)
    for (const s of sides) {
      beam(...cross(s,top),...local(p,s*.82,-.385),.162,cream)
      // Span the lower lanes with wider portals, resting the upper bents
      // on a beam carried by the nearest pair of unobstructed uprights.
      if (floor>1 && top>floor) {
        for (let span=1; span<=6; span+=.3) {
          const [x,,z]=cross(s*span,floor)
          if (x<160.5 || x>192.5 || z< -1 || z>118 || inDoorway(x,z)) continue
          if (track.some(q=>q.y<floor+.48 && (q.x-x)**2+(q.z-z)**2<2.7**2)) continue
          if (span>1) beam(...cross(s,floor),x,floor,z,.19,cream)
          b(x,floor/2,z,.21,floor,.21,cream)
          posts[s]=y=>[x,y,z]
          break
        }
      }
      if (floor>=top) continue
      b(...cross(s,(top+floor)/2),.189,top-floor,.189,cream)
      if (floor===.2) b(...cross(s,.167),.42,.334,.42,'#9d8d90')
    }
    const n=Math.ceil((top-floor)/4.5)
    for (let j=0; j<n; ++j) {
      const low=floor+(top-floor)*j/n, high=floor+(top-floor)*(j+1)/n
      if (high-low<.42) continue
      beam(...cross(-1.11,low),...cross(1.11,low),.14,timber)
      beam(...cross(-1,low),...cross(1,high),.11,timber)
      beam(...cross(1,low),...cross(-1,high),.11,timber)
    }
  }
  for (const [i,a] of frames.entries()) {
    const b=frames[(i+1)%frames.length]
    for (const s of sides) {
      const p=a.posts[s], q=b.posts[s]
      if (!p || !q) continue
      const [x,,z]=p(0), [u,,v]=q(0)
      if (Math.hypot(x-u,z-v)>3.4 || inDoorway((x+u)/2,(z+v)/2)) continue
      const top=Math.min(a.floor,b.floor), n=Math.ceil(top/4)
      for (let j=0;j<n;j++) {
        const low=j*top/n, high=(j+1)*top/n
        beam(...p(high),...q(high),.133,cream)
        beam(...p(low),...q(high),.108,timber)
        beam(...q(low),...p(high),.108,timber)
      }
    }
    const floor=Math.max(a.floor,b.floor), top=Math.min(a.top,b.top)
    const n=Math.ceil((top-floor)/4.5)
    for (let j=0; j<n; ++j) {
      const low=floor+(top-floor)*j/n, high=floor+(top-floor)*(j+1)/n
      if (high-low<.42) continue
      for (const s of sides) {
        beam(...a.cross(s,low),...b.cross(s,low),.139,cream)
        beam(...a.cross(s,low),...b.cross(s,high),.104,timber)
        beam(...a.cross(s,high),...b.cross(s,low),.104,timber)
      }
    }
  }
}

function tunnel({b,beam},track) {
  // The short dogleg before the station is enclosed on both sides. Small
  // gaps between the wall slats spill striped light onto the brake run.
  for (const [i,p] of track.entries()) {
    if (p.k<59.2 || p.k>61.1) continue
    beam(...local(p,-1.76,3.68),...local(p,1.76,3.68),.75,iron)
    if (i%2) continue
    const q=track[i+2]
    for (const s of sides) {
      for(let j=0;j<5;j++) {
        const y=.08+j*.716
        beam(...local(p,s*1.71,y),...local(q,s*1.71,y),.655,j%2?'#804237':'#6a3640')
      }
      beam(...local(p,s*1.34,-.17),...local(p,s*1.34,3.41),.134,mahogany)
      if (i%4===0) b(...local(p,s*1.31,2.23),.15,.2,.15,lemon,bulb)
    }
  }
}

function liftSigns({b,sign,beam,light}) {
  const top=25.908
  for (const s of sides) {
    // Warning board facing oncoming trains at the head of the lift.
    b(182.84+s*1.665,23.8,45,.148,4.05,.154,cream)
    const x=182.76+s*(s<0?4.32:2.14)
    for (let i=-2;i<=2;i++) {
      b(x,18.83,49+i*3.83,.19,3.8,.18,cream)
      beam(x,17.15,49+i*3.83,182.76+s*1.24,16,49+i*3.83,.18,timber)
    }
    b(x,18.82,49,.215,3.46,17.3,cream)
    sign(x+s*.124,18.82,49,17,3.22,'CYCLONE','#ff3d39',iron,s*Math.PI/2)
    for(let i=-16;i<=16;i++) b(x+s*.158,17.22,49+i*.51,.12,.109,.11,lemon,bulb)
    light(x+s,18.3,49,'#ff6750',5)
  }
  b(182.84,top-.396,45,3.68,.792,.175,iron)
  sign(182.84,top-.396,44.9,3.55,.68,'DON’T STAND',cream,red,Math.PI)
}

function station({b,sign,beam,light}) {
  // Board from the West 10th Street side. The platform follows the slightly
  // slanted station tangent. Use a single axis-aligned collision hull below.
  const yaw=-Math.atan2(9*northSouthScale,2), c=Math.cos(yaw), s=Math.sin(yaw)
  const pos=(u,y,v)=>[174+c*u+s*v,y,22-s*u+c*v]
  const piece=(u,y,v,w,h,d,color,props)=>b(...pos(u,y,v),w,h,d,color,{ry:yaw,...props})
  b(176.4,.38,58.5,32.8,.76,120,'#70404a',solid)
  b(176.4,.77,58.5,32.9,.058,120.1,'#5f4546')
  for (const side of sides) {
    piece(0,1.18,side*2.11,17.32,.87,1.9,mahogany)
    piece(0,1.71,side*2.11,17.48,.209,1.93,'#d49a6b')
    for (let i=-3;i<=3;i++) {
      const u=i*2.74
      piece(u,3.6,side*2.81,.173,3.74,.186,cream)
      piece(u,2.26,side*2.81,.245,.93,.23,cherry)
      for (const d of sides) beam(...pos(u,4.45,side*2.81),...pos(u+.87*d,5.4,side*2.81),.13,cream)
    }
    piece(0,5.46,side*2.81,18.1,.24,.27,cherry)
    for (let j=0;j<6;j++) {
      const y=6.31-j*.145
      piece(0,y,side*(.275+j*.55),18,.23,.569,iron)
      piece(0,y+.121,side*(.275+j*.55),18,.104,.575,snow)
    }
    for (let j=-18;j<=18;j++) piece(j*.474,5.25,side*2.98,.098,.123,.11,lemon,bulb)
  }
  // A perimeter and ticket office beneath the west-facing neon blade.
  for (const side of sides) {
    const mid=22+side*(side===1?49:13.1), span=side===1?94:21
    b(160.2,1.34,mid,.16,1.155,span,iron)
    b(160.2,1.982,mid,span,.164,.21,cherry,{...rail,ry:Math.PI/2})
    for (let i=0;i<span/1.75;i++) b(160.17,1.38,mid-span/2+i*1.75,.23,1.38,.14,cream)
  }
  b(162.2,2.24,16,4.8,2.85,5.24,iron)
  b(159.71,2.32,16,.196,1.42,4.83,'#77bab5')
  b(159.5,1.6,16,.7,.153,5.25,cream)
  for(let j=-4;j<=4;j++) {
    b(159.61,2.35,16+j*.55,.154,1.47,.065,gold)
    b(161.5,3.62,16+j*.6,5.35,.29,.6,j%2?cream:cherry)
  }
  b(159.03,4.24,16,.29,1.13,5.48,cream)
  sign(158.87,4.24,16,5.29,.98,'TICKETS',cream,red,-Math.PI/2)
  b(160.11,7.17,12.28,.51,13.67,2.14,iron)
  b(159.815,7.17,12.28,.127,13.51,2,cream)
  for(let j=0;j<7;j++) {
    sign(159.74,12.63-1.82*j,12.28,1.83,1.826,'CYCLONE'[j],cream,red,-Math.PI/2)
  }
  for (const side of sides) {
    for (let j=0;j<30;j++) b(159.67,.86+j*.435,12.28+side*.974,.129,.126,.126,lemon,bulb)
  }
  for (let j=0;j<4;j++) {
    const h=.2*(4-j)
    b(159.775-.42*j,h/2,22,.42,h,3.73,mahogany,solid)
    // The board lies on the riser. Level with it, the two would flicker.
    b(159.775-.42*j,h-.02,22,.429,.07,3.78,timber)
  }
  // The lit approach leads from the ticket window to the boarding platform.
  for (let i=0;i<22;i++) {
    b(160.23+i*.49,.833,22,.47,.08,3.75,i%2?'#cc9064':'#be815c')
  }
  for (let i=0;i<5;i++) {
    b(168.55+i*.47,1.02+i*.17,22,.48,.205,3.78,timber)
  }
  for (const side of sides) {
    const z=22+side*1.79
    b(165.08,1.91,z,10.3,.112,.122,iron,rail)
    for (let i=0;i<7;i++) {
      const x=160+i*1.63
      b(x,1.43,z,1.18,.12,.12,cherry,{...rail,rz:Math.PI/2})
      b(x,2.084,z,.19,.19,.19,lemon,bulb)
    }
    b(160,2.34,z,.208,3.07,.21,cream)
  }
  for(let i=-5;i<=5;i++) {
    b(162.25,3.65,22+i*.36,5.02,.238,.36,i%2?cream:cherry)
    b(159.79,3.42,22+i*.36,.12,.235,.349,i%2?cream:cherry)
  }
  b(159.95,4.22,22,.22,1.01,4.16,gold)
  sign(159.812,4.22,22,4,.9,'SINCE 1927',cream,red,-Math.PI/2)
  light(161.25,2.93,22,'#ffbd68',5)
  light(159.24,3.02,18,'#ff9256',7)
}

export function cyclone(kit) {
  const track=samples()
  dynamics(track)
  kit.world.cyclone=track.map(({x,y,z,speed,bank})=>({x,y,z,speed,bank}))
  rails(kit,track)
  trestles(kit,track)
  tunnel(kit,track)
  liftSigns(kit)
  station(kit)
}
