# Event manager

**Code:** [`event_manager.h`](../../game/src/levels/event_manager.h), [`event_manager.cpp`](../../game/src/levels/event_manager.cpp), [`level.h`](../../game/src/levels/level.h).

`EventManager` runs registered events in registration order. Each `Event` has a unique `id`, optional `condition`, `execute` callback, optional prerequisite IDs and notification matcher. Register prerequisites first; invalid IDs/dependencies are rejected.

```cpp
Events().RegisterEvent({
    .id = "example",
    .condition = [this] { return Objects().IsActive("example-platform"); },
    .execute = [this] { RequestSound("player_land"); }
});
```

Events are one-shot by default. `repeatable` re-arms after its condition stops holding (or after a new matching notification). `runDuringDeath` allows explicitly selected events while the death animation runs. `Reset` clears completion/arming and pending notifications.

`Notify(EventNotification)` supplies a topic, optional source ID, dialogue reveal method and object ID. All events can inspect the same batch for one update; notifications raised by callbacks wait until the next update. Match the exact source where possible; use `objectEvents`/`dialogueEvents` constants rather than ad hoc strings. Use level action wrappers to publish object transitions and dialogue milestones instead of polling artwork or wall-clock delays.
