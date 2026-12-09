# Dialogue and typewriter

**Code:** [`dialogue.h`](../../game/src/ui/dialogue/dialogue.h), [`dialogue.cpp`](../../game/src/ui/dialogue/dialogue.cpp), [`level.h`](../../game/src/levels/level.h).

`Level::Say(DialogueCue, DialoguePolicy)` requests dialogue. A cue includes text, speaker (default The Entity), speed multiplier, start delay, font size and `DialogueEffects` (including hold time). `WhenAvailable` returns 0 when busy; use `CanSay()` for a retryable event condition. `Interrupt` replaces the current cue. A nonzero message ID identifies the accepted cue.

```cpp
Say({.text = RandomDialogue({"First line.", "Another line."}),
     .effects = {.holdSeconds = 2.0f}});
```

`Typewriter` reveals text according to the configured characters per second × cue multiplier; 0 means instant. Level code handles speaker fade, start delay and blip sounds. Do not set instant speed unless it is deliberate. The dialogue panel displays the current or fading outgoing cue.

`dialogueEvents::revealStarted` and `revealCompleted` notifications identify the message and natural/instant reveal method; use these instead of hard-coded delays when a script depends on reveal. `RandomDialogue` chooses one option; existing stage-specific death pools should be selected by the actual hazard source. Preserve RNG order when refactoring scripts.
