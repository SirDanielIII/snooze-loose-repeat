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
| Use the microwave | E while close to it; it explodes once per kitchen attempt. |
| Leave the house | Unlock the far-left side door with E, then press E again. |
| Dialogue | Enter reveals the current line; T replays it when allowed. |
| Pause / restart | Esc or P pauses. R or Restart begins Level 0 in bed. |

W/Up always jumps. E handles the microwave and door interactions, including leaving through the real exit.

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
3. **Bathroom.** Electrified water forces a route over the toilet and sink, then a crouch jump over the shower onto the existing wall shelf and vent step. Touching the shower trips and kills the student; the Entity says, "I forgot comp sci students were allergic to showers." The same death message immediately explains the crouch jump (hold S, then press Space), and bathroom retries repeat the lesson after it is unlocked. These instructions appear instantly so the death interval cannot cut them off. The bathroom layout is unchanged. Both shelves shake after 0.65 seconds of accumulated standing time, then break and fall at 1.4 seconds. Hopping off pauses their load timer and stops the shaking without repairing them. Shaking is the only warning overlay; furniture has no procedural cracks. Crouch to enter the vent; releasing crouch under the low roof cannot expand the collider through it.
4. **Vent.** Crawl right to earn the kitchen checkpoint before dropping. It restores a crouched player with feet at y = 80. Forward travel is safe from the anvil. After entering the vent, retreating out of its bathroom entrance centres a falling anvil over the player and briefly holds them for the unavoidable crush. Invincibility bypasses this punishment. Its drawing fits its 36 x 16 bounds.
5. **Kitchen.** Steer left during the vent drop to catch the fridge; falling straight down lands in the electrified water. A notch below the vent gives room to turn. Jump left across the stove, then the grounded dining table. The table is shifted slightly left, with one chair on its right. Bait the light from the table, then move onto the chair beyond the light's right edge to dodge it. The chair has a solid seat hitbox and still breaks under sustained load. Crouch jump back onto the dishwasher, then cross the microwave/cupboards and low exit counter. The chair, table, island, wall cabinet and sink/counter cabinets use the same 0.65-second warning and 1.4-second accumulated standing limit as the bathroom shelves. They stop shaking when unloaded. Their collision disappears when they break; the detached furniture falls and shatters. The toaster explains the electrified flood. The HUD shows `E  Use microwave` only while grounded on top of the microwave or standing immediately alongside it (within two world pixels of its collision edge, with vertical overlap). E explodes the microwave and kills the student; the Entity's death line is "I think you need a new microwave." Furniture and the microwave reset on a checkpoint retry.
6. **Living room.** The checkpoint saves as soon as the whole player clears the kitchen doorway, including a crossing followed by a fatal contact in the same physics frame. Cross three fire grates, then crouch jump onto the fireplace monster to get past it. The monster charges and spits travelling fireballs along the floor. Stay above them and move left into the garage.
7. **Garage.** Its checkpoint saves as soon as the whole player clears the garage doorway, including a fatal first frame inside. A pipe bursts and low gas makes the workbench and cars the safe route. There is no garage countdown. Cross the cars before investigating the doors. All three doors are locked without the key: E displays `Locked` without opening anything, releasing gas, moving the player or enabling the exit.
8. **Key and real exit.** After standing on the left car and moving off its left side, the light behind the student falls onto that car. It breaks the middle roof section and exposes a key inside. Backtrack using the low return step, jump onto the car, drop through the hole and jump back out. Pickup only displays `Key get` in the top-right notification, with no Entity dialogue. With the key, E opens either bait door into a lethal gas room. The real exit is the small side door at x = -360, beyond the extended corridor to the left. It stays outside the camera view while inspecting either bait door; walking farther left reveals it. E unlocks it; a second E press requests departure after its 0.55-second opening. An E press during opening is remembered while the student stays in front of the door. Walking away cancels pending departure.

### Fireplace timings

The 80-pixel fire pillars repeat on a 3.6-second clock. Each grate gives a 0.4-second warning before its active interval:

| Pillar | Active interval within the cycle |
| --- | --- |
| Right | 0.50-1.60 seconds |
| Middle | 1.25-2.35 seconds |
| Left | 2.00-3.10 seconds |

The fireplace and grates keep running throughout the level, including after reaching the garage. The first fireball fires after one second. A repeating five-volley pattern uses single, single, triple, single, triple shots, with 0.18 seconds between burst shots and uneven pauses of 2.2, 3.7, 2.6, 4.1 and 3.1 seconds. Four pooled projectiles travel right at 132 world pixels per second. Their 12 x 12 drawings have forgiving 6 x 6 core hitboxes. They clear after leaving the room or on death. Offscreen fire hazards stay simulated without playing their sound cues.

The monster uses a procedural pixel-art body, glowing eyes, furnace flames and charging/spitting states. There is no fireplace-monster PNG in the supplied branch.

## Backtracking

Backtracking is based on position. Repositioning within a section is allowed, and crossing its retreat boundary immediately calls the Entity. There is no time grace period. The kitchen retains its extra room to reposition.

| Current checkpoint | Entity boundary |
| --- | --- |
| Ready beside the bed | x < 96, after entering the hallway |
| Bathroom | x < 344, back in the hallway |
| Kitchen | x < 720 while still in the vent; the vent-retreat anvil also remains armed |
| Living room | x > 648, back in the kitchen |
| Garage | x > 440, about halfway back across the living room |

