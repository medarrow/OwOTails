-- OwOTails: the "What's new" window and the notice that somebody in the guild has a newer version. Embedded in OwOTails.dll, run after sync.lua.
-- The game can't look on the internet, so the versions come from the guild: "!v" and a version number is a hidden addon message like the
-- others in sync.lua. It is sent after logging in; whoever has a newer version then answers with theirs, unless somebody was faster.
local T = OwOTails
local S = T.sync
local PAGE = "https://github.com/medarrow/OwOTails/releases"
local SITE = "https://medarrow.github.io/OwOCraft/"      -- the updater

-- newest first; the first one is this version
T.news = {
  {"0.9.0", {"The cone of shame! It's one of the collars now, and everybody on your ignore list wears one. Only you see it on them. Options, General: Cone of shame for ignored players.",
    "Claws in a colour of your own, hands and feet together: on the Skin tab, under Claws.",
    "Cleaner markings: no more hard edges at the shoulders, hips and upper back, best seen on the husky, and stripes and spots have smooth borders without little steps. And the Hellhound got a new coat: grey back, shoulders and cheeks, dark arms and legs, pale chest and feet.",
    "Edge and Reach, two sliders for every fur with a pattern: from sharp borders to one long gradient, and from a few small markings to nearly all of the body.",
    "Worgen skin size: furs of your own can be drawn at 512 x 512 or 1024 x 1024 instead of 256 x 256, for smooth stripes and spots. For now only on worgen. 1024 needs VanillaHelpers. Options, Performance.",
    "Gilnean, new patterns on the Skin tab: the markings of the worgen's usual furs, in your colours, down to the freckles. Every face brings its own, and she has three to choose from. The colours run softly into each other.",
    "Tauren can colour their own fur now, with the patches the game gives its tauren: Skin tab, no worgen needed.",
    "Randomize works on every tab now, and only changes the lines you see there. Each line it can change has a padlock: close it to keep that line as it is.",
    "Presets! Keep your whole look under a name, with a little portrait: tail, ears, collar, worgen, face and fur. All your characters can use them, you can load just parts of one, and Copy code gives a friend the whole look as one text.",
    "With pfUI, the minimap button goes into pfUI's panel for addon buttons by itself."}},
  {"0.8.0", {"Furs of your own! The new Skin tab colours the Cataclysm worgen: fur, belly, markings, paws, mane, and patterns such as fox, tiger, snow leopard, husky, Hellhound or sparkle dog. Underwear too, with stripes, hearts or paw prints. Others with this version see it too. Options, General, Show custom skins: all, only the lore-friendly ones, or none.",
    "A Face tab for the Cataclysm worgen: its face, mane, ears and beard, and eyes of your own: iris, pupil and white in any colour, round, slit or wide pupils, and a glow. And makeup: nose colour, eyeshadow, eyeliner, brows, lips, blush, freckles, hearts, whisker dots and cheetah lines, each in your own colour and opacity. The Worgen tab is called Race now.",
    "The Cataclysm worgen's own ears can be shaped with sliders: size, height, position, spread, turn and tilt. And they can have their own fur: plain, tips, edges, bars or spots, in your colours. Face tab, Ears.",
    "Sharp textures: worgen with a fur, eyes or makeup of their own can have a much sharper face. Off unless you want it: Options, Performance. You are asked once, if you have the Cataclysm worgen.",
    "A better window for picking colours, Color Picker Plus: wheel, square, sliders, colour codes, favourites, the colours you used last, and an opacity for every colour.",
    "Click the middle of a line in the tail menu for a list of everything there is. The arrows still go one by one.",
    "Running Wild can start by itself whenever you move clearly faster than a normal run (above 110%), with Sprint, a potion and so on: Race tab, Running Wild: When I'm fast. Or type /worgen runwild fast."}},
  {"0.7.1", {"Fixed: on a flight path, worgen with Running Wild sit on the gryphon or wyvern again."}},
  {"0.7.0", {"Ears, tails and collars show in other addons' windows too, such as portraits and dressing rooms. Options, General: In other addons' windows.",
    "Ears and collars on the small round portraits, or live round 3D portraits if you have ClassicAPI. Options, General: Round portraits.",
    "Running Wild! As a worgen, run on all fours instead of sitting on your mount: a tick box on the Worgen tab. Without a mount too: /worgen runwild force. For the Cataclysm worgen, install it once more with OwO Craft or OwOTails-Worgen.exe.",
    "Fixed: tail, ears and collar no longer hang on the right hand after logging out and in again (with weirdperformance.dll).",
    "Ears can have colours of their own: Ears tab, Ear colours. They start as the tail's, and Match colours on that tab does just the ears.",
    "Tails outside the guild! You see the tail, ears, collar and worgen form of everybody who has OwO Tails, whatever their guild, and they see yours.",
    "The options choose whose tails you see: everyone, friends and guild, or guild only. Another one hides the collar text of strangers.",
    "Players you ignore are silent, and their collar says IGNORED.",
    "Everybody with OwO Tails who hasn't chosen a tail gets an automatic one, not only in the OwO guild."}},
  {"0.6.3", {"Ears without a tail: the No tail button now leaves your ears and collar on, and brings the tail back when you press it again.",
    "Druids and shamans can stay a worgen when they shapeshift: a tick box on the Worgen tab, off unless you want it. You are asked once, the first time you turn into a worgen.",
    "Collars fit the Cataclysm worgen: around the throat and under the mane, not around the hair. And a Size slider on the Collar tab makes any collar tighter or wider.",
    "New Gravity slider for tails: heavy, weightless or rising. In the water every tail floats.",
    "Druids and shamans: Habits tab, Shapeshifted. Wear your own tail in cat, bear, travel form and so on, in place of the form's.",
    "/tails debug shows the messages between everybody's OwO Tails, /tails debug sound where a sound comes from. Only you see it."}},
  {"0.6.2", {"OwO Tails has its own category in Escape > Options, with the pages General, Performance and Sounds. The Options button in the tail menu takes you there.",
    "Volume sliders for your bell, other players' bells and voices, how far you hear them, and how quickly they fade with distance.",
    "No Cataclysm worgen yet? Click the grey button on the Worgen tab: it explains how to get it, with the link.",
    "You now hear the bells of other players near you, unless you turn that off."}},
  {"0.6.1", {"Fixed: the game closed with \"Invalid function pointer\" for everybody who doesn't also have a mod like SuperWoW or nampower."}},
  {"0.6.0", {"Worgen! Turn into one with /worgen or on the new Worgen tab: the Cataclysm worgen in your own gear (run OwOTails-Worgen.exe once to get it) or the ones from 2004 and Northrend, a tail in the same colour (or your own), and if you like you turn into one by yourself in combat. Guild members with this version see it too.",
    "A slider for the backdrop of the full screens: fade it to see the game world behind your character.",
    "Escape closes the menu, and asks first if there is something you haven't saved."}},
  {"0.5.1", {
    "Move the character in the preview: hold the right mouse button and drag, or Shift and the left one. It works at any zoom and in the close-ups of ears and collar.",
  }},
  {"0.5.0", {
    "Collars! Pick a style and colours, and hang a bell or a tag from it. Both swing when you move.",
    "The plate can carry your own text: a name, a title, up to 24 letters, with a choice of fonts and finishes.",
    "Round bells and cowbells that jingle: cat, sleigh or cow bell sound, or silent. The game's options can turn the sound off, for yours and for those of others.",
    "Two tails for the undead, or anybody who feels like it: Bone, all vertebrae, and Zombie, with bald patches and a hole that shows the spine. Mangy fur goes on every tail.",
    "Tails no longer hang through chairs. On every kind of chair and bench they curl right or left on the seat, or rest against the backrest, as set under Habits.",
    "A voice in /say is quieter and closer, one in /yell carries further.",
    "Voices: /purr, /meow, /bark, /pant and /howl can be heard nearby, and so can typing meow, purr, woof or awooo in say, yell or guild chat. They come from where the character stands and fade with distance, like the bells. A /pat or /pet makes cats purr and dogs pant. Habits has a Voice for your character, and the options can turn off what you hear.",
    "Real recordings of cats, dogs, wolves and bells. Under Habits, Sounds, tick as many as you like; the arrow shows the variations of a sound. One of them is picked at random each time, the same for everybody nearby. Sound credits lists who made them.",
    "A paw shows when your mouse is over somebody in the guild who has OwO Tails too. As the cursor or on the tooltip, with three paws to choose from in the options.",
    "The preview zooms in on the head for Ears and on the neck for Collar. The wheel still zooms.",
    "Match colours and Match shape are two buttons now: take over your hair colour, or a tail that suits your race and class.",
    "Padlocks: Randomize and the match buttons leave a locked line as it is.",
    "The Husky's curl no longer presses against your back: Angle +0 is now what -45 used to be, and it goes both ways from there.",
    "The Defaults button of the options no longer opens the customization screen and What's new.",
    "A new ear marking, Fur inside: the inside of the ears is exactly the second colour, without skin showing through.",
    "Tails stay on your back while you ride, instead of hanging inside the mount.",
    "The character stands on the ground in the Classic and Barbershop screens.",
    "This window, and a notice when somebody in the guild has a newer version. From the next update on, the notice shows what's new in it before you download.",
  }},
  {"0.4.0", {
    "Worgen tail, in the normal and the HD style, for every race.",
    "Snow leopard ears, and a spotted marking for all ears.",
    "Ears can be moved, turned and tilted.",
    "Tauren: the hole around thin tails is filled in.",
  }},
}
T.version = OwOTailVersion and OwOTailVersion() or T.news[1][1]
-- "" or " beta 1". A beta never tells the guild its version or what's new in it. It does hear of releases, and the one with its own number counts as newer.
T.beta = OwOTailVersion and (function(_, b) return b end)(OwOTailVersion()) or ""

