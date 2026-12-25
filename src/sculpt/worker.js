import {parentPort} from 'node:worker_threads'
import {sculptJoint} from './joint.js'

parentPort.on('message',({planned,i})=>{
  const lods=sculptJoint(planned,i,3)
  parentPort.postMessage(lods,lods.flatMap(l=>Object.values(l).map(a=>a.buffer)))
})
