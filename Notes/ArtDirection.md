# Snazzikopia character bible

A handmade stop-motion toy cast, photographed at night in the snow. Think needle felt, wool, enamel and glass eyes on a real armature. Contract fields (`skin`, `k`, `cut`, `paint`, `fuzz`, `rough`, `clump`, `detail`) refer to the sculpt pipeline in `src/sculpt/`.

Axes: metres, faces +Z. **+X is the character's own left, screen right in a front view.** For Snazzica the joints named `armL`/`left` sit at −X. Overall heights and joint pivots stay as they are in today's source. Only what hangs on them changes.

## 1. Rules for everybody

**Read at 2 cm per pixel.** On the walking camera at 1280×720 Snazzica is about 95 px tall (Previews/Traffic.png), and about double in conversations. So:
- Silhouette devices are at least 12 cm. Colour blocks are at least 8 cm. Anything under 4 cm is a close-up reward.
- The camera looks down. Hair, hat, shoulders and back get the most pixels. Give every one a clear top and a back worth seeing.
- Test each as a flat black shape from the front, from three-quarters above and from behind. If two could be confused, push the hook.

**Shape language.** One dominant shape per character, broken once by an asymmetric accent. Straight against curved: a flat sole, a crisp hem or a firm jaw beside every soft form. Pinch the ankles, wrists, neck and waist. No limb is a cylinder: thigh > knee < calf > ankle, with 25–35% taper.

**Proportions.** Humans about 2.7 heads tall, Snazzimon 2–2.5, cats and dog with the head about 45% of standing height. Eyes sit at or just below the middle of the head, never in the upper third. Keep eyes, nose and mouth in one tight triangle and leave the forehead and cheeks calm. A small chin and a jaw plane stop a head being an egg.

**Eyes, the most expensive thing on the character.** `skin:null`, `detail:'gloss'`, `rough` .08.
1. Sink a `cut` socket 1 cm into the face so the eye sits behind lids.
2. Dark rim, base iris, brighter lower crescent, pupil at 50–60% of iris width.
3. Keep the `gaze()` lights on every eye in the game: large catchlight at (−.13w, +.16h), 20% of the width. Small one at (+.11w, −.09h). Same side on both eyes. Only the catchlights glow.
4. A thick upper lid line, 10–12% of eye height, heavier at the outer corner. A thin lower lid in the skin or fur colour.
5. `lids` joint: closed shells 4 mm proud, with a curved lash line so a blink looks like a smile. `brow` joint: separate, 2–3 cm thick, one 1 cm higher than the other.

Humans show a sliver of sclera on both sides. Animals show almost none.

**Fur is clumps, in three sizes.**
- Large: 8–14 authored tufts that break the outline (cheeks, crown, chest, elbows, tail), 8–16 cm long. S-curved, wide root, one sharp tip, never evenly spaced.
- Medium: `clump` .010–.022 along a `flow` that starts at the nose and runs back and down.
- Small: `detail:'fur'`. The material does this. Do not model it.

Markings are `paint:true` with `feather` .012–.02, not extra spheres. Short fur on muzzle and paws (`clump` .004), long on ruff and tail.

**Hands, paws, shoes.** Paws have three toes with creases (`cut` 6 mm), a heel and a visible pad on lift. Human hands are a mitten palm, separate thumb and three finger ridges, slightly curled. Shoes have a sole with thickness, a heel and a toe spring. Weight sits on one hip.

**Costume has thickness.** Every garment ends in a 1.5–2.5 cm rolled hem, with a shadow gap beneath. Three layers minimum. Two or three big folds at elbows and waist, none elsewhere. Seams, buttons and buckles are crisp shells with `skin:null`.

**Value and colour.** 60% base, 30% second, 10% accent. Three value groups, with the lightest or most saturated next to the face. Night light eats the dark end: **nothing larger than a pupil goes below about `#241c30`**. Black clothes are ink-plum with a lighter edge (`#5a4668`) on hems and shoulders. Paint a gentle gradient, darker toward the feet, with warm blush on noses, ears, knuckles and knees.

