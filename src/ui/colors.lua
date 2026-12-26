-- The colour window: Color Picker Plus by medarrow (Paliri/Mishi), built in. It opens for the colours of this menu; the ones of other addons keep the game's window,
-- and whoever has the addon Color Picker Plus gets that instead (T.PickColor in menu.lua). It stands in for ColorPickerFrame, which stays shown out of sight:
-- every change is written back to it, and Okay and Cancel click its buttons.
local CPP = {}
OwOTails.picker = CPP
local Color = {}

local floor, min, max = math.floor, math.min, math.max
local find, sub, lower, gsub, format = string.find, string.sub, string.lower, string.gsub, string.format

function Color.Clamp(x, lo, hi)
	if x < lo then return lo end
	if x > hi then return hi end
	return x
end
local Clamp = Color.Clamp

function Color.Round(x)
	return floor(x + 0.5)
end

function Color.WrapHue(h)
	h = math.mod(h, 360)
	if h < 0 then h = h + 360 end
	return h
end

-- h 0..360, s/v 0..1
function Color.HSVtoRGB(h, s, v)
	if s <= 0 then return v, v, v end
	h = Color.WrapHue(h) / 60
	local i = floor(h)
	local f = h - i
	local p = v * (1 - s)
	local q = v * (1 - s * f)
	local t = v * (1 - s * (1 - f))
	if i == 0 then return v, t, p
	elseif i == 1 then return q, v, p
	elseif i == 2 then return p, v, t
	elseif i == 3 then return p, q, v
	elseif i == 4 then return t, p, v
	end
	return v, p, q
end

-- returns h (nil for grays), s, v
function Color.RGBtoHSV(r, g, b)
	local hi = max(r, g, b)
	local lo = min(r, g, b)
	local d = hi - lo
	local s = 0
	if hi > 0 then s = d / hi end
	if d <= 0 then return nil, s, hi end
	local h
	if hi == r then
		h = (g - b) / d
	elseif hi == g then
		h = (b - r) / d + 2
	else
		h = (r - g) / d + 4
	end
	return Color.WrapHue(h * 60), s, hi
end

-- HSL <-> HSV (shared hue)
function Color.HSVtoHSL(s, v)
	local l = v * (1 - s / 2)
	local m = min(l, 1 - l)
	if m <= 0 then return nil, l end -- saturation undefined at black/white
	return (v - l) / m, l
end

function Color.HSLtoHSV(s, l)
	local v = l + s * min(l, 1 - l)
	if v <= 0 then return 0, 0 end
	return 2 * (1 - l / v), v
end

function Color.HSLtoRGB(h, s, l)
	local sv, v = Color.HSLtoHSV(s, l)
	return Color.HSVtoRGB(h, sv, v)
end

function Color.ToHex(r, g, b)
	return format("%02X%02X%02X", Color.Round(Clamp(r, 0, 1) * 255), Color.Round(Clamp(g, 0, 1) * 255), Color.Round(Clamp(b, 0, 1) * 255))
end

local function Trim(s)
	return (gsub(s, "^%s*(.-)%s*$", "%1"))
end

local function HexPair(s, i)
	return tonumber(sub(s, i, i + 1), 16) / 255
end

-- Accepts: RRGGBB, #RRGGBB, 0xRRGGBB, RGB, AARRGGBB, |cAARRGGBB..., "r, g, b[, a]" (0-255 or 0-1),
-- rgb(...)/rgba(...), hsl(h, s%, l%). Returns r, g, b, a (a may be nil) or nil.
function Color.Parse(text)
	if not text then return nil end
	local t = lower(Trim(text))
	if t == "" then return nil end

	local _, _, code = find(t, "^|c(%x%x%x%x%x%x%x%x)")
	if code then
		return HexPair(code, 3), HexPair(code, 5), HexPair(code, 7), HexPair(code, 1)
	end

	local isHSL = find(t, "^hs[lv]")
	local isHSV = find(t, "^hsv")
	local nums = {}
	for n in string.gfind(t, "%-?[%d%.]+") do
		local v = tonumber(n)
		if v then table.insert(nums, v) end
	end

	local h = gsub(t, "^#", "")
	h = gsub(h, "^0x", "")
	if find(h, "^%x%x%x%x%x%x$") then
		return HexPair(h, 1), HexPair(h, 3), HexPair(h, 5), nil
	elseif find(h, "^%x%x%x%x%x%x%x%x$") then
		-- WoW style AARRGGBB
		return HexPair(h, 3), HexPair(h, 5), HexPair(h, 7), HexPair(h, 1)
	elseif find(h, "^%x%x%x$") then
		local r = tonumber(sub(h, 1, 1), 16)
		local g = tonumber(sub(h, 2, 2), 16)
		local b = tonumber(sub(h, 3, 3), 16)
		return r * 17 / 255, g * 17 / 255, b * 17 / 255, nil
	end

	if table.getn(nums) < 3 then return nil end
	local a = nums[4]
	if a then
		if a > 1 then a = a / 100 end
		a = Clamp(a, 0, 1)
	end
	if isHSL then
		local hh, s, l = nums[1], nums[2], nums[3]
		if s > 1 or l > 1 then s, l = s / 100, l / 100 end
		s, l = Clamp(s, 0, 1), Clamp(l, 0, 1)
		if isHSV then
			local r, g, b = Color.HSVtoRGB(hh, s, l)
			return r, g, b, a
		end
		local r, g, b = Color.HSLtoRGB(hh, s, l)
		return r, g, b, a
	end
	local r, g, b = nums[1], nums[2], nums[3]
	if r > 1 or g > 1 or b > 1 then
		r, g, b = r / 255, g / 255, b / 255
	end
	return Clamp(r, 0, 1), Clamp(g, 0, 1), Clamp(b, 0, 1), a
end

local Round = Color.Round
local format = string.format
local tinsert, tremove, getn = table.insert, table.remove, table.getn

local WHITE = "Interface\\Buttons\\WHITE8X8"
local MAX_HISTORY = 20
local MAX_FAVORITES = 23

CPP.h, CPP.s, CPP.v, CPP.a = 0, 0, 1, 1
CPP.r, CPP.g, CPP.b = 1, 1, 1
CPP.hslS = 0

-- What it remembers, for all characters, in OwOTails.ini: the page; then the colours used last, the favourites and the copied one
CPP.db = { tab = 1, scale = 1, history = {}, favorites = {} }
do
	local _, _, tab, a, b, c = string.find(OwOTailLoad("colours") or "", "^(%d);(%x*);(%x*);(%x*)$")
	local function list(to, s)
		for x in string.gfind(s or "", "%x%x%x%x%x%x") do tinsert(to, { Color.Parse(x) }) end
		return to
	end
	if tab then
		CPP.db.tab = Clamp(tonumber(tab), 1, 4)
		list(CPP.db.history, a) list(CPP.db.favorites, b)
		CPP.db.clipboard = list({}, c)[1]
	end
