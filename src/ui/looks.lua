-- OwOTails: presets, which are whole looks with a name and a small portrait. Embedded in OwOTails.dll, run after menu.lua.
-- They stand in OwOTails.ini, the same for all characters: looks=3,1 and look3=<picture>;<code>;<name>. The pictures are in Interface\AddOns\OwOTails\looks\.
-- A whole look is one text too: OWO1, then parts with a letter in front, each after a "~": T the tail code, W the worgen, S fur, eyes and makeup, H a tauren's own fur,
-- E the worgen's ears, O a worgen in other forms too, R Running Wild, C the heads, M what the opacities were mixed from. Parts nobody knows are left out.
local T = OwOTails
T.LOOKS = "Interface\\AddOns\\OwOTails\\looks\\"
local ROWS, PARTS = 6, {["W"] = ".worgen", ["S"] = ".skin", ["H"] = ".hide", ["E"] = ".wears", ["O"] = ".over", ["R"] = ".wild", ["C"] = ".head", ["M"] = ".mixes"}

function T.LookCode()
  local o = T.form
  local function some(s) return s == "" and "0" or s end
  local s = "OWO1~T" .. T.Encode(T.look) .. "~W" .. o.wolf .. ":" .. o.coat .. ":" .. o.wolftail .. ":" .. o.shift .. ":" .. T.PickCode() .. "~S" .. string.gsub(some(T.SkinCode()), "_", ".") .. "~E" .. some(T.EarsCode()) .. "~R" .. o.wild      -- chats take a "_" for something else
  if T.tauren then s = s .. "~H" .. string.gsub(some(T.HideCode()), "_", ".") end
  if T.shifter then s = s .. "~O" .. o.over end
  if T.HeadNow() > 0 then s = s .. "~C" .. T.HeadNow() end
  local m = "" for id, x in pairs(T.mixes) do m = m .. string.format("%s:%06X:%d:%06X,", id, x[1], x[2] * 100 + .5, x[3]) end
  return m == "" and s or s .. "~M" .. m
end
-- What a code holds: {look, form, mixes, has = the parts in it}, nil if it is none. A plain tail code has only a look; a look is missing if this character can't wear that tail.
function T.ReadLook(code)
  code = string.gsub(code or "", "%s", "")
  local plain = T.Decode(code)
  if plain then return {look = plain, has = {}} end
  if string.sub(code, 1, 5) ~= "OWO1~" then return end
  local has, source = {}, {}
  for k, v in string.gfind(string.sub(code, 5), "~(%u)([^~]+)") do has[k] = v if PARTS[k] then source[PARTS[k]] = (k == "S" or k == "H") and string.gsub(v, "%.", "_") or v end end
  if not has.T or string.sub(has.T, 1, 3) ~= "T1:" or not string.find(has.W or "", "^[01]:%d:[012]:[01]") then return end
  local look, form, was, mixes = T.Decode(has.T), T.form, T.look, T.mixes
  T.source = source      -- what the character has saved is read from here for a moment
  T.look = look or was
  local fine = pcall(function() T.LoadForm() T.LoadMixes() end)
  local p = {look = look, form = T.form, mixes = T.mixes, has = has}
  T.source, T.look, T.form, T.mixes = nil, was, form, mixes
  T.SkinList() T.PickLists()
  return fine and p or nil