| Surface | detail | fuzz | rough | clump | k |
| --- | --- | --- | --- | --- | --- |
| Pet fur | fur | 1 | .9 | .012–.022 | .03 |
| Muzzle, paws | fur | .7 | .85 | .004 | .02 |
| Human skin | none | .15 | .65 | 0 | .03 |
| Sculpted hair | fur | .25 | .45 | .008 | .014 |
| Wool, felt | knit | .55 | .92 | 0 | .012 |
| Denim, canvas | denim | .2 | .85 | 0 | .010 |
| Leather | leather | 0 | .42 | 0 | .008 |
| Metal, studs | metal | 0 | .25 | 0 | skin:null |
| Nose, eyes, enamel | gloss | 0 | .08–.2 | 0 | skin:null |

**Avoid.** Visible spheres and sausages. Petal-shaped hair. Mirror symmetry. Glow on clothes. Pure black, pure white, equal amounts of every colour. Frowning brows on friends: today's flat inward brows make everyone look cross. Realism, teeth rows, veins, wet skin.

## 2. The date

### Snazzica
**Hook:** two big copper space buns, a heart-shaped head, one asymmetric bag. An inverted triangle on chunky boots. **Height** 2.04 to the bun tops. Pivots: head (0,1.177,0), arms (±.263,1.063,0), legs (±.139,.63,0).
**Palette:** skin `#ffc49d`, blush `#f08f7c`, hair `#992e1b` / `#c4492a` / `#d5662c` / highlight `#ffad66`, ink-plum dress `#2e2338`, edge `#5b3552`, scarf `#e2255a`, lips `#c73359`, gold `#ffb957`, silver `#d3dfeb`, bag `#6b3a5a`.
**Face:** round cheeks into a small definite chin. Grey-green eyes (`#678274`, crescent `#9dc0a4`), 20% larger than today, lifted black wing, copper-brown brows with the outer end high. Small upturned nose with a gold ring in her own right nostril. Half smile, higher on her own left.
The bag hangs on her own left hip from the opposite shoulder.
**Signature:** (1) Buns wound from 3–4 thick ropes of hair with raspberry ties, one escaped wisp each. Loose tapered curtain bangs from a centre part, long face locks to the jaw, cheeks clear. Hair is broad S-curved ribbons, never petals. (2) Silver-edged black coffin drops with a cross, hanging free of hair and scarf. (3) Black-rose forearm tattoos as `paint`, below a puffed sleeve.
**Secret:** the handpurse clasp is a tiny brownstone door.
**Idle:** nudges a snowflake off her nose, taps a boot to music nobody else hears, checks the purse and closes it fast. **Emote:** both fists up, bounce, buns lag a beat.
**Personality:** delighted by spooky things and perfectly deadpan about it.

**Outfits.** The buns, bangs, earrings, face and bag stay visible in all three.
- **Snow Day.** A marshmallow bell. Quilted ice coat `#63d6ea`, seams `#1f77a0`, cream shearling `#fff9e1` 5 cm thick at hem, cuffs and collar. Knit hat with **two holes for the buns** and a pom-pom between them. Mittens on a string. Secret: one mitten has a felt cat face.
- **Encore.** Sharp triangles. Raspberry moto jacket `#ed2b83`, ink lapels `#2b1d3a`, chrome studs `#d0e7f5`, pleated tartan, fishnet knees, a huge stage bow beside her own left bun. Tattoos show. Secret: BOO embossed on one boot sole.
- **Midnight Gala.** An upside-down tulip. Iris velvet `#5a43b0` over `#3a2878`, two scalloped tiers with gold `#ffc251` piping, star-map embroidery, elbow gloves, gold comb between the buns. Secret: she kept the boots.

