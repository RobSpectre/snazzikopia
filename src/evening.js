// What the pets have to say for themselves, and what they did with the
// ornaments. src/story.js stays exactly as it is. None of this is Rob
// speaking, and none of it is a memory: it is the cast being the cast.
//
// Every line is 'Speaker|Line'. A list inside a list is one exchange, said in
// order. The bake copies this object into City.json under `evening`, and
// Source/Snazzikopia/SnazEvening.cpp reads it from there.

// Cards over a pet's head as Snazzica gets near a place. At most 90 letters.
const places = {
  home:['Fleur|This is my square. The tree is also mine. I’ve told it.'],
  irving:['Molly|I checked my grudge at the door. They gave me a ticket for it.',
    'Fleur|A whole basement of grudges. I could live here.',
    'Fleur|The goblin on the door asked for ID. I gave him a look. It was valid.'],
  townhall:['Molly|Door fourteen was a biscuit. There is no door fourteen anymore.',
    'Ada|The usher is a penguin! He dressed up for us!'],
  lpr:['Fleur|It’s in seven. I only have four feet.','Ada|I lost count. I’ll just wag.'],
  terminal5:['Fleur|I’ve found the best seat. It’s on somebody’s coat.'],
  carnegie:['Spookerton|People ask how to get to Carnegie Hall. I was carried.',
    'Ada|The sign says goats. I’ll wait.'],
  park:['Ada|This whole park is outside. Did you know about outside?',
    'Fleur|Snow in every direction. Somebody should be fired.'],
  brandy:['Molly|The top shelf is alphabetical. The bottom shelf is Fleur.',
    'Fleur|The badger has been polishing one glass all night. I could end that for him.'],
  picnic:['Fleur|An indoor palm tree. It’s a scratching post with ambition.'],
  bowery:['Ada|The music is very loud and I am very good.'],
  coney:['Ada|I know that gull. That gull owes me half a pretzel.',
    'Molly|The ticket taker is several gulls. I tipped each of them.'],
  jim:['Spookerton|A bat lantern. Distant cousin. We don’t speak.'],
  shed:['Molly|The whole theater is on wheels. Nobody tell Ada it’s a car.'],
  golf:['Spookerton|My estate. The flags are at half mast for whoever putted last.'],
  firehouse:['Fleur|They slide down a pole and get applause. I do it once, with a curtain.'],
  luna:['Ada|Everything here is spinning. Is it me? I don’t mind if it’s me.',
    'Molly|Sixty-one attractions. I packed for sixty-two.'],
  cyclone:['Fleur|I’ve fallen off a bookcase. It’s the same thing.',
    'Molly|The otter checks every lap bar twice. Can we keep him?'],
  sideshow:['Molly|Front row. I brought towels.'],
  marathon:['Fleur|Five boroughs, on purpose, with nobody chasing them.',
    'Molly|The starter is a tortoise. Nobody has ever gone early.'],
  // Only until she has the keys. Fleur is keeping something quiet.
  lot:['Fleur|An empty lot. How dull. Let’s not talk about it.'],
  shop:['Molly|I’ll need a second handpurse for the first handpurse.']
}

// Things worth a word between the stops. `at` is metres east and south, and
// within `reach` metres of it nobody talks about the nearest stop instead.
const sights = [
  {id:'rink',at:[-7,-63],reach:9,lines:['Ada|The moose stopped for me! I stopped for the moose! We’re still stopped!',
    'Fleur|A floor that leaves when you step on it. And they charge for this.']},
  {id:'quay',at:[2.2,20.6],reach:6.5,lines:['Fleur|Applause, just for arriving. This is how it should always be done.',
    'Molly|That little ferry only goes around in circles. She looks very happy.']},
  {id:'swim',at:[32.3,66.4],reach:7,lines:['Fleur|Three bears and one duck. Only the duck is serious about this.',
    'Spookerton|I would join them, but I have only just warmed the front half.']},
  {id:'trees',at:[23,-53],reach:7,lines:['Molly|Nine hundred dollars. It comes up to my chin.',
    'Ada|So many trees to choose from! I’ve chosen all of them! Twice!']},
  {id:'train',at:[52,-20],reach:16,lines:['Fleur|It shows up late, sits down and leaves again. I like the seven.']}
]

