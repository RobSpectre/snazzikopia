# Two seats on the Cyclone

[Front seat, one full circuit](../Previews/Cyclone.mp4) · [Plan and height profile](../Previews/Cyclone-plan.svg) · [Ticket office](../Previews/station.png)

Press **L** in play and pick the Cyclone. Finish the operator’s conversation. The first view is the front seat. **C** cycles through chase and overhead views. The overhead view holds a level horizon. **Space** switches repeat laps on and off. **Escape** returns to the platform.

## What Jessica will recognize

The train leaves the station going north, swings right at the Surf Avenue end, climbs toward the ocean, passes beneath the warning board, and plunges between the other rails. Then come the high ocean turn, a return under the lift, the Surf Avenue turn, smaller hills and overlapping fan turns, a shorter final turnaround and the covered brake run. The model has three linked cars, each with four double rows of seats. Six independently oriented sections keep the cars close to the rails.

I used the [NYC Landmarks Preservation Commission's site plan and historical aerial, pages 12 and 13](https://s-media.nyc.gov/agencies/lpc/lp/1636.pdf#page=12), [NYC orthophotos](https://tiles.arcgis.com/tiles/yG5s3afENB5iO9fj/arcgis/rest/services/NYC_Orthos_2024/MapServer) and [CoasterForce’s front-seat video](https://www.youtube.com/watch?v=9evIG1MugW0&t=27s) as visual references. From the lift, look for the red handrails, flanking walkways and warning over the track. The side lettering, station blade, snowy ticket office and strings of holiday bulbs are modeled in three dimensions.

## Where the measurements differ

This is a hand-fitted recreation. The public references disagree. No survey, engineering centerline, banking table or measured speed trace was available.

| Feature | Choice in Snazzikopia |
| --- | --- |
| Track length | [Luna Park](https://lunaparknyc.com/rides/coney-island-cyclone/) lists 2,640 feet. [RCDB](https://rcdb.com/222.htm) lists 2,850.3 feet. The game uses the operator’s figure, 804.672 metres. The route was compressed north to south to meet it. |
| Height and angle | The operator describes an 85-foot plunge. RCDB lists a 75-foot rail height and 58.6° angle. The model puts the crest at 22.86 m, the warning board top at 25.91 m and the maximum first-drop slope at 58.6°. The difference from the modeled crest to the first low point is about 21.74 m. |
| Plan | The rail centerline spans about 28.4 by 117.1 metres. Six turnarounds include the station exit. Individual radii, clearances, supports and banking up to 30° are estimates. |
| Time and speed | The design pass takes 110 seconds, matching the duration in RCDB. The model reaches about 46 mph. Luna Park advertises 60 mph. Speeds are shaped for the car, camera and curve radii in this game. |
| Surroundings | The park and the city are intentionally condensed. The skyline, beach and adjacent rides are arranged for walking and building. |

The extra length comes from repeat laps. Every lap follows the same course. The native game and the offline film use the same 1,140 sampled positions, roll angles and design speeds. The preview omits the HUD, uses static surroundings, and approximates the lighting and sound mix. The first drop begins around 33 seconds. The plan and profile come from the baked city file. The controls and clearance tests live in [SnazPark.cpp](../Source/Snazzikopia/SnazPark.cpp) and [cyclone.test.js](../tests/cyclone.test.js). Track edits start in [cyclone.js](../src/world/cyclone.js).

## An all-night wristband

The guide draws on Luna Park’s [rides](https://lunaparknyc.com/attractions/rides/), [games](https://lunaparknyc.com/attractions/games/), [food stops](https://lunaparknyc.com/attractions/dining/) and [shops](https://lunaparknyc.com/attractions/shops/). There are 36 other rides, 15 games, eight food stops and two shops. They have individual designs and stamps. The smaller rides share a family of moving mechanisms. The booths use five timing patterns with three tries each. Watch for moving stacks, twin slots, popping targets, crossing currents and a bouncing ball. Click or press **Space** when the pointer meets the mint target. One hit wins. Visit a counter to put a souvenir in the building catalog’s active slot. The Wonder Wheel and Parachute Jump are separate boardwalk landmarks.

When Ada greets Snazzica, the camera cuts in for [her good spikes](../Previews/hello.png). Her little incisors and one upturned fang sit on her own left. The [pink edging](../Previews/profile.png) wraps around black leather, with studs in front and [nine silver spikes at the back](../Previews/collar.png). Her [greeting film](../Previews/Ada.mp4) follows an isolated C++ pose trace, sampled at 15 frames per second. Live play waits for you to pet her and raises sinking paws slightly at ground contact.

At the [Sideshow](../Previews/sideshow.png), Obsidian Absurd gets an original three-part act. The shell crown, filigree, hair and turquoise costume use the supplied photo as a reference. The pearl juggling, tide and floating heart are imagined for Jessica. The performance lasts 22 seconds, with a second camera on **C**.