### Rob
**Hook:** a goblin's green hat with two horns, a big beard, a shirt full of pumpkins, sturdy boots. A lamp-post with a hug. **Height** 2.06 with the horns. Pivots in `src/people/rob.js`.
**Palette:** skin `#f2a67c`, hair `#33231f`, beard `#4b352e` with silver `#978c84` and ash `#6d5c53`, hat `#86dc23`, stitching `#141018`, shirt `#1a1d2e`, pumpkins `#ef4b1b` / `#ff8a1f`, buttons `#c3d5e3`, denim `#3f5488`, knee patch `#44dfbc`.
**Face:** bright blue eyes `#1987c4` with a `#81e8ff` crescent, smile creases from the lower lids. Thick eyebrows, one raised. Soft nose. Full beard down to the collar, silver where it falls forward. Crooked grin, a sliver of teeth, a dimple on his own left.
**Signature:** (1) Black spiky stitching on the cuff of the hat. It spells nothing. (2) Pumpkins printed all over a loose camp shirt, no two with the same grin. (3) Bare forearms in any weather, lime laces.
**Secret:** two ticket stubs stick out of his back pocket.
**Idle:** rubs his hands, rehearses a joke silently, laughs at it. **Emote:** arms wide, then a hand on his heart.
**Personality:** hopelessly sincere, one joke past where he should have stopped.

## 3. The pets

All four must be recognisable from the back at 60 px. Ears, tails and fur edges do that work. Shared cat and dog pivots: head (0,.568,.174), tail (0,.424,−.365), front legs (±.141,.35,.155), hind legs (±.141,.35,−.259).

### Fleur
**Hook:** sleek S-curve, tall ears set wide, thin question-mark tail. A comma. **Height** 1.15 at the ear tips. Narrower than Molly: chest .36 wide, visible waist, long neck.
**Palette:** tortoiseshell `#4a2f34` base, ink `#2c2434` patches, ginger `#d57b39`, apricot `#f6b785`, honey `#ffce84`, collar `#8040ad` / `#d398ff`, nose `#e65b78`.
**Face:** a cat's wedge with real cheekbones. Gold eyes (`#a25c24`, `#f6a32e`, `#ffe594`) with upper lids at three-quarters: she is judging. Own right: ink ear, ginger brow, ink cheek. Own left: ginger ear, dark brow, ginger cheek. A thin apricot flame between the eyes. Three fine whiskers per cheek, one eyebrow whisker.
**Signature:** (1) Split tortie mask, with brindled broken patches along the back. (2) Apricot toes on all four paws, one sock higher than the rest. (3) Purple collar with a heart tag. Keep the lip and envelope bite point at (0,.655,.524) clear.
**Secret:** a tiny red ornament hook caught in her tail fur.
**Idle:** sits, wraps tail over toes, slow blink. Pushes an invisible glass off a table. **Emote:** chin up, one paw forward, tail tip flick.
**Follow and fight:** leads slightly ahead as if it were her idea. Pounces from out of frame, then washes a paw.
**Personality:** the tour manager. Your itinerary was forty minutes late and it is finally warm.

### Molly
**Hook:** a snowball with a plume. Round, low, deep ruff, fat tail carried high with a white tip. **Height** 1.17. Chest .46 wide, short legs half hidden by belly fur.
**Palette:** warm white `#fff8e6`, shadow `#f3dfc6`, ginger `#d57b39`, ink `#2c2434`, collar `#38cbbb` / `#96ffdf`, ears `#ff9981`, nose `#e65b78`.
**Face:** wide and soft, chubby muzzle. Big round green eyes (`#296f64`, `#61c598`, `#b9f9a6`), fully open. Own right: ink ear over a ginger cap and cheek. Own left: ginger ear over an ink cap and cheek. Broad white blaze between. Tiny raised pale brows: permanently about to say something reasonable.
**Signature:** (1) Three-tier ruff over the teal collar. (2) Black and ginger saddle in two clean islands. (3) White socks with pink toe beans.
**Secret:** a folded to-do list tucked under her collar, everything ticked but one.
**Idle:** kneads the snow, looks into the handpurse, sneezes and looks offended. **Emote:** full loaf, then a headbutt.
**Follow and fight:** trots at Snazzica's heel, closest of the four. Produces exactly the right thing from the bag.
**Personality:** the quartermaster. Quiet, prepared, voted to give you fifteen more minutes.