end
function CPP:Save()
	local db = self.db
	local function join(l) local s = "" for _, v in ipairs(l) do s = s .. Color.ToHex(v[1], v[2], v[3]) end return s end
	OwOTailSave("colours", db.tab .. ";" .. join(db.history) .. ";" .. join(db.favorites) .. ";" .. join({ db.clipboard }))
end

local function Print(msg)
	DEFAULT_CHAT_FRAME:AddMessage("OwO Tails: " .. msg)
end

local function Size(f, w, h)
	f:SetWidth(w)
	f:SetHeight(h)
end

local function SolidTexture(parent, layer, r, g, b, a)
	local t = parent:CreateTexture(nil, layer)
	t:SetTexture(WHITE)
	t:SetVertexColor(r or 1, g or 1, b or 1, a or 1)
	return t
end

---------------------------------------------------------------------------------------------------------------
-- Widgets
---------------------------------------------------------------------------------------------------------------

-- A frame with a 1px dark border; returns the inner frame.
local function Bordered(parent, w, h)
	local holder = CreateFrame("Frame", nil, parent)
	Size(holder, w + 2, h + 2)
	local border = SolidTexture(holder, "BACKGROUND", 0, 0, 0, 1)
	border:SetAllPoints(holder)
	local inner = CreateFrame("Frame", nil, holder)
	Size(inner, w, h)
	inner:SetPoint("TOPLEFT", holder, "TOPLEFT", 1, -1)
	inner.holder = holder
	return inner
end

-- Click or drag to pick: onPick(fx, fy) with fractions 0..1 from the bottom-left.
local function MakePickable(f, onPick, onWheel)
	f:EnableMouse(true)
	local function Pick()
		local x, y = GetCursorPosition()
		local s = f:GetEffectiveScale()
		local left, bottom = f:GetLeft(), f:GetBottom()
		if not left then return end
		local fx = Clamp((x / s - left) / f:GetWidth(), 0, 1)
		local fy = Clamp((y / s - bottom) / f:GetHeight(), 0, 1)
		onPick(fx, fy)
	end
	f:SetScript("OnMouseDown", function()
		f.dragging = true
		Pick()
	end)
	f:SetScript("OnMouseUp", function()
		f.dragging = nil
	end)
	f:SetScript("OnHide", function()
		f.dragging = nil
	end)
	f:SetScript("OnUpdate", function()
		if f.dragging then Pick() end
	end)
	if onWheel then
		f:EnableMouseWheel(true)
		f:SetScript("OnMouseWheel", function()
			local step = 1
			if IsShiftKeyDown() then step = 10 end
			onWheel(arg1 * step)
		end)
	end
end

-- A horizontal or vertical bar made of `segments` two-stop gradients.
local function GradientBar(parent, w, h, segments, vertical)
	local bar = Bordered(parent, w, h)
	bar.segs = {}
	bar.vertical = vertical
	for i = 1, segments do
		local t = bar:CreateTexture(nil, "ARTWORK")
		t:SetTexture(WHITE)
		if vertical then
			Size(t, w, h / segments)
			t:SetPoint("TOPLEFT", bar, "TOPLEFT", 0, -(i - 1) * h / segments)
		else
			Size(t, w / segments, h)
			t:SetPoint("TOPLEFT", bar, "TOPLEFT", (i - 1) * w / segments, 0)
		end
		bar.segs[i] = t
	end
	-- stops: list of {r, g, b} (segments + 1 entries), left to right / top to bottom
	function bar:SetStops(stops)
		for i = 1, getn(self.segs) do
			local a, b = stops[i], stops[i + 1]
			if self.vertical then
				-- vertical gradients run bottom (min) to top (max)
				self.segs[i]:SetGradient("VERTICAL", b[1], b[2], b[3], a[1], a[2], a[3])
			else
				self.segs[i]:SetGradient("HORIZONTAL", a[1], a[2], a[3], b[1], b[2], b[3])
			end
		end
	end

	-- marker: white line with a dark outline
	local mk = CreateFrame("Frame", nil, bar)
	mk:SetFrameLevel(bar:GetFrameLevel() + 2)
	if vertical then Size(mk, w + 6, 5) else Size(mk, 5, h + 6) end
	local o = SolidTexture(mk, "ARTWORK", 0, 0, 0, 1)
	o:SetAllPoints(mk)
	local l = SolidTexture(mk, "OVERLAY", 1, 1, 1, 1)
	l:SetPoint("TOPLEFT", mk, "TOPLEFT", 1, -1)
	l:SetPoint("BOTTOMRIGHT", mk, "BOTTOMRIGHT", -1, 1)
	bar.marker = mk
	function bar:SetMarker(frac)
		self.marker:ClearAllPoints()
		if self.vertical then
			self.marker:SetPoint("CENTER", self, "TOP", 0, -frac * self:GetHeight())
		else
			self.marker:SetPoint("CENTER", self, "LEFT", frac * self:GetWidth(), 0)
		end
	end
	return bar
end

local function ShowColorTooltip(owner, title, r, g, b, a, hint)
	GameTooltip:SetOwner(owner, "ANCHOR_TOP")
	if title then GameTooltip:AddLine(title, 1, 1, 1) end
	GameTooltip:AddLine("#" .. Color.ToHex(r, g, b), r, g, b)
	local line = format("RGB %d, %d, %d", Round(r * 255), Round(g * 255), Round(b * 255))
	if a and a < 1 then line = line .. format("  A %d%%", Round(a * 100)) end
	GameTooltip:AddLine(line, 0.8, 0.8, 0.8)
	if hint then GameTooltip:AddLine(hint, 0.5, 0.8, 1) end
	GameTooltip:Show()
end

-- A clickable color square. Fields: .r .g .b .a .name; onClick(self, button)
local function Swatch(parent, size, onClick)
	local b = CreateFrame("Button", nil, parent)
	Size(b, size, size)
	local bg = SolidTexture(b, "BACKGROUND", 0, 0, 0, 1)
	bg:SetAllPoints(b)
	local c = SolidTexture(b, "ARTWORK", 1, 1, 1, 1)
	c:SetPoint("TOPLEFT", b, "TOPLEFT", 1, -1)
	c:SetPoint("BOTTOMRIGHT", b, "BOTTOMRIGHT", -1, 1)
	b.tex = c
	b:SetHighlightTexture("Interface\\Buttons\\ButtonHilight-Square")
	b:RegisterForClicks("LeftButtonUp", "RightButtonUp")
	b:SetScript("OnClick", function()
		if onClick and b.r then onClick(b, arg1) end
	end)
	b:SetScript("OnEnter", function()
		if b.r then ShowColorTooltip(b, b.name, b.r, b.g, b.b, b.a, b.hint) end
	end)
	b:SetScript("OnLeave", function() GameTooltip:Hide() end)
	function b:SetColor(r, g, bb, a, name, hint)
		self.r, self.g, self.b, self.a, self.name, self.hint = r, g, bb, a, name, hint
		if r then
			self.tex:SetVertexColor(r, g, bb, 1)
			self:Show()
		else
			self:Hide()
		end
	end
	return b