function T.VersionNumber(s)
  local _, _, a, b, c = string.find(s or "", "^(%d%d?)%.(%d%d?)%.(%d%d?)$")
  return a and a * 10000 + b * 100 + c
end

function T.News(newer)   -- newer: a version somebody else has
  local w = T.newsframe
  if not w then
    w = CreateFrame("Frame", "OwOTailsNews", UIParent)
    T.newsframe = w
    w:SetWidth(460) w:SetHeight(476) w:SetPoint("CENTER", UIParent, "CENTER", 0, 40) w:SetFrameStrata("DIALOG") w:EnableMouse(true)
    w:SetBackdrop({bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background", edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border", tile = true, tileSize = 32, edgeSize = 32, insets = {left = 11, right = 12, top = 12, bottom = 11}})
    local bg = T.Tex(w, "BORDER", {.04, .04, .05, .85}) bg:SetPoint("TOPLEFT", w, "TOPLEFT", 11, -11) bg:SetPoint("BOTTOMRIGHT", w, "BOTTOMRIGHT", -11, 11)
    local head = T.Tex(w, "ARTWORK", "Interface\\DialogFrame\\UI-DialogBox-Header", 280, 64) head:SetPoint("TOP", w, "TOP", 0, 12)
    T.Text(w, "GameFontNormal", "OwO Tails"):SetPoint("TOP", head, "TOP", 0, -14)
    w.title = T.Text(w, "GameFontNormalLarge") w.title:SetPoint("TOP", w, "TOP", 0, -36)
    local s = CreateFrame("ScrollFrame", "OwOTailsNewsScroll", w, "UIPanelScrollFrameTemplate")
    s:SetPoint("TOPLEFT", w, "TOPLEFT", 26, -64) s:SetPoint("BOTTOMRIGHT", w, "BOTTOMRIGHT", -46, 168)
    local c = CreateFrame("Frame", nil, s) c:SetWidth(386) c:SetHeight(10) s:SetScrollChild(c)
    w.scroll = s
    w.lines = {}
    function w.Fill(lists)      -- what's new in each version, one list after the other
      local y, n = 0, 0
      local function line(font, text, x, gap)
        n = n + 1
        local t = w.lines[n] or T.Text(c, font)
        w.lines[n] = t
        t:SetFontObject(getglobal(font)) t:SetWidth(382 - x) t:SetJustifyH("LEFT") t:ClearAllPoints() t:SetPoint("TOPLEFT", c, "TOPLEFT", x, -y) t:SetText(text) t:Show()
        if gap then y = y + t:GetHeight() + gap end
      end
      for _, list in ipairs(lists) do for _, v in ipairs(list) do
        if y > 0 then y = y + 8 end
        line("GameFontNormal", "Version " .. v[1], 0, 6)
        for _, what in ipairs(v[2]) do line("GameFontHighlight", "-", 4) line("GameFontHighlight", what, 16, 5) end
      end end
      for i = n + 1, table.getn(w.lines) do w.lines[i]:Hide() end
      c:SetHeight(y) s:UpdateScrollChildRect()
    end
    local function link(url, y)      -- a line above a box to copy the address from
      local say = T.Text(w, "GameFontNormalSmall") say:SetPoint("BOTTOM", w, "BOTTOM", 0, y + 26) say:SetWidth(400)
      local e = CreateFrame("EditBox", nil, w)
      e:SetWidth(390) e:SetHeight(22) e:SetPoint("BOTTOM", w, "BOTTOM", 0, y) e:SetFontObject(ChatFontNormal) e:SetAutoFocus(false)
      local back = T.Tex(w, "ARTWORK", {.25, .22, .16, .9}) back:SetPoint("TOPLEFT", e, "TOPLEFT", -6, 0) back:SetPoint("BOTTOMRIGHT", e, "BOTTOMRIGHT", 6, 0)
      e:SetScript("OnTextChanged", function() if this:GetText() ~= url then this:SetText(url) if this.on then this:HighlightText() end end end)
      e:SetScript("OnEditFocusGained", function() this.on = 1 this:HighlightText() end)
      e:SetScript("OnEditFocusLost", function() this.on = nil this:HighlightText(0, 0) end)
      e:SetScript("OnEscapePressed", function() this:ClearFocus() end)
      function e.Fill() e:SetText(url) e:SetText("") end      -- changing the text fills in the link; set directly, it isn't drawn
      return e, say
    end
    w.site, w.hint = link(SITE, 116)
    w.edit, w.hint2 = link(PAGE, 70) w.hint2:SetText("Or download it yourself from GitHub:")
    T.Text(w, "GameFontDisableSmall", "Click a link and press Ctrl+C to copy it."):SetPoint("BOTTOM", w, "BOTTOM", 0, 52)
    T.Button(w, "Close", 100, 24, "panel", function() T.newsframe:Hide() end):SetPoint("BOTTOM", w, "BOTTOM", 0, 22)
    table.insert(UISpecialFrames, "OwOTailsNews")      -- Escape closes it
  end
  newer = newer or T.newer
  local known = newer == T.version      -- the release of this beta: the list below is about it
  if newer and not known and not T.notes and S.AskNotes then S.AskNotes(0) end
  w.Fill({newer and not known and (T.notes or {{newer, {"Asking the guild what's new in it..."}}}) or {}, T.news})
  w.title:SetText(newer and "Version " .. newer .. " is out" or "What's new")
  w.hint:SetText(newer and "You have " .. T.version .. T.beta .. ". OwO Craft can update it for you:" or "OwO Craft installs it and keeps it up to date for you:")
  w.scroll:SetVerticalScroll(0)
  w:Show()
  w.site.Fill() w.edit.Fill()
