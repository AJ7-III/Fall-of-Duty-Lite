# Operation Briar development plan

## Revised build order and critique

The first draft put the vehicle ahead of a complete third mission, assigned several unrelated jobs to Use and proposed a second art pass before proving the new route. It also treated every new scene as if memory were free and a voice recording were available for every new line. Those choices make it hard to tell whether the main playtest problems are solved.

This order supersedes the original sequence below. The numbered items remain a design and playtest checklist.

1. **Protect the existing campaign.** Keep v1 chapter saves readable, distinguish old recorded scenarios from the live Array chapter, and give both seats independent supply checks. Set stock, unreachable and recovery cases before tuning quantities.
2. **Keep controls predictable.** Use Up or 4 for nearby objects, Right or G for alien gear, and the existing Signal control for the story. Reserve Swap for returning to ordinary equipment. Co-op uses one shared world and separate prompts. Show the current purpose even when dialogue is muted.
3. **Connect the entire walking route first.** Build the evacuated exhibition hall, power choice, booth, science exhibit, observatory and both landing sites from shared coordinates. Keep the existing ship interior and the consequence of losing the landing field. Prove that a fresh start, chapter save and scene retry all reach the same location.
4. **Add independent shortcuts.** The alien partition and generator truck may shorten the route. Neither is required. First use one switchable obstacle and one drivable vehicle with a bounded route, a safe exit and a recovery action. Avoid a general destruction engine or traffic simulation.
5. **Spend detail where players look.** Use repeated shapes, baked color and animated focal objects. Keep collision independent of visual detail. Count new geometry and renderer memory. Decide whether streaming is justified only after measuring the compact build. Reuse compatible dialogue and deliver new directions in text until matching recordings exist.
6. **Check the risky branches.** Compile desktop and compact code paths, then use the verification matrix when gameplay testing is authorized. Human playtesting and board measurements are separate from compilation.

**Proposed first playtest** — Give two players an unfamiliar place, an obvious problem and two ways to solve it. Start in Hall A of an evacuated Colorado convention center. Power the stadium, send a test pulse and watch the ships turn. Aim for two to three minutes. Stop there for feedback before building the whole finale.

## Implementation status

The live third mission now starts at Summit Valley Expo Center. The on-foot route, generator truck, Gravity Pulse, crystal partition, per-player supplies and prompts, optional costume stand scene, scout flight and two landing sites are in the source. New chapter records retain the previous 12-byte size. The old estate finale remains available to recorded scenarios.

Checked items indicate implementation in source. Open items include partial features and unverified playtest criteria. Some proposals extend beyond the current implementation. In particular, the first vehicle uses a chase camera, the new dialogue uses captions, and the two landing sites share the scout recovery sequence. The exhibition hall and moving props are procedural C++ geometry. Desktop and headless targets compile. Gameplay, split-screen readability, replay parity, memory limits, frame times and board qualification still need verification.

## What to build first

| Order | Playable result | Depends on | Decision after playing |
| --- | --- | --- | --- |
| 1 | Both players can understand the current mission and find supplies in Briar House and Timberline. | Existing maps | Can a new pair play with voices muted? |
| 2 | Each player can salvage one alien weapon and switch back freely. | Per-player interaction prompts from 1 | Do players choose to keep using it when they have supplies? |
| 3 | The expo center has an exhibition hall, broadcast booth and stadium. | Can start alongside 1 | Can players recognize each place at handheld resolution? |
| 4 | A playable slice connects the hall, a breakable partition and a working scoreboard. | 1–3 | Can players explain what the pulse did and why? |
| 5 | A drivable utility pickup offers a second solution to the power problem. | Expo road and power objective from 4 | Is driving enjoyable enough to choose on a replay? |
| 6 | The full third mission, scout flight and both endings take place away from the estate. | 4, with the vehicle route integrated from 5 | Does the finale reward what players learned in Timberline? |
| 7 | The art, audio, saves and performance pass the release checks. | All playable features | Are solo, couch co-op and the compact build ready? |