end

local function Label(parent, text, font, point, rel, relPoint, x, y)
	local fs = parent:CreateFontString(nil, "OVERLAY", font or "GameFontNormalSmall")
	fs:SetText(text)
	fs:SetPoint(point, rel or parent, relPoint or point, x or 0, y or 0)
	return fs
end

local function Button(name, parent, text, w, h, onClick)
	local b = CreateFrame("Button", name, parent, "UIPanelButtonTemplate")
	Size(b, w, h)
	b:SetText(text)
	b:SetScript("OnClick", onClick)
	return b
end

---------------------------------------------------------------------------------------------------------------
-- State
---------------------------------------------------------------------------------------------------------------

function CPP:GetHSL()
	local s, l = Color.HSVtoHSL(self.s, self.v)
	if s then self.hslS = s else s = self.hslS end
	return self.h, s, l
end

function CPP:Commit(source, noPush)
	if source ~= "init" and source ~= "blizz" then self.userTouched = true end
	self:Refresh(source)
	if not noPush then self:Push() end
end

function CPP:SetHSV(h, s, v, source, noPush)
	self.h = Color.WrapHue(h)
	self.s = Clamp(s, 0, 1)
	self.v = Clamp(v, 0, 1)
	self.r, self.g, self.b = Color.HSVtoRGB(self.h, self.s, self.v)
	self:Commit(source, noPush)
end

function CPP:SetRGB(r, g, b, source, noPush)
	r, g, b = Clamp(r, 0, 1), Clamp(g, 0, 1), Clamp(b, 0, 1)
	local h, s, v = Color.RGBtoHSV(r, g, b)
	if h then self.h = h end
	if v > 0 then self.s = s end -- keep saturation through black so the wheel thumb does not jump
	self.v = v
	self.r, self.g, self.b = r, g, b
	self:Commit(source, noPush)
end

function CPP:SetHSL(h, s, l, source)
	self.hslS = Clamp(s, 0, 1)
	local sv, v = Color.HSLtoHSV(self.hslS, Clamp(l, 0, 1))
	if v <= 0 then sv = self.s end
	self:SetHSV(h, sv, v, source)
end

function CPP:SetAlpha(a, source, noPush)
	self.a = Clamp(a, 0, 1)
	if source ~= "init" and source ~= "blizz" then self.userTouched = true end
	self:RefreshAlpha(source)
	if not noPush and self.proxying and self.hasOpacity and OpacitySliderFrame then
		self.pushing = true
		OpacitySliderFrame:SetValue(1 - self.a) -- the stock slider stores transparency
		self.pushing = nil
	end
end

-- applies a color from a swatch/clipboard, with its alpha when it has one
function CPP:Apply(r, g, b, a)
	self:SetRGB(r, g, b, "swatch")
	if a and self.hasOpacity then self:SetAlpha(a, "swatch") end
end

function CPP:Push()
	if not self.proxying then return end
	self.pushing = true
	ColorPickerFrame:SetColorRGB(self.r, self.g, self.b)
	self.pushing = nil
end

---------------------------------------------------------------------------------------------------------------
-- Refresh
---------------------------------------------------------------------------------------------------------------

function CPP:Refresh(source)
	local f = self.frame
	if not f then return end
	local r, g, b = self.r, self.g, self.b
	local h, s, v = self.h, self.s, self.v

	f.newSwatch.tex:SetVertexColor(r, g, b, 1)
	f.newSwatch.r, f.newSwatch.g, f.newSwatch.b = r, g, b

	-- wheel
	if source ~= "wheel" then
		self.updatingWheel = true
		if OwOColorsWheel.SetColorHSV then
			OwOColorsWheel:SetColorHSV(h, s, v)
		else
			OwOColorsWheel:SetColorRGB(r, g, b)
		end
		self.updatingWheel = nil
	end

	-- square
	local hr, hg, hb = Color.HSVtoRGB(h, 1, 1)
	f.svBase:SetVertexColor(hr, hg, hb, 1)
	f.svThumb:ClearAllPoints()
	f.svThumb:SetPoint("CENTER", f.sv, "BOTTOMLEFT", s * f.sv:GetWidth(), v * f.sv:GetHeight())
	f.hueBar:SetMarker(h / 360)

	-- sliders
	local _, hs, hl = self:GetHSL()
	local bars = f.bars
	bars.R:SetStops({ { 0, g, b }, { 1, g, b } })
	bars.G:SetStops({ { r, 0, b }, { r, 1, b } })
	bars.B:SetStops({ { r, g, 0 }, { r, g, 1 } })
	local gr, gg, gb = Color.HSLtoRGB(h, 0, hl)
	local fr, fg, fb = Color.HSLtoRGB(h, 1, hl)
	bars.S:SetStops({ { gr, gg, gb }, { fr, fg, fb } })
	local mr, mg, mb = Color.HSLtoRGB(h, hs, 0.5)
	bars.L:SetStops({ { 0, 0, 0 }, { mr, mg, mb }, { 1, 1, 1 } })
	bars.R:SetMarker(r)
	bars.G:SetMarker(g)
	bars.B:SetMarker(b)
	bars.H:SetMarker(h / 360)
	bars.S:SetMarker(hs)
	bars.L:SetMarker(hl)

	-- text fields
	self:SetBoxText("HEX", Color.ToHex(r, g, b), source)
	self:SetBoxText("R", Round(r * 255), source)
	self:SetBoxText("G", Round(g * 255), source)
	self:SetBoxText("B", Round(b * 255), source)
	self:SetBoxText("H", math.mod(Round(h), 360), source)
	self:SetBoxText("S", Round(hs * 100), source)
	self:SetBoxText("L", Round(hl * 100), source)

	self:RefreshDerived()
	self:RefreshAlpha(source)
end

function CPP:RefreshAlpha(source)
	local f = self.frame
	if not f then return end
	local r, g, b, a = self.r, self.g, self.b, self.a
	f.alphaGrad:SetGradientAlpha("HORIZONTAL", r, g, b, 0, r, g, b, 1)
	f.alphaBar:SetMarker(a)
	f.newSwatch.a = a
	self:SetBoxText("A", Round(a * 100), source)
