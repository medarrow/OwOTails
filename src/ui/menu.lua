-- OwOTails: the tail customization screen (/tails). Embedded in OwOTails.dll, run once per Lua state after presets.lua.
-- One set of options, four layouts: "classic" (2004 character creation), "modern", "barber" (Turtle's barbershop) and
-- "window" (a small movable window).
local T = {}
OwOTails = T
T.frames, T.build = {}, {}
T.styles = {{"classic", "Classic"}, {"modern", "Modern"}, {"barber", "Barbershop"}, {"window", "Window"}}
T.shapes = {"Big cat", "Cat", "Fox", "Wolf", "Curled", "Squirrel", "Rat", "Lizard", "Bunny", "Deer", "Scorpion", "Worgen"}   -- false: not for this character
T.patterns = {"Plain", "Soft belly", "Tipped", "Striped", "Rosettes", "Ringed", "Back stripe", "Patches", "Cracked bone", "Mishi"}
-- Fur colours as 256 * (256 * red + green) + blue: Lua 5.0 has no hex numbers.
T.palette = {16777215, 15920872, 15125936, 14263194, 13551806, 11842238, 9209984, 5591903, 3420210, 1841694, 3810328, 7029800,
  10115634, 13138483, 13131818, 14721120, 15782016, 11809322, 14708896, 9457856, 4219072, 4235456, 5151318, 10537040}
T.rests = {"Off", "Curl right", "Curl left"}   -- when sitting or lying down
T.whens = {"Always", "Only in combat", "Never (just ears)"}
T.owns = {"Automatic", "My own"}
T.wags = {"Now and then", "Often", "For emotes", "Never"}
-- name, animation, headwind, what the tail does with it. Without an animation: only the tail does something.
T.poses = {{"Stand", 0, 0}, {"Walk", 4, 2.5}, {"Run", 5, 7}, {"Sneak", 119, 1.5}, {"Swim", 42, 4.7}, {"Ride", 91, 7}, {"Sit", 97, 0}, {"Sleep", 100, 0}, {"Kneel", 115, 0},
  {"Dance", 69, 0, "wag"}, {"Wave", 67, 0, "wag"}, {"Cheer", 68, 0, "wag"}, {"Laugh", 70, 0, "wag"}, {"Applaud", 80, 0, "wag"}, {"Kiss", 76, 0, "wag"}, {"Bow", 66, 0}, {"Salute", 113, 0}, {"Talk", 60, 0},
  {"Shy", 83, 0, "droop"}, {"Cry", 77, 0, "droop"}, {"Beg", 79, 0, "droop"}, {"Roar", 74, 0, "puff"}, {"Flex", 82, 0}, {"Chicken", 78, 0}, {"Fight", 17, 0}, {"Cast", 54, 0}, {"Fish", 134, 0},
  {"Wag tail", mood = "wag"}, {"Puff up", mood = "puff"}, {"Droop", mood = "droop"}}
T.pose, T.tab = 1, 1
T.tabs = {"Tail", "Ears", "Habits"}
T.ears = {"None", "Cat", "Fox", "Wolf", "Bunny", "Mouse", "Floppy", "Deer", "Snow leopard", "Mishi"}
T.marks = {"Plain", "Tipped", "Edged", "Spotted"}
T.bares = {"Keep", "Hide"}
-- Tails made for one person: nobody else sees them here, can use their code or (in the DLL) wear them.
-- And one set that is a secret: a character who knows the word (/tails <word>) can use it from then on. Everybody sees it on them.
T.me = T.me or UnitName("player")
function T.Key() return string.gsub(GetRealmName() .. "-" .. UnitName("player"), "[%c=%[%]]", "") end
T.secret = OwOTailLoad(T.Key() .. ".secret") == "1"
OwOTailsAllPresets = OwOTailsAllPresets or OwOTailsPresets
function T.Personal()
  OwOTailsPresets = {}
  for _, p in ipairs(OwOTailsAllPresets) do if (not p.owner or p.owner == T.me) and (not p.secret or T.secret) then table.insert(OwOTailsPresets, p) end end
  local mine = T.me == "Notivy"
  T.shapes[11], T.patterns[9] = mine and "Scorpion", mine and "Cracked bone"
  T.patterns[10], T.ears[10] = T.secret and "Mishi", T.secret and "Mishi"
end
T.Personal()
-- kind, key, label, tooltip; tab: 1 unless said otherwise. Sliders are 0-255 in the code.
T.options = {
  {"choice", "shape", "Tail", "The shape of the tail."},
  {"choice", "pattern", "Fur", "The markings on the fur."},
  {"color", 1, "Main colour", "Most of the fur. Click the colour to mix your own."},
  {"color", 2, "Second colour", "The belly, tip or stripe, depending on the fur."},
  {"color", 3, "Markings", "Spots, stripes and rings."},
  {"slide", 1, "Length", "How long the tail is.", function(v) return string.format("%d%%", 50 + v * 110 / 255 + .5) end},
  {"slide", 2, "Thickness", "How thick and fluffy it is.", function(v) return string.format("%d%%", 50 + v * 110 / 255 + .5) end},
  {"slide", 7, "Bushiness", "How far the tufts of fur stand out. All the way down takes them off. Only for furry tails; of the HD tails, only the worgen one has tufts.", function(v)
    local s = T.look.shape
    if s == 6 or s == 7 or s == 10 or (s ~= 11 and T.Get and T.Get("hd") == 1) then return "-" end
    return v == 0 and "Off" or string.format("%d%%", v * 100 / 128 + .5)
  end},
  {"slide", 3, "Height", "Higher or lower on the back.", function(v) return string.format("%+d", (v - 128) * 100 / 127) end},
  {"slide", 4, "Distance", "Closer to the body, or further out over armor.", function(v) return string.format("%+d", (v - 128) * 100 / 127) end},
  {"slide", 5, "Angle", "Carried low, or held up high.", function(v) return string.format("%+d", (v - 128) * 45 / 127) end},
  {"slide", 6, "Swing", "From stiff to floppy.", function(v) return string.format("%d%%", v * 100 / 255 + .5) end},
  {"choice", "own", "Tail", "Automatic: everybody in the OwO guild has a tail that suits their race, class, hair and skin, and everyone sees the same one. Any change you make gives you your own.", tab = 3},
  {"choice", "rest", "Resting", "What the tail does when you sit or lie down: curl around you, or nothing.", tab = 3},
  {"choice", "when", "Shown", "Always, only while you are in combat, or never: for those who just want the ears.", tab = 3},
  {"choice", "wag", "Wagging", "Now and then or often: by itself while you stand around, and when somebody uses an emote like /pat or /hug on you. For emotes: only then. /wag wags it right away.", tab = 3},
  {"choice", "ear", "Ears", "Ears on top of your head, in the colours of the tail.", tab = 2},
  {"choice", "mark", "Ear markings", "Tips or edges in the markings colour.", tab = 2},
  {"choice", "bare", "Own ears", "Keep or hide the ears your character has by itself. Everybody sees what you choose here. Only while you wear other ears.", tab = 2},
  {"color", 1, "Main colour", "The outside of the ears. The tail has the same colour.", tab = 2},
  {"color", 2, "Second colour", "The inside of the ears. The tail has the same colour.", tab = 2},
  {"color", 3, "Markings", "Tips and edges. The tail has the same colour.", tab = 2},
  {"slide", 8, "Size", "How big the ears are.", function(v) return string.format("%d%%", 40 + v * 120 / 255 + .5) end, tab = 2},
  {"slide", 9, "Spread", "Close together on top, or out to the sides.", function(v) return string.format("%+d", (v - 128) * 100 / 127) end, tab = 2},
  {"slide", 10, "Height", "Lower or higher on the head.", function(v) return string.format("%+d", (v - 128) * 100 / 127) end, tab = 2},
  {"slide", 11, "Position", "Further back, or closer to the face.", function(v) return string.format("%+d", (v - 128) * 100 / 127) end, tab = 2},
  {"slide", 12, "Turn", "Facing inwards and forwards, or out to the sides.", function(v) return string.format("%+d", (v - 128) * 90 / 127) end, tab = 2},
  {"slide", 13, "Tilt", "Leaning back, or leaning forward.", function(v) return string.format("%+d", (v - 128) * 50 / 127) end, tab = 2},
}

-- ------------------------------------------------------------------------------------------------ the look
function T.Decode(code)
  if type(code) ~= "string" or (string.len(code) ~= 36 and string.len(code) ~= 37 and string.len(code) ~= 39 and string.len(code) ~= 40 and string.len(code) ~= 46 and string.len(code) ~= 54) or string.sub(code, 1, 3) ~= "T1:" or string.find(code, "[^0-9A-Fa-f]", 4) then return end
  local function h(a, n) return tonumber(string.sub(code, a, a + n - 1), 16) end
  local l = {shape = h(4, 1), pattern = h(5, 1), rest = h(36, 1), when = string.len(code) > 36 and h(37, 1) or 0, wag = string.len(code) >= 40 and h(40, 1) or 0, ear = 0, mark = 0, bare = 0, color = {}, slide = {}}
  if not T.shapes[l.shape + 1] or not T.patterns[l.pattern + 1] or l.rest >= table.getn(T.rests) or l.when > 2 or l.wag > 3 then return end
  for i = 8, 13 do l.slide[i] = 128 end
  if string.len(code) >= 46 then
    if string.len(code) == 54 then for i = 10, 13 do l.slide[i] = h(27 + 2 * i, 2) end end
    l.ear, l.mark, l.slide[8], l.slide[9] = h(41, 1), h(42, 1), h(43, 2), h(45, 2)
    if l.mark > 7 then return end
    if l.mark > 3 then l.mark, l.bare = l.mark - 4, 1 end
    if not T.ears[l.ear + 1] or l.mark >= table.getn(T.marks) then return end
  end
  for i = 1, 3 do l.color[i] = h(6 * i, 6) end
  for i = 1, 6 do l.slide[i] = h(22 + 2 * i, 2) end
  l.slide[7] = string.len(code) >= 39 and h(38, 2) or 128
  return l
end
function T.Encode(l)
  local moved = ""
  for i = 10, 13 do moved = moved .. string.format("%02X", l.slide[i]) end
  local s = string.format("T1:%X%X%06X%06X%06X", l.shape, l.pattern, l.color[1], l.color[2], l.color[3])
  for i = 1, 6 do s = s .. string.format("%02X", l.slide[i]) end
  return s .. l.rest .. l.when .. ((l.slide[7] ~= 128 or l.wag > 0 or l.ear > 0) and string.format("%02X", l.slide[7]) or "") .. ((l.wag > 0 or l.ear > 0) and l.wag or "")
    .. (l.ear > 0 and string.format("%X%X%02X%02X", l.ear, l.mark + l.bare * 4, l.slide[8], l.slide[9]) .. (moved ~= "80808080" and moved or "") or "")
end
function T.RGB(n) return math.floor(n / 65536) / 255, math.mod(math.floor(n / 256), 256) / 255, math.mod(n, 256) / 255 end
function T.PresetOf(code)   -- resting, when, wagging and the ears are chosen apart from the species
  local function look(c) local b = string.sub(c, 38, 39) return string.sub(c, 1, 35) .. (b == "" and "80" or b) end
  for i = 1, table.getn(OwOTailsPresets) do if look(OwOTailsPresets[i].code) == look(code) then return OwOTailsPresets[i], i end end
end

-- What this character wears: their saved choice, "0" for no tail, or nil if they never chose.
function T.Saved() return OwOTailLoad(T.Key() .. ".tail") end
-- The tail somebody has who never chose one: made for them, or worked out by the DLL for everybody in the guild.
function T.Default()
  local made, guild = OwOTailsDefaults[UnitName("player")], OwOTailGuild()
  return made or (guild == "*" or (GetGuildInfo("player")) == guild) and OwOTailAuto("player") or nil
end
function T.Wear(code)
  if code then OwOTail("player", code) else OwOTail("player", "default") end
  code = code or T.Default() or "0"
  if T.SetButtonIcon then T.SetButtonIcon(code) end
end

-- The character, dressing and inspect windows show what their player wears; looked up again twice a second while they are open.
function T.Watch(name, unit)
  local m = getglobal(name)
  if not m or not m.SetUnit then return end
  local w = T.mirrors and T.mirrors[name] or CreateFrame("Frame", nil, m)
  T.mirrors = T.mirrors or {} T.mirrors[name] = w
  w.wait = 0
  w:SetScript("OnShow", function() this.wait = 0 end)
  w:SetScript("OnUpdate", function()
    this.wait = this.wait - arg1
    if this.wait > 0 then return end
    this.wait = .5
    local code = OwOTailLook(unit and unit() or "player")
    if code ~= this.code then this.code = code OwOTailFrame(m, code) end
  end)
end
T.Watch("CharacterModelFrame") T.Watch("DressUpModel")
function T.WatchInspect() T.Watch("InspectModelFrame", function() return InspectFrame and InspectFrame.unit or "target" end) end
T.WatchInspect()      -- its window is an addon that loads when first used
T.loads = T.loads or CreateFrame("Frame")
T.loads:RegisterEvent("ADDON_LOADED")
T.loads:SetScript("OnEvent", function() if arg1 == "Blizzard_InspectUI" then T.WatchInspect() end end)

-- ------------------------------------------------------------------------------------------------ editing
function T.Changed(auto)   -- the look was edited; the DLL hears about it at most ten times a second
  T.look.own = auto and 0 or 1
  T.dirty = true
  T.Refresh()
end
function T.Push()
  T.dirty = false
  local f = T.shown
  if not f then return end
  local code = T.off and "0" or T.Encode(T.look)
  OwOTailFrame(f.model, code, T.poses[T.pose][3])
  OwOTail("player", code)
end
function T.Refresh()
  local f = T.shown
  if not f then return end
  local p = not T.off and T.PresetOf(T.Encode(T.look))
  for i = 1, table.getn(f.rows) do local r = f.rows[i] r.Refresh() if (T.options[i].tab or 1) == T.tab then r:Show() else r:Hide() end end
  for i = 1, table.getn(T.tabs) do if i == T.tab then f.tabs[i]:LockHighlight() else f.tabs[i]:UnlockHighlight() end end
  T.Label(f.poseButton, "Pose: " .. T.poses[T.pose][1])
  for i = 1, table.getn(f.icons) do
    local b = f.icons[i]
    if p and b.preset == p then b.glow:Show() else b.glow:Hide() end
  end
  if f.title then f.title:SetText(T.off and "No tail" or p and p.name or "Your own design") end
  if f.text then f.text:SetText(T.off and "Nothing to see here. Pick a species to get a tail." or p and p.text or "One of a kind.") end
  if f.portrait then
    if p then f.portrait:SetTexture(p.icon) f.lastIcon = p.icon elseif f.lastIcon then f.portrait:SetTexture(f.lastIcon) end
  end
  for i = 1, table.getn(f.poses) do
    if i == T.pose then f.poses[i]:LockHighlight() else f.poses[i]:UnlockHighlight() end
  end
end
function T.Keep(old, new)   -- another tail, but the same habits and ears
  if not old then return end
  for _, k in ipairs({"rest", "wag", "ear", "mark", "bare"}) do new[k] = old[k] end
  for i = 8, 13 do new.slide[i] = old.slide[i] end
  new.own = 1
end
function T.Use(code)   -- a species
  local old = T.look
  T.look = T.Decode(code)
  T.Keep(old, T.look)
  if string.len(code) >= 46 then local l = T.Decode(code) T.look.ear, T.look.mark, T.look.bare = l.ear, l.mark, l.bare for i = 8, 13 do T.look.slide[i] = l.slide[i] end end   -- a set with ears
  T.off = false
  T.Changed()
end
function T.Step(opt, d)
  local kind, key, l = opt[1], opt[2], T.look
  T.off = false
  if key == "own" then   -- back to the automatic one, or keep what is there
    if l.own == 0 then return T.Changed() end
    local code = T.Default()
    if not code then return UIErrorsFrame:AddMessage("Automatic tails are for members of " .. OwOTailGuild() .. ".", 1, .1, .1) end
    T.look = T.Decode(code)
    return T.Changed(true)
  elseif kind == "choice" then
    local list = T[key .. "s"]
    repeat l[key] = math.mod(l[key] + d + table.getn(list), table.getn(list)) until list[l[key] + 1]
    if key == "wag" and T.shown then OwOTailWag(T.shown.model, l.wag < 3 and "wag" or "none", 3, .8) end
  elseif kind == "color" then
    local at = d > 0 and 0 or 1
    for i = 1, table.getn(T.palette) do if T.palette[i] == l.color[key] then at = i end end
    l.color[key] = T.palette[math.mod(at - 1 + d + table.getn(T.palette), table.getn(T.palette)) + 1]
  else
    l.slide[key] = math.max(0, math.min(255, l.slide[key] + d * 13))
  end
  T.Changed()
end
function T.Random()
  local p = OwOTailsPresets[math.random(table.getn(OwOTailsPresets))]
  local l = T.Decode(p.code)
  T.Keep(T.look, l)
  repeat l.pattern = math.random(0, table.getn(T.patterns) - 1) until T.patterns[l.pattern + 1]
  for i = 1, 3 do l.color[i] = T.palette[math.random(table.getn(T.palette))] end
  l.slide[1], l.slide[2], l.slide[7] = math.random(80, 170), math.random(90, 180), math.random(60, 220)
  T.look, T.off = l, false
  T.Changed()
end
-- The same tail in the character's own colours.
function T.Match()
  local code = OwOTailAuto("player", T.Encode(T.look))
  if not code then return UIErrorsFrame:AddMessage("Can't tell the colours of this body.", 1, .1, .1) end
  T.look, T.off = T.Decode(code), false
  T.Changed()
end
-- A little box with the tail's code: copy it, or paste somebody else's.
function T.Code()
  local b = T.codebox
  if not b then
    b = CreateFrame("Frame", "OwOTailsCode", UIParent)
    T.codebox = b
    b:SetWidth(470) b:SetHeight(128) b:EnableMouse(true)
    b:SetBackdrop({bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background", edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border", tile = true, tileSize = 32, edgeSize = 32, insets = {left = 11, right = 12, top = 12, bottom = 11}})
    local bg = T.Tex(b, "BORDER", {.04, .04, .05, .85}) bg:SetPoint("TOPLEFT", b, "TOPLEFT", 11, -11) bg:SetPoint("BOTTOMRIGHT", b, "BOTTOMRIGHT", -11, 11)
    b.text = T.Text(b, "GameFontHighlight") b.text:SetPoint("TOP", b, "TOP", 0, -20)
    local e = CreateFrame("EditBox", nil, b)
    b.edit = e
    e:SetWidth(410) e:SetHeight(24) e:SetPoint("TOP", b, "TOP", 0, -46)
    e:SetFontObject(ChatFontNormal) e:SetAutoFocus(false) e:SetMaxLetters(60)
    local back = T.Tex(b, "ARTWORK", {.25, .22, .16, .9}) back:SetPoint("TOPLEFT", e, "TOPLEFT", -6, 0) back:SetPoint("BOTTOMRIGHT", e, "BOTTOMRIGHT", 6, 0)
    e:SetScript("OnEscapePressed", function() b:Hide() end)
    e:SetScript("OnEnterPressed", function() T.UseCode(b.edit:GetText()) end)
    b.ok = T.Button(b, "Use this code", 120, 22, "panel", function() T.UseCode(b.edit:GetText()) end) b.ok:SetPoint("BOTTOMRIGHT", b, "BOTTOM", -4, 18)
    b.no = T.Button(b, "Close", 120, 22, "panel", function() b:Hide() end) b.no:SetPoint("BOTTOMLEFT", b, "BOTTOM", 4, 18)
  end
  local f = T.shown
  b:SetParent(f) b:ClearAllPoints() b:SetPoint("CENTER", f, "CENTER", 0, 0)
  b:SetFrameStrata("FULLSCREEN_DIALOG") b:SetFrameLevel(20) for _, c in ipairs({b.edit, b.ok, b.no}) do c:SetFrameStrata("FULLSCREEN_DIALOG") c:SetFrameLevel(24) end
  b.text:SetText("Ctrl+C copies your tail. Ctrl+V pastes a friend's.") b.text:SetTextColor(1, 1, 1)
  b:Show()
  b.edit:SetText(T.Encode(T.look))
  b.edit:SetFocus() b.edit:HighlightText()
  -- The client draws nothing for text set before the box has been laid out, and skips text it already had: so clear it
  -- in one frame and fill it again in a later one.
  local t, n = b.edit:GetText(), 0
  b:SetScript("OnUpdate", function()
    n = n + 1
    if n == 2 then this.edit:SetText("") end
    if n < 4 then return end
    this:SetScript("OnUpdate", nil)
    this.edit:SetText(t) this.edit:HighlightText()
  end)
end
function T.UseCode(s)
  local l = T.Decode((string.gsub(s or "", "%s", "")))
  if not l then T.codebox.text:SetText("That isn't a tail code.") T.codebox.text:SetTextColor(1, .3, .3) return end
  T.look, T.off = l, false
  T.codebox:Hide()
  T.Changed()
end
-- The two extra buttons, in each layout's own style.
function T.Extras(p, w, h, kind)
  local m, c = T.Button(p, "Match my hair", w, h, kind, T.Match), T.Button(p, "Tail code", w, h, kind, T.Code)
  T.Tip(m, "Match my hair", "Gives this tail the colours of your hair, or of your skin if the tail has no fur.")
  T.Tip(c, "Tail code", "Copy your tail as a short text, or paste one.")
  return m, c
end
function T.PickColor(key)
  local r, g, b = T.RGB(T.look.color[key])
  local c = ColorPickerFrame
  c:Hide()
  c.func, c.cancelFunc, c.hasOpacity, c.opacityFunc = nil, nil, nil, nil
  c:SetColorRGB(r, g, b)
  c.previousValues = {T.look.color[key]}
  c.func = function()
    local x, y, z = ColorPickerFrame:GetColorRGB()
    T.off = false
    T.look.color[key] = math.floor(x * 255 + .5) * 65536 + math.floor(y * 255 + .5) * 256 + math.floor(z * 255 + .5)
    T.Changed()
  end
  c.cancelFunc = function(v) T.look.color[key] = v[1] T.Changed() end
  T.Front(c)
  c:Show()
  if ColorPickerPlusFrame then T.Front(ColorPickerPlusFrame) end   -- the addon shows its own window instead, made on first use
end
-- Lifts another window over the full-screen layouts until the menu closes.
T.lifted = {}
function T.Front(f)
  if not T.lifted[f] then T.lifted[f] = f:GetFrameStrata() end
  f:SetFrameStrata("FULLSCREEN_DIALOG")
end

function T.Accept()
  OwOTailSave(T.Key() .. ".tail", T.off and "0" or T.look.own == 0 and "" or T.Encode(T.look))
  if T.sync then T.sync.Share(0) end
  T.Close()
end
function T.Close()
  local f = T.shown
  T.shown, T.dirty = nil, false
  if T.codebox then T.codebox:Hide() end
  if f then f:Hide() end
  if ColorPickerFrame then ColorPickerFrame:Hide() end
  for w, strata in pairs(T.lifted) do w:SetFrameStrata(strata) T.lifted[w] = nil end
  T.Wear(T.Saved())
end
function T.SetPose(i)
  local f, p = T.shown, T.poses[i]
  if f then f.list:Hide() end
  if p.mood then if f then OwOTailWag(f.model, p.mood, 4, 1) end return end
  T.pose = i
  if not f then return end
  f.model:SetUnit("player")
  f.poseAt = GetTime()
  f.poseIn = .1       -- the model has to load before it can play anything
  T.Push()
  OwOTailWag(f.model, p[4] or "none", 5, .85)
  T.Refresh()
end
function T.Face(f, on)   -- each layout has its own character: turn it only when that changes
  if f and on ~= (f.front or false) then f.front = on f.facing = on and .45 or 2.4 end
end
function T.SetTab(i)   -- the ears are looked at from the front
  local f = T.shown
  T.Face(f, i == 2)
  T.tab = i
  if f and f.model then T.Place(f) end
  T.Refresh()
end

-- ------------------------------------------------------------------------------------------------ pieces
function T.Tex(f, layer, file, w, h, l, r, t, b)
  local x = f:CreateTexture(nil, layer)
  if type(file) == "table" then x:SetTexture(file[1], file[2], file[3], file[4] or 1) else x:SetTexture(file) end
  if w then x:SetWidth(w) x:SetHeight(h) end
  if l then x:SetTexCoord(l, r, t, b) end
  return x
end
function T.Text(f, font, s, layer)
  local x = f:CreateFontString(nil, layer or "OVERLAY", font)
  if s then x:SetText(s) end
  return x
end
function T.Tip(b, title, text)
  b:SetScript("OnEnter", function()
    GameTooltip:SetOwner(this, "ANCHOR_RIGHT")
    GameTooltip:SetText(title, 1, .82, 0)
    if text then GameTooltip:AddLine(text, 1, 1, 1, 1) end
    GameTooltip:SetFrameStrata("TOOLTIP")
    GameTooltip:Show()
    if this.over then this.over:Show() end
  end)
  b:SetScript("OnLeave", function() GameTooltip:Hide() if this.over then this.over:Hide() end end)
end
local ARROWS = {
  glue = {"Interface\\Glues\\Common\\Glue-LeftArrow-Button-", "Interface\\Glues\\Common\\Glue-RightArrow-Button-", "Highlight", 32},
  book = {"Interface\\Buttons\\UI-SpellbookIcon-PrevPage-", "Interface\\Buttons\\UI-SpellbookIcon-NextPage-", nil, 26},
}
function T.Arrow(p, d, opt, kind)
  local b, a = CreateFrame("Button", nil, p), ARROWS[kind]
  if a then
    local base = d < 0 and a[1] or a[2]
    b:SetWidth(a[4]) b:SetHeight(a[4])
    b:SetNormalTexture(base .. "Up")
    b:SetPushedTexture(base .. "Down")
    b:SetHighlightTexture(a[3] and base .. a[3] or "Interface\\Buttons\\UI-Common-MouseHilight")
  else   -- flat
    b:SetWidth(24) b:SetHeight(24)
    local n = T.Tex(b, "ARTWORK", {1, 1, 1, .06}) n:SetAllPoints(b)
    local h = T.Tex(b, "HIGHLIGHT", {1, .82, .3, .25}) h:SetAllPoints(b)
    local t = T.Text(b, "GameFontNormal", d < 0 and "<" or ">") t:SetPoint("CENTER", b, "CENTER", 0, 0)
  end
  b:SetScript("OnClick", function() PlaySound("igMainMenuOptionCheckBoxOn") T.Step(opt, d) end)
  return b
end

-- One option. st: w, h, arrows ("glue", "book", "flat"), font, box = function(row) draws behind the label,
-- side = label left and value right of the middle, slider = real sliders.
function T.Row(p, opt, st)
  local r = CreateFrame("Frame", nil, p)
  r:SetWidth(st.w) r:SetHeight(st.h)
  local kind, key = opt[1], opt[2]
  local prev, next = T.Arrow(r, -1, opt, st.arrows), T.Arrow(r, 1, opt, st.arrows)
  next:SetPoint("RIGHT", r, "RIGHT", 0, 0)
  if st.together then prev:SetPoint("RIGHT", next, "LEFT", 3, 0) else prev:SetPoint("LEFT", r, "LEFT", st.side and st.labelw or 0, 0) end
  local mid = CreateFrame("Button", nil, r)
  if st.together then mid:SetPoint("LEFT", r, "LEFT", 0, 0) mid:SetPoint("RIGHT", prev, "LEFT", 0, 0) else mid:SetPoint("LEFT", prev, "RIGHT", 2, 0) mid:SetPoint("RIGHT", next, "LEFT", -2, 0) end
  mid:SetHeight(st.h - 4)
  if st.box then st.box(mid) end
  local label = T.Text(r, st.font)
  if st.side then label:SetPoint("LEFT", r, "LEFT", 4, 0) label:SetText(opt[3]) end
  local value = T.Text(mid, st.valuefont or st.font)
  value:SetPoint("CENTER", mid, "CENTER", 0, st.dy or 0)
  if kind == "color" then
    local edge = T.Tex(mid, "ARTWORK", {0, 0, 0, 1})
    local sw = T.Tex(mid, "OVERLAY", {1, 1, 1, 1}, st.side and 60 or 14, 14)
    if st.side then sw:SetPoint("CENTER", mid, "CENTER", 0, 0) else sw:SetPoint("RIGHT", mid, "RIGHT", -10, st.dy or 0) value:SetPoint("CENTER", mid, "CENTER", -8, st.dy or 0) end
    edge:SetPoint("TOPLEFT", sw, "TOPLEFT", -1, 1) edge:SetPoint("BOTTOMRIGHT", sw, "BOTTOMRIGHT", 1, -1)
    mid:SetScript("OnClick", function() T.PickColor(key) end)
    r.Refresh = function() sw:SetTexture(T.RGB(T.look.color[key])) if not st.side then value:SetText(opt[3]) end end
  elseif kind == "choice" then
    mid:SetScript("OnClick", function() T.Step(opt, 1) end)
    r.Refresh = function() local n = T[key .. "s"][T.look[key] + 1] value:SetText(st.side and n or opt[3] .. ": " .. n) end
  elseif st.slider then
    prev:Hide() next:Hide()
    local s = CreateFrame("Slider", nil, r)
    s:SetOrientation("HORIZONTAL")
    s:SetPoint("LEFT", r, "LEFT", st.labelw + 2, 0) s:SetPoint("RIGHT", r, "RIGHT", -44, 0)
    s:SetHeight(16)
    s:SetMinMaxValues(0, 255) s:SetValueStep(1)
    st.slider(s)
    value:ClearAllPoints() value:SetPoint("RIGHT", r, "RIGHT", -2, 0)
    mid:EnableMouse(false)
    s:SetScript("OnValueChanged", function()
      if r.busy then return end
      T.look.slide[key] = this:GetValue()
      T.off = false
      T.Changed()
    end)
    T.Tip(s, opt[3], opt[4])
    r.Refresh = function() r.busy = true s:SetValue(T.look.slide[key]) r.busy = nil value:SetText(opt[5](T.look.slide[key])) end
  else
    mid:SetScript("OnClick", function() T.look.slide[key] = 128 if key < 3 then T.look.slide[key] = 116 end T.Changed() end)
    r.Refresh = function() local n = opt[5](T.look.slide[key]) value:SetText(st.side and n or opt[3] .. ": " .. n) end
  end
  T.Tip(mid, opt[3], opt[4])
  return r
end

-- The tabs and the options of all of them; place(frame, i) puts something in line i, 0 being the tabs.
function T.Rows(f, p, st, kind, place)
  local bar, n = CreateFrame("Frame", nil, p), {0, 0, 0}
  bar:SetWidth(st.w) bar:SetHeight(24) place(bar, 0)
  f.tabs = {}
  for i = 1, 3 do
    local t = i
    f.tabs[i] = T.Button(bar, T.tabs[i], st.w / 3 - 2, 24, kind, function() PlaySound("igMainMenuOptionCheckBoxOn") T.SetTab(t) end)
    f.tabs[i]:SetPoint("LEFT", bar, "LEFT", (i - 1) * st.w / 3 + 1, 0)
  end
  for i = 1, table.getn(T.options) do
    local r, t = T.Row(p, T.options[i], st), T.options[i].tab or 1
    n[t] = n[t] + 1
    place(r, n[t])
    table.insert(f.rows, r)
  end
end

function T.Icon(f, parent, i, size)
  local p = OwOTailsPresets[i]
  local b = CreateFrame("Button", nil, parent)
  b:SetWidth(size) b:SetHeight(size)
  b.preset = p
  local t = T.Tex(b, "ARTWORK", p.icon) t:SetAllPoints(b)
  b:SetHighlightTexture("Interface\\Buttons\\ButtonHilight-Square")
  b.glow = T.Tex(b, "OVERLAY", "Interface\\Buttons\\CheckButtonHilight")
  b.glow:SetAllPoints(b) b.glow:SetBlendMode("ADD") b.glow:Hide()
  b:SetScript("OnClick", function() PlaySound("igMainMenuOptionCheckBoxOn") T.Use(this.preset.code) end)
  T.Tip(b, p.name, p.text)
  table.insert(f.icons, b)
  return b
end

-- Buttons: "glue" (character creation), "panel" (ordinary), "flat"
function T.Button(p, text, w, h, kind, click)
  local b
  if kind == "panel" then
    b = CreateFrame("Button", nil, p, "UIPanelButtonTemplate")
    b:SetText(text)
  else
    b = CreateFrame("Button", nil, p)
    if kind == "glue" then
      local base = "Interface\\Glues\\Common\\Glue-Panel-Button-"
      local function set(f, file, blend) local t = T.Tex(b, "BACKGROUND", base .. file, nil, nil, 0, .578125, 0, .75) t:SetAllPoints(b) if blend then t:SetBlendMode("ADD") end f(b, t) end
      set(b.SetNormalTexture, "Up") set(b.SetPushedTexture, "Down") set(b.SetHighlightTexture, "Highlight", true)
    else
      local n = T.Tex(b, "BACKGROUND", {.13, .11, .09, .95}) n:SetAllPoints(b)
      local e = T.Tex(b, "BORDER", {.75, .6, .3, .9}, 1, 1) e:SetPoint("BOTTOMLEFT", b, "BOTTOMLEFT") e:SetPoint("BOTTOMRIGHT", b, "BOTTOMRIGHT")
      local g = T.Tex(b, "HIGHLIGHT", {1, .82, .4, .22}) g:SetAllPoints(b)
    end
    b.label = T.Text(b, "GameFontNormal", text)
    b.label:SetPoint("CENTER", b, "CENTER", 0, kind == "glue" and 3 or 0)
  end
  b:SetWidth(w) b:SetHeight(h)
  b:SetScript("OnClick", function() PlaySound("igMainMenuOptionCheckBoxOn") click() end)
  return b
end

-- Zooming goes to the middle of the body, and to the head while the ears are chosen
T.heads = {Gnome = .15, Goblin = .2, Dwarf = .3, NightElf = .65, Troll = .6}
function T.Place(f)
  local _, race = UnitRace("player")
  f.model:SetPosition(f.zoom, 0, (f.modelz or 0) - (T.tab == 2 and math.max(0, f.zoom) * (T.heads[race] or .5) or 0))
end

-- The character, turned by dragging, zoomed with the wheel. drag: the frame that takes the mouse.
function T.Preview(f, drag)
  local m = CreateFrame("DressUpModel", nil, f)
  f.model, f.facing, f.zoom = m, 2.4, 0
  drag:EnableMouse(true) drag:EnableMouseWheel(true)
  drag:SetScript("OnMouseDown", function() f.turn = GetCursorPosition() end)
  drag:SetScript("OnMouseUp", function() f.turn = nil end)
  drag:SetScript("OnMouseWheel", function() f.zoom = math.max(-1, math.min(2.5, f.zoom + arg1 * .2)) T.Place(f) end)
  m:SetScript("OnUpdate", function()
    if f.turn then local x = GetCursorPosition() f.facing = f.facing + (x - f.turn) * .01 f.turn = x end
    if f.spin then f.facing = f.facing + f.spin * arg1 end
    m:SetFacing(f.facing)
    if f.poseIn then
      f.poseIn = f.poseIn - arg1
      if f.poseIn <= 0 then f.poseIn = nil T.Place(f) end
    end
    T.wait = (T.wait or 0) + arg1
    if T.dirty and T.wait > .1 then T.wait = 0 T.Push() end
  end)
  -- these frames only play what is set on every update; 0 is the idle they play by themselves
  m:SetScript("OnUpdateModel", function()
    local s = T.poses[T.pose][2]
    if T.still then return this:SetSequenceTime(T.pose == 1 and 66 or s, 0) end
    if s > 0 then OwOTailPlay(this, s, (GetTime() - (f.poseAt or 0)) * 1000) end
  end)
  return m
end
function T.Turner(f, p, d, tex)
  local b = CreateFrame("Button", nil, p)
  b:SetWidth(50) b:SetHeight(50)
  local base = "Interface\\Glues\\CharacterCreate\\UI-RotationRight-Big-"
  for file, set in pairs({Up = b.SetNormalTexture, Down = b.SetPushedTexture}) do
    local t = T.Tex(b, "ARTWORK", base .. file) t:SetAllPoints(b)
    if d > 0 then t:SetTexCoord(1, 0, 0, 1) end
    set(b, t)
  end
  b:SetHighlightTexture("Interface\\Buttons\\UI-Common-MouseHilight")
  b:SetScript("OnMouseDown", function() f.spin = 2.5 * d end)
  b:SetScript("OnMouseUp", function() f.spin = nil end)
  return b
end

function T.New(name, full)
  -- the fullscreen ones have no parent: always 768 units high, like the login screens, whatever the UI scale
  local f = CreateFrame("Frame", "OwOTails" .. name, not full and UIParent or nil)
  f.rows, f.icons, f.poses = {}, {}, {}
  f:SetFrameStrata(full and "FULLSCREEN" or "DIALOG")
  f:Hide()
  f:EnableMouse(true)
  if full then
    f:SetScale(1) f:SetAllPoints(UIParent)
    local bg = T.Tex(f, "BACKGROUND", {0, 0, 0, 1})
    bg:SetPoint("TOPLEFT", f, "TOPLEFT", -4, 4) bg:SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", 4, -4)
  end
  f:SetScript("OnHide", function() if T.shown == this then T.Close() end end)
  local id = T.Text(f, "GameFontDisableSmall", "build " .. OwOTailBuild())
  id:SetPoint("BOTTOMLEFT", f, "BOTTOMLEFT", full and 6 or 14, full and 3 or 9) id:SetAlpha(.6)
  tinsert(UISpecialFrames, "OwOTails" .. name)   -- Escape
  return f
end
function T.Label(b, text) if b.label then b.label:SetText(text) else b:SetText(text) end end
-- What the character does: a button that opens a list, above it or below.
function T.PoseBar(f, p, w, h, kind, down)
  local b = T.Button(p, "Pose", w, h, kind, function() if f.list:IsVisible() then f.list:Hide() else f.list:Show() end end)
  f.poseButton = b
  local mark = b:CreateTexture(nil, "OVERLAY") mark:SetTexture("Interface\\ChatFrame\\UI-ChatIcon-ScrollDown-Up") mark:SetWidth(20) mark:SetHeight(20) mark:SetPoint("RIGHT", b, "RIGHT", -8, kind == "glue" and 3 or 0)
  local l, cols, n = CreateFrame("Frame", nil, p), 3, table.getn(T.poses)
  f.list = l
  l:SetWidth(cols * 92 + 20) l:SetHeight(math.ceil(n / cols) * 22 + 28) l:EnableMouse(true) T.Above(l, f, 40)
  l:SetBackdrop({bgFile = "Interface\\Tooltips\\UI-Tooltip-Background", edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border", tile = true, tileSize = 16, edgeSize = 16, insets = {left = 4, right = 4, top = 4, bottom = 4}})
  l:SetBackdropColor(.06, .05, .05, 1) l:SetBackdropBorderColor(.6, .5, .3)
  if down then l:SetPoint("TOP", b, "BOTTOM", 0, -2) else l:SetPoint("BOTTOM", b, "TOP", 0, 2) end
  local first = 1
  while not T.poses[first].mood do first = first + 1 end
  for i = 1, n do
    local k = i
    local c = T.Button(l, T.poses[i][1], 90, 20, "flat", function() PlaySound("igMainMenuOptionCheckBoxOn") T.SetPose(k) end)
    c:SetPoint("TOPLEFT", l, "TOPLEFT", 10 + math.mod(i - 1, cols) * 92, -10 - math.floor((i - 1) / cols) * 22 - (i >= first and 8 or 0))
    f.poses[i] = c
  end
  l:Hide() l:SetScript("OnHide", function() l:Hide() end)
  return b
end
function T.StyleBar(p, w, h, kind, gap, down)
  local first, last
  for i = 1, table.getn(T.styles) do
    local s = T.styles[i]
    local b = T.Button(p, s[2], w, h, kind, function() T.Open(s[1]) end)
    if last then if down then b:SetPoint("TOP", last, "BOTTOM", 0, -(gap or 2)) else b:SetPoint("LEFT", last, "RIGHT", gap or 2, 0) end end
    first, last = first or b, b
  end
  return first
end
-- The place the character stands in: the character creation scene of their race.
local SCENES = {Human = "UI_Human", Dwarf = "UI_Dwarf", Gnome = "UI_Gnome", NightElf = "UI_NightElf", Orc = "UI_Orc", Troll = "UI_Orc", Tauren = "UI_Tauren", Scourge = "UI_Scourge", Goblin = "UI_Goblin", BloodElf = "UI_BloodElf", HighElf = "UI_BloodElf"}
function T.Scene(f)
  local _, race = UnitRace("player")
  local s = SCENES[race] or "UI_Human"
  local m = CreateFrame("Model", nil, f)
  m:SetAllPoints(f)
  local function load() m:SetModel("Interface\\Glues\\Models\\" .. s .. "\\" .. s .. ".mdx") m:SetCamera(0) m:SetSequence(0) end
  m:SetScript("OnShow", load)
  m:SetScript("OnUpdateModel", function() end)
  f.scene = m
  return m
end
function T.Above(f, base, n) f:SetFrameLevel(base:GetFrameLevel() + n) end

-- ------------------------------------------------------------------------------------------------ layouts
local PANEL = {bgFile = "Interface\\Tooltips\\UI-Tooltip-Background", edgeFile = "Interface\\Glues\\Common\\TextPanel-Border", tile = true, tileSize = 32, edgeSize = 32, insets = {left = 8, right = 4, top = 4, bottom = 8}}

-- 2004 character creation: banners with the species, arrows below, stories on the right
T.build.classic = function()
  local f = T.New("Classic", true)
  T.Scene(f)
  local stage = CreateFrame("Frame", nil, f) stage:SetAllPoints(f) T.Above(stage, f, 3)
  local m = T.Preview(f, stage)
  m:SetPoint("TOP", f, "TOP", 0, -40) m:SetPoint("BOTTOM", f, "BOTTOM", 0, 60) m:SetWidth(700) T.Above(m, f, 2)
  local logo = T.Text(stage, "GameFontNormalHuge", "Choose your tail") logo:SetPoint("TOP", f, "TOP", 0, -26)

  local p = CreateFrame("Frame", nil, stage)
  p:SetWidth(268) p:SetHeight(716) p:SetPoint("TOPLEFT", f, "TOPLEFT", 20, -20)
  p:EnableMouse(true)
  local bg = T.Tex(p, "BACKGROUND", "Interface\\Glues\\CharacterCreate\\UI-CharacterCreate-Background")
  bg:SetPoint("TOPLEFT", p, "TOPLEFT", 6, -4) bg:SetPoint("BOTTOMRIGHT", p, "BOTTOMRIGHT", -6, 6) bg:SetVertexColor(.09, .09, .19)
  local border = "Interface\\Glues\\CharacterCreate\\UI-CharacterCreate-OuterBorder"
  local e1 = T.Tex(p, "BORDER", border, 268, 240, 0, .875, 0, .9375) e1:SetPoint("BOTTOM", p, "BOTTOM")
  local e2 = T.Tex(p, "BORDER", border, 268, 238, 0, .875, 0, .9) e2:SetPoint("BOTTOM", e1, "TOP")
  local e3 = T.Tex(p, "BORDER", border, 268, 238, 0, .875, .9375, 0) e3:SetPoint("BOTTOM", e2, "TOP")
  local ban = "Interface\\Glues\\CharacterCreate\\UI-CharacterCreate-Banners"
  local groups = {"Cats", "Dogs", "Critters", "Others"}
  for g = 1, 4 do
    local red = math.mod(g, 2) == 0
    local b = T.Tex(p, "ARTWORK", ban, 62, 308, red and 144 / 256 or 52 / 256, red and 210 / 256 or 116 / 256, 0, 308 / 512)
    b:SetPoint("TOPLEFT", p, "TOPLEFT", 10 + (g - 1) * 62, -30)
    local t = T.Text(p, "GameFontNormal", groups[g]) t:SetPoint("BOTTOM", b, "TOP", 0, 4)
    local n = 0
    for i = 1, table.getn(OwOTailsPresets) do
      if OwOTailsPresets[i].group == groups[g] then
        local ic = T.Icon(f, p, i, 42)
        ic:SetPoint("CENTER", b, "TOP", 0, -31 - n * 45)
        n = n + 1
      end
    end
  end
  local lf = "Interface\\Glues\\CharacterCreate\\CharacterCreate-LabelFrame"
  local st = {w = 236, h = 28, arrows = "glue", font = "GameFontHighlightSmall", together = true, dy = 1, box = function(b)
    local l = T.Tex(b, "BACKGROUND", lf, 25, 58, 0, .1953125, 0, 1) l:SetPoint("LEFT", b, "LEFT", -12, -2)
    local r = T.Tex(b, "BACKGROUND", lf, 25, 58, .8046875, 1, 0, 1) r:SetPoint("RIGHT", b, "RIGHT", 10, -2)
    local c = T.Tex(b, "BACKGROUND", lf, 5, 58, .1953125, .8046875, 0, 1) c:SetPoint("LEFT", l, "RIGHT") c:SetPoint("RIGHT", r, "LEFT")
  end}
  T.Rows(f, p, st, "glue", function(r, i) r:SetPoint("TOP", p, "TOP", 0, -332 - i * 25.2) end)
  T.Button(p, "Randomize", 146, 32, "glue", T.Random):SetPoint("BOTTOM", p, "BOTTOM", 0, 16)

  local s = CreateFrame("Frame", nil, stage)
  s:SetWidth(250) s:SetHeight(170) s:SetPoint("TOPRIGHT", f, "TOPRIGHT", -20, -24)
  s:SetBackdrop(PANEL) s:SetBackdropColor(.09, .09, .19) s:SetBackdropBorderColor(.5, .5, .5) s:EnableMouse(true)
  f.portrait = T.Tex(s, "OVERLAY", OwOTailsPresets[1].icon, 46, 46) f.portrait:SetPoint("TOPLEFT", s, "TOPLEFT", -4, 8)
  f.title = T.Text(s, "GameFontNormalLarge") f.title:SetPoint("TOPLEFT", s, "TOPLEFT", 50, -14)
  f.text = T.Text(s, "GameFontHighlight") f.text:SetPoint("TOPLEFT", s, "TOPLEFT", 18, -48) f.text:SetWidth(216) f.text:SetJustifyH("LEFT")
  local s2 = CreateFrame("Frame", nil, stage)
  s2:SetWidth(250) s2:SetHeight(248) s2:SetPoint("TOP", s, "BOTTOM", 0, -12)
  s2:SetBackdrop(PANEL) s2:SetBackdropColor(.09, .09, .19) s2:SetBackdropBorderColor(.5, .5, .5) s2:EnableMouse(true)
  T.Text(s2, "GameFontNormalLarge", "See it move"):SetPoint("TOPLEFT", s2, "TOPLEFT", 20, -16)
  T.PoseBar(f, s2, 200, 32, "glue", true):SetPoint("TOP", s2, "TOP", 0, -44)
  T.Text(s2, "GameFontNormalLarge", "Screen style"):SetPoint("TOPLEFT", s2, "TOPLEFT", 20, -112)
  T.StyleBar(s2, 150, 27, "glue", 0, true):SetPoint("TOP", s2, "TOP", 0, -134)
  local l = T.Turner(f, stage, -1) l:SetPoint("BOTTOM", f, "BOTTOM", -16, 14)
  T.Turner(f, stage, 1):SetPoint("LEFT", l, "RIGHT", -19, 0)
  local back = T.Button(stage, "Back", 130, 34, "glue", T.Close) back:SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -50, 20)
  local ok = T.Button(stage, "Accept", 170, 40, "glue", T.Accept) ok:SetPoint("BOTTOM", back, "TOP", 0, 4)
  local none = T.Button(stage, "No tail", 130, 34, "glue", function() T.off = true T.Changed() end) none:SetPoint("BOTTOM", ok, "TOP", 0, 4)
  local mt, cd = T.Extras(stage, 150, 34, "glue") mt:SetPoint("BOTTOM", none, "TOP", 0, 4) cd:SetPoint("BOTTOM", mt, "TOP", 0, 0)
  return f
end

-- Modern: one tall panel on the right, sliders, thin gold lines
T.build.modern = function()
  local f = T.New("Modern", true)
  local shade = T.Tex(f, "BORDER", {1, 1, 1, 1}) shade:SetAllPoints(f) shade:SetGradientAlpha("VERTICAL", .03, .03, .05, 1, .13, .15, .2, 1)
  local stage = CreateFrame("Frame", nil, f) stage:SetAllPoints(f) T.Above(stage, f, 3)
  local m = T.Preview(f, stage)
  m:SetPoint("TOPLEFT", f, "TOPLEFT", 0, -50) m:SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -380, 70) f.zoom = -.5 T.Above(m, f, 2)
  local p = CreateFrame("Frame", nil, stage)
  p:SetWidth(380) p:SetPoint("TOPRIGHT", f, "TOPRIGHT") p:SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT") p:EnableMouse(true)
  local bg = T.Tex(p, "BACKGROUND", {.05, .045, .04, .92}) bg:SetAllPoints(p)
  local line = T.Tex(p, "ARTWORK", {.75, .6, .3, .9}, 2, 2) line:SetPoint("TOPLEFT", p, "TOPLEFT") line:SetPoint("BOTTOMLEFT", p, "BOTTOMLEFT")
  f.title = T.Text(p, "GameFontNormalHuge") f.title:SetPoint("TOPLEFT", p, "TOPLEFT", 24, -22)
  f.text = T.Text(p, "GameFontHighlightSmall") f.text:SetPoint("TOPLEFT", f.title, "BOTTOMLEFT", 0, -6) f.text:SetWidth(336) f.text:SetHeight(26) f.text:SetJustifyH("LEFT") f.text:SetJustifyV("TOP")
  for i = 1, table.getn(OwOTailsPresets) do
    T.Icon(f, p, i, 38):SetPoint("TOPLEFT", p, "TOPLEFT", 24 + math.mod(i - 1, 8) * 42.5, -88 - math.floor((i - 1) / 8) * 46)
  end
  local function rule(y) local t = T.Tex(p, "ARTWORK", {.75, .6, .3, .35}, 336, 1) t:SetPoint("TOPLEFT", p, "TOPLEFT", 24, y) end
  local st = {w = 336, h = 27, arrows = "flat", font = "GameFontNormal", valuefont = "GameFontHighlight", side = true, labelw = 116,
    box = function(b) local t = T.Tex(b, "BACKGROUND", {1, 1, 1, .05}) t:SetAllPoints(b) end,
    slider = function(s)
      local bar = T.Tex(s, "BACKGROUND", {1, 1, 1, .18}, 1, 3) bar:SetPoint("LEFT", s, "LEFT") bar:SetPoint("RIGHT", s, "RIGHT")
      local t = T.Tex(s, "ARTWORK", {1, .82, .35, 1}, 8, 16) s:SetThumbTexture(t)
    end}
  rule(-236)
  T.Rows(f, p, st, "flat", function(r, i) r:SetPoint("TOPLEFT", p, "TOPLEFT", 24, -241 - i * 28.4 - (i > 0 and 8 or 0)) end)
  rule(-273)
  T.Button(p, "Randomize", 164, 24, "flat", T.Random):SetPoint("BOTTOMLEFT", p, "BOTTOMLEFT", 24, 60)
  T.Button(p, "No tail", 164, 24, "flat", function() T.off = true T.Changed() end):SetPoint("BOTTOMRIGHT", p, "BOTTOMRIGHT", -20, 60)
  local mt, cd = T.Extras(p, 164, 24, "flat") mt:SetPoint("BOTTOMLEFT", p, "BOTTOMLEFT", 24, 88) cd:SetPoint("BOTTOMRIGHT", p, "BOTTOMRIGHT", -20, 88)
  T.Button(p, "Cancel", 164, 34, "flat", T.Close):SetPoint("BOTTOMLEFT", p, "BOTTOMLEFT", 24, 22)
  T.Button(p, "Accept", 164, 34, "flat", T.Accept):SetPoint("BOTTOMRIGHT", p, "BOTTOMRIGHT", -20, 22)
  T.PoseBar(f, stage, 200, 28, "flat"):SetPoint("BOTTOM", f, "BOTTOM", -190, 26)
  T.StyleBar(stage, 96, 22, "flat", 6):SetPoint("TOPLEFT", f, "TOPLEFT", 20, -18)
  return f
end

-- Turtle's barbershop: its own frame art and banner over the character creation scene
T.build.barber = function()
  local f = T.New("Barber", true)
  T.Scene(f)
  local stage = CreateFrame("Frame", nil, f) stage:SetAllPoints(f) T.Above(stage, f, 3)
  local m = T.Preview(f, stage)
  m:SetPoint("TOP", f, "TOP", 0, -150) m:SetPoint("BOTTOM", f, "BOTTOM", 0, 50) m:SetWidth(700) T.Above(m, f, 2) f.zoom, f.modelz = -.7, -.12   -- the head and ears stay under the banner
  local art, bart = "Interface\\Barbershop\\UI-Barbershop", "Interface\\Barbershop\\UI-Barbershop-Banner"
  local ban = CreateFrame("Frame", nil, stage) ban:SetWidth(381) ban:SetHeight(210) ban:SetPoint("TOP", f, "TOP", 2, 5)
  T.Tex(ban, "BACKGROUND", bart, nil, nil, 0, .744, 0, .82):SetAllPoints(ban)
  f.title = ban:CreateFontString(nil, "OVERLAY") f.title:SetFont("Fonts\\FRIZQT__.TTF", 16) f.title:SetTextColor(1, .82, 0) f.title:SetShadowOffset(1, -1)
  f.title:SetPoint("TOP", ban, "TOP", 0, -101)
  -- the frame art cut in three, so the middle can grow
  local function board(w, h)
    local b = CreateFrame("Frame", nil, stage) b:SetWidth(w) b:SetHeight(h) b:EnableMouse(true)
    local k = w / 265
    local t = T.Tex(b, "BACKGROUND", art, w, 82 * k, 0, .5176, 0, .16) t:SetPoint("TOP", b, "TOP")
    local d = T.Tex(b, "BACKGROUND", art, w, 89 * k, 0, .5176, .45, .6235) d:SetPoint("BOTTOM", b, "BOTTOM")
    local c = T.Tex(b, "BACKGROUND", art, w, 1, 0, .5176, .16, .45) c:SetPoint("TOP", t, "BOTTOM") c:SetPoint("BOTTOM", d, "TOP")
    return b
  end
  local p = board(330, 610) p:SetPoint("RIGHT", f, "RIGHT", -40, -20)
  local st = {w = 208, h = 30, arrows = "book", font = "GameFontHighlightSmall", box = function(b) local t = T.Tex(b, "BACKGROUND", {.12, .07, .02, .55}) t:SetPoint("TOPLEFT", b, "TOPLEFT", 0, -3) t:SetPoint("BOTTOMRIGHT", b, "BOTTOMRIGHT", 0, 3) end}
  T.Rows(f, p, st, "panel", function(r, i) r:SetPoint("TOP", p, "TOP", 0, -72 - i * 29.4) end)
  T.Button(p, "Random", 86, 24, "panel", T.Random):SetPoint("BOTTOM", p, "BOTTOM", -46, 106)
  T.Button(p, "No tail", 86, 24, "panel", function() T.off = true T.Changed() end):SetPoint("BOTTOM", p, "BOTTOM", 46, 106)
  T.Button(p, "Okay", 86, 24, "panel", T.Accept):SetPoint("BOTTOM", p, "BOTTOM", -46, 78)
  T.Button(p, "Exit", 86, 24, "panel", T.Close):SetPoint("BOTTOM", p, "BOTTOM", 46, 78)
  local q = board(330, 480) q:SetPoint("LEFT", f, "LEFT", 40, -20)
  for i = 1, table.getn(OwOTailsPresets) do
    T.Icon(f, q, i, 37):SetPoint("TOPLEFT", q, "TOPLEFT", 65 + math.mod(i - 1, 5) * 41, -78 - math.floor((i - 1) / 5) * 45)
  end
  local mt, cd = T.Extras(q, 102, 24, "panel") mt:SetPoint("BOTTOM", q, "BOTTOM", -53, 148) cd:SetPoint("BOTTOM", q, "BOTTOM", 53, 148)
  f.text = q:CreateFontString(nil, "OVERLAY") f.text:SetFont("Fonts\\FRIZQT__.TTF", 11) f.text:SetTextColor(.16, .09, .02)
  f.text:SetWidth(196) f.text:SetPoint("BOTTOM", q, "BOTTOM", 0, 78) f.text:SetHeight(64)
  T.PoseBar(f, stage, 200, 24, "panel"):SetPoint("BOTTOM", f, "BOTTOM", 0, 18)
  T.StyleBar(stage, 90, 22, "panel", 4):SetPoint("TOPLEFT", f, "TOPLEFT", 16, -14)
  return f
end

-- A small window you can move, with the world still visible
T.build.window = function()
  local f = T.New("Window", false)
  f:SetWidth(720) f:SetHeight(560) f:SetPoint("CENTER", UIParent, "CENTER", 0, 10)
  f:SetBackdrop({bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background", edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border", tile = true, tileSize = 32, edgeSize = 32, insets = {left = 11, right = 12, top = 12, bottom = 11}})
  f:SetMovable(true) f:SetClampedToScreen(true) f:RegisterForDrag("LeftButton")
  f:SetScript("OnDragStart", function() this:StartMoving() end)
  f:SetScript("OnDragStop", function() this:StopMovingOrSizing() end)
  local head = T.Tex(f, "ARTWORK", "Interface\\DialogFrame\\UI-DialogBox-Header", 280, 64) head:SetPoint("TOP", f, "TOP", 0, 12)
  T.Text(f, "GameFontNormal", "OwO Tails"):SetPoint("TOP", head, "TOP", 0, -14)
  local x = CreateFrame("Button", nil, f, "UIPanelCloseButton") x:SetPoint("TOPRIGHT", f, "TOPRIGHT", -5, -5) x:SetScript("OnClick", T.Close)
  local INSET = {bgFile = "Interface\\Tooltips\\UI-Tooltip-Background", edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border", tile = true, tileSize = 16, edgeSize = 16, insets = {left = 4, right = 4, top = 4, bottom = 4}}
  local v = CreateFrame("Frame", nil, f) v:SetWidth(320) v:SetHeight(330) v:SetPoint("TOPLEFT", f, "TOPLEFT", 22, -36)
  v:SetBackdrop(INSET) v:SetBackdropColor(.05, .05, .08, 1) v:SetBackdropBorderColor(.5, .5, .5)
  local m = T.Preview(f, v) m:SetPoint("TOPLEFT", v, "TOPLEFT", 5, -5) m:SetPoint("BOTTOMRIGHT", v, "BOTTOMRIGHT", -5, 5) T.Above(m, v, 1)
  T.PoseBar(f, f, 200, 22, "panel"):SetPoint("TOP", v, "BOTTOM", 0, -4)
  for i = 1, table.getn(OwOTailsPresets) do
    T.Icon(f, f, i, 25):SetPoint("TOPLEFT", v, "BOTTOMLEFT", math.mod(i - 1, 12) * 26.8, -32 - math.floor((i - 1) / 12) * 30)
  end
  f.title = T.Text(f, "GameFontNormalLarge") f.title:SetPoint("TOPLEFT", f, "TOPLEFT", 360, -38)
  f.text = T.Text(f, "GameFontHighlightSmall") f.text:SetPoint("TOPLEFT", f.title, "BOTTOMLEFT", 0, -4) f.text:SetWidth(330) f.text:SetHeight(26) f.text:SetJustifyH("LEFT") f.text:SetJustifyV("TOP")
  local st = {w = 336, h = 28, arrows = "book", font = "GameFontNormalSmall", valuefont = "GameFontHighlightSmall", side = true, labelw = 96, slider = function(s)
    s:SetBackdrop({bgFile = "Interface\\Buttons\\UI-SliderBar-Background", edgeFile = "Interface\\Buttons\\UI-SliderBar-Border", tile = true, tileSize = 8, edgeSize = 8, insets = {left = 3, right = 3, top = 6, bottom = 6}})
    s:SetThumbTexture("Interface\\Buttons\\UI-SliderBar-Button-Horizontal")
  end}
  T.Rows(f, f, st, "panel", function(r, i) r:SetPoint("TOPLEFT", f, "TOPLEFT", 358, -88 - i * 28.8) end)
  T.StyleBar(f, 82, 22, "panel", 2):SetPoint("BOTTOMLEFT", f, "BOTTOMLEFT", 20, 20)
  T.Button(f, "Randomize", 82, 22, "panel", T.Random):SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -188, 52)
  T.Button(f, "No tail", 82, 22, "panel", function() T.off = true T.Changed() end):SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -104, 52)
  local mt, cd = T.Extras(f, 100, 22, "panel") mt:SetPoint("BOTTOMLEFT", f, "BOTTOMLEFT", 20, 52) cd:SetPoint("LEFT", mt, "RIGHT", 4, 0)
  T.Button(f, "Accept", 82, 22, "panel", T.Accept):SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -104, 20)
  T.Button(f, "Cancel", 82, 22, "panel", T.Close):SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -20, 20)
  return f
