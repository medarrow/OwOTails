-- OwOTails: tells the guild which tail you wear and learns theirs. Embedded in OwOTails.dll, run after options.lua.
-- Hidden addon messages on the guild channel, prefix "OwOTails": a tail code or "none" is what the sender chose, "0" that they didn't
-- (they have the automatic tail, which every client works out by itself), "?" asks
-- everybody for theirs, "!wag" is /wag, "!v0.5.0" a version, "!w1:2:0:1" the sender's worgen form (now, fur, tail, in combat; for the Cataclysm one also ":0.3.0.0.0", its fur, face, mane, ears and beard), "!b1" that they stay one when shapeshifted, "?n" and "!n" ask for and tell what's new in it (news.lua). Nothing else is sent, and nobody can set another player's tail: the server names the sender.
local T = OwOTails
local S = T.sync or CreateFrame("Frame")
T.sync = S
S.gap, S.last, S.heard, S.share, S.ask = 30, -100, S.heard or {}, nil, nil
S.has = S.has or {}      -- who was heard from: they have the mod
S.kept, S.queue = {}, {}      -- what was saved about members not heard from yet; false: nothing, 0: not read yet

-- ------------------------------------------------------------------------------------------------ /tails debug
-- Shows the messages above in the player's own chat window, and with "sound" where each sound of the DLL comes from. Off after every login and /reload.
T.debug, T.debugsound = nil, nil
function T.Say(s, r, g, b) DEFAULT_CHAT_FRAME:AddMessage("OwO Tails: " .. s, r or .82, g or .55, b or .9) end
S.kinds = {{"^T1:", "tail"}, {"^none$", "no tail"}, {"^0$", "automatic tail"}, {"^%?$", "asks for everybody's tails"}, {"^!wag$", "wags"}, {"^!w", "worgen form"}, {"^!b", "worgen when shapeshifted"},
  {"^!v", "version"}, {"^%?n", "asks what's new"}, {"^!n", "what's new"}}
function S.Debug(text, who)      -- who: the sender; nil for your own
  if not T.debug then return end
  local what = "unknown" for _, k in ipairs(S.kinds) do if string.find(text, k[1]) then what = k[2] break end end
  local n = string.len(text) if n > 60 then text = string.sub(text, 1, 57) .. "..." end
  T.Say((who and "received from " .. who or "sent to the guild") .. ": " .. what .. " |cff999999" .. string.gsub(text, "|", "||") .. " (" .. n .. ")|r", who and .55 or .95, who and .85 or .8, who and 1 or .45)
end
function T.Send(text) SendAddonMessage("OwOTails", text, "GUILD") S.Debug(text) end
-- A mark in the world for every sound: a ring of dots around the spot, and its name and distance. avr.dll says where a point is on the screen.
S.marks = S.marks or {}
function S.Mark(id, name, who)
  local m for _, o in ipairs(S.marks) do if not o:IsShown() then m = o break end end
  if not m then
    if table.getn(S.marks) >= 12 then return end
    m = CreateFrame("Frame", nil, WorldFrame) m:SetWidth(1) m:SetHeight(1) m.dots = {} table.insert(S.marks, m)
    for i = 1, 17 do local t = m:CreateTexture(nil, "OVERLAY") t:SetTexture(1, .82, .25, 1) t:SetWidth(i == 17 and 7 or 4) t:SetHeight(i == 17 and 7 or 4) m.dots[i] = t end
    m.label = m:CreateFontString(nil, "OVERLAY", "GameFontNormal")
  end
  m.id, m.name, m.gone = id, (who ~= "" and who .. ": " or "") .. name, nil m:SetAlpha(1) m:Show()
end
function S.Place(region, x, y, z)
  local a, b = CamInfo.Project(x, y, z)
  if not a or a < -1.2 or a > 1.2 or b < -1.2 or b > 1.2 then region:Hide() return end
  local k = WorldFrame:GetEffectiveScale() / region:GetParent():GetEffectiveScale()
  region:ClearAllPoints() region:SetPoint("CENTER", WorldFrame, "CENTER", a * WorldFrame:GetWidth() / 2 * k, b * WorldFrame:GetHeight() / 2 * k) region:Show()
