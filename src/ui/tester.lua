-- OwOTails tester (/tails test, or OwOTailTest.* from a script): all races and genders side by side, each with a tail,
-- playing the same animation. Started from physics.dll's model viewer. The races come from SetUnitDisplayID
-- (VanillaHelpers.dll): the player is morphed to each in turn and every model frame keeps its own copy (until it is
-- hidden: showing it again loads the player's own model). SetSequence alone does not play anything on these frames,
-- so OwOTailPlay sets the animation and its time on every model update.
local V = {}
OwOTailTest = V
V.races = {{"Human", 49, 50}, {"Dwarf", 53, 54}, {"NightElf", 55, 56}, {"Gnome", 1563, 1564}, {"HighElf", 15476, 15475},
  {"Orc", 51, 52}, {"Undead", 57, 58}, {"Tauren", 59, 60}, {"Troll", 1478, 1479}, {"Goblin", 6894, 6895}}
V.anims = {   -- id, name, headwind, true = plays once and holds its end
  {0, "Stand", 0}, {4, "Walk", 2.5}, {5, "Run", 7}, {13, "Walk backwards", -4.5}, {97, "Sit", 0}, {91, "Mount", 7}, {37, "Jump", 4, true}, {69, "Dance", 0}, {1, "Death", 0, true},
  {42, "Swim", 4.7}, {17, "Attack", 0}, {70, "Laugh", 0, true}, {66, "Bow", 0, true}, {100, "Sleep", 0}, {74, "Roar", 0, true}, {75, "Kneel", 0, true}}
V.anim, V.facing, V.code, V.time = 1, 1.9, "1", 0
V.photo = 66   -- the sequence Tmog holds still for its previews
local W, H = 10, 2

function V.Build()
  local f = CreateFrame("Frame", "OwOTailsTester")   -- no parent: 768 units high
  V.frame = f
  f:SetFrameStrata("FULLSCREEN") f:SetAllPoints(UIParent) f:EnableMouse(true) f:EnableMouseWheel(true)
  local bg = f:CreateTexture(nil, "BACKGROUND") bg:SetPoint("TOPLEFT", f, "TOPLEFT", -4, 4) bg:SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", 4, -4) bg:SetTexture(.32, .34, .38, 1)
  V.cells = {}
  local cw, ch = 768 * UIParent:GetWidth() / UIParent:GetHeight() / W, (768 - 40) / H
  for i = 1, W * H do
    local race, sex = V.races[math.mod(i - 1, W) + 1], i > W and 3 or 2
    local m = CreateFrame("DressUpModel", nil, f)
    m:SetWidth(cw) m:SetHeight(ch - 14)
    m:SetPoint("TOPLEFT", f, "TOPLEFT", math.mod(i - 1, W) * cw, -14 - math.floor((i - 1) / W) * ch)
    m:SetScript("OnUpdateModel", function()
      if V.still then return this:SetSequenceTime(V.photo, 0) end
      local a = V.anims[V.anim]
      this.missing = not OwOTailPlay(this, a[1], V.time, a[4] and 1 or 0)
    end)
    m.name, m.display = race[1] .. (sex == 3 and "Female" or "Male"), race[sex]
    m.label = f:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    m.label:SetPoint("BOTTOM", m, "TOP", 0, 0) m.label:SetText(m.name)
    V.cells[i] = m
  end
  V.info = f:CreateFontString(nil, "OVERLAY", "GameFontNormal") V.info:SetPoint("BOTTOM", f, "BOTTOM", 0, 6)
  local function button(text, x, click)
    local b = CreateFrame("Button", nil, f, "UIPanelButtonTemplate") b:SetWidth(76) b:SetHeight(22) b:SetText(text) b:SetPoint("BOTTOMLEFT", f, "BOTTOMLEFT", x, 4) b:SetScript("OnClick", click)
  end
  local n = table.getn(V.anims)
  button("< Anim", 8, function() V.Play(math.mod(V.anim - 2 + n, n) + 1) end)
  button("Anim >", 86, function() V.Play(math.mod(V.anim, n) + 1) end)
  button("Physics", 164, function() V.nophys = not V.nophys OwOTailPhysics(V.nophys and 0 or 1) end)
  button("Still", 242, function() V.still = not V.still end)
  button("Close", 320, function() f:Hide() end)
  f:SetScript("OnMouseDown", function() V.drag = GetCursorPosition() end)
  f:SetScript("OnMouseUp", function() V.drag = nil end)
  f:SetScript("OnMouseWheel", function() V.zoom = (V.zoom or -1.8) + arg1 * .2 for i = 1, W * H do V.Place(V.cells[i]) end end)
  f:SetScript("OnUpdate", V.Update)
  f:SetScript("OnHide", function() pcall(SetUnitDisplayID, "player") OwOTailStat(nil, 0) for i = 1, W * H do OwOTailFrame(V.cells[i], "0") end end)
  tinsert(UISpecialFrames, "OwOTailsTester")
end

-- Smaller and to the right of the cell, so the tail fits on the left
function V.Place(m) m:SetPosition(V.zoom or -1.8, V.side or -.12, 0) end

function V.Update()
  if V.drag then local x = GetCursorPosition() V.facing = V.facing + (x - V.drag) * .01 V.drag = x end
  for i = 1, W * H do V.cells[i]:SetFacing(V.facing) end
  V.time = V.time + arg1 * 1000
  if V.auto then V.AutoStep() end
  if V.loading then
    V.wait = V.wait - arg1
    if V.wait > 0 then return end
    if V.morphed then   -- the player's model is this race now: keep a copy
      V.cells[V.loading]:SetUnit("player")
      V.morphed, V.wait, V.loading = nil, .05, V.loading + 1
    elseif V.loading > W * H then
      pcall(SetUnitDisplayID, "player")
      V.loading, V.ready = nil, true
      V.Play(V.anim)
    else
      pcall(SetUnitDisplayID, "player", V.cells[V.loading].display)
      V.morphed, V.wait = true, .5
    end
  end
  V.info:SetText(V.loading and "Loading " .. math.min(V.loading, 20) .. " of 20" or V.anims[V.anim][2] .. "   |cff888888build " .. OwOTailBuild())
end

function V.Open(code)
  V.code = code or V.code
  if not SetUnitDisplayID then return DEFAULT_CHAT_FRAME:AddMessage("OwOTails: the tester needs VanillaHelpers.dll.") end
  if not V.frame then V.Build() end
  V.ready, V.loading, V.wait, V.morphed, V.auto, V.log = nil, 1, .1, nil, nil, nil
  OwOTailStat(nil, 1)
  V.frame:Show()
end
-- Tails for every cell: one code, or "presets" for a different one each
function V.Tails(code) V.code = code V.Play(V.anim) end
function V.Play(i)
  V.anim, V.time = i, 0
  for c = 1, W * H do
    local code = V.code
    if code == "presets" then code = OwOTailsAllPresets[c].code end
    OwOTailFrame(V.cells[c], code, V.anims[i][3])
    V.Place(V.cells[c])
    OwOTailStat(V.cells[c], 1)
  end
end
function V.Reset() for c = 1, W * H do OwOTailStat(V.cells[c], 1) end end
function V.Stats()
  local s = ""
  for c = 1, W * H do s = s .. V.cells[c].name .. " | " .. V.anims[V.anim][2] .. " | " .. (V.cells[c].missing and "missing=1 " or "") .. (OwOTailStat(V.cells[c]) or "?") .. "\n" end
  return s
end

-- Every animation in turn, 2.5 seconds each: half a second to settle, then measured. The results end up in V.log.
function V.Auto() V.log, V.auto, V.autoAt, V.counted = "", GetTime(), 0, nil end
function V.AutoStep()
  local t, n = GetTime() - V.auto, math.floor((GetTime() - V.auto) / 2.5) + 1
  if n ~= V.autoAt then
    if V.autoAt > 0 then V.log = V.log .. V.Stats() end
    if n > table.getn(V.anims) then V.auto = nil return end
    V.autoAt, V.counted = n, nil
    V.Play(n)
  elseif not V.counted and math.mod(t, 2.5) > .5 then
    V.counted = true
    V.Reset()
  end
end