end

-- ------------------------------------------------------------------------------------------------ open
function T.Open(style)
  if not T.build[style] then style = OwOTailLoad("style") end
  if not T.build[style] then style = "classic" end
  local old = T.shown
  if not old then
    local saved = T.Saved()
    local code = saved or T.Default()
    T.look = T.Decode(code) or T.Decode(OwOTailsPresets[1].code)
    T.off = code == "0"
    T.look.own = saved and 1 or 0
  end
  if T.codebox then T.codebox:Hide() end
  T.shown = nil          -- switching layouts keeps the edits
  if old then old:Hide() end
  if not T.frames[style] then T.frames[style] = T.build[style]() end
  OwOTailSave("style", style)
  T.shown = T.frames[style]
  T.shown:Show()
  T.Face(T.shown, T.tab == 2)
  T.SetPose(T.pose)
end

SLASH_OWOWAG1 = "/wag"
SlashCmdList["OWOWAG"] = function() OwOTailWag("player", "wag", 5, 1) if T.sync then T.sync.Wag() end end
-- The secret word itself is not in here, only what it adds up to.
function T.IsSecret(m)
  local a, b = 7, 11
  for i = 1, string.len(m) do local c = string.byte(m, i) a, b = math.mod(a * 131 + c, 2147483647), math.mod(b * 137 + c, 2147483629) end
  return a == 1495592536 and b == 690609824