end

-- shades and harmonies on the swatch tab
function CPP:RefreshDerived()
	local f = self.frame
	local h, s = self:GetHSL()
	for i = 1, getn(f.shades) do
		local l = 1 - i / (getn(f.shades) + 1)
		local r, g, b = Color.HSLtoRGB(h, s, l)
		f.shades[i]:SetColor(r, g, b, nil, format("Shade (lightness %d%%)", Round(l * 100)))
	end
	local _, _, l = self:GetHSL()
	for i, def in ipairs(self.harmonies) do
		local r, g, b = Color.HSLtoRGB(h + def[2], s, l)
		f.harmony[i]:SetColor(r, g, b, nil, def[1])
	end
end

---------------------------------------------------------------------------------------------------------------
-- Text fields
---------------------------------------------------------------------------------------------------------------

local boxOrder = { "HEX", "R", "G", "B", "H", "S", "L", "A" }
local boxMax = { R = 255, G = 255, B = 255, H = 360, S = 100, L = 100, A = 100 }

-- a box the user is typing in is left alone; any other change (swatch, wheel, paste) rewrites it
function CPP:SetBoxText(key, text, source)
	local e = self.frame.boxes[key]
	if not e or (e.hasFocus and source == "box") then return end
	e.settingText = true
	e:SetText(tostring(text))
	e.settingText = nil
end

function CPP:ApplyBox(key, text, final)
	if key == "HEX" then
		local r, g, b, a = Color.Parse(text)
		if r then
			self:SetRGB(r, g, b, "box")
			if a and self.hasOpacity then self:SetAlpha(a, "box") end
		end
		return
	end
	local n = tonumber(text)
	if not n then return end
	n = Clamp(n, 0, boxMax[key])
	if key == "R" or key == "G" or key == "B" then
		local r, g, b = self.r, self.g, self.b
		if key == "R" then r = n / 255 elseif key == "G" then g = n / 255 else b = n / 255 end
		self:SetRGB(r, g, b, "box")
	elseif key == "A" then
		self:SetAlpha(n / 100, "box")
	else
		local h, s, l = self:GetHSL()
		if key == "H" then h = n elseif key == "S" then s = n / 100 else l = n / 100 end
		self:SetHSL(h, s, l, "box")
	end
end

function CPP:FocusNext(key, back)
	local idx = 1
	for i, k in ipairs(boxOrder) do if k == key then idx = i end end
	local n = getn(boxOrder)
	for step = 1, n do
		local j
		if back then j = math.mod(idx - 1 - step + n * 2, n) + 1 else j = math.mod(idx - 1 + step, n) + 1 end
		local e = self.frame.boxes[boxOrder[j]]
		if e and e:IsVisible() then
			e:SetFocus()
			return
		end
	end
end

local function CreateBox(parent, key, w)
	local e = CreateFrame("EditBox", "OwOColorsBox" .. key, parent, "InputBoxTemplate")
	Size(e, w, 20)
	e:SetAutoFocus(false)
	if key == "HEX" then
		e:SetMaxLetters(24)
	else
		e:SetMaxLetters(3)
		e:SetNumeric(true)
	end
	e.key = key
	e:SetScript("OnEditFocusGained", function()
		e.hasFocus = true
		e:HighlightText()
	end)
	e:SetScript("OnEditFocusLost", function()
		e.hasFocus = nil
		e:HighlightText(0, 0)
		CPP:ApplyBox(key, e:GetText(), true)
		CPP:Refresh("boxdone") -- reformat this box
	end)
	e:SetScript("OnEnterPressed", function()
		CPP:ApplyBox(key, e:GetText(), true)
		e:ClearFocus()
	end)
	e:SetScript("OnEscapePressed", function()
		e:ClearFocus()
	end)
	e:SetScript("OnTabPressed", function()
		CPP:FocusNext(key, IsShiftKeyDown())
	end)
	e:SetScript("OnTextChanged", function()
		if e.settingText or not e.hasFocus then return end
		local text = e:GetText()
		if key == "HEX" then
			-- live only for complete codes, everything else waits for Enter
			local t = string.gsub(text, "^#", "")
			if string.find(t, "^%x%x%x%x%x%x$") then CPP:ApplyBox(key, text) end
		else
			CPP:ApplyBox(key, text)
		end
	end)
	if key ~= "HEX" then
		e:EnableMouseWheel(true)
		e:SetScript("OnMouseWheel", function()
			local n = tonumber(e:GetText()) or 0
			local step = arg1
			if IsShiftKeyDown() then step = step * 10 end
			n = n + step
			if key == "H" then
				n = math.mod(n + 360, 360)
			else
				n = Clamp(n, 0, boxMax[key])
			end
			CPP:ApplyBox(key, tostring(n), true)
		end)
	end
	return e
end

---------------------------------------------------------------------------------------------------------------
-- History, favorites, clipboard
---------------------------------------------------------------------------------------------------------------

local function SameColor(c, r, g, b)
	return Color.ToHex(c[1], c[2], c[3]) == Color.ToHex(r, g, b)
end

function CPP:AddHistory()
	local list = self.db.history
	local r, g, b, a = self.r, self.g, self.b, self.a
	for i = getn(list), 1, -1 do
		if SameColor(list[i], r, g, b) then tremove(list, i) end
	end
	tinsert(list, 1, { r, g, b, a })
	while getn(list) > MAX_HISTORY do tremove(list) end
	self:RefreshLists()
end

function CPP:AddFavorite(r, g, b, a)
	local list = self.db.favorites
	for i = 1, getn(list) do
		if SameColor(list[i], r, g, b) then return end
	end
	if getn(list) >= MAX_FAVORITES then
		Print("favorites are full; right-click one to remove it.")
		return
	end
	tinsert(list, { r, g, b, a })
	self:RefreshLists()
end

function CPP:RefreshLists()
	self:Save()
	local f = self.frame
	if not f then return end
	local hist = self.db.history
	for i = 1, getn(f.history) do
		local c = hist[i]
		if c then
			f.history[i]:SetColor(c[1], c[2], c[3], c[4], "Recent", "Shift-click: add to favorites")
		else
			f.history[i]:SetColor(nil)
		end
	end
	local fav = self.db.favorites
	for i = 1, getn(f.favorites) do
		local c = fav[i]
		if c then
			f.favorites[i]:SetColor(c[1], c[2], c[3], c[4], "Favorite", "Right-click: remove")
		else
			f.favorites[i]:SetColor(nil)
		end
	end
	local clip = self.db.clipboard
	if clip then
		f.clipSwatch.tex:SetVertexColor(clip[1], clip[2], clip[3], 1)
		f.clipSwatch:Show()
		f.pasteButton:Enable()
	else
		f.clipSwatch:Hide()
		f.pasteButton:Disable()
	end
