local T, bad, n = OwOTails, "", 0
local function ok(c, what) n = n + 1 if not c then bad = bad .. what .. "; " end end
local ivy for _, p in ipairs(OwOTailsAllPresets) do if p.owner == "Notivy" then ivy = p end end
local me, frames, saved = T.me, T.frames, T.Saved()
ok(ivy and OwOTailsDefaults.Notivy == ivy.code, "Notivy's default")
T.me = "Somebody" T.Personal()
ok(table.getn(OwOTailsPresets) == 20 and table.getn(T.shapes) == 10 and table.getn(T.patterns) == 8, "hidden from others")
ok(not T.Decode(ivy.code), "code refused for others")
for i = 1, 200 do T.Random() ok(T.look.shape < 10 and T.look.pattern < 8, "random") end
T.me = "Notivy" T.Personal()
ok(table.getn(OwOTailsPresets) == 21 and table.getn(T.shapes) == 11 and table.getn(T.patterns) == 9, "shown to Notivy")
ok(T.Decode(ivy.code) and T.Encode(T.Decode(ivy.code)) == ivy.code and T.Decode(ivy.code).when == 1, "code works for Notivy")
ok(T.Decode(string.sub(ivy.code, 1, 36)).when == 0, "old code always shows")
T.frames = {}
for _, st in ipairs({"classic", "modern", "barber", "window"}) do
  T.Open(st) local f = T.shown
  ok(table.getn(f.icons) == 21, st .. " icons") f.icons[21]:Click()
  ok(T.look.shape == 10 and T.PresetOf(T.Encode(T.look)) == ivy, st .. " picks it")
  local w = f.icons[21] ok(w:IsVisible() and w:GetRight() <= f:GetRight() and w:GetBottom() >= f:GetBottom(), st .. " icon inside")
  local r = f.rows[table.getn(f.rows)] ok(r:GetBottom() >= f:GetBottom(), st .. " last row inside")
  T.Close()
  for _, k in ipairs({"Classic", "Modern", "Barber", "Window"}) do local g = getglobal("OwOTails" .. k) if g then g:Hide() end end
end
T.me, T.frames = me, frames T.Personal() if saved then T.Wear(saved) end
return n .. " checks; " .. (bad == "" and "all ok" or "BAD: " .. bad)
