#include "levels/level.h"
#include "levels/progression.h"
#include "objects/bird.h"
#include "engine/graphics/layout.h"
#include "engine/graphics/placeholder_art.h"
#include "ui/text/text.h"
#include "ui/hud/gameplay_hud.h"
#include "ui/theme.h"
#include "rlgl.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <string_view>
#include <utility>

namespace rage {
    namespace {
        bool IsVoidDeath(std::string_view source) {
            return source == "world-fall" || source == "sky-fall";
        }
    }

    std::string RandomDialogue(const std::vector<std::string> &options) {
        if (options.empty()) return {};
        return options[GetRandomValue(0, static_cast<int>(options.size()) - 1)];
    }

    std::string RandomStaminaDeathDialogue() {
        return RandomDialogue({
            "Stamina is a limited resource, genius.",
            "Maybe let that stamina bar refill before trying that again?",
            "Bro ran out of stamina AND luck.",
            "That stamina bar is not just decoration, you know.",
            "You used up all your energy just to do that?"
        });
    }

    Level::Level(const LevelDefinition &definition) : definition(definition) {
        camera.offset = {worldViewport.width / 2, worldViewport.y + worldViewport.height / 2};
        camera.zoom = definition.cameraZoom;
        // Objects are initialised when the level loads, from its
        // definitions. Leaving a level destroys the Level (and this
        // manager with it), so no object can outlive its level.
        for (const auto &objectDefinition : definition.objects) {
            objects.Create(objectDefinition);
        }
        // The level's sprites file assigns Asset IDs to its objects by name. A name ending
        // in '*' covers every object whose id starts with the rest ("car-*"); later lines
        // win, so one object can be given different art after its group.
        for (const auto &sprite : definition.sprites) {
            const bool group = !sprite.thing.empty() && sprite.thing.back() == '*';
            const std::string_view prefix(sprite.thing.data(), sprite.thing.size() - (group ? 1 : 0));
            int matched = 0;
            for (const auto &object : objects.Objects()) {
                const std::string_view id = object->Id();
                if (group ? id.starts_with(prefix) : id == prefix) {
                    object->SetAssetId(sprite.assetId);
                    ++matched;
                }
            }
            if (matched == 0) unmatchedSprites.push_back(sprite.thing);
        }
        respawnPoint = definition.spawn;
    }

    void Level::Reset(const GameConfig &config) {
        preferredTextSpeed = config.charactersPerSecond;
        staminaDeathThreshold = PlayerTuning(config).lowStaminaThreshold;
        player.Reset(definition.spawn, PlayerTuning(config));
        Restart();
    }

    void Level::Restart() {
        objects.Remove("punishment-anvil");
        inactivitySeconds = punishmentRestSeconds = 0;
        punishmentMessage.clear();
        events.Reset();
        player.RecordDamageSource({});
        player.Reset(definition.spawn);
        jumpParticles.Clear();
        deathEffect.Clear();
        debris.Clear();
        crushingObject.clear();
        crushingAnvil = false;
        respawnPoint = definition.spawn;
        levelComplete = false;
        openedDoors.clear();
        objects.ResetAll();
        collisions.Reset();
        scriptCollisions.Reset();
        scriptBounds.clear();
        scriptShapes.clear();
        scriptContacts.clear();
        previousScriptContacts.clear();
        playerAnimator = {};
        playerAnimator.SetState("idle");
        soundRequests.clear();
        trackingPlayerSounds = false; // A restart is not a landing.
        wasWalkingForSound = false;
        footstepDistance = 0;
        playerFacing = Facing::Right;
        elapsedSeconds = 0;
        speakerFadeRemaining = 0;
        currentCue.id = 0;
        auto intro = definition.intro;
        if (!definition.introOptions.empty()) intro.text = RandomDialogue(definition.introOptions);
        Say(std::move(intro));
        OnReset();
        RefreshColliders();
        UpdateCamera();
    }

    void Level::RestartCheckpoint() {
        objects.Remove("punishment-anvil");
        inactivitySeconds = punishmentRestSeconds = 0;
        punishmentMessage.clear();
        deathEffect.Clear();
        jumpParticles.Clear();
        debris.Clear();
        crushingObject.clear();
        crushingAnvil = false;
        levelComplete = false;
        soundRequests.clear();
        OnRespawn();
        playerAnimator = {};
        playerAnimator.SetState("idle");
        collisions.Reset();
        scriptCollisions.Reset();
        scriptBounds.clear();
        scriptShapes.clear();
        scriptContacts.clear();
        previousScriptContacts.clear();
        trackingPlayerSounds = wasWalkingForSound = false;
        footstepDistance = 0;
        RefreshColliders();
        UpdateCamera();
        soundRequests.push_back({.action = SoundAction::StopEffects});
        RequestSound("respawn");
    }