end
function T.Unlock()
  if not T.secret then
    T.secret = true OwOTailSave(T.Key() .. ".secret", "1")
    T.Personal() T.Close()
    for _, n in ipairs({"Classic", "Modern", "Barber", "Window"}) do local f = getglobal("OwOTails" .. n) if f then f:Hide() setglobal("OwOTails" .. n, nil) end end
    T.frames = {}      -- the screens are built again, with one more tail
  end
  DEFAULT_CHAT_FRAME:AddMessage("OwO Tails: you found the Mishi set! Its tail, fur and ears are now on this character's lists.", .82, .55, .9)
  if not T.shown then T.Open("") end
  for _, p in ipairs(OwOTailsPresets) do if p.secret then T.off = false T.Use(p.code) end end
end
SLASH_OWOTAILS1, SLASH_OWOTAILS2 = "/tails", "/owotails"
SlashCmdList["OWOTAILS"] = function(m)
  m = string.lower(m or "")
  if m == "test" and OwOTailTest then return OwOTailTest.Open() end
  if m == "guild" and T.sync then return T.sync.List() end
  if T.IsSecret(m) then return T.Unlock() end
  if T.shown and m == "" then T.Close() else T.Open(m) end
end

for name, code in pairs(OwOTailsDefaults) do OwOTailDefault(name, code) end
T.Wear(T.Saved())
