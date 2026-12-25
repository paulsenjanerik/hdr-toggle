#include "hdr.h"

#include <algorithm>

namespace {

template <typename T>
T MakeRequest(int type, LUID adapterId, UINT32 id) {
    T request{};
    request.header.type = static_cast<DISPLAYCONFIG_DEVICE_INFO_TYPE>(type);
    request.header.size = sizeof(T);
    request.header.adapterId = adapterId;
    request.header.id = id;
    return request;
}

void ReadHdrState(Display& display) {
    // Windows 11 24H2 separated HDR from wide color gamut. On those versions the older query also
    // reports "enabled" for an SDR display that uses automatic color management, so ask the new
    // one first.
    auto info2 = MakeRequest<DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO_2>(
        DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO_2, display.adapterId, display.targetId);
    if (DisplayConfigGetDeviceInfo(&info2.header) == ERROR_SUCCESS) {
        display.hasHdrStateApi = true;
        display.hdrSupported = info2.highDynamicRangeSupported;
        display.hdrOn = info2.highDynamicRangeUserEnabled;
        return;
    }

    auto info = MakeRequest<DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO>(
        DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO, display.adapterId, display.targetId);
    if (DisplayConfigGetDeviceInfo(&info.header) == ERROR_SUCCESS) {
        // wideColorEnforced means the display runs in wide color gamut mode, not HDR.
        display.hdrSupported = info.advancedColorSupported && !info.advancedColorForceDisabled;
        display.hdrOn = info.advancedColorEnabled && !info.wideColorEnforced;
    }
}

void ReadName(Display& display) {
    auto target = MakeRequest<DISPLAYCONFIG_TARGET_DEVICE_NAME>(
        DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME, display.adapterId, display.targetId);
    if (DisplayConfigGetDeviceInfo(&target.header) != ERROR_SUCCESS) return;

    display.id = target.monitorDevicePath;
    display.name = target.monitorFriendlyDeviceName;
    if (display.name.empty()) {
        const auto technology = target.outputTechnology;
        const bool internal = technology == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_INTERNAL ||
                              technology == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_DISPLAYPORT_EMBEDDED ||
                              technology == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_UDI_EMBEDDED ||
                              technology == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_LVDS;
        display.name = internal ? L"Built-in display" : L"Unknown display";
    }
}

// Two monitors of the same model would otherwise be impossible to tell apart in the list.
void NumberDuplicateNames(std::vector<Display>& displays) {
    std::vector<std::wstring> names;
    for (const auto& display : displays) names.push_back(display.name);
    for (size_t i = 0; i < displays.size(); ++i) {
        if (std::count(names.begin(), names.end(), names[i]) < 2) continue;
        const auto number = std::count(names.begin(), names.begin() + i, names[i]) + 1;
        displays[i].name += L" (" + std::to_wstring(number) + L")";
    }
}

}  // namespace

std::vector<Display> EnumerateDisplays() {
    std::vector<DISPLAYCONFIG_PATH_INFO> paths;
    std::vector<DISPLAYCONFIG_MODE_INFO> modes;

    // The configuration can change between the two calls, in which case the buffers are too small.
    LONG result = ERROR_INSUFFICIENT_BUFFER;
    while (result == ERROR_INSUFFICIENT_BUFFER) {
        UINT32 pathCount = 0;
        UINT32 modeCount = 0;
        if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &pathCount, &modeCount) !=
            ERROR_SUCCESS) {
            return {};
        }
        paths.resize(pathCount);
        modes.resize(modeCount);
        result = QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &pathCount, paths.data(), &modeCount,
                                    modes.data(), nullptr);
        if (result == ERROR_SUCCESS) {
            paths.resize(pathCount);
            modes.resize(modeCount);
        }
    }
    if (result != ERROR_SUCCESS) return {};

    std::vector<Display> displays;
    for (const auto& path : paths) {
        Display display;
        display.adapterId = path.targetInfo.adapterId;
        display.targetId = path.targetInfo.id;
        ReadName(display);
        ReadHdrState(display);
        const UINT32 mode = path.sourceInfo.modeInfoIdx;
        if (mode < modes.size() && modes[mode].infoType == DISPLAYCONFIG_MODE_INFO_TYPE_SOURCE) {
            display.width = modes[mode].sourceMode.width;
            display.height = modes[mode].sourceMode.height;
        }
        displays.push_back(std::move(display));
    }
    NumberDuplicateNames(displays);
    return displays;
}

LONG SetHdr(const Display& display, bool on) {
    if (display.hasHdrStateApi) {
        auto request = MakeRequest<DISPLAYCONFIG_SET_HDR_STATE>(
            DISPLAYCONFIG_DEVICE_INFO_SET_HDR_STATE, display.adapterId, display.targetId);
        request.enableHdr = on;
        return DisplayConfigSetDeviceInfo(&request.header);
    }
    auto request = MakeRequest<DISPLAYCONFIG_SET_ADVANCED_COLOR_STATE>(
        DISPLAYCONFIG_DEVICE_INFO_SET_ADVANCED_COLOR_STATE, display.adapterId, display.targetId);
    request.enableAdvancedColor = on;
    return DisplayConfigSetDeviceInfo(&request.header);
}

std::vector<Display> SelectTargets(const std::vector<Display>& displays, bool all,
                                   const std::vector<std::wstring>& selectedIds) {
    std::vector<Display> targets;
    for (const auto& display : displays) {
        if (!display.hdrSupported) continue;
        if (all || std::find(selectedIds.begin(), selectedIds.end(), display.id) !=
                       selectedIds.end()) {
            targets.push_back(display);
        }
    }
    return targets;
}

bool DesiredState(const std::vector<Display>& targets, HdrAction action) {
    if (action != HdrAction::Toggle) return action == HdrAction::On;
    return !std::all_of(targets.begin(), targets.end(), [](const Display& d) { return d.hdrOn; });
}