end

-- ------------------------------------------------------------------------------------------------ who made the sounds and the skins
-- The same list as in CREDITS.md (dev/tests/credits.py compares them): kind, sound, title of the recording, author, number on freesound.org, licence.
T.credits = {
  {"Purr", "Buddha purr", "Buddha Purr.WAV", "Department64", 64004, "CC0"},
  {"Purr", "Cat purr", "Cat purr", "Richard1052", 585775, "CC0"},
  {"Meow", "Begging meow", "Begging Meow", "Lukey1028", 732521, "CC0"},
  {"Meow", "Cat meow", "Cat_Meow", "Countrygirls13", 763906, "CC0"},
  {"Meow", "Short meow", "cat meow short", "skymary", 412017, "CC0"},
  {"Bark", "Single bark", "Single Dog Bark", "kwahmah_02", 277058, "CC0"},
  {"Bark", "Short bark", "Short Dog Bark", "qubodup", 827323, "CC0"},
  {"Bark", "Bark and growl", "Animal Dog Bark And Growl 01.wav", "abhisheky948", 625501, "CC0"},
  {"Pant", "Rapid panting", "rapid dog breathing / heavy panting", "aisselles", 866316, "CC BY-NC 4.0"},
  {"Howl", "Lobo aullando", "22_Lobo_aullando.wav", "JoseAgudelo", 472402, "CC0"},
  {"Howl", "Wolf", "wolf 2.wav", "genel", 399186, "CC0"},
  {"Howl", "Howling wolves", "Howling wolves", "Kingcornz", 378334, "CC0"},
  {"Howl", "Dog howl", "Dog howl", "schots", 382736, "CC0"},
  {"Howl", "Dog howl, long", "dog howl", "CT.QM_5", 837622, "CC0"},
  {"Howl", "Single howl", "Dog single howl", "Jace", 155322, "CC0"},
  {"Cat bell", "Collar bell shakes", "Cat Collar Bell Shakes Short", "loganzsound", 874633, "CC0"},
  {"Cat bell", "Collar with bell", "collar w/ bell", "EerieLime", 886010, "CC0"},
  {"Cat bell", "Tiny bell", "tiny bell3.wav", "Reitanna", 323731, "CC0"},
  {"Cat bell", "Pet toy", "pettoy;jingle.wav", "Abir19", 629517, "CC0"},
  {"Sleigh bell", "Sleigh bells hit", "Sleigh bells hit", "Selector", 369506, "CC0"},
  {"Cowbell", "Cow and goat bell", "Bell0005.WAV", "fmiramar_", 397349, "CC0"},
  {"Cowbell", "Sheep bells", "sheepsnbells.wav", "aerror", 350743, "CC0"},
  {"Cowbell", "Mountain pasture", "cowbell mountain pastures", "nawerwohl02", 184477, "CC0"},
}
-- Patterns somebody painted in the OwOTails Painter: name, for whom, artist as they want to be named. The same as under Skins in CREDITS.md.
T.artists = {
  {"Luny's Loona", "Worgen, female", "Luny (Lunyssa, OwO's Guild Mommy \226\153\165)"},
}
function T.Credits()
  local w = T.creditsframe
  if w and w:IsVisible() then return w:Hide() end
  if not w then
    w = CreateFrame("Frame", "OwOTailsCredits", UIParent)
    T.creditsframe, w.rows = w, {}
    w:SetWidth(500) w:SetHeight(498) w:EnableMouse(true)
    w:SetBackdrop({bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background", edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border", tile = true, tileSize = 32, edgeSize = 32, insets = {left = 11, right = 12, top = 12, bottom = 11}})
    local bg = T.Tex(w, "BORDER", {.04, .04, .05, .94}) bg:SetPoint("TOPLEFT", w, "TOPLEFT", 11, -11) bg:SetPoint("BOTTOMRIGHT", w, "BOTTOMRIGHT", -11, 11)
    T.Text(w, "GameFontNormalLarge", "Credits"):SetPoint("TOP", w, "TOP", 0, -22)
    w.tabs = {} for i, name in ipairs({"Sounds", "Skins"}) do local i = i w.tabs[i] = T.Button(w, name, 100, 22, "panel", function() w.Page(i) end) w.tabs[i]:SetPoint("TOP", w, "TOP", i * 104 - 156, -42) end
    local thanks = T.Text(w, "GameFontHighlightSmall", "Recordings from freesound.org. Thank you to everybody who made them! They were cut, cleaned and brought to the same loudness; some were looped or changed in pitch.")
    thanks:SetWidth(430) thanks:SetPoint("TOP", w, "TOP", 0, -74)
    local s = CreateFrame("ScrollFrame", "OwOTailsCreditsScroll", w, "UIPanelScrollFrameTemplate")
    s:SetPoint("TOPLEFT", w, "TOPLEFT", 24, -112) s:SetPoint("BOTTOMRIGHT", w, "BOTTOMRIGHT", -46, 118)
    local c = CreateFrame("Frame", nil, s) c:SetWidth(428) c:SetHeight(10) s:SetScrollChild(c)
    w.scroll = s
    local y, kind = 0, nil
    for i, v in ipairs(T.credits) do
      if v[1] ~= kind then
        kind = v[1] y = y + (i > 1 and 6 or 0)
        T.Text(c, "GameFontNormalSmall", kind):SetPoint("TOPLEFT", c, "TOPLEFT", 4, -y - 3) y = y + 18
      end
      local r, k, i, v = CreateFrame("Button", nil, c), 1, i, v      -- own copies for the clicks below: in Lua 5.0 the loop shares one
      while T.kindnames[k] ~= kind do k = k + 1 end
      w.rows[i] = r
      r:SetWidth(424) r:SetHeight(20) r:SetPoint("TOPLEFT", c, "TOPLEFT", 0, -y) y = y + 20
      r:SetHighlightTexture("Interface\\QuestFrame\\UI-QuestTitleHighlight")
      local function cell(font, text, x, wide) local t = T.Text(r, font, text) t:SetWidth(wide) t:SetHeight(12) t:SetJustifyH("LEFT") t:SetPoint("LEFT", r, "LEFT", x, 0) end
      cell("GameFontHighlightSmall", v[2], 12, 134) cell("GameFontHighlightSmall", "by " .. v[4], 150, 134) cell("GameFontDisableSmall", v[6], 288, 100)
      r.ear = T.Speaker(r, function()      -- its variations in turn
        for _, q in ipairs(T.voicesof[k]) do if q.name == v[2] and q.by == v[4] then r.turn = math.mod(r.turn or 0, table.getn(q)) + 1 OwOTailSound(T.voicekinds[k], q[r.turn]) end end
      end)
      r.ear:SetPoint("RIGHT", r, "RIGHT", -8, 0)
      r:SetScript("OnClick", function() PlaySound("igMainMenuOptionCheckBoxOn") w.Pick(i) end)
    end
    local t = T.Text(c, "GameFontDisableSmall", "CC0: free for any use.  creativecommons.org/publicdomain/zero/1.0\nCC BY-NC 4.0: with credit, not commercially.  creativecommons.org/licenses/by-nc/4.0\n\nThe sounds under Generated were made for this mod. Those under From the game belong to Blizzard Entertainment and are played from your own game files.")
    t:SetWidth(416) t:SetJustifyH("LEFT") t:SetPoint("TOPLEFT", c, "TOPLEFT", 4, -y - 10)
    c:SetHeight(y + 24 + t:GetHeight())
    local k = CreateFrame("Frame", nil, w) k:SetPoint("TOPLEFT", w, "TOPLEFT", 24, -74) k:SetPoint("BOTTOMRIGHT", w, "BOTTOMRIGHT", -24, 118) w.skins = k
    local told = T.Text(k, "GameFontHighlightSmall", "Furs painted by players in the OwOTails Painter, and here with their OK. Thank you for your art! They are on the Skin tab, under By artists.")
    told:SetWidth(430) told:SetPoint("TOP", k, "TOP", 0, 0)
    for i, v in ipairs(T.artists) do
      T.Text(k, "GameFontNormal", v[1]):SetPoint("TOPLEFT", k, "TOPLEFT", 8, -i * 42 - 4) T.Text(k, "GameFontDisableSmall", v[2]):SetPoint("TOPRIGHT", k, "TOPRIGHT", -8, -i * 42 - 6)
      local by = T.Text(k, "GameFontHighlight") by:SetFont("Fonts\\ARIALN.TTF", 14) by:SetText("by " .. v[3]) by:SetPoint("TOPLEFT", k, "TOPLEFT", 8, -i * 42 - 20)      -- this font has the heart
    end
    function w.Page(n)
      for i, b in ipairs(w.tabs) do if i == n then b:LockHighlight() else b:UnlockHighlight() end end
      if n == 1 then thanks:Show() s:Show() k:Hide() return w.Pick(1) end
      thanks:Hide() s:Hide() k:Show()
      w.url = "https://medarrow.github.io/OwOTails-Painter/" w.hint:SetText("Paint one yourself, in your browser. Ctrl+C copies the link:") w.edit:SetText(w.url) w.edit:SetText("") w.edit:SetFocus()
    end
    w.hint = T.Text(w, "GameFontNormalSmall") w.hint:SetPoint("BOTTOM", w, "BOTTOM", 0, 88) w.hint:SetWidth(440)
    local e = CreateFrame("EditBox", nil, w)
    w.edit = e
    e:SetWidth(420) e:SetHeight(22) e:SetPoint("BOTTOM", w, "BOTTOM", 0, 58) e:SetFontObject(ChatFontNormal) e:SetAutoFocus(false)
    local back = T.Tex(w, "ARTWORK", {.25, .22, .16, .9}) back:SetPoint("TOPLEFT", e, "TOPLEFT", -6, 0) back:SetPoint("BOTTOMRIGHT", e, "BOTTOMRIGHT", 6, 0)
    e:SetScript("OnTextChanged", function() if this:GetText() ~= w.url then this:SetText(w.url) this:HighlightText() end end)
    e:SetScript("OnEditFocusGained", function() this:HighlightText() end)
    e:SetScript("OnEditFocusLost", function() this:HighlightText(0, 0) end)
    e:SetScript("OnEscapePressed", function() this:ClearFocus() end)
    T.Button(w, "Close", 100, 24, "panel", function() w:Hide() end):SetPoint("BOTTOM", w, "BOTTOM", 0, 22)
    function w.Pick(i)
      local v = T.credits[i]
      w.url = "https://freesound.org/people/" .. v[4] .. "/sounds/" .. v[5] .. "/"
      w.hint:SetText("\"" .. v[3] .. "\" by " .. v[4] .. ", " .. v[6] .. ". Ctrl+C copies the link:")
      for j, r in ipairs(w.rows) do if j == i then r:LockHighlight() else r:UnlockHighlight() end end
      w.edit:SetText(w.url) w.edit:SetText("") w.edit:SetFocus()      -- changing the text fills in the link; set directly, it isn't drawn
    end
    table.insert(UISpecialFrames, "OwOTailsCredits")      -- Escape closes it
  end
  local function lift(f, n) f:SetFrameStrata("FULLSCREEN_DIALOG") f:SetFrameLevel(n) for _, q in ipairs({f:GetChildren()}) do lift(q, n + 2) end end
  w:SetParent(T.shown or UIParent) w:ClearAllPoints() w:SetPoint("CENTER", T.shown or UIParent, "CENTER", 0, 0)
  lift(w, 50) w.scroll:SetVerticalScroll(0) w:Show() w.Page(1) w.edit:ClearFocus()
