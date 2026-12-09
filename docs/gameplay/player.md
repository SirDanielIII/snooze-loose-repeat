# Player and death lifecycle

**Code:** [`player.h`](../../game/src/player/player.h), [`player.cpp`](../../game/src/player/player.cpp), [`death_effect.cpp`](../../game/src/player/death_effect.cpp), [`level.cpp`](../../game/src/levels/level.cpp).

`Player::Update` consumes `InputFrame`, tuning and a collision scene; it handles acceleration, gravity, support, health, stamina, crouching, jumping, climbing and knockback. Shared simulation uses substeps <=1/120 s. Crouching shrinks the body with feet fixed; release cannot stand through a ceiling. Crouch jumps have their own takeoff and stamina rules. Exhaustion limits movement; it is not automatically a death.

`Bounds()` is the collider; visual bounds are distinct. `TakeJump()` and `TakeCrouchJump()` consume one-shot cues used for sounds and particles. `Animator` tracks the visual state independently. Level hooks can suspend normal motion or steer a scripted pose without changing shared input bindings.

`Level::Die(source, impulse)` starts the death flow; source identity selects effects and stage dialogue. `BeginDeath` also handles deaths caused directly by player physics. `DeathEffect` controls the visual sequence; `OnPlayerDeath` chooses local responses, `OnDeathUpdate` handles intentional continuing effects. `RestartCheckpoint` restores the player and level-specific state when allowed by lives. `Game` records spent lives via shared progression, not individual hazards.

Invincibility uses `GameConfig::DebugEnabled(DebugOption::Invincible)`. It blocks ordinary hazard deaths but not `world-fall` or `sky-fall`; see [Debug options](../core/debug.md). Infinite stamina is a separate flag.

Keep all hazard-specific death attribution, dialogue pools and respawn state in the appropriate subclass. Do not reset environmental hazards in a draw call or skip the death update clock.
