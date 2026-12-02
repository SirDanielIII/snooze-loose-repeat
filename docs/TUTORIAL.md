# The house tutorial

Level 0 follows the two-storey house in the creative direction sketch. The student wakes up late for class, with the Entity already in their head. Following its first order gets the student killed. The stamina bar, the house itself, and the objects the player can see are more dependable guides.

```text
Bed → laundry → hallway light → bathroom fixtures ↗ ceiling vent →
                                                                 ↓
Gas cupboard ← garage shutter / cars ← fireplace ← kitchen ← counter
   false exit      Point B
```

## Controls

| Action | Input |
| --- | --- |
| Wake up | Tap E eight times after the alarm starts. Each press counts once. |
| Walk | A/D or Left/Right |
| Jump | Space, W or Up |
| Crouch | Hold S, Down or Shift |
| Crouch jump | Hold crouch and press jump while grounded. Take off from the bathroom shelf to reach the vent. |
| Use a door | Press E while in front of it. After unlocking the garage shutter, press W or Up to leave. |
| Dialogue | Enter reveals the current line. T replays it. |
| Pause / restart | Esc or P pauses. R or the pause menu's Restart starts the tutorial again in bed. |

## Walkthrough and traps

1. **Bedroom.** The student lies under the blanket for 0.8 seconds before the MP3 alarm rings. The MASH E prompt flashes in the centre, holds for 1.2 seconds, then slides to the top-right over 0.65 seconds using the same entrance code as Level 1's timer. Eight E presses silence the alarm and place the student beside the bed. Movement stays locked while the Entity explains the controls. After the last word, stamina fills from 0 to 100 over ten seconds. The bar stays red until full. Moving, jumping or crouching early makes the student trip and fall flat, then restart in bed after two seconds. Once the bar returns to its normal colour, jump the laundry and go right. Pausing freezes the timer. Replaying dialogue preserves the timer. The student has no typewriter lines.
2. **Hallway.** The Entity tells the student to wait under the light. Approaching its trigger gives a 0.18-second lead-in before the light drops from above the camera at 2200 world pixels per second. Bait it from the edge, back away, and cross after it lands and shatters. Returning to the bedroom triggers a trip. After either death, the student returns beside the bed with full stamina.
3. **Bathroom.** The hallway puddle is harmless. The blue bathroom water is live. Jump from the toilet to the sink and then the shelf. The vent lip is 127 world pixels above the shelf. Under packaged tuning a normal jump rises about 108 pixels and a crouch jump about 243. Recover stamina if needed, crouch jump right, then hold crouch through the 28-pixel duct. Once inside, reversing out drops an anvil from above the camera at 2400 world pixels per second. Continue right and drop onto the kitchen counter. Returning through the bathroom entrance also kills the student.
4. **Kitchen.** Turn left. The toaster sits in live water. Cross the table, chair and island to the dry living-room floor. Approach the table's left edge to bait the light, then retreat across the table. After the 0.18-second lead-in, it drops from above the camera at 2400 world pixels per second and shatters on landing. Jump to the chair once it is spent.
5. **Living room.** Three 220-pixel fire pillars overlap during a 2.7-second cycle. Floor strips warn for 0.3 seconds. Their active windows are 0.3–1.7, 0.8–2.2 and 1.3–2.65 seconds. Wait in each gap for the next pillar to stop, then cross. A waiting pocket follows the third pillar. Below player x = 1160, the monster warns for 0.3 seconds and breathes a 52-pixel-high flame across 130 pixels of floor. The breath ends at 0.85 seconds in a repeating 1.8-second cycle. From the pocket, jump as the breath starts, land after it stops, and run past the fireplace during its cooldown. Returning to the kitchen is fatal.
6. **Garage.** The gas starts at the entrance. The HUD gives the student 18 seconds to reach Point B and leave. Travel left over the workbench and both cars to the doorstep. The little door marked EXIT leads to a gas cupboard. Pressing E there kills the student. Walking back into the living room or running out of time also kills them.
7. **The real exit.** After jumping left off the last car, a pipe falls behind the student and punches a hole in its roof. This is the safe reason to turn back. Jump onto the car, drop into the opening, and the student grabs the key and bounces out. Return to the large shutter marked POINT B, press E to unlock it, then W or Up to enter Level 1 before the timer expires.

## Checkpoints and saves

Every death plays a two-second effect while the scene stays visible. Physics, stage events and stage clocks pause during the effect. The game then rebuilds the tutorial hazards and restores the latest checkpoint. A garage retry repairs the car roof, returns the key, relocks the shutter and grants a fresh 18 seconds.

