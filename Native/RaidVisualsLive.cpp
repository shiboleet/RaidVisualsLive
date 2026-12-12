// RaidVisualsLive
// Copyright (C) 2026 Kitane
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU General Public License as published by the Free
// Software Foundation, either version 3 of the License, or (at your option)
// any later version.
//
// This program is distributed in the hope that it will be useful, but WITHOUT
// ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
// FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
// more details.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cstdint>
#include <cstring>
#include <cstdio>

namespace {

constexpr uintptr_t kImageBase = 0x00400000;
constexpr uintptr_t kLoadScriptFunctions = 0x00490250;
constexpr uintptr_t kRegisterLuaFunction = 0x00704120;
constexpr uintptr_t kLuaIsNumber = 0x006F34D0;
constexpr uintptr_t kLuaToNumber = 0x006F3620;
constexpr uintptr_t kLuaToBoolean = 0x006F3660;
constexpr uintptr_t kLuaPushNumber = 0x006F3810;
constexpr uintptr_t kLuaPushBoolean = 0x006F39F0;
constexpr uintptr_t kEnumVisibleObjects = 0x00468380;
constexpr uintptr_t kResolveObject = 0x00468460;
constexpr uintptr_t kUnitReaction = 0x006061E0;
constexpr uintptr_t kPlayUnitVisualKit = 0x0060EDF0;
constexpr uintptr_t kDynamicLoaded = 0x005D52F0;
constexpr uintptr_t kDynamicVtable = 0x0080AA80;
constexpr uintptr_t kM2SetVisible = 0x00710C50;
constexpr uintptr_t kM2SetAlpha = 0x00710CB0;
constexpr uintptr_t kLocalPlayerManager = 0x00B41414;
constexpr uintptr_t kObjectFieldsOffset = 0x110;
constexpr uintptr_t kObjectDataOffset = 0x08;
constexpr uintptr_t kLocalPlayerGuidOffset = 0xC0;
constexpr uint32_t kDynamicObjectMask = 0x40;
constexpr uint32_t kUnitOrPlayerMask = 0x18;

using LuaFunction = int(__fastcall *)(void *state);
using LoadScriptFunctions_t = void(__fastcall *)();
using RegisterLuaFunction_t = void(__fastcall *)(const char *name, LuaFunction function);
using LuaIsNumber_t = bool(__fastcall *)(void *state, int index);
using LuaToNumber_t = double(__fastcall *)(void *state, int index);
using LuaToBoolean_t = bool(__fastcall *)(void *state, int index);
using LuaPushNumber_t = void(__fastcall *)(void *state, double value);
using LuaPushBoolean_t = void(__fastcall *)(void *state, int value);
using EnumVisibleObjects_t = int(__fastcall *)(void *callback, void *context);
using ResolveObject_t =
    void *(__fastcall *)(int typeMask, const char *debugName, uint32_t low, uint32_t high,
                         int priority);
using UnitReaction_t = int(__thiscall *)(void *unit, void *other);
using PlayUnitVisualKit_t = void(__fastcall *)(void *unit, void *unusedEdx, const uint8_t *spell,
                                               const uint8_t *kit, uint32_t kind,
                                               uint32_t oneShot);
using DynamicLoaded_t = void(__thiscall *)(void *object, void *model);
using ModelSetVisible_t = void(__thiscall *)(void *model, int visible);
using ModelSetAlpha_t = void(__thiscall *)(void *model, float alpha);

struct Signature {
    uintptr_t address;
    const uint8_t *bytes;
    size_t length;
};

#define DECLARE_SIGNATURE(name, ...) static const uint8_t name[] = {__VA_ARGS__}
#define SIGNATURE(address, name) {address, name, sizeof(name)}

DECLARE_SIGNATURE(kSigRegisterFunction, 0x56, 0x57, 0x8B, 0xF9, 0xE8, 0xA7, 0xFF, 0xFF, 0xFF,
                  0x8B, 0xF0, 0x6A, 0x00, 0x8B, 0xCE, 0xE8);
DECLARE_SIGNATURE(kSigLuaIsNumber, 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0xE8, 0x35, 0xFF, 0xFF,
                  0xFF, 0x85, 0xC0, 0x74, 0x1C, 0x83);
DECLARE_SIGNATURE(kSigLuaToNumber, 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0xE8, 0xE5, 0xFD, 0xFF,
                  0xFF, 0x85, 0xC0, 0x74, 0x1A, 0x83);
DECLARE_SIGNATURE(kSigLuaToBoolean, 0xE8, 0xAB, 0xFD, 0xFF, 0xFF, 0x85, 0xC0, 0x74, 0x18, 0x8B,
                  0x08, 0x85, 0xC9, 0x74, 0x12, 0x83);
DECLARE_SIGNATURE(kSigLuaPushNumber, 0x55, 0x8B, 0xEC, 0x8B, 0x41, 0x08, 0xC7, 0x00, 0x03, 0x00,
                  0x00, 0x00, 0x8B, 0x15, 0xC0, 0xEA);
DECLARE_SIGNATURE(kSigLuaPushBoolean, 0x8B, 0x41, 0x08, 0xC7, 0x00, 0x01, 0x00, 0x00, 0x00, 0x56,
                  0x8B, 0xF2, 0x8B, 0x15, 0xC0, 0xEA);
DECLARE_SIGNATURE(kSigEnumVisible, 0xA1, 0x14, 0x14, 0xB4, 0x00, 0x53, 0x8B, 0x98, 0xAC, 0x00,
                  0x00, 0x00, 0xF6, 0xC3, 0x01, 0x56);
DECLARE_SIGNATURE(kSigResolveObject, 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x0C, 0x56, 0x8B, 0xF1, 0x8B,
                  0x4D, 0x08, 0x50, 0x51, 0xE8, 0xFD);
DECLARE_SIGNATURE(kSigDynamicLoaded, 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0x8B, 0x45, 0x08, 0x56,
                  0x50, 0x8B, 0xF1, 0xE8, 0xAE, 0xFE);
DECLARE_SIGNATURE(kSigUnitReaction, 0x53, 0x8B, 0xDC, 0x83, 0xEC, 0x08, 0x83, 0xE4, 0xF8, 0x83,
                  0xC4, 0x04, 0x55, 0x8B, 0x6B, 0x04);
DECLARE_SIGNATURE(kSigPlayUnitVisualKit, 0x53, 0x8B, 0xDC, 0x83, 0xEC, 0x08, 0x83, 0xE4, 0xF8,
                  0x83, 0xC4, 0x04, 0x55, 0x8B, 0x6B);
DECLARE_SIGNATURE(kSigSetVisible, 0x55, 0x8B, 0xEC, 0x8B, 0x81, 0xCC, 0x01, 0x00, 0x00, 0x85,
                  0xC0, 0x74, 0x0D, 0x8B, 0x45, 0x08);
DECLARE_SIGNATURE(kSigSetAlpha, 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08, 0x89, 0x81, 0x80, 0x01, 0x00,
                  0x00, 0x5D, 0xC2, 0x04, 0x00);

static const Signature kSignatures[] = {
    SIGNATURE(kRegisterLuaFunction, kSigRegisterFunction),
    SIGNATURE(kLuaIsNumber, kSigLuaIsNumber),
    SIGNATURE(kLuaToNumber, kSigLuaToNumber),
    SIGNATURE(kLuaToBoolean, kSigLuaToBoolean),
    SIGNATURE(kLuaPushNumber, kSigLuaPushNumber),
    SIGNATURE(kLuaPushBoolean, kSigLuaPushBoolean),
    SIGNATURE(kEnumVisibleObjects, kSigEnumVisible),
    SIGNATURE(kResolveObject, kSigResolveObject),
    SIGNATURE(kDynamicLoaded, kSigDynamicLoaded),
    SIGNATURE(kUnitReaction, kSigUnitReaction),
    SIGNATURE(kPlayUnitVisualKit, kSigPlayUnitVisualKit),
    SIGNATURE(kM2SetVisible, kSigSetVisible),
    SIGNATURE(kM2SetAlpha, kSigSetAlpha),
};

static bool g_friendlyEnabled = true;
static bool g_enemyEnabled = true;
static float g_opacity = 1.0f;
static bool g_installed = false;
static uint32_t g_lastRefreshApplied = 0;
static uint32_t g_lastRefreshHidden = 0;
static uint32_t g_lastRefreshUnknown = 0;
static uint64_t g_lastSelfHiddenGuid = 0;
static uint64_t g_lastUnknownGuid = 0;
static uint8_t *g_detourTarget = nullptr;
static uint8_t *g_trampoline = nullptr;
static uint8_t g_detourOriginal[16]{};
static size_t g_detourLength = 0;
static LoadScriptFunctions_t g_loadScriptFunctionsOriginal = nullptr;
static uint8_t *g_kitDetourTarget = nullptr;
static uint8_t *g_kitTrampoline = nullptr;
static PlayUnitVisualKit_t g_playUnitVisualKitOriginal = nullptr;
static HMODULE g_module = nullptr;

struct ClassificationCache {
    uint64_t objectGuid;
    uint64_t casterGuid;
    uint32_t spellId;
    bool friendly;
    bool valid;
};

static ClassificationCache g_cache[128]{};
static size_t g_cacheNext = 0;

void Log(const char *message) {
    if (g_module == nullptr)
        return;
    char dllPath[MAX_PATH]{};
    if (GetModuleFileNameA(g_module, dllPath, MAX_PATH) == 0)
        return;
    char *slash = std::strrchr(dllPath, '\\');
    if (slash == nullptr)
        return;
    *slash = '\0';
    strcat_s(dllPath, "\\Logs\\RaidVisualsLive.log");
    HANDLE file = CreateFileA(dllPath, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return;
    SYSTEMTIME time{};
    GetLocalTime(&time);
    char line[512]{};
    const int length = std::snprintf(line, sizeof(line), "%04u-%02u-%02u %02u:%02u:%02u %s\r\n",
                                     time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute,
                                     time.wSecond, message);
    if (length > 0) {
        DWORD written = 0;
        WriteFile(file, line, static_cast<DWORD>(length), &written, nullptr);
    }
    CloseHandle(file);
}

bool MatchesSignatures() {
    for (const Signature &signature : kSignatures) {
        if (std::memcmp(reinterpret_cast<const void *>(signature.address), signature.bytes,
                        signature.length) != 0)
            return false;
    }
    const uintptr_t *slot = reinterpret_cast<const uintptr_t *>(kDynamicVtable);
    return slot[10] == 0x005D5890 && slot[13] == kDynamicLoaded;
}

void PushNumber(void *state, double value) {
    reinterpret_cast<LuaPushNumber_t>(kLuaPushNumber)(state, value);
}

void PushBoolean(void *state, bool value) {
    reinterpret_cast<LuaPushBoolean_t>(kLuaPushBoolean)(state, value ? 1 : 0);
}

void *ObjectFields(void *object) {
    return object != nullptr ? *reinterpret_cast<void **>(static_cast<uint8_t *>(object) +
                                                        kObjectFieldsOffset)
                            : nullptr;
}

uint64_t ObjectGuid(void *object) {
    const uint8_t *data = object != nullptr
                              ? *reinterpret_cast<const uint8_t **>(
                                    static_cast<uint8_t *>(object) + kObjectDataOffset)
                              : nullptr;
    return data != nullptr ? *reinterpret_cast<const uint64_t *>(data) : 0;
}

void *Resolve(uint32_t mask, uint64_t guid) {
    return reinterpret_cast<ResolveObject_t>(kResolveObject)(
        static_cast<int>(mask), nullptr, static_cast<uint32_t>(guid),
        static_cast<uint32_t>(guid >> 32), 0x172);
}

void *LocalPlayer() {
    const void *manager = *reinterpret_cast<void *const *>(kLocalPlayerManager);
    if (manager == nullptr)
        return nullptr;
    const uint64_t guid = *reinterpret_cast<const uint64_t *>(
        static_cast<const uint8_t *>(manager) + kLocalPlayerGuidOffset);
    return Resolve(kUnitOrPlayerMask, guid);
}

bool FindCachedFriendly(uint64_t objectGuid, uint64_t casterGuid, uint32_t spellId, bool &friendly) {
    for (const ClassificationCache &entry : g_cache) {
        if (entry.valid && entry.objectGuid == objectGuid && entry.casterGuid == casterGuid &&
            entry.spellId == spellId) {
            friendly = entry.friendly;
            return true;
        }
    }
    return false;
}

void CacheFriendly(uint64_t objectGuid, uint64_t casterGuid, uint32_t spellId, bool friendly) {
    for (ClassificationCache &entry : g_cache) {
        if (entry.valid && entry.objectGuid == objectGuid) {
            entry = {objectGuid, casterGuid, spellId, friendly, true};
            return;
        }
    }
    g_cache[g_cacheNext++ % 128] = {objectGuid, casterGuid, spellId, friendly, true};
}

enum class Classification { Unknown, Friendly, Enemy };

void LogDiagnostic(const char *kind, uint64_t objectGuid, uint64_t casterGuid,
                   uint64_t localGuid, uint32_t spellId) {
    char message[256]{};
    std::snprintf(message, sizeof(message),
                  "%s: object=%08X%08X caster=%08X%08X local=%08X%08X spell=%u", kind,
                  static_cast<uint32_t>(objectGuid >> 32), static_cast<uint32_t>(objectGuid),
                  static_cast<uint32_t>(casterGuid >> 32), static_cast<uint32_t>(casterGuid),
                  static_cast<uint32_t>(localGuid >> 32), static_cast<uint32_t>(localGuid),
                  spellId);
    Log(message);
}

Classification ClassifyDynamicObject(void *object) {
    const uint8_t *fields = static_cast<const uint8_t *>(ObjectFields(object));
    if (fields == nullptr)
        return Classification::Unknown;

    const uint64_t objectGuid = ObjectGuid(object);
    const uint64_t casterGuid = *reinterpret_cast<const uint64_t *>(fields);
    const uint32_t spellId = *reinterpret_cast<const uint32_t *>(fields + 0x0C);
    const void *manager = *reinterpret_cast<void *const *>(kLocalPlayerManager);
    if (manager == nullptr)
        return Classification::Unknown;

    const uint64_t localGuid = *reinterpret_cast<const uint64_t *>(
        static_cast<const uint8_t *>(manager) + kLocalPlayerGuidOffset);
    if (casterGuid == localGuid) {
        if (!g_friendlyEnabled && objectGuid != g_lastSelfHiddenGuid) {
            g_lastSelfHiddenGuid = objectGuid;
            LogDiagnostic("Self-cast ring classified friendly", objectGuid, casterGuid, localGuid,
                          spellId);
        }
        return Classification::Friendly;
    }

    void *caster = Resolve(kUnitOrPlayerMask, casterGuid);
    void *player = Resolve(kUnitOrPlayerMask, localGuid);
    bool friendly = false;
    if (caster != nullptr && player != nullptr) {
        friendly =
            reinterpret_cast<UnitReaction_t>(kUnitReaction)(caster, player) >= 4;
        CacheFriendly(objectGuid, casterGuid, spellId, friendly);
        return friendly ? Classification::Friendly : Classification::Enemy;
    }

    if (FindCachedFriendly(objectGuid, casterGuid, spellId, friendly))
        return friendly ? Classification::Friendly : Classification::Enemy;
    if (objectGuid != g_lastUnknownGuid) {
        g_lastUnknownGuid = objectGuid;
        LogDiagnostic("Ring classification unknown", objectGuid, casterGuid, localGuid, spellId);
    }
    return Classification::Unknown;
}

bool IsRaidVisualRingEffect(const uint8_t *record) {
    if (record == nullptr)
        return false;
    const uint32_t id = *reinterpret_cast<const uint32_t *>(record);
    return id >= 10013 && id <= 10019;
}

Classification ClassifyCasterGuid(uint64_t casterGuid) {
    const void *manager = *reinterpret_cast<void *const *>(kLocalPlayerManager);
    if (manager == nullptr)
        return Classification::Unknown;
    const uint64_t localGuid = *reinterpret_cast<const uint64_t *>(
        static_cast<const uint8_t *>(manager) + kLocalPlayerGuidOffset);
    if (casterGuid == localGuid)
        return Classification::Friendly;
    void *caster = Resolve(kUnitOrPlayerMask, casterGuid);
    void *player = Resolve(kUnitOrPlayerMask, localGuid);
    if (caster == nullptr || player == nullptr)
        return Classification::Unknown;
    return reinterpret_cast<UnitReaction_t>(kUnitReaction)(caster, player) >= 4
               ? Classification::Friendly
               : Classification::Enemy;
}

Classification ClassifyUnit(void *unit) {
    if (unit == nullptr)
        return Classification::Unknown;
    const void *manager = *reinterpret_cast<void *const *>(kLocalPlayerManager);
    if (manager == nullptr)
        return Classification::Unknown;
    const uint64_t localGuid = *reinterpret_cast<const uint64_t *>(
        static_cast<const uint8_t *>(manager) + kLocalPlayerGuidOffset);
    if (ObjectGuid(unit) == localGuid)
        return Classification::Friendly;
    void *player = Resolve(kUnitOrPlayerMask, localGuid);
    if (player == nullptr)
        return Classification::Unknown;
    return reinterpret_cast<UnitReaction_t>(kUnitReaction)(unit, player) >= 4
               ? Classification::Friendly
               : Classification::Enemy;
}

void ApplyKitEffect(void *effect, void *owner) {
    if (effect == nullptr)
        return;
    uint8_t *base = static_cast<uint8_t *>(effect);
    void *model = *reinterpret_cast<void **>(base);
    const uint8_t *record = *reinterpret_cast<const uint8_t **>(base + 0x20);
    if (model == nullptr || record == nullptr)
        return;
    if (!IsRaidVisualRingEffect(record))
        return;

    const uint64_t casterGuid = *reinterpret_cast<const uint64_t *>(base + 0x10);
    const Classification classification =
        owner != nullptr ? ClassifyUnit(owner) : ClassifyCasterGuid(casterGuid);
    const bool enabled =
        classification == Classification::Unknown
            ? true
            : (classification == Classification::Friendly ? g_friendlyEnabled : g_enemyEnabled);
    reinterpret_cast<ModelSetVisible_t>(kM2SetVisible)(model, 1);
    reinterpret_cast<ModelSetAlpha_t>(kM2SetAlpha)(model, enabled ? g_opacity : 0.0f);
    ++g_lastRefreshApplied;
    if (!enabled)
        ++g_lastRefreshHidden;
    if (classification == Classification::Unknown)
        ++g_lastRefreshUnknown;
}

void ApplyUnitKitEffects(void *unit) {
    if (unit == nullptr)
        return;
    // CEffect::AddEffect links unit spell effects at +0xB4; the other lists
    // cover the remaining engine-owned cast/aura collections.
    const uintptr_t lists[] = {0xB4, 0xB50, 0xCE0};
    for (const uintptr_t listOffset : lists) {
        void *effect = *reinterpret_cast<void **>(static_cast<uint8_t *>(unit) + listOffset);
        for (int index = 0; effect != nullptr && index < 512; ++index) {
            ApplyKitEffect(effect, unit);
            effect = *reinterpret_cast<void **>(static_cast<uint8_t *>(effect) + 0x8C);
        }
    }
}

void *LiveModel(void *object) {
    if (object == nullptr)
        return nullptr;
    uint8_t *base = static_cast<uint8_t *>(object);
    void *model = *reinterpret_cast<void **>(base + 0xDC);
    return model != nullptr ? model : *reinterpret_cast<void **>(base + 0xD8);
}

void ApplyDynamicObject(void *object) {
    void *model = LiveModel(object);
    if (model == nullptr)
        return;

    const Classification classification = ClassifyDynamicObject(object);
    const bool enabled =
        classification == Classification::Unknown
            ? true
            : (classification == Classification::Friendly ? g_friendlyEnabled : g_enemyEnabled);
    // 0x00614BAA multiplies CGObject +0x100 into the model alpha every
    // render tick. The world draw path can turn M2 visibility back on after a
    // sweep, so alpha must be controlled at the persistent object level.
    *reinterpret_cast<float *>(static_cast<uint8_t *>(object) + 0x100) =
        enabled ? g_opacity : 0.0f;
    // Deactivation starts FadeOutModel with CGObject +0xF4 (0x006145F6).
    // That fade writes directly to the M2 and otherwise bypasses +0x100 for
    // the final channel-end frame.
    *reinterpret_cast<float *>(static_cast<uint8_t *>(object) + 0xF4) =
        enabled ? 1.0f : 0.0f;
    reinterpret_cast<ModelSetVisible_t>(kM2SetVisible)(model, 1);
    reinterpret_cast<ModelSetAlpha_t>(kM2SetAlpha)(model, enabled ? g_opacity : 0.0f);
    ++g_lastRefreshApplied;
    if (!enabled)
        ++g_lastRefreshHidden;
    if (classification == Classification::Unknown)
        ++g_lastRefreshUnknown;
}

void __fastcall DynamicLoadedHook(void *object, void * /*unusedEdx*/, void *model) {
    reinterpret_cast<DynamicLoaded_t>(kDynamicLoaded)(object, model);
    ApplyDynamicObject(object);
}

int __fastcall VisibleObjectThunk(void * /*context*/, void * /*unusedEdx*/, uint64_t guid) {
    void *object = Resolve(kDynamicObjectMask, guid);
    if (object != nullptr)
        ApplyDynamicObject(object);
    void *unit = Resolve(kUnitOrPlayerMask, guid);
    if (unit != nullptr)
        ApplyUnitKitEffects(unit);
    return 1;
}

void RefreshVisibleObjects() {
    if (*reinterpret_cast<void *const *>(kLocalPlayerManager) == nullptr)
        return;
    g_lastRefreshApplied = 0;
    g_lastRefreshHidden = 0;
    g_lastRefreshUnknown = 0;
    reinterpret_cast<EnumVisibleObjects_t>(kEnumVisibleObjects)(
        reinterpret_cast<void *>(&VisibleObjectThunk), nullptr);
}

int __fastcall ScriptSetFriendly(void *state) {
    g_friendlyEnabled =
        reinterpret_cast<LuaToBoolean_t>(kLuaToBoolean)(state, 1);
    RefreshVisibleObjects();
    char message[128]{};
    std::snprintf(message, sizeof(message),
                  "Friendly toggle=%s; refreshed=%u hidden=%u unknown=%u",
                  g_friendlyEnabled ? "on" : "off", g_lastRefreshApplied,
                  g_lastRefreshHidden, g_lastRefreshUnknown);
    Log(message);
    PushBoolean(state, g_friendlyEnabled);
    return 1;
}

int __fastcall ScriptSetEnemy(void *state) {
    g_enemyEnabled = reinterpret_cast<LuaToBoolean_t>(kLuaToBoolean)(state, 1);
    RefreshVisibleObjects();
    PushBoolean(state, g_enemyEnabled);
    return 1;
}

int __fastcall ScriptRefresh(void *state) {
    RefreshVisibleObjects();
    PushNumber(state, g_lastRefreshHidden);
    return 1;
}

int __fastcall ScriptSetOpacity(void *state) {
    if (!reinterpret_cast<LuaIsNumber_t>(kLuaIsNumber)(state, 1)) {
        PushNumber(state, g_opacity);
        return 1;
    }
    double value = reinterpret_cast<LuaToNumber_t>(kLuaToNumber)(state, 1);
    if (value < 0.0)
        value = 0.0;
    else if (value > 1.0)
        value = 1.0;
    g_opacity = static_cast<float>(value);
    RefreshVisibleObjects();
    PushNumber(state, g_opacity);
    return 1;
}

int __fastcall ScriptGetFriendly(void *state) {
    PushBoolean(state, g_friendlyEnabled);
    return 1;
}

int __fastcall ScriptGetEnemy(void *state) {
    PushBoolean(state, g_enemyEnabled);
    return 1;
}

int __fastcall ScriptGetOpacity(void *state) {
    PushNumber(state, g_opacity);
    return 1;
}

int __fastcall ScriptIsActive(void *state) {
    PushBoolean(state, g_installed);
    return 1;
}

void RegisterLuaFunctions() {
    auto *registerFunction = reinterpret_cast<RegisterLuaFunction_t>(kRegisterLuaFunction);
    registerFunction("RaidVisualsSetFriendlyRings", &ScriptSetFriendly);
    registerFunction("RaidVisualsSetEnemyRings", &ScriptSetEnemy);
    registerFunction("RaidVisualsSetRingOpacity", &ScriptSetOpacity);
    registerFunction("RaidVisualsGetFriendlyRings", &ScriptGetFriendly);
    registerFunction("RaidVisualsGetEnemyRings", &ScriptGetEnemy);
    registerFunction("RaidVisualsGetRingOpacity", &ScriptGetOpacity);
    registerFunction("RaidVisualsRefreshRings", &ScriptRefresh);
    registerFunction("RaidVisualsLiveIsActive", &ScriptIsActive);
}

void __fastcall LoadScriptFunctionsHook() {
    g_loadScriptFunctionsOriginal();
    RegisterLuaFunctions();
}

void __fastcall PlayUnitVisualKitHook(
    void *unit, void *unusedEdx, const uint8_t *spell, const uint8_t *kit, uint32_t kind,
    uint32_t oneShot) {
    g_playUnitVisualKitOriginal(unit, unusedEdx, spell, kit, kind, oneShot);
    if (kit == nullptr)
        return;
    const uint32_t kitId = *reinterpret_cast<const uint32_t *>(kit);
    if (kitId != 10012 && kitId != 10019 && kitId != 10020) {
        return;
    }
    ApplyUnitKitEffects(unit);
}

bool WriteRelativeJump(uint8_t *target, const uint8_t *destination, size_t patchLength) {
    DWORD oldProtect = 0;
    if (!VirtualProtect(target, patchLength, PAGE_EXECUTE_READWRITE, &oldProtect))
        return false;
    const ptrdiff_t displacement =
        reinterpret_cast<const uint8_t *>(destination) - (target + 5);
    if (displacement < INT32_MIN || displacement > INT32_MAX) {
        VirtualProtect(target, patchLength, oldProtect, &oldProtect);
        return false;
    }
    target[0] = 0xE9;
    *reinterpret_cast<int32_t *>(target + 1) = static_cast<int32_t>(displacement);
    for (size_t i = 5; i < patchLength; ++i)
        target[i] = 0x90;
    VirtualProtect(target, patchLength, oldProtect, &oldProtect);
    FlushInstructionCache(GetCurrentProcess(), target, patchLength);
    return true;
}

bool InstallKitHook() {
    // The first six bytes are exactly complete instructions:
    // push ebx; mov ebx,esp; sub esp,8. Never copy a partial instruction.
    constexpr size_t kPatchLength = 6;
    uint8_t *target = reinterpret_cast<uint8_t *>(kPlayUnitVisualKit);
    g_kitDetourTarget = target;
    g_kitTrampoline = static_cast<uint8_t *>(VirtualAlloc(
        nullptr, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (g_kitTrampoline == nullptr) {
        Log("Unable to allocate the unit visual-kit trampoline.");
        return false;
    }
    std::memcpy(g_kitTrampoline, target, kPatchLength);
    g_kitTrampoline[kPatchLength] = 0xE9;
    *reinterpret_cast<int32_t *>(g_kitTrampoline + kPatchLength + 1) =
        static_cast<int32_t>((target + kPatchLength) -
                             (g_kitTrampoline + kPatchLength + 5));
    FlushInstructionCache(GetCurrentProcess(), g_kitTrampoline, 32);
    g_playUnitVisualKitOriginal =
        reinterpret_cast<PlayUnitVisualKit_t>(g_kitTrampoline);
    if (!WriteRelativeJump(target, reinterpret_cast<const uint8_t *>(&PlayUnitVisualKitHook),
                           kPatchLength)) {
        Log("Unable to install the unit visual-kit hook.");
        VirtualFree(g_kitTrampoline, 0, MEM_RELEASE);
        g_kitTrampoline = nullptr;
        return false;
    }
    return true;
}

bool InstallLoadScriptHook() {
    uint8_t *target = reinterpret_cast<uint8_t *>(kLoadScriptFunctions);
    if (!(target[0] == 0xE9 || (target[0] == 0x56 && target[1] == 0xE8))) {
        Log("Compatibility check failed at FUN_LOAD_SCRIPT_FUNCTIONS.");
        return false;
    }

    g_detourLength = target[0] == 0xE9 ? 5 : 6;
    g_detourTarget = target;
    std::memcpy(g_detourOriginal, target, g_detourLength);
    g_trampoline = static_cast<uint8_t *>(VirtualAlloc(
        nullptr, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (g_trampoline == nullptr) {
        Log("Unable to allocate the Lua registration trampoline.");
        return false;
    }

    std::memcpy(g_trampoline, target, g_detourLength);
    if (target[0] == 0xE9) {
        const uint8_t *absolute =
            target + 5 + *reinterpret_cast<int32_t *>(target + 1);
        *reinterpret_cast<int32_t *>(g_trampoline + 1) =
            static_cast<int32_t>(absolute - (g_trampoline + 5));
    } else {
        const uint8_t *absolute =
            target + 6 + *reinterpret_cast<int32_t *>(target + 2);
        *reinterpret_cast<int32_t *>(g_trampoline + 2) =
            static_cast<int32_t>(absolute - (g_trampoline + 6));
    }
    const size_t jumpAt = g_detourLength;
    g_trampoline[jumpAt] = 0xE9;
    *reinterpret_cast<int32_t *>(g_trampoline + jumpAt + 1) =
        static_cast<int32_t>((target + g_detourLength) - (g_trampoline + jumpAt + 5));
    FlushInstructionCache(GetCurrentProcess(), g_trampoline, 32);
    g_loadScriptFunctionsOriginal =
        reinterpret_cast<LoadScriptFunctions_t>(g_trampoline);

    if (!WriteRelativeJump(
            target, reinterpret_cast<const uint8_t *>(&LoadScriptFunctionsHook), g_detourLength)) {
        Log("Unable to install the Lua registration hook.");
        VirtualFree(g_trampoline, 0, MEM_RELEASE);
        g_trampoline = nullptr;
        return false;
    }
    return true;
}

void RestoreLoadScriptHook() {
    if (g_detourTarget == nullptr || g_detourLength == 0)
        return;
    DWORD oldProtect = 0;
    if (VirtualProtect(g_detourTarget, g_detourLength, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        std::memcpy(g_detourTarget, g_detourOriginal, g_detourLength);
        VirtualProtect(g_detourTarget, g_detourLength, oldProtect, &oldProtect);
        FlushInstructionCache(GetCurrentProcess(), g_detourTarget, g_detourLength);
    }
    if (g_trampoline != nullptr)
        VirtualFree(g_trampoline, 0, MEM_RELEASE);
    g_detourTarget = nullptr;
    g_trampoline = nullptr;
    g_detourLength = 0;
}

bool InstallDynamicHook() {
    uintptr_t *slot = reinterpret_cast<uintptr_t *>(kDynamicVtable + 13 * sizeof(uintptr_t));
    DWORD oldProtect = 0;
    if (!VirtualProtect(slot, sizeof(*slot), PAGE_READWRITE, &oldProtect)) {
        Log("Unable to make the dynamic-object vtable writable.");
        return false;
    }
    *slot = reinterpret_cast<uintptr_t>(&DynamicLoadedHook);
    VirtualProtect(slot, sizeof(*slot), oldProtect, &oldProtect);
    FlushInstructionCache(GetCurrentProcess(), slot, sizeof(*slot));
    return true;
}

DWORD Install() {
    if (GetModuleHandleW(nullptr) != reinterpret_cast<HMODULE>(kImageBase)) {
        Log("WoW image base differs from the supported client.");
        return 1;
    }
    if (!MatchesSignatures()) {
        Log("Compatibility signatures do not match; no RaidVisuals hook was installed.");
        return 1;
    }
    if (!InstallLoadScriptHook())
        return 1;
    if (!InstallDynamicHook()) {
        RestoreLoadScriptHook();
        return 1;
    }
    if (!InstallKitHook()) {
        RestoreLoadScriptHook();
        return 1;
    }
    g_installed = true;
    Log("Installed live friendly/enemy ring visibility hooks.");
    return 0;
}

} // namespace

extern "C" __declspec(dllexport) DWORD __stdcall Load() {
    static LONG claimed = 0;
    if (InterlockedCompareExchange(&claimed, 1, 0) != 0)
        return g_installed ? 0 : 1;
    return Install();
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        DisableThreadLibraryCalls(module);
    }
    return TRUE;
}