end

function CPP:Copy()
	self.db.clipboard = { self.r, self.g, self.b, self.a }
	self:RefreshLists()
	-- select the hex code so Ctrl+C puts it on the system clipboard too
	local e = self.frame.boxes.HEX
	e:SetFocus()
	e:HighlightText()
end

function CPP:Paste()
	local c = self.db.clipboard
	if c then self:Apply(c[1], c[2], c[3], c[4]) end
end

---------------------------------------------------------------------------------------------------------------
-- Palettes
---------------------------------------------------------------------------------------------------------------

local BASIC = {
	{ "Black", 0, 0, 0 }, { "Dark gray", 0.25, 0.25, 0.25 }, { "Gray", 0.5, 0.5, 0.5 }, { "Light gray", 0.75, 0.75, 0.75 },
	{ "White", 1, 1, 1 }, { "Red", 1, 0, 0 }, { "Orange", 1, 0.5, 0 }, { "Yellow", 1, 1, 0 },
	{ "Green", 0, 1, 0 }, { "Cyan", 0, 1, 1 }, { "Blue", 0, 0, 1 }, { "Magenta", 1, 0, 1 },
}
CPP.harmonies = {
	{ "Complement", 180 }, { "Triad", 120 }, { "Triad", 240 }, { "Analogous", -30 }, { "Analogous", 30 },
	{ "Split complement", 150 }, { "Split complement", 210 },
}

---------------------------------------------------------------------------------------------------------------
-- Window
---------------------------------------------------------------------------------------------------------------

local TAB_NAMES = { "Wheel", "Square", "Sliders", "Swatches" }

function CPP:SelectTab(i)
	local f = self.frame
	self.db.tab = i
	self:Save()
	for j = 1, getn(TAB_NAMES) do
		local tab, view = f.tabs[j], f.views[j]
		if j == i then
			view:Show()
			tab:SetBackdropColor(0.35, 0.35, 0.45, 1)
			tab:SetBackdropBorderColor(1, 0.82, 0, 1)
			tab.text:SetTextColor(1, 1, 1)
		else
			view:Hide()
			tab:SetBackdropColor(0.08, 0.08, 0.1, 1)
			tab:SetBackdropBorderColor(0.5, 0.5, 0.5, 1)
			tab.text:SetTextColor(1, 0.82, 0)
		end
	end
end

local function Wheel()      -- the game draws the wheel and the bar beside it
	local w = CreateFrame("ColorSelect", "OwOColorsWheel", UIParent)
	Size(w, 180, 134)
	local function tex(file, x, y, wide, high, l, r, t, b)
		local p = w:CreateTexture(nil, "ARTWORK")
		Size(p, wide, high)
		if file then p:SetTexture(file) p:SetTexCoord(l, r, t, b) else p:SetPoint("TOPLEFT", w, "TOPLEFT", x, y) end
		return p
	end
	local thumbs = "Interface\\Buttons\\UI-ColorPicker-Buttons"
	w:SetColorWheelTexture(tex(nil, 0, -3, 128, 128))
	w:SetColorWheelThumbTexture(tex(thumbs, 0, 0, 10, 10, 0, .15625, 0, .625))
	w:SetColorValueTexture(tex(nil, 148, -3, 32, 128))
	w:SetColorValueThumbTexture(tex(thumbs, 0, 0, 48, 14, .25, 1, 0, .875))
	w:SetScript("OnColorSelect", function() CPP:OnWheelSelect() end)
end

