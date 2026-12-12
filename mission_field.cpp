#include "mission_internal.hpp"
#include "briar_mission_data.hpp"
#include "expo_data.hpp"
#include "timberline_data.hpp"

#include <algorithm>
#include <cmath>

namespace fod::mission_detail {
using namespace game_detail;

void MissionController::enterField() {
    fieldScene_ = int(state_.scene());
    state_.caseCount = 0;
    state_.salvage = {};
    caseReadyAt_ = {};
    routePartnerAt_ = 0;
    pipCallAt_ = 0;
    state_.pip.visible = false;
    state_.pip.farewell = state_.encore = 0;
    for (auto& a : agents_) a.dancing = false;
    const auto stock = [&](Vec3 first, Vec3 second) {
        state_.cases = {first, second};
        state_.caseCount = int(state_.cases.size());
    };
    auto cache = [&](Vec3 p) { state_.salvage[0] = {p, 0, -1.f}; };
    const auto hidePip = [&](Vec3 first, Vec3 second, Vec3 third) {
        if (state_.pip.found || legacyArray_ || legacyScout_) return;
        const Vec3 spots[]{first, second, third};
        // Mix adjacent session seeds without consuming a simulation random draw.
        const unsigned choice = ((chapterSeed_ * 2654435769u) >> 16) % 3;
        for (unsigned i = 0; i < 3; ++i) {
            const int n = nav_.nearest(spots[(choice + i) % 3]);
            if (!nav_.valid(n)) continue;
            Vec3 p = nav_.node(n).position;
            p.y = world_.groundHeight(p);
            if (world_.walkBlocked(p, p)) continue;
            state_.pip.perch = p;
            state_.pip.visible = true;
            return;
        }
    };
    for (auto& f : state_.field) {
        f.use = f.signal = nullptr;
        f.riding = false;
        f.supplyRange = -1;
    }
    if (!state_.campaign) return;
    switch (state_.scene()) {
    case ArenaScene::Estate:
        if (state_.chapter == MissionChapter::BriarHouse) {
            stock(mapPoint(368, 566), mapPoint(240, -201));
            cache(mapPoint(211, -216));
            hidePip(districtApproach[ben], districtApproach[nora], districtApproach[walt]);
        }
        break;
    case ArenaScene::Timberline:
        stock(timberline::yardSpawn, timberline::quarrySpawn);
        cache(timberline::dismount + Vec3{0, 0, 2});
        hidePip({-9, 0, -14}, {11, 0, 9}, timberline::northRoad);
        break;
    case ArenaScene::Expo:
        stock(expo::hallCase, expo::fieldCase);
        cache(expo::pulse);
        hidePip({-7, 0, -29}, {7, 0, -16}, {-15, 0, -27});
        break;
    case ArenaScene::Scout:
        stock({2, 0, -22}, {0, 0, 13});
        break;
    }
}

// Pip's call is also the Expo PA jingle. Only free-moving listeners join in.
void MissionController::startEncore(Vec3 source, MissionHost& host, bool broadcast) {
    state_.encore = MissionSnapshot::songSeconds;
    host.playSound(Sound::PipCall, .86f, false, {});
    for (size_t i = MissionSnapshot::firstAlien; i < agents_.size(); ++i) {
        auto& a = agents_[i];
        a.dancing = a.used && !a.dead && !a.variant && !a.operationJammer && !a.farJammer &&
                     a.spawnFx <= 0 && a.leapAt < 0 && !a.pursuer &&
                     (broadcast || planarSquared(a.actor.position - source) <= 18.f * 18.f);
        if (!a.dancing) continue;
        a.gunCharge = a.gunRecoil = 0;
        a.chargeTime = 0;
        a.burstLeft = 0;
        a.overcharging = a.chargeSoundPlayed = false;
        a.fireCooldown = std::max(a.fireCooldown, .45);
        a.burstPause = std::max(a.burstPause, .45);
    }
}

void MissionController::updateEncore(float dt, MissionHost& host) {
    auto& m = state_;
    m.expo.hornCooldown = std::max(0.f, m.expo.hornCooldown - dt);
    if (m.pip.farewell > 0) {
        m.pip.farewell = std::max(0.f, m.pip.farewell - dt);
        if (m.pip.farewell == 0) m.pip.visible = false;
    }
    if (m.encore <= 0) return;
    const int before = int(std::ceil(m.encore * 2));
    m.encore = std::max(0.f, m.encore - dt);
    const int left = int(std::ceil(m.encore * 2));
    if (!left) {
        for (auto& a : agents_) a.dancing = false;
    } else if (left != before) {
        host.playSound(left & 1 ? Sound::PipReply : Sound::PipCall, .52f, false, {});
    }
}

void MissionController::updateField(Snapshot& snap, const Input& input, MissionPartner partner,
                                    MissionHost& host, float dt) {
    updateEncore(dt, host);
    auto& pip = state_.pip;
    if (pip.visible && !pip.found) {
        // Both split-screen views see Pip turn toward the same visitor.
        const auto closest = partner.view && !partner.view->dead &&
            (snap.dead || planarSquared(partner.view->player.position - pip.perch) <
                          planarSquared(snap.player.position - pip.perch)) ? partner.view : &snap;
        const Vec3 look = closest->player.position - pip.perch;
        if (!closest->dead && planarSquared(look) > .04f) {
            const float angle = std::atan2(look.x, look.z);
            pip.yaw += std::remainder(angle - pip.yaw, 2*pi) * std::min(1.f, dt*7.f);
        }
    }
    for (auto& d : state_.salvage) if (d.life > 0) d.life = std::max(0.f, d.life - dt);
    for (int i = 0; i < (partner.view ? 2 : 1); ++i) {
        auto& s = i ? *partner.view : snap;
        const auto& in = i ? partner.input : input;
        auto& f = state_.field[i];
        auto& gear = f.gear;
        f.use = f.signal = nullptr;
        f.hold = 0;
        f.used = f.hintOnly = false;
        f.noticeSeconds = std::max(0.f, f.noticeSeconds - dt);
        f.pulse = std::max(0.f, f.pulse - dt * 4);
        f.supplyRange = -1;
        f.refillWait = 0;
        if (s.dead || f.riding || state_.cinematic) continue;
        const Vec3 pos = s.player.position;
        const auto announce = [&](const char* line) {
            f.notice = line;
            f.noticeSeconds = 2.f;
            host.playSound(Sound::RadioChirp, .48f, false, {});
        };
        const auto visible = [&](Vec3 p) {
            return !world_.blocked(atHeight(pos, s.eyeHeight), atHeight(p, .62f));
        };
        const bool low = s.reserve <= 15 && s.clip <= 8;
        if (s.clip || s.reserve) drySince_[i] = 0;
        else if (!drySince_[i]) drySince_[i] = elapsed_;
        const auto& delta = agents_[0];
        const bool commanderHere = delta.used && delta.actor.visible && !delta.dead;
        const auto consider = [&](Vec3 p, double readyAt) {
            const float dist = planar(pos - p);
            const float wait = float(std::max(0., readyAt - elapsed_));
            if (f.supplyRange >= 0 && (wait > f.refillWait || (wait == f.refillWait && dist >= f.supplyRange))) return;
            f.supply = p;
            f.supplyRange = dist;
            f.refillWait = wait;
        };
        if (low && commanderHere) consider(delta.actor.position, resupplyReadyAt_[i]);
        const bool atDelta = low && commanderHere && elapsed_ >= resupplyReadyAt_[i] &&
            planar(pos - delta.actor.position) < 4.2f && visible(delta.actor.position);
        // Field cases and emergency reserves never consume the other seat's stock.
        const bool supplied = atDelta || (drySince_[i] && elapsed_ - drySince_[i] >= 7.);
        if (supplied) {
            host.refillSeat(i);
            f.supplyRange = -1;
            if (atDelta) resupplyReadyAt_[i] = elapsed_ + 26.;
            drySince_[i] = 0;
            announce(atDelta ? "DELTA-1 RESUPPLIED YOU" : "EMERGENCY RESERVE / RELOAD");
            if (atDelta) setRadio(Line::DeltaFreshMags, 1.8f, host, true, RadioChatter);
        }
        float best = 2.65f;
        FieldDrop* drop = nullptr;
        int atCase = -1;
        for (int k = 0; !supplied && k < state_.caseCount; ++k) {
            const auto at = state_.cases[k];
            const auto ready = caseReadyAt_[i][k];
            if (low) consider(at, ready);
            // A recharging case cannot hide another pickup or consume an interaction.
            if (elapsed_ >= ready && planarSquared(pos - at) < best * best && visible(at)) {
                best = planar(pos - at);
                atCase = k;
            }
        }
        for (auto& d : state_.salvage) {
            if (!d.life || (d.claims & (1 << i)) || (gear.owned && gear.charge == FieldGear::capacity)) continue;
            const float distance = planar(pos - d.position);
            if (distance < best && visible(d.position)) {
                drop = &d;
                best = distance;
            }
        }
        const float perchDistance = planarSquared(pos - pip.perch);
        const bool nearby = pip.visible && !pip.found && perchDistance < 10.f * 10.f;
        if (nearby && elapsed_ >= pipCallAt_ && !in.edge(Streak) && state_.encore == 0) {
            host.playSound(Sound::PipCall, .63f, true, atHeight(pip.perch, 1));
            pipCallAt_ = elapsed_ + (perchDistance < 25.f ? 2.4 : 4.5);
        }
        if (nearby && perchDistance < best * best && visible(pip.perch)) {
            static constexpr char helpPip[] = "HELP THE LOST HATCHLING";
            f.use = helpPip;
            if (in.edge(Streak)) {
                f.used = true;
                pip.found = true;
                pip.farewell = HatchlingView::launchSeconds;
                startEncore(pip.perch, host);
                for (auto& friendView : state_.field) {
                    if (friendView.use == helpPip) friendView.use = nullptr;
                    friendView.gear.owned = true;
                    friendView.gear.charge = FieldGear::capacity;
                    friendView.notice = "PIP FOUND / GRAVITY PULSE FULL";
                    friendView.noticeSeconds = 3.f;
                }
            }
        } else if (drop) {
            f.use = gear.owned ? "ABSORB ALIEN CHARGE" : "TAKE GRAVITY PULSE";
            if (in.edge(Streak)) {
                f.used = true;
                drop->claims |= uint8_t(1 << i);
                gear = {true, true, FieldGear::capacity};
                f.use = nullptr;
                announce("GRAVITY PULSE / SWAP TO STOW");
            }
        } else if (atCase >= 0) {
            f.use = "TAKE SUPPLIES";
            if (in.edge(Streak)) {
                f.used = true;
                host.refillSeat(i);
                caseReadyAt_[i][atCase] = elapsed_ + 12.;
                f.supplyRange = -1;
                drySince_[i] = 0;
                f.use = nullptr;
                announce("RESERVES RESTORED");
            }
        }
        if (gear.owned && in.edge(Right) && !in.edge(Streak)) gear.equipped = !gear.equipped;
        if (in.edge(Swap)) gear.equipped = false;
        if (!gear.equipped || !in.down(Fire) || in.down(Signal) || in.edge(Streak) || elapsed_ < pulseReadyAt_[i]) continue;
        pulseReadyAt_[i] = elapsed_ + .54;
        if (!gear.charge) {
            gear.equipped = false;
            announce("PULSE EMPTY / RECOVER ALIEN CHARGE");
            continue;
        }
        --gear.charge;
        f.pulse = 1;
        const Vec3 dir = forward(s.playerYaw, s.playerPitch);
        const Vec3 eye = atHeight(pos, s.eyeHeight);
        float reach = std::min(40.f, world_.ray(eye, dir, 40.f));
        int target = -1;
        for (size_t j = MissionSnapshot::firstAlien; j < agents_.size(); ++j) {
            auto& a = agents_[j];
            if (!a.used || a.dead || a.spawnFx > 0) continue;
            const Vec3 center = a.actor.position + Vec3{0, a.role == MissionRole::AlienDrone ? 0.f : 1.2f, 0};
            const float along = dot(center - eye, dir);
            if (along <= 0 || along >= reach || length(center - eye - dir * along) > 1.12f ||
                world_.blocked(eye, center)) continue;
            reach = along;
            target = int(j);
        }
        addTracer(eye + dir * .5f + Vec3{0, -.16f, 0}, eye + dir * reach, 0x4fff, TracerStyle::Scanner);
        host.playSound(Sound::PlasmaFire, .6f, true, eye);
        if (target >= 0) {
            auto& a = agents_[target];
            a.suspendedUntil = elapsed_ + 1.25;
            a.gunCharge = 0;
            damageAgent(target, 72.f, false, true, s, host);
        }
    }
}

void MissionController::updateGuidance(Vec3 position, const Snapshot* partner) {
    auto& m = state_;
    const auto stage = m.operation.stage;
    const char* purpose = nullptr;
    const char* hint = nullptr;
    if (m.chapter == MissionChapter::BriarHouse) {
        purpose = "GET THE MARSH FAMILY TO DUSTOFF BEFORE THE FLEET LANDS.";
        if (m.phase == MissionPhase::Rescue) {
            const int district = nextSector();
            if (district == ben) {
                purpose = "BEN NEEDS A CLEAR PATH FROM HIS TRUCK TO YOU.";
                hint = "EAST RIDGE / GET IN SIGHT OF BEN, THEN SIGNAL.";
            } else if (district == walt) {
                purpose = "WALT KNOWS A HIDDEN WAY TO THE CLEARING.";
                hint = "CROUCH NEAR WALT AND FOLLOW HIM PAST THE SCANNER.";
            } else {
                purpose = "NORA KNOWS WHY THE FLEET IS TRACKING THIS TOWN.";
                hint = "FOLLOW THE ROAD NORTH TO THE DISH.";
            }
        } else if (m.phase == MissionPhase::Uplink) purpose = "THE RECEIVER IS BROADCASTING THE FAMILY'S LOCATION.";
        else if (m.phase == MissionPhase::Boarding) hint = "SIGNAL ONCE THE FAMILY HAS A CLEAR ROUTE TO DUSTOFF.";
    } else if (m.chapter == MissionChapter::Timberline) {
        purpose = "EACH LANDING TEACHES US HOW TO IMITATE THE FLEET'S SIGNAL.";
        hint = "SPACE THE MARKS APART AND KEEP THE EMITTER CLEAR.";
        if (timberlineRetreat(m)) {
            purpose = "GET THE READINGS TO THE EXPO CENTER'S LONG-RANGE ARRAY.";
            hint = "FOLLOW THE RIDGE TO THE CABIN AND WAIT FOR DUSTOFF.";
        }
    } else if (scoutStage(stage)) {
        purpose = "BRING BACK THE SCOUT'S FLIGHT LOGS TO TRACE THE INVASION.";
        if (stage == OperationStage::ScoutTransfer) hint = "ROUTE THE CRATE, TAKE THE COUPLER, THEN HOLD AT THE CONSOLE.";
        if (stage == OperationStage::ScoutReclaim) purpose = "AUTO-RETURN IS TAKING THE SCOUT BACK TO THE FLEET.";
    } else if (m.expo.active) {
        switch (stage) {
        case OperationStage::ExpoPower:
            purpose = "OUR EMITTER REACHES ONE SCOUT. THE EXPO DISH CAN REACH THEM ALL.";
            hint = "TAKE A SIDE EXIT OR OPEN THE CRYSTAL WALL WITH ALIEN GEAR.";
            break;
        case OperationStage::ExpoTest:
            purpose = "WATCH THE BOARD COUNT SHIPS THAT ANSWER OUR CALL.";
            hint = "USE THE CONSOLE AT THE SOUTH END OF THE FIELD.";
            break;
        case OperationStage::ExpoDecode:
            purpose = "FIND THE LANDING SIGNAL IN TIMBERLINE'S READINGS.";
            hint = "MATCH THE GLOWING SEQUENCE ON THE PLANET MODEL.";
            break;
        default:
            purpose = "GUIDE THE FLEET BEYOND THE RIDGE. SAVE THE LANDING FIELD.";
            hint = "FACE THE RIDGE FROM THE OBSERVATORY. HOLD SIGNAL FOR FIVE SECONDS.";
            break;
        }
    }
    m.purpose = purpose;
    const Vec3 goal = m.phase == MissionPhase::Operation ? operationGoal_ : routeGoal_;
    const float distance = planar(position - goal);
    if (guidedPhase_ != m.phase || guidedStage_ != stage || !hintAt_ ||
        planar(goal - guidedGoal_) > 1.f || distance + 1.f < guidedDistance_ || m.cinematic || m.radioTimer > 0) {
        guidedPhase_ = m.phase;
        guidedStage_ = stage;
        guidedGoal_ = goal;
        guidedDistance_ = distance;
        hintAt_ = elapsed_ + 20.;
    }
    m.hint = elapsed_ >= hintAt_ ? hint : nullptr;
    if (!partner) return;
    auto& f = m.field[1];
    f.hasRoute = m.hasWaypoint && !operationGoalDirect_ && !m.cinematic;
    if (!f.hasRoute) { routePartnerAt_ = 0; return; }
    const Vec3 target = stage == OperationStage::ExpoPower ? (f.riding ? expo::bay : expo::breaker)
                        : m.phase == MissionPhase::Uplink ? uplinkPosition : goal;
    const Vec3 from = partner->player.position;
    const bool moved = planarSquared(from - partnerFrom_) > .8f * .8f;
    if (!routePartnerAt_ || planarSquared(target - partnerGoal_) > .25f || (moved && elapsed_ >= routePartnerAt_)) {
        partnerGoal_ = target;
        partnerFrom_ = from;
        routePartnerAt_ = elapsed_ + .4;
        partnerWaypoint_ = routeTo(from, target);
    }
    f.waypoint = partnerWaypoint_;
    f.route = planarSquared(f.waypoint - target) > .25f;
}

} // namespace fod::mission_detail