### Ada
**Hook:** a shaggy mop with drop ears, a curled plume over the back and a ring of spikes. A square little bulldozer. **Height** 1.07. Broad chest, short straight legs with feathered feet, skirt of fur to mid-shin.
**Palette:** cream `#f5e9d9`, white `#fff9ef`, silver `#c8c3bb`, ash `#959497`, slate `#66636b`, ear soot `#3d373f`, mask `#6b574d`, collar `#241c30`, pink `#ff2689` / `#ff79b9`, steel `#d8e7f3`, tag `#19654c`.
**Face:** shaggy fringe parted off-centre, framing but never covering the eyes. Warm brown eyes (`#4a2b27`, `#a2603d`, `#d89159`), the largest of the pets, damp and hopeful, inner brows raised. Big soft black nose. Undershot jaw with **one large curved fang rising on her own left (+X, screen right)** and two tiny incisors. Moustache and beard in 6–8 long clumps.
**Signature:** (1) The fang. (2) Black collar with pink edges, steel studs in front and nine cone spikes behind, clear of the fur. (3) White plume flopping forward over a grey saddle.
**Secret:** a crumb of soft pretzel in her beard. She knows.
**Idle:** head tilt with ear lag, sniffs three spots, sits on Snazzica's foot, whole-body shake. **Emote:** play bow, tail helicopter, rear wiggle.
**Follow and fight:** gallops ahead, looks back, waits. Plants all four feet and barks so hard she hops.
**Personality:** head of security, soft as butter. She checked. You smelled happy.

### Spookerton Frightlord the Third
**Hook:** a high swan neck over banded coils: a scarf that became a duke. **Height** 1.15 at the crown, coil 1.7 across. Head pivot (.18,.872,0), tongue (.18,.947,.36).
**Palette:** coral `#ff7545`, ink `#2a2138`, butter `#ffd586`, milk `#fff6de`, throat `#ffe7a6`, gold `#ffb548`, tongue `#e84258`. Glossy, not furry: `rough` .38, `fuzz` 0, fine scale pattern as `paint` on the head only. Dark, butter and coral bands with crisp edges.
**Face:** a rounded, slightly squared snout, broad jowls, wide smug mouth line lifted at the ends. Gold eyes under heavy half-lids, with butter brow ridges. The coral saddle over the crown reads as a widow's peak.
**Signature:** (1) Tilted miniature gold crown, held on with elastic. (2) Ivory ruff collar just under the jaw, thin, 8 pleats. (3) Forked tongue as punctuation.
**Secret:** the crown is a bottle cap from the Coney boardwalk.
**Idle:** slow sway, inspects his own tail as if meeting it, yawns. **Emote:** rises 10 cm, closes his eyes, single regal nod.
**Follow and fight:** glides last and is never seen hurrying. Loops around the opponent and introduces himself at length.
**Personality:** hereditary golf royalty. He has nowhere to be.

## 4. The Snazzimon

Collectible rivals: more extreme shapes, one glowing element each, a friendly face underneath. Raise inner brows and soften snarls into grins. Today's joints stay, including `tail` and `tailTrim`.

**Raveesonic** (Bowery, 2.07, head y .946). *Pear on speaker fists.* Fur `#4a4585`, muzzle `#9483cf`, aqua `#51ffd7`, rose `#ff569b`, lilac `#b094f9`, gold `#ffb548`. Amber eyes, one cocked ear. **Signature:** crest cut like an equaliser, five unequal blades. Wrist woofers with a real cone, rubber surround and dust cap that pump on the beat. Fluffy bell-bottom ankles. **Glow:** brow chevrons only. **Secret:** a coat-check ticket, number 001, behind one headphone. **Idle:** nods off-tempo, corrects itself, offers you one earcup. *The bouncer who wants you to like the band.*