function CPP:CreateWindow()
	Wheel()
	local f = CreateFrame("Frame", "OwOColorsFrame", UIParent)
	self.frame = f
	Size(f, 460, 304)
	f:SetPoint("CENTER", UIParent, "CENTER", 0, 60)
	f:SetFrameStrata("DIALOG")
	f:SetToplevel(true)
	f:EnableMouse(true)
	f:SetMovable(true)
	if f.SetClampedToScreen then f:SetClampedToScreen(true) end
	f:RegisterForDrag("LeftButton")
	f:SetScript("OnDragStart", function() f:StartMoving() end)
	f:SetScript("OnDragStop", function() f:StopMovingOrSizing() end)
	f:SetBackdrop({
		bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background",
		edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border",
		tile = true, tileSize = 32, edgeSize = 32,
		insets = { left = 11, right = 12, top = 12, bottom = 11 },
	})
	f:Hide()
	tinsert(UISpecialFrames, "OwOColorsFrame") -- Escape closes (and cancels)

	local back = SolidTexture(f, "BACKGROUND", .06, .06, .07, 1)      -- the menu behind it would shine through
	back:SetPoint("TOPLEFT", f, "TOPLEFT", 11, -11) back:SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -12, 11)
	local header = f:CreateTexture(nil, "ARTWORK")
	header:SetTexture("Interface\\DialogFrame\\UI-DialogBox-Header")
	Size(header, 300, 64)
	header:SetPoint("TOP", f, "TOP", 0, 12)
	Label(f, "Color Picker Plus", "GameFontNormal", "TOP", header, "TOP", 0, -14)

	local close = CreateFrame("Button", nil, f, "UIPanelCloseButton")
	close:SetPoint("TOPRIGHT", f, "TOPRIGHT", -4, -4)
	close:SetScript("OnClick", function() CPP:Cancel() end)

	-- tabs
	f.tabs, f.views = {}, {}
	local area = CreateFrame("Frame", nil, f)
	Size(area, 240, 140)
	area:SetPoint("TOPLEFT", f, "TOPLEFT", 18, -56)
	for i, name in ipairs(TAB_NAMES) do
		local tab = CreateFrame("Button", nil, f)
		Size(tab, 58, 20)
		tab:SetPoint("TOPLEFT", f, "TOPLEFT", 18 + (i - 1) * 61, -30)
		tab:SetBackdrop({
			bgFile = WHITE, edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border",
			tile = false, edgeSize = 10, insets = { left = 2, right = 2, top = 2, bottom = 2 },
		})
		tab.text = Label(tab, name, "GameFontNormalSmall", "CENTER")
		tab:SetHighlightTexture("Interface\\Buttons\\UI-Listbox-Highlight2")
		local index = i
		tab:SetScript("OnClick", function() CPP:SelectTab(index) end)
		f.tabs[i] = tab
		local view = CreateFrame("Frame", nil, area)
		view:SetAllPoints(area)
		f.views[i] = view
	end

	-- 1: wheel (engine-drawn ColorSelect from Wheel.xml)
	local wheel = OwOColorsWheel
	wheel:SetParent(f.views[1])
	wheel:ClearAllPoints()
	wheel:SetPoint("TOPLEFT", f.views[1], "TOPLEFT", 30, 0)
	wheel:Show()

	-- 2: saturation/value square + hue bar
	local sv = Bordered(f.views[2], 128, 128)
	sv.holder:SetPoint("TOPLEFT", f.views[2], "TOPLEFT", 30, -2)
	f.sv = sv
	f.svBase = SolidTexture(sv, "BACKGROUND", 1, 0, 0, 1)
	f.svBase:SetAllPoints(sv)
	local whiteGrad = sv:CreateTexture(nil, "BORDER")
	whiteGrad:SetTexture(WHITE)
	whiteGrad:SetAllPoints(sv)
	whiteGrad:SetGradientAlpha("HORIZONTAL", 1, 1, 1, 1, 1, 1, 1, 0)
	local blackGrad = sv:CreateTexture(nil, "ARTWORK")
	blackGrad:SetTexture(WHITE)
	blackGrad:SetAllPoints(sv)
	blackGrad:SetGradientAlpha("VERTICAL", 0, 0, 0, 1, 0, 0, 0, 0)
	f.svThumb = sv:CreateTexture(nil, "OVERLAY")
	f.svThumb:SetTexture("Interface\\Buttons\\UI-ColorPicker-Buttons")
	f.svThumb:SetTexCoord(0, 0.15625, 0, 0.625)
	Size(f.svThumb, 10, 10)
	MakePickable(sv, function(x, y) CPP:SetHSV(CPP.h, x, y, "square") end)

	local hueStops = {}
	for i = 0, 6 do
		local r, g, b = Color.HSVtoRGB(i * 60, 1, 1)
		hueStops[i + 1] = { r, g, b }
	end
	f.hueBar = GradientBar(f.views[2], 24, 128, 6, true)
	f.hueBar.holder:SetPoint("TOPLEFT", f.views[2], "TOPLEFT", 176, -2)
	f.hueBar:SetStops(hueStops)
	MakePickable(f.hueBar,
		function(x, y) CPP:SetHSV(min((1 - y) * 360, 359.9), CPP.s, CPP.v, "hue") end,
		function(d) CPP:SetHSV(CPP.h - d, CPP.s, CPP.v, "hue") end)

	-- 3: sliders
	f.bars = {}
	local barDefs = { "R", "G", "B", "H", "S", "L" }
	for i, key in ipairs(barDefs) do
		local segs = 1
		if key == "H" then segs = 6 elseif key == "L" then segs = 2 end
		local bar = GradientBar(f.views[3], 212, 12, segs)
		bar.holder:SetPoint("TOPLEFT", f.views[3], "TOPLEFT", 20, -4 - (i - 1) * 22)
		Label(f.views[3], key, "GameFontNormalSmall", "RIGHT", bar.holder, "LEFT", -5, 0)
		f.bars[key] = bar
		local k = key
		local function OnPick(x)
			if k == "R" then CPP:SetRGB(x, CPP.g, CPP.b, "slider")
			elseif k == "G" then CPP:SetRGB(CPP.r, x, CPP.b, "slider")
			elseif k == "B" then CPP:SetRGB(CPP.r, CPP.g, x, "slider")
			else
				local h, s, l = CPP:GetHSL()
				if k == "H" then h = min(x * 360, 359.9) elseif k == "S" then s = x else l = x end
				CPP:SetHSL(h, s, l, "slider")
			end
		end
		local function OnWheel(d)
			local cur
			if k == "R" then cur = CPP.r elseif k == "G" then cur = CPP.g elseif k == "B" then cur = CPP.b
			else
				local h, s, l = CPP:GetHSL()
				if k == "H" then
					CPP:SetHSL(Color.WrapHue(h + d), s, l, "slider")
					return
				elseif k == "S" then cur = s else cur = l end
				OnPick(Clamp(cur + d / 100, 0, 1))
				return
			end
			OnPick(Clamp(cur + d / 255, 0, 1))
		end
		MakePickable(bar, function(x) OnPick(x) end, OnWheel)
	end
	f.bars.H:SetStops(hueStops)

	-- 4: swatches
	local v4 = f.views[4]
	local function OnSwatch(sw, button)
		if button == "RightButton" then return end
		if IsShiftKeyDown() then
			CPP:AddFavorite(sw.r, sw.g, sw.b, sw.a)
		else
			CPP:Apply(sw.r, sw.g, sw.b, sw.a)
		end
	end
	local function Row(y, count, onClick)
		local list = {}
		for i = 1, count do
			local sw = Swatch(v4, 16, onClick or OnSwatch)
			sw:SetPoint("TOPLEFT", v4, "TOPLEFT", (i - 1) * 20, y)
			list[i] = sw
		end
		return list
	end
	local shiftHint = "Shift-click: add to favorites"
	for row = 0, 1 do      -- the colours that the arrows in the menu go through
		local list = Row(-20 * row, 12)
		for i = 1, 12 do
			local c = OwOTails.palette[row * 12 + i]
			if c then list[i]:SetColor(floor(c / 65536) / 255, floor(math.mod(c, 65536) / 256) / 255, math.mod(c, 256) / 255, nil, "Fur colour", shiftHint) end
		end
	end
	local basicRow = Row(-40, getn(BASIC))
	for i, c in ipairs(BASIC) do
		basicRow[i]:SetColor(c[2], c[3], c[4], nil, c[1], shiftHint)
	end
	f.shades = Row(-60, 12)
	f.harmony = Row(-80, getn(self.harmonies))
	for i = 1, getn(f.shades) do f.shades[i].hint = shiftHint end
	for i = 1, getn(f.harmony) do f.harmony[i].hint = shiftHint end
	f.favorites = {}
	for i = 1, MAX_FAVORITES do
		local sw = Swatch(v4, 16, function(sw, button)
			if button == "RightButton" then
				for j = getn(CPP.db.favorites), 1, -1 do
					if SameColor(CPP.db.favorites[j], sw.r, sw.g, sw.b) then tremove(CPP.db.favorites, j) end
				end
				GameTooltip:Hide()
				CPP:RefreshLists()
			else
				CPP:Apply(sw.r, sw.g, sw.b, sw.a)
			end
		end)
		local row, col = floor((i - 1) / 12), math.mod(i - 1, 12)
		sw:SetPoint("TOPLEFT", v4, "TOPLEFT", col * 20, -102 - row * 20)
		f.favorites[i] = sw
	end
	local add = CreateFrame("Button", nil, v4, "UIPanelButtonTemplate")
	Size(add, 18, 18)
	add:SetText("+")
	add:SetPoint("TOPLEFT", v4, "TOPLEFT", 11 * 20 - 1, -121)
	add:SetScript("OnClick", function() CPP:AddFavorite(CPP.r, CPP.g, CPP.b, CPP.hasOpacity and CPP.a or nil) end)
	add:SetScript("OnEnter", function()
		GameTooltip:SetOwner(add, "ANCHOR_TOP")
		GameTooltip:AddLine("Add current color to favorites")
		GameTooltip:Show()
	end)
	add:SetScript("OnLeave", function() GameTooltip:Hide() end)

	-- alpha bar with a checkerboard behind it
	local alpha = GradientBar(f, 182, 12, 1)
	alpha.holder:SetPoint("TOPLEFT", f, "TOPLEFT", 58, -208)
	for i = 0, 29 do
		for j = 0, 1 do
			local t = alpha:CreateTexture(nil, "BACKGROUND")
			t:SetTexture(WHITE)
			local shade = 0.35
			if math.mod(i + j, 2) == 0 then shade = 0.65 end
			t:SetVertexColor(shade, shade, shade, 1)
			Size(t, 182 / 30, 6)
			t:SetPoint("TOPLEFT", alpha, "TOPLEFT", i * 182 / 30, -j * 6)
		end
	end
	f.alphaGrad = alpha.segs[1]
	f.alphaBar = alpha
	f.alphaLabel = Label(f, "Opacity", "GameFontNormalSmall", "RIGHT", alpha.holder, "LEFT", -6, 0)
	MakePickable(alpha, function(x) CPP:SetAlpha(x, "alphabar") end,
		function(d) CPP:SetAlpha(CPP.a + d / 100, "alphabar") end)

	-- right column: new/old preview
	local col = 276
	f.newSwatch = Swatch(f, 30, function() end)
	Size(f.newSwatch, 82, 26)
	f.newSwatch:SetPoint("TOPLEFT", f, "TOPLEFT", col, -38)
	f.newSwatch.name = "New color"
	f.newSwatch.hint = "Shift-click: add to favorites"
	f.newSwatch:SetScript("OnClick", function()
		if IsShiftKeyDown() then CPP:AddFavorite(CPP.r, CPP.g, CPP.b, CPP.hasOpacity and CPP.a or nil) end
	end)
	f.oldSwatch = Swatch(f, 30, function() CPP:Revert() end)
	Size(f.oldSwatch, 82, 26)
	f.oldSwatch:SetPoint("LEFT", f.newSwatch, "RIGHT", 0, 0)
	Label(f, "New", "GameFontDisableSmall", "TOP", f.newSwatch, "BOTTOM", 0, -2)
	Label(f, "Original", "GameFontDisableSmall", "TOP", f.oldSwatch, "BOTTOM", 0, -2)

	-- text fields
	f.boxes = {}
	Label(f, "Hex #", "GameFontNormalSmall", "TOPLEFT", f, "TOPLEFT", col, -90)
	f.boxes.HEX = CreateBox(f, "HEX", 118)
	f.boxes.HEX:SetPoint("TOPLEFT", f, "TOPLEFT", col + 48, -84)
	local function Triple(y, keys, title)
		Label(f, title, "GameFontNormalSmall", "TOPLEFT", f, "TOPLEFT", col, y - 6)
		for i, key in ipairs(keys) do
			local e = CreateBox(f, key, 34)
			e:SetPoint("TOPLEFT", f, "TOPLEFT", col + 48 + (i - 1) * 42, y)
			Label(f, key, "GameFontDisableSmall", "BOTTOM", e, "TOP", -3, -1)
			f.boxes[key] = e
		end
	end
	Triple(-122, { "R", "G", "B" }, "RGB")
	Triple(-158, { "H", "S", "L" }, "HSL")
	f.alphaBoxLabel = Label(f, "Opacity %", "GameFontNormalSmall", "TOPLEFT", f, "TOPLEFT", col, -190)
	f.boxes.A = CreateBox(f, "A", 34)
	f.boxes.A:SetPoint("TOPLEFT", f, "TOPLEFT", col + 48, -184)

	-- copy / paste
	local copy = Button("OwOColorsCopyButton", f, "Copy", 64, 20, function() CPP:Copy() end)
	copy:SetPoint("TOPLEFT", f, "TOPLEFT", col, -212)
	f.pasteButton = Button("OwOColorsPasteButton", f, "Paste", 64, 20, function() CPP:Paste() end)
	f.pasteButton:SetPoint("LEFT", copy, "RIGHT", 4, 0)
	f.clipSwatch = Swatch(f, 20, function() CPP:Paste() end)
	f.clipSwatch:SetPoint("LEFT", f.pasteButton, "RIGHT", 4, 0)
	f.clipSwatch:SetScript("OnEnter", function()
		local c = CPP.db.clipboard
		if c then ShowColorTooltip(f.clipSwatch, "Copied color", c[1], c[2], c[3], c[4], "Click to paste") end
	end)

	-- history
	Label(f, "Recent", "GameFontNormalSmall", "TOPLEFT", f, "TOPLEFT", 18, -244)
	f.history = {}
	for i = 1, MAX_HISTORY do
		local sw = Swatch(f, 16, OnSwatch)
		sw:SetPoint("TOPLEFT", f, "TOPLEFT", 64 + (i - 1) * 18, -241)
		f.history[i] = sw
	end

	-- okay / cancel
	local cancel = Button("OwOColorsCancelButton", f, CANCEL or "Cancel", 110, 22, function() CPP:Cancel() end)
	cancel:SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -16, 16)
	local okay = Button("OwOColorsOkayButton", f, OKAY or "Okay", 110, 22, function() CPP:Okay() end)
	okay:SetPoint("RIGHT", cancel, "LEFT", -6, 0)
	Label(f, "Hold Shift: the game's own", "GameFontDisableSmall", "BOTTOMLEFT", f, "BOTTOMLEFT", 20, 22)

	f:SetScript("OnHide", function()
		if not CPP.closing then CPP:Cancel() end
	end)
	f:SetScript("OnUpdate", function() CPP:OnUpdate() end)

	f:SetScale(self.db.scale or 1)
	self:SelectTab(self.db.tab or 1)
	self:RefreshLists()
