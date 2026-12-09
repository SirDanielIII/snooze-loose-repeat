# Objects and ownership

**Code:** [`game_object.h`](../../game/src/objects/game_object.h), [`object_manager.h`](../../game/src/objects/object_manager.h), [`moving_object.cpp`](../../game/src/objects/moving_object.cpp).

A `GameObjectDefinition` declares a unique ID, object/collision type, position, size, optional collision offset/size, motion parameters, initial state, visibility/activity, asset ID and trigger behavior. `ObjectManager::Create` chooses `GameObject`, `MovingObject` or `FallingObject`; `Spawn` uses the same path.

```cpp
Objects().Create({.id = "example-platform", .type = ObjectType::Static,
                  .collision = CollisionType::Solid,
                  .position = {100, 200}, .size = {80, 20}});
```

- `Get(id)` searches the owned objects by ID and returns a pointer or `nullptr`. The manager owns objects; `Remove`/`Clear` invalidate removed pointers. The ordered vector remains authoritative for simulation, contact order and drawing.
- `Activate`/`Deactivate`, `SetState`, `StartFall` change object state. Level wrappers (`ActivateObject`, `DeactivateObject`, `StartObjectFall`) publish the corresponding notifications; use those when events must react.
- `Bounds()` is visual geometry; `CollisionBounds()` is authored collision geometry. Visibility and activity are separate. An invisible collider can still be active.
- `UpdateAll` snapshots prior bounds, advances motion, then resolves environment-colliding bodies in original order. `Colliders(extraCapacity)` returns a fresh ordered snapshot with optional space for extra colliders.
- `ResetAll` restores authored state. Install procedural fallback art with `SetStandIn`; sprite mappings can override the definition's asset ID.

Object IDs are stable identities, not display names. Do not reuse an ID before removing its previous object; keep references and sprite mappings consistent.