    bool Level::DebugJumpToCheckpoint(int number) {
        if (number != 1) return false;
        Restart();
        return true;
    }

    void Level::Update(float dt, const InputFrame &input, const GameConfig &config) {
        invincible = config.DebugEnabled(DebugOption::Invincible);
        if (!std::isfinite(dt) || dt < 0) return;
        if (config.DebugEnabled(DebugOption::CheckpointShortcuts) && input.checkpointShortcut > 0 &&
            DebugJumpToCheckpoint(input.checkpointShortcut)) {
            RefreshColliders();
            UpdateCamera();
            soundRequests.push_back({.action = SoundAction::StopEffects});
            return;
        }
        debris.Update(dt);
        elapsedSeconds += dt;
        requestedThisFrame = false;
        preferredTextSpeed = config.charactersPerSecond;
        const bool instant = ApplyDialogueSpeed();
        const auto revealMethod = instant ? DialogueRevealMethod::Instant : DialogueRevealMethod::Natural;
        // Keep the old speaker visible while fading out; the new cue starts at zero opacity.
        const float transitionTime = std::min(dt, speakerFadeRemaining);
        speakerFadeRemaining = std::max(0.0f, speakerFadeRemaining - transitionTime);
        const float dialogueDt = dt - transitionTime;
        const float revealTime = std::max(0.0f, dialogueDt - dialogueDelay);
        dialogueDelay = std::max(0.0f, dialogueDelay - dialogueDt);
        const auto previousBytes = dialogue.writer.VisibleBytes();
        dialogueBlipCooldown = std::max(0.0f, dialogueBlipCooldown - dt);
        dialogue.writer.Update(revealTime);
        const auto printed = dialogue.writer.VisibleText().substr(previousBytes);
        if (!instant && dialogueBlipCooldown <= 0.0001f &&
            std::any_of(printed.begin(), printed.end(), [](unsigned char c) { return !std::isspace(c); })) {
            if (currentCue.speaker == "The Entity") RequestSound("blip_entity");
            else if (currentCue.speaker == "You") RequestSound("blip_player");
            dialogueBlipCooldown = 0.1f; // At most one cue per update; never catch up with a burst.
        }
        PublishDialogueMilestones(revealMethod);
        if (deathEffect.Active()) {
            float remaining = dt;
            do {
                const float step = std::min(remaining, 1.0f / 120);
                objects.UpdateAll(step, crushingObject);
                RefreshColliders();
                PublishObjectCompletions();
                remaining -= step;
            } while (remaining > 0);
            deathEffect.Update(dt);
            const float drop = deathEffect.DropOffset();
            if (drop > 0) {
                player.SetPosition({deathPosition.x, deathPosition.y + drop});
                if (auto *object = objects.Get(crushingObject))
                    object->SetPosition({crushingObjectPosition.x, crushingObjectPosition.y + drop});
            }
            if (!deathEffect.Slamming()) {
                if (crushingAnvil) {
                    if (auto* object = objects.Get(crushingObject)) {
                        const auto body = player.Bounds();
                        object->SetPosition({crushingObjectPosition.x, body.y + body.height - object->Size().y});
                        object->OnBlocked({.grounded = true});
                    }
                } else crushingObject.clear();
            }
            OnDeathUpdate(dt);
            events.Update(true);
            if (deathEffect.Finished() && !OutOfLives(config, static_cast<int>(definition.id))) {
                RestartCheckpoint();
            }
            UpdateCamera();
            return;
        }
        InputFrame playerInput = PlayerControls(input);
        const auto playerConfig = PlayerTuning(config);
        staminaDeathThreshold = playerConfig.lowStaminaThreshold;
        playerInput.climb = playerInput.climb && CanClimb();
        // Objects and actors advance on the same clock, including long frames.
        scriptPlayerFrom = player.Bounds();
        float remaining = dt;
        do {
            const float step = std::min(remaining, 1.0f / 120.0f);
            objects.UpdateAll(step);
            RefreshColliders();
            // A zero-time contact query keeps scripted poses supported without advancing
            // movement or stamina. Objects and dialogue keep their normal clock.
            player.Update(SimulatePlayer() ? step : 0.0f, playerInput, playerConfig, collisions);
            if (CheckHazardsAndTriggers()) break;
            remaining -= step;
        } while (remaining > 0);
        jumpParticles.Update(dt);
        if (const auto feet = player.TakeCrouchJump()) jumpParticles.Emit(*feet);
        UpdatePlayerAnimation(dt, playerInput);
        UpdatePlayerSounds(dt);
        scriptShapes.clear();
        scriptContacts.clear();
        if (!IsDying()) OnUpdate(dt, input);
        // Stage scripts can kill through the shared player API as well as Die().
        if (player.IsDead() && !IsDying()) BeginDeath();
        scriptBounds.clear();
        for (const auto &shape : scriptShapes) scriptBounds[shape.id] = shape;
        for (const auto &event : scriptCollisions.TrackContacts("player", scriptContacts)) {
            const auto &c = event.contact;
            events.Notify({event.phase == ContactPhase::Enter ? objectEvents::contactEntered : objectEvents::contactExited,
                           ObjectNotificationId(c.objectId), DialogueRevealMethod::None, c.objectId});
        }
        previousScriptContacts = scriptContacts;
        scriptCollisions.SetColliders(scriptShapes);
        if (!IsDying()) events.Update();
        if (!IsDying()) UpdatePunishment(dt, input);
        UpdateCamera();
    }