// Remarks on something that just happened. The game names the event.
const events = {
  pet:['Fleur|She does that for everyone.'],
  first:['Molly|One down. The bag says there are several thousand left.'],
  snowman:['Ada|He’s very calm. I like him.'],
  statue:['Fleur|A statue of me. Obviously.'],
  bowl:['Ada|A bowl! It’s empty! Is that the joke?'],
  lamp:['Fleur|Another lamp. We’ve talked about the lamps.'],
  high:['Spookerton|Higher. I’d like to look down on someone.'],
  hundred:['Molly|That’s a hundred pieces. The bag is not lighter. I weighed it.'],
  undo:['Molly|Take it out, put it back. You’d make a wonderful cat.'],
  heart:['Molly|Subtle.'],
  pumpkin:['Molly|Pumpkin, meet tree. Now nobody can make you take either one down.'],
  stolen:['Molly|I’ve moved the paperwork into the bag. We were never here.'],
  impound:['Ada|The officer said I was a good girl. He did not say it to you.'],
  bus:['Fleur|The bus knelt for me. Everyone saw.'],
  kart:['Molly|You drive the way Fleur lands. All confidence, then furniture.'],
  marathon:['Ada|You ran without a leash! In front of everyone!'],
  golf:['Spookerton|My grandfather played it in forty. He was also a snake.'],
  cyclone:['Molly|Your hair is facing the wrong way. It suits you.'],
  outfit:['Fleur|New coat. Turn around. Good. I’ll be shedding on it.'],
  sideshow:['Molly|We’re going to need the other towels.'],
  landed:['Ada|You went UP. Why did you go up? Don’t go up.'],
  // Things around the house, and the pigeons.
  sill_fleur:['Fleur|Facing the street. People need to see me not looking at them.'],
  sill_molly:['Molly|I measured. Mine is the same size. I checked twice and told no one.'],
  hearth:['Fleur|We voted. The fire is ours. You may look at it.'],
  couch:['Molly|Motion to fit everybody on the couch. Carried, four to nothing.'],
  record:['Spookerton|At last. A court musician who does not talk.'],
  present:['Ada|It was a box! It was a BOX!'],
  dish:['Ada|I have finished the food. I am reporting that there was food.'],
  knock:['Ada|Somebody’s at the door! It’s you! It was YOU!'],
  train:['Molly|We took the train. It was quicker.'],
  cave:['Spookerton|A modest summer palace. I shall winter in it as well.'],
  pigeons:['Molly|Gerald. That was a person.'],
  // She dresses up, and so does everybody else.
  outfit_snow:['Spookerton|Earmuffs. A bold choice for a gentleman without ears.'],
  outfit_encore:['Fleur|The bow stays. The photographer does not.'],
  outfit_gala:['Molly|I packed a spare. I packed nine spares.'],
  outfit_ada:['Ada|I am wearing a thing! Is it a snack?'],
  // The first wall she paints, and one a good deal later.
  paint:['Fleur|Wet paint. I’ll find out for myself, thank you.'],
  painted:['Ada|It changed color! Is it still ours?'],
  // `put_` and the id of any piece: the first time she sets one down.
  put_neoncat:['Fleur|My name in lights. Fine. My outline.'],
  put_neonmoon:['Spookerton|A moon with a switch. The other one should look into it.'],
  put_fishtank:['Fleur|Finally, something good is on.'],
  put_leopard:['Fleur|Leopard. That’s my mother’s side.'],
  put_nutcracker:['Ada|He showed me all of his teeth! I showed him mine!'],
  put_sheetghost:['Ada|There’s somebody under that blanket! It’s nobody! It’s more blanket!']
}

