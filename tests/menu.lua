local T, bad, n = OwOTails, "", 0
local function ok(c, what) n = n + 1 if not c then bad = bad .. what .. "; " end end
local function find(f, text)
  for _, c in ipairs({f:GetChildren()}) do
    local t = c.label and c.label:GetText() or (c.GetText and c:GetObjectType() == "Button" and c:GetText())
    if t == text and c:IsVisible() then return c end
    local r = find(c, text) if r then return r end
  end
end
local function press(text) local b = find(T.shown, text) if b then b:Click() else ok(false, "no button " .. text) end end
local key, old = T.Key() .. ".tail", T.Saved()
for _, st in ipairs({"classic", "modern", "barber", "window"}) do
  OwOTailSave(key, OwOTailsPresets[2].code)
  T.Open(st)
  local f = T.shown
  ok(f and f:IsVisible(), st .. " not visible") ok(T.PresetOf(T.Encode(T.look)) == OwOTailsPresets[2], st .. " opens with the saved tail")
  ok(table.getn(f.icons) == table.getn(OwOTailsPresets), st .. " icons") ok(table.getn(f.rows) == table.getn(T.options), st .. " rows")
  for i = 1, table.getn(f.icons) do f.icons[i]:Click() ok(T.PresetOf(T.Encode(T.look)) == OwOTailsPresets[i] and f.icons[i].glow:IsShown(), st .. " icon " .. i) end
  for i = 1, table.getn(f.rows) do
    local o, was, k = T.options[i], T.Encode(T.look), 0
    for _, c in ipairs({f.rows[i]:GetChildren()}) do
      if c:IsVisible() and c:GetObjectType() == "Slider" then c:SetValue(33) k = k + 1 ok(T.look.slide[o[2]] == 33, st .. " slider " .. o[3])
      elseif c:IsVisible() and c:GetObjectType() == "Button" and (o[1] ~= "slide" or not T.sl) then
        local b4 = T.Encode(T.look) c:Click() k = k + 1
        if o[1] == "color" and ColorPickerFrame:IsVisible() then
          ColorPickerFrame:SetColorRGB(1, 0, 0) ColorPickerFrame.func()
          ok(T.look.color[o[2]] == 16711680, st .. " picker " .. o[3])
          ColorPickerFrame.cancelFunc(ColorPickerFrame.previousValues) ok(T.Encode(T.look) == b4, st .. " picker cancel") ColorPickerFrame:Hide()
        end
      end
    end
    ok(k > 0, st .. " row has no control: " .. o[3])
    for d = 1, 3 do T.Step(o, 1) ok(string.len(T.Encode(T.look)) == 36 and T.Decode(T.Encode(T.look)), st .. " code " .. o[3]) end
  end
  T.look.rest = 0 f.icons[3]:Click() ok(T.look.rest == 0 and T.PresetOf(T.Encode(T.look)) == OwOTailsPresets[3], st .. " keeps resting off")
  press(st == "barber" and "Random" or "Randomize") ok(T.look.rest == 0, st .. " random keeps resting")
  press("No tail") ok(T.off, st .. " no tail")
  for i = 1, 5 do f.poses[i]:Click() ok(T.pose == i, st .. " pose " .. i) end T.SetPose(1)
  press(st == "classic" and "Back" or st == "barber" and "Exit" or "Cancel") ok(not T.shown and T.Saved() == OwOTailsPresets[2].code, st .. " cancel keeps the old tail")
  T.Open(st) T.shown.icons[4]:Click() local want = T.Encode(T.look) press(st == "barber" and "Okay" or "Accept") ok(not T.shown and T.Saved() == want, st .. " accept saves")
  T.Open(st) press("No tail") press(st == "barber" and "Okay" or "Accept") ok(T.Saved() == "0", st .. " saves no tail")
  T.Open(st) ok(T.off, st .. " reopens without a tail") T.shown:Hide() ok(not T.shown, st .. " Escape closes")
end
T.Open("classic") T.shown.icons[5]:Click() local c = T.Encode(T.look) press("Modern") ok(T.shown == T.frames.modern and T.Encode(T.look) == c and not T.frames.classic:IsVisible(), "switching style keeps the edits") T.Close()
OwOTailSave(key, OwOTailsPresets[9].code) T.Wear(T.Saved())
return n .. " checks; " .. (bad == "" and "all ok" or "BAD: " .. bad)
