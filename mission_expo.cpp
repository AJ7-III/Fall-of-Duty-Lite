#include "mission_internal.hpp"
#include "briar_mission_data.hpp"
#include "expo_data.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace fod::mission_detail {
using namespace game_detail;

// New captions have no recording yet. Cancel the old voice and use the normal subtitle clock.
void MissionController::caption(const char* who, const char* what, MissionHost& host, float seconds) {
    dismissRadio(host);
    std::snprintf(state_.radioSpeaker, sizeof(state_.radioSpeaker), "%s", who);
    std::snprintf(state_.radioLine, sizeof(state_.radioLine), "%s", what);
    radioShownAt_ = elapsed_;
    state_.radioTimer = float(radioReadSeconds_ = seconds);
    radioPriority_ = RadioStory;
    host.playSound(Sound::RadioChirp, .35f, false, {});
}

void MissionController::startExpo(Snapshot& snap, Vec3& position, float& yaw, MissionHost& host, bool retry) {
    using namespace expo;
    auto& c = state_.expo;
    state_.phase = MissionPhase::Operation;
    state_.introProgress = 1;
    state_.flagshipBeam = false;
    if (retry) restoreCheckpointStats();
    else {
        c.truck = garage;
        c.ball.position = kickoff;
    }
    position = retry ? checkpoint_.operationSpawn : entryHall;
    c.driver = c.passenger = -1;
    c.speed = c.costumeTime = 0;
    spawnCommander(position + Vec3{-1.5f, 0, .8f}, 0);
    if (noraAlive_) {
        spawnCivilian(1, -1, {9, 0, -5}, 0, uint8_t(nora));
        agents_[1].civilian = CivilianOutcome::Sheltered;
        agents_[1].goal = {9, 0, -5};
    }
    expoStage(retry ? checkpoint_.operationStage : OperationStage::ExpoPower, host);
    yaw = std::atan2(operationGoal_.x - position.x, operationGoal_.z - position.z);
    saveOperationCheckpoint(position);
    auto initial = snap;
    initial.player.position = position;
    updateWaypoint(initial);
}

void MissionController::expoStage(OperationStage stage, MissionHost& host) {
    using namespace expo;
    auto& op = state_.operation;
    auto& c = state_.expo;
    op.stage = stage;
    op.lock = 0;
    operation_.stageTime = 0;
    operationHasGoal_ = op.kitVisible = true;
    operationGoalDirect_ = false;
    actionTime_ = {};
    for (auto& f : state_.field) { f.hold = 0; f.signal = nullptr; }
    const auto voice = noraAlive_ ? "NORA MARSH" : "DELTA-1";
    switch (stage) {
    case OperationStage::ExpoPower:
        operationGoal_ = breaker;
        setObjective("POWER SUMMIT VALLEY EXPO CENTER", "HALL A SIDE EXITS / BREAKER OR GENERATOR TRUCK");
        caption(voice, noraAlive_ ? "THEY ASKED ME FOR A LIVE DEMO. GET MY DISH ONLINE AND I'LL GIVE THEM ONE."
                                : "THAT BIG DISH OUTSIDE IS NORA'S. GET IT ONLINE. WE CAN REACH THE WHOLE FLEET.", host, 5);
        break;
    case OperationStage::ExpoTest:
        c.powered = true;
        operationGoal_ = booth;
        setObjective("SEND A TEST PULSE", "BROADCAST BOOTH / WATCH THE SCOREBOARD FOR REPLIES");
        caption("DELTA-1", "LIGHTS ARE ON. LET'S SEE HOW MANY SHIPS ANSWER TIMBERLINE'S SIGNAL.", host);
        break;
    case OperationStage::ExpoDecode:
        operationGoal_ = exhibit;
        c.replies = 3;
        setObjective("MATCH THREE SIGNALS", "PLANET EXHIBIT / TAP SIGNAL WHEN THE LIGHT IS IN THE BAND");
        caption(voice, "THREE REPLIES. MATCH THE PULSES ON THE PLANET MODEL TO GET THEIR LANDING CODE.", host);
        spawnAlien(MissionRole::AlienDrone, -1, {7, 3, 8}, pi, 0, difficulty_);
        spawnAlien(MissionRole::AlienTrooper, -1, {19, 0, 5}, pi, 0, difficulty_);
        break;
    case OperationStage::ExpoTransmit:
        operationGoal_ = observatory;
        setObjective("REDIRECT THE FLEET", "OBSERVATORY / FACE THE RIDGE AND HOLD SIGNAL");
        caption(voice, "KEEP THE SIGNAL ON THE RIDGE. IF IT DRIFTS OVER THE FIELD, WE LAND AT THE FAIR.", host, 5);
        spawnAlien(MissionRole::AlienTrooper, -1, {24, 0, 12}, -pi/2, 1, difficulty_);
        break;
    default: break;
    }
    op.kit = operationGoal_;
    state_.aliensRemaining = livingAliens();
}