    void Level::DropPunishmentAnvil(std::string message) {
        if (IsDying() || invincible || objects.Get("punishment-anvil")) return;
        const auto body = player.Bounds();
        const float scale = definition.playerSpriteScale;
        const Vector2 size{36 * scale, 16 * scale};
        const float viewTop = camera.target.y - worldViewport.height / (2 * camera.zoom);
        const Vector2 start{body.x + body.width / 2 - size.x / 2,
                            std::min(viewTop - size.y - 8, body.y - 160 * scale)};
        Rectangle landing = body;
        Vector2 downward{0, 1600};
        const auto scene = collisions.Slice(1, 1);
        const auto result = scene.Move(landing, downward, (definition.world.height + 2000) / downward.y);
        const float floor = result.grounded ? landing.y + landing.height : definition.world.y + definition.world.height;
        objects.Spawn({.id = "punishment-anvil", .type = ObjectType::Hazard, .collision = CollisionType::Hazard,
                       .position = start, .size = size, .velocity = {0, 600 * scale},
                       .range = {0, std::max(1.0f, floor - size.y - start.y)}, .falls = true, .assetId = "anvil"});
        objects.StartFall("punishment-anvil");
        punishmentRestSeconds = 0;
        punishmentMessage = std::move(message);
    }

    void Level::UpdatePunishment(float dt, const InputFrame &input) {
        const bool activeInput = input.move != 0 || input.jump || input.duck || input.climb || input.interact || input.face != 0;
        inactivitySeconds = activeInput || !TrackIdle() || invincible ? 0 : inactivitySeconds + dt;
        if (inactivitySeconds + 0.0001f >= 20.0f) {
            DropPunishmentAnvil();
            inactivitySeconds = 0;
        }
        if (!punishmentMessage.empty()) {
            Say({.text = punishmentMessage, .effects = {.holdSeconds = 3}}, DialoguePolicy::Interrupt);
            punishmentMessage.clear();
        }
        if (auto* anvil = objects.Get("punishment-anvil")) {
            if (anvil->State() != "land") {
                const auto body = player.Bounds();
                anvil->SetPosition({body.x + body.width / 2 - anvil->Size().x / 2, anvil->Position().y});
            } else {
                punishmentRestSeconds += dt;
                if (punishmentRestSeconds >= 2.0f) objects.Remove("punishment-anvil");
            }
        }
    }

    bool Level::ScriptContact(const std::string &id, Rectangle bounds, CollisionType type, bool enabled, bool obstacleSensor,
                              std::optional<SensorShape> sensorShape) {
        if (IsDying()) return false;
        auto previous = bounds;
        if (const auto old = scriptBounds.find(id); old != scriptBounds.end() && old->second.type != CollisionType::None)
            previous = old->second.bounds;
        scriptShapes.push_back({.id = id, .bounds = bounds, .previous = previous,
                                .type = enabled ? type : CollisionType::None, .obstacleSensor = obstacleSensor,
                                .sensorShape = std::move(sensorShape)});
        if (!enabled || !CollisionSystem::TouchesDuringMove(scriptPlayerFrom, player.Bounds(), scriptShapes.back())) return false;
        scriptContacts.push_back({id, type});
        const bool entered = std::ranges::none_of(previousScriptContacts, [&](const auto &c) { return c.objectId == id; });
        if (entered && type == CollisionType::Hazard) {
            player.RecordDamageSource(id);
            events.Notify({objectEvents::hazardHit, ObjectNotificationId(id), DialogueRevealMethod::None, id});
        }
        return entered;
    }

