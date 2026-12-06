# Level 0: the house

The tutorial in **Snooze. Lose. Repeat** follows the two-storey house in the creative direction sketch. It teaches furniture platforming, crouching through a low passage, a crouch-jump escape and the garage's hidden-key puzzle. This developer walkthrough contains trap and exit spoilers.

```text
Bedroom -> hallway -> bathroom fixtures -> crouch vent -> drop
                                                         |
Side exit <- bait doors <- cars / hidden key <- fireplace <- kitchen
```

## Controls

| Action | Input |
| --- | --- |
| Wake up | Press E eight times after the alarm starts. |
| Walk | A/D or Left/Right |
| Jump | Space, W or Up |
| Crouch | Hold S, Down or either Shift while grounded. |
| Crouch jump | Hold crouch and press jump while grounded; required for the fireplace shelf. |
| Use a door | E while grounded in front of it. Every door requires the key. |
| Leave the house | Unlock the far-left side door with E, then press W or Up. |
| Dialogue | Enter reveals the current line; T replays it when allowed. |
| Pause / restart | Esc or P pauses. R or Restart begins Level 0 in bed. |

W/Up keeps its jump binding away from the real exit. At that door it operates the exit without making the player jump away from the interaction area.

## Scale and movement

Level 0 uses its own `PlayerTuning` override and native-size furniture from `level-0-sprites`. It does not alter other levels' tuning.

| Packaged house setting | Value |
| --- | --- |
| Standing / crouched collider | 16 x 32 / 16 x 16 world pixels |
| Walking / crouching speed at full stamina | 110 / 22 world pixels per second |
| Ordinary / crouch-jump apex above takeoff | About 39 / 89 world pixels |
| Ordinary / crouch-jump stamina cost | 9 / 25 |
| Camera zoom / player sprite scale | 4 / 1 |
| World bounds | x = -384 to 896; y = -96 to 448 |
| Upper / lower floor surface | y = 192 / 416 |

The movement-speed nerf was reverted; the reduced jump height remains. Relative to shared tuning, the house scales move/start speed, acceleration and friction by 0.5, gravity by 0.5, and jump speed by `0.6 * sqrt(0.5)`. The packaged crouch-jump multiplier remains 1.5. Apex values are approximate because physics uses discrete steps.

The upper floor and extended vent floor form the downstairs roof. A continuous outer roof joins the low vent ceiling. The narrow passage has 24 pixels of clearance above its floor at y = 80: the standing collider cannot pass, but the crouched collider can. Furniture collision offsets follow supporting surfaces within the sprites' transparent frames.

## Walkthrough and traps