end

-- The Cataclysm worgen isn't installed: how to get it, with the link to copy.
local FILES = "https://github.com/medarrow/OwOTails/releases/download/v0.6.0/OwOTails.zip"
function T.GetCata()
  local w = T.catabox
  if w and w:IsVisible() then return w:Hide() end
  if not w then
    w = CreateFrame("Frame", "OwOTailsGetCata", UIParent)
    T.catabox = w
    w:SetWidth(530) w:SetHeight(346) w:EnableMouse(true)
    w:SetBackdrop({bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background", edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border", tile = true, tileSize = 32, edgeSize = 32, insets = {left = 11, right = 12, top = 12, bottom = 11}})
    local bg = T.Tex(w, "BORDER", {.04, .04, .05, .94}) bg:SetPoint("TOPLEFT", w, "TOPLEFT", 11, -11) bg:SetPoint("BOTTOMRIGHT", w, "BOTTOMRIGHT", -11, 11)
    T.Text(w, "GameFontNormalLarge", "Get the Cataclysm worgen"):SetPoint("TOP", w, "TOP", 0, -24)
    local above
    local function say(font, text, x, gap)
      local t = T.Text(w, font, text)
      t:SetWidth(470 - x) t:SetJustifyH("LEFT")
      if above then t:SetPoint("TOPLEFT", above, "BOTTOMLEFT", x - above.x, -gap) else t:SetPoint("TOPLEFT", w, "TOPLEFT", 30 + x, -gap) end
      t.x, above = x, t
      return t
    end
    say("GameFontHighlight", "It needs extra files that aren't on your computer yet. You only have to do this once.", 0, 54)
    say("GameFontNormal", "1.  Copy this link with Ctrl+C and paste it into your web browser:", 0, 14)
    local e = CreateFrame("EditBox", nil, w)
    w.edit = e
    e:SetWidth(456) e:SetHeight(22) e:SetPoint("TOPLEFT", above, "BOTTOMLEFT", 6, -8) e:SetFontObject(GameFontHighlightSmall) e:SetAutoFocus(false)
    local back = T.Tex(w, "ARTWORK", {.25, .22, .16, .9}) back:SetPoint("TOPLEFT", e, "TOPLEFT", -6, 0) back:SetPoint("BOTTOMRIGHT", e, "BOTTOMRIGHT", 6, 0)
    e:SetScript("OnTextChanged", function() if this:GetText() ~= FILES then this:SetText(FILES) this:HighlightText() end end)
    e:SetScript("OnEditFocusGained", function() this:HighlightText() end)
    e:SetScript("OnEditFocusLost", function() this:HighlightText(0, 0) end)
    e:SetScript("OnEscapePressed", function() this:ClearFocus() w:Hide() end)
    say("GameFontNormal", "2.  Close the game.", 0, 42)
    say("GameFontNormal", "3.  Extract the zip into your Interface\\AddOns folder.", 0, 12)
    say("GameFontHighlight", "Interface is in your game folder, next to WoW.exe. Right-click the zip, choose Extract All and pick the AddOns folder. If Windows asks, replace the files.", 22, 4)
    say("GameFontHighlight", "It is right when you have Interface\\AddOns\\OwOTails\\worgen.", 22, 6)
    say("GameFontNormal", "4.  Start the game and come back to the Race tab.", 0, 12)
    T.Button(w, "Close", 100, 24, "panel", function() w:Hide() end):SetPoint("BOTTOM", w, "BOTTOM", 0, 22)
    table.insert(UISpecialFrames, "OwOTailsGetCata")      -- Escape closes it
  end
  local function lift(f, n) f:SetFrameStrata("FULLSCREEN_DIALOG") f:SetFrameLevel(n) for _, q in ipairs({f:GetChildren()}) do lift(q, n + 2) end end
  w:SetParent(T.shown or UIParent) w:ClearAllPoints() w:SetPoint("CENTER", T.shown or UIParent, "CENTER", 0, 0)
  lift(w, 50) w:Show() w.edit:SetText(FILES) w.edit:SetText("") w.edit:SetFocus()      -- changing the text fills in the link; set directly, it isn't drawn