On crossing the boundary, movement freezes and a large tilted Entity crop covers the canvas, including the HUD. The player vanishes and the death sound starts immediately; the overlay clears at 0.65 seconds. There is no Entity death message or corpse. Backtracking for the garage key or returning to the fireplace stays within the allowed area. Garage gas and pipe animation run before the garage checkpoint, so they animate whenever visible. Opening a keyed bait door releases gas and rising particles at that door without moving the player.

## Checkpoints and saves

| Saved value | Respawn location | When earned |
| --- | --- | --- |
| 0 | Asleep in bed | Fresh game or explicit Level 0 restart |
| 1 | Beside the bed, ready to move | Finish recovery |
| 2 | Dry bathroom entrance | Escape the hallway |
| 3 | Crouched at the top of the vent, before falling | Reach the kitchen end of the vent |
| 4 | Dry living-room floor | Move the whole player past the kitchen doorway; a later fatal contact in that frame preserves it |
| 5 | Garage entrance | Move the whole player past the garage doorway; a later fatal contact in that frame preserves it |

The runtime `game.yaml` stores `session.last_level` and `progress.tutorial_checkpoint`. Continue loads the last played level and restores the saved room when resuming an active tutorial run after relaunch. Confirming a return to the main menu or level selector clears the abandoned run's checkpoint; Continue then starts that level from the beginning. Pausing, changing settings and cancelling an exit warning preserve the checkpoint. New Game and Reset Progress clear progression and reset the last played level to 0. Finishing Level 0 clears its checkpoint, unlocks Level 1 and loads the street; replaying earlier levels preserves later unlocks. Finishing Level 3 leaves it as the last played level, so Continue returns to Level 3.

`debug.unlock_all_levels` controls developer access independently of saves. While enabled, death checkpoints work within the current run, but progression writes are disabled. Check its actual value in `game/resources/config.yaml` when testing saves.

Deaths use the shared two-second interval, then reset the room's objects and local state. A garage retry restores the car roof, light and key, clears the bait doors' gas and relocks every door. The key must be obtained again. Opening trips, Entity vanishes, gas, electric, fire and crush effects remain distinct. Crush blood keeps moving, starts fading after one second and clears after about 1.6 seconds. A crushing anvil stays grounded until respawn. The vent anvil drops from above the camera through the ceiling instead of appearing beside the player's head. Shattered light fragments expire after about 0.45 seconds.

## Editing and art handoff

| Change | File |
| --- | --- |
| Layout, local tuning, checkpoints, doors, backtracking and fireballs | [level_0.cpp](../game/src/levels/level_0/level_0.cpp) |
| Phase state, furniture lifetime and projectile pool | [level_0.h](../game/src/levels/level_0/level_0.h) |
| Light delays, shattering and broken car roof/key activation | [level_0_events.cpp](../game/src/levels/level_0/level_0_events.cpp) |
| Sprites, monster drawing, shelf animation and HUD/Entity overlay | [level_0_sprites.cpp](../game/src/levels/level_0/level_0_sprites.cpp) |
| Movement and crouched checkpoint reset | [player.cpp](../game/src/player/player.cpp) |
| Death presentation and small blood pixels | [death_effect.cpp](../game/src/player/death_effect.cpp) |

All 16 supplied character/furniture PNGs are used; see their IDs, dimensions and placements in the [art guide](ART_ASSETS.md#level-0-supplied-sprites). Complete sprite frames are fitted to authored bounds, preserving transparent padding; collisions are authored separately. Most props and the player use native dimensions, cars use 1.5x dimensions and the second laundry pile uses 2x dimensions. The optional house backdrop spans the current 1280 x 544 world, starting at (-384, -96). Scenery uses no room-name labels, direction text or garage sign; interaction instructions appear in the HUD.

The camera follows eight world pixels above the standing visual centre, with matching shifted bounds and pixel snapping. The sleeping and awake opening views match. Upstairs framing stays within the house. Downstairs, the real side door stays hidden until the player reaches the corridor entrance near x = -104 at floor level; the camera then reveals it smoothly. The leaking pipe gas and exposed floor vapour are lethal, while the cars and workbench provide safe cover. `DrawOverlay` runs after the HUD and dialogue so the Entity covers both. Hitbox labels retain a readable canvas size independently of camera zoom.

The `morning_alarm` Audio Data entry loops during the alarm phase, uses the SFX volume and stops on wake-up or pause.

## Verification

`game/tests/level0_tests.cpp` checks wake-up/recovery, reduced house movement/jump tuning, checkpoint respawns and key-gated door behavior. At 30/60/144 FPS it checks locked doors without the key, the actual key trigger, E unlock/entry/queueing, W jumping, bait-door gas deaths, retry relocking and the Level 1 handoff. Fixtures use the current objects rather than the old full-house walkthrough's furniture coordinates.

Rendering checks cover fading death particles, the full-screen Entity overlay, sign alignment and all level renderers. The save-persistence smoke check uses a temporary directory. Full house playthroughs remain a manual reachability/pacing check after geometry edits. See [the test guide](../game/tests/README.md) for commands and suite ownership.