end
function S.TickSound(now)
  while true do
    local id, name, who, far, volume, flat, kind = OwOTailSounds()
    if not id then break end
    T.Say(kind .. (who ~= "" and " from " .. who or "") .. (flat == 1 and ", played in the menu" or string.format(", %.1f yards away", far)) .. string.format(", volume %d%%", volume * 100 + .5) .. " |cff999999" .. name .. "|r", .6, 1, .6)
    if flat ~= 1 and CamInfo and CamInfo.Project then S.Mark(id, kind, who) end
  end
  for _, m in ipairs(S.marks) do
    if m:IsShown() then
      local x, y, z, far, on = OwOTailSounds(m.id)
      if x and on == 1 then m.x, m.y, m.z, m.far = x, y, z, far elseif not m.gone then m.gone = now end      -- it stays for a moment where the sound ended
      if not T.debugsound or not m.x or m.gone and now - m.gone > 3 then m.x = nil m:Hide() else
        if m.gone then m:SetAlpha(1 - (now - m.gone) / 3) end
        for i = 1, 16 do local a = i * math.pi / 8 S.Place(m.dots[i], m.x + math.cos(a), m.y + math.sin(a), m.z) end
        S.Place(m.dots[17], m.x, m.y, m.z) S.Place(m.label, m.x, m.y, m.z + 1.4)
        m.label:SetText(m.name .. string.format("\n%.1f yards", m.far))
      end
    end
  end
end
function T.Debug(m)      -- "", "on", "off", "sound", "sound on", "sound off"
  local _, _, sound, to = string.find(m, "^%s*(s?o?u?n?d?)%s*(%a*)%s*$")
  if sound ~= "sound" then _, _, to = string.find(m, "^%s*(%a*)%s*$") sound = nil end
  if to ~= "" and to ~= "on" and to ~= "off" or not to then return T.Say("/tails debug [on, off] shows the messages between the mods, /tails debug sound [on, off] where sounds come from.") end
  if sound then
    if to == "" then T.debugsound = not T.debugsound else T.debugsound = to == "on" end
    OwOTailSounds("on", T.debugsound and 1 or 0)
    return T.Say(not T.debugsound and "sound debugging is off." or "sound debugging is on until you reload" .. (CamInfo and CamInfo.Project and ", with a mark in the world where each sound plays." or ". Only here in the chat: the marks in the world need avr.dll, which isn't loaded."))
  end
  if to == "" then T.debug = not T.debug else T.debug = to == "on" end
  T.Say(T.debug and "debugging is on until you reload: messages to and from the guild show here." or "debugging is off.")
end
OwOTailSounds("on", 0) for _, m in ipairs(S.marks) do m:Hide() end

function S.Mine()
  local c = T.Saved()
  if c == "0" then return "none" end
  c = c or OwOTailsDefaults[UnitName("player")]
  return c and T.Decode(c) and c or "0"
end
-- In `wait` seconds, but at most every S.gap seconds: one answer reaches everybody who asked in the meantime.
function S.Share(wait)
  local at = math.max(GetTime() + wait, S.last + S.gap)
  if not S.share or at < S.share then S.share = at end
end
function S.Wag()
  local now = GetTime()
  if IsInGuild() and now - (S.wagged or -100) >= 5 then S.wagged = now T.Send("!wag") end
end
-- The worgen form: right away when it changes, but at most every 3 seconds, and to whoever asks. Nothing for those who never were one.
function S.Form() local o = T.form return "!w" .. o.wolf .. ":" .. o.coat + 1 .. ":" .. o.wolftail .. ":" .. o.shift .. (o.coat == T.cata and ":" .. T.PickCode() or "") end
function S.ShareForm() S.form = math.max(GetTime(), (S.formed or -100) + 3) end
function S.Tick(now)
  if S.form and now >= S.form and not T.shown then S.form = nil if IsInGuild() then S.formed = now T.Send(S.Form()) if T.shifter and (OwOTailLoad(T.Key() .. ".over") or "") ~= "" then T.Send("!b" .. T.form.over) end end end
  if S.queue[1] then S.Recall(5) end
  if S.TickVersion then S.TickVersion(now) end
  if S.ask and now >= S.ask then S.ask = nil if IsInGuild() then T.Send("?") GuildRoster() end if not T.shown then T.Wear(T.Saved()) end end
  if S.share and now >= S.share then
    S.share = nil
    if IsInGuild() then S.last = now T.Send(S.Mine()) if T.form.wolf == 1 or T.form.shift == 1 then S.ShareForm() end end
  end