end

-- Said once per version and session, and only in your own chat window.
function T.Newer(version, who)
  if T.newer and T.VersionNumber(version) <= T.VersionNumber(T.newer) then return end
  T.newer = version
  T.notes, S.part = nil, {}
  if T.Get("news") == 0 then return end
  if OwOTailLoad("told") ~= version and version ~= T.version then S.asked = 0 S.AskNotes(2 + math.random() * 10) end
  DEFAULT_CHAT_FRAME:AddMessage("OwO Tails: " .. who .. " has a newer version, " .. version .. ". You have " .. T.version .. T.beta .. ". Type /tails news to get it.", .82, .55, .9)
end
function S.HearVersion(text, sender)
  local theirs, mine = T.VersionNumber(text), T.VersionNumber(T.version)
  if not theirs then return end
  if theirs < mine then
    if not S.tell and T.beta == "" then S.tell = math.max(GetTime() + 1 + math.random() * 9, (S.told or -100) + S.gap) end
  else
    S.tell = nil      -- they told everybody already
    if theirs > mine or theirs == mine and T.beta ~= "" then T.Newer(text, sender) end
  end
end
-- What's new in a version, for those who don't have it yet: "?n" and their version asks the guild, and one of those with a newer version answers
-- with "!n", the version that asked, its own version, which part of how many, and the text: "^#" starts a version and "^" a line.
S.part, S.asked, S.size, S.most = S.part or {}, 0, 215, 25
function S.AskNotes(wait)
  if (S.asked or 0) < 3 and not (S.wantnotes and S.wantnotes <= GetTime() + wait) then S.wantnotes = GetTime() + wait end