    bool Level::HitByBird(Bird &bird, const std::string &id) {
        if (!bird.IsActive()) return false;
        const Rectangle bounds = bird.Bounds();
        if (!ScriptContact(id, bounds, CollisionType::Trigger, true, true)
            || IsInvincible() || player.IsDead() || !bird.OnContact()) return false;
        const float direction = player.Bounds().x + player.Bounds().width / 2 < bounds.x + bounds.width / 2
            ? -1.0f : 1.0f;
        player.ApplyKnockback({direction * 320.0f, -180.0f});
        RequestSound("goose_honk");
        return true;
    }

    bool Level::ActivateObject(const std::string &id, bool playDoorSound) {
        if (!objects.Activate(id)) {
            return false;
        }
        if (const GameObject *object = objects.Get(id)) {
            NotifyObject(*object, objectEvents::activated);
            // Level 0 opens its door before departure; Level 1 plays the cue on entry.
            if (definition.id == LevelId::Level0 && id.starts_with("exit-") &&
                openedDoors.insert(id).second && playDoorSound) RequestSound("door_open");
        }
        return true;
    }

    bool Level::DeactivateObject(const std::string &id) {
        if (!objects.Deactivate(id)) {
            return false;
        }
        if (const GameObject *object = objects.Get(id)) {
            NotifyObject(*object, objectEvents::activated);
        }
        return true;
    }

    bool Level::StartObjectFall(const std::string &id) {
        return objects.StartFall(id);
    }

    void Level::ShatterObject(const std::string &id, Color color, float floorY) {
        const auto *object = objects.Get(id);
        if (!object || !object->IsActive()) return;
        debris.Burst(object->Bounds(), color, floorY);
        DeactivateObject(id);
    }

    void Level::NotifyObject(const GameObject &object, const char *topic) {
        events.Notify({topic, ObjectNotificationId(object.Id()), DialogueRevealMethod::None, object.Id()});
    }

    void Level::OnTrigger(GameObject &object) {
        // Id conventions, so levels need no code for the common cases.
        if (object.Id().rfind("checkpoint-", 0) == 0) {
            respawnPoint = object.Position();
        } else if (object.Id().rfind("exit-", 0) == 0) {
            if (openedDoors.insert(object.Id()).second) RequestSound("door_open");
            levelComplete = true;
        }
    }

    void Level::RefreshColliders() {
        auto scene = objects.Colliders(4); // Room for the optional world boundaries.
        const auto w = definition.world;
        const auto add = [&](const char *id, Rectangle bounds, CollisionType type) {
            scene.push_back({id, bounds, bounds, type});
        };
        if (definition.sideBoundaries) {
            add("boundary-left", {w.x - 100, w.y - 100, 100, w.height + 1000}, CollisionType::Solid);
            add("boundary-right", {w.x + w.width, w.y - 100, 100, w.height + 1000}, CollisionType::Solid);
        }
        if (definition.ceilingBoundary) add("boundary-top", {w.x, w.y - 100, w.width, 100}, CollisionType::Solid);
        if (definition.bottomKillZone) add("world-fall", {w.x - 100, w.y + w.height + 100, w.width + 200, 1000}, CollisionType::Hazard);
        collisions.SetColliders(std::move(scene));
    }

    void Level::PublishObjectCompletions() {
        for (const auto &object : objects.Objects()) {
            if (object->TakeActionCompleted()) NotifyObject(*object, objectEvents::actionCompleted);
        }
    }