**Abracodex** (Essex, 2.05, head y 1.257). *An exclamation mark.* Velvet `#2d3358`, satin `#4a5a80`, frost `#d5edff`, silk `#fff5dc`, cyan `#49aaff`. Long-limbed black cat in tails, big ice eyes, white mutton-chops and a real cravat. **Signature:** oversized leaning topper with a satin band and diamond. Swallowtail coat with a cyan lining. Spats. **Glow:** hat diamond and wand tip. **Secret:** white rabbit ears rise from the hat when he looks away. **Idle:** rolls a coin over his knuckles, vanishes it, panics, finds it behind his ear. *He can make anything disappear and prefers when two people stay.*

**Beeteljim** (Beetle House, 2.02, head y 1.221). *A top-heavy scarab with a hedge for hair.* Stripes `#3a3350` and bone `#fff5dc`, mane `#43db72` / `#22ae5c` / `#88ee69`, face `#3f9f62`, muzzle `#b8e79c`. Yellow mismatched eyes, one pupil smaller, enormous delighted grin. **Signature:** seven windswept leaf-curls of hair. A pinstripe jacket with wing-case tails and a wide collar, bones as embroidery. Tiny pumpkin buttonhole. **Glow:** none but the pumpkin. **Secret:** his calendar page says October 86. **Idle:** pops a collar, a moth flies out, he waves to it. *Has never accepted a date after Halloween.*

**Basquiatrix** (The Shed, 1.96, head y 1.178). *Two swinging hat horns and giant shoes.* Azure `#2373c2`, gold `#ffb548`, ruby `#ef334b`, teal `#24b793`, plum `#d62777`, paint-white face `#fff9ec`. One azure eye and one plum, drawn-on lashes, soft red nose, a wobbly open smile. **Signature:** patchwork canvas suit with raw stitched edges and big brush-mark `paint`. Three-point crown across the chest. Bells that swing late. **Glow:** none. The bells are polished brass. **Secret:** a lost-and-found tag on the back reads VOWELS. **Idle:** frames you with both hands, paints a dot in the air, steps back to admire it. *An art critic who loves everything.*

**Boaty McBoatface** (picnic, 2.01, head y .968). *A tugboat on puppy legs.* Hull `#34467a`, keel `#5a6484`, deck `#b7cce8`, ivory `#fff5dc`, port red `#f44355`, starboard mint `#51ffd7`, brass `#ffb548`. Real planked hull with a bow wave lip, not discs. Bridge windows form the brow, the eyes shine through below, bow fender for a nose and moustache. **Signature:** twin deck guns that fire confetti and droop when sad. Rope bumpers and life rings. A funnel that puffs with his mood. **Glow:** portholes and masthead. **Secret:** a tiny picnic blanket flies as the ensign. **Idle:** rocks as if afloat, toots, looks embarrassed. *A captain who logs romance as weather.*

**Doctor Stankman** (firehouse, 2.05, head y 1.154). *Bat ears over a boxy coat.* Fur `#a85c78`, shade `#743e51`, lilac `#dc899f`, coat `#b9774a`, tape `#ded663` / `#fff5dc`, boots `#3a2f45`. Amber eyes, bat-dog snout, buck fangs, one bent ear tip. **Signature:** stiff bell-shaped turnout coat with a clear reflective grid. Stethoscope looped over the air tank. Red helmet hung at the hip. **Glow:** none. The tape is simply very bright. **Secret:** his radio is a rubber chicken in a holster. **Idle:** sniffs the air, writes a prescription, eats it. *Treats every joke as an emergency and is thrilled by it.*

## 5. Obsidian Absurd