end
function S.PackNotes(from)      -- in parts that fit a message
  local s, parts = "", {}
  for _, v in ipairs(T.news) do
    if T.VersionNumber(v[1]) > T.VersionNumber(from) then s = s .. "^#" .. v[1] for _, what in ipairs(v[2]) do s = s .. "^" .. what end end
  end
  for i = 1, math.min(S.most, math.ceil(string.len(s) / S.size)) do parts[i] = string.sub(s, (i - 1) * S.size + 1, i * S.size) end
  for i, p in ipairs(parts) do parts[i] = "!n" .. from .. ":" .. T.version .. ":" .. i .. "/" .. table.getn(parts) .. ":" .. p end
  return parts
end
function S.ReadNotes(s)      -- written by somebody else: only plain text, and not too much of it
  local list, n = {}, 0
  for what in string.gfind(string.gsub(s, "[|%c]", ""), "%^([^%^]+)") do
    n = n + 1
    if n > 60 then break end
    if string.sub(what, 1, 1) == "#" then
      local v = T.VersionNumber(string.sub(what, 2))
      table.insert(list, {string.sub(what, 2), {}, skip = not v or v <= T.VersionNumber(T.version)})
    elseif list[1] then table.insert(list[table.getn(list)][2], string.sub(what, 1, 400)) end
  end
  for i = table.getn(list), 1, -1 do if list[i].skip or not list[i][2][1] then table.remove(list, i) end end
  return list[1] and list
