#include "assets.hpp"
#include "briar_house.hpp"
#include "expo_data.hpp"
#include "game.hpp"
#include "game_data.hpp"
#include "light.hpp"
#include "npc_motion.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

using namespace fod;

void require(bool condition, const char* expression, int line) {
    if (condition) return;
    std::fprintf(stderr, "Duel test line %d: %s\n", line, expression);
    std::exit(1);
}

#define CHECK(condition) require(bool(condition), #condition, __LINE__)

void testLocalDuelDesktop(const Assets& assets, bool live, int width);
void testLocalCampaignDesktop(const Assets& assets);

namespace {
// The body is one closed surface through both hips, shoulders and fingers.
// Accessories (hair, shoes, armor etc.) can still have their own geometry.
void checkCharacterSkin(const Mesh& mesh, size_t leg, size_t other) {
    CHECK(leg < mesh.vertexCount() && other < mesh.vertexCount());
    std::vector<std::vector<uint32_t>> edges(mesh.vertexCount());
    for (const auto& t : mesh.triangles) {
        CHECK(std::max({t.a,t.b,t.c}) < mesh.vertexCount());
        edges[t.a].push_back(t.b);
        edges[t.b].push_back(t.c);
        edges[t.c].push_back(t.a);
    }
    std::vector<bool> seen(mesh.vertexCount());
    std::vector<size_t> connected{leg};
    seen[leg] = true;
    Bounds bounds{mesh.position(leg),mesh.position(leg)};
    for (size_t i = 0; i < connected.size(); ++i) {
        const size_t a = connected[i];
        bounds.include(mesh.position(a));
        for (const auto b : edges[a]) {
            // A missing reverse edge exposes an open seam. A duplicate
            // indicates two panels folded over the same edge.
            CHECK(b != a && std::count(edges[b].begin(),edges[b].end(),a) == 1);
            if (seen[b]) continue;
            seen[b] = true;
            connected.push_back(b);
        }
    }
    CHECK(seen[other]);
    CHECK(bounds.min.y < .1f && bounds.max.y > 1.40f);
    CHECK(bounds.min.x < -.24f && bounds.max.x > .24f);
}

void checkServiceTruck(const Assets& assets) {
    using namespace mission_detail::expo;
    const auto& body = assets.generatorTruck;
    const auto& wheel = assets.truckWheel;
    CHECK(!body.triangles.empty() && !wheel.triangles.empty());
    CHECK(!body.chunks.empty() && !wheel.chunks.empty());
    const auto& bounds = body.chunks.front().bounds;
    CHECK(bounds.min.z < -axleOffset && bounds.max.z > axleOffset);
    CHECK(bounds.min.x < -wheelOffset && bounds.max.x > wheelOffset);
    float radius = 0;
    for (const auto& v : wheel.vertices)
        radius = std::max(radius, std::hypot(v.position.y, v.position.z));
    CHECK(std::abs(radius - tireRadius) < .0001f);
    for (const auto* mesh : {&body,&wheel}) {
        for (const auto& t : mesh->triangles) {
            CHECK(std::max({t.a,t.b,t.c}) < mesh->vertexCount());
            CHECK(t.material < assets.materials.size());
        }
    }
}

void checkDesktopSky(const DesktopSky& sky) {
    constexpr int side = desktopSkyFaceSize;
    for (const auto& face : sky) CHECK(face.size() == side * side);
    // The cross product gives the same traversal direction on both faces,
    // including edges where one face's row is the other's reversed column.
    const auto edge = [](SkyAxes face, Vec3 neighbor, Vec3 along, int k) {
        const auto coordinate = [&](Vec3 axis) {
            const float toward = dot(axis, neighbor);
            if (toward != 0) return toward > 0 ? side - 1 : 0;
            return dot(axis, along) > 0 ? k : side - 1 - k;
        };
        return coordinate(face.vertical) * side + coordinate(face.right);
    };
    for (size_t i = 0; i < sky.size(); ++i) {
        for (size_t j = i + 1; j < sky.size(); ++j) {
            const auto a = skyAxes[i], b = skyAxes[j];
            if (dot(a.normal, b.normal) != 0) continue;
            const Vec3 along = cross(a.normal, b.normal);
            for (int k = 0; k < side; ++k)
                CHECK(sky[i][edge(a, b.normal, along, k)] == sky[j][edge(b, a.normal, along, k)]);
        }
    }
}

void checkEveningLight(const Assets& assets) {
    CHECK(assets.expo);
    SceneLight light;
    light.bake(assets, *assets.expo, true);
    CHECK(light.diffuse[90].b > light.diffuse[90].r);
    CHECK(light.diffuse[236].r > light.diffuse[236].b);
    // Look along the actual shadow-casting direction on the west (-X) face.
    constexpr int side = desktopSkyFaceSize;
    const SkyAxes west = skyAxes[3];
    const auto coord = [&](Vec3 axis) {
        const float u = dot(light.sun, axis) / dot(light.sun, west.normal);
        CHECK(u >= -1.f && u <= 1.f);
        return int((u + 1.f) * .5f * (side - 1) + .5f);
    };
    const uint32_t disk = assets.desktopDusk[3][coord(west.vertical) * side + coord(west.right)];
    CHECK((disk >> 16) > 240 && ((disk >> 8) & 255) > 205 && (disk & 255) > 155);
    const uint32_t zenith = assets.desktopDusk[4][(side / 2) * side + side / 2];
    CHECK((zenith & 255) > (zenith >> 16));
}

Input buttons(uint32_t held, uint32_t pressed = 0) {
    Input input;
    input.held = held;
    input.pressed = pressed;
    return input;
}

std::array<Fixture, 2> duelLine() {
    std::array<Fixture, 2> fixtures{};
    fixtures[0].player = {0, 0, -2};
    fixtures[1].player = {0, 0, 2};
    fixtures[0].yaw = 0;
    fixtures[1].yaw = pi;
    for (auto& fixture : fixtures) fixture.weapon = Weapon::Sniper;
    return fixtures;
}

int events(const Game& game, EventKind kind) {
    return int(std::count_if(game.events(), game.events() + game.eventCount(),
                             [kind](const Event& event) { return event.kind == kind; }));
}

void aimBoth(Game& game) {
    for (int i = 0; i < 45; ++i) game.stepLocalDuel({buttons(Aim), buttons(Aim)});
    CHECK(game.localView(0).ads == 1.f && game.localView(1).ads == 1.f);
}

void movementAndWeapons(const Assets& assets) {
    Game game(assets);
    game.startLocalDuel(1);
    const auto position = game.localView(0).player.position;
    const auto yaw = game.localView(1).playerYaw;
    Input move, look;
    move.moveY = .7f;
    look.lookX = .2f;
    game.stepLocalDuel({move, look});
    CHECK(length(game.localView(0).player.position - position) > .02f);
    CHECK(game.localView(1).playerYaw > yaw + .19f);
    CHECK(length(game.localView(0).player.position - game.localView(1).rival.position) == 0.f);
    game.stepLocalDuel({buttons(Fire, Fire), buttons(Aim)});
    CHECK(game.localView(0).clip == 29 && game.localView(1).clip == 30);
    CHECK(game.localView(0).muzzle == 1.f && game.localView(1).muzzle == 0.f);
    game.stepLocalDuel({buttons(Reload, Reload), buttons(Swap, Swap)});
    CHECK(game.localView(0).weaponState == WeaponState::Reload);
    for (int i = 0; i < 90; ++i) game.stepLocalDuel({});
    CHECK(game.localView(0).clip == 30 && game.localView(0).reserve == 89);
    CHECK(game.localView(1).weapon == Weapon::Sniper && game.localView(1).clip == 5);
    game.stepLocalDuel({Input{}, buttons(Swap, Swap)});
    for (int i = 0; i < 40; ++i) game.stepLocalDuel({});
    CHECK(game.localView(1).weapon == Weapon::Pistol && game.localView(1).clip == 12);

    const auto tick = game.state().tick;
    game.stepLocalDuel({Input{}, buttons(0, Pause)});
    CHECK(game.state().match == Match::Paused && game.localView(1).match == Match::Paused);
    CHECK(game.state().tick == tick);
    game.resumeLocalDuel();
    game.stepLocalDuel({buttons(Fire, Fire), buttons(Fire, Fire)});
    CHECK(game.localView(0).clip == 30 && game.localView(1).clip == 12);
    game.stepLocalDuel({});
    game.stepLocalDuel({buttons(Fire, Fire), buttons(Fire, Fire)});
    CHECK(game.localView(0).clip == 29 && game.localView(1).clip == 11);
}

void scoringAndTime(const Assets& assets) {
    Game game(assets);
    const auto fire = buttons(Aim | Fire, Fire);
    for (int winner = 0; winner < 2; ++winner) {
        auto frames = duelLine();
        frames[winner].playerScore = 9;
        game.startLocalDuel(2);
        game.setupLocalDuelFixture(frames);
        aimBoth(game);
        std::array<Input, 2> inputs{buttons(Aim), buttons(Aim)};
        inputs[winner] = fire;
        game.stepLocalDuel(inputs);
        CHECK(game.state().match == Match::Results);
        CHECK(game.localView(winner).playerScore == 10 && game.localView(1 - winner).rivalScore == 10);
        CHECK(!game.localView(winner).dead && game.localView(1 - winner).dead);
    }

    for (int score : {0, 9}) {
        auto frames = duelLine();
        frames[0].playerScore = frames[1].playerScore = score;
        game.startLocalDuel(3);
        game.setupLocalDuelFixture(frames);
        aimBoth(game);
        game.stepLocalDuel({fire, fire});
        CHECK(game.localView(0).dead && game.localView(1).dead);
        CHECK(game.localView(0).playerScore == score + 1 && game.localView(1).playerScore == score + 1);
        CHECK(events(game, EventKind::PlayerDeath) == 2);
        CHECK(game.localView(0).timeScale == 1 && game.localView(1).timeScale == 1);
        CHECK(game.state().match == (score == 9 ? Match::Results : Match::Playing));
        if (score == 9) {
            CHECK(events(game, EventKind::MatchEnd) == 1);
            CHECK(game.events()[game.eventCount() - 1].value == 0);
        } else {
            for (int i = 0; i < 205; ++i) game.stepLocalDuel({});
            CHECK(!game.localView(0).dead && !game.localView(1).dead);
            CHECK(length(game.localView(0).player.position + game.localView(1).player.position) < .01f);
            CHECK(length(game.localView(0).player.position - game.localView(1).player.position) > 30.f);
        }
    }

    game.startLocalDuel(4);
    game.setupLocalDuelFixture(duelLine());
    aimBoth(game);
    game.stepLocalDuel({fire, buttons(Aim)});
    CHECK(!game.localView(0).dead && game.localView(1).dead);
    const auto before = game.localView(0).player.position;
    Input move;
    move.moveY = 1;
    for (int i = 0; i < 205; ++i) game.stepLocalDuel({move, {}});
    CHECK(!game.localView(1).dead);
    CHECK(game.localView(0).player.position.z > before.z + 10);
    CHECK(length(game.localView(0).player.position - game.localView(1).player.position) > 3);
    CHECK(game.localView(1).player.health == 100);
    game.startLocalDuel(5);
    CHECK(game.localView(0).playerScore == 0 && game.localView(1).playerScore == 0);
    CHECK(game.localView(0).tick == 0 && game.localView(1).weapon == Weapon::Mp44);
}

void sharedGlass() {
    Assets assets;
    assets.glassHits = {1};
    assets.shotSurfaces = {{1, 0}, {2, 0}};
    assets.shotVertices = {{-2, 0, 0}, {2, 0, 0}, {2, 3, 0}, {-2, 0, 0}, {2, 3, 0}, {-2, 3, 0}};
    Game game(assets);
    game.startLocalDuel(6);
    game.setupLocalDuelFixture(duelLine());
    aimBoth(game);
    const auto fire = buttons(Aim | Fire, Fire);
    game.stepLocalDuel({fire, fire});
    CHECK(game.localView(0).brokenGlass == 1 && game.localView(1).brokenGlass == 1);
    CHECK(events(game, EventKind::GlassBreak) == 1);
    CHECK(events(game, EventKind::PlayerHit) == 0);
    for (int i = 0; i < 130; ++i) game.stepLocalDuel({buttons(Aim), buttons(Aim)});
    game.stepLocalDuel({fire, fire});
    CHECK(game.localView(0).playerScore == 1 && game.localView(1).playerScore == 1);
    game.startLocalDuel(7);
    CHECK(game.localView(0).brokenGlass == 0 && game.localView(1).brokenGlass == 0);
}

void completeMatch(const Assets& assets) {
    Game game(assets);
    game.startLocalDuel(8);
    game.setupLocalDuelFixture(duelLine());
    constexpr int sniper = int(Weapon::Sniper);
    const auto sensitivity = game_data::aim[sniper][game_data::aimLast[sniper]].sensitivity;
    aimBoth(game);
    for (int point = 1; point <= 10; ++point) {
        const auto& shooter = game.localView(0);
        const auto& target = game.localView(1);
        const Vec3 difference = target.player.position + Vec3{0, 1.5f, 0} - shooter.camera.position;
        const float yaw = std::atan2(difference.x, difference.z);
        const float pitch = -std::atan2(difference.y, std::hypot(difference.x, difference.z));
        Input shot = buttons(Aim | Fire, Fire);
        shot.lookX = float(std::remainder(yaw - shooter.playerYaw, 2 * pi) / sensitivity);
        shot.lookY = float((pitch - shooter.playerPitch) / sensitivity);
        CHECK(shooter.ads == 1.f && !target.dead);
        game.stepLocalDuel({shot, Input{}});
        CHECK(game.localView(0).playerScore == point && game.localView(1).dead);
        CHECK(game.state().match == (point == 10 ? Match::Results : Match::Playing));
        for (int tick = 0; point < 10 && tick < 275; ++tick) {
            game.stepLocalDuel({buttons(Aim), Input{}});
        }
    }
}
} // namespace

