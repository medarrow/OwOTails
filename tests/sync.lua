-- The guild sync with a pretend guild; nothing is really sent.
local T, S, bad, n = OwOTails, OwOTails.sync, "", 0
local function ok(c, what) n = n + 1 if not c then bad = bad .. what .. "; " end end
local send, guild, setdef, sent, set = SendAddonMessage, IsInGuild, OwOTailDefault, {}, {}
local share, ask, last, heard = S.share, S.ask, S.last, S.heard
S:SetScript("OnUpdate", nil)
SendAddonMessage = function(p, m, c) table.insert(sent, p .. "|" .. m .. "|" .. c) end
OwOTailDefault = function(who, c) set[who] = c end
IsInGuild = function() return 1 end
S.heard, S.last, S.share, S.ask = {}, -100, nil, nil
local now, fox = GetTime(), "T1:22C8602AF4EEE42A1C1474748080808010"
local good, err = pcall(function()
  S.Hear("OwOTails", fox, "GUILD", "Ann") ok(set.Ann == fox and S.heard.Ann == fox, "takes a tail")
  S.Hear("OwOTails", fox .. "FF", "GUILD", "Bea") ok(set.Bea == fox .. "FF", "takes a bushy tail")
  S.Hear("OwOTails", "0", "GUILD", "Ann") ok(set.Ann == "0", "takes no tail")
  S.Hear("OwOTails", fox, "PARTY", "Cat") S.Hear("Other", fox, "GUILD", "Cat") S.Hear("OwOTails", "T1:" .. string.rep("0", 90), "GUILD", "Cat") S.Hear("OwOTails", "hello", "GUILD", "Cat") ok(not set.Cat, "ignores the rest")
  S.Hear("OwOTails", fox, "GUILD", UnitName("player")) ok(not set[UnitName("player")], "ignores its own echo")
  S.Hear("OwOTails", "?", "GUILD", "Ann") ok(S.share and S.share >= now + 1 and S.share <= GetTime() + 10, "answers a question a little later")
  S.Tick(S.share - .1) ok(table.getn(sent) == 0, "not too early")
  local t = S.share S.Tick(t) ok(sent[1] == "OwOTails|" .. S.Mine() .. "|GUILD", "sends its own tail")
  for i = 1, 50 do S.Hear("OwOTails", "?", "GUILD", "Ann") end ok(S.share >= t + S.gap, "waits between answers")
  for i = 0, 300 do S.Tick(t + i / 10) end ok(table.getn(sent) == 2, "fifty questions, one answer")
  S.ask = t S.Tick(t) ok(sent[3] == "OwOTails|?|GUILD", "asks")
  IsInGuild = function() end S.ask, S.share = t, t S.Tick(t) ok(table.getn(sent) == 3, "silent without a guild")
end)
SendAddonMessage, IsInGuild, OwOTailDefault = send, guild, setdef
S.share, S.ask, S.last, S.heard = share, ask, last, heard
S:SetScript("OnUpdate", function() S.Tick(GetTime()) end)
ok(good, tostring(err))
-- the DLL: a tail by name, and away again
local me = UnitName("player")
OwOTailDefault(me, fox) OwOTailDefault(me, "T1:garbage") OwOTailDefault(me, "0")
return n .. " checks; " .. (bad == "" and "all ok" or "BAD: " .. bad)