    bool Level::CheckHazardsAndTriggers() {
        PublishObjectCompletions();
        const auto contactEvents = collisions.TrackContacts("player", player.LastCollision().contacts);
        for (const auto &event : contactEvents) {
            const auto &contact = event.contact;
            const bool entered = event.phase == ContactPhase::Enter;
            events.Notify({entered ? objectEvents::contactEntered : objectEvents::contactExited,
                ObjectNotificationId(contact.objectId), DialogueRevealMethod::None, contact.objectId});
            auto *object = objects.Get(contact.objectId);
            if (!entered) {
                if (object && object->IsActive()) object->ClearTrigger();
                continue;
            }
            if (object && !object->IsActive()) continue;
            if (contact.type == CollisionType::Trigger && object) {
                object->OnTrigger();
                NotifyObject(*object, objectEvents::triggerEntered);
                OnTrigger(*object);
            }
            if (contact.type == CollisionType::Hazard && (!invincible || IsVoidDeath(contact.objectId))) {
                player.RecordDamageSource(contact.objectId);
                events.Notify({objectEvents::hazardHit, ObjectNotificationId(contact.objectId),
                               DialogueRevealMethod::None, contact.objectId});
                if (object) object->OnTrigger();
                if (!object || object->Lethal()) player.Kill();
                else player.TakeDamage(object->Damage());
                if (!player.IsDead()) RequestSound(playerSounds::hurt);
                lastHealth = player.GetHealth();
                if (player.IsDead()) {
                    BeginDeath(object ? object->Velocity() : Vector2{});
                    scriptPlayerFrom = player.Bounds();
                    trackingPlayerSounds = false;
                    return true;
                }
            }
        }
        if (player.LastCollision().crushed && !invincible) {
            const auto &contacts = player.LastCollision().contacts;
            player.RecordDamageSource(contacts.empty() ? "crush" : contacts.front().objectId);
            player.Kill();
            BeginDeath();
            scriptPlayerFrom = player.Bounds();
            trackingPlayerSounds = false;
            return true;
        }
        return false;
    }

    void Level::Die(std::string source, Vector2 impulse) {
        if (IsDying() || (invincible && !IsVoidDeath(source))) return;
        player.RecordDamageSource(std::move(source));
        player.Kill();
        BeginDeath(impulse);
    }

    void Level::BeginDeath(Vector2 impulse) {
        if (IsDying()) return;
        ++deathCount;
        auto *attacker = objects.Get(player.LastDamageSource());
        const bool anvil = player.LastDamageSource().find("anvil") != std::string::npos ||
            (attacker && attacker->AssetId() == "anvil");
        const auto kind = anvil || player.LastCollision().crushed ? DeathKind::Crush
            : DeathEffect::FromSource(player.LastDamageSource());
        // One death cue per death, regardless of which collision/script caused it.
        if (anvil) RequestSound("death_anvil");
        else if (player.LastDamageSource().starts_with("star-")) RequestSound("death_star");
        else switch (DeathEffect::FromSource(player.LastDamageSource())) {
            case DeathKind::Vanish: RequestSound("death_entity_jumpscare"); break;
            case DeathKind::Trip: RequestSound("death_trip"); break;
            case DeathKind::Fire: RequestSound("death_fire"); break;
            case DeathKind::Electric: RequestSound("death_electric", 0, 0.15f, 1.5f); break;
            default: RequestSound(playerSounds::death); break;
        }
        float dropDistance = 0;
        crushingObject.clear();
        crushingAnvil = false;
        deathPosition = player.Position();
        if (kind == DeathKind::Crush && (anvil || !player.Grounded()) && attacker &&
            (attacker->Falls() || attacker->Velocity().y > 0)) {
            Rectangle ground = player.Bounds();
            Vector2 downward{0, std::max(1600.0f, attacker->Velocity().y)};
            const auto scene = collisions.Slice(1, 1);
            const auto result = scene.Move(ground, downward, (definition.world.height + 2000) / downward.y);
            if (result.grounded) {
                dropDistance = std::max(0.0f, ground.y - player.Bounds().y);
                crushingObject = attacker->Id();
                crushingAnvil = anvil;
                crushingObjectPosition = attacker->Position();
                impulse.y = std::max(1600.0f, attacker->Velocity().y);
            }
        }
        if (kind == DeathKind::Impact) {
            if (impulse.x == 0) impulse.x = player.Velocity().x < 0 ? -260.0f : 260.0f;
            impulse.y = -360.0f;
        } else if (impulse.x == 0) {
            impulse.x = player.Velocity().x < 0 || playerFacing == Facing::Left ? -1.0f : 1.0f;
        }
        deathEffect.Start(player.VisualStandingBounds(), kind, impulse, dropDistance);
        if (crushingAnvil && !deathEffect.Slamming()) {
            const auto body = player.Bounds();
            attacker->SetPosition({attacker->Position().x, body.y + body.height - attacker->Size().y});
            attacker->OnBlocked({.grounded = true});
        }
        levelComplete = false;
        jumpParticles.Clear();
        lastHealth = player.GetHealth();
        OnPlayerDeath();
    }

    void Level::SubmitSprites(RenderQueue &queue, const Resources &resources) const {
        // Objects draw through the AssetManager: a Game Data row, or
        // the platform placeholder while the art is not in the sheet.
        // Collision bounds are independent of whichever is drawn.
        const Color accent = definition.accent;
        objects.SubmitSprites(queue, resources.Assets(),
                              [&resources, accent](Rectangle bounds, bool) {
                                  art::Platform(resources, bounds, accent);
                              });
    }

