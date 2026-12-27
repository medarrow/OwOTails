-- OwOTails: tells the guild which tail you wear and learns theirs. Embedded in OwOTails.dll, run after options.lua.
-- Hidden addon messages on the guild channel, prefix "OwOTails": a tail code or "none" is what the sender chose, "0" that they didn't
-- (they have the automatic tail, which every client works out by itself), "?" asks
-- everybody for theirs, "!wag" is /wag, "!v0.5.0" a version, "!w1:2:0:1" the sender's worgen form (now, fur, tail, in combat; for the Cataclysm one also ":0.3.0.0.0", its fur, face, mane, ears and beard), "!s4..." the fur in colours of their own that goes with it (skins.h; "!s0" none), "!b1" that they stay one when shapeshifted, "!r1" that they run on all fours instead of mounting, "!r2" always, "!r3" also when faster than a normal run (after an "!r1" for 0.7.0, which doesn't know it), "?n" and "!n" ask for and tell what's new in it (news.lua). Nothing else is sent, and nobody can set another player's tail: the server names the sender.
local T = OwOTails
local S = T.sync or CreateFrame("Frame")
T.sync = S
S.gap, S.last, S.heard, S.share, S.ask = 30, -100, S.heard or {}, nil, nil
S.has = S.has or {}      -- who was heard from: they have the mod
S.far, S.near = S.far or {}, {}      -- far: what players outside the guild told: {look, form, over, need: they don't know mine yet}; near: who is in view
S.kept, S.queue = {}, {}      -- what was saved about members not heard from yet; false: nothing, 0: not read yet

-- ------------------------------------------------------------------------------------------------ /tails debug
-- Shows the messages above in the player's own chat window, and with "sound" where each sound of the DLL comes from. Off after every login and /reload.
T.debug, T.debugsound = nil, nil
function T.Say(s, r, g, b) DEFAULT_CHAT_FRAME:AddMessage("OwO Tails: " .. s, r or .82, g or .55, b or .9) end
S.kinds = {{"^T1:", "tail"}, {"^none$", "no tail"}, {"^0$", "automatic tail"}, {"^%?$", "asks for everybody's tails"}, {"^!wag$", "wags"}, {"^!w", "worgen form"}, {"^!s", "worgen fur"}, {"^!b", "worgen when shapeshifted"}, {"^!r", "worgen running wild"},
  {"^!v", "version"}, {"^%?n", "asks what's new"}, {"^!n", "what's new"}, {"^OwO1[^%s]*t", "tail and form"}, {"^OwO1[^%s]*[an]", "tail and form"}, {"^OwO1g", "wags"}, {"^OwO1", "form"}}
function S.Debug(text, who, way)      -- who: the sender; nil for your own. way: other than over the guild
  if not T.debug then return end
  local what = "unknown" for _, k in ipairs(S.kinds) do if string.find(text, k[1]) then what = k[2] break end end
  local n = string.len(text) if n > 60 then text = string.sub(text, 1, 57) .. "..." end
  T.Say((who and "received from " .. who or "sent to " .. (way or "the guild")) .. (who and way and " (" .. way .. ")" or "") .. ": " .. what .. " |cff999999" .. string.gsub(text, "|", "||") .. " (" .. n .. ")|r", who and .55 or .95, who and .85 or .8, who and 1 or .45)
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
  if now - (S.wagged or -100) < 5 then return end
  S.wagged = now
  if IsInGuild() then T.Send("!wag") end
  S.TellNear("OwO1g")
end
-- The worgen form: right away when it changes, but at most every 3 seconds, and to whoever asks. Nothing for those who never were one.
function S.Form() local o = T.form return "!w" .. o.wolf .. ":" .. o.coat + 1 .. ":" .. o.wolftail .. ":" .. o.shift .. (o.coat == T.cata and ":" .. T.PickCode() or "") end
function S.Skin() return T.form.coat == T.cata and T.SkinCode() or "" end
function S.Hide() return T.HideCode() end      -- a tauren's own fur, in a line of its own: "!c" in the guild, "OwO1 c" elsewhere
function S.Head() return T.form.coat == T.cata and T.HeadNow() or 0 end
function S.Ears() return T.form.coat == T.cata and T.EarsCode() or "" end
function S.ShareForm() S.Changed() S.form = math.max(GetTime(), (S.formed or -100) + 3) end
function S.Tick(now)
  if S.form and now >= S.form and not T.shown then S.form = nil if IsInGuild() then S.formed = now T.Send(S.Form()) if (OwOTailLoad(T.Key() .. ".hide") or "") ~= "" then T.Send("!c" .. (S.Hide() ~= "" and S.Hide() or "0")) end if (OwOTailLoad(T.Key() .. ".skin") or "") ~= "" then T.Send("!s" .. (S.Skin() ~= "" and S.Skin() or "0")) end if (OwOTailLoad(T.Key() .. ".wears") or "") ~= "" then T.Send("!e" .. (S.Ears() ~= "" and S.Ears() or "0")) end if (OwOTailLoad(T.Key() .. ".head") or "") ~= "" then T.Send("!h" .. S.Head()) end if T.shifter and (OwOTailLoad(T.Key() .. ".over") or "") ~= "" then T.Send("!b" .. T.form.over) end if (OwOTailLoad(T.Key() .. ".wild") or "") ~= "" then if T.Wild() == 3 then T.Send("!r1") end T.Send("!r" .. T.Wild()) end end end
  if S.queue[1] then S.Recall(5) end
  if S.TickVersion then S.TickVersion(now) end
  S.TickFar(now)
  if S.ask and now >= S.ask then S.ask = nil if IsInGuild() then T.Send("?") GuildRoster() end if not T.shown then T.Wear(T.Saved()) end end
  if S.share and now >= S.share then
    S.share = nil
    if IsInGuild() then S.last = now T.Send(S.Mine()) if T.form.wolf == 1 or T.form.shift == 1 or S.Hide() ~= "" then S.form = math.max(now, (S.formed or -100) + 3) end end
  end
end

-- ------------------------------------------------------------------------------------------------ players outside the guild
-- "OwO1" and words with a space between, each one's first letter says what it is: "t" and a packed look (pack.h), "a" the automatic tail, "n" none,
-- "w" the worgen form as in "!w", "s" the fur as in "!s", "e" how they wear the worgen's own ears as in "!e", "h1" the head of a Chimera as in "!h1" ("!h0": none), "b1" stays one when shapeshifted, "r1" runs on all fours instead of mounting, "r2" always, "r3" also when fast, "g" wags, "c" and a tauren's own fur in a line by itself ("c0": none). Unknown ones are from a newer version and ignored, and so is what
-- comes after the last one: a drunk character adds " ...hic!".
-- Said once on the LFT channel after logging in and after a change, so that everybody who is there knows. Whoever logs in later doesn't: when one of
-- those comes into view they are told privately, with Turtle's hidden message to one player. The group is told when somebody joins.
S.speak = true      -- also speak on LFT. The channel is hidden from chat by default, and other addons talk there too. nil: only listen
S.LFT, S.out, S.hides = "LFT", {}, {}
-- The server lets new characters say nothing there ("You are unable to speak yet."), so a hello only counts once it comes back from the server.
-- Until then S.saying holds it. Refused, or nothing back in 10 seconds: not said, and whoever comes into view is told privately. After a refusal
-- not again before the next level, or half a day later for those who were silenced for another reason.
function S.Said()
  OwOTailSave(T.Key() .. ".hello", time() .. " " .. S.saying.text) OwOTailSave(T.Key() .. ".mute", "") S.saying = nil S.SayHide("LFT")
  for _, o in pairs(S.far) do o.need = nil end
end
function S.Refused()
  S.saying = nil OwOTailSave(T.Key() .. ".mute", UnitLevel("player") .. " " .. time())
end
function S.Muted()
  local _, _, level, at = string.find(OwOTailLoad(T.Key() .. ".mute") or "", "^(%d+) (%d+)$")
  return level and tonumber(level) == UnitLevel("player") and math.abs(time() - at) < 43200
end
function S.Hello()
  local c = S.Mine() if c == "0" and OwOTailsDefaults[UnitName("player")] then c = OwOTailsDefaults[UnitName("player")] end
  local p = c ~= "0" and c ~= "none" and OwOTailPack(c)
  local s, o = "OwO1" .. (p and "t" .. p or c == "none" and "n" or "a"), T.form
  if o.wolf == 1 or o.shift == 1 then s = s .. " w" .. string.sub(S.Form(), 3) if S.Skin() ~= "" then s = s .. " s" .. S.Skin() end if S.Ears() ~= "" then s = s .. " e" .. S.Ears() end if S.Head() > 0 then s = s .. " h" .. S.Head() end end
  if T.shifter and o.over == 1 then s = s .. " b1" end
  if T.Wild() > 0 and (o.wolf == 1 or o.shift == 1) then s = s .. (T.Wild() == 3 and " r1 r3" or " r" .. T.Wild()) end
  return s
end
function S.SayHide(way, who) if (OwOTailLoad(T.Key() .. ".hide") or "") ~= "" then S.Say(way, "OwO1 c" .. (S.Hide() ~= "" and S.Hide() or "0"), who) end end
function S.Channel() local id = GetChannelName(S.LFT) return id and id > 0 and id or nil end
function S.Say(way, text, who)      -- one message at a time, so the server doesn't mind
  if table.getn(S.out) < 40 then table.insert(S.out, {way, text, who}) end
end
function S.SendNow(way, text, who)
  if way == "LFT" then
    local id = S.Channel()
    if not id or not S.speak then S.saying = nil return end
    if S.saying then S.saying.at = GetTime() end
    SendChatMessage(text, "CHANNEL", nil, id)
  elseif way == "private" then SendAddonMessage("TW_CHAT_MSG_WHISPER<" .. who .. ">", text, "GUILD")
  else
    way = GetNumRaidMembers() > 0 and "RAID" or GetNumPartyMembers() > 0 and "PARTY" or nil
    if not way then return end
    SendAddonMessage("OwOTails", text, way)
  end
  S.Debug(text, nil, who or way == "LFT" and "the LFT channel" or "the group")
  return true
end
function S.InGuild(name) return IsInGuild() and S.kept[name] ~= nil end
function S.InGroup(name)
  for i = 1, GetNumPartyMembers() do if UnitName("party" .. i) == name then return true end end
  for i = 1, GetNumRaidMembers() do if UnitName("raid" .. i) == name then return true end end
end
function S.IsFriend(name) for i = 1, GetNumFriends() do if GetFriendInfo(i) == name then return true end end end
-- What they told, as far as the options let it show.
function S.Show(name)
  local o = S.far[name]
  if not o then return end
  local known = S.InGroup(name) or S.IsFriend(name)
  local on = T.who == 1 or T.who == 2 and known
  local how = not known and T.Get("words") == 0 and 1 or 0
  local key = (on and (o.look or "auto") or "0") .. how .. (on and o.form or "") .. (on and o.over or "") .. "r" .. (on and o.wild or "") .. "s" .. (on and o.skin or "") .. "e" .. (on and o.ears or "") .. "h" .. (on and o.head or "") .. "c" .. (on and S.hides[name] or "")
  if key == o.key then return end
  o.key = key
  if OwOTailsDefaults[name] and (not o.look or o.look == "auto") then OwOTailDefault(name, on and OwOTailsDefaults[name] or "0", 0)
  else OwOTailDefault(name, on and (o.look or "auto") or "0", how) end
  local _, _, now, fur, tail, fight, pick = string.find(on and o.form or "", "^([01]):(%d+):([012]):([01]):?([%d%.]*)$")
  if fur then OwOTailForm(name, tonumber(fur), tonumber(tail), tonumber(now), tonumber(fight), 0, pick) else OwOTailForm(name, 0) end
  OwOTailOver(name, on and o.over == "1" and 1 or 0)
  OwOTailSkin(name, on and o.skin or "")
  OwOTailWorgenEars(name, on and o.ears or "") OwOTailHide(name, on and S.hides[name] or "")
  OwOTailHead(name, on and tonumber(o.head or 0) or 0)
  OwOTailWild(name, on and tonumber(o.wild or 0) or 0)
end
function S.ShowAll() for name in pairs(S.far) do S.Show(name) end end
function S.IsEars(s) return string.len(s) == 12 and string.find(s, "^[0-9A-F]+$") end      -- the worgen's own ears: size, height, position, spread, turn, tilt
function S.HearFar(text, sender, way)      -- strangers: nothing in here is taken for granted
  if string.sub(text or "", 1, 4) ~= "OwO1" or string.len(text) > 250 then return end
  S.Debug(text, sender, way)
  S.has[sender] = true
  local o, look, form, over, wild, wag, skin, ears, head = S.far[sender] or {}, nil, nil, nil, nil, nil, nil, nil, nil
  for word in string.gfind(string.sub(text, 5), "[^ ]+") do
    local kind, rest = string.sub(word, 1, 1), string.sub(word, 2)
    if kind == "t" then look = OwOTailUnpack(rest) or look
    elseif kind == "a" and rest == "" then look = "auto" elseif kind == "n" and rest == "" then look = "none"
    elseif kind == "w" and string.find(rest, "^[01]:%d%d?:[012]:[01]$") then form = rest
    elseif kind == "w" and string.find(rest, "^[01]:%d%d?:[012]:[01]:%d%d?%.%d%d?%.%d%d?%.%d%d?%.%d%d?$") then form = rest
    elseif kind == "s" and string.len(rest) >= 19 and string.len(rest) <= 160 and string.find(rest, "^[%w_%-]+$") then skin = rest
    elseif kind == "e" and S.IsEars(rest) then ears = rest
    elseif kind == "h" and string.find(rest, "^%d%d?$") then head = rest
    elseif kind == "b" and (rest == "1" or rest == "0") then over = rest
    elseif kind == "r" and string.find(rest, "^[0-3]$") then wild = rest
    elseif kind == "c" and (rest == "0" or string.len(rest) == 19 and string.find(rest, "^[%w_%-]+$")) then S.many = (S.many or 0) + (S.hides[sender] and 0 or 1) S.hides[sender] = rest S.Show(sender)
    elseif kind == "g" and rest == "" then wag = true end
  end
  if wag then OwOTailWag(sender, "wag", 5, 1) end
  if not look or S.InGuild(sender) then return end      -- guild members say it there
  if not S.far[sender] then
    S.many = (S.many or 0) + 1
    if S.many > 3000 then S.many, S.far, S.hides = 1, {}, {} end      -- somebody is making them up, or it is a very long evening
    S.far[sender] = o
  end
  if way == "LFT" then o.need = true end      -- they came after I said mine
  if form and string.sub(form, 1, 1) == "0" and string.find(form, "^0:%d+:%d:0") then form = nil end
  o.look, o.form, o.over, o.wild, o.skin, o.ears, o.head = look, form, over, wild, skin, ears, head
  S.Show(sender)
end
function S.Changed()      -- those outside the guild have to hear of it: with LFT all at once, without it when they come into view
  for _, o in pairs(S.far) do o.need = true end
  S.hello = math.max(GetTime() + 2, (S.helloed or -100) + 30)
end
function S.TellNear(text, most)
  local n = 0
  for name in pairs(S.near) do
    if S.far[name] and n < (most or 10) then n = n + 1 S.Say("private", text, name) end
  end
end
function S.TickFar(now)
  if S.hello and now >= S.hello and not T.shown then
    S.hello, S.helloed = nil, now
    local s = S.Hello()
    local _, _, at, said = string.find(OwOTailLoad(T.Key() .. ".hello") or "", "^(%d+) (.*)$")
    if S.speak and S.Channel() and not S.Muted() and not (said == s and math.abs(time() - at) < 600) then      -- not again after every /reload
      S.saying = {text = s, at = now} S.Say("LFT", s)
    end
    S.greet = nil S.Say("group", s) S.SayHide("group")
  end
  if S.saying and now - S.saying.at > 10 then S.saying = nil end
  if S.greet and now >= S.greet and not S.hello and not T.shown then S.greet = nil S.Say("group", S.Hello()) S.SayHide("group") end
  if now >= (S.looked or 0) then
    S.looked, S.near = now + 2, {}
    if next(S.far) then
      local s, n = nil, 0
      for name in string.gfind(OwOTailNear(), "[^,]+") do
        S.near[name] = true
        local o = S.far[name]
        if o and o.need and not S.hello and not S.saying and n < 5 then n = n + 1 o.need = nil s = s or S.Hello() S.Say("private", s, name) S.SayHide("private", name) end
      end
    end
  end
  if S.out[1] and now >= (S.nextout or 0) then local m = table.remove(S.out, 1) if S.SendNow(m[1], m[2], m[3]) then S.nextout = now + .4 end end
end
function S.Joined()      -- somebody new in the group: everybody in it says theirs, a little apart
  local n = GetNumRaidMembers() > 0 and GetNumRaidMembers() or GetNumPartyMembers()
  if n > (S.group or 0) then S.greet = math.max(GetTime() + 2 + math.random() * 4, (S.grouped or -100) + 20) S.grouped = S.greet end      -- only the group: LFT knows already
  S.group = n
  S.ShowAll()
end
function S.Ignores()
  local s = "" for i = 1, GetNumIgnores() do s = s .. (GetIgnoreName(i) or "") .. "," end
  if s ~= S.ignores then S.ignores = s OwOTailIgnore(s) end
end
function S.Hear(prefix, text, channel, sender)
  if not sender or sender == UnitName("player") then return end
  if prefix == "TW_CHAT_MSG_WHISPER" then return S.HearFar(string.gsub(text or "", "^%s+", ""), sender, "private") end
  if prefix ~= "OwOTails" then return end
  if channel ~= "GUILD" then return S.HearFar(text, sender, "group") end
  S.Debug(text, sender)
  S.has[sender] = true
  if text == "?" then return S.Share(1 + math.random() * 9) end
  if text == "!wag" then return OwOTailWag(sender, "wag", 5, 1) end
  local _, _, on, fur, tail, fight, pick = string.find(text, "^!w([01]):(%d+):([012]):([01]):?([%d%.]*)$")
  if fur and (pick == "" or string.find(pick, "^%d%d?%.%d%d?%.%d%d?%.%d%d?%.%d%d?$")) then return OwOTailForm(sender, tonumber(fur), tonumber(tail), tonumber(on), tonumber(fight), 0, pick) end
  local _, _, over = string.find(text, "^!b([01])$")      -- apart from the form: 0.6.2 and older would not take a longer one
  if over then return OwOTailOver(sender, tonumber(over)) end
  if string.sub(text, 1, 2) == "!s" then return OwOTailSkin(sender, string.len(text) <= 162 and string.sub(text, 3) or "") end
  if string.sub(text, 1, 2) == "!c" then return OwOTailHide(sender, string.len(text) == 21 and string.sub(text, 3) or "") end
  local _, _, head = string.find(text, "^!h(%d%d?)$")
  if head then return OwOTailHead(sender, tonumber(head)) end
  if string.sub(text, 1, 2) == "!e" then local c = string.sub(text, 3) return OwOTailWorgenEars(sender, S.IsEars(c) and c or "") end
  local _, _, wild = string.find(text, "^!r([0-3])$")
  if wild then return OwOTailWild(sender, tonumber(wild)) end
  if string.sub(text, 1, 2) == "!v" then return S.HearVersion and S.HearVersion(string.sub(text, 3), sender) end
  if string.sub(text, 2, 2) == "n" and S.HearNotes then local c = string.sub(text, 1, 1) if c == "?" or c == "!" then return S.HearNotes(text, sender) end end
  S.far[sender] = nil      -- in the guild now
  if text == "0" and OwOTailsDefaults[sender] then return end
  if text ~= "0" and text ~= "none" and not (string.sub(text, 1, 3) == "T1:" and string.len(text) <= 182) then return end
  OwOTailDefault(sender, text == "0" and "auto" or text)      -- the DLL checks the code. Whoever says 0 has the mod: automatic in any guild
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
  local m, far = 0, "" for name in pairs(S.far) do m = m + 1 if m <= 40 then far = far .. (m > 1 and ", " or "") .. name end end
  if m > 0 then DEFAULT_CHAT_FRAME:AddMessage("OwO Tails: " .. m .. " outside your guild: " .. far .. (m > 40 and " and more." or "")) end
end
S:RegisterEvent("CHAT_MSG_SYSTEM") S:RegisterEvent("PLAYER_LEVEL_UP") S:RegisterEvent("CHAT_MSG_CHANNEL") S:RegisterEvent("PARTY_MEMBERS_CHANGED") S:RegisterEvent("RAID_ROSTER_UPDATE") S:RegisterEvent("IGNORELIST_UPDATE") S:RegisterEvent("FRIENDLIST_UPDATE")
S:RegisterEvent("CHAT_MSG_ADDON") S:RegisterEvent("CHAT_MSG_EMOTE") S:RegisterEvent("GUILD_ROSTER_UPDATE") S:RegisterEvent("PLAYER_GUILD_UPDATE")
S:SetScript("OnEvent", function()
  if event == "CHAT_MSG_CHANNEL" then      -- a busy one: the cheapest test first
    if string.sub(arg1 or "", 1, 4) == "OwO1" and string.lower(arg9 or "") == "lft" then
      if arg2 ~= UnitName("player") then S.HearFar(arg1, arg2, "LFT") elseif S.saying then S.Said() end
    end
    return
  end
  if event == "CHAT_MSG_EMOTE" then   -- /e wags her tail: works for everybody in sight
    S.Voice(arg1, arg2, true)
    if string.find(" " .. string.lower(arg1 or ""), "[^%a]wag") then OwOTailWag(arg2, "wag", 5, 1) end
  elseif event == "CHAT_MSG_SAY" then S.Voice(arg1, arg2, nil, "say")      -- quieter
  elseif event == "CHAT_MSG_YELL" then S.Voice(arg1, arg2, nil, "yell")      -- further
  elseif event == "CHAT_MSG_GUILD" then S.Voice(arg1, arg2)
  elseif event == "CHAT_MSG_SYSTEM" then if S.saying and string.find(string.lower(arg1 or ""), "unable to speak", 1, true) then S.Refused() end
  elseif event == "PLAYER_LEVEL_UP" then if S.speak and OwOTailLoad(T.Key() .. ".mute") then S.hello = math.max(GetTime() + 5, (S.helloed or -100) + 30) end
  elseif event == "GUILD_ROSTER_UPDATE" then S.Notes()
  elseif event == "PARTY_MEMBERS_CHANGED" or event == "RAID_ROSTER_UPDATE" then S.Joined()
  elseif event == "IGNORELIST_UPDATE" then S.Ignores()
  elseif event == "FRIENDLIST_UPDATE" then S.ShowAll()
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
S.hello, S.group = GetTime() + 10 + math.random() * 10, GetNumRaidMembers() > 0 and GetNumRaidMembers() or GetNumPartyMembers()
S.Ignores()