const idle = ['Spookerton|Nobody move. I’m basking.','Fleur|We can stand here. I bill by the hour.',
  'Ada|I made footprints! They’ve been following me all night!',
  ['Molly|Four sets of prints in the snow, and one long line.','Spookerton|The line is mine.']]

// The Paw-Height Caper. `at` is metres east and south, like src/world.js. Each
// spot is clear of walls, water, cars, props and the stop's own conversation.
// tests/evening.test.js walks round every one of them.
const caper = {
  opening:['Molly|There’s a bare patch on the tree in Tribeca. Exactly one cat tall.'],
  first:['Fleur|An ornament. At paw height. How strange. Keep walking.'],
  spots:[
    {stop:'brandy',name:'Brandy Library',at:[-9.35,-.14],lines:['Fleur|That was here when I got here. I got here first, but still.']},
    {stop:'picnic',name:'Brookfield',at:[-26.1,19.5],lines:['Molly|Palm trees don’t usually come with ornaments.','Fleur|They wash ashore.']},
    {stop:'magic',name:'Beauty & Essex',at:[15.7,11.6],lines:['Fleur|I pawned nothing. I was browsing.']},
    {stop:'bowery',name:'The Bowery',at:[22.76,1.46],lines:['Fleur|It’s merch.']},
    {stop:'coney',name:'Coney Island',at:[33,61.9],lines:['Molly|There’s sand on this one.','Fleur|Then it was the gulls.']},
    {stop:'jim',name:'Beetle House',at:[11.9,-4.9],lines:['Ada|This one smells like cat.','Fleur|Everything smells like cat. We’re very popular.']},
    {stop:'shed',name:'The Shed',at:[-22.7,-20.8],lines:['Ada|Clue. The thief is short.','Fleur|Rude.']},
    {stop:'golf',name:'Mini golf',at:[-53,65.6],lines:['Ada|Paw prints! They go in a circle! Oh. These are mine.']},
    {stop:'firehouse',name:'Firehouse',at:[-15,12],lines:['Spookerton|I have no paws. Strike me from the suspects, and note my posture.']}
  ],
  // The tenth is a bare hook on the festive tree, once she is back in Tribeca.
  hook:{name:'Our own tree',at:[-5,8.6],lines:['Molly|This hook’s empty. Somebody stole from the thief.','Ada|I’d like to speak to my lawyer. He’s a ball.']}
}

// A host's parting question, on the first visit only. She picks one of two
// replies. There is none at brandy, magic or picnic: leave those endings be.
const replies = {
  bowery:{ask:'Raveesonic|So. One dollar, or a really good story?',
    say:['One dollar.','I’m carrying a brownstone.'],
    hear:['Raveesonic|Coward. Enjoy the show.','Raveesonic|Coat check for the brownstone is also one dollar.']},
  coney:{ask:'Ada|Quick question. Do you have a sandwich?',
    say:['No, Ada.','Define sandwich.'],
    hear:['Ada|Okay. I’ll ask again in one minute.','Ada|Anything you’re holding.']},
  jim:{ask:'Beeteljim|Trick or treat? Answer carefully. It’s binding.',
    say:['Trick.','Treat.'],
    hear:['Beeteljim|Done. Check your pockets in March.','Beeteljim|Wonderful. It’s a pumpkin. It’s always a pumpkin.']},
  shed:{ask:'Basquiatrix|Would you like to report anything missing?',
    say:['Several vowels.','One mitten.'],
    hear:['Basquiatrix|They’re in the drawer. You may visit them.','Basquiatrix|We have four hundred. Describe your feelings about it.']},
  golf:{ask:'Spookerton Frightlord the Third|You may kneel, curtsy or hiss.',
    say:['Curtsy.','Hiss.'],
    hear:['Spookerton Frightlord the Third|Adequate. The boots did most of it.','Spookerton Frightlord the Third|Finally. A person of breeding.']},
  firehouse:{ask:'Doctor Stankman|One last test. Say something serious.',
    say:['No.','Serious.'],
    hear:['Doctor Stankman|Excellent. Textbook.','Doctor Stankman|It’s worse than I thought. Nobody hand her a whoopee cushion.']}
}