    bool Level::StaminaDeath() const {
        // The red stamina zone also slows movement before full exhaustion.
        return player.LastDamageSource() != "punishment-anvil" &&
            (player.Exhausted() || player.StaminaPercent() < staminaDeathThreshold);
    }

    void Level::SayStaminaDeathDialogue() {
        // Death animations last only two seconds; don't truncate the punchline.
        Say({.text = RandomStaminaDeathDialogue(), .speedMultiplier = 0}, DialoguePolicy::Interrupt);
    }

    bool Level::ApplyDialogueSpeed() {
        dialogue.writer.SetSpeed(preferredTextSpeed * currentCue.speedMultiplier);
        const bool instant = preferredTextSpeed == 0 || currentCue.speedMultiplier == 0;
        if (instant) dialogueDelay = 0;
        return instant;
    }

    bool Level::CanSay() const {
        return currentCue.id == 0 || (speakerFadeRemaining == 0 && !requestedThisFrame && revealCompleted && dialogue.writer.HoldComplete()
            && (!dialogue.writer.FadesOut() || dialogue.writer.Opacity() == 0));
    }

    bool Level::DialoguePanelVisible() const {
        if (speakerFadeRemaining > 0) return outgoingDialogue.writer.Opacity() > 0;
        return !currentCue.text.empty() && dialogue.writer.Opacity() > 0;
    }

    DialogueMessageId Level::Say(DialogueCue cue, DialoguePolicy policy) {
        if (policy == DialoguePolicy::WhenAvailable && !CanSay()) return 0;
        if (speakerFadeRemaining == 0 && currentCue.id != 0 && !currentCue.text.empty()
            && currentCue.speaker != cue.speaker && dialogue.writer.Opacity() > 0) {
            outgoingDialogue = dialogue;
            outgoingCue = currentCue;
            speakerFadeRemaining = speakerFadeSeconds;
        }
        cue.id = currentCue.id + 1;
        currentCue = std::move(cue);
        requestedThisFrame = true;
        currentCue.speedMultiplier = std::isfinite(currentCue.speedMultiplier) ? std::clamp(currentCue.speedMultiplier, 0.0f, 10.0f) : 1.0f;
        currentCue.startDelay = std::isfinite(currentCue.startDelay) ? std::max(0.0f, currentCue.startDelay) : 0.0f;
        currentCue.fontSize = std::isfinite(currentCue.fontSize) ? std::clamp(currentCue.fontSize, 12.0f, 48.0f) : 24.0f;
        dialogueDelay = currentCue.startDelay;
        dialogueBlipCooldown = 0;
        const bool instant = ApplyDialogueSpeed();
        dialogue.writer.Replace(currentCue.text);
        dialogue.writer.SetEffects(currentCue.effects);
        if (speakerFadeRemaining > 0) dialogue.writer.BeginFadeIn();
        revealStarted = false;
        revealCompleted = false;
        PublishDialogueMilestones(instant ? DialogueRevealMethod::Instant : DialogueRevealMethod::Natural);
        return currentCue.id;
    }

    void Level::PublishDialogueMilestones(DialogueRevealMethod method) {
        if (currentCue.id == 0 || speakerFadeRemaining > 0 || dialogueDelay > 0 || revealCompleted) return;
        // Each Say emits milestones once per message ID.
        if (!revealStarted) {
            events.Notify({dialogueEvents::revealStarted, currentCue.id});
            revealStarted = true;
        }
        if (dialogue.writer.IsComplete()) {
            events.Notify({dialogueEvents::revealCompleted, currentCue.id, method});
            revealCompleted = true;
        }
    }

    void Level::RequestSound(std::string soundId, float fadeInSeconds, float fadeOutSeconds, float maxSeconds) {
        if (!soundId.empty()) soundRequests.push_back({std::move(soundId), fadeInSeconds, fadeOutSeconds, maxSeconds});
    }

    std::vector<SoundRequest> Level::TakeSoundRequests() {
        std::vector<SoundRequest> requests;
        requests.swap(soundRequests);
        return requests;
    }

    bool Level::SetStandIn(const std::string &id, std::function<void(Rectangle bounds)> draw) {
        auto *object = objects.Get(id);
        if (!object) return false;
        object->SetStandIn(std::move(draw));
        return true;
    }

    bool Level::PlaceObject(const std::string &id, Rectangle bounds) {
        auto *object = objects.Get(id);
        if (!object) return false;
        object->SetPosition({bounds.x, bounds.y});
        return true;
    }