end
function S.HearNotes(text, sender)
  local mine = T.VersionNumber(T.version)
  if string.sub(text, 1, 2) == "?n" then
    local from = string.sub(text, 3) local v = T.VersionNumber(from)
    if not v then return end
    if v < mine then
      if T.beta == "" and not S.tellnotes and not S.sending and GetTime() - (S.toldnotes or -100) > 60 then S.tellnotes, S.notesfor = GetTime() + 1 + math.random() * 7, from end
    elseif v == mine and S.wantnotes then S.wantnotes = GetTime() + 45 end      -- somebody else asked: the answer reaches everybody
    return
  end
  local _, _, from, theirs, i, n, s = string.find(text, "^!n([%d%.]+):([%d%.]+):(%d+)/(%d+):(.*)$")
  local a, b = T.VersionNumber(from), T.VersionNumber(theirs) i, n = tonumber(i), tonumber(n)
  if not a or not b or i < 1 or i > n or n > S.most then return end
  if b >= mine and S.notesfor and a <= T.VersionNumber(S.notesfor) then S.tellnotes = nil end      -- somebody was faster
  if b <= mine or a > mine or T.notes and T.notesof >= b then return end
  local p = S.part[sender]
  if not p or p.key ~= from .. theirs .. n then p = {key = from .. theirs .. n, got = 0} S.part[sender] = p end
  if not p[i] then p[i] = s p.got = p.got + 1 end
  if S.wantnotes then S.wantnotes = GetTime() + 45 end
  if p.got < n then return end
  S.part[sender] = nil
  local list = S.ReadNotes(table.concat(p, "", 1, n))
  if not list then return end
  T.notes, T.notesof, S.wantnotes = list, b, nil
  if T.newer and b > T.VersionNumber(T.newer) or not T.newer then T.newer = theirs end
  if T.newsframe and T.newsframe:IsVisible() then T.News() elseif T.Get("news") == 1 and OwOTailLoad("told") ~= T.newer then S.popup = GetTime() + 1 end
  if T.Get("news") == 1 or T.newsframe and T.newsframe:IsVisible() then OwOTailSave("told", T.newer) end