If scope gets tight, finish the on-foot route through the ending while the vehicle is being refined. Keep the vehicle on the roadmap. Defer a second vehicle, more alien equipment and additional destructible materials until the first examples earn their place.

## 1. Repair the two problems that already affect every session

### 1A. Make the objective understandable without hearing the radio

The game already draws a heading, a second line and a marker. The missing piece is often the reason for doing the action. Use the existing space.

- [ ] **1.1** Inventory every objective change in [mission.cpp](../mission.cpp), [mission_operations.cpp](../mission_operations.cpp) and [mission_scout.cpp](../mission_scout.cpp). Record the action, reason, physical landmark, completion event and most common blocker. Flag references to places the player has never seen.
- [ ] **1.2** Give each objective a stable ID. Store the action and reason once. Generate the current HUD, pause recap, landmark and optional hint from that ID. Let a temporary warning override the second line, then restore the reason.
- [ ] **1.3** In [hud.cpp](../hud.cpp), keep the action at the top, the reason below and the exact input beside the interaction. Display TAP or HOLD with the current controller label. Add a progress indicator for holds. Drive warning colors from an explicit state instead of searching the hint text for English phrases.
- [ ] **1.4** Keep one shared goal. Calculate the next reachable waypoint and interaction prompt separately for each screen. If a partner finishes an action, clear it on both screens that tick. Show the reason an interaction is blocked.
- [ ] **1.5** After roughly 20 seconds without progress, offer one specific location hint. Reset on meaningful movement toward the goal or a completed step. Suspend hints during dialogue, action sequences, pause and cutscenes.
- [ ] **1.6** Put the current goal, its reason and the last relevant order on pause. Discard expired directions on checkpoint retry. Verify text fits the existing 430-pixel objective panel, including the reduced split-screen view.

| Moment | Top line | Why it matters | At the interaction |
| --- | --- | --- | --- |
| Briar House | GET BEN TO SAFETY | He needs a clear path from the truck. | TAP SIGNAL · CALL BEN |
| Timberline | CALL THE SCOUT · 1/4 | Each landing teaches us its signal. | HOLD SIGNAL · MARK GROUND |
| Expo | POWER THE STADIUM | The expo dish can reach the fleet. | HOLD SIGNAL · RESTORE POWER |
| Stadium | SEND A TEST PULSE | Watch for the ships to turn. | HOLD SIGNAL · TRANSMIT |
| Scout | DISABLE AUTO-RETURN | The ship is taking us back to the fleet. | TAP SIGNAL · CUT LINK |

### 1B. Make supplies visible and fair in co-op

