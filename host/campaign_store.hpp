#pragma once

#include "app.hpp"

#include <SDL_filesystem.h>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <utility>

namespace fod::desktop {

inline std::filesystem::path userFilePath(const char* filename) {
    char* dir = SDL_GetPrefPath("Fall of Duty", "Fall of Duty Lite");
    if (!dir) return {};
    auto path = std::filesystem::u8path(dir);
    SDL_free(dir);
    return path / filename;
}

inline std::filesystem::path campaignPath() { return userFilePath("campaign-v1.sav"); }
inline std::filesystem::path preferencesPath() { return userFilePath("preferences-v1.sav"); }

template<class Record>
inline bool readRecord(const std::filesystem::path& path, Record& record) {
    std::ifstream file(path, std::ios::binary);
    return file.read(reinterpret_cast<char*>(&record), sizeof(record)) &&
           file.peek() == std::ifstream::traits_type::eof() && !file.bad();
}

template<class Record>
inline bool replaceRecord(const std::filesystem::path& path, const Record& record) {
    if (path.empty()) return false;
    std::error_code error;
    auto temporary = path;
    temporary += "." + std::to_string(std::random_device{}()) + ".tmp";
#ifdef _WIN32
    auto* file = _wfopen(temporary.c_str(), L"wbx");
#else
    auto* file = std::fopen(temporary.c_str(), "wbx");
#endif
    if (!file) return false;
    const bool wrote = std::fwrite(&record, sizeof(record), 1, file) == 1;
    const bool closed = std::fclose(file) == 0;
    if (wrote && closed) {
        std::filesystem::rename(temporary, path, error);
        if (!error) return true;
    }
    std::filesystem::remove(temporary, error);
    return false;
}

inline CampaignProgress readCampaign(const std::filesystem::path& path) {
    CampaignProgress progress{};
    return readRecord(path, progress) && progress.available() ? progress : CampaignProgress{};
}

inline bool storeCampaign(const std::filesystem::path& path, const CampaignProgress& progress) {
    if (path.empty()) return false;
    if (progress.next == MissionChapter::BriarHouse) {
        std::error_code error;
        std::filesystem::remove(path, error);
        return !error;
    }
    return progress.available() && replaceRecord(path, progress);
}

inline bool writeCampaign(const CampaignProgress& progress) {
    return storeCampaign(campaignPath(), progress);
}

struct DesktopPreferences {
#ifdef __APPLE__
    uint16_t soloWidth = desktopHdWidth;
#else
    uint16_t soloWidth = 400;
#endif
    uint16_t splitWidth = 640;
    uint8_t volume = 70, voices = 1;
    std::array<char, 17> callsign = MenuState{}.callsign;
    uint8_t version = 1;

    bool valid() const {
        return version == 1 && volume <= 100 && voices <= 1 && callsign.back() == '\0' &&
               std::all_of(callsign.begin(), std::find(callsign.begin(), callsign.end(), '\0'), [](char ch) {
                   return (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') ||
                          ch == ' ' || ch == '-' || ch == '_';
               }) &&
               std::find(desktopRenderWidths.begin(), desktopRenderWidths.end(), soloWidth) != desktopRenderWidths.end() &&
               std::find(splitRenderWidths.begin(), splitRenderWidths.end(), splitWidth) != splitRenderWidths.end();
    }
    bool operator==(const DesktopPreferences& other) const {
        return soloWidth == other.soloWidth && splitWidth == other.splitWidth && volume == other.volume &&
               voices == other.voices && callsign == other.callsign;
    }
};
static_assert(sizeof(DesktopPreferences) == 24);

inline DesktopPreferences readPreferences(const std::filesystem::path& path) {
    DesktopPreferences prefs;
    return readRecord(path, prefs) && prefs.valid() ? prefs : DesktopPreferences{};
}

class DesktopPreferenceWriter {
public:
    DesktopPreferenceWriter(std::filesystem::path path, const MenuState& menu)
        : path_(std::move(path)), saved_(fromMenu(menu)) {}

    void finishEdit(const MenuState& menu, bool wasEditingCallsign) {
        if (menu.screen != MenuScreen::Settings || (wasEditingCallsign && !menu.editing)) save(menu);
    }

    bool save(const MenuState& menu) {
        const auto current = fromMenu(menu);
        if (current == saved_) return true;

        // Only save choices changed in this session. CLI overrides and other sessions' choices stay intact.
        auto next = readPreferences(path_);
        const auto previous = next;
        if (current.volume != saved_.volume) next.volume = current.volume;
        if (current.voices != saved_.voices) next.voices = current.voices;
        if (current.callsign != saved_.callsign) next.callsign = current.callsign;
        if (current.soloWidth != saved_.soloWidth) next.soloWidth = current.soloWidth;
        if (current.splitWidth != saved_.splitWidth) next.splitWidth = current.splitWidth;
        if (!(previous == next) && (!next.valid() || !replaceRecord(path_, next))) {
            std::fputs("Could not save desktop preferences.\n", stderr);
            return false;
        }
        saved_ = current;
        return true;
    }

private:
    static DesktopPreferences fromMenu(const MenuState& menu) {
        DesktopPreferences prefs;
        if (menu.desktopRenderWidth) prefs.soloWidth = uint16_t(menu.desktopRenderWidth);
        if (menu.splitRenderWidth) prefs.splitWidth = uint16_t(menu.splitRenderWidth);
        prefs.volume = uint8_t(menu.volume);
        prefs.voices = menu.voice;
        prefs.callsign = menu.callsign;
        return prefs;
    }

    std::filesystem::path path_;
    DesktopPreferences saved_;
};

} // namespace fod::desktop