// The inflatable stays inside the painted pitch. It can never block a player,
// the generator truck or the receiver at midfield.
void MissionController::updatePlanetBall(const Snapshot& snap, const Snapshot* partner, float dt, MissionHost& host) {
    using namespace expo;
    auto& c = state_.expo;
    auto& ball = c.ball;
    if (ball.reset > 0) {
        ball.reset = std::max(0.f, ball.reset - dt);
        if (!ball.reset) {
            if (ball.gold == 3 || ball.teal == 3) ball = {};
            ball.position = kickoff;
        }
        return;
    }
    auto& p = ball.position;
    auto& v = ball.velocity;
    const auto bump = [&](Vec3 from, Vec3 velocity, float radius) {
        Vec3 gap{p.x - from.x, 0, p.z - from.z};
        if (planarSquared(gap) > (ballRadius + radius) * (ballRadius + radius)) return;
        velocity.y = 0;
        if (planarSquared(velocity) < .25f) return;
        const Vec3 normal = normalized(planarSquared(gap) > .001f ? gap : velocity);
        const float approach = dot(velocity, normal);
        if (approach <= .3f || approach <= dot(v, normal)) return;
        v = normalized(normal + normalized(velocity) * .65f) * std::min(19.f, 4.f + approach * 1.6f);
        v.y = std::min(5.6f, 1.7f + approach * .33f);
        host.playSound(Sound::Impact, .3f, true, p);
    };
    if (p.y < 1.75f) {
        if (c.driver >= 0) {
            const Vec3 axis = forward(c.yaw, 0);
            const float reach = std::clamp(dot(p - c.truck, axis), -1.25f, 1.25f);
            bump(c.truck + axis * reach, axis * c.speed, 1.05f);
        }
        if (!snap.dead && !state_.field[0].riding) bump(snap.player.position, snap.playerVelocity, .46f);
        if (partner && !partner->dead && !state_.field[1].riding)
            bump(partner->player.position, partner->playerVelocity, .46f);
    }
    if (dot(v, v) == 0.f && p.y == kickoff.y) return;
    p += v * dt;
    v.y -= 12.f * dt;
    const bool grounded = p.y <= kickoff.y && v.y < 0;
    if (grounded) {
        p.y = kickoff.y;
        v.y = v.y < -.85f ? -v.y * .57f : 0.f;
    }
    const float drag = std::max(0.f, 1.f - dt * (grounded ? 1.55f : .34f));
    v.x *= drag;
    v.z *= drag;
    const auto bounce = [](float& pos, float& speed, float center, float extent) {
        if (std::abs(pos - center) <= extent) return;
        pos = center + std::copysign(extent, pos - center);
        speed *= -.78f;
    };
    bounce(p.x, v.x, 0, sideline - ballRadius);
    if (std::abs(p.z - field.z) >= endLine - ballRadius && std::abs(p.x) < goalHalfWidth && p.y < 2.75f) {
        const bool north = p.z > field.z;
        auto& score = north ? ball.teal : ball.gold;
        ++score;
        v = {};
        ball.reset = score == 3 ? 4.f : 2.f;
        for (auto& f : state_.field) {
            f.notice = score == 3 ? (north ? "TEAL WINS / THE PLANET IS SAVED" : "GOLD WINS / THE PLANET IS SAVED")
                                  : (north ? "TEAL GOAL / FIRST TO THREE" : "GOLD GOAL / FIRST TO THREE");
            f.noticeSeconds = ball.reset;
        }
        host.playSound(Sound::CivilianSaved, .68f, true, p);
        if (score == 3) startEncore(field, host, true);
        return;
    }
    bounce(p.z, v.z, field.z, endLine - ballRadius);
    const float speed = planar(v);
    if (speed > .05f) {
        ball.roll = std::fmod(ball.roll + speed * dt / ballRadius, 2 * pi);
        ball.heading = std::atan2(v.x, v.z);
    } else v.x = v.z = 0;
}

