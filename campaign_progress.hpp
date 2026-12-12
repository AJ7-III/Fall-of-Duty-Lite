#pragma once

#include <cstdint>

namespace fod {

enum class MissionChapter : uint8_t { BriarHouse, Timberline, Array };

// The v2 flags occupy the v1 reserved byte. Keep the record the same size on SD and NVS.
constexpr uint8_t benAboard = 4, waltAboard = 8;
struct CampaignProgress {
    uint8_t version = 1;
    MissionChapter next = MissionChapter::BriarHouse;
    uint8_t difficulty = 5, saved = 0, boarded = 0, noraStayed = 0, coOp = 0, reserved = 0;
    float seconds = 0;

    bool available() const {
        const int known = int(bool(reserved & benAboard)) + int(bool(reserved & waltAboard));
        const bool flags = version == 1 ? reserved == 0 :
            version == 2 && reserved < 16 && (!known || known == boarded) && (coOp || !(reserved & 2));
        return flags && (next == MissionChapter::Timberline || next == MissionChapter::Array) &&
               difficulty >= 1 && difficulty <= 10 && saved <= 3 && boarded <= 2 && noraStayed <= 1 &&
               saved == boarded + noraStayed && coOp <= 1 && seconds >= 0 && seconds < 1.0e9f;
    }
};
static_assert(sizeof(CampaignProgress) == 12);

} // namespace fod