end

function CPP:OnWheelSelect()
	if self.updatingWheel or not self.frame then return end
	local h, s, v = OwOColorsWheel:GetColorHSV()
	local r, g, b = Color.HSVtoRGB(h, s, v)
	-- ignore echoes of our own SetColorHSV
	if math.abs(r - self.r) < 0.002 and math.abs(g - self.g) < 0.002 and math.abs(b - self.b) < 0.002 then return end
	if s <= 0 then h = self.h end
	self:SetHSV(h, s, v, "wheel")
end

function CPP:Revert()
	local o = self.old
	if not o then return end
	self:SetRGB(o[1], o[2], o[3], "revert")
	if self.hasOpacity then self:SetAlpha(o[4], "revert") end
end

function CPP:UpdateOldSwatch()
	local o = self.old
	local sw = self.frame.oldSwatch
	sw:SetColor(o[1], o[2], o[3], o[4], "Original color", "Click to revert")
end

function CPP:LayoutOpacity()
	local f = self.frame
	if self.hasOpacity then
		f.alphaBar.holder:Show()
		f.alphaLabel:Show()
		f.boxes.A:Show()
		f.alphaBoxLabel:Show()
	else
		f.alphaBar.holder:Hide()
		f.alphaLabel:Hide()
		f.boxes.A:Hide()
		f.alphaBoxLabel:Hide()
	end