void MissionController::stepExpo(Snapshot& snap, const Input& input, MissionPartner partner, MissionHost& host, float dt) {
    using namespace expo;
    auto& c = state_.expo;
    auto& op = state_.operation;
    if (agents_[1].used && agents_[1].isDead()) {
        failMission("NORA WAS KILLED", host);
        return;
    }
    const int seats = partner.view ? 2 : 1;
    auto view = [&](int i) -> Snapshot& { return i ? *partner.view : snap; };
    const auto controls = [&](int i) -> const Input& { return i ? partner.input : input; };
    operation_.stageTime += dt;
    c.fracture = std::max(0.f, c.fracture - dt * 1.8f);
    c.rotation += ((c.powered ? .54f : -.55f) - c.rotation) * std::min(1.f, 2.f * dt);
    const bool tuning = op.stage == OperationStage::ExpoDecode;
    // Consume the request after the arrival checkpoint is saved, so Retry
    // gives the players the same opening with the new arrivals.
    if (tuning && c.paQueued) {
        startEncore(pa, host, true);
        c.paQueued = false;
        c.hornCooldown = 16.f;
    }
    c.scan = .5f + .5f * std::sin(float(operation_.stageTime) * 2.25f);
    const bool onBeat = std::abs(c.scan - .5f) < .24f;
    const auto advance = [&](OperationStage stage, Vec3 spawn) {
        expoStage(stage, host);
        saveOperationCheckpoint(spawn);
        host.playSound(Sound::CivilianSaved, .65f, false, {});
    };

    // Optional convention disguise gag. The scanner and subtitles are cosmetic and never change mission progress.
    if (c.costumeTime > 0) {
        const float before = c.costumeTime;
        c.costumeTime = std::max(0.f, before - dt);
        const auto crossed = [&](float at) { return before > at && c.costumeTime <= at; };
        if (crossed(disguise::detected)) {
            caption("ALIEN SCANNER", seats == 2 ? "THREE HUMANS DETECTED." : "TWO HUMANS DETECTED.", host, 2.8f);
            host.playSound(Sound::AlienHorn, .4f, false, {});
        } else if (crossed(disguise::protest)) caption("DELTA-1", "HOW THE HELL DID THEY KNOW?", host, 3.1f);
        else if (crossed(disguise::reveal)) caption("DUSTOFF-1", "YOU'RE STILL WEARING YOUR CONVENTION BADGES.", host, 3.7f);
    }

    // The truck is a shared object. Walking, mounting and leaving are separate actions per seat.
    for (int i = 0; i < seats; ++i) {
        auto& s = view(i);
        auto& f = state_.field[i];
        const auto& in = controls(i);
        const Vec3 pos = s.player.position;
        const auto near = [&](Vec3 at, float radius) {
            return planar(at - pos) < radius && !world_.blocked(atHeight(pos, 1.25f), atHeight(at, 1.2f));
        };
        if (s.dead) {
            if (c.driver == i) { c.driver = c.passenger; c.passenger = -1; c.speed = 0; }
            if (c.passenger == i) c.passenger = -1;
            f.riding = false;
            continue;
        }
        if (f.riding) {
            const bool stopped = std::abs(c.speed) < 1;
            f.hintOnly = !stopped;
            f.use = stopped ? "EXIT TRUCK" : "STOP TO EXIT";
            if (in.edge(Streak) && stopped) {
                const auto right = forward(c.yaw + pi/2, 0);
                for (auto dir : {right, right * -1.f, forward(c.yaw + pi, 0)}) {
                    Vec3 exit = c.truck + dir * 3.f;
                    if (std::abs(exit.x) > 35 || std::abs(exit.z) > 39 || world_.walkBlocked(exit, exit) ||
                        world_.blocked(atHeight(c.truck, 1), atHeight(exit, 1))) continue;
                    if (seats == 2 && !state_.field[1-i].riding && !view(1-i).dead &&
                        planarSquared(view(1-i).player.position - exit) < 1.2f * 1.2f) continue;
                    s.player.position = exit;
                    s.playerVelocity = {};
                    s.playerYaw = c.yaw;
                    s.playerPitch = 0;
                    s.camera = {atHeight(exit, s.eyeHeight), c.yaw, 0};
                    if (c.driver == i) c.driver = c.passenger;
                    c.passenger = -1;
                    f.riding = false;
                    f.use = nullptr;
                    c.speed = 0;
                    break;
                }
            }
            continue;
        }
        if (f.use || f.used) continue;
        if (near(c.truck, 3.4f)) {
            f.use = c.driver < 0 ? "DRIVE GENERATOR TRUCK" : "RIDE WITH PARTNER";
            if (in.edge(Streak)) {
                if (c.driver < 0) c.driver = int8_t(i);
                else c.passenger = int8_t(i);
                f.riding = true;
                s.grounded = true;
                s.sprint = false;
                f.gear.equipped = false;
                s.playerYaw = c.yaw;
                s.playerPitch = 0;
            }
        } else if (!c.triedCostumes && near(costumes, 3.4f)) {
            static constexpr char tryCostumes[] = "TRY ON ALIEN COSTUMES";
            f.use = tryCostumes;
            if (in.edge(Streak)) {
                c.triedCostumes = true;
                c.costumeTime = disguise::duration;
                caption("DELTA-1", "GRAB THOSE COSTUMES. WE'RE GONNA BLEND RIGHT IN.", host, 4);
                for (auto& teammate : state_.field) {
                    if (teammate.use == tryCostumes) teammate.use = nullptr;
                }
            }
        } else if (!c.open && std::abs(pos.x) < gateWidth + .45f && std::abs(pos.z - wall.z) < 3.f) {
            f.hintOnly = !f.gear.owned;
            f.use = f.gear.owned ? "SHATTER CRYSTAL WALL" : "FIND THE GLOWING PULSE IN THE AISLE";
            if (f.gear.owned && in.edge(Streak)) {
                c.open = true;
                c.fracture = 1;
                host.openPartition(true);
                routePartnerAt_ = routeReadyAt_ = 0;
                state_.hasWaypoint = false;
                for (auto& a : agents_) { a.path.clear(); a.pathIndex = 0; a.repathAt = 0; }
                host.playSound(Sound::Glass, .95f, true, wall);
                host.playSound(Sound::ShieldBreak, .7f, true, wall);
            }
        } else if (near(pa, 2.3f) && !c.costumeTime) {
            f.hintOnly = c.paQueued || c.hornCooldown > 0;
            f.use = c.paQueued ? "PA QUEUED / PLAY ON FIRST CONTACT" :
                    c.hornCooldown > 0 ? "PA COOLING DOWN" : "PLAY THE SCOUT CALL ON THE PA";
            if (!f.hintOnly && in.edge(Streak)) {
                f.used = true;
                c.aligned = true;
                if (!tuning && op.stage != OperationStage::ExpoTransmit) {
                    c.paQueued = true;
                    host.playSound(Sound::PipCall, .74f, true, pa);
                    caption("DUSTOFF-1", "THREE NOTES. I'VE SET IT TO PLAY WHEN THEY ARRIVE. HOPE THEY LIKE IT.", host);
                } else {
                    startEncore(pa, host, true);
                    c.hornCooldown = 16.f;
                }
            }
        }
    }

    if (c.driver >= 0) {
        const auto& in = controls(c.driver);
        if (in.edge(Reload)) { c.truck = garage; c.speed = c.yaw = 0; }
        c.speed += std::clamp(in.moveY * (in.moveY > 0 ? 12.f : 5.f) - c.speed, -dt * 13.f, dt * 10.f);
        c.yaw += in.moveX * std::clamp(c.speed * .42f, -1.85f, 1.85f) * dt;
        const Vec3 dir = forward(c.yaw, 0);
        const Vec3 next = c.truck + dir * (c.speed * dt);
        if (std::abs(next.x) > 33 || std::abs(next.z) > 37 || world_.walkBlocked(c.truck, next, 2.3f))
            c.speed = 0;
        else c.truck = next;
        c.wheel += c.speed * dt / tireRadius;
        for (int i = 0; i < seats; ++i) {
            if (!state_.field[i].riding) continue;
            auto& s = view(i);
            s.player.position = c.truck;
            s.playerVelocity = {};
            s.playerYaw = i == c.driver ? c.yaw : s.playerYaw + controls(i).lookX;
            Vec3 focus = c.truck + Vec3{0, 1.65f, 0};
            Vec3 back = forward(s.playerYaw, .27f) * -1.f;
            float dist = std::clamp(world_.ray(focus, back, 7.2f) - .18f, .4f, 7.f);
            s.camera = {focus + back * dist, s.playerYaw, .27f};
        }
    }
    const bool inBay = planar(c.truck - bay) < 4.3f && std::abs(c.speed) < 1;
    updatePlanetBall(snap, partner.view, dt, host);
    // A parked truck always routes Signal to the story interaction first.
    if (c.driver >= 0 && (c.powered || !inBay) && !c.hornCooldown) {
        for (int i = 0; i < seats; ++i) {
            if (!state_.field[i].riding || !controls(i).edge(Signal)) continue;
            c.hornCooldown = 16.f;
            host.playSound(Sound::AlienHorn, .38f, true, c.truck);
            startEncore(c.truck, host);
            for (auto& f : state_.field) {
                f.notice = "DELTA-1 / THAT WAS SUPPOSED TO BE A HORN.";
                f.noticeSeconds = 3.f;
            }
            break;
        }
    }
    if (!c.powered && inBay) {
        for (int i = 0; i < seats; ++i) {
            auto& f = state_.field[i];
            if (view(i).dead || planar(view(i).player.position - bay) > 6) continue;
            f.hintOnly = false;
            f.signal = "CONNECT GENERATOR";
            if (!controls(i).edge(Signal)) continue;
            c.connected = true;
            advance(OperationStage::ExpoTest, bay + Vec3{4,0,0});
            return;
        }
    }
    if (!c.powered) operationGoal_ = state_.field[0].riding ? bay : breaker;
    bool transmitting = false;
    const bool transmit = op.stage == OperationStage::ExpoTransmit;
    if (transmit) op.lock = 0;
    if (op.stage == OperationStage::ExpoTest) c.replies = 0;
    // A new press from the other seat should never interrupt a transmission in progress.
    const bool partnerFirst = transmit && seats == 2 && actionTime_[1] > 0;
    for (int turn = 0; turn < seats; ++turn) {
        const int i = partnerFirst ? 1 - turn : turn;
        auto& s = view(i);
        auto& f = state_.field[i];
        const auto& in = controls(i);
        if (s.dead || f.riding) { actionTime_[i] = 0; continue; }
        const Vec3 pos = s.player.position;
        if (op.stage == OperationStage::ExpoTest && planar(pos - field) < 4) {
            f.signal = "ALIGN FIELD RECEIVER";
            if (in.edge(Signal)) c.aligned = true;
        }
        if (planar(pos - op.kit) > 2.8f || world_.blocked(atHeight(pos, 1.f), atHeight(op.kit, 1.f))) {
            actionTime_[i] = 0;
            continue;
        }
        if (tuning) {
            const bool canTap = onBeat && elapsed_ >= signalReadyAt_;
            f.hintOnly = !canTap;
            f.signal = canTap ? "TAP NOW" : "WAIT FOR CENTER";
            if (in.edge(Signal) && canTap) {
                signalReadyAt_ = elapsed_ + .48;
                host.playSound(Sound::RadioChirp, .8f, false, {});
                if (++c.decoded == 3) {
                    advance(OperationStage::ExpoTransmit, exhibit);
                    return;
                }
            }
            continue;
        }
        const bool power = op.stage == OperationStage::ExpoPower;
        const auto bearing = ridge - observatory;
        const float error = std::remainder(std::atan2(bearing.x, bearing.z) - s.playerYaw, 2.f * pi);
        const bool aimed = std::cos(error) > .84f;
        f.signal = power ? "HOLD TO RESTORE POWER" : "HOLD TO TEST ARRAY";
        if (transmit) {
            if (transmitting) {
                actionTime_[i] = 0;
                f.hintOnly = true;
                f.signal = "PARTNER TRANSMITTING";
                continue;
            }
            f.hintOnly = !aimed;
            f.signal = aimed ? "RIDGE LOCKED / HOLD SIGNAL" :
                       error < 0 ? "TURN LEFT TO RIDGE" : "TURN RIGHT TO RIDGE";
        }
        const float duration = power ? 1.f : transmit ? 5.f : c.aligned ? 1.f : 2.5f;
        if (!in.down(Signal)) { actionTime_[i] = 0; continue; }
        actionTime_[i] += dt;
        f.hold = std::min(1.f, actionTime_[i] / duration);
        if (transmit) {
            transmitting = true;
            c.drift = std::clamp(c.drift + dt * (aimed ? -.6f : 1.f), 0.f, 2.f);
            if (c.drift >= 2) op.clearingBurned = true;
            f.hintOnly = false;
            f.signal = op.clearingBurned ? "FIELD LOST / KEEP HOLDING" :
                       aimed ? "RIDGE LOCKED / KEEP HOLDING" : "TURN TO RIDGE / FIELD AT RISK";
            c.rotation = s.playerYaw;
            op.lock = f.hold;
        } else if (!power) c.replies = std::max(c.replies, uint8_t(f.hold * 3));
        if (f.hold < 1) continue;
        if (power) advance(OperationStage::ExpoTest, breaker);
        else if (!transmit) advance(OperationStage::ExpoDecode, booth);
        else {
            recallAliens();
            for (int j = 0; j < seats; ++j) {
                auto& rider = state_.field[j];
                if (rider.riding) {
                    view(j).player.position = observatory + Vec3{-3,0,0};
                    view(j).camera.position = atHeight(view(j).player.position, view(j).eyeHeight);
                }
                rider.riding = false;
                rider.use = rider.signal = nullptr;
            }
            c.driver = c.passenger = -1;
            c.speed = c.costumeTime = 0;
            c.replies = 1;
            enterScoutStage(OperationStage::ScoutApproach, host);
            saveOperationCheckpoint(observatory);
            publishScoutFleet();
        }
        return;
    }
    state_.aliensRemaining = livingAliens();
    const float response = float(c.replies) / 3.f;
    state_.fleetShift[0] = Vec3{22 - response*16 - op.lock*32, 33 - op.lock*27, 32} - flagshipPosition;
    state_.fleetShift[1] = Vec3{-20, 27 - response*7, 17} - fleetHulls[1].center;
    state_.fleetShift[2] = Vec3{6, 22, 31} - scoutShipPosition;
}
} // namespace fod::mission_detail