**Hook:** a sea crown of shells over a waterfall of copper hair, tapering into a mermaid tail. A torch. **Height** 2.35 with the spires. Pivots: head (0,1.21,0), arms (±.39,1.15,0), legs (±.12,.298,0).
**Palette:** skin `#efad89`, hair `#731c2d` / `#a9312d` / `#ce5632`, bodice `#22385c`, scales `#106b97` / `#19acc4` / `#68eee0`, gold `#eaa54a`, pearl `#fff4d6`, shell coral `#e86844`, lips `#992043`.
**Face:** stage make-up at drag scale: teal-to-lime lids, long lashes, high arched brows, strong cheekbone, a berry mouth about to say something. The blue painted wave at the −X temple stays asymmetric.
**Signature:** (1) Fluted scallop fan with ivory turret spires, a mint pearl at centre. (2) One off-centre part. Long waves fall in 5–6 rope-thick S-curves to the hip. (3) Overlapping scale skirt with a translucent-looking fin train, corset boning, jewelled opera gloves.
**Secret:** one small shell is a hermit crab wearing her other earring.
**Idle:** shifts hip, lets the light catch each row of scales, adjusts a glove by one finger. **Emote:** full arm sweep, chin up, holds for applause.
**Personality:** from the apartment to the Atlantic, she has always been the headliner.

## 6. The six bands

Amplifier creatures, not likenesses of the real musicians. Each band shares one theme, and its three members (−1 lead, 0 drums, +1 rhythm) read as **tall, round and small**. Pivots are fixed (head y 1.093, heights 1.7–2.06), so get there with head size, headgear, girth and leg shape. Instruments get the theme too. One stage glow per member.

- **Irving, goblin metal.** Moss `#7fb04a`, bone `#fff0cf`, rust `#a5532f`, lime `#abf46a`. Long ears with notches, bone toggles, patched tunics. Lead: lanky, a screaming grin and an axe guitar with a gnawed edge. Drums: round, horned helmet over its eyes, plays pots. Rhythm: tiny, with a bass longer than it is tall. *Secret: a coat-check ticket on every ear.*
- **Bowery, cherry-cola noise pop.** Pink `#ff569b`, mint `#51ffd7`, cocoa `#6b4052`, cream `#fff5dc`. Moonlit cats in dark glasses and swing coats. Lead: platinum flip bob and a heart-shaped guitar. Drums: standing, huge beehive, one tom and one bow. Rhythm: tall quiff, turned-up collar, never smiles. *Secret: matching cherry stickers on the amps.*
- **Town Hall, a living Advent calendar.** Red `#d3364a`, pine `#2f7d5b`, ivory `#fff5dc`, gold `#ffb548`. Carollers whose coats have little numbered doors. Lead: tall bobble hat, door 24 on the chest. Drums: a gingerbread bear on a biscuit-tin kit. Rhythm: a small nutcracker mouse with a candy-cane bass. *Secret: one door hangs off its only hinge with a chocolate amp inside.*
- **Le Poisson Rouge, polka-dot mathematics.** Ivory `#fff5dc`, ink `#2a2138`, red `#ef334b`. Papier-mâché heads and dotted pyjamas. Lead: a tall cone head, long nose, double-neck guitar. Drums: a cube head whose dots do not line up. Rhythm: a red fish in a dotted ruff. *Secret: pieces of floor tape stuck to their feet, counting 7.*
- **Terminal 5, desert lounge aliens.** Violet `#b583ff`, mint `#51ffd7`, sand `#e8b98a`, night `#33285a`. Slim suits, skinny ties, big almond eyes. Lead: very tall, silver pompadour and a cactus lapel pin. Drums: squat, three eyes, bolo tie. Rhythm: a small coyote in a space helmet. *Secret: the briefcase stand contains one sandwich.*
- **Carnegie, mountain goats in evening dress.** Fleece `#f6ead2`, caramel `#c98b4e`, gold `#ffb548`, wine `#7a2f48`. Curled horns, beards, tailcoats with cardigans underneath. Lead: a wiry billy with round spectacles and an acoustic. Drums: an enormous woolly ram whose fringe covers his eyes. Rhythm: a kid with stub horns and an upright-sized bass. *Secret: one is still chewing the theatre's letter.*