1. **Bedroom.** After 0.8 seconds, the alarm and MASH E prompt begin. Eight presses stop the alarm and place the student beside the bed. Stamina fills over ten seconds starting on wake-up. The rising bar is the only warning to wait; there is no stay-still message or countdown. Moving, jumping, crouching or attempting to climb early causes a normal trip and a restart in bed. The Entity does not appear for this death. Once stamina is full, jump the laundry piles and head right. Pause freezes gameplay time; dialogue reveal/replay does not restart recovery.
2. **Hallway.** The bathroom leak introduces the flooded rooms. Approaching the ceiling light starts a 0.65-second rattle before it falls at 480 world pixels per second. Bait it, back away and cross after it shatters.
3. **Bathroom.** Electrified water forces a route over the toilet, sink, shower, wall shelf and vent step. Ordinary jumps reach these fixtures. Crouch to enter the vent; releasing crouch under the low roof cannot expand the collider through it.
4. **Vent.** Crawl right to earn the kitchen checkpoint before dropping. It restores a crouched player with feet at y = 80. Forward travel is safe from the anvil. After entering the vent, retreating out of its bathroom entrance drops an anvil there. This is separate from the Entity's backtracking checks. Its drawing is scaled to its 32 x 12 bounds.
5. **Kitchen.** Drop onto the right-hand counter and travel left over the table, chairs, island/microwave, sink, single cabinet, stove and dishwasher. Furniture is supported by the floor or another prop. The toaster explains the electrified flood. Bait and avoid the second falling light before continuing into the living room.
6. **Living room.** Cross three fire grates, then crouch jump onto the shelf above the fireplace monster. The hot, solid hearth blocks the floor route; an ordinary jump cannot clear it. The shelf is 64 pixels above the floor, between the two jump apexes. The monster charges and spits travelling fireballs along the floor. Stay above them and move left across the shelf into the garage. The shelf cracks after 1.2 seconds of accumulated load and falls after 2.4 seconds. Hopping does not repair it; falling onto the burning hearth kills the player.
7. **Garage.** A pipe bursts and low gas makes the workbench and cars the safe route. There is no garage countdown. Cross the cars before investigating the doors. All three doors are locked without the key: E displays `Locked` without opening anything, releasing gas, moving the player or enabling the exit.
8. **Key and real exit.** After standing on the left car and moving off its left side, the light behind the student falls onto that car. It breaks the middle roof section and exposes a key inside. Backtrack using the low return step, jump onto the car, drop through the hole and jump back out. Pickup only displays `Key get` in the top-right notification, with no Entity dialogue. With the key, E opens either bait door into a lethal gas room. The real exit is the small side door at x = -360, beyond the extended corridor to the left. It stays outside the camera view while inspecting either bait door; walking farther left reveals it. E unlocks it; W/Up requests departure after its 0.55-second opening. A W press during opening is remembered while the student stays in front of the door. Walking away cancels pending departure.

### Fireplace timings

The 80-pixel fire pillars repeat on a 3.6-second clock. Each grate gives a 0.4-second warning before its active interval:

| Pillar | Active interval within the cycle |
| --- | --- |
| Right | 0.50-1.60 seconds |
| Middle | 1.25-2.35 seconds |
| Left | 2.00-3.10 seconds |

The monster wakes when approached. Its first fireball follows a 0.7-second wind-up. Bursts contain three shots 0.28 seconds apart, followed by a 1.8-second pause. Four pooled projectiles travel right at 132 world pixels per second. Their 12 x 12 drawings have forgiving 6 x 6 core hitboxes. They clear after leaving the room, on death and when the garage checkpoint is reached.

The monster uses a procedural pixel-art body, glowing eyes, furnace flames and charging/spitting states. There is no fireplace-monster PNG in the supplied branch.

## Backtracking

Repositioning and returning through the previous room are allowed. The Entity only reacts after two continuous seconds beyond a distant boundary. Returning to safety resets that grace period completely.

| Current checkpoint | Entity boundary |
| --- | --- |
| Ready beside the bed | x < 96, after entering the hallway |
| Bathroom | x < 176, deep in the bedroom |
| Kitchen | No Entity boundary; the vent-retreat anvil remains armed |
| Living room | x > 816, near the far kitchen counter |
| Garage | x > 624, past the living room and into the kitchen |

After the grace period, movement freezes and a large tilted Entity crop covers the canvas, including the HUD. The player vanishes after 0.22 seconds; the overlay clears at 0.38 seconds. There is no Entity death message or corpse. Backtracking for the garage key stays within the allowed area.

## Checkpoints and saves

| Saved value | Respawn location | When earned |
| --- | --- | --- |
| 0 | Asleep in bed | Fresh game or explicit Level 0 restart |
| 1 | Beside the bed, ready to move | Finish recovery |
| 2 | Dry bathroom entrance | Escape the hallway |
| 3 | Crouched at the top of the vent, before falling | Reach the kitchen end of the vent |
| 4 | Dry living-room floor | Cross the kitchen |
| 5 | Garage entrance | Escape over the fireplace shelf |

