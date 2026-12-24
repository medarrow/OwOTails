-- OwOTails: tells the guild which tail you wear and learns theirs. Embedded in OwOTails.dll, run after options.lua.
-- Hidden addon messages on the guild channel, prefix "OwOTails": a tail code or "none" is what the sender chose, "0" that they didn't
-- (they have the automatic tail, which every client works out by itself), "?" asks
-- everybody for theirs, "!wag" is /wag. Nothing else is sent, and nobody can set another player's tail: the server names the sender.
local T = OwOTails
local S = T.sync or CreateFrame("Frame")
T.sync = S
S.gap, S.last, S.heard, S.share, S.ask = 30, -100, S.heard or {}, nil, nil
S.kept, S.queue = {}, {}      -- what was saved about members not heard from yet; false: nothing, 0: not read yet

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
  if IsInGuild() and now - (S.wagged or -100) >= 5 then S.wagged = now SendAddonMessage("OwOTails", "!wag", "GUILD") end
end
function S.Tick(now)
  if S.queue[1] then S.Recall(5) end
  if S.ask and now >= S.ask then S.ask = nil if IsInGuild() then SendAddonMessage("OwOTails", "?", "GUILD") GuildRoster() end if not T.shown then T.Wear(T.Saved()) end end
  if S.share and now >= S.share then
    S.share = nil
    if IsInGuild() then S.last = now SendAddonMessage("OwOTails", S.Mine(), "GUILD") end
  end
end
function S.Hear(prefix, text, channel, sender)
  if prefix ~= "OwOTails" or channel ~= "GUILD" or not sender or sender == UnitName("player") then return end
  if text == "?" then return S.Share(1 + math.random() * 9) end
  if text == "!wag" then return OwOTailWag(sender, "wag", 5, 1) end
  if text == "0" and OwOTailsDefaults[sender] then return end
  if text ~= "0" and text ~= "none" and not (string.sub(text, 1, 3) == "T1:" and string.len(text) <= 54) then return end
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
function S.List()
  local n, tails = 0, ""
  for name, code in pairs(S.heard) do n = n + 1 tails = tails .. (n > 1 and ", " or "") .. name .. (code == "none" and " (no tail)" or code == "0" and " (automatic)" or "") end
  DEFAULT_CHAT_FRAME:AddMessage("OwO Tails: " .. (not IsInGuild() and "you are not in a guild, so there is nobody to share with." or n == 0 and "nobody else in the guild has been heard from yet." or n .. " heard from: " .. tails))
end
S:RegisterEvent("CHAT_MSG_ADDON") S:RegisterEvent("CHAT_MSG_EMOTE") S:RegisterEvent("GUILD_ROSTER_UPDATE") S:RegisterEvent("PLAYER_GUILD_UPDATE")
S:SetScript("OnEvent", function()
  if event == "CHAT_MSG_EMOTE" then   -- /e wags her tail: works for everybody in sight
    if string.find(" " .. string.lower(arg1 or ""), "[^%a]wag") then OwOTailWag(arg2, "wag", 5, 1) end
  elseif event == "GUILD_ROSTER_UPDATE" then S.Notes()
  elseif event == "PLAYER_GUILD_UPDATE" then if not T.shown then T.Wear(T.Saved()) end
  else S.Hear(arg1, arg2, arg3, arg4) end
end)
S:SetScript("OnUpdate", function() S.Tick(GetTime()) end)
S.ask = GetTime() + 6 + math.random() * 4      -- the guild is not known right after login
S.Share(8 + math.random() * 6)