end
-- Puts it on, in the menu: nobody else sees it before Accept. only: which tabs' part of it, nil for all. What doesn't fit this character stays as it is.
function T.TakeLook(p, only)
  local own, l, o, a, b = T.IsOwn(), T.look, T.form, p.look, p.form
  if own then T.SetOwn() end
  local function on(i) return not only or only[i] end
  local function keys(to, from, ...) for _, k in ipairs(arg) do to[k] = from[k] end end
  local function some(kind, to, from, i, n) for k = i, n do to[k] = from[k] if kind then T.mixes[kind .. k] = p.mixes and p.mixes[kind .. k] end end end
  if a then
    local mine = l.when
    if on(1) then
      keys(l, a, "shape", "pattern") some("c", l.color, a.color, 1, 3) some(nil, l.slide, a.slide, 1, 7) l.slide[19] = a.slide[19]
      if a.when == 2 or mine == 2 then l.when = a.when end      -- whether there is a tail at all
    end
    if on(2) then keys(l, a, "ear", "mark", "bare", "eown") some("c", l.color, a.color, 7, 9) some(nil, l.slide, a.slide, 8, 13) end
    if on(3) then keys(l, a, "collar", "bell", "ring", "tag", "words", "font", "ink") some("c", l.color, a.color, 4, 6) some(nil, l.slide, a.slide, 14, 18) end
    if on(4) then keys(l, a, "rest", "beast", "wag", "voice", "sounds") if a.when ~= 2 and l.when ~= 2 then l.when = a.when end end
    l.own = 1
  end
  if b then
    if on(5) then
      keys(o, b, "wolf", "coat", "wolftail", "shift", "wild") T.peek = nil
      if T.shifter and p.has.O and o.over ~= b.over then o.over, T.ticked = b.over, true end
      if T.opened.chimera then o.chead = b.chead end
    end
    if on(6) and T.cata then
      keys(o, b, "wface", "wmane", "wbeard", "wear", "pupil", "glow", "wearfur", "earnew", "strong", "wears") for _, k in ipairs(T.paints) do o[k] = b[k] end
      some("h", o.hues, b.hues, 11, 24)
    end
    if on(7) and T.cata then keys(o, b, "wfur", "pattern", "skinkind", "ramp", "free", "bottom", "top", "claws") some("h", o.hues, b.hues, 1, 10) some("h", o.hues, b.hues, 25, 25) if T.hasbeard then o.top = 0 end end
    if on(7) and T.tauren and p.has.H then o.other = b.other end
  end
  T.SkinList() T.PickLists()
  if own then T.SetOwn(1) end
  if b and on(5) and o.wolf == 1 and T.tab < 5 then T.SetTab(5) end      -- where they are to be seen as one
  T.Changed() T.SetPose(T.pose)
  T.skinat, T.skinend = GetTime() + .2, GetTime() + 6
end

-- ------------------------------------------------------------------------------------------------ the list
local function number() local n = 0 for id in string.gfind(OwOTailLoad("looks") or "", "%d+") do n = math.max(n, tonumber(id)) end return n end
function T.LoadLooks()      -- always from the file: another of your characters may have added one
  T.looks = {}
  for id in string.gfind(OwOTailLoad("looks") or "", "%d+") do
    local _, _, pic, code, name = string.find(OwOTailLoad("look" .. id) or "", "^([%w_]*);([^;]*);(.+)$")
    if name then table.insert(T.looks, {id = tonumber(id), pic = pic, code = code, name = name}) end
  end
  table.sort(T.looks, function(x, y) local a, b = string.lower(x.name), string.lower(y.name) if a == b then return x.id < y.id end return a < b end)
end
function T.KeepLook(l)
  local s = l.pic .. ";" .. l.code .. ";" .. l.name
  OwOTailSave("look" .. l.id, s)
  if OwOTailLoad("look" .. l.id) ~= s then return end
  local list = OwOTailLoad("looks") or ""
  if not string.find("," .. list .. ",", "," .. l.id .. ",", 1, true) then OwOTailSave("looks", (list == "" and "" or list .. ",") .. l.id) end
  return true
end
function T.DropLook(l)
  local s = "" for id in string.gfind(OwOTailLoad("looks") or "", "%d+") do if tonumber(id) ~= l.id then s = s .. (s == "" and "" or ",") .. id end end
  OwOTailSave("looks", s) OwOTailSave("look" .. l.id, "")
  if l.pic ~= "" then OwOTailShot(l.pic, 0) end
end
function T.LookName(s) s = string.gsub(string.gsub(s or "", "[%c|;\"]", ""), "^%s*(.-)%s*$", "%1") return string.sub(s, 1, 40) end
function T.LookNamed(name) for _, l in ipairs(T.looks) do if string.lower(l.name) == string.lower(name) then return l end end end
function T.LookOf(id) for _, l in ipairs(T.looks or {}) do if l.id == id then return l end end end
-- The icon and a few words for a line of the list
T.lookseen = {}
function T.LookWords(code)
  local s = T.lookseen[code]
  if s then return s[1], s[2] end
  local p, icon, words = T.ReadLook(code), "Interface\\Icons\\INV_Misc_QuestionMark", "Can't be worn by this character"
  if p then
    words = "A tail this character can't have"
    if p.look then
      local known = T.PresetOf(T.Encode(p.look))
      for _, q in ipairs(OwOTailsPresets) do local d = not known and T.Decode(q.code) if d and d.shape == p.look.shape then known = {icon = q.icon} break end end
      if known then icon = known.icon end
      words = p.look.when == 2 and "No tail" or known and known.name or (T.shapes[p.look.shape + 1] or "Own") .. " tail"
    end
    if p.form and p.form.wolf == 1 then words = words .. ", worgen" end
  end
  T.lookseen[code] = {icon, words}
  return icon, words