The runtime `game.yaml` stores `session.last_level` and `progress.tutorial_checkpoint`. Continue loads the last played level and restores the saved room when resuming an active tutorial run after relaunch. Confirming a return to the main menu or level selector clears the abandoned run's checkpoint; Continue then starts that level from the beginning. Pausing, changing settings and cancelling an exit warning preserve the checkpoint. New Game and Reset Progress clear progression and reset the last played level to 0. Finishing Level 0 clears its checkpoint, unlocks Level 1 and loads the street; replaying earlier levels preserves later unlocks. Finishing Level 3 leaves it as the last played level, so Continue returns to Level 3.

`debug.unlock_all_levels` controls developer access independently of saves. While enabled, death checkpoints work within the current run, but progression writes are disabled. Check its actual value in `game/resources/config.yaml` when testing saves.

Deaths use the shared two-second interval, then reset the room's objects and local state. A garage retry restores the car roof, light and key, clears the bait doors' gas and relocks every door. The key must be obtained again. Opening trips, Entity vanishes, gas, electric, fire and crush effects remain distinct. Crush blood uses small pixels that fade within about 0.4 seconds; shattered-object fragments expire within about 0.45 seconds instead of lingering through the death pause.

## Editing and art handoff

| Change | File |
| --- | --- |
| Layout, local tuning, checkpoints, doors, backtracking and fireballs | [level_0.cpp](../game/src/levels/level_0/level_0.cpp) |
| Phase state, grace period, shelf lifetime and projectile pool | [level_0.h](../game/src/levels/level_0/level_0.h) |
| Light delays, shattering and broken car roof/key activation | [level_0_events.cpp](../game/src/levels/level_0/level_0_events.cpp) |
| Sprites, monster drawing, shelf animation and HUD/Entity overlay | [level_0_sprites.cpp](../game/src/levels/level_0/level_0_sprites.cpp) |
| Movement and crouched checkpoint reset | [player.cpp](../game/src/player/player.cpp) |
| Death presentation and small blood pixels | [death_effect.cpp](../game/src/player/death_effect.cpp) |

All 16 supplied character/furniture PNGs are used; see their IDs, dimensions and placements in the [art guide](ART_ASSETS.md#level-0-supplied-sprites). Complete sprite frames are fitted to authored bounds, preserving transparent padding; collisions are authored separately. Most props and the player use native dimensions, cars use 1.5x dimensions and the second laundry pile uses 2x dimensions. The optional house backdrop spans the current 1280 x 544 world, starting at (-384, -96). Scenery uses no room-name labels, direction text or garage sign; interaction instructions appear in the HUD.

The camera follows the standing visual centre with bounds and pixel snapping. Upstairs framing stays within the house; downstairs framing includes the side exit. `DrawOverlay` runs after the HUD and dialogue so the Entity covers both. Hitbox labels retain a readable canvas size independently of camera zoom.

The `morning_alarm` Audio Data entry loops during the alarm phase, uses the SFX volume and stops on wake-up or pause.

## Verification

`game/tests/level0_tests.cpp` drives the real controller through the complete bed-to-Level-1 route at 30, 60 and 144 FPS. It checks recovery/tripping, reduced jump height, crouch vent, retreat-only anvil, vent checkpoint, fireball hits, standing-jump rejection, successful crouch-jump escape, shelf collapse, backtracking grace/reset, the car-hole key and level handoff. Every door is tested without the key and after collecting it. Bait-door checks verify that the real exit is off-screen; bait-door deaths also verify that retries relock doors and clear the old key.

Asset checks require a placement for every supplied furniture/Entity sprite and a player mapping. Rendering checks verify PNG loading, fixed-size hitbox labels, anvil drawing bounds, recovery without a warning panel, the fullscreen Entity crop and its disappearance, and fading death particles. Smoke captures cover the kitchen, fireballs, shelf crossing/collapse, car hole, key notification and side exit.

These are automated routes and rendering checks, with captured frames visually reviewed; they do not establish manual play feel. The last local smoke runs completed the level captures but failed the separate fullscreen/windowed-size restoration assertion (`Windowed size was not restored`). See [BUILDING.md](../BUILDING.md) for commands.
