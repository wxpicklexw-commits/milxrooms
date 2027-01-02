#pragma once
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

#include "settings.hpp"
#include "world.hpp"

// Gameplay layer: objective, pickups, battery, health, and the entities.
// The entities freeze while you look at them and close in when you look away,
// which is the core rule from the browser prototype.
struct Entity {
    glm::vec3 pos{0.0f};
    int kind = 0;
    float frozen = 0.0f;
    float phase = 0.0f;
    float wander = 0.0f;
    glm::vec2 wanderDir{1.0f, 0.0f};
    bool aggro = false;
    float stuck = 0.0f;      // seconds without real progress
    float detour = 0.0f;     // remaining wall-follow time
    float detourSign = 1.0f;
    int unstuckTries = 0;
    // Animation state for the 3D rig.
    float yaw = 0.0f;
    float attack = 0.0f;
    float scream = 0.0f;
    float speedNow = 0.0f;
    float strikeTimer = 0.0f;
    float screamTimer = 0.0f;
    float growlTimer = 2.5f;
    float stepTimer = 0.25f;
};

struct Game {
    static constexpr int PART_TOTAL = 8;

    float health = 100.0f;
    float stamina = 100.0f;
    float battery = 100.0f;
    float playTime = 0.0f;
        introTime = 0.0f;
        introBeat = -1;
    float introTime = 0.0f;
    int introBeat = -1;
    float hurtFlash = 0.0f;
    float sinceDamage = 10.0f;
    float exitOpen = 0.0f;
    float toastTimer = 0.0f;
    float hintTimer = 12.0f;
    float shake = 0.0f;

    bool dead = false;
    bool won = false;
    bool flashlightOn = true;
    bool batteryWarned = false;
    bool exhausted = false;
    int parts = 0;
    std::string cause;
    std::string toast;
    std::vector<std::string> events;   // one-shots for the audio engine

    std::vector<glm::vec3> partPos;
    std::vector<bool> partTaken;
    std::vector<glm::vec3> batteryPos;
    std::vector<bool> batteryTaken;
    std::vector<Entity> entities;
    std::vector<glm::vec3> storyPos;
    std::vector<std::string> storyText;
    std::vector<bool> storyTaken;
    int storyFound = 0;

    glm::vec3 exitPos{33.0f, 1.2f, 0.0f};
    const World* world = nullptr;

    bool exitUnlocked() const { return parts >= PART_TOTAL; }

    void setToast(const std::string& msg) {
        toast = msg;
        toastTimer = 3.6f;
    }

    void reset(const World& w) {
        world = &w;
        health = 100.0f;
        stamina = 100.0f;
        battery = 100.0f;
        playTime = 0.0f;
        hurtFlash = 0.0f;
        sinceDamage = 10.0f;
        exitOpen = 0.0f;
        toastTimer = 0.0f;
        hintTimer = 12.0f;
        shake = 0.0f;
        dead = false;
        won = false;
        flashlightOn = true;
        batteryWarned = false;
        exhausted = false;
        parts = 0;
        cause.clear();
        toast.clear();
        events.clear();
        storyFound = 0;
        storyPos.clear();
        storyText.clear();
        storyTaken.clear();
        if (w.map == MAP_BACKROOMS) {
            storyPos = {
                {-45.0f, 0.30f, -8.5f},
                {-35.0f, 0.30f, 8.5f},
                {-25.0f, 0.30f, -8.5f},
                {-18.375f, 0.30f, 5.625f},
                {-14.625f, 0.30f, -9.375f},
                {-11.55f, 0.30f, -3.12f},
                {-7.125f, 0.30f, 9.375f},
                {-3.375f, 0.30f, 13.125f},
                {0.375f, 0.30f, -9.375f}
            };
            storyText = {
                "BODYCAM 00:00:01 // MILXSTKA: I remember the headlights. The rain. Then something crossed the road. I woke up here. My phone has no signal. The camera is still recording.",
                "HANDWRITTEN NOTE // UNKNOWN SURVIVOR: If you found this, don't follow voices. The halls repeat, but the turns don't. Someone is missing. I heard them calling from a room that wasn't there yesterday.",
                "AUDIO LOG // THE STRANGER: If this recorder works, listen. The rooms aren't random. They repeat, but never in exactly the same order. I found a desk. There was a phone on it. Don't answer it.",
                "RECORDER ERROR // THE STRANGER: You're later than I expected. I don't know how I know that. The timestamp says tomorrow. It said tomorrow yesterday, too.",
                "FIELD NOTE // PREVIOUS SURVIVOR: Something crawls above the ceiling. It follows when you move. When you stop, it stops. Don't stare up at the panels. It knows when you're looking.",
                "RADIO TRANSCRIPT // UNKNOWN: I can hear the camera motor. I can hear you breathing. Don't turn around yet. No, not that way. I said don't turn around.",
                "BODYCAM 00:14:32 // MILXSTKA: That's the same voice. It was on the road. It was in the recording. It can't be in both places.",
                "FACILITY SYSTEM // ANNOUNCEMENT: Occupant movement has been detected. Please remain within the designated area. Thank you, occupant.",
                "FINAL FIELD NOTE // PREVIOUS SURVIVOR: The exit sign points back to the room where I woke up. I tried it twice. Both times I came back older. If you find the missing person, don't let them hear the announcement."
            };
            storyTaken.assign(storyPos.size(), false);
        }

        partPos = w.partSpots;
        partTaken.assign(partPos.size(), false);
        batteryPos = w.batterySpots;
        batteryTaken.assign(batteryPos.size(), false);

        entities.clear();
        for (size_t i = 0; i < w.monsterSpots.size(); ++i) {
            const MonsterSpot& m = w.monsterSpots[i];
            Entity e;
            e.kind = m.kind;
            e.pos = m.pos;
            e.phase = (float)i * 1.7f;
            e.growlTimer = 2.0f + (float)i * 1.8f;
            e.stepTimer = 0.4f + (float)i * 0.16f;
            e.frozen = 1.0f;
            e.wanderDir = glm::vec2(1.0f, 0.0f);
            entities.push_back(e);
        }
        exitPos = w.exitPos;
    }

