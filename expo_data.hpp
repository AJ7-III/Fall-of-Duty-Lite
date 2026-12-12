#pragma once

#include "types.hpp"

namespace fod::mission_detail::expo {

// World-space landmarks shared by the builder, simulation, HUD and approach cameras.
inline constexpr Vec3 entryHall{0, 0, -28}, wall{0, 0, -12}, breaker{0, 0, -7}, booth{0, 0, -1};
inline constexpr Vec3 hallCase{-2, 0, -26}, fieldCase{7, 0, 11}, pulse{0, 0, -24};
inline constexpr Vec3 costumes{4, 0, -25}, pa{-5, 0, -17};
inline constexpr Vec3 garage{-19, 0, -23}, bay{-19, 0, 7}, exhibit{15, 0, -5};
inline constexpr Vec3 observatory{15, 0, 13}, dish{15, 0, 20}, board{0, 6, 26};
inline constexpr Vec3 overlook{6, 0, 26}, retrieval{6, 0, 31};
inline constexpr Vec3 field{0, 0, 12}, fair{26, 0, 22}, ridge{-26, 0, 33};
inline constexpr Vec3 fieldApproach[]{{32, 42, -49}, {-10, 32, -38}, {-26, 22, -14}, {-14, 14, 5}, {0, 5, 12}};
inline constexpr Vec3 fairApproach[]{{32, 42, -49}, {-10, 32, -38}, {6, 22, -16}, {21, 14, 2}, {26, 5, 22}};
inline constexpr Vec3 lamps[]{{-12, 10, 2}, {12, 10, 2}, {-12, 10, 23}, {12, 10, 23}};
inline constexpr float tireRadius = .46f, axleOffset = 1.46f, wheelOffset = .93f;
inline constexpr float gateWidth = 2.45f;
inline constexpr float ballRadius = .56f, sideline = 8.f, endLine = 11.f, goalHalfWidth = 2.75f;
inline constexpr Vec3 kickoff{-3, ballRadius + .03f, field.z};

// Seconds remaining in the optional disguise scene. Both cameras follow the same clock.
namespace disguise {
inline constexpr float duration = 14.f, arrival = 11.f, detected = 10.f, protest = 7.f, reveal = 3.8f;
inline constexpr Vec3 scanner{costumes.x, 3, costumes.z + 5};
}
} // namespace fod::mission_detail::expo
