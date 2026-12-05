#include "levels/level.h"
#include "engine/graphics/layout.h"
#include "engine/graphics/placeholder_art.h"
#include "ui/text/text.h"
#include "ui/hud/gameplay_hud.h"
#include "ui/theme.h"
#include "rlgl.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace rage {
    Level::Level(const LevelDefinition &definition) : definition(definition) {
        camera.offset = {worldViewport.width / 2, worldViewport.y + worldViewport.height / 2};
        camera.zoom = 2.0f;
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
        cameraTuning = config.camera;
        preferredTextSpeed = config.charactersPerSecond;
        player.Reset(definition.spawn, config);
        Restart();
    }

    void Level::Restart() {
        events.Reset();
        player.RecordDamageSource({});
        player.Reset(definition.spawn);
        jumpParticles.Clear();
        deathEffect.Clear();
        debris.Clear();
        crushingObject.clear();
        respawnPoint = definition.spawn;
        levelComplete = false;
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
        playerFacing = Facing::Right;
        elapsedSeconds = 0;
        currentCue.id = 0;
        Say(definition.intro);
        OnReset();
        RefreshColliders();
        UpdateCamera(0, true);
    }

    void Level::Update(float dt, const InputFrame &input, const GameConfig &config) {
        if (input.resetPlayer) {
            Reset(config);
            return;
        }
        if (!std::isfinite(dt) || dt < 0) return;
        cameraTuning = config.camera;
        debris.Update(dt);
        elapsedSeconds += dt;
        requestedThisFrame = false;
        preferredTextSpeed = config.charactersPerSecond;
        const bool instant = ApplyDialogueSpeed();
        auto revealMethod = instant ? DialogueRevealMethod::Instant : DialogueRevealMethod::Natural;
        if (input.replayDialogue && currentCue.allowReplay) {
            dialogue.writer.Reset();
            dialogueDelay = instant ? 0 : currentCue.startDelay;
        }
        if (input.completeDialogue && currentCue.allowSkip) {
            if (!dialogue.writer.IsComplete()) revealMethod = DialogueRevealMethod::Enter;
            dialogue.writer.Complete();
            dialogueDelay = 0;
        }
        const float revealTime = std::max(0.0f, dt - dialogueDelay);
        dialogueDelay = std::max(0.0f, dialogueDelay - dt);
        dialogue.writer.Update(revealTime);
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
            if (!deathEffect.Slamming()) crushingObject.clear();
            OnDeathUpdate(dt);
            events.Update(true);
            if (deathEffect.Finished()) {
                deathEffect.Clear();
                crushingObject.clear();
                OnRespawn();
                collisions.Reset();
                scriptCollisions.Reset();
                scriptBounds.clear();
                previousScriptContacts.clear();
                trackingPlayerSounds = false;
                UpdateCamera(0, true);
            }
            return;
        }
        InputFrame playerInput = input;
        playerInput.climb = input.climb && CanClimb();
        // Objects and actors advance on the same clock, including long frames.
        scriptPlayerFrom = player.Bounds();
        float remaining = dt;
        do {
            const float step = std::min(remaining, 1.0f / 120.0f);
            objects.UpdateAll(step);
            RefreshColliders();
            // A zero-time contact query keeps scripted poses supported without advancing
            // movement or stamina. Objects and dialogue keep their normal clock.
            player.Update(SimulatePlayer() ? step : 0.0f, playerInput, config, collisions);
            if (CheckHazardsAndTriggers()) break;
            remaining -= step;
        } while (remaining > 0);
        jumpParticles.Update(dt);
        if (const auto feet = player.TakeCrouchJump()) jumpParticles.Emit(*feet);
        UpdatePlayerAnimation(dt);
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
        if (!IsDying()) UpdateCamera(dt);
    }

    bool Level::ScriptContact(const std::string &id, Rectangle bounds, CollisionType type, bool enabled, bool obstacleSensor) {
        if (IsDying()) return false;
        auto previous = bounds;
        if (const auto old = scriptBounds.find(id); old != scriptBounds.end() && old->second.type != CollisionType::None)
            previous = old->second.bounds;
        scriptShapes.push_back({.id = id, .bounds = bounds, .previous = previous,
                                .type = enabled ? type : CollisionType::None, .obstacleSensor = obstacleSensor});
        if (!enabled || !CollisionSystem::TouchesDuringMove(scriptPlayerFrom, player.Bounds(), previous, bounds)) return false;
        scriptContacts.push_back({id, type});
        const bool entered = std::ranges::none_of(previousScriptContacts, [&](const auto &c) { return c.objectId == id; });
        if (entered && type == CollisionType::Hazard) {
            player.RecordDamageSource(id);
            events.Notify({objectEvents::hazardHit, ObjectNotificationId(id), DialogueRevealMethod::None, id});
        }
        return entered;
    }

    bool Level::ActivateObject(const std::string &id) {
        if (!objects.Activate(id)) {
            return false;
        }
        if (const GameObject *object = objects.Get(id)) {
            NotifyObject(*object, objectEvents::activated);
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
            if (contact.type == CollisionType::Hazard) {
                player.RecordDamageSource(contact.objectId);
                events.Notify({objectEvents::hazardHit, ObjectNotificationId(contact.objectId),
                               DialogueRevealMethod::None, contact.objectId});
                if (object) object->OnTrigger();
                if (!object || object->Lethal()) player.Kill();
                else player.TakeDamage(object->Damage());
                RequestSound(player.IsDead() ? playerSounds::death : playerSounds::hurt);
                lastHealth = player.GetHealth();
                if (player.IsDead()) {
                    BeginDeath(object ? object->Velocity() : Vector2{});
                    scriptPlayerFrom = player.Bounds();
                    trackingPlayerSounds = false;
                    return true;
                }
            }
        }
        if (player.LastCollision().crushed) {
            const auto &contacts = player.LastCollision().contacts;
            player.RecordDamageSource(contacts.empty() ? "crush" : contacts.front().objectId);
            player.Kill();
            RequestSound(playerSounds::death);
            BeginDeath();
            scriptPlayerFrom = player.Bounds();
            trackingPlayerSounds = false;
            return true;
        }
        return false;
    }

    void Level::Die(std::string source, Vector2 impulse) {
        if (IsDying()) return;
        player.RecordDamageSource(std::move(source));
        player.Kill();
        RequestSound(playerSounds::death);
        BeginDeath(impulse);
    }

    void Level::BeginDeath(Vector2 impulse) {
        if (IsDying()) return;
        const auto kind = player.LastCollision().crushed ? DeathKind::Crush
            : DeathEffect::FromSource(player.LastDamageSource());
        float dropDistance = 0;
        crushingObject.clear();
        deathPosition = player.Position();
        const auto *attacker = objects.Get(player.LastDamageSource());
        if (kind == DeathKind::Crush && !player.Grounded() && attacker &&
            (attacker->Falls() || attacker->Velocity().y > 0)) {
            Rectangle ground = player.Bounds();
            Vector2 downward{0, std::max(1600.0f, attacker->Velocity().y)};
            const auto scene = collisions.Slice(1, 1);
            const auto result = scene.Move(ground, downward, (definition.world.height + 2000) / downward.y);
            if (result.grounded) {
                dropDistance = std::max(0.0f, ground.y - player.Bounds().y);
                crushingObject = attacker->Id();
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

    bool Level::ApplyDialogueSpeed() {
        dialogue.writer.SetSpeed(preferredTextSpeed * currentCue.speedMultiplier);
        const bool instant = preferredTextSpeed == 0 || currentCue.speedMultiplier == 0;
        if (instant) dialogueDelay = 0;
        return instant;
    }

    bool Level::CanSay() const {
        return currentCue.id == 0 || (!requestedThisFrame && revealCompleted && dialogue.writer.IsComplete()
            && (!dialogue.writer.FadesOut() || dialogue.writer.Opacity() == 0));
    }

    DialogueMessageId Level::Say(DialogueCue cue, DialoguePolicy policy) {
        if (policy == DialoguePolicy::WhenAvailable && !CanSay()) return 0;
        cue.id = currentCue.id + 1;
        currentCue = std::move(cue);
        requestedThisFrame = true;
        currentCue.speedMultiplier = std::isfinite(currentCue.speedMultiplier) ? std::clamp(currentCue.speedMultiplier, 0.0f, 10.0f) : 1.0f;
        currentCue.startDelay = std::isfinite(currentCue.startDelay) ? std::max(0.0f, currentCue.startDelay) : 0.0f;
        currentCue.fontSize = std::isfinite(currentCue.fontSize) ? std::clamp(currentCue.fontSize, 12.0f, 48.0f) : 24.0f;
        dialogueDelay = currentCue.startDelay;
        const bool instant = ApplyDialogueSpeed();
        dialogue.writer.SetEffects(currentCue.effects);
        dialogue.writer.Replace(currentCue.text);
        revealStarted = false;
        revealCompleted = false;
        PublishDialogueMilestones(instant ? DialogueRevealMethod::Instant : DialogueRevealMethod::Natural);
        return currentCue.id;
    }

    void Level::PublishDialogueMilestones(DialogueRevealMethod method) {
        if (currentCue.id == 0 || dialogueDelay > 0 || revealCompleted) return;
        // Replay resets presentation only. Each Say emits milestones once per message ID.
        if (!revealStarted) {
            events.Notify({dialogueEvents::revealStarted, currentCue.id});
            revealStarted = true;
        }
        if (dialogue.writer.IsComplete()) {
            events.Notify({dialogueEvents::revealCompleted, currentCue.id, method});
            revealCompleted = true;
        }
    }

    void Level::RequestSound(std::string soundId) {
        if (!soundId.empty()) soundRequests.push_back(std::move(soundId));
    }

    std::vector<std::string> Level::TakeSoundRequests() {
        std::vector<std::string> requests;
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
            // Leaving the ground while moving up is a jump; walking off a ledge is not.
            if (wasGrounded && !grounded && player.Velocity().y < 0) RequestSound(playerSounds::jump);
            else if (!wasGrounded && grounded) RequestSound(playerSounds::land);
            if (health < lastHealth) RequestSound(player.IsDead() ? playerSounds::death : playerSounds::hurt);
        }
        trackingPlayerSounds = true;
        wasGrounded = grounded;
        lastHealth = health;
        lastPlayerPosition = position;
        lastPlayerSpeed = speed;
    }

    void Level::UpdatePlayerAnimation(float dt) {
        const auto velocity = player.Velocity();
        if (velocity.x < 0) playerFacing = Facing::Left;
        else if (velocity.x > 0) playerFacing = Facing::Right;
        if (player.Crouching()) playerAnimator.SetState(velocity.x != 0 ? "crouch_walk" : "crouch");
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
                                [&resources](Rectangle b, bool) { art::Student(resources, b); });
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
        queue.Submit(assets, *animation, playerAnimator.Frame(*animation), feet, playerFacing,
                     [&resources](Rectangle bounds, bool) { art::Student(resources, bounds); });
    }

    Vector2 Level::SnapToPixels(Vector2 point) const {
        return {std::round(point.x * camera.zoom) / camera.zoom, std::round(point.y * camera.zoom) / camera.zoom};
    }

    Vector2 Level::CameraFocus() const {
        const auto body = player.VisualStandingBounds();
        return {body.x + body.width / 2, body.y + body.height / 2};
    }

    void Level::UpdateCamera(float dt, bool snap) {
        const auto focus = CameraFocus();
        const auto world = definition.world;
        const float viewWidth = worldViewport.width / camera.zoom;
        if (snap) {
            cameraLookCharge = 0;
            cameraLookAhead = 0;
        } else {
            const bool canMove = SimulatePlayer();
            // Charge from signed travel, including momentum, rather than facing/input.
            // Backtracking unwinds the meter; idle and pushing a wall add nothing.
            if (canMove && dt > 0)
                cameraLookCharge = std::clamp(cameraLookCharge + (player.Position().x - cameraPreviousPlayerX)
                    / std::max(1.0f, cameraTuning.lookAheadChargeDistance), -1.0f, 1.0f);
            const float desiredLead = canMove ? cameraLookCharge * viewWidth * cameraTuning.lookAheadMaxFraction : 0;
            const float blend = cameraTuning.lookAheadBlendRate <= 0 ? 1
                : 1 - std::exp(-cameraTuning.lookAheadBlendRate * dt);
            cameraLookAhead += (desiredLead - cameraLookAhead) * blend;
        }
        cameraPreviousPlayerX = player.Position().x;
        auto follow = [](float target, float start, float length, float halfView) {
            if (length <= halfView * 2) return start + length / 2;
            return std::clamp(target, start + halfView, start + length - halfView);
        };
        const Vector2 target{
            follow(focus.x + cameraLookAhead, world.x, world.width, viewWidth / 2),
            follow(focus.y + CameraVerticalOffset(), world.y, world.height, worldViewport.height / (2 * camera.zoom))
        };
        const bool superJump = player.LastJumpWasCrouched();
        if (snap) {
            cameraPosition = target;
            cameraVelocity = {};
            cameraVerticalCarry = 0;
        } else {
            // Exact critically damped spring for a fixed target over this frame.
            // Keep fractional position and velocity separate from pixel snapping.
            const auto advance = [&](float &position, float &velocity, float goal, float rate) {
                if (rate <= 0) {
                    position = goal;
                    velocity = 0;
                    return;
                }
                const float decay = std::exp(-rate * dt);
                const float distance = position - goal;
                const float momentum = velocity + rate * distance;
                position = goal + (distance + momentum * dt) * decay;
                velocity = (velocity - rate * momentum * dt) * decay;
            };
            // Direct regular tracking must not snap away the remaining super-jump
            // lag when another jump starts immediately after landing.
            if (cameraWasSuperJump && !superJump)
                cameraVerticalCarry = cameraPosition.y - cameraPreviousTargetY;
            if (superJump || cameraTuning.regularJumpFollowRate > 0) cameraVerticalCarry = 0;
            else cameraVerticalCarry *= std::exp(-std::max(1.0f, cameraTuning.superJumpFollowRate) * dt);
            advance(cameraPosition.x, cameraVelocity.x, target.x, cameraTuning.horizontalFollowRate);
            advance(cameraPosition.y, cameraVelocity.y, target.y + cameraVerticalCarry, superJump
                ? cameraTuning.superJumpFollowRate : cameraTuning.regularJumpFollowRate);
            const Vector2 bounded{
                follow(cameraPosition.x, world.x, world.width, viewWidth / 2),
                follow(cameraPosition.y, world.y, world.height, worldViewport.height / (2 * camera.zoom))
            };
            if (bounded.x != cameraPosition.x) cameraVelocity.x = 0;
            if (bounded.y != cameraPosition.y) cameraVelocity.y = 0;
            cameraPosition = bounded;
        }
        cameraWasSuperJump = superJump;
        cameraPreviousTargetY = target.y;
        camera.target = SnapToPixels(cameraPosition);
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
                queue.Submit(Layer::Middle, [&] { deathEffect.Draw(resources, playerAnimator, playerFacing); });
            else if (ShowPlayer()) SubmitPlayer(queue, resources);
            queue.Flush();
            if (config.showHitboxes) {
                collisions.DrawDebug(resources);
                scriptCollisions.DrawDebug(resources);
            }
        } // Restore the native viewport before ending world clipping.
        EndScissorMode();
    }

    void Level::DrawUi(const Resources &resources, const GameConfig &config) const {
        DrawRectangleRec({0, worldViewport.height, canvasWidth, canvasHeight - worldViewport.height}, theme::background);
        DrawPlayerCard(resources, player, config, RecoveringStamina());
        DrawHud(resources);
        if (!currentCue.text.empty())
            dialogue.Draw(resources, {40, 714, 1520, 162}, currentCue.speaker.c_str(), currentCue.fontSize,
                          currentCue.allowSkip, currentCue.allowReplay);
    }

}
