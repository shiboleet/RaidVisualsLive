RaidVisualsLiveDB = RaidVisualsLiveDB or {}

RaidVisualsLive = {
    loaded = false,
}

local function Print(message)
    if DEFAULT_CHAT_FRAME then
        DEFAULT_CHAT_FRAME:AddMessage("|cFFFFD000RaidVisuals:|r " .. message)
    end
end

local function NativeAvailable()
    return type(RaidVisualsLiveIsActive) == "function" and
        RaidVisualsLiveIsActive()
end

local function SetDefaults()
    if RaidVisualsLiveDB.friendlyRings == nil then
        RaidVisualsLiveDB.friendlyRings = true
    end
    if RaidVisualsLiveDB.enemyRings == nil then
        RaidVisualsLiveDB.enemyRings = true
    end
    if not RaidVisualsLiveDB.opacity then
        RaidVisualsLiveDB.opacity = 100
    end
end

function RaidVisualsLive:Apply()
    SetDefaults()
    if not NativeAvailable() then
        Print("live controls are unavailable; the RaidVisualsLive native DLL did not load.")
        return false
    end
    RaidVisualsSetFriendlyRings(RaidVisualsLiveDB.friendlyRings)
    RaidVisualsSetEnemyRings(RaidVisualsLiveDB.enemyRings)
    RaidVisualsSetRingOpacity(RaidVisualsLiveDB.opacity / 100)
    return true
end

function RaidVisualsLive:SetFriendly(enabled)
    RaidVisualsLiveDB.friendlyRings = not not enabled
    if NativeAvailable() then
        RaidVisualsSetFriendlyRings(RaidVisualsLiveDB.friendlyRings)
    end
end

function RaidVisualsLive:SetEnemy(enabled)
    RaidVisualsLiveDB.enemyRings = not not enabled
    if NativeAvailable() then
        RaidVisualsSetEnemyRings(RaidVisualsLiveDB.enemyRings)
    end
end

function RaidVisualsLive:SetOpacity(value)
    value = math.max(10, math.min(100, math.floor(value + 0.5)))
    RaidVisualsLiveDB.opacity = value
    if NativeAvailable() then
        RaidVisualsSetRingOpacity(value / 100)
    end
end

function RaidVisualsLive:Synchronize()
    if not NativeAvailable() then
        return
    end
    if RaidVisualsGetFriendlyRings() ~= RaidVisualsLiveDB.friendlyRings then
        RaidVisualsSetFriendlyRings(RaidVisualsLiveDB.friendlyRings)
    end
    if RaidVisualsGetEnemyRings() ~= RaidVisualsLiveDB.enemyRings then
        RaidVisualsSetEnemyRings(RaidVisualsLiveDB.enemyRings)
    end
    if math.abs(RaidVisualsGetRingOpacity() - RaidVisualsLiveDB.opacity / 100) > 0.001 then
        RaidVisualsSetRingOpacity(RaidVisualsLiveDB.opacity / 100)
    end
    if type(RaidVisualsRefreshRings) == "function" then
        RaidVisualsRefreshRings()
    end
end

SLASH_RAIDVISUALS1 = "/raidvisuals"
SLASH_RAIDVISUALS2 = "/rv"
SlashCmdList["RAIDVISUALS"] = function()
    if RaidVisualsLiveUI then
        RaidVisualsLiveUI:Toggle()
    end
end

local eventFrame = CreateFrame("Frame")
eventFrame:RegisterEvent("VARIABLES_LOADED")
eventFrame:SetScript("OnEvent", function()
    RaidVisualsLive.loaded = true
    RaidVisualsLive:Apply()
end)

local elapsed = 0
eventFrame:SetScript("OnUpdate", function()
    elapsed = elapsed + arg1
    if elapsed < 0.25 then
        return
    end
    elapsed = 0
    if RaidVisualsLive.loaded then
        RaidVisualsLive:Synchronize()
    end
end)