The current [Delta-1 check](../mission.cpp#L1069) uses the lead player's active inventory, a 4.2-unit radius, phase restrictions and a 26-second cooldown. The [refill callback](../game.cpp#L782) then replenishes both players. Player 2 can run dry beside Delta-1 while Player 1 is fully stocked elsewhere.

- [x] **1.7** Separate scripted team refills from a personal field refill. Check each living player's own inventory, position and cooldown. Add supplies without resetting unrelated inventory, animations or the other seat's state.
- [ ] **1.8** Show a small supply symbol when supplies are low. Point to the nearest reachable source and show whether it is ready. Preserve the main objective marker. Explain Delta-1's role once when the first player needs help.
- [x] **1.9** Place a recognizable supply case at the Briar evacuation area, Timberline shed and quarry, expo entrance and scout cargo bay. Use the same silhouette, emblem and confirmation sound. Give each seat its own availability. Provide a renewable fallback when both players are empty and Delta-1 is absent.
- [ ] **1.10** Test Player 2 empty with Player 1 full and far away, the reverse, simultaneous use, the last case before a scene change, retry, rejoin and a missing companion. Neither player should have to die to recover supplies.

**First checkpoint for feedback** — On existing maps, mute the voices. Ask each player separately what they are trying to do, why, and where they would go for supplies. Record the first wrong turn and the exact prompt they saw.

## 2. Let both players pick up alien technology

**First item** — A fictional alien pulse weapon with three glowing rings that dim as its charge falls. Its pulse briefly suspends an alien in a bubble of reversed gravity. The same effect can lift a collapsed exhibit or wake dormant alien machinery. A supply case remains useful even if the player ignores alien drops.

- [ ] **2.1** Give both players a guaranteed opportunity near the end of Briar House. Add a second opportunity early in Timberline and a guaranteed expo pickup for direct chapter starts. Introduce it in a quiet moment so the first prompt is readable.
- [x] **2.2** Prototype a campaign-only Use action on D-pad Up or keyboard 4. Leave Signal dedicated to story actions. Resolve one nearby, visible interaction per player and display exactly what will happen. Preserve the current bot-match controls.
- [ ] **2.3** Keep the existing three-item rotation intact. In [game.cpp](../game.cpp#L958) holding Swap depends on three indices. Store the alien item separately per player. Use equips it when collected, Swap returns to the prior selection, and Right or G toggles alien gear. Label that shortcut while stowed. Playtest it before locking the mapping.
- [x] **2.4** Reuse the alien ring design from [the procedural models](../host/briar_house.cpp#L4006). Give the pickup a readable ground silhouette, a separate close-up pose, a partner-visible pose, a short pickup sound and a charge display. Keep the new item out of the three-entry desktop animation tables.
- [ ] **2.5** Let each player claim the introductory drop once. Further matching drops restore charge. Limit active drops and retire unreachable ones. A depleted item can still activate marked environmental objects. Always provide a standard route.
- [ ] **2.6** Preserve ownership and charge at field checkpoints. Implement the save change in 6.10 with this step. Keep ownership across chapter boundaries on new saves and provide the guaranteed pickups for older saves. Test both players pressing Use together, reconnect, a forced story equipment change and a retry immediately after collection.

**Pass condition** — Two players independently collect, equip, put away and recover the item. Neither can consume the other's introduction. The campaign can still be completed if neither collects it.

## 3. Give Mission 3 its own identity

**Working title — The Array at Summit Valley Expo Center**

The mothership has cut off the route back to Briar House. Nora has a larger dish on display at the Space Expo. Timberline revealed how to imitate the fleet's landing signal, but the portable emitter can only reach one scout. The exhibit can reach all of them. Visitors have evacuated and the stadium is dark. If Nora was lost, Delta-1 finds the exhibit marked in her notes.

Either player can try the novelty alien costumes at the stand in Hall A. A scanner counts the players and Delta, then Dustoff points out their convention badges. Keep this beat optional, with no penalty or change to the objective.

The Timberline departure now explains the detour. For an earlier clue, put a photo of Nora with the expo dish in Briar House. At the end of Timberline, let players hear one scout answer the emitter while the rest of the fleet carries on overhead. Then explain the range problem as the larger dish comes into view.

### 3A. Put a new scene beneath the mission

- [x] **3.1** Keep the existing Array chapter ID for Continue. Add an Expo scene in [assets.hpp](../assets.hpp) and make [missionScene](../mission.hpp) choose expo for the new ground sequence, exterior flight and recovery. Keep the scout interior as its own scene. Give legacy replays an explicit layout choice.
- [x] **3.2** Centralize scene selection for chapter entry, direct launch, checkpoint restore and transitions. [Mission startup](../mission.cpp) selects the scene after resolving the chapter and checkpoint. Route simulation, navigation, radar, lighting and both cameras through the same decision. Fail a development check if a requested expo silently falls back to Estate.
- [ ] **3.3** Define named expo landmarks, spawn points, field boundaries, dish focus, observation points and both landing sites in one data file. Share them between the builder, objectives, cameras, HUD and flight paths. Remove inherited estate glass damage from expo starts.
- [ ] **3.4** Start with simple shapes and a walkable ground floor. Link an exhibition hall, science exhibit, broadcast booth, maintenance yard, stadium and observatory. Frame the dish through the hall windows. Let the player see the stadium again from the booth. Keep a continuous outdoor loop for driving.
- [ ] **3.5** Generate collision and navigation with the scene. Give the expo its own lighting, atmosphere and memory accounting. Check camera movement in tight spaces, AI routes and both players' spawn positions. Inspect the sky from the stadium for stray town smoke, flares or estate props.
- [ ] **3.6** Measure peak memory with the new scene, baked light, navigation, voice bank and framebuffers included. If all scenes cannot coexist on the handheld, load the current chapter's exterior and build the scout interior only when needed. Rebind geometry and renderer references before freeing the old scene.

### 3B. Make the place recognizable with code-built art

Use the existing C++17 mesh builder in [host/briar_house.cpp](../host/briar_house.cpp#L289) and the procedural material techniques in [host/campaign_art.inc](../host/campaign_art.inc). C-style vertex and index generation works here. Keep the current renderer, asset ownership and compact/desktop variants. Blender is optional.

| Pass | Build in code | Review at game size |
| --- | --- | --- |
| Shape | Add beveled profiles, curved strips, radial ribs, tubes along a path and repeated parts. Use shared geometry for repeated objects. | At 320×180, can a player recognize the dish, truck and scoreboard from their outlines? |
| Hall A | Hang a ringed planet and a foil satellite over the carpeted aisles. Add vendor counters, a costume stand and the Space Expo marquee. | Players should recognize the convention floor with the HUD hidden. |
| Planet exhibit | Build a suspended planet model, a scale model of the dish and an astronomy mural showing the ridge. | Players should connect the model to the full-size landmark outside. |
| Stadium | Make a concave ribbed dish, pivoting support, lamp banks, scoreboard digits and a wind-driven pennant. | The power returning and the fleet responding must be readable from either end of the field. |
| Materials and light | Use seeded variations in paint, wood grain, scuffed corners and broad reflections. Contrast amber emergency lights with cool stadium light. Swap emissive and baked accents for the powered state. | Check for shimmering lines, muddy silhouettes, repeated stains and glowing objects disappearing in daylight. |
| Earlier chapters | Reuse the material work on Briar House siding and trim, Timberline timber and corrugated roofs. Give Nora, Walt and Ben distinct hair, clothing silhouettes and gestures. | Compare the same camera before and after. Keep changes that survive low resolution and motion. |

**Art review order** — Finish one hall corner, one close-up alien pickup and the illuminated dish first. Capture the same viewpoints at 320×180, 400×225, split-screen and desktop resolution during future testing. Keep big shapes, readable surfaces and motion on both platforms. Reserve small hardware, seams and dense decoration for desktop when measurements allow.

## 4. Build one memorable two-player sequence

| Target time | What happens | What the player learns |
| --- | --- | --- |
| 0–20 seconds | Enter Hall A under the suspended planet and satellite. Find the exhibition dish in Nora’s notes or hear her volunteer to run a live demo. | Why the team came to the expo. |
| 20–60 seconds | Head for backup power via the exhibit hall, or use the salvaged alien item to collapse a shimmering crystal partition across the hall passage. | The world allows shortcuts. Both paths lead to the same goal. |
| 60–100 seconds | Restore backup power. Lamps come on in banks, the public-address system crackles and the dish rotates. | What changed and where to go next. |
| 100–150 seconds | Send a pulse from the booth. The scoreboard counts returning signals as the ships turn overhead. | The signal works. A full transmission could redirect the fleet. |

- [ ] **4.1** Build the regular route first. Make the optional partition a physical part of the scenery with intact, cracking and open meshes. Repeat the alien ring motif on it. Let either player open it. Show the destination through the cracks.
- [x] **4.2** Give each breakable section a stable ID. Use one shared state for rendering, movement, visibility, navigation edges and both cameras. Existing glass flags alone do not remove walking obstacles. Update [world queries](../game_world.hpp) and invalidate stale paths in [navigation](../game_bot.hpp).
- [ ] **4.3** Add a brief crumble, dust and sound with a fixed effect budget. Keep rubble decorative. Exclude intact partitions from permanent baked shadows. Restore opened sections on checkpoint retry and prevent duplicate effects on simultaneous interactions.
- [x] **4.4** Give either player control of the booth. Let the other player align the dish from the field to speed the response. Solo players can complete both tasks in sequence. Tie the scoreboard, sky motion and objective completion to the same simulation event.
- [ ] **4.5** After the first successful pulse, save a field checkpoint and stop the prototype. Replay with the ordinary route, the shortcut, roles reversed and no voices. Ask what the scoreboard counted before explaining it.

**Decision** — If players miss the new route, improve the sightline, shape or animation before adding another text prompt. If they miss the fleet's response, stage the ships in the same view as the scoreboard.

### A rule players can discover

Give the same objects useful behavior outside their scripted moment. For the next playtest, pick one experiment from the list based on what players actually tried.

| If a player tries to… | Let it work | Keep the mission recoverable |
| --- | --- | --- |
| Open a wall from the far side | The same crystal seam reacts from either side, even before the shortcut is mentioned. | The ordinary route stays open and later instructions acknowledge the shortcut. |
| Send the test pulse through the hall PA | The speaker bank repeats the alien rhythm and the scoreboards flash the answer. | It can reveal the pattern early. The rooftop dish still supplies the range. |
| Drive back after the power comes on | The truck can carry the other player or power optional fairground lights. | If the truck stays behind, the alternate landing still has its basic beacons. |

## 5. Make the first car worth driving

**An expo maintenance pickup carries a mobile generator.** Driving it to the stadium is an alternative to restoring power indoors. Both solutions remain available until one succeeds. The truck stays drivable for the trip to the observatory afterward.

- [ ] **5.1** Start with the existing vehicle proportions and a simple outdoor loop. Give the pickup its own moving object, cabin, generator, four wheel pivots, lights and seat positions. Remove any parked copy and its static obstacle.
- [ ] **5.2** Prototype steering, acceleration, braking, reverse, ground contact and a chase camera at the existing simulation tick. Test tight turns and stopping first. Add rolling wheels, body lean, suspension travel and a changing engine note once the controls feel good.
- [x] **5.3** Use an explicit enter prompt and a safe exit when stopped. Allow either seat to drive. Give the passenger independent look, clear directions to the destination and a way to activate the stadium connection while the driver parks. Let players swap seats when stopped.
- [ ] **5.4** Give the road at least one meaningful fork, an unmistakable return landmark and room to turn around. Let the pedestrian route stay open. The generator works when parked in a clearly marked bay. A solo driver can connect it after exiting.
- [ ] **5.5** Handle a player walking away, an occupied exit, a controller disconnect, a stuck truck, an abandoned truck and a retry. Restore the last safe parking position. Once power is restored it stays on, even when the truck leaves.
- [ ] **5.6** Play the trip with each person driving, both on foot, and one on foot while the other drives. Confirm that both players can see useful information and that neither is teleported into the vehicle without choosing to board.

**Decision** — Have a pair replay the route without instructions. If neither wants the keys, revise handling, road length or the passenger's role before building a second car.

## 6. Finish the new third mission

Keep the working scout interior, cargo puzzle and flight controls. Replace the estate-specific outdoor sequence in [mission_operations.cpp](../mission_operations.cpp#L55) and the approach, exterior flight and landing coordinates in [mission_scout.cpp](../mission_scout.cpp#L10).

| Beat | Player action and purpose | Visible consequence and recovery |
| --- | --- | --- |
| 6.1 Arrival | Choose the indoor power route or the generator truck. Reach the booth and transmit. | Stadium lights and the first fleet response. Checkpoint after the test. |
| 6.2 Decode | Bring the scout's reply to the astronomy exhibit. Match its pattern to Timberline's recorded landings to identify a safe destination. | The model lights the ridge and highlights the stadium as the recovery zone. Offer a replay of the pattern. |
| 6.3 Redirect | At the observatory, steer the fleet's landing signal beyond the ridge. A partner can mark the safe arc on the model. In solo, leave the last selected arc visible. | The ships settle beyond the ridge. If the field is lost, switch recovery to the county fairground. Save that consequence. |
| 6.4 Board | One scout keeps circling. Use the familiar emitter to ride its retrieval beam and recover its flight logs. | The scoreboard counts down to one unanswered signal. Checkpoint on entering the cargo bay. |
| 6.5 Take control | Route the crate, pair the emitter and override automatic return. Explain that the ship is taking the crew back to the fleet. | The cockpit changes from automatic to manual. Keep transfer and bridge retries. |
| 6.6 Fly home | Follow the new approach over the illuminated stadium or diverted fairground. The second player can reveal the next beacon and stabilize the approach. | The dish and scoreboard are visible from above. Land, deliver the logs and hear the family outcome. |

- [ ] **6.7** Give the fairground a visible landmark early in the approach. Test separate flight paths, touchdown cameras, disembark positions and companion routes at both sites. Neither path should show the estate or its wreck.
- [ ] **6.8** Update the Timberline debrief button, chapter intro, pause recap, boarding, flight directions and ending together. Review every new order with Nora present and absent. Keep first-mission references where they still make sense.
- [ ] **6.9** Approve subtitles in playtests before recording. Update [the cue sheet](array-recording-cues.md), [campaign dialogue](../campaign_dialogue.inc), [scout dialogue](../scout_dialogue.inc), timings and optional voice bank together. Prevent outdated voice clips playing against new subtitles. Verify silent play remains complete.
- [ ] **6.10** Version the [12-byte chapter record](../campaign_progress.hpp). The reserved byte could hold two alien-item ownership flags and separate Ben and Walt outcome flags. Validate the version on desktop and handheld. Keep old saves readable. Where a previous save records one survivor without a name, use the existing generic reunion line. New runs can name the survivor.

## 7. Verification before release

These are future checks. The current plan is based on source inspection.

| Check | Evidence to collect |
| --- | --- |
| Objective comprehension | From a fresh save, pause at the first rescue, first reading, power choice, fleet turn and scout takeover. Each player should be able to state the next action and its purpose without coaching. Log confusing words verbatim. |
| Interaction and recovery | Cover simultaneous inputs, dropped controllers, different inventories, blocked exits, missed pickups, panel state, checkpoint reload and a partner rejoining. Test each action from each seat. |
| Story continuity | Cross Nora present/absent with both recovery locations. Check single-survivor lines and the old-save fallback. Run normal progression, Continue, direct chapter start and retry on both sides of every scene transition. |
| Regression | Extend [platform tests](../host/platform_tests.cpp) and [local co-op tests](../host/local_duel_tests.cpp). Add expo, pickup, partition, truck and landing traces. Keep legacy estate fixtures identifiable in [trace.cpp](../trace.cpp). Compare untouched bot and duel fixtures separately. |
| Art and performance | Capture the same views with both art variants. Record core pack, voice bank, executable flash size, peak memory, scene load time, frame-time percentiles, missed presentations and audio underruns. Compare the hall, stadium lights, driving and flight against existing heavy scenes. |
| Hardware | Qualify compact mode on the actual ESP32-P4 at both resolutions following [BOARD.md](../BOARD.md). Verify desktop split-screen separately. Label any hardware result pending until measured. |

### First five work items to pick up

1. Reproduce the Player 2 supply problem in a focused co-op test.
2. Add independent resupply checks and an unmistakable supply marker.
3. Rewrite the Ben and Timberline objectives and their pause recaps.
4. Prove one per-player alien pickup on the existing maps.
5. Build the exhibition hall and stadium in simple geometry with a functioning scoreboard. Review that view before detailing the rest of the venue.
