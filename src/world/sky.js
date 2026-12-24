// A fixed sky dome for the ride cameras. Every component is scenery only,
// tagged for the sky draw batch so the tiny lights need no individual actors.
export function nightSky({b}) {
  const light={sky:true,shape:'oval',glow:true}
  const tau=2*Math.PI
  // A local sequence keeps the constellations fixed as the streets change.
  let state=12251927
  const random=()=> (state=(Math.imul(1664525,state)+1013904223)>>>0)/4294967296
  const colors=['#bccfff','#fff1dc','#90b2ff','#d6ccf8','#ffcfa1','#91e8ef']

  // From midway up the lift, the moon hangs to the left of the chain.
  const moon=[252,109,225], observer=[183,15,32], size=9.3
  const eye=observer.map((v,i)=>v-moon[i])
  const normal=eye.map(v=>v/Math.hypot(...eye))
  const run=Math.hypot(normal[0],normal[2])
  const right=[normal[2]/run,0,-normal[0]/run]
  const up=[normal[1]*right[2],run,-normal[1]*right[0]]
  b(...moon,2*size,2*size,2*size,'#ffe0ac',light)
  // Shallow, tangent ellipsoids suggest the lunar seas and tiny impact
  // craters without changing the round silhouette from the other rides.
  for(const [u,v,r,color] of [
    [-3,3.8,2.65,'#d2b392'],[-1.8,3.2,2.1,'#ceb390'],[-.5,4.1,1.4,'#d6ba99'],
    [3.8,1.9,2.2,'#d6bc9d'],[4.8,.84,1.7,'#ddbb96'],[2.8,-1.2,.88,'#e1c59a'],
    [-4.9,-2.1,.95,'#d8b99a'],[-3.5,-3.1,.53,'#e1c59a'],[1.5,-5.8,1.21,'#e8c198'],
    [-.4,-4.6,.49,'#fff7d9'],[.4,-4.9,.47,'#fff1c0'],[-4.17,5,.82,'#ffebbd']
  ]) {
    const d=Math.sqrt(size*size-u*u-v*v)
    const n=normal.map((e,i)=>(d*e+u*right[i]+v*up[i])/size)
    const p=moon.map((e,i)=>e+n[i]*(size-.09))
    b(...p,.44,r,r,color,{...light,ry:Math.atan2(-n[2],n[0]),rz:Math.asin(n[1])})
  }

  // Staggered rings of equal angular cells keep all views populated. Vary
  // radius and elevation within each strip so stars never line up in rows.
  for(let band=0;band<7;band++) {
    const count=100-4*band
    for(let i=0;i<count;i++) {
      const a=tau*(i+random()*.84+band*.38)/count
      const y=54+(band+random())*29
      const r=Math.sqrt((325+random()*25)**2-y*y)
      const x=90+r*Math.sin(a), z=30+r*Math.cos(a)
      const v=[observer[0]-x,observer[1]-y,observer[2]-z]
      if(v.reduce((s,k,j)=>s+k*normal[j],0)>.994*Math.hypot(...v)) continue
      const color=colors[Math.floor(random()*colors.length)]
      if(random()<.042) {
        // A rotated centre and two tapered rays form a four-point glint.
        const d=.83+random()*.58
        b(x,y,z,d,d,d*.63,color,{sky:true,shape:'soft',glow:true,rz:Math.PI/4,ry:a})
        b(x,y,z,d*.263,d*4.6,d*.28,color,light)
        b(x,y,z,d*3.37,d*.255,d*.28,color,{...light,ry:a})
      } else {
        const d=.36+random()**2*.96
        b(x,y,z,d,d,d,color,light)
      }
    }
  }

  // Slim layers of moonlit cirrus, trailing off in opposite directions.
  for(const [a,y,r,width] of [
    [.362,71,272,44],[.866,84,298,49],[1.48,58,308,57],[2.062,78,290,37],
    [2.893,96,285,46],[3.3,61,303,69],[3.96,74,279,51],[4.35,95,312,38],
    [5.17,62,294,73],[5.53,83,281,56],[6.09,67,309,42]
  ]) {
    for (const [dx,dy,length,h,color] of [[0,0,1,1.53,'#2b3556'],[-.25,1.07,.47,.74,'#2f375b'],
        [.28,-1.64,.78,.81,'#29335a'],[.66,-2.18,.29,.44,'#2d3962']]) {
      const x=90+r*Math.sin(a)+dx*width*Math.cos(a)
      const z=30+r*Math.cos(a)-dx*width*Math.sin(a)
      b(x,y+dy,z,length*width,h,2.6,color,{...light,ry:a})
    }
  }
}
