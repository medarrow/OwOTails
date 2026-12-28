-- OwOTails: the minimap button, the character sheet button and the "OwO Tails" pages in the client's Options window.
-- Embedded in OwOTails.dll, run once per Lua state after menu.lua. These settings are shared by all characters.
local T = OwOTails

-- ------------------------------------------------------------------------------------------------ settings
-- key = {default, lowest, highest}; the last two only for sliders
T.view = {size = {1, 1, 3}, cone = {1}, sharp = {0}, skins = {0, 0, 2}, previews = {1}, portraits = {1, 0, 2}, who = {1, 1, 3}, words = {1}, worgen = {1}, show = {1}, others = {1}, move = {1}, inraid = {1}, hd = {0}, wag = {1}, autos = {1}, bell = {1}, bells = {1}, bellvol = {100, 0, 200}, bellsvol = {100, 0, 200}, voicevol = {100, 0, 200}, bellsrange = {20, 5, 60}, voicerange = {100, 25, 200}, falloff = {2, 0, 3}, news = {1}, voices = {1}, paw = {1, 0, 2}, pawicon = {1, 1, 3}, most = {15, 1, 40}, range = {40, 10, 100}, moverange = {40, 10, 60}, minimap = {1}, sheet = {1}, angle = {232, 0, 360}}
T.sizes = {"256 x 256", "512 x 512", "1024 x 1024"}      -- furs of a worgen's own. 1024 is more than the game can do without VanillaHelpers
function T.MostSize() local n = OwOTailLarge() return n > 2 and 3 or n end
function T.Get(key)
  local d, v = T.view[key], tonumber(OwOTailLoad("view." .. key) or "")
  if not v then return d[1] end
  if not d[2] then return v ~= 0 and 1 or 0 end
  return math.max(d[2], math.min(key == "size" and T.MostSize() or d[3], v))
end
function T.Set(key, v)
  OwOTailSave("view." .. key, string.format("%d", math.floor((tonumber(v) or T.view[key][1]) + .5)))
  T.Apply()
end
function T.Apply()
  local others = T.Get("others")
  if T.Get("inraid") == 0 and GetNumRaidMembers() > 0 then others = 0 end
  OwOTailView(T.Get("show"), others, T.Get("most"), T.Get("range"), T.Get("moverange"), T.Get("hd"), T.Get("wag"), T.Get("autos"), T.Get("bell"), T.Get("bells"), T.Get("voices"), T.Get("worgen"), T.Get("previews"), T.Get("portraits"), 2 - T.Get("skins"), T.Get("sharp"), T.Get("cone"))
  OwOTailLarge(({1, 2, 4})[T.Get("size")])
  if T.portraits then T.portraits.All() end
  OwOTailLoudness(T.Get("bellvol"), T.Get("bellsvol"), T.Get("voicevol"), T.Get("bellsrange"), T.Get("voicerange"), T.Get("falloff"))
  OwOTailPhysics(T.Get("move"))
  T.paw, T.pawicon, T.who = T.Get("paw"), T.Get("pawicon"), T.Get("who")
  if T.sync and T.sync.ShowAll then T.sync.ShowAll() end
  if T.pawlook then T.pawlook:SetTexture("Interface\\AddOns\\OwOTails\\icons\\Paw" .. T.pawicon) end
  T.PlaceMinimap()
  if T.Get("sheet") == 1 then T.sheet:Show() else T.sheet:Hide() end
end

-- ------------------------------------------------------------------------------------------------ buttons
local function toggle() if T.shown then T.Close() else T.Open() end end
function T.ShowOptions(page)
  if not (GameOptions and OptionsFrame and T.page) then return end
  if T.shown then T.Close() end
  ShowUIPanel(OptionsFrame)
  T.ShowPage(page or T.page)