end
function S.Hear(prefix, text, channel, sender)
  if prefix ~= "OwOTails" or channel ~= "GUILD" or not sender or sender == UnitName("player") then return end
  S.Debug(text, sender)
  S.has[sender] = true
  if text == "?" then return S.Share(1 + math.random() * 9) end
  if text == "!wag" then return OwOTailWag(sender, "wag", 5, 1) end
  local _, _, on, fur, tail, fight, pick = string.find(text, "^!w([01]):(%d+):([012]):([01]):?([%d%.]*)$")
  if fur and (pick == "" or string.find(pick, "^%d%d?%.%d%d?%.%d%d?%.%d%d?%.%d%d?$")) then return OwOTailForm(sender, tonumber(fur), tonumber(tail), tonumber(on), tonumber(fight), 0, pick) end
  local _, _, over = string.find(text, "^!b([01])$")      -- apart from the form: 0.6.2 and older would not take a longer one
  if over then return OwOTailOver(sender, tonumber(over)) end
  if string.sub(text, 1, 2) == "!v" then return S.HearVersion and S.HearVersion(string.sub(text, 3), sender) end
  if string.sub(text, 2, 2) == "n" and S.HearNotes then local c = string.sub(text, 1, 1) if c == "?" or c == "!" then return S.HearNotes(text, sender) end end
  if text == "0" and OwOTailsDefaults[sender] then return end
  if text ~= "0" and text ~= "none" and not (string.sub(text, 1, 3) == "T1:" and string.len(text) <= 182) then return end
  OwOTailDefault(sender, text)      -- the DLL checks the code
  S.heard[sender] = text
  if text == "0" then text = "" end
  if (OwOTailLoad(S.Key(sender)) or "") ~= text then OwOTailSave(S.Key(sender), text) end   -- for the next time, when they may be offline
end
function S.Key(name) return (string.gsub(GetRealmName() .. "-" .. name .. ".heard", "[%c=%[%]]", "")) end
-- Everybody on the guild's list wears what was last heard from them, until they are heard from again. A few at a time, as each one is read from the file.
function S.Recall(most)
  for i = 1, most do
    local name = table.remove(S.queue)
    if not name then return end
    S.kept[name] = OwOTailLoad(S.Key(name)) or false
    if S.kept[name] and not S.heard[name] then OwOTailDefault(name, S.kept[name]) end
    if not S.queue[1] then S.Notes() end      -- now it is known whose note counts
  end
end
-- Guild members without the mod can opt out with [notail] in their public note.
function S.Notes()
  for i = 1, GetNumGuildMembers(true) do
    local name = GetGuildRosterInfo(i)
    if name and S.kept[name] == nil and name ~= UnitName("player") then S.kept[name] = 0 table.insert(S.queue, name) end
  end
  for i = 1, GetNumGuildMembers(true) do
    local name, _, _, _, _, _, note = GetGuildRosterInfo(i)
    if name and not S.heard[name] and not S.kept[name] and string.find(string.lower(note or ""), "[notail]", 1, true) then S.heard[name] = "none" OwOTailDefault(name, "none") end
  end
end
-- What people write can be heard from where they stand: "meeeow", "purrr", "woof", "Awoooo" in say, yell, guild chat and emotes. Letters
-- written more than once count as one. Pants are often clothes and a howl can be a spell, so those need stars, a repeat or an emote.
S.words = {meow = "meow", meows = "meow", mew = "meow", mews = "meow", nya = "meow", pur = "purr", purs = "purr", bark = "bark", barks = "bark", wof = "bark", wofs = "bark", arf = "bark", ruf = "bark", yip = "bark", yips = "bark"}
function S.Voice(text, who, emote, how)
  text = string.lower(text or "")
  text = string.gsub(string.gsub(string.gsub(text, "|c%x%x%x%x%x%x%x%x", ""), "|h.-|h.-|h", " "), "|r", "")      -- item links
  local what
  if string.find(text, "%*pant") or string.find(text, "pant,? pant") or (emote and (string.find(text, "^%s*pants?%p*%s*$") or string.find(text, "^%s*pants happily"))) then what = "pant"
  elseif string.find(text, "%*howl") or (emote and string.find(" " .. text .. " ", "%Ahowls?%A")) then what = "howl" end
  if not what then
    for word in string.gfind(text, "%a+") do
      if string.find(word, "^a+w+oo+$") then what = "howl" break end
      local short, last = "", ""
      for i = 1, string.len(word) do local c = string.sub(word, i, i) if c ~= last then short = short .. c last = c end end
      if S.words[short] then what = S.words[short] break end
    end
  end
  if what then OwOTailWag(who, what, how) return what end
