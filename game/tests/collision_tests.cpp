#include "test_support.h"
#include "engine/collision/collision_system.h"
#include "objects/moving_object.h"

#include <algorithm>
#include <iostream>

namespace rage {
namespace {
using test::Check;
using test::Near;
Collider Box(const char *id, Rectangle bounds, CollisionType type = CollisionType::Solid) {
    return {id, bounds, bounds, type};
}
bool Has(const CollisionResult &result, const char *id) {
    return std::ranges::any_of(result.contacts, [&](const auto &c) { return c.objectId == id; });
}

void TestDebugObstacles() {
    const Rectangle bounds{10, 20, 30, 40};
    for (auto type : {CollisionType::Solid, CollisionType::OneWay, CollisionType::Hazard}) {
        Check(Box("obstacle", bounds, type).IsDebugObstacle(), "Physical obstacle omitted from debug overlay");
    }
    Check(!Box("art", bounds, CollisionType::None).IsDebugObstacle(), "Decorative object shown in debug overlay");
    auto bird = Box("bird", bounds, CollisionType::Trigger);
    Check(!bird.IsDebugObstacle(), "Ordinary trigger shown in obstacle overlay");
    bird.obstacleSensor = true;
    Check(bird.IsDebugObstacle(), "Non-blocking bird obstacle omitted from overlay");
    bird.type = CollisionType::None;
    Check(!bird.IsDebugObstacle(), "Disabled obstacle sensor shown in debug overlay");
    Check(!Box("empty", {10, 20, 0, 40}).IsDebugObstacle(), "Empty collider shown in debug overlay");
}

void TestSweeps() {
    CollisionSystem system;
    system.SetColliders({Box("floor", {-100, 100, 300, 1}), Box("ceiling", {-100, -1, 300, 1}),
                         Box("left", {-1, 0, 1, 100}), Box("right", {100, 0, 1, 100})});
    for (auto velocity : {Vector2{20000, 0}, Vector2{-20000, 0}, Vector2{0, 20000}, Vector2{0, -20000}}) {
        Rectangle body{40, 40, 10, 10};
        const auto result = system.Move(body, velocity, 0.1f);
        Check(body.x >= 0 && body.x <= 90 && body.y >= 0 && body.y <= 90, "High speed tunneled through a thin surface");
        Check(velocity.x == 0 && velocity.y == 0 && !result.contacts.empty(), "Impact did not stop velocity or identify the obstacle");
    }
    Rectangle embedded{97, 40, 10, 10};
    Vector2 still{};
    system.Move(embedded, still, 0);
    Check(!CollisionSystem::Overlaps(embedded, {100, 0, 1, 100}), "Stationary overlap was not resolved");

    system.SetColliders({Box("cloud", {0, 50, 100, 1}, CollisionType::OneWay)});
    Rectangle body{20, 60, 10, 10};
    Vector2 velocity{0, -1000};
    system.Move(body, velocity, 0.1f);
    Check(body.y < 0 && velocity.y == -1000, "One-way platform blocked an upward crossing");
    velocity = {0, 1000};
    Check(system.Move(body, velocity, 0.1f).grounded && Near(body.y, 40), "One-way platform missed a fast landing");
}

void TestMovingSolids() {
    for (const Vector2 travel : {Vector2{30, 0}, Vector2{0, 30}, Vector2{0, -30}}) {
        CollisionSystem system;
        system.SetColliders({{"lift", {travel.x, 100 + travel.y, 100, 10}, {0, 100, 100, 10}}});
        Rectangle body{20, 90, 10, 10};
        Vector2 velocity{0, 10};
        const auto result = system.Move(body, velocity, 0.1f);
        Check(result.grounded && Near(body.x, 20 + travel.x) && Near(body.y, 90 + travel.y), "Moving platform did not carry its rider");
        body = {20, 90, 10, 10}; velocity = {0, -500};
        system.Move(body, velocity, 0.1f);
        Check(Near(body.x, 20) && body.y < 90, "Jumping actor remained attached to platform");
    }
    CollisionSystem system;
    system.SetColliders({{"pusher", {200, 0, 10, 100}, {0, 0, 10, 100}}});
    Rectangle body{50, 20, 10, 10}; Vector2 velocity{};
    const auto push = system.Move(body, velocity, 0.1f);
    Check(Near(body.x, 210) && Has(push, "pusher"), "Fast moving obstacle passed through a stationary actor");
    system.SetColliders({{"pusher", {60, 0, 20, 100}, {0, 0, 20, 100}}, Box("wall", {70, 0, 20, 100})});
    body = {50, 20, 10, 10}; velocity = {};
    Check(system.Move(body, velocity, 0.1f).crushed, "Impossible moving-solid squeeze was not reported");

    ObjectManager objects;
    objects.Create({.id = "floor", .position = {-100, 100}, .size = {300, 10}});
    auto *fall = objects.Create({.id = "falling", .type = ObjectType::Moving, .position = {0, 0}, .size = {10, 10},
        .velocity = {0, 2000}, .range = {0, 500}, .falls = true, .collideWithEnvironment = true});
    objects.StartFall("falling");
    objects.UpdateAll(0.1f);
    Check(Near(fall->Position().y, 90) && dynamic_cast<FallingObject *>(fall)->HasLanded(), "Falling solid ignored environment geometry");
    Check(fall->TakeActionCompleted() && !fall->TakeActionCompleted(), "Environment landing repeated its completion event");

    GameConfig config;
    system.SetColliders({{"lift", {30, 100, 100, 10}, {0, 100, 100, 10}}});
    Player rider;
    rider.Reset({20, 56}, config);
    rider.Update(0.1f, {}, config, system);
    Check(Near(rider.Position().x, 50) && rider.Grounded(), "Player substeps applied a platform's frame motion more than once");

    GameObjectDefinition path{.id = "ping-pong", .type = ObjectType::Moving, .position = {0, 0},
        .size = {10, 10}, .velocity = {100, 0}, .range = {25, 0}};
    MovingObject whole(path), partitioned(path);
    whole.Update(0.7f);
    for (int i = 0; i < 7; ++i) partitioned.Update(0.1f);
    Check(Near(whole.Position().x, partitioned.Position().x) && whole.Velocity().x == partitioned.Velocity().x,
          "Moving path lost travel time at reversals");
}

void TestPolygonSensors() {
    Collider car = Box("car", {0, 0, 120, 52}, CollisionType::Hazard);
    car.sensorShape = SensorShape{.vertices = {{50, 6}, {76, 6}, {112, 46}, {4, 46}}};
    const auto touches = [&](Rectangle from, Rectangle to) {
        return CollisionSystem::TouchesDuringMove(from, to, car);
    };
    Check(!touches({4, 0, 30, 16}, {4, 0, 30, 16}), "Transparent front roof corner killed the player");
    Check(!touches({98, 0, 20, 16}, {98, 0, 20, 16}), "Transparent rear roof corner killed the player");
    Check(!touches({15, 34, 1, 1}, {15, 34, 1, 1}) &&
          !touches({104, 28, 4, 4}, {104, 28, 4, 4}), "Old trapezoid fixture already covers the added shoulders");
    car.sensorShape->vertices = {{50, 6}, {78, 6}, {110, 26}, {112, 46}, {4, 46}, {14, 34}};
    Check(!touches({4, 0, 30, 16}, {4, 0, 30, 16}) &&
          !touches({98, 0, 20, 16}, {98, 0, 20, 16}), "Tighter polygon brought back transparent roof corner hits");
    Check(touches({15, 34, 1, 1}, {15, 34, 1, 1}), "Tighter polygon still misses the front shoulder");
    Check(touches({104, 28, 4, 4}, {104, 28, 4, 4}), "Tighter polygon still misses the rear shoulder");
    Check(touches({55, 0, 10, 16}, {55, 0, 10, 16}), "Solid car roof did not collide");
    Check(touches({10, 38, 10, 8}, {10, 38, 10, 8}), "Solid lower car body did not collide");
    Check(!touches({-100, -10, 10, 10}, {200, -10, 10, 10}), "Swept jump above the roof hit transparent pixels");
    Check(touches({-100, 20, 10, 10}, {200, 20, 10, 10}), "Fast player tunneled through a sloped car side");
    Check(touches({10, 0, 10, 10}, {10, 50, 10, 10}), "Descending player tunneled through a sloped car side");
    car.previous.x = -200; car.bounds.x = 200;
    Check(touches({0, 20, 10, 10}, {0, 20, 10, 10}), "Fast car tunneled through a stationary player");
    CollisionSystem system;
    system.SetColliders({car});
    Rectangle body{0, 20, 10, 10}; Vector2 velocity{};
    Check(Has(system.Move(body, velocity, 0.1f), "car"), "Shared movement ignored a polygon sensor");
    car.previous.x = car.bounds.x = 0;
    car.sensorShape->clipX = Vector2{60, 100};
    Check(!touches({10, 35, 10, 10}, {10, 35, 10, 10}), "Hidden tunnel portion of car collided");
    Check(touches({65, 20, 10, 10}, {65, 20, 10, 10}), "Visible portion of clipped car did not collide");
    Check(touches({-100, 35, 10, 10}, {200, 35, 10, 10}), "Fast crossing missed the visible car between portals");
    car.previous.x = car.bounds.x = -100;
    Check(!touches({0, 35, 80, 10}, {0, 35, 80, 10}), "Body spanning the tunnel portal hit a fully hidden car");
}

void TestSensors() {
    CollisionSystem system;
    system.SetColliders({Box("trigger", {30, 0, 1, 100}, CollisionType::Trigger),
        Box("hazard", {60, 0, 1, 100}, CollisionType::Hazard), Box("decor", {10, 0, 1, 100}, CollisionType::None)});
    Rectangle body{0, 10, 10, 10}; Vector2 velocity{1000, 0};
    auto result = system.Move(body, velocity, 0.1f);
    Check(Near(body.x, 100) && Has(result, "trigger") && Has(result, "hazard") && !Has(result, "decor"), "Swept sensors blocked movement or missed a crossing");
    Check(system.TrackContacts("actor", result.contacts).size() == 2, "Sensor entry was not reported");
    Check(system.TrackContacts("actor", result.contacts).empty(), "Continuous contact emitted duplicate entry events");
    const auto exits = system.TrackContacts("actor", {});
    Check(exits.size() == 2 && exits[0].phase == ContactPhase::Exit, "Sensor exit was not reported");
    Check(system.TrackContacts("actor", result.contacts).size() == 2, "Sensor did not rearm after exit");

    auto filtered = Box("filtered", {20, 0, 10, 100}); filtered.filter.mask = collisionLayers::environment;
    system.SetColliders({filtered}); body = {0, 10, 10, 10}; velocity = {1000, 0};
    Check(system.Move(body, velocity, 0.1f).contacts.empty() && Near(body.x, 100), "Collision masks were ignored");
    system.SetColliders({Box("wall", {20, 0, 10, 100}), Box("behind-wall", {40, 0, 10, 100}, CollisionType::Hazard)});
    body = {0, 10, 10, 10}; velocity = {1000, 0};
    Check(!Has(system.Move(body, velocity, 0.1f), "behind-wall"), "Sensor detected an unreachable position beyond a solid");
    system.SetColliders({{"fast-hazard", {100, 0, 1, 100}, {0, 0, 1, 100}, CollisionType::Hazard}});
    body = {50, 10, 10, 10}; velocity = {};
    Check(Has(system.Move(body, velocity, 0.1f), "fast-hazard") && Near(body.x, 50),
          "Moving hazard crossed a stationary player undetected");
}

class CollisionLevel : public Level {
public:
    using Level::Level;
    using Level::MutablePlayer;
    using Level::Events;
};

class ScriptCollisionLevel : public CollisionLevel {
public:
    using CollisionLevel::CollisionLevel;
    Rectangle shape{100, 0, 100, 20};
    bool enabled = false;
    bool entered = false;
private:
    void OnUpdate(float, const InputFrame &) override {
        entered = ScriptContact("script-hazard", shape, CollisionType::Hazard, enabled);
    }
};

void TestIntegration() {
    GameConfig config;
    auto definition = Level0Definition();
    definition.world = {-1000, 0, 4100, 1250};
    definition.spawn = {100, 606};
    definition.objects = {{.id = "damage", .collision = CollisionType::Hazard, .position = {100, 590},
                           .size = {100, 100}, .damage = 0, .lethal = false},
                          {.id = "floor", .position = {0, 650}, .size = {1500, 20}}};
    CollisionLevel level(definition);
    int hits = 0;
    level.Events().RegisterEvent({.id = "hit", .execute = [&] { ++hits; },
        .matchesNotification = [](const auto &e) { return e.topic == objectEvents::hazardHit && e.objectId == "damage"; }, .repeatable = true});
    level.Reset(config);
    for (int i = 0; i < 60; ++i) level.Update(1.0f / 60, {}, config);
    Check(!level.GetPlayer().IsDead() && hits == 1 && level.GetPlayer().LastDamageSource() == "damage", "Hazard damaged every frame or lost its source ID");
    level.MutablePlayer().Reset({300, 606}); level.Update(0.02f, {}, config);
    level.MutablePlayer().Reset({100, 606}); level.Update(0.02f, {}, config);
    Check(hits == 2, "Hazard did not rearm after leaving");
    level.Objects().Create({.id = "once", .collision = CollisionType::Trigger,
        .position = {100, 590}, .size = {100, 100}, .triggerOnce = true});
    level.Update(0.02f, {}, config);
    level.Update(0.02f, {}, config);
    Check(level.Objects().IsTriggered("once") && !level.Objects().IsActive("once"),
          "Exiting an inactive one-shot trigger cleared its completion state");
    // Any positive damage kills, even on a non-lethal sensor.
    Player damaged;
    damaged.Reset({100, 606}, config);
    damaged.TakeDamage(1);
    Check(damaged.IsDead(), "Positive damage did not kill the one-hit player");
    definition.objects.clear();
    CollisionLevel falling(definition); falling.Reset(config);
    for (int i = 0; i < 120 && falling.GetPlayer().LastDamageSource().empty(); ++i) falling.Update(1.0f / 60, {}, config);
    Check(falling.GetPlayer().LastDamageSource() == "world-fall", "Bottom boundary clamped instead of triggering a kill zone");
    // Invincibility protects against ordinary hazards, not the world-bottom kill zone.
    for (const bool replayOverride : {false, true}) {
        GameConfig immune;
        immune.invincible = !replayOverride;
        immune.gameCompleted = replayOverride;
        if (replayOverride) immune.TogglePostgameDebug(DebugOption::Invincible);
        auto lethalDefinition = definition;
        lethalDefinition.objects = {{.id = "ordinary-hazard", .collision = CollisionType::Hazard,
            .position = {100, 590}, .size = {100, 100}, .lethal = true}};
        CollisionLevel immuneLevel(lethalDefinition);
        immuneLevel.Reset(immune);
        immuneLevel.Update(0, {}, immune);
        Check(!immuneLevel.IsDying() && !immuneLevel.GetPlayer().IsDead(),
              "Invincibility did not protect against an ordinary hazard");
        for (int i = 0; i < 120 && !immuneLevel.IsDying(); ++i)
            immuneLevel.Update(1.0f / 60, {}, immune);
        Check(immuneLevel.IsDying() && immuneLevel.GetPlayer().LastDamageSource() == "world-fall",
              "Invincibility blocked the world-bottom kill zone");
    }
    for (const int fps : {30, 60, 144, 240}) {
        auto groundedDefinition = definition;
        groundedDefinition.objects = {SolidPlatform("floor", {0, 650, 1500, 20})};
        CollisionLevel grounded(groundedDefinition);
        grounded.Reset(config);
        for (int i = 0; i < fps; ++i) grounded.Update(1.0f / fps, {}, config);
        Check(grounded.GetPlayer().Grounded(), "Level collision integration lost ground contact across frame rates");
    }
    Vector2 baseline{};
    for (const int fps : {15, 30, 60, 144, 240}) {
        auto movingDefinition = Level0Definition();
        movingDefinition.world = {-1000, 0, 4100, 1250};
        movingDefinition.spawn = {100, 606};
        movingDefinition.objects = {{.id = "lift", .type = ObjectType::Moving, .position = {50, 650},
                                     .size = {250, 10}, .velocity = {80, -20}, .range = {1000, 0}}};
        CollisionLevel moving(movingDefinition); moving.Reset(config);
        for (int i = 0; i < fps; ++i) moving.Update(1.0f / fps, {}, config);
        const auto position = moving.GetPlayer().Position();
        if (fps == 15) baseline = position;
        Check(Near(position.x, baseline.x, 0.1f) && Near(position.y, baseline.y, 0.1f) && moving.GetPlayer().Grounded(), "Moving platform depends on rendering frame rate");
    }
    config.collisionOffsetX = 7; config.collisionOffsetY = 9;
    Player player; player.Reset({10, 20}, config);
    Check(player.Bounds().x == 17 && player.Bounds().y == 29 && player.Position().x == 10
          && player.VisualBounds().x == 10 && player.VisualBounds().y == 20,
          "Player collision offset moved its sprite or object position");

    config.collisionOffsetX = 0; config.collisionOffsetY = 0;
    auto scriptDefinition = Level0Definition();
    scriptDefinition.world = {-1000, 0, 4100, 1250};
    scriptDefinition.spawn = {100, 606};
    ScriptCollisionLevel scripted(scriptDefinition); scripted.Reset(config);
    scripted.Update(0, {}, config);
    scripted.shape.y = 800; scripted.enabled = true;
    scripted.Update(0, {}, config);
    Check(!scripted.entered, "Activating a hazard swept through its old inactive position");
    scripted.shape.y = 590;
    scripted.Update(0, {}, config);
    Check(scripted.entered && scripted.GetPlayer().LastDamageSource() == "script-hazard",
          "Scripted hazard did not detect its active movement");
    scripted.Update(0, {}, config);
    Check(!scripted.entered, "Scripted hazard repeated an entry during continued contact");

    CollisionLevel instant(scriptDefinition); instant.Reset(config);
    instant.Objects().Create({.id = "instant", .collision = CollisionType::Trigger,
        .position = {100, 590}, .size = {100, 100}});
    instant.Update(0, {}, config);
    Check(instant.Objects().IsTriggered("instant"), "Zero-time update failed to query current contacts");
    instant.MutablePlayer().Reset({300, 606}); instant.Update(0, {}, config);
    Check(!instant.Objects().IsTriggered("instant"), "Zero-time update retained a stale trigger contact");
}

}
void TestCollisions() {
    TestDebugObstacles(); TestSweeps(); TestMovingSolids(); TestPolygonSensors(); TestSensors(); TestIntegration();
    std::cout << "PASS: swept AABBs, moving solids, sensors, filters, contact IDs, damage, kill zones and frame-rate independence\n";
}
}
