#include "engine/collision/collision_system.h"
#include "engine/resources/resources.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace rage {
    namespace {
        constexpr float epsilon = 0.001f;
        bool Matches(CollisionFilter a, CollisionFilter b) {
            return (a.mask & b.layer) != 0 && (b.mask & a.layer) != 0;
        }
        Rectangle At(const Collider &c, float t) {
            return {std::lerp(c.previous.x, c.bounds.x, t), std::lerp(c.previous.y, c.bounds.y, t),
                    c.bounds.width, c.bounds.height};
        }
        bool Top(Rectangle a, Rectangle b) {
            return a.x < b.x + b.width && a.x + a.width > b.x &&
                   std::abs(a.y + a.height - b.y) <= 0.01f;
        }
        struct Hit { float time = 2; Vector2 normal{}; };
        Hit Sweep(Rectangle a, Rectangle b, Vector2 delta) {
            float entry = -std::numeric_limits<float>::infinity();
            float leave = std::numeric_limits<float>::infinity();
            Vector2 normal{};
            for (int axis = 0; axis < 2; ++axis) {
                const float low = axis == 0 ? a.x : a.y;
                const float high = low + (axis == 0 ? a.width : a.height);
                const float otherLow = axis == 0 ? b.x : b.y;
                const float otherHigh = otherLow + (axis == 0 ? b.width : b.height);
                const float d = axis == 0 ? delta.x : delta.y;
                if (std::abs(d) < 1e-8f) {
                    if (high <= otherLow || low >= otherHigh) return {};
                    continue;
                }
                const float near = (d > 0 ? otherLow - high : otherHigh - low) / d;
                const float far = (d > 0 ? otherHigh - low : otherLow - high) / d;
                if (near > entry) {
                    entry = near;
                    normal = axis == 0 ? Vector2{d > 0 ? -1.0f : 1.0f, 0} : Vector2{0, d > 0 ? -1.0f : 1.0f};
                }
                leave = std::min(leave, far);
            }
            if (entry < -epsilon || entry > 1 || entry > leave || leave < 0) return {};
            return {std::max(0.0f, entry), normal};
        }
        void Add(CollisionResult &result, const Collider &c, Vector2 normal = {}) {
            if (std::ranges::none_of(result.contacts, [&](const auto &v) { return v.objectId == c.id; }))
                result.contacts.push_back({c.id, c.type, normal});
        }
        Rectangle Interpolate(Rectangle from, Rectangle to, float t) {
            return {std::lerp(from.x, to.x, t), std::lerp(from.y, to.y, t),
                    std::lerp(from.width, to.width, t), std::lerp(from.height, to.height, t)};
        }
        bool SweepSensor(Rectangle from, Rectangle to, const SensorShape &shape, Rectangle previous, Rectangle bounds) {
            float enter = 0, leave = 1;
            // Keep the time interval in which every separating axis overlaps.
            // Projecting both endpoints also handles a body changing stance.
            const auto overlap = [&](float startGap, float endGap) {
                if (startGap <= 0 && endGap <= 0) return false;
                if (startGap <= 0) enter = std::max(enter, startGap / (startGap - endGap));
                if (endGap <= 0) leave = std::min(leave, startGap / (startGap - endGap));
                return enter <= leave;
            };
            const auto axisOverlaps = [&](Vector2 axis) {
                if (axis.x == 0 && axis.y == 0) return true;
                float low = std::numeric_limits<float>::infinity(), high = -low;
                for (auto p : shape.vertices) {
                    const float projection = p.x * axis.x + p.y * axis.y;
                    low = std::min(low, projection); high = std::max(high, projection);
                }
                const auto projectBody = [&](Rectangle b) {
                    const float origin = b.x * axis.x + b.y * axis.y;
                    return Vector2{origin + std::min(0.0f, b.width * axis.x) + std::min(0.0f, b.height * axis.y),
                                   origin + std::max(0.0f, b.width * axis.x) + std::max(0.0f, b.height * axis.y)};
                };
                const auto a = projectBody(from), b = projectBody(to);
                const float start = previous.x * axis.x + previous.y * axis.y;
                const float end = bounds.x * axis.x + bounds.y * axis.y;
                return overlap(a.y - low - start, b.y - low - end) &&
                       overlap(high + start - a.x, high + end - b.x);
            };
            if (!axisOverlaps({1, 0}) || !axisOverlaps({0, 1})) return false;
            for (std::size_t i = 0; i < shape.vertices.size(); ++i) {
                const auto a = shape.vertices[i], b = shape.vertices[(i + 1) % shape.vertices.size()];
                if (!axisOverlaps({a.y - b.y, b.x - a.x})) return false;
            }
            return true;
        }
        std::vector<Vector2> SensorOutline(const Collider &c) {
            std::vector<Vector2> points;
            for (auto p : c.sensorShape->vertices) points.push_back({c.bounds.x + p.x, c.bounds.y + p.y});
            if (const auto clip = c.sensorShape->clipX) {
                for (int side = 0; side < 2; ++side) {
                    const float edge = side == 0 ? clip->x : clip->y;
                    const auto inside = [&](Vector2 p) { return side == 0 ? p.x >= edge : p.x <= edge; };
                    std::vector<Vector2> clipped;
                    for (std::size_t i = 0; i < points.size(); ++i) {
                        const auto a = points[i], b = points[(i + 1) % points.size()];
                        if (inside(a)) clipped.push_back(a);
                        if (inside(a) != inside(b))
                            clipped.push_back({edge, std::lerp(a.y, b.y, (edge - a.x) / (b.x - a.x))});
                    }
                    points = std::move(clipped);
                }
            }
            return points;
        }
    }

    bool CollisionSystem::Overlaps(Rectangle a, Rectangle b) { return CheckCollisionRecs(a, b); }

    bool CollisionSystem::TouchesDuringMove(Rectangle from, Rectangle to, Rectangle otherFrom, Rectangle otherTo) {
        return Overlaps(from, otherFrom) || Overlaps(to, otherTo) ||
            Sweep(from, otherFrom, {to.x - from.x - otherTo.x + otherFrom.x,
                                    to.y - from.y - otherTo.y + otherFrom.y}).time <= 1;
    }

    bool CollisionSystem::TouchesDuringMove(Rectangle from, Rectangle to, const Collider &sensor) {
        if (!sensor.sensorShape) return TouchesDuringMove(from, to, sensor.previous, sensor.bounds);
        const auto &shape = *sensor.sensorShape;
        if (shape.vertices.size() < 3) return false;
        if (!shape.clipX) return SweepSensor(from, to, shape, sensor.previous, sensor.bounds);
        // Intersect the moving body with the visible roadway. Splitting where
        // either side crosses a portal makes each clipped segment linear, so
        // hidden car portions cannot hit through a tunnel even during a sweep.
        std::vector<float> times{0, 1};
        for (float edge : {shape.clipX->x, shape.clipX->y}) {
            for (bool right : {false, true}) {
                const float start = from.x + (right ? from.width : 0);
                const float end = to.x + (right ? to.width : 0);
                if (start == end) continue;
                const float t = (edge - start) / (end - start);
                if (t > 0 && t < 1) times.push_back(t);
            }
        }
        std::ranges::sort(times);
        const auto clipBody = [&](Rectangle b) {
            const float left = std::clamp(b.x, shape.clipX->x, shape.clipX->y);
            const float right = std::clamp(b.x + b.width, shape.clipX->x, shape.clipX->y);
            return Rectangle{left, b.y, right - left, b.height};
        };
        for (std::size_t i = 1; i < times.size(); ++i) {
            if (times[i] == times[i - 1]) continue;
            const auto a = clipBody(Interpolate(from, to, times[i - 1]));
            const auto b = clipBody(Interpolate(from, to, times[i]));
            if (a.width <= 0 && b.width <= 0) continue;
            if (SweepSensor(a, b, shape, At(sensor, times[i - 1]), At(sensor, times[i]))) return true;
        }
        return false;
    }

    void CollisionSystem::SetStaticScene(std::span<const Rectangle> solids, Rectangle world,
                                          std::span<const Rectangle> oneWay) {
        colliders.clear();
        for (auto r : solids) colliders.push_back({"solid-" + std::to_string(colliders.size()), r, r});
        for (auto r : oneWay) colliders.push_back({"one-way-" + std::to_string(colliders.size()), r, r, CollisionType::OneWay});
        const Rectangle edges[] = {{world.x - 100, world.y - 100, 100, world.height + 200},
            {world.x + world.width, world.y - 100, 100, world.height + 200},
            {world.x, world.y - 100, world.width, 100}};
        for (auto r : edges) colliders.push_back({"boundary-" + std::to_string(colliders.size()), r, r});
    }

    CollisionSystem CollisionSystem::Slice(float from, float to) const {
        CollisionSystem result;
        for (const auto &c : colliders) {
            auto slice = c;
            slice.previous = At(c, from);
            slice.bounds = At(c, to);
            result.colliders.push_back(std::move(slice));
        }
        return result;
    }

    bool CollisionSystem::Supported(Rectangle body, CollisionFilter filter, bool previous) const {
        return std::ranges::any_of(colliders, [&](const auto &c) {
            return Matches(filter, c.filter) && (c.type == CollisionType::Solid || c.type == CollisionType::OneWay)
                && Top(body, previous ? c.previous : c.bounds);
        });
    }
    bool CollisionSystem::CanOccupy(Rectangle body, CollisionFilter filter, bool previous) const {
        return std::ranges::none_of(colliders, [&](const auto &c) {
            return c.type == CollisionType::Solid && Matches(filter, c.filter) && Overlaps(body, previous ? c.previous : c.bounds);
        });
    }
    bool CollisionSystem::SnapToWall(Rectangle &body, float distance, CollisionFilter filter) const {
        for (const auto &c : colliders) {
            const auto p = c.previous;
            if (c.type != CollisionType::Solid || !Matches(filter, c.filter) || body.y >= p.y + p.height || body.y + body.height <= p.y) continue;
            if (std::abs(body.x + body.width - p.x) <= distance) { body.x = p.x - body.width; return true; }
            if (std::abs(body.x - p.x - p.width) <= distance) { body.x = p.x + p.width; return true; }
        }
        return false;
    }

    CollisionResult CollisionSystem::Move(Rectangle &body, Vector2 &velocity, float dt,
                                           CollisionFilter filter, const std::string &self) const {
        CollisionResult result;
        if (!std::isfinite(dt) || dt < 0) return result;
        const auto eligible = [&](const Collider &c) { return c.id != self && Matches(filter, c.filter) && c.type != CollisionType::None; };
        Vector2 delta{velocity.x * dt, velocity.y * dt};
        // Carry only a supported, non-jumping body. The carrier's displacement is
        // resolved against other solids too (including ceilings and side walls).
        if (velocity.y >= 0) for (const auto &c : colliders) {
            if (eligible(c) && (c.type == CollisionType::Solid || c.type == CollisionType::OneWay) && Top(body, c.previous)) {
                delta.x += c.bounds.x - c.previous.x;
                delta.y += c.bounds.y - c.previous.y;
                break;
            }
        }
        // Recover spawned/teleported bodies with minimum translations, even at rest.
        const auto separate = [&](bool end) {
            for (int pass = 0; pass < 16; ++pass) {
                bool changed = false;
                for (const auto &c : colliders) {
                    if (!eligible(c) || c.type != CollisionType::Solid) continue;
                    const auto b = end ? c.bounds : c.previous;
                    if (!Overlaps(body, b)) continue;
                    const float shifts[] = {b.x - body.x - body.width, b.x + b.width - body.x,
                                            b.y - body.y - body.height, b.y + b.height - body.y};
                    int best = 0;
                    for (int i = 1; i < 4; ++i) if (std::abs(shifts[i]) < std::abs(shifts[best])) best = i;
                    Vector2 n{};
                    if (best < 2) { body.x += shifts[best]; n.x = best == 0 ? -1.0f : 1.0f; velocity.x = 0; }
                    else { body.y += shifts[best]; n.y = best == 2 ? -1.0f : 1.0f; velocity.y = 0; }
                    Add(result, c, n);
                    changed = true;
                }
                if (!changed) break;
            }
        };
        separate(false);
        float time = 0;
        for (int iteration = 0; iteration < 16 && time < 1; ++iteration) {
            Hit nearest;
            const Collider *obstacle = nullptr;
            for (const auto &c : colliders) {
                if (!eligible(c) || (c.type != CollisionType::Solid && c.type != CollisionType::OneWay)) continue;
                const auto b = At(c, time);
                const Vector2 relative{delta.x - (c.bounds.x - b.x), delta.y - (c.bounds.y - b.y)};
                const auto hit = Sweep(body, b, relative);
                if (c.type == CollisionType::OneWay && (hit.normal.y != -1 || body.y + body.height > b.y + epsilon)) continue;
                if (hit.time < nearest.time) { nearest = hit; obstacle = &c; }
            }
            const float fraction = obstacle ? nearest.time : 1;
            Rectangle next = body;
            next.x += delta.x * fraction;
            next.y += delta.y * fraction;
            const float nextTime = time + (1 - time) * fraction;
            for (const auto &c : colliders) {
                if (!eligible(c) || (c.type != CollisionType::Hazard && c.type != CollisionType::Trigger)) continue;
                if (c.sensorShape) {
                    auto sensor = c;
                    sensor.previous = At(c, time); sensor.bounds = At(c, nextTime);
                    if (TouchesDuringMove(body, next, sensor)) Add(result, c);
                } else if (TouchesDuringMove(body, next, At(c, time), At(c, nextTime))) Add(result, c);
            }
            body = next;
            time = nextTime;
            if (!obstacle) break;
            Add(result, *obstacle, nearest.normal);
            delta.x *= 1 - fraction;
            delta.y *= 1 - fraction;
            if (nearest.normal.x != 0) { delta.x = (obstacle->bounds.x - obstacle->previous.x) * (1 - time); velocity.x = 0; }
            if (nearest.normal.y != 0) { delta.y = (obstacle->bounds.y - obstacle->previous.y) * (1 - time); velocity.y = 0; }
        }
        // Opposing moving constraints can leave no feasible displacement. Report
        // the squeeze before overlap recovery can eject the body through a wall.
        result.crushed = time < 1;
        separate(true);
        for (const auto &c : colliders) {
            if (!eligible(c)) continue;
            if (c.type == CollisionType::Solid && Overlaps(body, c.bounds)) result.crushed = true;
            if ((c.type == CollisionType::Solid || c.type == CollisionType::OneWay) && Top(body, c.bounds) && velocity.y >= 0) {
                result.grounded = true;
                velocity.y = 0;
                Add(result, c, {0, -1});
            }
            if (c.type == CollisionType::Solid) {
                auto expanded = body;
                expanded.x -= epsilon; expanded.y -= epsilon;
                expanded.width += 2 * epsilon; expanded.height += 2 * epsilon;
                if (Overlaps(expanded, c.bounds)) Add(result, c);
            }
        }
        return result;
    }

    std::vector<CollisionEvent> CollisionSystem::TrackContacts(const std::string &bodyId, const std::vector<CollisionContact> &contacts) {
        auto &previous = contactsByBody[bodyId];
        std::vector<CollisionEvent> events;
        const auto contains = [](const auto &list, const auto &c) {
            return std::ranges::any_of(list, [&](const auto &v) { return v.objectId == c.objectId && v.type == c.type; });
        };
        for (const auto &c : contacts) if (!contains(previous, c)) events.push_back({c, ContactPhase::Enter});
        for (const auto &c : previous) if (!contains(contacts, c)) events.push_back({c, ContactPhase::Exit});
        previous = contacts;
        return events;
    }

    void CollisionSystem::DrawDebug(const Resources &resources, Camera2D camera, Rectangle viewport) const {
        // Draw in canvas coordinates after the camera is restored. Labels and
        // outlines keep the same readable size at every world zoom.
        struct Shape { const Collider *collider; Rectangle screen; Color color; };
        std::vector<Shape> visible;
        for (const auto &c : colliders) {
            if (!c.IsDebugObstacle()) continue;
            std::vector<Vector2> outline;
            auto bounds = c.bounds;
            if (c.sensorShape) {
                if (c.sensorShape->vertices.size() < 3) continue;
                outline = SensorOutline(c);
                if (outline.empty()) continue;
                float left = outline.front().x, right = left, top = outline.front().y, bottom = top;
                for (auto p : outline) {
                    left = std::min(left, p.x); right = std::max(right, p.x);
                    top = std::min(top, p.y); bottom = std::max(bottom, p.y);
                }
                bounds = {left, top, right - left, bottom - top};
            }
            const auto top = GetWorldToScreen2D({bounds.x, bounds.y}, camera);
            const Rectangle screen{top.x, top.y, bounds.width * camera.zoom, bounds.height * camera.zoom};
            if (!CheckCollisionRecs(screen, viewport)) continue;
            const Color color = c.type == CollisionType::Hazard ? RED : c.type == CollisionType::Trigger ? YELLOW :
                                c.type == CollisionType::OneWay ? SKYBLUE : GREEN;
            if (outline.empty()) DrawRectangleLinesEx(screen, 1, color);
            else for (std::size_t i = 0; i < outline.size(); ++i)
                DrawLineEx(GetWorldToScreen2D(outline[i], camera),
                           GetWorldToScreen2D(outline[(i + 1) % outline.size()], camera), 1, color);
            visible.push_back({&c, screen, color});
        }
        // Give small gameplay objects space before naming large room boundaries.
        std::ranges::stable_sort(visible, {}, [](const Shape &s) { return s.screen.width * s.screen.height; });
        std::vector<Rectangle> labels;
        for (const auto &shape : visible) {
            const auto size = resources.MeasureText(shape.collider->id, 12, 0.5f);
            const float width = std::min(size.x + 8, viewport.width - 4);
            const float x = std::clamp(shape.screen.x, viewport.x + 2, viewport.x + viewport.width - width - 2);
            for (int row = 0; row < 5; ++row) {
                const float y = std::clamp(shape.screen.y - 20 - row * 19, viewport.y + 2, viewport.y + viewport.height - 20);
                const Rectangle label{x, y, width, 17};
                if (std::ranges::any_of(labels, [&](Rectangle placed) { return CheckCollisionRecs(label, placed); })) continue;
                DrawRectangleRec(label, {12, 16, 24, 235});
                resources.DrawText(shape.collider->id, {x + 4, y + 2}, 12, 0.5f, shape.color);
                labels.push_back(label);
                break; // Crowded shapes retain their outline even if no label fits.
            }
        }
    }
}