## 7. Twelve New Yorkers

Walker pivots: head y 1.08, arms (±.27,.98), legs (±.105,.50). About 1.65–1.75 tall at scale 1. Props included, stay under 1.85 high and .86 wide, which is the space the walkers check for. **Props ride on the back, the body or their own left arm (+X). The other hand is free to wave.** Vary age, build and skin. Give each one dominant coat colour, so a street looks like a box of crayons.

| id | Who and errand | Hook | Palette | Close-up reward | Line |
| --- | --- | --- | --- | --- | --- |
| `slice` | Marcello, pizza rat and courier, late with a pie | Rat ears, square pizza bag on back, long pink tail | fur `#8a7a86`, jacket `#e0483e`, bag `#2f9e8f` | One slice already missing | Thirty minutes or it's my dinner. |
| `carmen` | Carmen, bodega auntie, closing up | Wide leopard coat, high hair, tote with a cat's head | skin `#b5744a`, coat `#e2a04a`, tote `#3fb59a` | The cat wears a manager badge | The cat runs the register. I just work here. |
| `amina` | Amina, subway cellist, off to play the L | Huge cello case taller than her head | skin `#8d5536`, hijab `#e6b04a`, coat `#3d6e8f`, case `#7a3b3b` | A MetroCard tucked in the strap | Next stop, Bach. Mind the closing cello. |
| `dev` | Dev, dog walker, one lap over | Puppy sling in front, leashes round his waist | skin `#a8663f`, anorak `#7fae4e`, sling `#f08a5d` | Third puppy is asleep in his hood | Five walked, three carried. Fair deal. |
| `zuzu` | Zuzu, nine, going to the rink (small, .85 scale) | Giant pom-pom hat, skates round her neck | skin `#f2bd93`, suit `#f06ca8`, hat `#54c6d8` | Plaster on her nose with a star | I only fall down on purpose. |
| `murray` | Murray, department store Santa, clocked off | Pear shape, red trousers, open parka, bagel sack | skin `#f0a987`, red `#cf3341`, parka `#58724f` | Beard elastic hooked on one ear | Off the clock. You're still on the nice list. |
| `dot` | Dot, eighty-one, knitting on the move | Tiny, round, trailing a long striped scarf | skin `#f3c6a5`, coat `#8a68b8`, scarf `#ffcf5a` / `#e2557a` | Needles stuck through her white bun | It was going to be a hat. That was October. |
| `ellis` | Ellis, chess hustler, heading to the park | Long coat, sharp hat, board under the arm | skin `#6e4330`, coat `#b98043`, hat `#2f6b63` | A bishop in the hatband | Five minutes, one dollar, no crying. |
| `stavros` | Stavros, building super, salting the steps | Barrel chest, flat cap, shovel on his back | skin `#d99468`, overalls `#46649c`, vest `#f08c36` | Key ring as big as his head | I salted that. Walk like you trust me. |
| `bea` | Bea, pigeon lady, feeding time | Vast brimmed hat with three pigeons on it | skin `#e8b08d`, cape `#6f8f86`, hat `#d8627c` | One pigeon wears a matching hat | Don't mind Gerald. He thinks he's the hat. |
| `nico` | Nico, line cook, taking a tree home | Netted Christmas tree over one shoulder, pointing up | skin `#c98458`, bomber `#c4527e`, tree `#2f8a5e` | Chef's trousers and clogs | The tree is six feet. The ceiling isn't. |
| `kofi` | Kofi, marathoner, still finishing | Flared silver foil cape, skinny legs, neon shoes | skin `#5f3a2a`, foil `#cfe0ee`, shorts `#ff6a3d`, shoes `#d8f04a` | Bib number is 26.3 | Mile nineteen. Is that cocoa? |