int main(int argc, char** argv) {
    CHECK(argc == 2 || ((argc == 3 || argc == 4) && std::strcmp(argv[2], "--live") == 0));
    const int width = argc == 4 ? std::atoi(argv[3]) : 640;
    CHECK(width == 400 || width == 640 || width == 800);
    Assets assets;
    std::string error;
    if (!assets.load(argv[1], error)) {
        std::fprintf(stderr, "%s\n", error.c_str());
        return 1;
    }
    const Assets emptyMap;
    movementAndWeapons(emptyMap);
    scoringAndTime(emptyMap);
    completeMatch(emptyMap);
    sharedGlass();
    testLocalDuelDesktop(assets, argc >= 3, width);
    if (argc == 2) {
        buildBriarHouse(assets, BriarHouseMode::Invasion);
        checkServiceTruck(assets);
        const size_t compactTruck = assets.generatorTruck.vertexCount();
        const size_t compactTrooper = assets.alienTrooper.vertexCount();
        const size_t compactEnforcer = assets.alienEnforcer.vertexCount();
        CHECK(assets.hatchling.vertexCount() && assets.planetBall.vertexCount());
        const auto compactMaterials = assets.materials.size(), compactTextures = assets.textures.size();
        const auto compactSounds = assets.audio.size();
        buildBriarHouse(assets, BriarHouseMode::Invasion, CampaignArt::Desktop);
        CHECK(!assets.desktopScout.triangles.empty());
        CHECK(!assets.desktopAttackDrone.triangles.empty() && !assets.desktopJammer.triangles.empty());
        checkDesktopSky(assets.desktopDusk);
        checkDesktopSky(assets.desktopTimberlineSky);
        checkEveningLight(assets);
        checkServiceTruck(assets);
        CHECK(assets.generatorTruck.vertexCount() > compactTruck);
        CHECK(assets.alienTrooper.vertexCount() > compactTrooper);
        CHECK(assets.alienEnforcer.vertexCount() > compactEnforcer);
        CHECK(assets.alienEnforcer.vertexCount() > assets.alienTrooper.vertexCount());
        CHECK(assets.alienGuardArmFirst + assets.alienGuardArm.size() <= assets.alienEnforcer.vertexCount());
        for (const bool heavy : {false, true}) {
            const Mesh& body = heavy ? assets.alienEnforcer : assets.alienTrooper;
            const auto& frames = heavy ? assets.alienEnforcerPoses : assets.alienTrooperPoses;
            const auto legs = assets.alienLegs[heavy ? 1 : 0];
            CHECK(legs.count && legs.end() <= body.vertexCount());
            checkCharacterSkin(body, legs.first, heavy ? assets.alienGuardArmFirst : 0);
            CHECK(frames.size() == alienTotalPoses);
            for (const auto& pose : frames) {
                CHECK(pose.vertexCount() == body.vertexCount());
                for (const auto& v : pose.posePositions)
                    CHECK(std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z));
            }
        }
        for (const auto* mesh : {&assets.planetBall, &assets.hatchling, &assets.alienTrooper, &assets.alienEnforcer}) {
            CHECK(!mesh->triangles.empty());
            for (const auto& t : mesh->triangles) {
                CHECK(std::max({t.a, t.b, t.c}) < mesh->vertexCount());
                CHECK(t.material < assets.materials.size());
            }
        }
        for (size_t i = 0; i < assets.campaignPeople.size(); ++i) {
            const auto& person = assets.campaignPeople[i];
            const auto role = CampaignHuman(i);
            CHECK(!person.body.triangles.empty());
            CHECK(person.poses.size() == (role < CampaignHuman::Delta ? campaignPoseCount
                                       : role == CampaignHuman::Delta ? campaignAim + 1 : campaignCover));
            for (const auto& pose : person.poses) {
                CHECK(pose.posePositions.size() == person.body.vertexCount());
                for (const auto& p : pose.posePositions)
                    CHECK(std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z));
            }
            checkCharacterSkin(person.body, person.regions[size_t(CampaignPart::LeftLeg)].first,
                               person.regions[size_t(CampaignPart::RightLeg)].first);
            size_t previousEnd = 0;
            for (const auto part : {CampaignPart::LeftLeg, CampaignPart::RightLeg, CampaignPart::Head}) {
                const auto region = person.regions[size_t(part)];
                CHECK(region.count > 0 && region.first >= previousEnd && region.end() <= person.body.vertexCount());
                previousEnd = region.end();
            }
        }
        for (const float run : {0.f, 1.f}) {
            const auto foot = gaitFoot(.12f, run), next = gaitFoot(.22f, run), swing = gaitFoot(.81f, run);
            CHECK(foot.lift == 0.f && next.lift == 0.f && swing.lift > 0.f);
            CHECK(std::abs((foot.z - next.z) - .10f * gaitDistance(run)) < .0001f);
            CHECK(std::abs(gaitFoot(1.12f, run).z - foot.z) < .0001f);
        }
        testLocalCampaignDesktop(assets);
        buildBriarHouse(assets, BriarHouseMode::Invasion);
        CHECK(!assets.hasDesktopCampaignArt() && assets.desktopDusk.front().empty() && assets.desktopScout.triangles.empty());
        CHECK(assets.materials.size() == compactMaterials && assets.textures.size() == compactTextures &&
              assets.audio.size() == compactSounds);
    }
}
