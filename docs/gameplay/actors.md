# Hazards, actors and effects

**Code:** [`bird.h`](../../game/src/objects/bird.h), [`bird.cpp`](../../game/src/objects/bird.cpp), [`pixel_debris.h`](../../game/src/engine/graphics/pixel_debris.h), [`jump_particles.h`](../../game/src/player/jump_particles.h).

`Bird` implements `PoleFlight`, `PatrolFlight` and `PathFlight`. Construct with one flight definition, `Reset` or `Wake` at the appropriate lifecycle point, then `Update(dt,levelSeconds,playerBounds)`. `HitByBird` in `Level` handles scripted contact, immunity, attack cooldown, sound and knockback. Use stable contact IDs. Each level submits its bird sprites in its own `SubmitSprites` implementation. Local scripts retain responsibility for death attribution and wake/reset conditions.

Falling or moving hazards use `GameObjectDefinition` and the shared object manager. Scripted hazards with custom geometry use `ScriptContact`; call it every frame while enabled. Use `StartObjectFall` for authored falling objects and `DropPunishmentAnvil` for the shared inactivity punishment. Avoid direct damage when the normal hazard path is sufficient.

`PixelDebris` and `JumpParticles` update elapsed time and draw transient visual effects. Level helpers such as `ShatterObject` create effects while maintaining object state. Effects may continue during death; do not couple their lifetime to whether the player sprite is drawn. Keep collision geometry independent from cosmetic debris.
