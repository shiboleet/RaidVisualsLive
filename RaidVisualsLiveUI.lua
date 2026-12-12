RaidVisualsLiveUI = {}

local function AddLabel(parent, text, x, y, width, font, color)
    local label = parent:CreateFontString(nil, "OVERLAY", font or "GameFontNormal")
    label:SetPoint("TOPLEFT", parent, "TOPLEFT", x, y)
    label:SetWidth(width)
    label:SetJustifyH("LEFT")
    if color then
        label:SetTextColor(color[1], color[2], color[3])
    end
    label:SetText(text)
    return label
end

local function AddSection(parent, title, x, y, width)
    local section = CreateFrame("Frame", nil, parent)
    section:SetPoint("TOPLEFT", parent, "TOPLEFT", x, y)
    section:SetWidth(width)
    section:SetHeight(28)
    section:SetBackdrop({
        bgFile = "Interface\\Buttons\\WHITE8X8",
        edgeFile = "Interface\\Buttons\\WHITE8X8",
        edgeSize = 1,
    })
    section:SetBackdropColor(0.03, 0.10, 0.14, 0.9)
    section:SetBackdropBorderColor(0.20, 0.60, 0.72, 0.8)
    local label = AddLabel(section, title, 8, -7, width - 16, "GameFontNormal")
    label:SetTextColor(0.72, 0.90, 1)
    label:SetJustifyH("CENTER")
    return section
end

local function SetTooltip(frame, title, text)
    frame:SetScript("OnEnter", function()
        GameTooltip:SetOwner(this, "ANCHOR_RIGHT")
        GameTooltip:SetText(title, 1, 0.82, 0)
        GameTooltip:AddLine(text, 1, 1, 1, 1)
        GameTooltip:Show()
    end)
    frame:SetScript("OnLeave", function()
        GameTooltip:Hide()
    end)
end

function RaidVisualsLiveUI:Refresh()
    if not self.frame then
        return
    end
    local active = type(RaidVisualsLiveIsActive) == "function" and RaidVisualsLiveIsActive()
    self.status:SetText(active and "Native controls active" or "Native DLL not active")
    self.status:SetTextColor(active and 0.4 or 1, active and 1 or 0.35, active and 0.55 or 0.35)
    self.friendly:SetChecked(RaidVisualsLiveDB.friendlyRings and 1 or nil)
    self.enemy:SetChecked(RaidVisualsLiveDB.enemyRings and 1 or nil)
    self.refreshing = true
    self.opacity:SetValue(RaidVisualsLiveDB.opacity or 100)
    self.refreshing = nil
end

function RaidVisualsLiveUI:Build()
    if self.frame then
        return
    end

    local frame = CreateFrame("Frame", "RaidVisualsLiveOptionsFrame", UIParent)
    self.frame = frame
    frame:SetFrameStrata("DIALOG")
    frame:SetWidth(430)
    frame:SetHeight(390)
    frame:SetPoint("CENTER", UIParent, "CENTER", 0, 20)
    frame:SetBackdrop({
        bgFile = "Interface\\Buttons\\WHITE8X8",
        edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border",
        tile = true,
        tileSize = 32,
        edgeSize = 32,
        insets = { left = 11, right = 12, top = 12, bottom = 11 },
    })
    frame:SetBackdropColor(0.008, 0.015, 0.025, 0.96)
    frame:EnableMouse(true)
    frame:SetMovable(true)
    frame:RegisterForDrag("LeftButton")
    frame:SetScript("OnDragStart", function() this:StartMoving() end)
    frame:SetScript("OnDragStop", function() this:StopMovingOrSizing() end)
    frame:SetScript("OnShow", function() RaidVisualsLiveUI:Refresh() end)
    if frame.SetClampedToScreen then
        frame:SetClampedToScreen(true)
    end
    table.insert(UISpecialFrames, "RaidVisualsLiveOptionsFrame")
    frame:Hide()

    AddLabel(frame, "RAIDVISUALS", 28, -20, 230, "GameFontNormalLarge", { 1, 0.82, 0.20 })
    AddLabel(frame, "Live AoE ring controls", 28, -43, 260, "GameFontHighlightSmall")
    CreateFrame("Button", "RaidVisualsLiveClose", frame, "UIPanelCloseButton"):SetPoint(
        "TOPRIGHT", frame, "TOPRIGHT", -8, -8)
    AddSection(frame, "CASTER REACTION", 20, -76, 390)

    local friendly = CreateFrame("CheckButton", "RaidVisualsFriendlyRings", frame, "UICheckButtonTemplate")
    friendly:SetPoint("TOPLEFT", frame, "TOPLEFT", 32, -112)
    friendly:SetWidth(24)
    friendly:SetHeight(24)
    getglobal(friendly:GetName() .. "Text"):SetText("Show friendly AoE rings (including yours)")
    friendly:SetScript("OnClick", function()
        RaidVisualsLive:SetFriendly(this:GetChecked() == 1)
    end)
    SetTooltip(friendly, "Friendly rings",
        "Shows or hides rings from you and other units friendly to you. Unchecking this includes your own casts. Changes apply without reloading.")
    self.friendly = friendly

    local enemy = CreateFrame("CheckButton", "RaidVisualsEnemyRings", frame, "UICheckButtonTemplate")
    enemy:SetPoint("TOPLEFT", frame, "TOPLEFT", 32, -148)
    enemy:SetWidth(24)
    enemy:SetHeight(24)
    getglobal(enemy:GetName() .. "Text"):SetText("Show enemy AoE rings")
    enemy:SetScript("OnClick", function()
        RaidVisualsLive:SetEnemy(this:GetChecked() == 1)
    end)
    SetTooltip(enemy, "Enemy rings",
        "Shows or hides rings from units hostile to the player. Changes apply without reloading.")
    self.enemy = enemy

    AddSection(frame, "APPEARANCE", 20, -190, 390)
    local opacity = CreateFrame("Slider", "RaidVisualsLiveOpacity", frame, "OptionsSliderTemplate")
    opacity:SetPoint("TOPLEFT", frame, "TOPLEFT", 55, -238)
    opacity:SetWidth(320)
    opacity:SetMinMaxValues(10, 100)
    opacity:SetValueStep(5)
    getglobal(opacity:GetName() .. "Text"):SetText("Ring opacity")
    getglobal(opacity:GetName() .. "Low"):SetText("10%")
    getglobal(opacity:GetName() .. "High"):SetText("100%")
    opacity:SetScript("OnValueChanged", function()
        local value = math.floor(this:GetValue() / 5 + 0.5) * 5
        if not RaidVisualsLiveUI.refreshing then
            RaidVisualsLive:SetOpacity(value)
        end
        getglobal(this:GetName() .. "Text"):SetText("Ring opacity: " .. value .. "%")
    end)
    SetTooltip(opacity, "Ring opacity",
        "Experimental model opacity control. It may affect every rendered component of an affected ring model.")
    self.opacity = opacity

    self.status = AddLabel(frame, "Native controls inactive", 28, -302, 360, "GameFontHighlightSmall")
    AddLabel(frame,
        "Native model control is client-specific and may carry client/server policy risk. If either behavior is wrong, disable the DLL before testing again.",
        28, -324, 365, "GameFontHighlightSmall", { 0.75, 0.75, 0.75 })
end

function RaidVisualsLiveUI:Toggle()
    self:Build()
    if self.frame:IsShown() then
        self.frame:Hide()
    else
        self.frame:Show()
    end
end