| Cause | Shared death effect |
| --- | --- |
| Early movement or wrong-way trip | Rotate the student forward onto the floor |
| Car, pig or falling-star impact | Throw and spin the student using the impact direction |
| Anvil, falling fixture or crushing geometry | Airborne hits drive the student and object down to the nearest supporting surface, then hide the body and scatter square blood pixels |
| Gas or garage timeout | Tilt, rise slightly and fade out |
| Live water or wire | Shake and alternate sprite colours, then collapse |
| Fire | Char, tumble and leave square embers |
| Other hazards or falling | Default spinning fall |

The shared implementation is in `player/death_effect.*`. Levels request scripted deaths through `Level::Die`. `OnPlayerDeath` runs when the effect starts and `OnRespawn` runs when its two seconds finish. Falling-object hits use the collision system to find the nearest supporting surface. The downward slam and ground impact share the same two-second death interval. Level 1 keeps its checkpoints for ordinary deaths. Its surprise doorway anvil still restarts the whole street level after the crush effect.

| Saved value | Respawn location | When earned |
| --- | --- | --- |
| 0 | Asleep in bed | Fresh game or explicit tutorial restart |
| 1 | Beside the bed, ready to move | Finish the ten-second wait |
| 2 | Dry bathroom entrance | Escape the hallway |
| 3 | Kitchen counter | Drop through the vent shaft |
| 4 | Dry living-room floor | Cross the kitchen |
| 5 | Garage entrance | Pass the fireplace |

The runtime `game.yaml` stores the value under `progress.tutorial_checkpoint`. Continue restores it while the house is the highest unlocked level. Older saves without that field start the tutorial in bed. Level Select starts a fresh attempt. New Game and Reset Progress clear the checkpoint. Finishing the tutorial clears it, unlocks Level 1, and immediately loads the street. Replaying the house preserves later unlocks and the completed-game flag.

The packaged `debug.unlock_all_levels` setting is off so normal play records progression. Developers can turn it on in `game/resources/config.yaml` to visit any level. In that mode room checkpoints work for deaths during the current run, and progression writes for those checkpoints and unlocks are disabled.

## Editing the level

| What to change | Where |
| --- | --- |
| Platforms, collision shapes, spawns, room triggers, backtracking thresholds, dialogue and fire timings | [level_0.cpp](../game/src/levels/level_0/level_0.cpp) |
| Mash count, garage time limit and tutorial state | [level_0.h](../game/src/levels/level_0/level_0.h) |
| End of briefing, falling kitchen light, garage pipe and roof opening | [level_0_events.cpp](../game/src/levels/level_0/level_0_events.cpp) |
| Sprite IDs, placeholder shapes, room signs, fire warnings and HUD | [level_0_sprites.cpp](../game/src/levels/level_0/level_0_sprites.cpp) |

The tutorial uses the shared Player, Typewriter, EventManager, ObjectManager and collision system. Falling fixtures are ordinary falling objects. The garage roof opens when the pipe publishes its action-completed event. The briefing listens for its own dialogue message ID so skipping or replaying another line cannot arm the trap.

To replace a shape, use its assigned Asset ID in the Game Data export. For example, `student_sleeping` replaces the horizontal bed placeholder, `ceiling_light` is shared by both lamps, and `garage_shutter` can have idle and open states. Collision dimensions stay in the level definition. An optional `game/resources/art/levels/level_0.png` replaces the placeholder room walls across the 2300 × 1250 world. See the [art authoring guide](ART_ASSETS.md).

The Audio Data ID `morning_alarm` points to `morning_alarm.mp3`. It uses the SFX slider, repeats while the student is asleep, stops on pause, and silences immediately on waking.

Gameplay now fills the space above the typewriter across all levels. The world viewport is 1600 × 714, with the typewriter starting immediately below it. The tutorial follows 55 world pixels above the student's centre. Other levels follow 12 pixels below the centre.

## Level 1 campus ending

The rainbow trigger follows the visible entry lip. The slide lands on a longer campus sidewalk in front of the lecture-hall building. Continue right toward the labelled entrance. The surprise anvil still falls over that doorway. After it lands safely, the door becomes the exit into Level 2. The slide, sidewalk and door use the same positions for their drawings and collision objects.

## Level 2 rooftop exit

A marked TOP FLOOR door on the existing rooftop triggers `exit-level2`, unlocks Level 3 and saves the transition. Level 3 remains the unfinished encounter layout.

## Verification

The self-tests cover the complete house route into Level 1, both baited lights, vent entry, the fireplace, the garage key and death/checkpoint recovery. Fireplace crossings run at 30, 60 and 144 FPS. Airborne crushing tests run at the same frame rates and check the nearest platform, shared object/body displacement and two-second respawn.

Later-stage fixtures cover the last cloud, rainbow, campus anvil and exit into Level 2, followed by Level 2's first climb and final rooftop jump/exit into Level 3. These fixtures seed their starting positions. They provide focused progression coverage for those sections. The traffic course and full bird-filled stairwell still need manual playthroughs.

Build and test commands are in [BUILDING.md](../BUILDING.md). A separate `build/tutorial-validation` build is available when a running game locks the primary executable.