end

-- ------------------------------------------------------------------------------------------------ the portrait
-- The game's own round portrait of the character, who wears what is in the menu. It takes a moment: the game waits until all textures are there.
T.shooter = T.shooter or CreateFrame("Frame")
T.shooter:Hide()
function T.Shoot(id)
  if not OwOTailShot then return end
  local s = T.shooter
  if not s.pic then s.pic = s:CreateTexture(nil, "ARTWORK") end
  if s.step == 4 then T.posing = nil end
  s.id, s.stamp, s.tab, s.stop, s.next, s.step = id, T.Stamp(), nil, GetTime() + 12, 0, 1
  s:Show()
end
function T.ShootDone(pic)
  local s = T.shooter
  local l = T.LookOf(s.id)
  if s.turned and T.shown then s.step, s.calm = 4, GetTime() + .6 else s:Hide() end
  if pic and l then
    local old = l.pic l.pic = pic T.KeepLook(l)
    if old ~= "" and old ~= pic then OwOTailShot(old, 0) end
  elseif pic then OwOTailShot(pic, 0) end
  if s.turned then s.turned = nil T.posing = T.shown and true T.WearForm(true) end      -- the game tells of the new body a moment later: the preview needn't start over for that
  OwOTailShot("new")      -- and the game's windows get theirs again
  T.LooksRefresh()
end
T.shooter:SetScript("OnUpdate", function()
  local s, now = this, GetTime()
  if now < s.next then return end
  if s.step == 4 then if not T.shown or now > s.calm then T.posing = nil s:Hide() end return end
  s.next = now + .1
  if not T.shown or now > s.stop or T.Stamp() ~= s.stamp or not T.LookOf(s.id) then return T.ShootDone() end
  if s.tab ~= T.tab then s.tab, s.step = T.tab, 1 end      -- another tab may show another body
  if s.step == 1 then
    if T.skinat or T.dirty then return end      -- its fur is still being made
    local o = T.form
    if T.IsWolf() ~= (o.wolf == 1) then s.turned = true T.posing = true OwOTailForm(UnitName("player"), o.coat + 1, o.wolftail, o.wolf, 0, 1, T.PickCode()) end
    s.step, s.next = 2, now + .5
  elseif s.step == 2 then OwOTailShot("new") s.step = 3
  else
    SetPortraitTexture(s.pic, "player")
    local pic = string.format("p%d_%d_%d", s.id, time(), math.mod(math.floor(now * 10), 10))      -- never the same name twice: the game remembers a picture by its name
    if OwOTailShot(pic) then T.ShootDone(pic) end
  end
end)

-- ------------------------------------------------------------------------------------------------ the window
T.only = {true, true, true, true, true, true, true}
local AT = {OwOTailsWindow = {"TOPLEFT", 352, -30}, OwOTailsClassic = {"TOPLEFT", 20, -24}, OwOTailsModern = {"RIGHT", -20, 10}, OwOTailsBarber = {"RIGHT", -35, -10}}
function T.LooksSay(s, bad) local b = T.looksbox b.say:SetText(s or "") if bad then b.say:SetTextColor(1, .35, .3) else b.say:SetTextColor(.75, .75, .7) end end
-- Asks by itself: the first click changes its words, a second one within a few seconds does it.
local function sure(b, words, ask, go)
  if b.asked and GetTime() < b.asked then b.asked = nil T.Label(b, words) return go() end
  b.asked, b.words = GetTime() + 4, words T.Label(b, ask)
end
local function calm() for _, b in ipairs({T.looksbox.save, T.looksbox.del}) do if b.asked then b.asked = nil T.Label(b, b.words) end end end
function T.LookPick(id)
  local b, l = T.looksbox, T.LookOf(id)
  calm() b.sel = l and id
  if l then b.name:SetText(l.name) end
  b.name:ClearFocus()
  T.LooksRefresh()