    std::string Level::MusicTrack() const {
        return "level_" + std::to_string(static_cast<int>(definition.id)) + "_theme";
    }

    void Level::UpdatePlayerSounds(float dt) {
        if (const auto jump = player.TakeJump(); jump && !player.IsDead())
            RequestSound(*jump == JumpKind::Super ? playerSounds::superJump : playerSounds::jump);
        const bool grounded = player.Grounded();
        const int health = player.GetHealth();
        const Vector2 position = player.Position();
        const Vector2 velocity = player.Velocity();
        const float speed = std::max(std::abs(velocity.x), std::abs(velocity.y));
        // Moved farther than its speed allows (plus room for collision push-outs): the player
        // was put somewhere by a respawn or a script (checkpoints, Level 1's slide). That is
        // not a jump or a landing, so this frame only records the new state.
        const float reach = std::max(speed, lastPlayerSpeed) * dt + 24.0f;
        const bool teleported = std::abs(position.x - lastPlayerPosition.x) > reach
                                || std::abs(position.y - lastPlayerPosition.y) > reach;
        if (trackingPlayerSounds && !teleported) {
            if (!wasGrounded && grounded) RequestSound(playerSounds::land);
            if (health < lastHealth && !player.IsDead()) RequestSound(playerSounds::hurt);
        }
        const float distance = std::abs(position.x - lastPlayerPosition.x);
        const bool walking = trackingPlayerSounds && !teleported && !player.IsDead() && SimulatePlayer() &&
            grounded && player.State() == PlayerState::Walking && distance > 0.001f;
        if (walking) {
            // One step on starting to walk, then every 1.2 body widths. Slower crouching
            // naturally spaces steps out without repeating the sound each frame.
            const float stride = player.Bounds().width * 1.2f;
            footstepDistance += distance;
            if (!wasWalkingForSound || footstepDistance >= stride) {
                RequestSound(playerSounds::footstep);
                footstepDistance = 0;
            }
        } else footstepDistance = 0;
        wasWalkingForSound = walking;
        trackingPlayerSounds = true;
        wasGrounded = grounded;
        lastHealth = health;
        lastPlayerPosition = position;
        lastPlayerSpeed = speed;
    }

    float Level::WalkToward(float x) const {
        return std::clamp((x - player.Position().x) / 45.0f - player.Velocity().x / 350.0f, -1.0f, 1.0f);
    }

    bool Level::AtWalkMark(float x) const {
        return player.Grounded() && std::abs(x - player.Position().x) <= 2.0f && std::abs(player.Velocity().x) <= 12.0f;
    }

    void Level::UpdatePlayerAnimation(float dt, const InputFrame &input) {
        const auto velocity = player.Velocity();
        const float direction = input.face != 0 ? input.face : input.move;
        if (direction < 0) playerFacing = Facing::Left;
        else if (direction > 0) playerFacing = Facing::Right;
        if (player.Climbing()) playerAnimator.SetState("climb");
        else if (player.Crouching()) playerAnimator.SetState(velocity.x != 0 ? "crouch_walk" : "crouch");
        else if (!player.Grounded()) playerAnimator.SetState(velocity.y < 0 ? "jump" : "fall");
        else playerAnimator.SetState(velocity.x != 0 ? "walk" : "idle");
        playerAnimator.Update(dt);
    }

    void Level::SubmitPlayer(RenderQueue &queue, const Resources &resources) const {
        const auto &assets = resources.Assets();
        const auto &state = playerAnimator.State();
        // Missing states fall back so a half-finished set of animations still shows something.
        const AnimationData *animation = assets.Find(playerAssetId, state);
        if (!animation && state == "crouch_walk") animation = assets.Find(playerAssetId, "crouch");
        const bool hasCrouchAnimation = player.Crouching() && animation;
        if (!animation && state == "fall") animation = assets.Find(playerAssetId, "jump");
        if (!animation && state == "climb") animation = assets.Find(playerAssetId, "jump");
        if (!animation) animation = assets.Find(playerAssetId, "idle");
        if (!animation) animation = assets.Find(playerAssetId, "");
        const Rectangle body = player.VisualBounds();
        if (player.Crouching() && !hasCrouchAnimation) {
            const Vector2 feet = SnapToPixels({body.x + body.width / 2, body.y + body.height});
            const Rectangle standing = player.VisualStandingBounds();
            const float heightScale = body.height / standing.height;
            // Until crouch art is supplied, compress standing art to match the hitbox.
            queue.Submit(animation ? animation->layer : Layer::Middle,
                         [this, &resources, &assets, animation, standing, feet, heightScale] {
                rlPushMatrix();
                rlTranslatef(feet.x, feet.y, 0.0f);
                rlScalef(1.0f, heightScale, 1.0f);
                rlTranslatef(-feet.x, -feet.y, 0.0f);
                if (animation) {
                    assets.Draw(*animation, playerAnimator.Frame(*animation), feet, playerFacing,
                                [&resources](Rectangle b, bool) { art::Student(resources, b); }, definition.playerSpriteScale);
                } else {
                    art::Student(resources, standing);
                }
                rlPopMatrix();
            });
            return;
        }
        if (!animation) {
            // No Game Data rows for the player yet: keep the original drawing at the collision size.
            queue.Submit(Layer::Middle, [&resources, body] { art::Student(resources, body); });
            return;
        }
        const Vector2 feet = SnapToPixels({body.x + body.width / 2, body.y + body.height});
        queue.Submit(animation->layer, [this, &assets, &resources, animation, feet] {
            assets.Draw(*animation, playerAnimator.Frame(*animation), feet, playerFacing,
                        [&resources](Rectangle bounds, bool) { art::Student(resources, bounds); }, definition.playerSpriteScale);
        });
    }