// Going back to a stop. The first reply always plays the old scene untouched.
const encores = {
  say:['Tell me again.','Just saying hi.'],
  home:{ask:'Fleur|Office hours. Ask me anything except about ornaments.',say:['Open the envelope again.','Just saying hi.'],hear:'Molly|Hi.'},
  brandy:{ask:'The bartender|Same table. I told everybody else it was haunted.'},
  picnic:{ask:'Boaty McBoatface|Back aboard. The log says you left four minutes ago. The log missed you.'},
  magic:{ask:'Abracodex|I knew you’d be back. That’s not magic. You left a lamp here.'},
  bowery:{ask:'Raveesonic|You’re still on the list. I wrote it in glitter. It doesn’t come off.'},
  coney:{ask:'Ada|You came back! I came with you! We both came back!'},
  jim:{ask:'Beeteljim|Good evening and happy October. I’ve had it extended.'},
  shed:{ask:'Basquiatrix|Someone turned in a whole sentence. It just says ‘Anyway.’'},
  golf:{ask:'Spookerton Frightlord the Third|You again. I’ve kept the throne warm. It’s my whole job.'},
  firehouse:{ask:'Doctor Stankman|Follow-up visit. Giggling? Snorting? Good. Do not recover.'}
}

// Once, at the finished lot. `all` or `some` goes in before the ending.
const scenes = {
  confession:[
    'Molly|Before you build anything else, Fleur has a statement.',
    'Fleur|I borrowed some ornaments from the tree in Tribeca. Allegedly. One for every stop.',
    'Snazzica|You don’t say.',
    'Fleur|A home needs a tree. You can’t just ask for one. People get suspicious.',
    'Spookerton Frightlord the Third|I was told nothing. I would have told everyone.',
    'Molly|There were ten. I made a list.',
    'Fleur|Nine were mine.',
    'Ada|It was round.',
    'Snazzica|Ada.',
    'Ada|I kept it safe. In my mouth. On and off.'
  ],
  all:['Fleur|You found every one. I have never felt so followed.'],
  some:['Molly|You missed a few. We went back for them.'],
  ending:[
    'Molly|All the ornaments are at the bottom. We did what we could reach.',
    'Fleur|It’s in your handpurse. Put it by a window. Mine.'
  ]
}

// Molly's list, in the order the strip shows it. Any piece in `any` counts,
// and so does any piece whose `use` is the one named.
const list = [
  {id:'windows',item:'two windows',need:2,any:['glass','clear','brass','stained','porthole','catwindow'],
    lines:['Fleur|A window. It needs a sill. It needs me on it.','Molly|And a second one. Thank you for remembering.']},
  {id:'sofa',item:'a couch',need:1,any:['sofa','couch','couchL','couchR'],
    lines:['Spookerton|A couch. I’ll take the middle. And the ends.']},
  {id:'hearth',item:'a fireplace',need:1,any:['fireplace'],
    lines:['Molly|A fireplace. I’ve scheduled a loaf for nine o’clock.']},
  {id:'bed',item:'a bed',need:1,any:['bed','bigbed'],
    lines:['Ada|A bed for me! I’ll sleep right next to it.']},
  {id:'light',item:'a light',need:1,any:['lantern','candle','lights'],use:'lamp',
    lines:['Fleur|Leave a light on. We see in the dark. Guests don’t.']},
  {id:'tree',item:'a tree',need:1,any:['tree','fir','pawtree'],
    lines:['Fleur|The tree’s up. Nobody touch the low ones.']}
]
const finished = ['Molly|That’s the list. Except the last thing.','Fleur|Read it.','Molly|Get everybody home.',
  'Ada|We’re home! Tick it! Tick it!']