end
function T.LookSave()
  local b, name = T.looksbox, T.LookName(T.looksbox.name:GetText())
  T.LoadLooks()
  if name == "" then local n = number() + 1 name = "Look " .. n while T.LookNamed(name) do n = n + 1 name = "Look " .. n end end
  local old = T.LookNamed(name)
  local function go()
    local l = old or {id = number() + 1, pic = ""}
    l.code, l.name = T.LookCode(), name
    if not T.KeepLook(l) then return T.LooksSay("OwOTails.ini can't be written, so it wasn't saved.", true) end
    T.LoadLooks() T.LookPick(l.id) T.LooksShow(l.id) T.LooksSay("Saved.") T.Shoot(l.id)
  end
  if old and old.code ~= T.LookCode() then T.LooksSay("There is one with this name already.") return sure(b.save, "Save", "Replace it?", go) end
  go()
end
function T.LookLoad()
  local l = T.LookOf(T.looksbox.sel) if not l then return end
  local p, all, any = T.ReadLook(l.code), true, false
  for i = 1, 7 do all, any = all and T.only[i], any or T.only[i] end
  if not p then return T.LooksSay("This character can't wear it.", true) end
  if not any then return T.LooksSay("Tick at least one part to load.", true) end
  T.TakeLook(p, T.only)
  T.LooksSay(not p.look and "Its tail isn't for this character. The rest is on." or "It's on. Accept keeps it.")
  if all and p.look and p.form and (l.pic == "" or not OwOTailShot(l.pic, 1)) then T.Shoot(l.id) end
end
function T.LookRename()
  local b = T.looksbox local l, name = T.LookOf(b.sel), T.LookName(b.name:GetText())
  if not l then return end
  if name == "" or name == l.name then b.name:SetFocus() b.name:HighlightText() return T.LooksSay("Type its new name above, then press Rename.") end
  local other = T.LookNamed(name)
  if other and other ~= l then return T.LooksSay("There is one with this name already.", true) end
  l.name = name T.KeepLook(l) T.LoadLooks() T.LookPick(l.id) T.LooksShow(l.id) T.LooksSay("Renamed.")
end
function T.LookDelete()
  local l = T.LookOf(T.looksbox.sel) if not l then return end
  sure(T.looksbox.del, "Delete", "Really?", function() T.DropLook(l) T.LoadLooks() T.looksbox.name:SetText("") T.LookPick() T.LooksSay("Deleted.") end)
end
function T.LooksShow(id)      -- moves the list so that it can be seen
  local b = T.looksbox
  for i, l in ipairs(T.looks) do if l.id == id then if i <= b.top then b.top = i - 1 elseif i > b.top + ROWS then b.top = i - ROWS end end end
  T.LooksRefresh()
end
function T.LooksRefresh()
  local b = T.looksbox
  if not b or not T.looks then return end
  local n = table.getn(T.looks) local most = math.max(0, n - ROWS)
  b.top = math.max(0, math.min(most, b.top))
  b.busy = true b.bar:SetMinMaxValues(0, most) b.bar:SetValue(b.top) b.busy = nil
  T.Show(b.bar, most > 0) T.Show(b.none, n == 0)
  for i = 1, ROWS do
    local r, l = b.rows[i], T.looks[b.top + i]
    r.look = l
    if l then
      local icon, words = T.LookWords(l.code)
      local pic = l.pic ~= "" and OwOTailShot and OwOTailShot(l.pic, 1) and T.LOOKS .. l.pic
      r.pic:SetTexture(pic or icon) r.icon:SetTexture(icon) T.Show(r.icon, pic) T.Show(r.edge, pic)
      r.name:SetText(l.name) r.text:SetText(words)
      if l.id == b.sel then r:LockHighlight() r.name:SetTextColor(1, 1, 1) else r:UnlockHighlight() r.name:SetTextColor(1, .82, 0) end
      r:Show()
    else r:Hide() end
  end
  for i, c in ipairs(b.only) do c:SetChecked(T.only[i]) end
  for _, c in ipairs({b.load, b.ren, b.del, b.copy}) do if b.sel then c:Enable() c:SetAlpha(1) else c:Disable() c:SetAlpha(.5) end end
