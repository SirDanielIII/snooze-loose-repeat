# The house tutorial

Level 0 follows the two-storey house in the creative direction sketch. The student wakes up late for class, with the Entity already in their head. Following its first order gets the student killed. The stamina bar, the house itself, and the objects the player can see are more dependable guides.

```text
Bed → laundry → hallway light → bathroom fixtures ↗ ceiling vent →
                                                                 ↓
Hidden side exit ← GARAGE / key light / DOORS ← cars ← fireplace ← kitchen
                  trap                 trap
```

## Controls

| Action | Input |
| --- | --- |
| Wake up | Tap E eight times after the alarm starts. Each press counts once. |
| Walk | A/D or Left/Right |
| Jump | Space, W or Up |
| Crouch | Hold S, Down or Shift |
| Crouch jump | Hold crouch and press jump while grounded. Take off from the bathroom shelf to reach the vent. |
| Use a door | Press E while in front of it. After unlocking the hidden side door, press W or Up to leave. |
| Dialogue | Enter reveals the current line. T replays it. |
| Pause / restart | Esc or P pauses. R or the pause menu's Restart starts the tutorial again in bed. |

## Walkthrough and traps

1. **Bedroom.** The student lies under the blanket for 0.8 seconds before the MP3 alarm rings. The MASH E prompt flashes in the centre, holds for 1.2 seconds, then slides to the top-right over 0.65 seconds using the same entrance code as Level 1's timer. Eight E presses silence the alarm and place the student beside the bed. Movement stays locked while the Entity explains the controls. After the last word, stamina fills from 0 to 100 over ten seconds. The bar stays red until full. Moving, jumping or crouching early makes the student trip and fall flat, then restart in bed after two seconds. Once the bar returns to its normal colour, jump the laundry and go right. Pausing freezes the timer. Replaying dialogue preserves the timer. The student has no typewriter lines.
2. **Hallway.** Approaching the light's trigger gives a 0.18-second lead-in before it drops from above the camera at 2200 world pixels per second. Bait it from the edge, back away, and cross after it hits the floor and breaks into native pixel fragments. Returning to the bedroom triggers a trip.
3. **Bathroom.** Jump across the toilet, sink, shower, high wall shelf and lower launch shelf. The vent lip is 127 world pixels above the launch shelf. Under packaged tuning a normal jump rises about 108 pixels and a crouch jump about 243. Crouch jump into the vent, hold crouch through its low section, then stand and run through the taller section. Reversing out drops an anvil. The far end leads down onto the kitchen counter.
4. **Kitchen.** Travel left across the table, chair, island, microwave, fridge, wall shelf, stove and dishwasher. The height changes alternate between short hops, climbs and descending landings. Bait the light from the table's left edge and retreat before it falls. It collides with the chair and breaks into pixel fragments. The water remains lethal.
5. **Living room.** Three 220-pixel pillars overlap during a 2.7-second cycle, with 0.3-second floor warnings. Their active windows are 0.3–1.7, 0.8–2.2 and 1.3–2.65 seconds. Time each crossing, then jump onto the small step. Jump left to the shelf above the monster and hot coals. The shelf cracks while loaded and breaks after 0.9 seconds. Jump off promptly toward the garage. The monster's low breath still runs on a 1.8-second cycle, warning for 0.3 seconds and firing until 0.85 seconds. Returning to the kitchen is fatal.
6. **Garage.** The gas starts at the entrance and the HUD gives the student 18 seconds to leave. Cross the workbench and two cars toward the two large background doors. GARAGE is the left trap and DOORS is the right trap. Pressing E at either kills the student.
7. **The key and real exit.** A light drops between the two traps when the student steps off the last car. It hits the floor, breaks and drops a key. Pick up the key, then continue walking left into the low side corridor. The real side door is far enough left to stay outside the initial view of the two traps. Press E there to unlock it, then W or Up to enter Level 1. Returning to the living room or running out of time is fatal.

## Checkpoints and saves

Every death plays a two-second effect while the scene stays visible. World objects and stage clocks continue, including traffic, falling lights, birds, fire and debris. Environmental events can opt into death updates through `Event::runDuringDeath`. Player interactions and checkpoints run during normal gameplay. The camera stays fixed during the death effect, then snaps to the respawn point. A garage retry restores the light and key, relocks the side door and grants a fresh 18 seconds.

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
| End of briefing, baited lights, shattering and garage key drop | [level_0_events.cpp](../game/src/levels/level_0/level_0_events.cpp) |
| Sprite IDs, placeholder shapes, room signs, fire warnings and HUD | [level_0_sprites.cpp](../game/src/levels/level_0/level_0_sprites.cpp) |

The tutorial uses the shared Player, Typewriter, EventManager, ObjectManager and collision system. Falling fixtures collide with level geometry and publish action-completed events on landing. Their events disable the intact object and emit square fragments through `PixelDebris`. The garage key becomes active when its light lands. The briefing listens for its own dialogue message ID so skipping or replaying another line cannot arm the trap.

To replace a shape, use its assigned Asset ID in the Game Data export. New prop IDs include `shower`, `bath_shelf`, `microwave`, `fridge`, `kitchen_shelf`, `stove`, `dishwasher` and `fireplace_shelf`. The shelf supports idle and cracking states. Collision dimensions stay in the level definition. The optional backdrop `game/resources/art/levels/level_0.png` spans the 4100 × 1250 world starting at x = -1000. See the [art authoring guide](ART_ASSETS.md).