end
S:RegisterEvent("CHAT_MSG_SAY") S:RegisterEvent("CHAT_MSG_YELL") S:RegisterEvent("CHAT_MSG_GUILD")
function S.List()
  local n, tails = 0, ""
  for name, code in pairs(S.heard) do n = n + 1 tails = tails .. (n > 1 and ", " or "") .. name .. (code == "none" and " (no tail)" or code == "0" and " (automatic)" or "") end
  DEFAULT_CHAT_FRAME:AddMessage("OwO Tails: " .. (not IsInGuild() and "you are not in a guild, so there is nobody to share with." or n == 0 and "nobody else in the guild has been heard from yet." or n .. " heard from: " .. tails))
end
S:RegisterEvent("CHAT_MSG_ADDON") S:RegisterEvent("CHAT_MSG_EMOTE") S:RegisterEvent("GUILD_ROSTER_UPDATE") S:RegisterEvent("PLAYER_GUILD_UPDATE")
S:SetScript("OnEvent", function()
  if event == "CHAT_MSG_EMOTE" then   -- /e wags her tail: works for everybody in sight
    S.Voice(arg1, arg2, true)
    if string.find(" " .. string.lower(arg1 or ""), "[^%a]wag") then OwOTailWag(arg2, "wag", 5, 1) end
  elseif event == "CHAT_MSG_SAY" then S.Voice(arg1, arg2, nil, "say")      -- quieter
  elseif event == "CHAT_MSG_YELL" then S.Voice(arg1, arg2, nil, "yell")      -- further
  elseif event == "CHAT_MSG_GUILD" then S.Voice(arg1, arg2)
  elseif event == "GUILD_ROSTER_UPDATE" then S.Notes()
  elseif event == "PLAYER_GUILD_UPDATE" then if not T.shown then T.Wear(T.Saved()) end
  else S.Hear(arg1, arg2, arg3, arg4) end
end)
-- ---------------------------------------------------------------------------------------------- the paw over players who have the mod
function S.Has(name) return name and (name == UnitName("player") or S.has[name] or type(S.kept[name]) == "string") and true or false end
if not S.badge then      -- on the corner of the tooltip; it fades out together with it
  S.badge = CreateFrame("Frame", nil, GameTooltip)
  S.badge:SetWidth(26) S.badge:SetHeight(26) S.badge:SetPoint("CENTER", GameTooltip, "TOPRIGHT", -4, -4)
  S.badge.icon = S.badge:CreateTexture(nil, "OVERLAY") S.badge.icon:SetAllPoints(S.badge) S.badge:Hide()
end
function S.Paw(name, line)      -- every frame: whose name is under the mouse, and what the tooltip's first line says
  local how = S.Has(name) and T.paw or 0
  local key = how == 1 and name .. T.pawicon or nil
  if key ~= S.pawed then S.pawed = key OwOTailPaw(key and T.pawicon or 0) end
  if how == 2 and line and string.find(line, name, 1, true) then
    if S.badge.line ~= line or not S.badge:IsShown() then
      S.badge.line = line S.badge.icon:SetTexture("Interface\\AddOns\\OwOTails\\icons\\PawTip" .. T.pawicon) S.badge:SetFrameLevel(GameTooltip:GetFrameLevel() + 4) S.badge:Show()
    end
  elseif S.badge:IsShown() and (T.paw ~= 2 or line ~= S.badge.line) then S.badge:Hide() end
end
S:SetScript("OnUpdate", function()
  S.Tick(GetTime())
  if T.debugsound then S.TickSound(GetTime()) end
  S.Paw(UnitIsPlayer("mouseover") and UnitName("mouseover"), GameTooltip:IsShown() and GameTooltipTextLeft1:GetText())
end)
S.ask = GetTime() + 6 + math.random() * 4      -- the guild is not known right after login
S.Share(8 + math.random() * 6)