end
function T.LooksBox()
  local b = CreateFrame("Frame", "OwOTailsLooks", UIParent)
  T.looksbox = b
  b.rows, b.only, b.top, b.all = {}, {}, 0, {}
  b:SetWidth(344) b:SetHeight(500) b:EnableMouse(true) b:EnableMouseWheel(true)
  b:SetBackdrop({bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background", edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border", tile = true, tileSize = 32, edgeSize = 32, insets = {left = 11, right = 12, top = 12, bottom = 11}})
  local bg = T.Tex(b, "BORDER", {.04, .04, .05, .92}) bg:SetPoint("TOPLEFT", b, "TOPLEFT", 11, -11) bg:SetPoint("BOTTOMRIGHT", b, "BOTTOMRIGHT", -11, 11)
  T.Text(b, "GameFontNormalLarge", "Presets"):SetPoint("TOP", b, "TOP", 0, -18)
  local function put(c, level) table.insert(b.all, {c, level or 4}) return c end
  local x = put(CreateFrame("Button", nil, b, "UIPanelCloseButton")) x:SetPoint("TOPRIGHT", b, "TOPRIGHT", -5, -5) x:SetScript("OnClick", function() b:Hide() end)
  local e = put(CreateFrame("EditBox", nil, b))
  b.name = e
  e:SetWidth(202) e:SetHeight(22) e:SetPoint("TOPLEFT", b, "TOPLEFT", 28, -44) e:SetFontObject(ChatFontNormal) e:SetAutoFocus(false) e:SetMaxLetters(40)
  local back = T.Tex(b, "ARTWORK", {.25, .22, .16, .9}) back:SetPoint("TOPLEFT", e, "TOPLEFT", -6, 0) back:SetPoint("BOTTOMRIGHT", e, "BOTTOMRIGHT", 6, 0)
  b.hint = T.Text(e, "GameFontDisableSmall", "Name for this look") b.hint:SetPoint("LEFT", e, "LEFT", 1, 0)
  e:SetScript("OnTextChanged", function() T.Show(b.hint, this:GetText() == "") if T.looks then calm() end end)
  e:SetScript("OnEscapePressed", function() this:ClearFocus() end)
  e:SetScript("OnEnterPressed", function() T.LookSave() end)
  local function button(text, w, click, x, y, tip) local c = put(T.Button(b, text, w, 22, "panel", click)) if y > 0 then c:SetPoint("BOTTOMLEFT", b, "BOTTOMLEFT", x, y) else c:SetPoint("TOPLEFT", b, "TOPLEFT", x, y) end T.Tip(c, text, tip) return c end
  b.save = button("Save", 82, T.LookSave, 240, -44, "Keeps your whole look under this name, as it is in the menu now: tail, ears, collar, habits, worgen, face and fur. All your characters can use it.")
  local list = put(CreateFrame("Frame", nil, b), 1) list:SetPoint("TOPLEFT", b, "TOPLEFT", 20, -72) list:SetWidth(304) list:SetHeight(ROWS * 46 + 6)
  local dark = T.Tex(list, "BACKGROUND", {0, 0, 0, .45}) dark:SetAllPoints(list)
  b.none = T.Text(list, "GameFontDisable", "Nothing saved yet.\n\nType a name above and press Save\nto keep the look you have now.") b.none:SetPoint("CENTER", list, "CENTER", 0, 10)
  for i = 1, ROWS do
    local r = put(CreateFrame("Button", nil, list), 3)
    b.rows[i] = r
    r:SetWidth(284) r:SetHeight(45) r:SetPoint("TOPLEFT", list, "TOPLEFT", 3, -3 - (i - 1) * 46)
    local g = r:CreateTexture(nil, "HIGHLIGHT") g:SetTexture(1, .82, .4, .16) g:SetAllPoints(r) r:SetHighlightTexture(g)
    r.pic = T.Tex(r, "ARTWORK", {0, 0, 0, 0}, 41, 41) r.pic:SetPoint("LEFT", r, "LEFT", 3, 0)
    r.edge = T.Tex(r, "OVERLAY", "Interface\\Minimap\\UI-Minimap-Background", 20, 20) r.edge:SetVertexColor(0, 0, 0)
    r.icon = r:CreateTexture(nil, "OVERLAY") r.icon:SetWidth(16) r.icon:SetHeight(16) r.icon:SetPoint("BOTTOMRIGHT", r.pic, "BOTTOMRIGHT", 2, -1) r.edge:SetPoint("CENTER", r.icon, "CENTER", 0, 0)
    r.name = T.Text(r, "GameFontNormal") r.name:SetPoint("TOPLEFT", r, "TOPLEFT", 52, -8) r.name:SetWidth(228) r.name:SetHeight(14) r.name:SetJustifyH("LEFT")
    r.text = T.Text(r, "GameFontDisableSmall") r.text:SetPoint("TOPLEFT", r.name, "BOTTOMLEFT", 0, -3) r.text:SetWidth(228) r.text:SetHeight(12) r.text:SetJustifyH("LEFT")
    r:SetScript("OnClick", function() PlaySound("igMainMenuOptionCheckBoxOn") T.LooksSay() T.LookPick(this.look.id) end)
    r:SetScript("OnDoubleClick", function() T.LookPick(this.look.id) T.LookLoad() end)
  end
  local s = put(CreateFrame("Slider", nil, list), 3)
  b.bar = s
  s:SetOrientation("VERTICAL") s:SetWidth(12) s:SetPoint("TOPRIGHT", list, "TOPRIGHT", -2, -3) s:SetPoint("BOTTOMRIGHT", list, "BOTTOMRIGHT", -2, 3)
  T.Tex(s, "BACKGROUND", {1, 1, 1, .07}):SetAllPoints(s)
  s:SetThumbTexture(T.Tex(s, "ARTWORK", {.75, .6, .3, .9}, 10, 40)) s:SetMinMaxValues(0, 0) s:SetValueStep(1) s:SetValue(0)
  s:SetScript("OnValueChanged", function() if not b.busy then b.top = math.floor(this:GetValue() + .5) T.LooksRefresh() end end)
  b:SetScript("OnMouseWheel", function() b.top = b.top - arg1 T.LooksRefresh() end)
  T.Text(b, "GameFontNormalSmall", "What Load brings:"):SetPoint("TOPLEFT", b, "TOPLEFT", 22, -360)
  for i = 1, 7 do
    local k, c = i, put(CreateFrame("CheckButton", nil, b, "UICheckButtonTemplate"))
    b.only[i] = c
    c:SetWidth(22) c:SetHeight(22) c:SetPoint("TOPLEFT", b, "TOPLEFT", 20 + math.mod(i - 1, 4) * 76, -374 - math.floor((i - 1) / 4) * 20)
    local t = T.Text(c, "GameFontHighlightSmall", T.tabs[i]) t:SetPoint("LEFT", c, "RIGHT", 0, 1)
    c:SetHitRectInsets(0, -t:GetStringWidth() - 2, 0, 0)
    c:SetScript("OnClick", function() T.only[k] = this:GetChecked() and true or false end)
    T.Tip(c, T.tabs[i], "Untick what should stay as you have it now. Each is what stands on that tab.")
  end
  b.say = T.Text(b, "GameFontNormalSmall") b.say:SetPoint("TOP", b, "TOP", 0, -418) b.say:SetWidth(312) b.say:SetHeight(12)
  b.load = button("Load", 98, T.LookLoad, 21, 42, "Puts it on your character here in the menu. Others see it once you press Accept.")
  b.ren = button("Rename", 98, T.LookRename, 123, 42, "Type the new name at the top first.")
  b.del = button("Delete", 98, T.LookDelete, 225, 42, "Takes it off the list, with its picture.")
  b.copy = button("Copy code", 98, function() local l = T.LookOf(b.sel) if l then T.Code(nil, l.code) end end, 21, 18, "The whole look as one text, for a friend with this version of OwO Tails.")
  b.paste = button("Paste code", 98, function() T.Code(nil, "") end, 123, 18, "Puts on a friend's whole look, or just a tail code. Then you can save it here.")
  button("Close", 98, function() b:Hide() end, 225, 18, "Back to the menu.")
  b:SetScript("OnUpdate", function() for _, c in ipairs({this.save, this.del}) do if c.asked and GetTime() > c.asked then calm() end end end)
  b:SetScript("OnHide", function() calm() b.name:ClearFocus() end)
  b:Hide()
end
function T.Looks()
  if not T.looksbox then T.LooksBox() end
  local b, f = T.looksbox, T.shown
  if b:IsVisible() then return b:Hide() end
  T.LoadLooks()
  local at = AT[f:GetName()] or {"CENTER", 0, 0}
  b:SetParent(f) b:ClearAllPoints() b:SetPoint(at[1], f, at[1], at[2], at[3])
  b:SetFrameStrata("FULLSCREEN_DIALOG") b:SetFrameLevel(2) for _, c in ipairs(b.all) do c[1]:SetFrameStrata("FULLSCREEN_DIALOG") c[1]:SetFrameLevel(2 + c[2]) end      -- under the box for codes
  if not T.LookOf(b.sel) then b.sel = nil end
  T.LooksSay() b:Show() T.LooksRefresh()
end
