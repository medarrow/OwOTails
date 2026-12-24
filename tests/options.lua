local T, bad, n = OwOTails, "", 0
local function ok(c, what) n = n + 1 if not c then bad = bad .. what .. "; " end end
local function row(key)
  for _, r in ipairs({OptionsFrameContentScrollFrameChild:GetChildren()}) do
    if r:IsShown() and r.option and r.option.name == "OWOTAILS_" .. string.upper(key) then return r end
  end
end
local keys = {"show", "others", "inraid", "hd", "most", "range", "move", "moverange", "minimap", "sheet"}
local was = {}
for _, k in ipairs(keys) do was[k] = OwOTailLoad("view." .. k) OwOTailSave("view." .. k, "") end
T.Apply() T.ShowOptions()
ok(OptionsFrame:IsVisible(), "window opens")
for _, k in ipairs(keys) do
  local r = row(k) ok(r, "row " .. k)
  if r and T.view[k][2] then
    r.control:SetValue(T.view[k][2] + 3) this = r.control r.control:GetScript("OnMouseUp")()
    ok(T.Get(k) == T.view[k][2] + 3, k .. " slider sets") ok(string.find(r.label:GetText(), ": " .. (T.view[k][2] + 3)), k .. " label follows")
  end
end
for _, k in ipairs({"minimap", "sheet", "move", "others", "inraid", "show"}) do local r = row(k) r.control:Click() ok(T.Get(k) == 0, k .. " unchecks") end
ok(not OwOTailsMinimapButton:IsShown(), "minimap button hides") ok(not OwOTailsSheetButton:IsShown(), "sheet button hides")
ok(row("range").enabled == false and row("others").enabled == false, "greyed out without Show tails")
row("show").control:Click() row("hd").control:Click() ok(T.Get("hd") == 1, "hd checks")
OptionsFrame_RevertOptions()
for _, k in ipairs(keys) do ok(T.Get(k) == T.view[k][1], "Cancel restores " .. k) end
ok(OwOTailsMinimapButton:IsShown() and OwOTailsSheetButton:IsShown(), "buttons back after Cancel")
HideUIPanel(OptionsFrame) HideUIPanel(GameMenuFrame) T.ShowOptions()
T.Set("most", 5) T.Set("show", 0) OptionsFrame_SetDefaults() ok(T.Get("most") == 15 and T.Get("show") == 1, "Defaults")

for i = 1, table.getn(GameOptions) do if GameOptions[i].options then OptionsListButton_OnClick(i) end end ok(true, "all pages open")
OwOTailsCustomize() ok(T.shown and not OptionsFrame:IsVisible() and not GameMenuFrame:IsVisible(), "customize button") T.Close()
OwOTailsMinimapButton:Click() ok(T.shown, "minimap click opens") OwOTailsMinimapButton:Click() ok(not T.shown, "and closes")
OwOTailsMinimapButton:Click("RightButton") ok(OptionsFrame:IsVisible(), "minimap right-click opens the options") HideUIPanel(OptionsFrame) HideUIPanel(GameMenuFrame)
ToggleCharacter("PaperDollFrame") OwOTailsSheetButton:Click() ok(T.shown, "sheet click opens") T.Close() if CharacterFrame:IsVisible() then ToggleCharacter("PaperDollFrame") end
T.Set("angle", 90) local x = OwOTailsMinimapButton:GetCenter() local mx = Minimap:GetCenter() ok(math.abs(x - mx) < 2, "minimap angle") OwOTailSave("view.angle", "") 
for _, k in ipairs(keys) do OwOTailSave("view." .. k, was[k] or "") end T.Apply()
return n .. " checks; " .. (bad == "" and "all ok" or "BAD: " .. bad)