// What the pets would like to see in her house, in the order the journal keeps
// them. `id` is the event above that holds the remark for when it comes true,
// `want` the line at the top of the screen, `item` the row in the case file.
const wishes = [
  {id:'sill_fleur',who:'Fleur',item:'Fleur on a windowsill',want:'Fleur would like a windowsill.'},
  {id:'sill_molly',who:'Molly',item:'Molly on hers. Same size.',want:'Molly would like one too. Same size.'},
  {id:'dish',who:'Ada',item:'Ada and a full dish',want:'Ada would like something in a dish.'},
  {id:'cave',who:'Spookerton',item:'Spookerton by his cave',want:'Spookerton would like a cave.'},
  {id:'hearth',who:'Fleur',item:'Two pets, one lit fire',want:'Fleur would like a fire, and company.'},
  {id:'couch',who:'Molly',item:'Everybody on one couch',want:'Molly would like you all on one couch.'},
  {id:'record',who:'Spookerton',item:'A record for Spookerton',want:'Spookerton would like some music.'},
  {id:'present',who:'Ada',item:'A present, opened near Ada',want:'Ada would like to open a present.'}
]

// The second leaf of the Snazzidex. `later` covers what comes after the date,
// and `trace` stands in for a suspect she has yet to meet at `stop`.
const casefile = {
  suspects:[
    {who:'Fleur',says:'Denies everything, including the question.',stamp:'CONFESSED'},
    {who:'Molly',says:'Took the minutes. Would like them back.',stamp:'WITNESS'},
    {who:'Ada',says:'Very helpful. One cheek is suspiciously round.',stamp:'CONFESSED',
      stop:'coney',trace:'Small prints. Whoever it was, they were running.'},
    {who:'Spookerton',says:'No paws. Loud about it.',stamp:'CLEARED',
      stop:'golf',trace:'One long line in the snow. No feet to go with it.'}
  ],
  later:'Molly has folded this half of the page over. It only says ‘later.’',
  filed:'Filed by Molly. Sat on by Fleur.'
}

// The twelve walkers, by look. Each already has a hello of their own in
// src/people. These come after it, dealt so that nobody repeats themselves
// until everything has been said.
const neighbours = {
  slice:['Twenty-nine minutes. Don’t talk to me. Okay, talk to me.','There were eight slices when I left. That’s all I’ll say.'],
  carmen:['He gave himself a raise. We’re out of tuna.','Coffee’s a dollar. Compliments go to the manager.'],
  amina:['It gets its own seat. It’s the one with the ticket.','There’s one note where the whole train looks up. I live for it.'],
  dev:['That’s Biscuit, that’s Waffle, that one’s just here for the ride.','Nobody pulls. We all disagree very slowly.'],
  zuzu:['I drew Santa a map. It’s mostly our block.','I can hold my breath for a whole red light.'],
  murray:['The job’s seasonal. The beard’s a commitment.','Somebody left me cookies on a fire escape. This city’s all right.'],
  dot:['It could still be a hat. For somebody with a very long head.','I dropped a stitch on Hudson Street. If you see it, leave it.'],
  ellis:['Hold still. You’re my best work and you keep blinking.','A cat sat for me once. She asked for changes.'],
  stavros:['Fourteen inches by midnight. Or two. Weather has moods.','I salt, it snows. We’ve got an understanding.'],
  bea:['Gerald says hello. The others are being weird about it.','They only sit on people they like. Or statues.'],
  nico:['I measured the tree. I measured the door. Different days.','If I trim the top it’s a bush. If I don’t it’s a lawsuit.'],
  kofi:['My watch says rest day. My watch isn’t the boss of me.','I got passed by a hot dog on the bridge. A man dressed as one. I hope.']
}