end

---------------------------------------------------------------------------------------------------------------
-- Stock picker proxy
---------------------------------------------------------------------------------------------------------------

local function ReadBlizz()
	local r, g, b = ColorPickerFrame:GetColorRGB()
	local a = 1
	if ColorPickerFrame.hasOpacity and OpacitySliderFrame then
		a = 1 - (OpacitySliderFrame:GetValue() or 0)
	end
	return r, g, b, a
end

function CPP:Conceal()
	local cp = ColorPickerFrame
	if not self.concealed then
		self.savedPoints = {}
		for i = 1, 5 do
			local ok, p, rel, rp, x, y = pcall(cp.GetPoint, cp, i)
			if not ok or not p then break end
			self.savedPoints[i] = { p, rel, rp, x, y }
		end
		self.savedKeyboard = cp.IsKeyboardEnabled and cp:IsKeyboardEnabled()
		self.concealed = true
	end
	cp:SetAlpha(0)
	cp:EnableMouse(false)
	cp:EnableKeyboard(false) -- the stock frame would otherwise eat movement keys
	cp:ClearAllPoints()
	cp:SetPoint("TOPRIGHT", UIParent, "BOTTOMLEFT", -2000, -2000)
end

function CPP:Restore()
	if not self.concealed then return end
	local cp = ColorPickerFrame
	cp:SetAlpha(1)
	cp:EnableMouse(true)
	if self.savedKeyboard ~= false then cp:EnableKeyboard(true) end
	cp:ClearAllPoints()
	local any
	for _, p in ipairs(self.savedPoints or {}) do
		cp:SetPoint(p[1], p[2] or UIParent, p[3], p[4], p[5])
		any = true
	end
	if not any then cp:SetPoint("CENTER", UIParent, "CENTER", 0, 0) end
	self.concealed = nil
end

function CPP:BeginProxy()
	if not self.frame then self:CreateWindow() end
	self.proxying = true
	self.userTouched = nil
	self:Conceal()
	self:SyncFromBlizz(true)
	self.resync = 2 -- callers that set the color or opacity right after Show() get picked up
	self.closing = nil
	self.frame:Show()
	self.frame:Raise()
end

-- reads color/opacity from the stock frame; `full` also resets the original swatch
function CPP:SyncFromBlizz(full)
	self.hasOpacity = ColorPickerFrame.hasOpacity and true or nil
	local r, g, b, a = ReadBlizz()
	if not self.hasOpacity then a = 1 end
	self:SetRGB(r, g, b, "blizz", true)
	self:SetAlpha(a, "blizz", true)
	if full or not self.userTouched then
		self.old = { r, g, b, a }
		self:UpdateOldSwatch()
	end
	self:LayoutOpacity()
end

function CPP:OnUpdate()
	if not self.proxying then return end
	if self.resync then
		if not self.userTouched then self:SyncFromBlizz() end
		self.resync = self.resync - 1
		if self.resync <= 0 then self.resync = nil end
	end
	-- something (the UI panel manager, a skin) moved or showed the stock frame again
	if ColorPickerFrame:GetAlpha() > 0 then self:Conceal() end
end

-- the stock frame was hidden (by Okay/Cancel or by its caller): close ours without further callbacks
function CPP:OnBlizzHide()
	if self.standalone then
		self.standalone = nil
		ColorPickerFrame.func, ColorPickerFrame.opacityFunc, ColorPickerFrame.cancelFunc = nil, nil, nil
	end
	if not self.proxying then return end
	self.proxying = nil
	self:Restore()
	if self.frame and self.frame:IsShown() then
		self.closing = true
		self.frame:Hide()
		self.closing = nil
	end
end

function CPP:Okay()
	if self.closing then return end
	self:Push()
	self:AddHistory()
	if self.standalone then
		local a = ""
		if self.hasOpacity then a = format(", alpha %d%%", Round(self.a * 100)) end
		Print(format("picked |cff%s#%s|r (RGB %d, %d, %d%s)", Color.ToHex(self.r, self.g, self.b), Color.ToHex(self.r, self.g, self.b),
			Round(self.r * 255), Round(self.g * 255), Round(self.b * 255), a))
	end
	self.closing = true
	if self.proxying then
		if ColorPickerOkayButton then
			ColorPickerOkayButton:Click()
		else
			if ColorPickerFrame.func then ColorPickerFrame.func() end
			HideUIPanel(ColorPickerFrame)
		end
		if ColorPickerFrame:IsShown() then HideUIPanel(ColorPickerFrame) end
	end
	if self.frame:IsShown() then self.frame:Hide() end
	self.closing = nil
end

function CPP:Cancel()
	if self.closing then return end
	self.closing = true
	if self.proxying then
		if ColorPickerCancelButton then
			ColorPickerCancelButton:Click()
		else
			if ColorPickerFrame.cancelFunc then ColorPickerFrame.cancelFunc(ColorPickerFrame.previousValues) end
			HideUIPanel(ColorPickerFrame)
		end
		if ColorPickerFrame:IsShown() then HideUIPanel(ColorPickerFrame) end
	end
	if self.frame and self.frame:IsShown() then self.frame:Hide() end
	self.closing = nil
end

function CPP:HookBlizzard()
	local cp = ColorPickerFrame
	if not cp or self.hooked then return end
	self.hooked = true

	local origShow = cp:GetScript("OnShow")
	cp:SetScript("OnShow", function()
		if origShow then origShow() end
		if CPP.wanted and not IsShiftKeyDown() then
			CPP:BeginProxy()
		end
	end)

	local origHide = cp:GetScript("OnHide")
	cp:SetScript("OnHide", function()
		if origHide then origHide() end
		CPP:OnBlizzHide()
	end)

	-- callers often call SetColorRGB after Show(); keep our window in step
	local origSet = cp.SetColorRGB
	cp.SetColorRGB = function(frame, r, g, b)
		origSet(frame, r, g, b)
		if CPP.proxying and not CPP.pushing then
			CPP:SetRGB(r, g, b, "blizz", true)
			if not CPP.userTouched then
				CPP.old = { r, g, b, CPP.a }
				CPP:UpdateOldSwatch()
			end
		end
	end
end