    bool canSprint() const { return stamina > 1.0f; }

    void update(float dt, glm::vec3 eye, glm::vec3 front, const Settings& s,
                const std::function<bool(float, float, float)>& blocked) {
        if (dead || won) return;
        playTime += dt;
        introTime = std::min(300.0f, introTime + dt);
        hintTimer = std::max(0.0f, hintTimer - dt);
        toastTimer = std::max(0.0f, toastTimer - dt);
        sinceDamage += dt;
        hurtFlash = std::max(0.0f, hurtFlash - dt * 1.7f);

        const float speedMul = difficultySpeed(s.difficulty);
        const float dmgMul = difficultyDamage(s.difficulty);
        const float regenMul = difficultyRegen(s.difficulty);

        if (flashlightOn) {
            battery = std::max(0.0f, battery - dt * (100.0f / 175.0f));
            if (battery <= 0.0f) {
                flashlightOn = false;
                setToast("FLASHLIGHT DIED - FIND A BATTERY");
            }
        }
        if (battery < 15.0f && flashlightOn && !batteryWarned) {
            batteryWarned = true;
            setToast("FLASHLIGHT LOW - FIND A BATTERY");
        }

        // Fuses.
        for (size_t i = 0; i < partPos.size(); ++i) {
            if (partTaken[i]) continue;
            glm::vec2 d(partPos[i].x - eye.x, partPos[i].z - eye.z);
            if (glm::length(d) < 1.25f) {
                partTaken[i] = true;
                ++parts;
                events.push_back("pickup");
                if (parts >= PART_TOTAL) {
                    setToast("ALL PARTS FOUND - THE EXIT IS UNLOCKED");
                    events.push_back("door");
                } else {
                    setToast("PART " + std::to_string(parts) + "/" + std::to_string(PART_TOTAL));
                }
            }
        }
        // Narrative evidence is discovered through exploration, not a checklist.
        for (size_t i = 0; i < storyPos.size(); ++i) {
            if (storyTaken[i]) continue;
            glm::vec2 d(storyPos[i].x - eye.x, storyPos[i].z - eye.z);
            if (glm::length(d) < 1.35f) {
                storyTaken[i] = true;
                ++storyFound;
                events.push_back("story");
                setToast(storyText[i]);
                hintTimer = 0.0f;
            }
        }

        // Batteries.
        for (size_t i = 0; i < batteryPos.size(); ++i) {
            if (batteryTaken[i]) continue;
            glm::vec2 d(batteryPos[i].x - eye.x, batteryPos[i].z - eye.z);
            if (glm::length(d) < 1.05f) {
                batteryTaken[i] = true;
                battery = std::min(100.0f, battery + 50.0f);
                flashlightOn = true;
                batteryWarned = false;
                events.push_back("battery");
                setToast("BATTERY +50");
            }
        }

        // Exit doors open when the player is close and the parts are in.
        glm::vec2 toExit(exitPos.x - eye.x, exitPos.z - eye.z);
        float exitDist = glm::length(toExit);
        bool wantOpen = exitUnlocked() && exitDist < 3.6f;
        exitOpen += ((wantOpen ? 1.0f : 0.0f) - exitOpen) * std::min(1.0f, dt * 4.0f);

        // Line of sight: walls block both the gaze and a strike.
        auto los = [&](float ax, float az, float bx, float bz) {
            float d = glm::length(glm::vec2(bx - ax, bz - az));
            int steps = (int)std::ceil(d / 0.4f);
            for (int i = 1; i < steps; ++i) {
                float t = (float)i / (float)steps;
                if (blocked(ax + (bx - ax) * t, az + (bz - az) * t, 0.0f)) return false;
            }
            return true;
        };

        // Entities.
        glm::vec3 flatFront(front.x, 0.0f, front.z);
        if (glm::length(flatFront) > 0.001f) flatFront = glm::normalize(flatFront);
        for (auto& e : entities) {
            glm::vec3 toPlayer = eye - e.pos;
            toPlayer.y = 0.0f;
            float dist = glm::length(toPlayer);
            glm::vec3 dir = dist > 0.001f ? toPlayer / dist : glm::vec3(1.0f, 0.0f, 0.0f);
            bool watched = dist < 48.0f && glm::dot(flatFront, -dir) > 0.6f &&
                           los(e.pos.x, e.pos.z, eye.x, eye.z);
            e.frozen += ((watched ? 1.0f : 0.0f) - e.frozen) * std::min(1.0f, dt * 4.0f);
            e.aggro = dist < 17.0f;
            e.yaw = std::atan2(dir.x, dir.z);
            e.speedNow = 0.0f;
            if (dist < (e.kind == 1 ? 4.6f : 2.9f)) e.attack = std::min(1.0f, e.attack + dt * 3.2f);
            else e.attack = std::max(0.0f, e.attack - dt * 2.4f);
            e.screamTimer = std::max(0.0f, e.screamTimer - dt);
            bool screamNow = watched && dist < 16.0f && e.frozen > 0.55f && e.screamTimer <= 0.0f;
            if (screamNow) {
                events.push_back("scream");
                e.screamTimer = 6.0f + (std::sin(e.phase * 7.3f) * 0.5f + 0.5f) * 6.0f;
            }
            e.scream = screamNow ? std::min(1.0f, e.scream + dt * 1.8f)
                                 : std::max(0.0f, e.scream - dt * 1.3f);

            e.growlTimer = std::max(0.0f, e.growlTimer - dt);
            if (e.kind == 1 && !watched && dist < 13.0f && e.growlTimer <= 0.0f) {
                events.push_back("growl");
                e.growlTimer = 5.0f + (std::sin(e.phase * 2.7f) * 0.5f + 0.5f) * 4.0f;
            }

            // Contact hurts even when the entity is held still by your gaze.
            float reach = e.kind == 0 ? 1.5f : 1.45f;
            e.strikeTimer = std::max(0.0f, e.strikeTimer - dt);
            if (dist < reach + 0.6f && los(e.pos.x, e.pos.z, eye.x, eye.z) && e.strikeTimer <= 0.0f) {
                float dmg = (e.kind == 0 ? 18.0f : 24.0f) * dmgMul;
                health = std::max(0.0f, health - dmg);
                hurtFlash = std::min(1.0f, hurtFlash + 0.7f);
                shake = std::min(1.0f, shake + 0.55f);
                sinceDamage = 0.0f;
                e.strikeTimer = 1.5f + (std::sin(e.phase * 3.7f) * 0.5f + 0.5f) * 0.9f;
                events.push_back("hurt");
                cause = e.kind == 0 ? "THE WAILER CAUGHT YOU" : "THE HOUND TORE INTO YOU";
                if (health <= 0.0f) {
                    dead = true;
                    events.push_back("death");
                    setToast("");
                    return;
                }
            }
            if (e.frozen > 0.85f) continue; // held still by the player's gaze

            float speed = (e.kind == 0 ? 1.55f : 2.65f) * (e.aggro ? (e.kind == 0 ? 1.25f : 1.38f) : 0.6f) * speedMul;
            e.speedNow = speed;
            e.stepTimer = std::max(0.0f, e.stepTimer - dt);
            if (e.kind == 1 && dist < 13.0f && e.stepTimer <= 0.0f) {
                events.push_back("houndstep");
                e.stepTimer = e.aggro ? 0.34f : 0.62f;
            }
            glm::vec3 step(0.0f);
            if (dist < 24.0f) {
                step = dir * speed * dt;
                // Small sideways wiggle so they can slip around corners.
                step += glm::vec3(-dir.z, 0.0f, dir.x) * std::sin(e.phase + playTime * 1.7f) * speed * dt * 0.25f;
            } else {
                e.wander -= dt;
                if (e.wander <= 0.0f) {
                    e.wander = 2.5f + (std::sin(e.phase * 3.1f) * 0.5f + 0.5f) * 3.0f;
                    float a = e.phase + playTime * 0.37f;
                    e.wanderDir = glm::vec2(std::cos(a), std::sin(a));
                }
                step = glm::vec3(e.wanderDir.x, 0.0f, e.wanderDir.y) * speed * dt;
            }
            // Wall following: when the direct line is blocked, try angled paths so
            // the entity slides along the wall instead of grinding into a corner.
            float feet = world ? world->floorAt(e.pos.x, e.pos.z) : 0.0f;
            float stepLen = glm::length(step);
            float moved = 0.0f;
            bool detouring = e.detour > 0.0f;
            static const float kSteer[5] = {0.0f, 0.62f, -0.62f, 1.15f, -1.15f};
            for (int attempt = 0; attempt < 5; ++attempt) {
                float ang = (detouring && attempt == 0) ? e.detourSign * 2.10f : kSteer[attempt];
                float ca = std::cos(ang), sa = std::sin(ang);
                glm::vec3 d(step.x * ca - step.z * sa, 0.0f, step.x * sa + step.z * ca);
                float nx = e.pos.x + d.x;
                if (!blocked(nx, e.pos.z, feet)) { e.pos.x = nx; moved += std::fabs(d.x); }
                float nz = e.pos.z + d.z;
                if (!blocked(e.pos.x, nz, feet)) { e.pos.z = nz; moved += std::fabs(d.z); }
                if (moved > stepLen * 0.30f) break;
            }
            e.detour = std::max(0.0f, e.detour - dt);
            if (moved < stepLen * 0.25f) {
                e.stuck += dt;
                if (e.stuck > 0.80f) {
                    e.detour = 2.1f;
                    e.detourSign = (std::sin(e.phase + playTime * 2.7f) >= 0.0f) ? 1.0f : -1.0f;
                    e.stuck = 0.0f;
                    ++e.unstuckTries;
                }
            } else {
                e.stuck = std::max(0.0f, e.stuck - dt * 1.5f);
                e.unstuckTries = 0;
            }
            // Last resort after a long jam: step to a free spot out of view.
            if (e.unstuckTries >= 5 && dist > 12.0f && !watched) {
                for (int tries = 0; tries < 8; ++tries) {
                    float a = e.phase + tries * 0.85f;
                    glm::vec3 cand(eye.x + std::cos(a) * 7.0f, 0.0f, eye.z + std::sin(a) * 7.0f);
                    if (!blocked(cand.x, cand.z, world ? world->floorAt(cand.x, cand.z) : 0.0f)) {
                        e.pos.x = cand.x;
                        e.pos.z = cand.z;
                        e.unstuckTries = 0;
                        break;
                    }
                }
            }
            e.pos.y = world ? world->floorAt(e.pos.x, e.pos.z) : 0.0f;
        }

        // Keep the entities from stacking into one silhouette.
        for (size_t i = 0; i < entities.size(); ++i) {
            for (size_t j = i + 1; j < entities.size(); ++j) {
                glm::vec2 d(entities[i].pos.x - entities[j].pos.x,
                            entities[i].pos.z - entities[j].pos.z);
                float dist = glm::length(d);
                if (dist < 0.001f || dist >= 1.4f) continue;
                glm::vec2 push = d / dist * (1.4f - dist) * 0.5f;
                float fi = world ? world->floorAt(entities[i].pos.x, entities[i].pos.z) : 0.0f;
                float fj = world ? world->floorAt(entities[j].pos.x, entities[j].pos.z) : 0.0f;
                if (!blocked(entities[i].pos.x + push.x, entities[i].pos.z + push.y, fi)) {
                    entities[i].pos.x += push.x;
                    entities[i].pos.z += push.y;
                }
                if (!blocked(entities[j].pos.x - push.x, entities[j].pos.z - push.y, fj)) {
                    entities[j].pos.x -= push.x;
                    entities[j].pos.z -= push.y;
                }
            }
        }

        if (sinceDamage > 4.0f && health < 100.0f) {
            health = std::min(100.0f, health + dt * 2.2f * regenMul);
        }
    }
};