end
-- The window shows 18 rows of its list at a time and can only open a page whose row is among them.
function T.ShowPage(page)
  for i = 1, table.getn(GameOptions) do
    if GameOptions[i] == page then
      local rows, at = NUM_CATEGORIES_TO_DISPLAY, FauxScrollFrame_GetOffset(OptionsFrameCategoryListScrollFrame)
      if at < i - rows or at >= i then
        OptionsFrameCategoryListScrollFrameScrollBar:SetValue(18 * math.max(0, math.min(i + 2, table.getn(GameOptions)) - rows))
      end
      return OptionsListButton_OnClick(i)
    end
  end
end

local b = CreateFrame("Button", "OwOTailsMinimapButton", Minimap)
T.minimap = b
b.ask = 0
b:SetWidth(31) b:SetHeight(31) b:SetFrameStrata("MEDIUM") b:SetFrameLevel(8)
b:SetHighlightTexture("Interface\\Minimap\\UI-Minimap-ZoomButton-Highlight")
b.icon = T.Tex(b, "BACKGROUND", OwOTailsPresets[1].icon, 20, 20, .06, .94, .06, .94) b.icon:SetPoint("TOPLEFT", b, "TOPLEFT", 7, -5)
T.Tex(b, "OVERLAY", "Interface\\Minimap\\MiniMap-TrackingBorder", 53, 53):SetPoint("TOPLEFT", b, "TOPLEFT", 0, 0)
b:RegisterForClicks("LeftButtonUp", "RightButtonUp")
b:RegisterForDrag("LeftButton")
b:SetScript("OnClick", function() if arg1 == "RightButton" then T.ShowOptions() else toggle() end end)
b:SetScript("OnDragStart", function() this.dragging = true end)
b:SetScript("OnDragStop", function() this.dragging = nil if this.angle then T.Set("angle", this.angle) end end)
-- pfUI's button panel looks for buttons while the game loads, before this one is made, and later only while it is open: ask it to look
-- again, once. Five seconds later, so that a minimap button bag addon gets the button first if there is one.
function T.AskPfui()
  local p = pfUI and pfUI.addonbuttons
  if p and p.ProcessButtons and b:IsVisible() and b:GetParent() == Minimap then pcall(p.ProcessButtons, p) end
end
b:SetScript("OnUpdate", function()
  if this.ask then
    if this.ask == 0 then this.ask = GetTime() + 5 elseif GetTime() >= this.ask and not this.dragging then this.ask = nil return T.AskPfui() end
  end
  if not this.dragging or this:GetParent() ~= Minimap then return end
  local mx, my = Minimap:GetCenter()
  local x, y = GetCursorPosition()
  local s = Minimap:GetEffectiveScale()
  this.angle = math.mod(math.deg(math.atan2(y / s - my, x / s - mx)) + 360, 360)
  T.PlaceMinimap(this.angle)
end)
T.Tip(b, "OwO Tails", "Click: customize your tail.\nRight-click: options.\nDrag: move this button.")
function T.PlaceMinimap(angle)
  if T.Get("minimap") == 0 then b:Hide() b.ask = 0 return end
  b:Show()
  if b:GetParent() ~= Minimap then return end   -- a minimap button bag addon has taken it: leave it there
  local a = math.rad(angle or T.Get("angle"))
  b:ClearAllPoints()
  b:SetPoint("CENTER", Minimap, "CENTER", 80 * math.cos(a), 80 * math.sin(a))
end

-- on the character sheet, in the free corner under the character
local c = CreateFrame("Button", "OwOTailsSheetButton", CharacterModelFrame)
T.sheet = c
c:SetWidth(26) c:SetHeight(26) c:SetPoint("BOTTOMLEFT", CharacterModelFrame, "BOTTOMLEFT", 5, 6)
c:SetFrameLevel(CharacterModelFrame:GetFrameLevel() + 3)
c.icon = T.Tex(c, "ARTWORK", OwOTailsPresets[1].icon) c.icon:SetAllPoints(c)
local edge = T.Tex(c, "OVERLAY", "Interface\\Buttons\\UI-Quickslot2", 44, 44) edge:SetPoint("CENTER", c, "CENTER", 0, 0)
c:SetHighlightTexture("Interface\\Buttons\\ButtonHilight-Square")
c:RegisterForClicks("LeftButtonUp", "RightButtonUp")
c:SetScript("OnClick", function() if arg1 == "RightButton" then T.ShowOptions() else toggle() end end)
T.Tip(c, "OwO Tails", "Click: customize your tail.\nRight-click: options.")