// Small things she can do for six of them, in the order the journal keeps
// them. Hearing the ask is agreeing to it. There is no hurry and no way to
// get one wrong. `at` is metres east and south, like the ornaments. `hint` is
// what the case file knows beforehand, and `errand` is what the paper slip
// says while it is on her mind.
const favours = [
  {who:'dot',hint:'Knits, and has lost the other end of it.',gift:'longhat',look:'yarn',at:[-4.2,-13.9],errand:'Red yarn, near the Town Hall',
    ask:'My yarn rolled off toward the Town Hall. It’s faster than it looks.',
    found:['Molly|Found it. It was hiding in plain red.'],
    thanks:'You found it. Then the hat’s yours. It got a little out of hand.'},
  {who:'bea',hint:'Has every pigeon but one.',gift:'gerald',look:'pigeon',at:[-4,-31.8],errand:'Gerald, at Carnegie Hall',
    ask:'Gerald left in a huff. This one’s Steve. Try Carnegie Hall. He thinks he’s booked.',
    found:['Molly|I said please and he got in the bag. He has notes about the bag.'],
    thanks:'He says thank you. He posed for this. He’d like it near a window.'},
  {who:'slice',hint:'Has one pie too many for his feet.',gift:'latepie',stop:'bowery',errand:'One pie, to the Bowery',
    ask:'This pie’s for the Bowery. My feet are for tomorrow. Would you?',
    found:['Molly|Delivered. Raveesonic timed it. Thirty-one minutes. So it’s free.'],
    thanks:'Thirty-one? I respect that. Here’s one for the house. I only had a slice.'},
  {who:'zuzu',hint:'Would like to make a bet.',gift:'sled',piece:'snowman',errand:'Build a snowman',
    ask:'Bet you can’t build a snowman before I finish my cocoa.',
    found:['Molly|That’s the bet won. Be nice about it. She’s nine.'],
    thanks:'Okay. He’s better than mine. You get my sled. It only goes down.'},
  {who:'ellis',hint:'Needs somebody to hold still.',gift:'easel',still:5,errand:'Stand still beside him',
    ask:'Give me five seconds. Nobody ever does.',
    thanks:'There. That’s you, but quieter. Keep it. Keep the easel too.'},
  {who:'carmen',hint:'Is short one orange cat.',gift:'register',look:'cat',at:[-2.8,9.6],errand:'An orange cat, by our big tree',
    ask:'This is the night manager. The day manager walked out at noon. Try the big tree.',
    found:['Fleur|He’s on his break. He’s been on it since noon. I’ve told him to hire me.'],
    thanks:'He’s back. He wants an office. Take the register. He’s asleep on it.'}
]

// The post, once she has a gate for it to come through. Molly reads it out.
const notes = [
  'Molly|Dot left a note. ‘It isn’t a hat. It fits a doorknob beautifully.’',
  'Molly|From Marcello. ‘Housewarming pie. Thirty-one minutes. I ate a slice on principle.’',
  'Molly|Murray writes, ‘You were on the nice list. I checked it twice. Then a goat ate it.’',
  'Molly|Bea’s left a note. ‘Gerald would like to see the roof. He’s thinking of moving.’',
  'Molly|Raveesonic loves the acoustics. ‘The neighbors will too. Eventually.’',
  'Molly|From Beeteljim. ‘Happy housewarming and happy Halloween. There’s still time for candy.’',
  'Molly|From Basquiatrix. ‘We found one more vowel. It’s an O. We think it goes in home.’',
  'Molly|Abracodex writes, ‘I made your moving boxes disappear. I’m still looking for them.’',
  'Molly|Doctor Stankman made a house call. ‘Laughter in the walls. I’d leave it there.’',
  'Molly|From Boaty McBoatface. ‘I came in person. The East River has rules about parking.’'
]

// The Keepsakes shelf, in save order. A locked tile shows the hint.
const keepsakes = [
  {id:'pawtree',hint:'After the lot'},
  {id:'longhat',hint:'Ask Dot'},
  {id:'gerald',hint:'Ask Bea'},
  {id:'latepie',hint:'Ask Marcello'},
  {id:'sled',hint:'Ask Zuzu'},
  {id:'easel',hint:'Ask Ellis'},
  {id:'register',hint:'Ask Carmen'}
]

export const evening = { places, sights, events, idle, caper, replies, encores, scenes, list, finished, wishes, casefile, neighbours, favours, notes, keepsakes }
