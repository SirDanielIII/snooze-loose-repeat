# Collision and contacts

**Code:** [`collision_system.h`](../../game/src/engine/collision/collision_system.h), [`collision_system.cpp`](../../game/src/engine/collision/collision_system.cpp), [`level.cpp`](../../game/src/levels/level.cpp).

`CollisionSystem` consumes world-space `Collider` values with current/previous rectangles, ID, type and layer/mask filter. `Solid` blocks, `OneWay` supports from above, `Hazard` damages/kills through level rules, `Trigger` reports overlap, and `None` is nonblocking. Art does not define physics.

`Move(body,velocity,dt,filter,self)` resolves swept AABB motion, including relative movement, platform support and crushing; it returns grounded/crushed and contact information. `Supported`, `CanOccupy`, `SnapToWall` are queries used by player control. `Slice(from,to)` interpolates a scene for a fractional interval. `TrackContacts` emits entry/exit transitions.

The level rebuilds an ordered snapshot after every object physics step and appends configured world boundaries. `SetColliders` replaces the snapshot without resetting contact history. Environment-colliding objects rebuild the snapshot after each resolved object, preserving earlier moves.

For scripted shapes, call `Level::ScriptContact(id,bounds,type,enabled,obstacleSensor,sensorShape)` each update while the shape exists. Convex polygon sensors use offsets relative to collider position; an optional clip range limits contact. Keep IDs stable and use the shared bird helper for knockback. Debug hitboxes draw the shared and scripted collision scenes. Never skip physics for offscreen objects merely to improve FPS.