    Vector2 Level::SnapToPixels(Vector2 point) const {
        return SnapToScreenPixels(point, rlGetMatrixModelview());
    }

    Vector2 Level::CameraFocus() const {
        const auto body = player.VisualStandingBounds();
        return {body.x + body.width / 2, body.y + body.height / 2 - cameraLookAheadY / camera.zoom};
    }

    void Level::UpdateCamera() {
        const auto focus = CameraFocus();
        const auto world = CameraRegion();
        auto follow = [](float target, float start, float length, float halfView) {
            if (length <= halfView * 2) return start + length / 2;
            return std::clamp(target, start + halfView, start + length - halfView);
        };
        // Keep the follow target continuous; sprite drawing aligns to the final
        // framebuffer instead of rounding the camera and player independently.
        camera.target = {
            follow(focus.x, world.x, world.width, worldViewport.width / (2 * camera.zoom)),
            follow(focus.y, world.y, world.height, worldViewport.height / (2 * camera.zoom))
        };
    }

    void Level::DrawScene(const Resources &resources, const GameConfig &config) const {
        resources.BeginClip(worldViewport);
        DrawRectangleRec(worldViewport, Color{36, 44, 60, 255});
        {
            const ScopedModelview world(CameraModelview(camera, rlGetMatrixModelview()));
            auto &queue = renderQueue;
            queue.Submit(Layer::Background, [&] {
                art::LevelBackdrop(resources, definition.backdrop, definition.world, definition.accent);
            });
            queue.Submit(Layer::Middle, [&] {
                DrawWorld(resources);
            });
            SubmitSprites(queue, resources);
            queue.Submit(Layer::Middle, [&] {
                DrawWorldFront(resources);
            });
            jumpParticles.SubmitSprites(queue, camera.zoom);
            queue.Submit(Layer::Middle, [this] { debris.Draw(); });
            if (IsDying())
                queue.Submit(Layer::Middle, [&] { deathEffect.Draw(resources, playerAnimator, playerFacing, definition.playerSpriteScale); });
            else if (ShowPlayer()) SubmitPlayer(queue, resources);
            queue.Flush();
            DrawWorldOverlay(resources);
        } // Restore the native viewport before ending world clipping.
        if (config.DebugEnabled(DebugOption::Hitboxes)) {
            collisions.DrawDebug(resources, camera, worldViewport);
            scriptCollisions.DrawDebug(resources, camera, worldViewport);
        }
        EndScissorMode();
    }

    void Level::DrawStudentCard(const Resources &resources, const GameConfig &config) const {
        DrawPlayerCard(resources, player, config, RecoveringStamina(),
                       HasInfiniteLives(config, static_cast<int>(definition.id)));
    }

    void Level::DrawUi(const Resources &resources, const GameConfig &config) const {
        DrawRectangleRec({0, worldViewport.height, canvasWidth, canvasHeight - worldViewport.height}, theme::background);
        DrawStudentCard(resources, config);
        DrawHud(resources);
        if (speakerFadeRemaining > 0)
            outgoingDialogue.Draw(resources, dialogueBounds, outgoingCue.speaker.c_str(), outgoingCue.fontSize,
                                  speakerFadeRemaining / speakerFadeSeconds);
        else if (!currentCue.text.empty())
            dialogue.Draw(resources, dialogueBounds, currentCue.speaker.c_str(), currentCue.fontSize);
        DrawOverlay(resources);
    }

}