**Drivers.** Today's vehicle windows are opaque and no driver is modelled. If the vehicles gain clear glass, use head-and-shoulders busts only. *Officer Pugliese:* square moustache, cap too small, navy `#2c4a86`, a doughnut on the dash, looks sorry to be chasing you. *Lorraine, M14:* cat-eye glasses, silver bob, teal cardigan `#2f9e9a`, a tiny wreath on the wheel, unimpressed since 1994.

## 8. Hero props

Same rules: rounded, thick, one funny detail, snow resting on the top planes as a soft lip that overhangs by 3 cm. Keep today's footprints, since the colliders stay. Suggested mesh ids are shown.

- **Festive tree** `prop/tree-festive`. Seven tiers of drooping boughs with individual finger tips, not discs. Greens `#114d48` → `#347d63`, snow `#f4f2ff`. Large glass balls in lemon, raspberry, mint and coral. Star slightly crooked. *A bare patch at cat height.*
- **Street tree** `prop/tree`. Four fat snowy tiers and a bend in the trunk. Three tints: blue-green, pine, warm moss. *A bird box with a light on.*
- **Bench** `prop/bench`, 2.28 wide. Scrolled iron ends `#34304a`, chamfered walnut slats `#b56b4a`, snow with one person-sized gap. *Initials J + R under the arm.*
- **Lamp** `prop/lamp`, 3.5 tall. Fluted post, flared collar, bell cap, glass `#ffe8a6`, brass `#ffb548`. The wreath variant is off-centre.
- **Gifts** `prop/gift-a|b|c`. A squashed cube, a tall hat box, a badly wrapped bone. Lapped paper folds and full loop bows. *One tag: "Not for Fleur".*
- **Snowman** `prop/snowman`, 2.1 tall. Slumped, three packed snowballs with hand marks, felt hat askew, twig arms, long bent carrot, real knitted scarf `#d44456`. *Holds a MetroCard.*
- **Wreath** `prop/wreath`. A twisted ring of short needle clumps, four berries, asymmetric velvet bow `#c73359`.
- **Kiosk** `prop/kiosk`, 3.55 wide. Scalloped canvas awning with sag, bevelled counter, steaming urns, stacked cups. Sign face stays flat for lettering. *A tip jar labelled "Schmerr".*
- **Taxi** `prop/taxi`, 3.56 long. Bun-shaped yellow `#ffb02f`, fat fenders, checker belt, round lamps, a surprised bumper smile. *A tree air freshener.*
- **Hydrant** `prop/hydrant`. Stout red `#d8374f`, brass caps, chained nozzles like stubby arms, snow beret. *Ada's bone sticker.*
- **Trash can** `prop/trash`. Green wire basket `#2f6b57`, dented rim, coffee cup and a pretzel on top. *A pair of eyes in the dark, very low.*
- **Pigeon** `prop/pigeon`, .28 tall. Fat teardrop, tiny head, neck sheen `#5fb8a2` / `#a06bc4`, orange eye and feet. Three poses: strut, peck, loaf. *One carries a whole bagel.*

## 9. Before you call it finished

1. Black-shape check at 95 px, front and back. Then the face at conversation distance.
2. Squint: three value groups, face brightest, nothing dissolving into the night, no bare ellipsoid.
3. Pivots, height and identifying features unchanged. The current tests look for these authored details, so keep them or update the test with its owner: Ada's two `#ff2689` collar bands, nine cones and `#fff2d2` teeth. Fleur's `#472333` lip. Irises `#f6a32e` and `#61c598`. Cheek fur, their own right then their own left: `#2c2434` and `#d57b39` for Fleur, `#d57b39` and `#2c2434` for Molly. Three whiskers a side. Coffin enamel `#120f1c`. Small areas like these may stay darker than the rule above.
