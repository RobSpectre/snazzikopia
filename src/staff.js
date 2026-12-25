// The people who work tonight. Everybody who has ever spoken without a body
// gets one here, with a name, a post they keep and a mark they step up to
// while they talk. SnazStaff.cpp moves them. Metres east and south.
//
// yaw turns from facing south towards east, in radians, like every other rig.
// from and until are steps of the date: they are there from the first and gone
// at the second.
import {bartender,doorGoblin,sound,ticket,usher} from './people/staff-a.js'
import {balcony,gate,marshal,operator,starter} from './people/staff-b.js'

const west=.42, east=-.45

export const staff=()=>[
  {id:'staff-bartender',name:'The bartender',actor:bartender(),posts:[
    {stop:'brandy',post:[-9.6,-4.3],mark:[-9.84,-3.27],yaw:.15,markYaw:east,move:'step'}]},
  {id:'staff-ticket',name:'The ticket taker',actor:ticket(),posts:[
    {stop:'coney',post:[34.16,57.73],mark:[34.16,57.73],yaw:-.1,markYaw:east,until:5,move:'step'},
    // Ada does the talking from here on. He sees to the sandwich.
    {stop:'coney',post:[28.6,57.3],mark:[28.6,57.3],yaw:-.5,markYaw:-.5,from:5,move:'step'}]},
  {id:'staff-usher',name:'The usher',actor:usher(),posts:[
    {stop:'townhall',post:[-14.9,-20.8],mark:[-10.2,-17.5],yaw:.35,markYaw:west,move:'slide'},
    {stop:'carnegie',post:[-14.9,-38.8],mark:[-10.2,-35.5],yaw:.35,markYaw:west,move:'slide'},
    {stop:'sideshow',post:[12.16,57.73],mark:[12.16,57.73],yaw:-.2,markYaw:east,move:'step'}]},
  {id:'staff-doorgoblin',name:'The door goblin',actor:doorGoblin(),posts:[
    {stop:'irving',post:[18.9,-20.8],mark:[14.16,-17.57],yaw:-.35,markYaw:east,move:'scamper'}]},
  {id:'staff-sound',name:'The sound engineer',actor:sound(),posts:[
    {stop:'lpr',post:[-27.3,-1.5],mark:[-27.3,-1.5],yaw:.3,markYaw:west,move:'step'}]},
  {id:'staff-operator',name:'The operator',actor:operator(),posts:[
    {stop:'cyclone',post:[157.16,21.73],mark:[157.16,21.73],yaw:-.1,markYaw:east,move:'step'}]},
  {id:'staff-balcony',name:'The balcony attendant',actor:balcony(),posts:[
    {stop:'terminal5',post:[-24.84,-35.57],mark:[-24.84,-35.57],yaw:-.1,markYaw:east,move:'step'}]},
  {id:'staff-gate',name:'The gatekeeper',actor:gate(),posts:[
    {stop:'luna',post:[86.16,57.73],mark:[86.16,57.73],yaw:-.1,markYaw:east,move:'step'}]},
  {id:'staff-starter',name:'The starter',actor:starter(),posts:[
    {stop:'golf',post:[-51.84,61.73],mark:[-51.84,61.73],yaw:-.1,markYaw:east,until:8,move:'step'},
    {stop:'marathon',post:[-30.84,39.73],mark:[-30.84,39.73],yaw:-.1,markYaw:east,move:'step'}]},
  {id:'staff-marshal',name:'The marshal',actor:marshal(),posts:[
    {stop:'park',post:[-4.84,-54.27],mark:[-4.84,-54.27],yaw:-.1,markYaw:east,move:'step'}]}
]