-- the buttons show the tail you wear
function T.SetButtonIcon(code)
  local p = code ~= "0" and T.PresetOf(code)
  if p then b.icon:SetTexture(p.icon) c.icon:SetTexture(p.icon) end
end

-- ------------------------------------------------------------------------------------------------ Options window
-- Turtle builds that window from the global table GameOptions; names are names of global strings, and getters and
-- setters names of global functions. Search, Defaults and Cancel then work by themselves.
T.sample = {      -- played when the slider is let go
  bellvol = function() OwOTailSound("cat", 0, 0) end, bellsvol = function() OwOTailSound("cat", 0, 1) end, voicevol = function() OwOTailSound("meow", 0) end}
if GameOptions then
  local page
  local function add(kind, key, label, desc, depends, unit, choices, step)
    local id, d = "OWOTAILS_" .. string.upper(key), T.view[key]
    local function name() setglobal(id, unit and string.format("%s: %s%s", label, key == "size" and T.sizes[T.Get(key)] or T.Get(key), unit) or label) end
    name()
    setglobal("OwOTailsGet_" .. key, function() return tostring(T.Get(key)) end)
    setglobal("OwOTailsSet_" .. key, function(v)
      T.Set(key, v)
      name()
      if T.sample[key] and arg1 == "LeftButton" and this and this.GetValueStep then T.sample[key]() end      -- let go of the slider: this loud
      -- a slider only shows its ends, so the label has the value
      for i = 1, 20 do
        local r = getglobal("OptionsFrameSlider" .. i)
        if r and r.option and r.option.name == id then
          r.label:SetText(getglobal(id))
          local s = getglobal("OptionsFrameSlider" .. i .. "Control") if key == "size" and s and tonumber(v) and tonumber(v) > T.Get(key) then s:SetValue(T.Get(key)) end      -- not that far
        end
      end
    end)
    if choices then
      setglobal("OwOTails" .. key .. "Dropdown_Init", function()
        local drop, info = getglobal(UIDROPDOWNMENU_INIT_MENU), {}
        for i, text in ipairs(choices) do
          info = {text = text, value = d[2] + i - 1, func = OptionsFrameDropdown_OnValueChanged}
          if T.Get(key) == info.value then info.checked = 1 end
          UIDropDownMenu_AddButton(info)
        end
        UIDropDownMenu_SetSelectedValue(drop, T.Get(key)) UIDropDownMenu_SetText(choices[T.Get(key) - d[2] + 1], drop)
        if key == "pawicon" and not T.pawlook then T.pawlook = T.Tex(drop:GetParent(), "ARTWORK", "Interface\\AddOns\\OwOTails\\icons\\Paw" .. T.Get(key), 26, 26) T.pawlook:SetPoint("RIGHT", drop:GetParent(), "RIGHT", -134, 0) end
      end)
    end
    table.insert(page.options, {name = id, desc = desc, type = kind, identifier = choices and "OwOTails" .. key, getter = "OwOTailsGet_" .. key, setter = "OwOTailsSet_" .. key,
      defaultValue = tostring(d[1]), minval = d[2], maxval = d[3], step = unit and (step or 1) or nil, numberLabels = unit and true or nil,
      dependency = depends and {"OwOTailsGet_" .. depends .. "()", "1"} or nil})
  end
  local function button(func, name, text, go)
    setglobal(name, text)
    setglobal(func, function()      -- Defaults calls this too, for every entry of the page: only a click on the button itself counts
      if not (this and this.GetText and this:GetText() == text) then return end
      HideUIPanel(OptionsFrame)   -- its OnHide brings the game menu back
      HideUIPanel(GameMenuFrame)
      go()
    end)
    table.insert(page.options, {name = name, type = "button", func = func})
  end
  -- a header, and its pages below it, like the client's own "Sound" and "Interface"
  T.pages = {{name = "OwO Tails"}}
  local function start(name) page = {name = name, options = {}} table.insert(T.pages, page) return page end
  T.page = start(GENERAL or "General")
  button("OwOTailsCustomize", "OWOTAILS_CUSTOMIZE", "Customize your tail", function() T.Open() end)
  add("checkbutton", "show", "Show tails", "Show tails on characters in the world. Turn this off if you need every frame per second.")
  add("checkbutton", "others", "Show other players' tails", "Off shows only your own tail.", "show")
  add("dropdown", "who", "Whose tails", "Everyone who has OwO Tails, only friends, your group and your guild, or only your guild.", nil, nil, {"Everyone", "Friends and guild", "Guild only"})
  add("checkbutton", "words", "Strangers' collar text", "Show what players outside your guild, friends and group wrote on their collar. Off shows their name there. Players you ignore always have IGNORED on theirs.", "others")
  add("checkbutton", "cone", "Cone of shame for ignored players", "Everybody on your ignore list wears the plastic cone dogs get from the vet. Only you see it, and they are not told.", "show")
  add("checkbutton", "previews", "In other addons' windows", "Characters in the windows of other addons wear their ears, tail and collar too, such as in portraits and dressing rooms. Off leaves them to the character, dressing and inspect windows of the game.", "show")
  add("dropdown", "portraits", "Round portraits", "The small round pictures on the player, target and party frames. Round 3D makes those live characters, and needs ClassicAPI: without it they stay pictures with ears.", nil, nil, {"Without ears", "With ears", "Round 3D"})
  add("checkbutton", "autos", "Automatic tails", "Everybody in the OwO guild has a tail, also those who don't have OwO Tails, and so does anybody with OwO Tails who hasn't chosen one. Off shows only the tails people chose themselves.", "others")
  add("checkbutton", "worgen", "Show worgen", "Players who turned into a worgen look like one to you. Off shows them as themselves. Your own form is on the Race tab, or type /worgen.", "others")
  add("dropdown", "skins", "Show custom skins", "Furs in colours and patterns that players chose themselves. Lore-friendly shows those that could be from the game or from nature: no neon, no sparkle dogs. Your own you still see. Off: everybody has one of the usual furs for you, you too.", nil, nil, {"All", "Lore-friendly", "Off"})
  add("checkbutton", "wag", "Tails wag", "Tails wag now and then, and react to emotes. Off keeps everybody's tail calm for you.", "show")
  add("dropdown", "paw", "Paw over OwO Tails users", "Shows a paw when your mouse is over somebody who has OwO Tails too: as the cursor, or on their tooltip. The cursors for attacking, casting and looting stay as they are.", nil, nil, {"Off", "Cursor", "Tooltip"})
  add("dropdown", "pawicon", "Paw", "Which paw that is.", nil, nil, {"Furry paw", "Paw print", "Gold paw"})
  add("checkbutton", "minimap", "Minimap button", "Show the tail button on the minimap. /tails always works.")
  add("checkbutton", "sheet", "Character sheet button", "Show the tail button on your character sheet.")
  add("checkbutton", "news", "Update notices", "Show what's new after an update, and tell you when somebody in the guild has a newer version.")
  button("OwOTailsShowNews", "OWOTAILS_SHOWNEWS", "What's new", function() T.News() end)

  start("Performance")
  add("checkbutton", "inraid", "Show them in raids", "Off hides other players' tails while you are in a raid group.", "show")
  add("checkbutton", "hd", "HD tails", "Smooth tails with many more triangles. Off shows low-poly tails that match the game's original 2004 models.", "show")
  add("slider", "most", "Most tails at once", "How many other players can have a tail at the same time. The nearest ones win. Lower is faster.", "show", "")
  add("slider", "range", "Tail distance", "How far away other players' tails are shown. Lower is faster.", "show", " yards")
  add("checkbutton", "sharp", "Sharp textures", "For now this is the face: Cataclysm worgen with a fur, eyes or makeup of their own get a face picture with about 20 times as many pixels, up to 60 yards away. Uses a little more memory for each of them. Off shows the same makeup, less sharp. Needs no other mod.", "show")
  local most = T.MostSize()
  add("slider", "size", "Worgen skin size", "How finely the body of a Cataclysm worgen with a fur of their own is drawn, so that stripes and spots have smooth edges. For now this is only for worgen: tauren and the game's usual furs stay at 256. Larger sizes use more memory for each worgen, at most 12 at a time." .. (most > 2 and "" or most == 2 and "\n\n|cffff80801024 x 1024 is greyed out because it needs the mod VanillaHelpers, which isn't loaded. 512 x 512 works without it.|r" or "\n\n|cffff8080Only 256 for now: another mod already changed the size of all skins.|r"), "show", "")
  -- the client writes 1 and 3 at its ends
  local ends = CreateFrame("Frame", nil, OptionsFrame) ends:SetScript("OnUpdate", function()
    for i = 1, 20 do
      local r = getglobal("OptionsFrameSlider" .. i)
      if not r then return end
      if r.option and r:IsVisible() and r.minval and r.maxval then
        if r.option.name == "OWOTAILS_SIZE" then
          r.minval:SetText("256") r.maxval:SetText("1024") r.owosize = true
          if T.MostSize() < 3 then r.maxval:SetTextColor(.5, .5, .5) end
        elseif r.owosize then r.owosize = nil r.minval:SetText(r.option.minval) r.maxval:SetText(r.option.maxval) r.maxval:SetTextColor(r.minval:GetTextColor()) end
      end
    end
  end)
  add("checkbutton", "move", "Tail physics", "Tails swing, hang and curl up with the body. Off leaves a simple sway, which is faster.", "show")
  add("slider", "moverange", "Physics distance", "Tails further from the camera only sway. Lower is faster.", "move", " yards")

  start("Sounds")
  add("checkbutton", "bell", "My bell jingles", "The bell on your collar makes a sound when it swings.", "show")
  add("slider", "bellvol", "My bell's volume", "How loud your own bell is. Let go of the slider to hear it. The game's own sound volume counts too.", "bell", "%", nil, 5)
  add("checkbutton", "bells", "Other bells jingle", "Hear the bells of other players near you, too.", "others")
  add("slider", "bellsvol", "Other bells' volume", "How loud other players' bells are, right beside you.", "bells", "%", nil, 5)
  add("slider", "bellsrange", "Other bells' distance", "Bells further away from you than this are silent.", "bells", " yards")
  add("checkbutton", "voices", "Hear voices", "Hear characters near you purr, meow, bark, pant and howl, by emote or when they type it in say, yell or guild chat. What your own character does is on the Habits tab of the tail screen.")
  add("slider", "voicevol", "Voices' volume", "How loud purring, meowing, barking, panting, howling and the worgen are.", "voices", "%", nil, 5)
  add("slider", "voicerange", "Voices' distance", "How far voices carry. At 100% you hear a purr up to 30 yards away, a meow 45, a bark 60 and a howl 100.", "voices", "%", nil, 5)
  add("dropdown", "falloff", "Quieter with distance", "How quickly bells and voices get quieter the further away they are. With None they stay nearly as loud until the distance set above, where they fade out.", nil, nil, {"None", "A little", "Normal", "A lot"})
  button("OwOTailsShowCredits", "OWOTAILS_SHOWCREDITS", "Sound credits", function() if T.creditsframe then T.creditsframe:Hide() end T.Credits() end)
  for _, p in ipairs(T.pages) do table.insert(GameOptions, p) end
  if OptionsFrame_UpdateCategories then OptionsFrame_UpdateCategories() end
end

local w = CreateFrame("Frame")
T.watch = w
w:RegisterEvent("RAID_ROSTER_UPDATE") w:RegisterEvent("PLAYER_ENTERING_WORLD")
w:SetScript("OnEvent", function() T.Apply() end)
T.Apply()
T.SetButtonIcon(T.Saved() or T.Default() or "0")