end
function S.TickNotes(now)
  if S.wantnotes and now >= S.wantnotes then
    S.wantnotes, S.asked = nil, (S.asked or 0) + 1
    if IsInGuild() then T.Send("?n" .. T.version) S.AskNotes(45) end      -- once more if nobody answers
  end
  if S.tellnotes and now >= S.tellnotes then S.tellnotes, S.toldnotes, S.sending, S.sent = nil, now, S.PackNotes(S.notesfor), now end
  if S.sending and now >= S.sent then      -- a few each second, so the server doesn't mind
    local p = table.remove(S.sending, 1)
    if p and IsInGuild() then T.Send(p) S.sent = now + .3 else S.sending = nil end
  end
end
function S.TickVersion(now)
  S.TickNotes(now)
  if S.tell and now >= S.tell then S.tell, S.told = nil, now if IsInGuild() then T.Send("!v" .. T.version) end end
  if S.asksharp and now >= S.asksharp and not S.popup then S.asksharp = T.AskSharp() and now + 3 or nil end
  if S.popup and now >= S.popup and not UnitAffectingCombat("player") and not T.shown then
    S.popup = nil
    OwOTailSave("seen", T.version .. T.beta)
    if T.Get("news") == 1 then T.News() end
  end
end
S.tell = T.beta == "" and GetTime() + 12 + math.random() * 6 or nil
-- Sharp textures are off at first. Asked once on this computer, some time after logging in, of those who have the newer worgen and haven't seen to it in the options.
StaticPopupDialogs["OWOTAILS_SHARP"] = {text = "New in OwO Tails: sharp textures\n\nCataclysm worgen with a fur, eyes or makeup of their own can have a much sharper face. It uses a little more memory for each of them near you, and needs no other mod. For now it is only the face.\n\nTurn it on? You can change this any time: Options, OwO Tails, Performance.", button1 = "Turn on", button2 = "Not now", timeout = 0, whileDead = 1, hideOnEscape = 1,
  OnAccept = function() T.Set("sharp", 1) end, OnCancel = function(_, why) if why ~= "override" then T.Set("sharp", 0) end end}
function T.AskSharp()      -- true: not a good moment, try again
  if not T.cata or (OwOTailLoad("view.sharp") or "") ~= "" then return end
  if UnitAffectingCombat("player") or T.shown or T.newsframe and T.newsframe:IsVisible() or StaticPopup_Visible("OWOTAILS_OVER") then return true end
  StaticPopup_Show("OWOTAILS_SHARP")
end
S.asksharp = GetTime() + 12
S.popup = OwOTailLoad("seen") ~= T.version .. T.beta and GetTime() + 10 or nil
