-- OwOTails: tells the guild which tail you wear and learns theirs. Embedded in OwOTails.dll, run after options.lua.
-- Hidden addon messages on the guild channel, prefix "OwOTails": a tail code or "0" (no tail) is the sender's own, "?" asks
-- everybody for theirs. Nothing else is sent, and nobody can set another player's tail: the server names the sender.
local T = OwOTails
local S = T.sync or CreateFrame("Frame")
T.sync = S
S.gap, S.last, S.heard, S.share, S.ask = 30, -100, S.heard or {}, nil, nil

function S.Mine()
  local c = T.Saved() or OwOTailsDefaults[UnitName("player")] or "0"
  return (c == "0" or T.Decode(c)) and c or "0"
end
-- In `wait` seconds, but at most every S.gap seconds: one answer reaches everybody who asked in the meantime.
function S.Share(wait)
  local at = math.max(GetTime() + wait, S.last + S.gap)
  if not S.share or at < S.share then S.share = at end
end
function S.Tick(now)
  if S.ask and now >= S.ask then S.ask = nil if IsInGuild() then SendAddonMessage("OwOTails", "?", "GUILD") end end
  if S.share and now >= S.share then
    S.share = nil
    if IsInGuild() then S.last = now SendAddonMessage("OwOTails", S.Mine(), "GUILD") end
  end
end
function S.Hear(prefix, text, channel, sender)
  if prefix ~= "OwOTails" or channel ~= "GUILD" or not sender or sender == UnitName("player") then return end
  if text == "?" then return S.Share(1 + math.random() * 9) end
  if text ~= "0" and not (string.sub(text, 1, 3) == "T1:" and string.len(text) <= 39) then return end
  OwOTailDefault(sender, text)      -- the DLL checks the code
  S.heard[sender] = text
end
function S.List()
  local n, tails = 0, ""
  for name, code in pairs(S.heard) do n = n + 1 tails = tails .. (n > 1 and ", " or "") .. name .. (code == "0" and " (no tail)" or "") end
  DEFAULT_CHAT_FRAME:AddMessage("OwO Tails: " .. (not IsInGuild() and "you are not in a guild, so there is nobody to share with." or n == 0 and "nobody else in the guild has been heard from yet." or n .. " heard from: " .. tails))
end
S:RegisterEvent("CHAT_MSG_ADDON")
S:SetScript("OnEvent", function() S.Hear(arg1, arg2, arg3, arg4) end)
S:SetScript("OnUpdate", function() S.Tick(GetTime()) end)
S.ask = GetTime() + 6 + math.random() * 4      -- the guild is not known right after login
S.Share(8 + math.random() * 6)