The Audio Data ID `morning_alarm` points to `morning_alarm.mp3`. It uses the SFX slider, repeats while the student is asleep, stops on pause, and silences immediately on waking.

The gameplay viewport is 1600 × 690. The dark UI background starts there, with 24 pixels of padding above the typewriter. The tutorial looks 65 world pixels above the student's centre and uses the bedside focus while sleeping, so waking preserves the view. Other levels look 18 pixels above the centre.

Regular jumps use the original direct vertical follow, without the spring's delayed rise and settling after landing. Super jumps keep the rate-12 vertical spring through their arc and landing. The physics controller records the actual takeoff type, so pressing crouch in the air cannot change the camera mode. Starting a regular jump immediately after a super jump eases away any remaining camera lag to keep that transition continuous.

Horizontal framing uses a signed offset meter. Travelling 600 world pixels fills it from neutral to one side; reversing drains the existing charge through zero before filling the opposite side. Charge comes from actual displacement, including coasting momentum and scripted travel. Facing changes and pushing against a wall add no charge. Stopping holds the current charge. Offset is capped at 8% of visible width (64 world pixels at the current zoom). The defaults track horizontal movement and apply the distance meter directly, avoiding independent camera lag or settling after stops and reversals. At the current zoom, each pixel travelled changes the offset by at most about 0.107 world pixels. World bounds limit framing further. Restart/respawn clears charge and spring momentum, and death freezes the view.

Edit the `camera` section of [game/resources/config.yaml](../game/resources/config.yaml), then rebuild/restart. A separate tuning file can also be selected with `--config`. These values never appear in the Settings menu or get saved to player preferences/save data.

| Key | Default | Meaning / accepted range |
| --- | --- | --- |
| `horizontal_follow_rate` | 0 | Horizontal response, 0–100. 0 follows movement directly; positive values enable a spring. Lower positive values add more lag. |
| `regular_jump_follow_rate` | 0 | Regular vertical follow, including ordinary falls/climbing, 0–100. 0 restores direct tracking. |
| `super_jump_follow_rate` | 12 | Vertical spring during and after a crouch jump, 0–100. 0 follows directly. |
| `look_ahead_charge_distance` | 600 | World pixels from neutral to full charge, 1–10000. Full reversal takes twice this distance. |
| `look_ahead_max_fraction` | 0.08 | Offset cap as a fraction of visible width, 0–0.4. 0 disables look-ahead for fixed horizontal composition. |
| `look_ahead_blend_rate` | 0 | Meter-to-offset response, 0–100. 0 applies the distance meter directly; positive values add time-based smoothing and settling. |

These values are this game's tuning choices. Directional composition and separate axis responses are discussed in [Itay Keren's GDC camera presentation](https://media.gdcvault.com/gdc2015/presentations/Keren_Itay_ScrollBack.pdf) and [Unity's Cinemachine Position Composer documentation](https://docs.unity3d.com/Packages/com.unity.cinemachine@3.1/manual/CinemachinePositionComposer.html). This implementation accumulates travelled distance rather than switching focus by velocity sign.

The Entity speaks at section entrances and on deaths. Key pickup, unlocks and ordinary checkpoints use visual feedback. Level 1's redundant checkpoint taunts and repeated death-event dialogue have been removed.

## Level 1 campus ending

The rainbow trigger follows the visible entry lip. The slide lands on a longer campus sidewalk in front of the lecture-hall building. Continue right toward the labelled entrance. The surprise anvil still falls over that doorway. After it lands safely, the door becomes the exit into Level 2. The slide, sidewalk and door use the same positions for their drawings and collision objects.

## Level 2 rooftop exit

A marked TOP FLOOR door on the existing rooftop triggers `exit-level2`, unlocks Level 3 and saves the transition. Level 3 remains the unfinished encounter layout.

## Verification

The self-tests cover the expanded house route into Level 1, both baited lights hitting solid surfaces, the fireplace shelf, both trap doors, the dropped key, hidden-exit camera framing and death/checkpoint recovery. Shelf crossings run at 30, 60 and 144 FPS. Camera tests at those frame rates check gradual charge, sustained travel, brief/full reversals, stopping, direct regular jumps, preserved super-jump follow, immediate jump-mode transitions, world bounds and restart. Repeated left/right tests also require scrolling to follow actual travel with only a small composition shift, and no drift after the player stops. Additional checks cover wall pushing, configured caps, tuning round trips, invalid camera values and isolation from preferences/save data. Other regressions check the shelf's collapse, the stable waking view, the frozen death camera and continued traffic during death. Airborne crushing tests check the nearest platform, shared object/body displacement and two-second respawn at the same frame rates. The rendering smoke test verifies that debris stays on a two-pixel grid.

Later-stage fixtures cover the last cloud, rainbow, campus anvil and exit into Level 2, followed by Level 2's first climb and final rooftop jump/exit into Level 3. These fixtures seed their starting positions. They provide focused progression coverage for those sections. The traffic course and full bird-filled stairwell still need manual playthroughs.

Build and test commands are in [BUILDING.md](../BUILDING.md). A separate `build/tutorial-validation` build is available when a running game locks the primary executable.
