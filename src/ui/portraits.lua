-- OwOTails: round 3D portraits on the game's own unit frames, in place of the flat pictures. Embedded in OwOTails.dll, run after options.lua.
-- ClassicAPI points the camera at the face and cuts the model to a circle (SetPortraitZoom, SetPortraitClip); without it nothing happens here,
-- and the flat pictures keep the ears the DLL gives them.
local T = OwOTails
local P = {slots = {}}
T.portraits = P

function P.Add(name, unit)
  local t = getglobal(name)
  if t and t.GetTexture and not P.slots[t] then P.slots[t] = {texture = t, unit = unit} end
end
P.Add("PlayerPortrait", "player") P.Add("TargetPortrait", "target") P.Add("TargetofTargetPortrait", "targettarget")
for i = 1, 4 do P.Add("PartyMemberFrame" .. i .. "Portrait", "party" .. i) end

-- The model goes between the picture and the frame's ring, which is two levels up. false if this client can't cut it round.
local function build(s)
  if s.model ~= nil then return s.model end
  local parent = s.texture:GetParent()
  local m = CreateFrame("PlayerModel", nil, parent)
  if not (m.SetPortraitZoom and m.SetPortraitClip) or not m:SetPortraitClip(true) then m:Hide() s.model = false return false end
  m:SetFrameLevel(parent:GetFrameLevel() + 1)
  m:SetPoint("TOPLEFT", s.texture, "TOPLEFT", 3, -3) m:SetPoint("BOTTOMRIGHT", s.texture, "BOTTOMRIGHT", -3, 3)
  s.back = parent:CreateTexture(nil, "BORDER")      -- something dark behind it, or the world shows around the head
  s.back:SetAllPoints(s.texture) s.back:SetTexture("Interface\\CharacterFrame\\TempPortraitAlphaMask") s.back:SetVertexColor(.09, .08, .1)
  OwOTailFrame(m, "round")      -- wears its ears, tail and collar, and leaves room for the ears
  s.model = m
  return m
end

-- again: load the unit anew, as it is somebody else or looks different now
function P.Update(s, again)
  local on = T.Get("portraits") == 2 and UnitExists(s.unit) and UnitIsVisible(s.unit) and build(s)      -- somebody far away has no body here, only the picture
  if not on then
    if s.on then s.on = nil s.model:Hide() s.back:Hide() s.texture:SetAlpha(1) end
    return
  end
  local scale = s.texture:GetParent():GetEffectiveScale()      -- another UI scale aims the camera anew
  if s.on and not again and s.scale == scale then return end
  s.scale = scale
  s.on = true
  s.texture:SetAlpha(0) s.back:Show() s.model:Show()
  s.model:SetUnit(s.unit) s.model:SetPortraitZoom(1)
end
function P.All() for _, s in pairs(P.slots) do P.Update(s) end end

-- The game calls this whenever a portrait shows somebody else, or somebody changed.
local flat = SetPortraitTexture
function SetPortraitTexture(texture, unit)
  flat(texture, unit)
  local s = P.slots[texture]
  if s and unit then s.unit = unit P.Update(s, true) end
end

-- Whether party members are near enough to have a body changes without an event.
P.f = CreateFrame("Frame") P.wait = 1
P.f:SetScript("OnUpdate", function() P.wait = P.wait - arg1 if P.wait < 0 then P.wait = .5 P.All() end end)
