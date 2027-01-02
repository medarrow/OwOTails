-- OwOTails: the tail customization screen (/tails). Embedded in OwOTails.dll, run once per Lua state after presets.lua.
-- One set of options, four layouts: "classic" (2004 character creation), "modern", "barber" (Turtle's barbershop) and
-- "window" (a small movable window).
local T = {}
OwOTails = T
T.frames, T.build = {}, {}
T.styles = {{"classic", "Classic"}, {"modern", "Modern"}, {"barber", "Barbershop"}, {"window", "Window"}}
T.shapes = {"Big cat", "Cat", "Fox", "Wolf", "Curled", "Squirrel", "Rat", "Lizard", "Bunny", "Deer", "Scorpion", "Worgen", "Bone", "Zombie"}   -- false: not for this character
T.patterns = {"Plain", "Soft belly", "Tipped", "Striped", "Rosettes", "Ringed", "Back stripe", "Patches", "Cracked bone", "Mishi", "Mangy"}
-- Fur colours as 256 * (256 * red + green) + blue: Lua 5.0 has no hex numbers.
T.palette = {16777215, 15920872, 15125936, 14263194, 13551806, 11842238, 9209984, 5591903, 3420210, 1841694, 3810328, 7029800,
  10115634, 13138483, 13131818, 14721120, 15782016, 11809322, 14708896, 9457856, 4219072, 4235456, 5151318, 10537040}
T.rests = {"Off", "Curl right", "Curl left"}   -- when sitting or lying down
T.whens = {"Always", "Only in combat", "Never (just ears)"}
T.owns = {"Automatic", "My own"}
T.wags = {"Now and then", "Often", "For emotes", "Never"}
-- name, animation, headwind, what the tail does with it. Without an animation: only the tail does something.
T.poses = {{"Stand", 0, 0}, {"Walk", 4, 2.5}, {"Run", 5, 7}, {"Sneak", 119, 1.5}, {"Swim", 42, 4.7}, {"Ride", 91, 7}, {"Sit", 97, 0}, {"Chair", 103, 0}, {"Low chair", 102, 0}, {"High chair", 104, 0}, {"Sleep", 100, 0}, {"Kneel", 115, 0},
  {"Dance", 69, 0, "wag"}, {"Wave", 67, 0, "wag"}, {"Cheer", 68, 0, "wag"}, {"Laugh", 70, 0, "wag"}, {"Applaud", 80, 0, "wag"}, {"Kiss", 76, 0, "wag"}, {"Bow", 66, 0}, {"Salute", 113, 0}, {"Talk", 60, 0},
  {"Shy", 83, 0, "droop"}, {"Cry", 77, 0, "droop"}, {"Beg", 79, 0, "droop"}, {"Roar", 74, 0, "puff"}, {"Flex", 82, 0}, {"Chicken", 78, 0}, {"Fight", 17, 0}, {"Cast", 54, 0}, {"Fish", 134, 0},
  {"Wag tail", mood = "wag"}, {"Puff up", mood = "puff"}, {"Droop", mood = "droop"}}
T.beasts = {"Its own tail", "My tail"}      -- in a druid form
T.pose, T.tab = 1, 1
T.tabs = {"Tail", "Ears", "Collar", "Habits", "Race", "Face", "Skin"}      -- Race: the bodies you can turn into; Face and Skin: of the Cataclysm worgen for now
T.wolfs = {"Yourself", "Worgen"}
-- The buttons on the Race tab, each with its furs: numbers of T.coats, from 0. A later kind of model is one more line here.
T.eras = {{"Worgen 2004", {5, 6, 7, 8, 0, 1, 2, 3, 4}, "The worgen from 2004, plain, and the ones from Northrend in armour of their own."},
  {"Worgen", {9}, "The Cataclysm worgen. Wears your own gear, with furs, faces, manes and ears to choose from. If this button is grey, click it to see how to get it."}}
T.coats = {"Black (Northrend)", "Brown (Northrend)", "Grey (Northrend)", "Red (Northrend)", "White (Northrend)", "Brown (2004)", "Black (2004)", "White (2004)", "Grey (2004)", "Cataclysm"}      -- as in worgen.h; the last one only with its files
T.furnames = {{"Grey", "Brown", "Black", "White", "Dark brown", "Ghostly grey", "Ghostly violet", "Ghostly blue"},
  {"Grey", "Light grey", "Cream", "Brown", "Dark brown", "Auburn", "Red", "Blue-black", "Black", "Ghostly white", "Ghostly moss", "Ghostly black"}}
T.picks = {"wfur", "wface", "wmane", "wear", "wbeard"}      -- of the Cataclysm worgen; 0: like the character's own
-- Furs in colours of your own (skins.h), for the Cataclysm worgen: name, category, the colours it uses (f fur, b belly, m markings, p paws, h mane, a accents), and what they
-- start with, in that order. The place in the list is the pattern's number, so new ones only go at the end.
T.skinkinds = {"Standard", "Lore-friendly", "Animal", "Fantasy"}      -- and a fifth, see T.SkinList
T.skinall = {{"One colour", 1, "fh", "6A4A32E8D8BC2C2B302A1C183A2418F4F4F2"}, {"Pale belly", 1, "fbh", "8A6A48E8D8BC2C2B302A1C184A3424F4F4F2"}, {"Dark back", 2, "fbmh", "9A948CE4E0D82C2B302A1C182C2B30F4F4F2"},
  {"War paint", 2, "fmh", "5A5048E8D8BCB02A202A1C182A221EF4F4F2"}, {"Hellhound", 2, "fmpha", "F2F3F8FFFFFF66666F24232BC6D0E22A2930"}, {"Fox", 3, "fbph", "D9662AF6EAD62C2B302A1C18B04A1EF4F4F2"},
  {"Tiger", 3, "fbmh", "E58A2CF7ECD8231A162A1C183A241AF4F4F2"}, {"Snow leopard", 3, "fbmh", "CFD2D8F7F7F534353C2A1C18E6E8ECF4F4F2"}, {"Husky", 3, "fbmh", "F1F1EEFFFFFF4A50602A1C184A5060F4F4F2"},
  {"Calico", 3, "fmph", "F3EEE6FFFFFFD57A342E2422D57A34F4F4F2"}, {"Sparkle dog", 4, "fbmpha", "2F8FFFD8F6FFFF3FAE7A35FFFF5CC0FFF06A"}, {"Gilnean", 2, "fbmh", "5C5850DCD5BC2C2B302A1C18262428F4F4F2", {152, 108}},
  {"Gilnean, dark", 2, "fbmh", "2A2724B9C6D61210142A1C181A1A1EF4F4F2", {180, 88}, 1}, {"Gilnean, stripes", 2, "fbmh", "6A6B6ED8D2C82A2A2C2A1C18262428F4F4F2", {152, 108}, 1},
  {"Luny's Loona", 5, "fmph", "E0E0E0EFE6DA5951562C272BF2FBFFB3261E", nil, 1, lock = {0, 128}}}      -- edge and reach they start with; 1: hers only; lock: painted by somebody, with the edge and reach they chose
-- The same for the game's own tauren (hides.h): their patterns are the ones the game paints into its tauren.
T.hideall = {{"One colour", 1, "fh", "8A5A34F0E8D82C2B302A1C184A2C18F4F4F2"}, {"Pale front", 1, "fbh", "8A5A34F0E8D82C2B302A1C184A2C18F4F4F2"}, {"Patches", 1, "fbh", "26242AF3F0EA2C2B302A1C181C1A20F4F4F2"}, {"Three colours", 1, "fbmh", "D57A34F6F0E63A2A262A1C185A3A2AF4F4F2"}}
T.whoses = {"Cataclysm worgen", "Tauren"}
T.bottoms = {"Leather", "Plain", "Striped", "Dotted", "Checked", "Hearts", "Paw prints", "Edged"} T.tops = T.bottoms      -- cloths of skins.h
T.pupils = {"Usual", "Round pupils", "Slit pupils", "Wide pupils", "One colour"} T.glows = {"None", "Faint", "Soft", "Bright"}      -- skins.h
T.eyehues = {15245360, 1052692, 15789284, 16720932}      -- what iris, pupil, white and glow start with
T.gifts = {[4] = {1, 2, 14688288, 1048576, 15261904, 16721944}}      -- eyes that come with a pattern: the Hellhound's are red
-- Paint on the face, in the order of makeup.h: what kinds there are, and the colour it starts with
T.paints = {"pnose", "pshadow", "pliner", "pbrow", "plip", "pcheek", "pmark"}
T.pnoses, T.pshadows, T.pliners, T.pbrows = {"Usual", "Coloured"}, {"None", "Soft", "Winged", "Smoky"}, {"None", "Lined"}, {"Usual", "Thin", "Thick", "Stern", "Spots"}
T.plips, T.pcheeks, T.pmarks = {"Usual", "Coloured"}, {"None", "Blush", "Freckles", "Hearts"}, {"None", "Whisker dots", "Cheetah lines"}
T.wearfurs, T.wearhues = {"Like the fur", "Plain", "Tips", "Edges", "Bars", "Spots"}, {14276044, 15771808, 2760740}      -- the worgen's own ears: kinds of makeup.h, and the colours of outside, inside and markings
T.clawss, T.clawhue = {"As they are", "Own colour"}, 2894370
T.painthues = {15764128, 12606120, 1315864, 2760740, 13117500, 15757456, 2760740}
T.fparts, T.fpart = {{"Face", "The face, mane, ears and beard, and the colour of the nose."}, {"Eyes", "Colours and a glow of your own for the eyes."}, {"Makeup", "Eyeshadow, eyeliner, brows, lips, cheeks and markings."}, {"Ears", "The worgen's own ears: which ones, their colours, how big, and where they sit."}}, 1
T.parts, T.part = {{"Fur", "Patterns and colours of the fur and the mane. The preview takes the armour off, so that you see them."}, {"Underwear", "Bottoms, and a top for the ladies."}}, 1
T.cheads = {"Worgen", "Cat", "Tiger", "Lion"}      -- the Chimera: heads of assets/heads.bin, hidden until unlocked
T.wilds = {"Off", "On my mount", "When I'm fast"}
T.wolftails = {"Worgen tail", "My usual tail", "None"}
T.shifts = {"No change", "Turn worgen"}
T.collars = {"None", "Plain", "Studs", "Spikes", "Cone of shame"}
T.bells = {"None", "Round bell", "Cowbell"}
T.fonts = {"Playful", "Friz (game)", "Morpheus (game)", "Skurri (game)", "Classic", "Block", "Typewriter", "Handwritten"}
T.fontfiles = {"Interface\\AddOns\\OwOTails\\fonts\\comicbd.ttf", "Fonts\\FRIZQT__.TTF", "Fonts\\MORPHEUS.TTF", "Fonts\\SKURRI.TTF", "Interface\\AddOns\\OwOTails\\fonts\\georgiab.ttf",
  "Interface\\AddOns\\OwOTails\\fonts\\impact.ttf", "Interface\\AddOns\\OwOTails\\fonts\\courbd.ttf", "Interface\\AddOns\\OwOTails\\fonts\\segoescb.ttf"}      -- the DLL finds the last kind in Windows
T.inks = {"Engraved", "Raised", "Black paint", "White paint", "Gold paint", "Collar colour", "Bell colour", "Rainbow"}
T.voices = {"Like the tail", "Cat", "Dog", "Quiet"}
T.rings = {"Off", "Cat bell", "Sleigh bells", "Cow bell"}
T.tags = {"None", "Name plate", "Round", "Heart", "Bone"}
T.ears = {"None", "Cat", "Fox", "Wolf", "Bunny", "Mouse", "Floppy", "Deer", "Snow leopard", "Mishi"}
T.marks = {"Plain", "Tipped", "Edged", "Spotted", "Fur inside"}
T.eowns = {"Like the tail", "Their own"}
T.bares = {"Keep", "Hide"}
-- Tails made for one person: nobody else sees them here, can use their code or (in the DLL) wear them.
-- And one set that is a secret: a character who knows the word (/tails <word>) can use it from then on. Everybody sees it on them.
T.me = T.me or UnitName("player")
function T.Key() return string.gsub(GetRealmName() .. "-" .. UnitName("player"), "[%c=%[%]]", "") end
T.secret = OwOTailLoad(T.Key() .. ".secret") == "1"
OwOTailsAllPresets = OwOTailsAllPresets or OwOTailsPresets
function T.Read(what) if T.source then return T.source[what] end return OwOTailLoad(T.Key() .. what) end      -- source: a preset that is being read, see looks.lua
function T.Personal()
  OwOTailsPresets = {}
  for _, p in ipairs(OwOTailsAllPresets) do if (not p.owner or p.owner == T.me) and (not p.secret or T.secret) then table.insert(OwOTailsPresets, p) end end
  local mine = T.me == "Notivy"
  T.shapes[11], T.patterns[9] = mine and "Scorpion", mine and "Cracked bone"
  T.patterns[10], T.ears[10] = T.secret and "Mishi", T.secret and "Mishi"
end
T.Personal()
-- Things that aren't finished, for those who know the passphrase: /tails unlock <passphrase>. It only opens the choice. Like the secret word it stands
-- nowhere, only what it adds up to. {0, 0}: nothing opens it.
T.passes = {chimera = {1261805496, 1334681257}}
T.opened = {} for n in string.gfind(OwOTailLoad("unlocked") or "", "%a+") do T.opened[n] = true end
-- kind, key, label, tooltip; tab: 1 unless said otherwise. Sliders are 0-255 in the code.
T.options = {
  {"choice", "shape", "Tail", "The shape of the tail."},
  {"choice", "pattern", "Fur", "The markings on the fur."},
  {"color", 1, "Main colour", "Most of the fur. Click the colour to mix your own, and to set its opacity: less lets through what lies under it."},
  {"color", 2, "Second colour", "The belly, tip or stripe, depending on the fur."},
  {"color", 3, "Markings", "Spots, stripes and rings."},
  {"slide", 1, "Length", "How long the tail is.", function(v) return string.format("%d%%", 50 + v * 110 / 255 + .5) end},
  {"slide", 2, "Thickness", "How thick and fluffy it is.", function(v) return string.format("%d%%", 50 + v * 110 / 255 + .5) end},
  {"slide", 7, "Bushiness", "How far the tufts of fur stand out. All the way down takes them off. Only for furry tails; of the HD tails, only the worgen and zombie ones have tufts.", function(v)
    local s = T.look.shape
    if s == 6 or s == 7 or s == 10 or s == 12 or (s ~= 11 and s ~= 13 and T.Get and T.Get("hd") == 1) then return "-" end
    return v == 0 and "Off" or string.format("%d%%", v * 100 / 128 + .5)
  end},
  {"slide", 3, "Height", "Higher or lower on the back.", function(v) return string.format("%+d", (v - 128) * 100 / 127) end},
  {"slide", 4, "Distance", "Closer to the body, or further out over armor.", function(v) return string.format("%+d", (v - 128) * 100 / 127) end},
  {"slide", 5, "Angle", "Carried low, or held up high.", function(v) return string.format("%+d", (v - 128) * 45 / 127) end},
  {"slide", 6, "Swing", "From stiff to floppy.", function(v) return string.format("%d%%", v * 100 / 255 + .5) end},
  {"slide", 19, "Gravity", "100% hangs as usual. More pulls it down, 0% is weightless, below that it rises. In the water every tail floats.", function(v) return string.format("%.0f%%", (v - 64) * 100 / 64) end},
  {"choice", "own", "Tail", "Automatic: everybody in the OwO guild has a tail that suits their race, class, hair and skin, and everyone sees the same one. Any change you make gives you your own.", tab = 4},
  {"choice", "rest", "Resting", "What the tail does when you sit or lie down: curl around you, or nothing. On a chair, nothing means it rests on the seat, against the backrest.", tab = 4},
  {"choice", "when", "Shown", "Always, only while you are in combat, or never: for those who just want the ears or the collar.", tab = 4},
  {"choice", "beast", "Shapeshifted", "In cat, bear, travel form and so on, or as a ghost wolf: keep the tail of the form, or wear yours. The guild sees it too, if they have this version of OwO Tails.", tab = 4, shifter = 1},
  {"choice", "wag", "Wagging", "Now and then or often: by itself while you stand around, and when somebody uses an emote like /pat or /hug on you. For emotes: only then. /wag wags it right away.", tab = 4},
  {"choice", "voice", "Voice", "Cats purr and dogs pant when somebody uses /pat on them. Quiet: your character never makes a sound, not even with /purr, /meow, /bark, /pant or /howl, and nobody hears one.", tab = 4},
  {"text", "sounds", "Sounds", "Which sounds your character makes, and the bell on the collar: tick as many as you like. Each time one of them is picked at random, the same one for everybody.", tab = 4},
  {"choice", "ear", "Ears", "Ears on top of your head, in the colours of the tail or their own.", tab = 2},
  {"choice", "mark", "Ear markings", "Tips or edges in the markings colour. Fur inside: no skin showing, the inside is just the second colour.", tab = 2},
  {"choice", "bare", "Own ears", "Keep or hide the ears your character has by itself. Everybody sees what you choose here. Only while you wear other ears.", tab = 2},
  {"choice", "eown", "Ear colours", "Like the tail: ears and tail always match. Their own: colours only for the ears. Everybody sees them, if they have this version of OwO Tails; others see the tail's.", tab = 2},
  {"color", 7, "Main colour", "The outside of the ears. As long as the ear colours are like the tail, this changes the tail too.", tab = 2},
  {"color", 8, "Second colour", "The inside of the ears. As long as the ear colours are like the tail, this changes the tail too.", tab = 2},
  {"color", 9, "Markings", "Tips and edges. As long as the ear colours are like the tail, this changes the tail too.", tab = 2},
  {"slide", 8, "Size", "How big the ears are.", function(v) return string.format("%d%%", 40 + v * 120 / 255 + .5) end, tab = 2},
  {"slide", 9, "Spread", "Close together on top, or out to the sides.", function(v) return string.format("%+d", (v - 128) * 100 / 127) end, tab = 2},
  {"slide", 10, "Height", "Lower or higher on the head.", function(v) return string.format("%+d", (v - 128) * 100 / 127) end, tab = 2},
  {"slide", 11, "Position", "Further back, or closer to the face.", function(v) return string.format("%+d", (v - 128) * 100 / 127) end, tab = 2},
  {"slide", 12, "Turn", "Facing inwards and forwards, or out to the sides.", function(v) return string.format("%+d", (v - 128) * 90 / 127) end, tab = 2},
  {"slide", 13, "Tilt", "Leaning back, or leaning forward.", function(v) return string.format("%+d", (v - 128) * 50 / 127) end, tab = 2},
  {"choice", "collar", "Collar", "A collar around your neck. The cone of shame is what dogs wear after the vet; players with an older version see a plain collar.", tab = 3},
  {"choice", "bell", "Bell", "A little round bell or a cowbell that swings and jingles as you move. The sound can be turned off in the options.", tab = 3},
  {"choice", "ring", "Bell sound", "What the bell sounds like when it swings, or Off to keep it quiet for everybody. The options have a switch for all bells.", tab = 3},
  {"choice", "tag", "Tag", "A plate on the band, or a tag that swings from it.", tab = 3},
  {"text", "words", "Text", "What the plate says: click to write it, and to pick a font and a finish. Without a text it's your name. The small tags show up to 4 letters, or only the first one.", tab = 3},
  {"color", 4, "Band colour", "The leather.", tab = 3},
  {"color", 5, "Bell colour", "The metal of the bell.", tab = 3},
  {"color", 6, "Tag colour", "The metal of plate, tags, studs and spikes.", tab = 3},
  {"slide", 14, "Height", "Lower or higher on the neck, as far as there is one.", function(v) return string.format("%+d", (v - 128) * 100 / 127) end, tab = 3},
  {"slide", 18, "Size", "How far around the neck the collar goes: tighter, or wider to go over fur and armour.", function(v) return string.format("%d%%", 100 + (v - 128) * (v < 128 and 40 / 128 or 80 / 127) + .5) end, tab = 3},
  {"slide", 15, "Width", "A thin band or a broad one.", function(v) return string.format("%d%%", 50 + v * 100 / 255 + .5) end, tab = 3},
  {"slide", 16, "Bell and tag", "How big the bell and the tag are.", function(v) return string.format("%d%%", 60 + v * 80 / 255 + .5) end, tab = 3},
  {"slide", 17, "Swing", "How freely the bell and the tag swing.", function(v) return string.format("%d%%", v * 100 / 255 + .5) end, tab = 3},
  {"eras", "era", "Kind", "", tab = 5},
  {"choice", "wolf", "Form", "Turn into a worgen, and back. The guild sees it too, if they have this version of OwO Tails. /worgen does the same. Only looks: your race, spells and gear stay what they are.", tab = 5},
  {"choice", "wolftail", "Tail", "A worgen tail in the colour of the fur, the one from the Tail tab, or none. It is always there, also if your usual tail only shows in combat.", tab = 5},
  {"choice", "shift", "In combat", "Turn into a worgen when a fight starts, and back to the form above when it is over. The guild sees that too.", tab = 5},
  {"tick", "over", "Stay a worgen when shapeshifted", "Your bear, cat, travel form, ghost wolf and so on look like your worgen too. The guild sees that as well, so nobody can tell your forms apart by their looks.", tab = 5, shifter = 1},
  {"choice", "wild", "Running Wild", "Run on all fours instead of sitting on your mount, just as fast. Or also whenever you move clearly faster than a normal run (above 110%), such as with Sprint or a potion. On a flight path you see your mount. The guild sees it too, if they have this version of OwO Tails.", tab = 5},
  {"choice", "coat", "Fur", "The ones from 2004 are plain, the Northrend ones come in armour of their own.", tab = 5, old = 1},
  {"parts", "fpart", "Part", "", tab = 6},
  {"choice", "wface", "Face", "Like me: goes by your own face. Which faces there are depends on the fur.", tab = 6, fp = 1, cata = 1},
  {"choice", "wmane", "Mane", "Like me: goes by your own hair style.", tab = 6, fp = 1, cata = 1},
  {"choice", "wbeard", "Beard", "Like me: goes by your own beard.", tab = 6, fp = 1, cata = 2},
  {"choice", "pnose", "Nose", "The nose as it is, or in a colour of your own.", tab = 6, fp = 1},
  {"skincolor", 15, "Nose colour", "Pink, black, liver, blue: any colour you like.", tab = 6, fp = 1, paint = "pnose"},
  {"choice", "pupil", "Eyes", "Eyes in colours of your own, and the shape of the pupils. One colour: no pupils at all, like the worgen's glowing ones.", tab = 6, fp = 2},
  {"skincolor", 11, "Iris", "The coloured ring, or the whole eye if it has one colour.", tab = 6, fp = 2, eyes = 1},
  {"skincolor", 12, "Pupil", "The middle of the eye.", tab = 6, fp = 2, eyes = 2},
  {"skincolor", 13, "White", "The white of the eye, in any colour you like.", tab = 6, fp = 2, eyes = 2},
  {"choice", "glow", "Eye glow", "Light around the eyes that shows in the dark too. Goes with every kind of eyes. Others with this version see it.", tab = 6, fp = 2},
  {"skincolor", 14, "Glow colour", "The light around the eyes.", tab = 6, fp = 2, eyes = 3},
  {"choice", "pshadow", "Eyeshadow", "Soft: a light veil over the lid. Winged: drawn out to the side. Smoky: all around the eye.", tab = 6, fp = 3},
  {"skincolor", 16, "Shadow colour", "The eyeshadow.", tab = 6, fp = 3, paint = "pshadow"},
  {"choice", "pliner", "Eyeliner", "A fine line along the lashes, with a little wing.", tab = 6, fp = 3},
  {"skincolor", 17, "Eyeliner colour", "The line around the eyes.", tab = 6, fp = 3, paint = "pliner"},
  {"choice", "pbrow", "Brows", "Thin, thick or stern ones, or the spots some dogs have above their eyes.", tab = 6, fp = 3},
  {"skincolor", 18, "Brow colour", "The brows.", tab = 6, fp = 3, paint = "pbrow"},
  {"choice", "plip", "Lips", "The lips as they are, or in a colour of your own.", tab = 6, fp = 3},
  {"skincolor", 19, "Lip colour", "The lips.", tab = 6, fp = 3, paint = "plip"},
  {"choice", "pcheek", "Cheeks", "A blush, freckles, or a little heart on each side.", tab = 6, fp = 3},
  {"skincolor", 20, "Cheek colour", "What is on the cheeks.", tab = 6, fp = 3, paint = "pcheek"},
  {"choice", "pmark", "Markings", "Dots where the whiskers grow, or the lines a cheetah has from its eyes down.", tab = 6, fp = 3},
  {"skincolor", 21, "Marking colour", "The dots or the lines.", tab = 6, fp = 3, paint = "pmark"},
  {"choice", "wear", "Ears", "Like me: goes by your own hair colour, or earrings and the like.", tab = 6, fp = 4, cata = 1},
  {"choice", "wearfur", "Ear fur", "Like the fur: as the ears came with it. The others are in colours of their own.", tab = 6, fp = 4, cata = 1},
  {"skincolor", 22, "Outside", "The back of the ears.", tab = 6, fp = 4, ear = 1},
  {"skincolor", 23, "Inside", "The inside of the ears.", tab = 6, fp = 4, ear = 1},
  {"skincolor", 24, "Ear markings", "Tips, edges, bars or spots.", tab = 6, fp = 4, ear = 2},
  {"slide", 1, "Size", "How big the worgen's own ears are.", function(v) return string.format("%d%%", 100 + (v - 128) * 60 / (v < 128 and 128 or 127) + .5) end, tab = 6, fp = 4, cata = 1},
  {"slide", 2, "Height", "Lower or higher on the head.", function(v) return string.format("%+d", (v - 128) * 100 / 127) end, tab = 6, fp = 4, cata = 1},
  {"slide", 3, "Position", "Further back, or closer to the face.", function(v) return string.format("%+d", (v - 128) * 100 / 127) end, tab = 6, fp = 4, cata = 1},
  {"slide", 4, "Spread", "Close together on top, or out to the sides.", function(v) return string.format("%+d", (v - 128) * 100 / 127) end, tab = 6, fp = 4, cata = 1},
  {"slide", 5, "Turn", "Facing inwards and forwards, or out to the sides.", function(v) return string.format("%+d", (v - 128) * 60 / 127) end, tab = 6, fp = 4, cata = 1},
  {"slide", 6, "Tilt", "Leaning back, or leaning forward.", function(v) return string.format("%+d", (v - 128) * 40 / 127) end, tab = 6, fp = 4, cata = 1},
  {"parts", "part", "Part", "", tab = 7},
  {"choice", "whose", "Body", "Whose fur you are colouring: the worgen's, or the one you have as a tauren.", tab = 7, whose = 1},
  {"choice", "skinkind", "Category", "Which patterns are listed below. Others can choose to see only the lore-friendly furs, in natural colours: Options, General, Show custom skins.", tab = 7},
  {"choice", "skin", "Pattern", "A fur in colours of your own, for the Cataclysm worgen. My own fur: one of those the worgen comes with. Each pattern starts with colours that suit it. The Gilnean ones have the markings of the usual furs in your colours, and each face brings its own.", tab = 7},
  {"choice", "wfur", "Colour", "The furs the worgen comes with. Like me: goes by your own skin colour. The ghostly ones are the death knights'.", tab = 7, cata = 1, usual = 1},
  {"choice", "chead", "Head", "The Chimera: another animal's head on the worgen's body, in the colours of your fur. Not finished yet: the neck shows a seam, and helmets don't fit.", tab = 5, cata = 1, lock = "chimera"},
  {"skincolor", 1, "Fur", "Most of the fur. Click the colour to mix your own.", tab = 7, part = "f", same = 1},      -- same: in the line of the one before, only one of them shows
  {"skincolor", 5, "Mane", "The mane and the beard.", tab = 7, part = "h"},
  {"skincolor", 2, "Belly", "The belly, the chest and around the mouth.", tab = 7, part = "b"},
  {"skincolor", 3, "Markings", "Stripes, spots, patches or paint, depending on the pattern.", tab = 7, part = "m"},
  {"choice", "free", "Edge, Reach", "An artist painted this fur. Locked: its edges and markings are exactly as they made them. Unlocked: the sliders Edge and Reach are yours to move. Locking it again brings the artist's own back.", tab = 7, free = 1},
  {"slide", 1, "Edge", "Where two colours meet: a sharp border, a soft one, or one long gradient.", function(v) return v < 8 and "Sharp" or v > 247 and "Gradient" or string.format("%d%%", v * 100 / 255 + .5) end, tab = 7, ramp = 1},
  {"slide", 2, "Reach", "How far the colours of the pattern go: less of them, or more. Halfway is how the pattern usually looks; on the Gilnean ones it moves the belly colour.", function(v) return string.format("%d%%", v * 100 / 255 + .5) end, tab = 7, ramp = 1},
  {"skincolor", 4, "Paws", "Hands and feet, or the second kind of patches.", tab = 7, part = "p"},
  {"skincolor", 6, "Accents", "The stars of the sparkle dog, or the ears of the Hellhound.", tab = 7, part = "a"},
  {"choice", "claws", "Claws", "The claws of hands and feet, as they are or in a colour of your own. Others with this version see it too.", tab = 7, cata = 1},
  {"skincolor", 25, "Claw colour", "All the claws, of hands and feet.", tab = 7, claw = 1},
  {"choice", "bottom", "Bottoms", "What your worgen wears under the trousers: the leather it has by itself, or cloth in your colours. Others with this version see it too.", tab = 7, under = 0, line = 2},
  {"skincolor", 7, "Colour", "The cloth.", tab = 7, under = 1, of = "bottom"},
  {"skincolor", 8, "Second colour", "The pattern on it.", tab = 7, under = 2, of = "bottom"},
  {"choice", "top", "Top", "What she wears under the shirt: the leather it has by itself, or cloth in your colours. Others with this version see it too.", tab = 7, under = 0, lady = 1},
  {"skincolor", 9, "Top colour", "The cloth.", tab = 7, under = 1, of = "top"},
  {"skincolor", 10, "Second colour", "The pattern on it.", tab = 7, under = 2, of = "top"},
}

-- ------------------------------------------------------------------------------------------------ the look
T.voicekinds = {"purr", "meow", "bark", "pant", "howl", "cat", "sleigh", "cow"}      -- the last three are bells
T.kindnames = {"Purr", "Meow", "Bark", "Pant", "Howl", "Cat bell", "Sleigh bell", "Cowbell"}
T.voicesof = {}      -- for each of those its sounds: name, by (who recorded it, "" the game's, "-" generated) and the bits of its variations
T.variations = {["Rapid panting"] = {"As recorded", "Lower", "Higher", "Not cleaned of noise"}}      -- names for those, instead of a number
T.standard = {}      -- what is ticked to begin with, a bit for each variation
for i, k in ipairs(T.voicekinds) do
  local list, n = {}, 0
  T.voicesof[i], T.standard[i] = list, 0
  for on, name, by in string.gfind(OwOTailSound(k), "([+-])([^|^]+)%^([^|]*)") do
    local last = list[table.getn(list)]
    if not last or last.name ~= name or last.by ~= by then last = {name = name, by = by} tinsert(list, last) end
    tinsert(last, n)
    if on == "+" then T.standard[i] = T.standard[i] + 2 ^ n end
    n = n + 1
  end
  list.count = n
end
function T.Ticked(k, bit) return math.mod(math.floor(T.look.sounds[k] / 2 ^ bit), 2) == 1 end
function T.Tick(k, bit, on)
  if T.Ticked(k, bit) == (on and true or false) then return end
  local new = {} for i, m in ipairs(T.look.sounds) do new[i] = m end      -- the table may belong to another look too
  new[k] = new[k] + (on and 1 or -1) * 2 ^ bit T.look.sounds = new
end
function T.Hear(k)      -- one of the ticked ones, for this player only
  local on = {} for i = 0, T.voicesof[k].count - 1 do if T.Ticked(k, i) then tinsert(on, i) end end
  if on[1] then OwOTailSound(T.voicekinds[k], on[math.random(table.getn(on))]) end
end
-- S and six digits for each kind of sound, at the very end of a code. The first two digits of the sleigh bells are the size of the collar (0 as it fits):
-- versions before 0.6.3 leave out sounds they don't know, and with them this. Those of the cowbells are the gravity, and the first bit after the size is the tail on druid forms.
-- Three colours of the ears' own are spread over the first two digits of purr, meow, bark, pant and cat, and bits 7-14 of the sleigh bells (look.h).
function T.Fine(n) local r, g, b = T.RGB(n) return math.floor(r * 31 + .5) * 2048 + math.floor(g * 63 + .5) * 32 + math.floor(b * 31 + .5) end
function T.Wide(v)
  local r, g, b = math.floor(v / 2048), math.mod(math.floor(v / 32), 64), math.mod(v, 32)
  return (r * 8 + math.floor(r / 4)) * 65536 + (g * 4 + math.floor(g / 16)) * 256 + b * 8 + math.floor(b / 4)
end
function T.EarBits(l)
  if l.eown ~= 1 or l.ear == 0 then return end
  local a, b, c = T.Fine(l.color[7]), T.Fine(l.color[8]), T.Fine(l.color[9])
  if a + b + c == 0 then c = 1 end      -- all 0 means like the tail
  return {math.floor(a / 256) * 65536, math.mod(a, 256) * 65536, math.floor(b / 256) * 65536, math.mod(b, 256) * 65536, 0, math.floor(c / 256) * 65536, math.mod(c, 256) * 128, 0}
end
-- Which colour a line of the menu is about: those of the ears are the tail's until they have their own.
function T.Hue(key) return key > 6 and T.look.eown ~= 1 and key - 6 or key end
function T.SoundCode(sounds, size, weight, beast, ears, cone)
  local s, own = "S", (size or 128) ~= 128 or (weight or 128) ~= 128 or beast == 1 or ears ~= nil or cone
  for i, m in ipairs(T.standard) do own = own or sounds[i] ~= m s = s .. string.format("%06X", sounds[i] + (ears and ears[i] or 0) + (i == 7 and (size and math.mod(size + 128, 256) * 65536 or 0) + (beast == 1 and 32768 or 0) or i == 8 and (weight and math.mod(weight + 128, 256) * 65536 or 0) + (cone and 32768 or 0) or 0)) end
  return own and s or ""
end
function T.Decode(code)
  local sounds, size, weight, beast, ears, cone = {}, 128, 128, 0, nil, nil for i, m in ipairs(T.standard) do sounds[i] = m end
  local cut = 1 + 6 * table.getn(T.voicekinds)
  if type(code) == "string" and string.len(code) >= 36 + cut and string.sub(code, -cut, -cut) == "S" then
    local tail = string.sub(code, 1 - cut)
    if string.find(tail, "[^0-9A-F]") then return end
    size, weight, beast = math.mod(tonumber(string.sub(tail, 37, 38), 16) + 128, 256), math.mod(tonumber(string.sub(tail, 43, 44), 16) + 128, 256), tonumber(string.sub(tail, 39, 39), 16) >= 8 and 1 or 0
    for i, v in ipairs(T.voicesof) do sounds[i] = math.mod(tonumber(string.sub(tail, i * 6 - 5, i * 6), 16), 2 ^ v.count) end      -- without those of a newer version
    local function top(i) return tonumber(string.sub(tail, i * 6 - 5, i * 6 - 4), 16) end
    local a, b, c = top(1) * 256 + top(2), top(3) * 256 + top(4), top(6) * 256 + math.mod(math.floor(tonumber(string.sub(tail, 37, 42), 16) / 128), 256)
    if a + b + c > 0 then ears = {T.Wide(a), T.Wide(b), T.Wide(c)} end
    cone = tonumber(string.sub(tail, 45, 45), 16) >= 8
    code = string.sub(code, 1, -1 - cut)
  end
  if type(code) ~= "string" or (string.len(code) ~= 36 and string.len(code) ~= 37 and string.len(code) ~= 39 and string.len(code) ~= 40 and string.len(code) ~= 46 and string.len(code) ~= 54 and (string.len(code) < 83 or string.len(code) > 133 or math.mod(string.len(code), 2) == 0)) or string.sub(code, 1, 3) ~= "T1:" or string.find(code, "[^0-9A-Fa-f]", 4) then return end
  local function h(a, n) return tonumber(string.sub(code, a, a + n - 1), 16) end
  local l = {sounds = sounds, beast = beast, shape = h(4, 1), pattern = h(5, 1), rest = h(36, 1), when = string.len(code) > 36 and h(37, 1) or 0, wag = string.len(code) >= 40 and math.mod(h(40, 1), 4) or 0, voice = string.len(code) >= 40 and math.floor(h(40, 1) / 4) or 0, ear = 0, mark = 0, bare = 0, eown = 0, collar = 0, bell = 0, ring = 1, tag = 0, words = "", font = 0, ink = 0, color = {}, slide = {}}
  if not T.shapes[l.shape + 1] or not T.patterns[l.pattern + 1] or l.rest >= table.getn(T.rests) or l.when > 2 then return end
  for i = 8, 18 do l.slide[i] = 128 end l.slide[19] = weight
  l.color[4], l.color[5], l.color[6] = 5326678, 15390794, 12039091      -- dark leather, gold, silver
  if string.len(code) >= 46 then
    if string.len(code) >= 54 then for i = 10, 13 do l.slide[i] = h(27 + 2 * i, 2) end end
    if string.len(code) >= 83 then
      l.collar, l.bell, l.tag = h(55, 1), h(56, 1), h(57, 1)
      if l.collar == 0 or l.collar > 3 or l.bell > 8 or not T.tags[l.tag + 1] then return end
      if cone then l.collar = 4 end      -- see kConeBit in look.h
      if l.bell > 0 then l.ring, l.bell = math.mod(l.bell, 4), l.bell > 4 and 2 or 1 end
      for i = 4, 6 do l.color[i] = h(34 + 6 * i, 6) end
      for i = 14, 17 do l.slide[i] = h(48 + 2 * i, 2) end
      l.slide[18] = size
      for i = 84, string.len(code), 2 do local c = h(i, 2) if i == 84 and c >= 128 and c < 192 then l.font, l.ink = math.floor(c / 8) - 16, math.mod(c, 8) c = nil end if c and c ~= 10 and (c < 32 or c > 126) then return end if c then l.words = l.words .. string.char(c) end end
      if string.len(l.words) > 24 then return end
    end
    l.ear, l.mark, l.slide[8], l.slide[9] = h(41, 1), h(42, 1), h(43, 2), h(45, 2)
    if l.mark > 8 and l.mark ~= 12 then return end
    if l.mark == 12 or l.mark > 3 and l.mark < 8 then l.mark, l.bare = l.mark - 4, 1 end
    if l.mark == 8 then l.mark = 4 end
    if not T.ears[l.ear + 1] or l.mark >= table.getn(T.marks) then return end
    if ears and l.ear > 0 then l.eown = 1 for i = 1, 3 do l.color[6 + i] = ears[i] end end
  end
  for i = 1, 3 do l.color[i] = h(6 * i, 6) end
  for i = 1, 6 do l.slide[i] = h(22 + 2 * i, 2) end
  l.slide[7] = string.len(code) >= 39 and h(38, 2) or 128
  return l
end
function T.Encode(l)
  local moved, neck, more = "", "", l.ear > 0 or l.collar > 0
  for i = 10, 13 do moved = moved .. string.format("%02X", l.slide[i]) end
  if l.collar > 0 then
    neck = string.format("%X%X%X%06X%06X%06X%02X%02X%02X%02X", l.collar == 4 and 1 or l.collar, l.bell > 0 and (l.ring > 0 and l.ring or 4) + (l.bell - 1) * 4 or 0, l.tag, l.color[4], l.color[5], l.color[6], l.slide[14], l.slide[15], l.slide[16], l.slide[17])
    if l.font + l.ink > 0 then neck = neck .. string.format("%02X", 128 + l.font * 8 + l.ink) end
    for i = 1, string.len(l.words) do neck = neck .. string.format("%02X", string.byte(l.words, i)) end
  end
  local s = string.format("T1:%X%X%06X%06X%06X", l.shape, l.pattern, l.color[1], l.color[2], l.color[3])
  for i = 1, 6 do s = s .. string.format("%02X", l.slide[i]) end
  return s .. l.rest .. l.when .. ((l.slide[7] ~= 128 or l.wag + l.voice > 0 or more) and string.format("%02X", l.slide[7]) or "") .. ((l.wag + l.voice > 0 or more) and string.format("%X", l.wag + l.voice * 4) or "")
    .. (more and string.format("%X%X%02X%02X", l.ear, (l.mark == 4 and 8 or l.mark) + l.bare * 4, l.slide[8], l.slide[9]) .. ((moved ~= "80808080" or l.collar > 0) and moved or "") .. neck or "")
    .. T.SoundCode(l.sounds, l.collar > 0 and l.slide[18], l.slide[19], l.beast, T.EarBits(l), l.collar == 4)
end
function T.RGB(n) return math.floor(n / 65536) / 255, math.mod(math.floor(n / 256), 256) / 255, math.mod(n, 256) / 255 end
function T.PresetOf(code)   -- resting, when, wagging and the ears are chosen apart from the species
  local function look(c) local b = string.sub(c, 38, 39) return string.sub(c, 1, 35) .. (b == "" and "80" or b) end
  for i = 1, table.getn(OwOTailsPresets) do if look(OwOTailsPresets[i].code) == look(code) then return OwOTailsPresets[i], i end end
end

-- What this character wears: their saved choice, "0" for no tail, or nil if they never chose.
function T.Saved() return OwOTailLoad(T.Key() .. ".tail") end
-- The tail somebody has who never chose one: made for them, or worked out by the DLL for everybody who has it.
function T.Default() return OwOTailsDefaults[UnitName("player")] or OwOTailAuto("player") or nil end
function T.Wear(code)
  if code then OwOTail("player", code) else OwOTail("player", "default") end
  code = code or T.Default() or "0"
  if T.SetButtonIcon then T.SetButtonIcon(code) end
end

-- Every frame that shows a player wears what they wear: the DLL does that by itself, for all addons. These windows of the game keep it when the option is off.
function T.Watch(name) local m = getglobal(name) if m and m.SetUnit then OwOTailFrame(m, "auto") end end
T.Watch("CharacterModelFrame") T.Watch("DressUpModel") T.Watch("InspectModelFrame")      -- the last one is an addon that loads when first used
T.loads = T.loads or CreateFrame("Frame")
T.loads:RegisterEvent("ADDON_LOADED") T.loads:RegisterEvent("UNIT_MODEL_CHANGED")
T.loads:SetScript("OnEvent", function()
  if event == "ADDON_LOADED" then if arg1 == "Blizzard_InspectUI" then T.Watch("InspectModelFrame") end return end
  -- The client puts a new body together a moment after the change: only then there is something to copy
  if arg1 == "player" and T.shown and not T.posing then T.SetPose(T.pose) end
end)

-- ------------------------------------------------------------------------------------------------ worgen
function T.HasCoat(i) return T.coats[i + 1] and (i < table.getn(T.coats) - 1 or T.cata) end
-- What there is to choose from for this character's sex, and the faces for the chosen fur
function T.PickLists()
  local o = T.form
  local have, furs, faces, calm, manes, ears, beards = OwOTailWorgen(o.wfur)
  local function list(n, name) local l = {"Like me"} for i = 1, n or 0 do l[i + 1] = type(name) == "table" and name[i] or type(name) == "function" and name(i) or name .. " " .. i end return l end
  local female = (beards or 0) < 2      -- the body on screen, whatever changed it
  T.wfurs, T.wmanes, T.wears = list(furs, T.furnames[female and 2 or 1]), list(manes, "Mane"), list(ears, "Ears")
  T.wfaces = list(faces, function(i) return "Face " .. i .. (i > calm and " (glowing)" or "") end)
  T.wbeards = list(beards, function(i) return i == 1 and "None" or "Beard " .. i - 1 end)
  T.hasbeard = (beards or 0) > 1
  for _, k in ipairs(T.picks) do if o[k] >= table.getn(T[k .. "s"]) then o[k] = 0 end end
end
function T.PickCode() local s = "" for _, k in ipairs(T.picks) do s = s .. "." .. (T.form[k] or 0) end return string.sub(s, 2) end
-- 2004 or Cataclysm: the button, the furs behind it, and going to one (the fur you last had there, or the first)
function T.Era(coat) for i, e in ipairs(T.eras) do for _, c in ipairs(e[2]) do if c == (coat or T.form.coat) then return i end end end return 1 end
function T.HasEra(i) return T.HasCoat(T.eras[i][2][1]) end
function T.SetEra(i)
  local o, e = T.form, T.eras[i]
  if not T.HasEra(i) then return T.GetCata() end
  T.eras[T.Era()].last = o.coat
  o.coat = e.last or e[2][1]
  if o.shift == 1 and o.wolf == 0 then T.peek = true else o.wolf = 1 end
  T.SetPose(T.pose)
end
function T.Offered(opt)
  if opt.lock and not T.opened[opt.lock] then return false end
  if opt.fp and opt.fp ~= T.fpart then return false end
  if opt.paint then return T.form[opt.paint] > 0 end
  if opt.ear then return T.form.wearfur >= opt.ear end
  if opt.eyes then local o = T.form if opt.eyes == 3 then return o.glow > 0 end return o.pupil > 0 and (opt.eyes == 1 or o.pupil < 4) end
  if opt.usual and T.form.pattern then return false end
  if opt.whose then return T.tauren and T.cata and true or false end
  if opt.tab == 7 and T.IsOwn() and opt[2] ~= "skin" and not opt.part then return false end
  if opt.tab == 7 and T.IsOwn() then return opt[2] == "skin" or T.SkinOf() and string.find(T.SkinOf()[3], opt.part) and true or false end
  if opt.tab == 7 and opt[1] ~= "parts" then
    if (opt.under and 2 or 1) ~= T.part then return false end
    if (opt.lady or opt.of == "top") and T.hasbeard then return false end
    if opt.of then return T.form[opt.of] >= opt.under end
    if opt.claw then return T.cata and T.form.coat == T.cata and T.form.claws > 0 or false end
  end
  if opt.free then local s = T.SkinOf() return s and s.lock and true or false end
  if opt.ramp then local s = T.SkinOf() return s and T.form.pattern > 0 and not (s.lock and T.form.free == 0) or false end      -- one colour has no edges
  if opt.part then local s = T.SkinOf() return s and string.find(s[3], opt.part) and true or false end if opt.shifter and not T.shifter then return false end if opt.old then return T.form.coat ~= T.cata end return not opt.cata or T.cata and T.form.coat == T.cata and (opt.cata == 1 or T.hasbeard) end
-- Your own fur: T.form.pattern is its number, nil for none; T.form.hues its colours. skinkind and skin are places in the lists shown.
-- A tauren has a second one, for the body they have anyway. While that is on the Skin tab (IsOwn) the two are swapped, so all the lines and colours go to it.
function T.IsOwn() return T.form.whose == 1 end
function T.SkinAll() return T.IsOwn() and T.hideall or T.skinall end
function T.SetOwn(on)
  local o, h = T.form, T.form.other if (on and true or false) == T.IsOwn() then return end
  o.other = {pattern = o.pattern, hues = o.hues, skinkind = o.skinkind} o.pattern, o.hues, o.skinkind = h.pattern, h.hues, h.skinkind
  o.whose = on and 1 or 0
  T.SkinList()
end
function T.HideCode()
  local h = T.IsOwn() and T.form or T.form.other if not T.tauren or not h.pattern then return "" end
  local s = T.Letter(h.pattern) for i = 1, 6 do local c = h.hues[i] s = s .. T.Letter(math.floor(c / 262144)) .. T.Letter(math.floor(math.mod(c, 65536) / 1024)) .. T.Letter(math.floor(math.mod(c, 256) / 4)) end return s
end
function T.LoadHide()      -- after LoadSkin
  local s, o = T.Read(".hide") or "", T.form local h = {hues = {}, skinkind = 0} for i, c in ipairs(o.hues) do h.hues[i] = c end o.other = h
  local function at(i) local a = string.find(T.letters, string.sub(s, i, i), 1, true) return a and a - 1 or 0 end
  if string.len(s) == 19 and T.hideall[at(1) + 1] then h.pattern = at(1) for i = 1, 6 do local c = 0 for k = 0, 2 do local v = at(i * 3 - 1 + k) c = c * 256 + v * 4 + math.floor(v / 16) end h.hues[i] = c end end
end
function T.SaveHide()
  local c, was = T.HideCode(), OwOTailLoad(T.Key() .. ".hide") or "" if c == "" and was ~= "" then c = "0" end
  if c ~= was then OwOTailSave(T.Key() .. ".hide", c) if T.sync then T.sync.ShareForm() end end
end
function T.SkinOf() return T.form.pattern and T.SkinAll()[T.form.pattern + 1] end
T.frees = {"Locked", "Unlocked"}
function T.SkinList()
  T.skinkinds[5] = (not T.hasbeard or T.form.skinkind == 4) and "By artists" or nil      -- none for him yet
  T.skins, T.skinids = {"My own fur"}, {}
  for i, s in ipairs(T.SkinAll()) do if s[2] == T.form.skinkind + 1 and not (T.IsOwn() and T.cow and math.mod(i, 2) == 0) and not (s[6] and T.hasbeard and T.form.pattern ~= i - 1) then table.insert(T.skins, s[1]) table.insert(T.skinids, i - 1) end end
  T.form.skin = 0 for i, n in ipairs(T.skinids) do if n == T.form.pattern then T.form.skin = i end end
end
function T.Alike(a, b) for i = 1, 3 do if math.floor(math.mod(a, 256) / 4) ~= math.floor(math.mod(b, 256) / 4) then return false end a, b = math.floor(a / 256), math.floor(b / 256) end return true end      -- the same colour once it has been in a code
function T.SetSkin(n, bare)      -- a pattern, in the colours it starts with; bare: without the eyes some bring along
  local o, had = T.form, T.gifts[T.form.pattern or -1]
  if had and o.pupil == had[1] and o.glow == had[2] and T.Alike(o.hues[11], had[3]) and T.Alike(o.hues[14], had[6]) then o.pupil, o.glow = 0, 0 for i = 1, 4 do o.hues[10 + i] = T.eyehues[i] end end      -- its eyes go with it, unless they were changed
  o.pattern = n
  local s, gift = T.SkinOf(), not bare and T.gifts[n or -1]
  if gift and o.pupil == 0 and o.glow == 0 then o.pupil, o.glow = gift[1], gift[2] for i = 1, 4 do o.hues[10 + i] = gift[2 + i] end end
  if s then T.form.skinkind = s[2] - 1 for i = 1, 6 do T.form.hues[i] = tonumber(string.sub(s[4], i * 6 - 5, i * 6), 16) end if not T.IsOwn() then local r = s[5] or s.lock or {0, 128} T.form.ramp, T.form.free = {r[1], r[2]}, s.open or 0 end end
  T.SkinList()
end
T.letters = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-_"
function T.Letter(n) return string.sub(T.letters, n + 1, n + 1) end
function T.SkinCode()      -- the worgen's, as skins.h reads it; "" for none
  if T.IsOwn() then T.SetOwn() local c = T.SkinCode() T.SetOwn(1) return c end
  local o = T.form
  local paint = false for _, k in ipairs(T.paints) do paint = paint or o[k] > 0 end local ramp = o.pattern and o.pattern > 0 and not T.skinall[o.pattern + 1][5] and T.Letter(math.floor(o.ramp[1] / 4)) .. T.Letter(math.floor(o.ramp[2] / 4)) or "" if ramp == "0W" then ramp = "" end      -- edge and reach, if they were moved
  paint = paint or o.wearfur > 0 or o.claws > 0 or ramp ~= ""
  local eyes = paint or o.pupil > 0 or o.glow > 0
  if not o.pattern and o.bottom == 0 and o.top == 0 and not eyes then return "" end
  local s, before = o.pattern and T.Letter(o.pattern) or "-", {[7] = o.bottom, [9] = o.top, [11] = o.pupil, [14] = o.glow}
  for i, k in ipairs(T.paints) do before[14 + i] = o[k] end
  for i = 1, paint and 21 or eyes and 14 or 10 do local c = o.hues[i] if before[i] then s = s .. T.Letter(before[i]) end s = s .. T.Letter(math.floor(c / 262144)) .. T.Letter(math.floor(math.mod(c, 65536) / 1024)) .. T.Letter(math.floor(math.mod(c, 256) / 4)) end
  if o.pattern and T.skinall[o.pattern + 1][5] then s = string.sub(s, 1, 16) .. T.Letter(math.floor(o.ramp[1] / 4)) .. T.Letter(math.floor(o.ramp[2] / 4)) .. "0" .. string.sub(s, 20) end      -- edge and reach, in the place of the accents
  if paint then for i = 1, table.getn(T.paints) do s = s .. T.Letter(o.strong[i]) end end      -- how strong each of them is, 63 for fully
  if o.wearfur > 0 or o.claws > 0 or ramp ~= "" then s = s .. T.Letter(o.wearfur) for i = 22, 24 do local c = o.wearfur > 0 and o.hues[i] or 0 s = s .. T.Letter(math.floor(c / 262144)) .. T.Letter(math.floor(math.mod(c, 65536) / 1024)) .. T.Letter(math.floor(math.mod(c, 256) / 4)) end end
  if o.claws > 0 then local c = o.hues[25] s = s .. "1" .. T.Letter(math.floor(c / 262144)) .. T.Letter(math.floor(math.mod(c, 65536) / 1024)) .. T.Letter(math.floor(math.mod(c, 256) / 4)) elseif ramp ~= "" then s = s .. "0000" end
  return s .. ramp
end
-- Which numbers a slider moves: of the look, or of the worgen's own ears
function T.Slides(opt) return opt.tab == 7 and T.form.ramp or opt.tab == 6 and T.form.wears or T.look.slide end
function T.Slid(opt, v)
  T.Slides(opt)[opt[2]] = math.max(0, math.min(255, v))
  if opt.tab == 6 then return T.EarsChanged() elseif opt.tab == 7 then return T.SkinChanged() end
  if not opt.tab and T.look.when == 2 then T.look.when = 0 end
  T.Changed()
end
function T.EarsCode() local s = "" for i = 1, 6 do s = s .. string.format("%02X", T.form.wears[i]) end return s ~= "808080808080" and s or "" end
function T.EarsChanged()      -- seen right away: only bones move
  local o = T.form o.coat = T.cata or o.coat
  if o.shift == 1 and o.wolf == 0 then T.peek = true elseif o.wolf ~= 1 then o.wolf = 1 T.WearForm(true) end
  OwOTailWorgenEars(UnitName("player"), T.EarsCode()) T.Refresh()
end
function T.LoadEars()
  local s = T.Read(".wears") or "" T.form.wears = {}
  for i = 1, 6 do T.form.wears[i] = string.len(s) == 12 and tonumber(string.sub(s, i * 2 - 1, i * 2), 16) or 128 end
end
function T.HeadNow() return T.opened.chimera and T.form.chead or 0 end
function T.SaveHead()
  local c, was = T.HeadNow() .. "", OwOTailLoad(T.Key() .. ".head") or ""
  if c ~= was and not (c == "0" and was == "") then OwOTailSave(T.Key() .. ".head", c) if T.sync then T.sync.ShareForm() end end
end
function T.SaveEars()      -- "0": they had some, so the others have to hear that they are gone
  local c, was = T.EarsCode(), OwOTailLoad(T.Key() .. ".wears") or ""
  if c == "" and was ~= "" then c = "0" end
  if c ~= was then OwOTailSave(T.Key() .. ".wears", c) if T.sync then T.sync.ShareForm() end end
end
function T.LoadSkin()
  local s, o = T.Read(".skin") or "", T.form
  local function at(i) local a = string.find(T.letters, string.sub(s, i, i), 1, true) return a and a - 1 or 0 end
  o.ramp, o.free = {0, 128}, 0
  o.pattern, o.hues, o.skinkind, o.bottom, o.top = nil, {0, 0, 0, 0, 0, 0, 12073550, 16053490, 12073550, 16053490}, 2, 0, 0 o.pupil, o.glow = 0, 0 for i = 1, 4 do o.hues[10 + i] = T.eyehues[i] end for i, k in ipairs(T.paints) do o[k], o.hues[14 + i] = 0, T.painthues[i] end o.strong = {63, 63, 63, 63, 63, 63, 63} o.wearfur, o.earnew = 0, true for i = 1, 3 do o.hues[21 + i] = T.wearhues[i] end o.claws, o.hues[25] = 0, T.clawhue
  local function colour(i, from) local c = 0 for k = 0, 2 do local v = at(from + k) c = c * 256 + v * 4 + math.floor(v / 16) end o.hues[i] = c end
  if string.len(s) >= 19 and T.skinall[at(1) + 1] then
    o.pattern = at(1) o.skinkind = T.skinall[o.pattern + 1][2] - 1
    for i = 1, 6 do colour(i, i * 3 - 1) end
    if T.skinall[o.pattern + 1][5] then for i = 1, 2 do local v = at(16 + i) o.ramp[i] = v * 4 + math.floor(v / 16) end o.hues[6] = 16053490 end
  end
  if string.len(s) >= 33 then
    o.bottom, o.top = math.mod(at(20), table.getn(T.bottoms)), math.mod(at(27), table.getn(T.tops))
    if o.bottom > 0 then colour(7, 21) colour(8, 24) end if o.top > 0 then colour(9, 28) colour(10, 31) end
  end
  if string.len(s) >= 47 then
    o.pupil, o.glow = math.mod(at(34), table.getn(T.pupils)), math.mod(at(44), table.getn(T.glows))
    if o.pupil > 0 then for i = 11, 13 do colour(i, 35 + (i - 11) * 3) end end if o.glow > 0 then colour(14, 45) end
  end
  if string.len(s) >= 75 then for i, k in ipairs(T.paints) do o[k] = math.mod(at(44 + i * 4), table.getn(T[k .. "s"])) if o[k] > 0 then colour(14 + i, 45 + i * 4) if string.len(s) >= 82 then o.strong[i] = at(75 + i) end end end end
  if string.len(s) >= 92 then local k = math.mod(at(83), table.getn(T.wearfurs)) if k > 0 then o.wearfur, o.earnew = k, nil for i = 0, 2 do colour(22 + i, 84 + i * 3) end end end
  if string.len(s) >= 96 and at(93) > 0 then o.claws = 1 colour(25, 94) end
  if string.len(s) >= 98 and o.pattern and not T.skinall[o.pattern + 1][5] then for i = 1, 2 do local v = at(96 + i) o.ramp[i] = i == 2 and v == 32 and 128 or v * 4 + math.floor(v / 16) end end
  local s = o.pattern and T.skinall[o.pattern + 1] local r = s and s.lock if r and (s.open or math.floor(o.ramp[1] / 4) ~= math.floor(r[1] / 4) or math.floor(o.ramp[2] / 4) ~= math.floor(r[2] / 4)) then o.free = 1 end      -- other than the artist's: it was unlocked
  T.SkinList()
end
function T.SaveSkin()      -- "0": they had one, so the others have to hear that it is gone
  local c, was = T.SkinCode(), OwOTailLoad(T.Key() .. ".skin") or ""
  if c == "" and was ~= "" then c = "0" end
  if c ~= was then OwOTailSave(T.Key() .. ".skin", c) if T.sync then T.sync.ShareForm() end end
end
function T.SkinChanged()      -- making its pictures takes a moment: when the colour has settled, and then the character is copied again once it wears them
  T.Remix()
  local o = T.form
  if not T.IsOwn() then
    o.coat = T.cata or o.coat
    if o.shift == 1 and o.wolf == 0 then T.peek = true else o.wolf = 1 end
  end
  T.skinat, T.skinend = GetTime() + .2, GetTime() + 6
  T.Refresh()
end
function T.TickSkin()
  local now = GetTime()
  if now < T.skinat then return end
  T.WearForm(true)
  local has, seen = (T.IsOwn() and OwOTailHide or OwOTailSkin)(UnitName("player"))
  if has and not seen and now < T.skinend then T.skinat = now + .1 return end
  T.skinat = nil
  T.SetPose(T.pose)
end
function T.SavedWild() local w = T.Read(".wild") return w == "1" and 1 or w == "2" and 2 or 0 end      -- 1 on the mount, 2 also when fast
function T.LoadForm()
  local _, _, wolf, coat, tail, shift, pick = string.find(T.Read(".worgen") or "", "^([01]):(%d):([012]):([01]):?([%d%.]*)$")
  local _, _, a, b, c, d, e = string.find(pick or "", "^(%d+)%.(%d+)%.(%d+)%.(%d+)%.(%d+)$")
  T.cata = OwOTailWorgen(0) and table.getn(T.coats) - 1
  T.form = {wolf = tonumber(wolf or 0), coat = tonumber(coat or T.cata or 0), wolftail = tonumber(tail or 0), shift = tonumber(shift or 0),
    wfur = tonumber(a or 0), wface = tonumber(b or 0), wmane = tonumber(c or 0), wear = tonumber(d or 0), wbeard = tonumber(e or 0)}
  T.form.over = T.Read(".over") == "1" and 1 or 0
  T.form.wild = T.SavedWild()
  T.form.whose = 0 T.LoadSkin() T.LoadHide() T.LoadEars() T.form.chead = math.mod(tonumber(T.Read(".head") or "") or 0, table.getn(T.cheads))
  if not T.HasCoat(T.form.coat) then T.form.coat = 0 end
  T.PickLists()
end
do local _, race = UnitRace("player") T.tauren, T.cow = race == "Tauren", UnitSex("player") == 3 end      -- hers come in one kind of patches only
T.LoadForm()
-- Who has forms with a body of their own can stay a worgen in them; for the others that line isn't there.
do local _, class = UnitClass("player") T.shifter = class == "DRUID" or class == "SHAMAN" end
if not T.shifter then for i = table.getn(T.options), 1, -1 do if T.options[i].shifter then table.remove(T.options, i) end end end
-- Asked once per character, after turning into a worgen for the first time, unless they ticked or saw to it themselves.
function T.SetOver(on)
  T.form.over = on and 1 or 0
  OwOTailSave(T.Key() .. ".over", T.form.over)
  T.WearForm() if T.sync then T.sync.ShareForm() end
end
StaticPopupDialogs["OWOTAILS_OVER"] = {text = "Do you want to stay a worgen when you shapeshift?\n\nIt only changes how you look, for you and your guild. You can change this on the Race tab of /tails.", button1 = "Yes", button2 = "No", timeout = 0, whileDead = 1, hideOnEscape = 1,
  OnAccept = function() T.SetOver(true) end, OnCancel = function() T.SetOver(false) end}
T.asker = CreateFrame("Frame")
T.asker:SetScript("OnEvent", function() this:UnregisterEvent("PLAYER_REGEN_ENABLED") T.AskOver() end)
function T.AskOver()
  if not T.shifter or T.shown or (T.form.wolf == 0 and T.form.shift == 0) or (OwOTailLoad(T.Key() .. ".over") or "") ~= "" then return end
  if UnitAffectingCombat("player") then return T.asker:RegisterEvent("PLAYER_REGEN_ENABLED") end
  StaticPopup_Show("OWOTAILS_OVER")
end
-- Running Wild, as the DLL and the others hear it: 1 instead of a mount, 2 without one too ("/worgen runwild force"), which lasts until it is typed
-- again or you log out, 3 also when faster than a normal run.
function T.Wild() return T.force and 2 or T.form.wild == 2 and 3 or T.form.wild or 0 end
function T.OldWorgen()
  local _, able = OwOTailWild(UnitName("player"))
  if T.Wild() > 0 and able == 0 and T.form.coat == T.cata then DEFAULT_CHAT_FRAME:AddMessage("OwO Tails: for Running Wild the Cataclysm worgen has to be installed once more, with OwO Craft or OwOTails-Worgen.exe. Until then you see your mount.", .82, .55, .9) return true end
end
function T.RunWild(how)
  if how == "force" then T.force = not T.force
  elseif how == "fast" then T.form.wild, T.force = T.Wild() == 3 and 0 or 2, nil
  else T.form.wild, T.force = T.Wild() == 0 and 1 or 0, nil end
  OwOTailSave(T.Key() .. ".wild", T.form.wild)      -- also when it is the same: so the others hear at the next login that the forced one is over
  T.WearForm() if T.sync then T.sync.ShareForm() end
  if T.OldWorgen() then return end
  DEFAULT_CHAT_FRAME:AddMessage("OwO Tails: " .. (T.force and "running wild all the time, also without a mount. /worgen runwild force again stops it."
    or T.form.wild == 2 and "Running Wild is on: as a worgen you run on all fours on your mount, and whenever you are clearly faster than a normal run (above 110%)."
    or T.form.wild == 1 and "Running Wild is on: as a worgen you run on all fours instead of sitting on your mount." or "Running Wild is off.")
    .. (T.force and T.form.wolf == 0 and " You see it while you are a worgen: /worgen." or ""), .82, .55, .9)
end
-- On the Race tab the character is one right away; on the others you see what you are changing, as yourself.
function T.IsWolf() return T.tab == 6 or T.tab == 7 and not T.IsOwn() or T.tab == 5 and (T.form.wolf == 1 or T.peek) end      -- peek: a look at the one you only are in combat
function T.WearForm(quiet)
  local o, me = T.form, UnitName("player")
  local coat = T.shown and T.tab >= 6 and T.cata or o.coat
  OwOTailSkin(me, T.SkinCode(), T.shown and 1 or 0) if T.tauren then OwOTailHide(me, T.HideCode()) end
  OwOTailOver(me, (T.shown and T.tab >= 5 or o.over == 1) and 1 or 0)
  OwOTailWild(me, T.Wild()) OwOTailWorgenEars(me, T.EarsCode()) OwOTailHead(me, T.HeadNow())
  if T.shown then OwOTailForm(me, coat + 1, o.wolftail, T.IsWolf() and 1 or 0, 0, 1, T.PickCode()) else OwOTailForm(me, o.coat + 1, o.wolftail, o.wolf, o.shift, quiet and 1 or 0, T.PickCode()) end
end
function T.SaveForm()
  local o = T.form
  local c = o.wolf .. ":" .. o.coat .. ":" .. o.wolftail .. ":" .. o.shift .. (T.PickCode() ~= "0.0.0.0.0" and ":" .. T.PickCode() or "")
  if c ~= (OwOTailLoad(T.Key() .. ".worgen") or "0:" .. (T.cata or 0) .. ":0:0") then OwOTailSave(T.Key() .. ".worgen", c) if T.sync then T.sync.ShareForm() end end
end
SLASH_OWOWORGEN1 = "/worgen"
SlashCmdList["OWOWORGEN"] = function(m)
  m = string.lower(m or "")
  if T.shown then T.Close() end
  local _, _, wild = string.find(m, "^runwild%s*(.-)%s*$") if not wild then _, _, wild = string.find(m, "^running wild%s*(.-)%s*$") end
  if wild == "" or wild == "force" or wild == "fast" then return T.RunWild(wild) end
  local coat
  for i, n in ipairs(T.coats) do if (m == string.lower(n) or m .. " (northrend)" == string.lower(n)) and T.HasCoat(i - 1) then coat = i - 1 end end
  if m ~= "" and not coat then return DEFAULT_CHAT_FRAME:AddMessage("OwO Tails: /worgen turns you into a worgen and back. /worgen black, brown, grey, red or white picks the fur. /worgen runwild lets you run on all fours instead of mounting, /worgen runwild fast also when you are fast, such as with Sprint, /worgen runwild force always. More on the Worgen tab of /tails.", .82, .55, .9) end
  T.form.wolf, T.form.coat = (coat or T.form.wolf == 0) and 1 or 0, coat or T.form.coat
  T.SaveForm() T.WearForm() T.AskOver()
end

-- ------------------------------------------------------------------------------------------------ editing
-- No tail is a look with the tail switched off (when = 2), so ears and collar stay. Without those there is nothing to show at all: "0".
function T.Off() return T.look.when == 2 and T.look.ear == 0 and T.look.collar == 0 end
function T.NoTail(f, p, w, h, kind)
  local b = T.Button(p, "No tail", w, h, kind, function()
    local l = T.look
    if l.when == 2 then l.when = T.before or 0 T.before = nil else T.before = l.when l.when = 2 end
    T.Changed()
  end)
  T.Tip(b, "No tail", "Takes the tail away, or brings it back. Your ears and collar stay.")
  f.none = b
  return b
end
function T.Changed(auto)   -- the look was edited; the DLL hears about it at most ten times a second
  T.look.own = auto and 0 or 1
  T.Remix()
  T.off = T.Off()
  T.dirty = true
  T.Refresh()
end
function T.Push()
  T.dirty = false
  local f = T.shown
  if not f then return end
  local code = T.off and "0" or T.Encode(T.look)
  OwOTail("player", code)
  if T.IsWolf() then code = OwOTailLook("player") end      -- the tail for that form
  OwOTailFrame(f.model, code, T.poses[T.pose][3])
end
function T.Refresh()
  local f = T.shown
  if not f then return end
  local p = T.look.when ~= 2 and T.PresetOf(T.Encode(T.look))
  for i = 1, table.getn(f.rows) do local r = f.rows[i] r.Refresh() if (T.options[i].tab or 1) == T.tab and T.Offered(T.options[i]) then r:Show() else r:Hide() end end
  if T.tab >= 5 and f.put then      -- lines that aren't offered leave no gap
    local up, n = {}, 0
    for i = 1, table.getn(f.rows) do if (T.options[i].tab or 1) == T.tab and T.Offered(T.options[i]) then table.insert(up, f.rows[i]) end end
    n = table.getn(up) for i = 1, n do f.put(up[i], i * math.min(1, 12 / n)) end
  end
  for i = 1, table.getn(T.tabs) do if i == T.tab then f.tabs[i]:LockHighlight() else f.tabs[i]:UnlockHighlight() end end
  T.Label(f.none, T.look.when == 2 and "Show tail" or "No tail")
  T.Label(f.poseButton, "Pose: " .. T.poses[T.pose][1])
  for i = 1, table.getn(f.icons) do
    local b = f.icons[i]
    if p and b.preset == p then b.glow:Show() else b.glow:Hide() end
  end
  if f.title then f.title:SetText(T.look.when == 2 and "No tail" or p and p.name or "Your own design") end
  if f.text then f.text:SetText(T.off and "Nothing to see here. Pick a species to get a tail." or T.look.when == 2 and "Just the extras. Pick a species to get a tail." or p and p.text or "One of a kind.") end
  if f.portrait then
    if p then f.portrait:SetTexture(p.icon) f.lastIcon = p.icon elseif f.lastIcon then f.portrait:SetTexture(f.lastIcon) end
  end
  for i = 1, table.getn(f.poses) do
    if i == T.pose then f.poses[i]:LockHighlight() else f.poses[i]:UnlockHighlight() end
  end
end
function T.Keep(old, new)   -- another tail, but the same habits and ears
  if not old then return end
  for _, k in ipairs({"rest", "beast", "wag", "voice", "ear", "mark", "bare", "eown", "collar", "bell", "ring", "tag", "words", "font", "ink", "sounds"}) do new[k] = old[k] end
  for i = 8, 19 do new.slide[i] = old.slide[i] end
  for i = 4, 9 do new.color[i] = old.color[i] end
  new.own = 1
end
function T.Use(code)   -- a species
  local old, new = T.look, T.Decode(code)
  if not new then return end      -- never without a look: the menu needs one
  T.look = new
  T.Keep(old, new)
  if string.len(code) >= 46 then local l = T.Decode(code) T.look.ear, T.look.mark, T.look.bare, T.look.eown = l.ear, l.mark, l.bare, l.eown for i = 7, 9 do T.look.color[i] = l.color[i] end for i = 8, 13 do T.look.slide[i] = l.slide[i] end
    if l.collar > 0 then for _, k in ipairs({"collar", "bell", "ring", "tag", "words", "font", "ink"}) do T.look[k] = l[k] end for i = 14, 18 do T.look.slide[i] = l.slide[i] end for i = 4, 6 do T.look.color[i] = l.color[i] end end end   -- a set with ears
  T.Changed()
end
function T.Step(opt, d)
  local kind, key, l = opt[1], opt[2], T.look
  if (opt.tab or 1) >= 6 then
    local o = T.form
    if kind == "slide" then return T.Slid(opt, T.Slides(opt)[key] + d * 13) end
    if kind == "skincolor" then
      local at, n = d > 0 and 0 or 1, table.getn(T.palette)
      for i = 1, n do if T.palette[i] == o.hues[key] then at = i end end
      o.hues[key] = T.palette[math.mod(at - 1 + d + n, n) + 1]
    elseif kind == "parts" then local n = table.getn(T[key .. "s"]) return T.SetPart(math.mod(T[key] - 1 + d + n, n) + 1, key)
    elseif key == "whose" then T.SetOwn(not T.IsOwn()) T.SetPose(T.pose) T.skinat, T.skinend = GetTime() + .1, GetTime() + 6 return
    elseif key ~= "skinkind" and key ~= "skin" then
      local n = table.getn(T[key .. "s"])
      o[key] = math.mod(o[key] + d + n, n)
      if key == "wearfur" and o.earnew and o.wearfur > 0 then o.earnew = nil if o.pattern then o.hues[22], o.hues[24] = o.hues[1], o.hues[3] end end      -- they start in the colours of the fur
      if key == "wfur" then T.PickLists() end
      if key == "free" and o.free == 0 then local r = T.SkinOf().lock o.ramp = {r[1], r[2]} end
    elseif key == "skinkind" then o.skinkind = math.mod(o.skinkind + d + table.getn(T.skinkinds), table.getn(T.skinkinds)) T.SkinList() T.SetSkin(T.skinids[1])
    else T.SetSkin(T.skinids[math.mod(o.skin + d + table.getn(T.skins), table.getn(T.skins))]) end
    return T.SkinChanged()
  end
  if opt.tab == 5 then
    if kind == "eras" then return T.SetEra(math.mod(T.Era() - 1 + d + table.getn(T.eras), table.getn(T.eras)) + 1) end
    local list, o = T[key .. "s"], T.form
    local n = table.getn(list)
    if key == "coat" then      -- round the furs of this kind
      list = T.eras[T.Era()][2] n = table.getn(list)
      for i = 1, n do if list[i] == o.coat then o.coat = list[math.mod(i - 1 + d + n, n) + 1] break end end
    else o[key] = math.mod(o[key] + d + n, n) end
    if key == "wfur" then T.PickLists() end
    if key == "wild" then return T.Changed() end
    if key == "wolf" then T.peek = nil elseif key == "shift" then T.peek = o.shift == 1 elseif o.shift == 1 then T.peek = true else o.wolf = 1 end
    return T.SetPose(T.pose)
  end
  if not opt.tab and kind ~= "color" and l.when == 2 then l.when = 0 end      -- working on the tail shows it again
  if key == "own" then   -- back to the automatic one, or keep what is there
    if l.own == 0 then return T.Changed() end
    local code = T.Default()
    if not code then return UIErrorsFrame:AddMessage("Automatic tails are for members of " .. OwOTailGuild() .. ".", 1, .1, .1) end
    T.look = T.Decode(code) or T.look
    return T.Changed(true)
  elseif kind == "choice" then
    local list = T[key .. "s"]
    repeat l[key] = math.mod(l[key] + d + table.getn(list), table.getn(list)) until list[l[key] + 1]
    if key == "eown" and l.eown == 1 and not l.color[7] then for i = 1, 3 do l.color[6 + i] = l.color[i] end end      -- they start as they were
    if key == "bell" and l.bell > 0 and l.ring > 0 then l.ring = l.bell == 2 and 3 or l.ring == 3 and 1 or l.ring end      -- each starts with the sound it should have
    if key == "ring" and l.ring > 0 and l.bell == 0 then l.bell = l.ring == 3 and 2 or 1 end
    if (key == "ring" or key == "bell") and l[key] > 0 and l.ring > 0 then T.Hear(5 + l.ring) end
    if (key == "bell" or key == "tag" or key == "ring") and l[key] > 0 and l.collar == 0 then l.collar = 1 end      -- they need something to hang on
    if key == "voice" and (l.voice == 1 or l.voice == 2) and T.Get("voices") == 1 then T.Hear(l.voice == 1 and 1 or 4) end
    if key == "wag" and T.shown then OwOTailWag(T.shown.model, l.wag < 3 and "wag" or "none", 3, .8) end
  elseif kind == "text" then if key == "sounds" then return T.Sounds() end return T.Words()
  elseif kind == "color" then
    key = T.Hue(key) local at = d > 0 and 0 or 1
    for i = 1, table.getn(T.palette) do if T.palette[i] == l.color[key] then at = i end end
    l.color[key] = T.palette[math.mod(at - 1 + d + table.getn(T.palette), table.getn(T.palette)) + 1]
  else
    l.slide[key] = math.max(0, math.min(255, l.slide[key] + d * 13))
  end
  T.Changed()
end
-- The list of all choices of a line, for a click on its middle. The arrows go one on or back.
function T.Choices(opt)      -- names, how many steps away each is, and which is chosen now
  local key, names, steps = opt[2], {}, {}
  local now = ((opt.tab or 1) >= 5 and T.form or T.look)[key]
  if key == "coat" then
    local list, at = T.eras[T.Era()][2], 1 for i, c in ipairs(list) do if c == now then at = i end end
    for i, c in ipairs(list) do table.insert(names, T.coats[c + 1]) table.insert(steps, i - at) end
  else
    local list = T[key .. "s"] for i = 1, table.getn(list) do if list[i] then table.insert(names, list[i]) table.insert(steps, i - 1 - now) end end
  end
  return names, steps
end
function T.Drop(opt, anchor)
  local f = T.dropbox
  if not f then
    f = CreateFrame("Frame", "OwOTailsDrop", UIParent) T.dropbox = f f.b = {}
    f:SetBackdrop({bgFile = "Interface\\Tooltips\\UI-Tooltip-Background", edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border", tile = true, tileSize = 16, edgeSize = 14, insets = {left = 4, right = 4, top = 4, bottom = 4}})
    f:SetBackdropColor(.05, .05, .07, 1) f:SetBackdropBorderColor(.6, .5, .3) f:EnableMouse(true) local g = f:CreateTexture(nil, "BORDER") g:SetTexture(.05, .05, .07, 1) g:SetPoint("TOPLEFT", f, "TOPLEFT", 4, -4) g:SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -4, 4)
    f.off = CreateFrame("Button", nil, UIParent) f.off:SetAllPoints(UIParent) f.off:RegisterForClicks("LeftButtonUp", "RightButtonUp") f.off:SetScript("OnClick", function() f:Hide() end) f.off:Hide()      -- a click beside it closes it
    f:SetScript("OnHide", function() f.off:Hide() f.opt = nil end)
  end
  if f:IsVisible() and f.opt == opt then return f:Hide() end
  local names, steps = T.Choices(opt)
  local n, w = table.getn(names), 90
  f:SetParent(T.shown) f.off:SetParent(T.shown) f:SetFrameStrata("FULLSCREEN_DIALOG") f.off:SetFrameStrata("FULLSCREEN_DIALOG") f.off:SetFrameLevel(20) f:SetFrameLevel(24)
  for i = 1, n do
    local b = f.b[i]
    if not b then
      b = CreateFrame("Button", nil, f) f.b[i] = b b:SetHeight(17) b.text = T.Text(b, "GameFontHighlightSmall") b.text:SetPoint("LEFT", b, "LEFT", 6, 0)
      local g = b:CreateTexture(nil, "HIGHLIGHT") g:SetTexture("Interface\\QuestFrame\\UI-QuestTitleHighlight") g:SetBlendMode("ADD") g:SetAllPoints(b)
    end
    b:SetFrameLevel(26) b.text:SetText(names[i]) if steps[i] == 0 then b.text:SetTextColor(1, .82, 0) else b.text:SetTextColor(1, 1, 1) end
    local step = steps[i] b:SetScript("OnClick", function() PlaySound("igMainMenuOptionCheckBoxOn") f:Hide() if step ~= 0 then T.Step(opt, step) end end)
    w = math.max(w, b.text:GetStringWidth() + 16) b:Show()
  end
  for i = n + 1, table.getn(f.b) do f.b[i]:Hide() end
  local cols = math.ceil(n / 15) local rows = math.ceil(n / cols)
  for i = 1, n do local c = math.floor((i - 1) / rows) f.b[i]:SetWidth(w) f.b[i]:ClearAllPoints() f.b[i]:SetPoint("TOPLEFT", f, "TOPLEFT", 6 + c * w, -6 - (i - 1 - c * rows) * 17) end
  local fw, fh = cols * w + 12, rows * 17 + 12 f:SetWidth(fw) f:SetHeight(fh)
  -- under the line, or wherever on the screen there is room
  local k, sw = anchor:GetEffectiveScale() / f:GetEffectiveScale(), UIParent:GetWidth() * UIParent:GetEffectiveScale() / f:GetEffectiveScale()
  local x, y = (anchor:GetLeft() + anchor:GetRight()) / 2 * k - fw / 2, anchor:GetBottom() * k - 1
  if y - fh < 4 then local up = anchor:GetTop() * k + 1 + fh y = up < UIParent:GetHeight() * UIParent:GetEffectiveScale() / f:GetEffectiveScale() - 4 and up or fh + 4 end
  f:ClearAllPoints() f:SetPoint("TOPLEFT", UIParent, "BOTTOMLEFT", math.max(4, math.min(sw - fw - 4, x)), y)
  f.opt = opt f.off:Show() f:Show()
end
-- What Randomize can change, and so has a padlock. It never touches the rest: whether there is a tail, when you turn, your sounds, what the collar says.
T.random = {rest = 1, beast = 1, wag = 1, voice = 1, wolf = 1, wolftail = 1, coat = 1, chead = 1}      -- of the Habits and Race tabs only these
function T.Lockable(opt)
  local kind, tab = opt[1], opt.tab or 1
  if kind ~= "choice" and kind ~= "color" and kind ~= "slide" and kind ~= "skincolor" then return false end
  if tab == 4 or tab == 5 then return T.random[opt[2]] == 1 end
  return opt[2] ~= "whose" and opt[2] ~= "free"
end
function T.LockKey(opt) return opt[1] .. opt[2] .. (opt[1] == "slide" and (opt.tab or 1) >= 6 and "t" .. opt.tab or "") end      -- the sliders of Face and Skin have numbers of their own
function T.Free(opt) return T.Lockable(opt) and not T.locks[T.LockKey(opt)] and T.Offered(opt) and true or false end
T.first = {ear = 1, collar = 1, ring = 1, wfur = 1, wface = 1, wmane = 1, wbeard = 1, wear = 1, bottom = 1, top = 1}      -- not "None" or "Like me", as nothing would seem to happen
T.seldom = {glow = .6, pnose = .5, pshadow = .5, pliner = .5, pbrow = .5, plip = .6, pcheek = .6, pmark = .6, wearfur = .4, claws = .4}      -- how often there is none of it: all the makeup at once is a clown
T.spans = {slide8 = {90, 190}, slide14 = {100, 156}, slide15 = {40, 220}, slide16 = {80, 220}, slide17 = {60, 240}, slide18 = {112, 160}, slide1t7 = {0, 255}, slide2t7 = {40, 200}}      -- the others from 70 to 186
T.earthy = {16777215, 15920872, 15125936, 14263194, 13551806, 11842238, 9209984, 5591903, 3420210, 1841694, 3810328, 7029800, 10115634, 13138483, 13131818, 14721120, 15782016, 11809322}      -- for the lore-friendly furs: those of the palette that skins.h calls natural
function T.AnyOf(list) return list[math.random(table.getn(list))] end
function T.RandomTail()
  local p = T.AnyOf(OwOTailsPresets)
  local l = T.Decode(p.code)
  T.Keep(T.look, l)
  repeat l.pattern = math.random(0, table.getn(T.patterns) - 1) until T.patterns[l.pattern + 1]
  for i = 1, 3 do l.color[i] = T.AnyOf(T.palette) end
  l.slide[1], l.slide[2], l.slide[7] = math.random(80, 170), math.random(90, 180), math.random(60, 220)
  T.Held(T.look, l)
  T.look = l
  T.Changed()
end
function T.RandomSkin(kinds)      -- another pattern, of any category or the one there is; locked colours stay
  local o, hues, ramp, names = T.form, {}, {T.form.ramp[1], T.form.ramp[2]}, {}
  for i = 1, 6 do hues[i] = o.hues[i] end
  for i, s in ipairs(T.SkinAll()) do if (kinds or s[2] == o.skinkind + 1) and not (T.IsOwn() and T.cow and math.mod(i, 2) == 0) and not (s[6] and T.hasbeard) then names[s[2]] = names[s[2]] or {} table.insert(names[s[2]], i - 1) end end
  local all = {} for _, list in pairs(names) do table.insert(all, list) end
  if not all[1] then return end
  T.SetSkin(T.AnyOf(T.AnyOf(all)), true)
  for _, opt in ipairs(T.options) do if opt.tab == 7 and T.locks[T.LockKey(opt)] then if opt.part then o.hues[opt[2]] = hues[opt[2]] elseif opt.ramp and o.ramp[opt[2]] ~= ramp[opt[2]] then o.ramp[opt[2]] = ramp[opt[2]] o.free = 1 end end end
end
-- Only the lines there are to see on this tab, from top to bottom: what a line offers can depend on the ones above it.
function T.Random()
  if T.tab == 1 then return T.RandomTail() end
  local tab, l, o, kinds = T.tab, T.look, T.form, false
  for _, opt in ipairs(T.options) do
    local kind, key = opt[1], opt[2]
    if opt.tab == tab and T.Free(opt) and not (tab == 3 and key ~= "collar" and l.collar == 0) then
      if key == "skinkind" then kinds = true
      elseif key == "skin" then T.RandomSkin(kinds or T.IsOwn())
      elseif key == "wolf" then o.wolf = 1
      elseif key == "coat" then o.coat = T.AnyOf(T.eras[T.Era()][2])
      elseif key == "ring" then if l.bell > 0 then l.ring = l.bell == 2 and 3 or math.random(2) end
      elseif kind == "choice" then
        local list, to, some = T[key .. "s"], tab >= 5 and o or l, {}
        for i = (T.first[key] or 0) + 1, table.getn(list) do if list[i] and not (key == "voice" and i == 4) then table.insert(some, i - 1) end end      -- Quiet is for who asks for it
        to[key] = math.random() < (T.seldom[key] or 0) and 0 or T.AnyOf(some) or 0
        if to[key] == 4 and key == "collar" then l.collar = T.AnyOf(some) end      -- the cone now and then
        if key == "eown" and l.eown == 1 and not l.color[7] then for i = 1, 3 do l.color[6 + i] = l.color[i] end end
        if key == "wearfur" and o.wearfur > 0 then o.earnew = nil end
        if key == "wfur" then T.PickLists() end
      elseif kind == "color" then if key < 7 or l.eown == 1 then l.color[key] = T.AnyOf(T.palette) end      -- otherwise they are the tail's
      elseif kind == "skincolor" then o.hues[key] = T.AnyOf(tab == 7 and key < 7 and not T.IsOwn() and o.skinkind == 1 and T.earthy or T.palette)
      else local span = T.spans[T.LockKey(opt)] or {70, 186} T.Slides(opt)[key] = math.random(span[1], span[2]) end
    end
  end
  if tab < 5 then return T.Changed() end
  if tab == 5 then if o.wolf == 1 then T.peek = nil else T.peek = o.shift == 1 end return T.SetPose(T.pose) end
  if tab == 6 and T.fpart == 4 then T.EarsChanged() end
  T.SkinChanged()
end
-- The same tail in the character's own colours.
function T.Match()
  if T.tab == 2 and T.look.eown == 1 then      -- the ears alone; fur, whatever the tail is
    local l = T.Decode(T.Encode(T.look)) l.shape = 2
    local code = OwOTailAuto("player", T.Encode(l)) l = code and T.Decode(code)
    if not l then return UIErrorsFrame:AddMessage("Can't tell the colours of this body.", 1, .1, .1) end
    for i = 1, 3 do if not T.locks["color" .. 6 + i] then T.look.color[6 + i] = l.color[i] end end
    return T.Changed()
  end
  local code = OwOTailAuto("player", T.Encode(T.look))
  if not code then return UIErrorsFrame:AddMessage("Can't tell the colours of this body.", 1, .1, .1) end
  local l = T.Decode(code)
  T.Held(T.look, l)
  T.look = l
  T.Changed()
end
-- The kind of tail and markings that suit the race and class, in the colours there are now.
function T.MatchShape()
  local code = OwOTailAuto("player")
  if not code then return UIErrorsFrame:AddMessage("Can't tell what suits this body.", 1, .1, .1) end
  local a, l = T.Decode(code), T.Decode(T.Encode(T.look))
  l.shape, l.pattern = a.shape, a.pattern
  if l.when == 2 then l.when = 0 end
  for i = 1, 7 do l.slide[i] = a.slide[i] end
  T.Held(T.look, l)
  T.look = l
  T.Changed()
end
-- Locks: what Randomize and the match buttons leave alone.
T.locks = {}
for k in string.gfind(OwOTailLoad("locks") or "", "[^,]+") do T.locks[k] = true end
function T.Lock(opt)
  local k, all = T.LockKey(opt), ""
  T.locks[k] = not T.locks[k] or nil
  for name in pairs(T.locks) do all = all .. name .. "," end
  OwOTailSave("locks", all)
  T.Refresh()
end
function T.Held(old, new)
  for _, opt in ipairs(T.options) do
    if not opt.tab and T.locks[opt[1] .. opt[2]] then
      local from, to = old, new
      if opt[1] ~= "choice" then from, to = old[opt[1]], new[opt[1]] end
      to[opt[2]] = from[opt[2]]
    end
  end
end
-- A little box with the tail's code: copy it, or paste somebody else's.
function T.Words() T.Code(true) end      -- the same box, for what the collar's plate says; / starts a new line
function T.Code(words, code)      -- code: a whole look instead of the tail, "" to paste one
  local b = T.codebox
  if not b then
    b = CreateFrame("Frame", "OwOTailsCode", UIParent)
    T.codebox = b
    b:SetWidth(470) b:SetHeight(128) b:EnableMouse(true)
    b:SetBackdrop({bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background", edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border", tile = true, tileSize = 32, edgeSize = 32, insets = {left = 11, right = 12, top = 12, bottom = 11}})
    local bg = T.Tex(b, "BORDER", {.04, .04, .05, .85}) bg:SetPoint("TOPLEFT", b, "TOPLEFT", 11, -11) bg:SetPoint("BOTTOMRIGHT", b, "BOTTOMRIGHT", -11, 11)
    b.text = T.Text(b, "GameFontHighlight") b.text:SetPoint("TOP", b, "TOP", 0, -20)
    local e = CreateFrame("EditBox", nil, b)
    b.edit = e
    e:SetWidth(410) e:SetHeight(24) e:SetPoint("TOP", b, "TOP", 0, -46)
    e:SetFontObject(ChatFontNormal) e:SetAutoFocus(false) e:SetMaxLetters(1500)
    local back = T.Tex(b, "ARTWORK", {.25, .22, .16, .9}) back:SetPoint("TOPLEFT", e, "TOPLEFT", -6, 0) back:SetPoint("BOTTOMRIGHT", e, "BOTTOMRIGHT", 6, 0)
    e:SetScript("OnEscapePressed", function() b:Hide() end)
    e:SetScript("OnEnterPressed", function() T.UseCode(b.edit:GetText()) end)
    b.ok = T.Button(b, "Use this code", 120, 22, "panel", function() T.UseCode(b.edit:GetText()) end) b.ok:SetPoint("BOTTOMRIGHT", b, "BOTTOM", -4, 18)
    b.no = T.Button(b, "Close", 120, 22, "panel", function() b:Hide() end) b.no:SetPoint("BOTTOMLEFT", b, "BOTTOM", 4, 18)
  end
  if words and not b.picks then b.picks = {T.Pick(b, "Font", "font", -112), T.Pick(b, "Finish", "ink", 112)} end
  b.words = words
  for _, p in ipairs(b.picks or {}) do p.list:Hide() if words then p:Show() p.Refresh() else p:Hide() end end
  b:SetHeight(words and 158 or 128)
  T.Label(b.ok, words and "Done" or "Use this code") b.edit:SetMaxLetters(words and 24 or 1500)
  local f = T.shown
  b:SetParent(f) b:ClearAllPoints() b:SetPoint(words and "BOTTOM" or "CENTER", words and UIParent or f, words and "BOTTOM" or "CENTER", 0, words and 24 or 0)      -- the collar stays in sight
  b:SetFrameStrata("FULLSCREEN_DIALOG") b:SetFrameLevel(20) for _, c in ipairs({b.edit, b.ok, b.no}) do c:SetFrameStrata("FULLSCREEN_DIALOG") c:SetFrameLevel(24) end
  for _, p in ipairs(b.picks or {}) do p:SetFrameStrata("FULLSCREEN_DIALOG") p:SetFrameLevel(24) p.list:SetFrameStrata("FULLSCREEN_DIALOG") p.list:SetFrameLevel(30) for _, c in ipairs(p.items) do c:SetFrameStrata("FULLSCREEN_DIALOG") c:SetFrameLevel(32) end end
  b.text:SetText(words and "Up to 24 letters. A / starts a new line. Empty: your name." or code == "" and "Ctrl+V pastes a friend's look." or code and "Ctrl+C copies the whole look." or "Ctrl+C copies your tail. Ctrl+V pastes a friend's.") b.text:SetTextColor(1, 1, 1)
  b:Show()
  b.edit:SetText(words and string.gsub(T.look.words, "\n", "/") or code or T.Encode(T.look))
  b.edit:SetFocus() b.edit:HighlightText()
  -- The client draws nothing for text set before the box has been laid out, and skips text it already had: so clear it
  -- in one frame and fill it again in a later one.
  local t, n = b.edit:GetText(), 0
  b:SetScript("OnUpdate", function()
    n = n + 1
    if n == 2 then this.edit:SetText("") end
    if n < 4 then return end
    this:SetScript("OnUpdate", nil)
    this.edit:SetText(t) this.edit:HighlightText()
  end)
end
-- The sounds the character makes: every kind has a list to tick them in, and a speaker beside every sound to hear it first.
function T.Speaker(p, click)
  local b = CreateFrame("Button", nil, p)
  b:SetWidth(20) b:SetHeight(20)
  T.Tex(b, "ARTWORK", "Interface\\AddOns\\OwOTails\\icons\\Speaker", 18, 18):SetPoint("CENTER", b, "CENTER", 0, 0)
  b:SetHighlightTexture("Interface\\Buttons\\UI-Common-MouseHilight")
  b:SetScript("OnClick", click)
  b:SetScript("OnEnter", function() GameTooltip:SetOwner(this, "ANCHOR_RIGHT") GameTooltip:SetText("Listen (only you hear it)") GameTooltip:Show() end)
  b:SetScript("OnLeave", function() GameTooltip:Hide() end)
  return b
end
function T.Sounds()
  local b = T.soundbox
  if b and b:IsShown() then return b:Hide() end
  if not b then
    b = CreateFrame("Frame", "OwOTailsSounds", UIParent)
    T.soundbox, b.kinds, b.rows, b.open = b, {}, {}, {}
    b:SetWidth(330) b:SetHeight(354) b:EnableMouse(true)
    b:SetBackdrop({bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background", edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border", tile = true, tileSize = 32, edgeSize = 32, insets = {left = 11, right = 12, top = 12, bottom = 11}})
    local bg = T.Tex(b, "BORDER", {.04, .04, .05, .9}) bg:SetPoint("TOPLEFT", b, "TOPLEFT", 11, -11) bg:SetPoint("BOTTOMRIGHT", b, "BOTTOMRIGHT", -11, 11)
    T.Text(b, "GameFontNormal", "Sounds"):SetPoint("TOP", b, "TOP", 0, -20)
    T.Text(b, "GameFontNormal", "Collar bells"):SetPoint("TOP", b, "TOP", 0, -188)
    for i, name in ipairs(T.kindnames) do
      local k, r, y = i, {}, -16 - i * 28 - (i > 5 and 24 or 0)
      b.kinds[i] = r
      T.Text(b, "GameFontHighlight", name):SetPoint("TOPLEFT", b, "TOPLEFT", 26, y - 5)
      r.pick = T.Button(b, "", 172, 22, "panel", function()
        PlaySound("igMainMenuOptionCheckBoxOn")
        if b.list:IsShown() and b.kind == k then b.list:Hide() b.Refresh() else b.Open(k) end
      end)
      r.pick:SetPoint("TOPLEFT", b, "TOPLEFT", 100, y)
      r.ear = T.Speaker(b, function() T.Hear(k) end) r.ear:SetPoint("LEFT", r.pick, "RIGHT", 8, 0)
    end
    local l = CreateFrame("Frame", nil, b)
    b.list = l
    l:SetWidth(262) l:SetPoint("LEFT", b, "RIGHT", -6, 0) l:EnableMouse(true) l:SetBackdrop({bgFile = "Interface\\Tooltips\\UI-Tooltip-Background", edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border", tile = true, tileSize = 16, edgeSize = 16, insets = {left = 4, right = 4, top = 4, bottom = 4}}) l:SetBackdropColor(.05, .05, .08, 1)
    local solid = T.Tex(l, "BORDER", {.05, .05, .08, 1}) solid:SetPoint("TOPLEFT", l, "TOPLEFT", 4, -4) solid:SetPoint("BOTTOMRIGHT", l, "BOTTOMRIGHT", -4, 4)
    local function lift(f, n) f:SetFrameStrata("FULLSCREEN_DIALOG") f:SetFrameLevel(n) end
    function b.Row(i)
      local r = b.rows[i]
      if r then return r end
      r = CreateFrame("Frame", nil, l)
      b.rows[i] = r
      r:SetWidth(246) r:SetHeight(20) r:SetPoint("TOPLEFT", l, "TOPLEFT", 8, 12 - i * 20)
      r.head = T.Text(r, "GameFontNormalSmall") r.head:SetPoint("LEFT", r, "LEFT", 4, -2)
      r.fold = CreateFrame("Button", nil, r) r.fold:SetWidth(18) r.fold:SetHeight(18) r.fold:SetPoint("LEFT", r, "LEFT", 0, 0)
      r.fold.arrow = T.Tex(r.fold, "ARTWORK", "Interface\\ChatFrame\\ChatFrameExpandArrow", 16, 16) r.fold.arrow:SetPoint("CENTER", r.fold, "CENTER", 0, 0)
      r.fold:SetHighlightTexture("Interface\\Buttons\\UI-Common-MouseHilight")
      r.fold:SetScript("OnClick", function() PlaySound("igMainMenuOptionCheckBoxOn") local id = b.kind .. r.sound.name .. r.sound.by b.open[id] = not b.open[id] b.Refresh() end)
      T.Tip(r.fold, "Variations", "Shows the variations of this sound, to choose which of them are used.")
      r.check = CreateFrame("CheckButton", nil, r, "UICheckButtonTemplate") r.check:SetWidth(22) r.check:SetHeight(22)
      r.check:SetScript("OnClick", function()
        PlaySound("igMainMenuOptionCheckBoxOn")
        if r.bit then T.Tick(b.kind, r.bit, not T.Ticked(b.kind, r.bit))
        else local all = r.on == table.getn(r.sound) for _, x in ipairs(r.sound) do T.Tick(b.kind, x, not all) end end
        T.Changed() b.Refresh()
      end)
      r.check:SetScript("OnEnter", function()
        local by = r.sound.by
        GameTooltip:SetOwner(this, "ANCHOR_RIGHT") GameTooltip:SetText(r.label:GetText(), 1, .82, 0)
        GameTooltip:AddLine(by == "" and "From the game's own files" or by == "-" and "Generated for this mod" or "Recorded by " .. by .. " (freesound.org)", 1, 1, 1, 1) GameTooltip:Show()
      end)
      r.check:SetScript("OnLeave", function() GameTooltip:Hide() end)
      r.label = T.Text(r, "GameFontHighlightSmall") r.label:SetPoint("LEFT", r.check, "RIGHT", 2, 0)
      r.ear = T.Speaker(r, function()      -- a sound with variations plays them in turn
        local s = r.sound
        if not r.bit then s.turn = math.mod(s.turn or 0, table.getn(s)) + 1 end
        OwOTailSound(T.voicekinds[b.kind], r.bit or s[s.turn])
      end)
      r.ear:SetPoint("RIGHT", r, "RIGHT", -2, 0)
      lift(r, 32) lift(r.fold, 34) lift(r.check, 34) lift(r.ear, 34)
      return r
    end
    -- One line of the list: a heading, a sound, or (bit) one of its variations.
    function b.Line(i, sound, bit, nth, head)
      local r, n, on = b.Row(i), sound and table.getn(sound) or 0, 0
      r.sound, r.bit = sound, bit
      T.Show(r.head, head) T.Show(r.check, sound) T.Show(r.label, sound) T.Show(r.ear, sound) T.Show(r.fold, sound and not bit and n > 1)
      r:Show()
      if head then r.head:SetText(head) return end
      for _, x in ipairs(sound) do if T.Ticked(b.kind, x) then on = on + 1 end end
      r.on = on
      r.check:ClearAllPoints() r.check:SetPoint("LEFT", r, "LEFT", bit and 40 or 20, 0) r.check:SetHitRectInsets(0, bit and -140 or -160, 0, 0)
      if bit then on, n = T.Ticked(b.kind, bit) and 1 or 0, 1 end
      r.check:SetCheckedTexture(on < n and "Interface\\Buttons\\UI-CheckBox-Check-Disabled" or "Interface\\Buttons\\UI-CheckBox-Check") r.check:SetChecked(on > 0 and 1 or nil)
      r.label:SetText(bit and (T.variations[sound.name] and T.variations[sound.name][nth] or "Variation " .. nth) or on > 0 and on < n and sound.name .. " (" .. on .. " of " .. n .. ")" or sound.name)
      if b.open[b.kind .. sound.name .. sound.by] then r.fold.arrow:SetTexCoord(0, 1, 1, 1, 0, 0, 1, 0) else r.fold.arrow:SetTexCoord(0, 1, 0, 1) end      -- pointing down, or right
    end
    function b.Refresh()
      for k, r in ipairs(b.kinds) do
        local n, last = 0, nil
        for _, s in ipairs(T.voicesof[k]) do for _, x in ipairs(s) do if T.Ticked(k, x) then n, last = n + 1, s.name break end end end
        r.pick:SetText(n == 0 and "None: silent" or n == 1 and last or n .. " sounds")
        if b.list:IsShown() and b.kind == k then r.pick:LockHighlight() else r.pick:UnlockHighlight() end
      end
      if not b.list:IsShown() then return end
      local i, by = 0, nil
      for _, s in ipairs(T.voicesof[b.kind]) do
        local kind = s.by == "" and "From the game" or s.by == "-" and "Generated" or "Recordings"
        if kind ~= by then by = kind i = i + 1 b.Line(i, nil, nil, nil, kind) end
        i = i + 1 b.Line(i, s)
        if table.getn(s) > 1 and b.open[b.kind .. s.name .. s.by] then for nth, x in ipairs(s) do i = i + 1 b.Line(i, s, x, nth) end end
      end
      b.list:SetHeight(i * 20 + 18)
      for j = i + 1, table.getn(b.rows) do b.rows[j]:Hide() end
    end
    function b.Open(k) b.kind = k b.list:Show() b.Refresh() end
    b.no = T.Button(b, "Done", 120, 22, "panel", function() b:Hide() end) b.no:SetPoint("BOTTOM", b, "BOTTOM", -66, 18)
    b.credits = T.Button(b, "Credits", 120, 22, "panel", function() T.Credits() end) b.credits:SetPoint("BOTTOM", b, "BOTTOM", 66, 18)
    lift(l, 30) l:Hide()
    b.lift = lift
  end
  b:SetParent(T.shown) b:ClearAllPoints() b:SetPoint("CENTER", T.shown, "CENTER", 0, 0)
  b.lift(b, 20) b.lift(b.no, 24) b.lift(b.credits, 24) b.lift(b.list, 30)
  for _, r in ipairs(b.kinds) do b.lift(r.pick, 24) b.lift(r.ear, 24) end
  for _, r in ipairs(b.rows) do b.lift(r, 32) b.lift(r.fold, 34) b.lift(r.check, 34) b.lift(r.ear, 34) end
  b.list:Hide() b:Show() b.Refresh()
end
-- A button in that box that opens a list of T[key .. "s"]; what is picked shows right away, with the text typed so far.
function T.Pick(b, label, key, x)
  local p, names = T.Button(b, key == "font" and "" or label, 200, 22, "panel"), T[key .. "s"]
  -- fonts are written in themselves
  local function write(c, text, i)
    if key ~= "font" then return c:SetText(text) end
    if not c.own then c.own = T.Text(c, "GameFontNormal") c.own:SetPoint("CENTER", c, "CENTER", c == p and -8 or 0, 0) end
    if not c.own:SetFont(T.fontfiles[i], 13) then c.own:SetFont("Fonts\\FRIZQT__.TTF", 12) end
    c.own:SetText(text)
  end
  p:SetPoint("TOP", b, "TOP", x, -78)
  local mark = p:CreateTexture(nil, "OVERLAY") mark:SetTexture("Interface\\ChatFrame\\UI-ChatIcon-ScrollDown-Up") mark:SetWidth(20) mark:SetHeight(20) mark:SetPoint("RIGHT", p, "RIGHT", -4, 0)
  local l = CreateFrame("Frame", nil, b)
  p.list, p.items = l, {}
  l:SetWidth(200) l:SetHeight(table.getn(names) * 22 + 16) l:SetPoint("BOTTOM", p, "TOP", 0, 0) l:EnableMouse(true)
  l:SetBackdrop({bgFile = "Interface\\Tooltips\\UI-Tooltip-Background", edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border", tile = true, tileSize = 16, edgeSize = 16, insets = {left = 4, right = 4, top = 4, bottom = 4}})
  l:SetBackdropColor(.05, .05, .08, 1)
  local solid = T.Tex(l, "BORDER", {.05, .05, .08, 1}) solid:SetPoint("TOPLEFT", l, "TOPLEFT", 4, -4) solid:SetPoint("BOTTOMRIGHT", l, "BOTTOMRIGHT", -4, 4)
  for i, name in ipairs(names) do
    local n = i - 1
    p.items[i] = T.Button(l, "", 184, 22, "panel", function()
      PlaySound("igMainMenuOptionCheckBoxOn") l:Hide()
      T.look[key] = n
      T.SetWords(b.edit:GetText())
      p.Refresh()
    end)
    write(p.items[i], name, i)
    p.items[i]:SetPoint("TOP", l, "TOP", 0, -8 - n * 22)
  end
  p:SetScript("OnClick", function()
    local open = l:IsShown()
    for _, o in ipairs(b.picks) do o.list:Hide() end
    if not open then l:Show() end
  end)
  p.Refresh = function()
    write(p, label .. ": " .. names[T.look[key] + 1], T.look[key] + 1)
    for i, c in ipairs(p.items) do if i == T.look[key] + 1 then c:LockHighlight() else c:UnlockHighlight() end end
  end
  l:Hide()
  return p
end
function T.SetWords(s)
  local l = T.look
  l.words = string.sub(string.gsub(string.gsub(string.gsub(s or "", "[^ -~]", ""), "%s*/%s*", "\n"), "^%s*(.-)%s*$", "%1"), 1, 24)
  if l.collar == 0 then l.collar = 1 end
  if l.tag == 0 then l.tag = 1 end
  T.Changed()
end
function T.UseCode(s)
  if T.codebox and T.codebox.words then T.codebox:Hide() return T.SetWords(s) end
  local l = T.Decode((string.gsub(s or "", "%s", "")))
  local whole = not l and T.ReadLook(s)
  if whole then T.codebox:Hide() T.TakeLook(whole) if T.looksbox and T.looksbox:IsVisible() then T.LookPick() T.looksbox.name:SetText("") T.LooksSay("It's on. Give it a name and press Save to keep it.") end return end
  if not l then T.codebox.text:SetText("That isn't a tail code, or not one for this character.") T.codebox.text:SetTextColor(1, .3, .3) return end
  T.look = l
  T.codebox:Hide()
  T.Changed()
end
-- The two extra buttons, in each layout's own style.
function T.Extras(p, w, h, kind)
  local m, c, s = T.Button(p, "Match colours", w, h, kind, T.Match), T.Button(p, "Tail code", w, h, kind, function() T.Code() end), T.Button(p, "Match shape", w, h, kind, T.MatchShape)
  T.Tip(m, "Match colours", "Gives this tail the colours of your hair, or of your skin if the tail has no fur. The shape stays. On the Ears tab it does the ears, if they have their own colours.")
  T.Tip(s, "Match shape", "Picks the kind of tail and markings that suit your race and class. The colours stay.")
  T.Tip(c, "Tail code", "Copy your tail as a short text, or paste one. For the whole look, see Presets.")
  local l = T.Button(p, "Presets", w, h, kind, function() T.Looks() end)
  T.Tip(l, "Presets", "Keep whole looks under a name, tail, worgen, face and fur together, and put them on again with any of your characters.")
  return m, c, s, l
end
-- Opacity. Less than full lets through what lies under a colour: the main colour under markings, plain leather under a collar's. So it is mixed here, and
-- codes hold only the result. T.mixes remembers what it was mixed from, for as long as nothing else changed that colour: "h3" or "c2" -> {the pure colour, 0 to 1, the result}
T.mixes = {}
function T.Under(key, hues)
  local h, c = T.form.hues, T.look.color
  if hues then return ({7237746, h[1], h[1], h[1], h[1], h[1], 4863016, h[7], 4863016, h[9], 13144128, h[11], 15261904, 0, h[1], h[1], h[1], h[1], h[1], h[1], h[1], h[1], h[1], h[22], 2894370})[key] end      -- fur: grey; cloth: leather; glow: none
  if key == 1 then local d = T.Default() return d and d ~= "0" and T.Decode(d).color[1] or 8421504 end      -- the tail: the character's own colour
  return ({nil, c[1], c[1], 5914150, 12039091, 12039091, c[1], c[7], c[7]})[key]
end
function T.Blend(a, b, k)
  local v = 0 for _, d in ipairs({65536, 256, 1}) do local x, y = math.mod(math.floor(a / d), 256), math.mod(math.floor(b / d), 256) v = v * 256 + math.floor(x + (y - x) * k + .5) end return v
end
function T.Remix()      -- something changed: what lies under a mixed colour may be another one now
  for pass = 1, 3 do for id, m in pairs(T.mixes) do
    local hues, key = string.sub(id, 1, 1) == "h", tonumber(string.sub(id, 2)) local list = hues and T.form.hues or T.look.color
    if list[key] ~= m[3] then T.mixes[id] = nil else m[3] = T.Blend(T.Under(key, hues), m[1], m[2]) list[key] = m[3] end
  end end
end
function T.SaveMixes()
  local s = "" for id, m in pairs(T.mixes) do s = s .. string.format("%s:%06X:%d:%06X ", id, m[1], m[2] * 100 + .5, m[3]) end
  if s ~= (OwOTailLoad(T.Key() .. ".mixes") or "") then OwOTailSave(T.Key() .. ".mixes", s) end
end
function T.LoadMixes()
  T.mixes = {}
  for id, pure, k, is in string.gfind(T.Read(".mixes") or "", "([hc]%d+):(%x+):(%d+):(%x+)") do
    local key = tonumber(string.sub(id, 2)) local list = string.sub(id, 1, 1) == "h" and T.form.hues or T.look.color
    local r1, g1, b1 = T.RGB(list[key] or 0) local r2, g2, b2 = T.RGB(tonumber(is, 16))      -- a fur's code rounds its colours
    if list[key] and math.max(math.abs(r1 - r2), math.abs(g1 - g2), math.abs(b1 - b2)) < .02 then T.mixes[id] = {tonumber(pure, 16), math.min(tonumber(k), 100) / 100, list[key]} end
  end
end
function T.PickColor(key, hues)      -- hues: of the skin, instead of the look's
  local done = hues and T.SkinChanged or T.Changed
  if not hues then key = T.Hue(key) end
  local function list() return hues and T.form.hues or T.look.color end
  local paint, id = hues and key > 14 and key < 22 and key - 14, (hues and "h" or "c") .. key      -- makeup is see-through by itself, in its code
  local was, strong, mix = list()[key], paint and T.form.strong[paint], T.mixes[id]
  local pure, k = mix and mix[3] == was and mix[1] or was, paint and strong / 63 or mix and mix[3] == was and mix[2] or 1
  local before = {pure, k}
  local function put()
    if paint then list()[key] = pure T.form.strong[paint] = math.floor(k * 63 + .5)
    elseif k > .995 then T.mixes[id] = nil list()[key] = pure
    else T.mixes[id] = {pure, k, T.Blend(T.Under(key, hues), pure, k)} list()[key] = T.mixes[id][3] end
    done()
  end
  local r, g, b = T.RGB(pure)
  local c = ColorPickerFrame
  c:Hide()
  c.func, c.cancelFunc, c.hasOpacity, c.opacityFunc = nil, nil, nil, nil
  c:SetColorRGB(r, g, b)
  c.previousValues = {pure}
  c.hasOpacity, c.opacity = 1, 1 - k      -- the game's slider goes the other way
  c.func = function()
    local x, y, z = ColorPickerFrame:GetColorRGB()
    local v = math.floor(x * 255 + .5) * 65536 + math.floor(y * 255 + .5) * 256 + math.floor(z * 255 + .5)
    if v == pure then return end
    pure = v put()
  end
  c.opacityFunc = function()
    local v = math.max(0, math.min(1, 1 - OpacitySliderFrame:GetValue()))
    if math.abs(v - k) < .004 then return end
    k = v put()
  end
  c.cancelFunc = function() pure, k = before[1], before[2] put() end
  T.Front(c)
  local ours = not ColorPickerPlus and T.picker      -- colors.lua, or the addon it comes from; both show a window of their own instead, made on first use
  if ours then ours:HookBlizzard() ours.wanted = true end
  c:Show()
  if ours then ours.wanted = nil end
  local w = ColorPickerPlusFrame or ours and ours.frame
  if w then T.Front(w) end
  if ours and w and T.shown then      -- where the character can still be seen
    w:ClearAllPoints()
    if T.shown == T.frames.window then w:SetPoint("TOPLEFT", T.shown.model, "TOPRIGHT", 12, 0) else w:SetPoint("BOTTOM", UIParent, "BOTTOM", 0, 60) end
  end
end
-- Lifts another window over the full-screen layouts until the menu closes.
T.lifted = {}
function T.Front(f)
  if not T.lifted[f] then T.lifted[f] = f:GetFrameStrata() end
  f:SetFrameStrata("FULLSCREEN_DIALOG")
end

function T.Accept()
  OwOTailSave(T.Key() .. ".tail", T.off and "0" or T.look.own == 0 and "" or T.Encode(T.look))
  if T.shifter and T.ticked then OwOTailSave(T.Key() .. ".over", T.form.over) if T.sync then T.sync.ShareForm() end end
  if T.form.wild ~= T.SavedWild() then
    OwOTailSave(T.Key() .. ".wild", T.form.wild) if T.sync then T.sync.ShareForm() end
    if T.form.wild == 0 then T.force = nil end
    T.OldWorgen()
  end
  T.SaveSkin() T.SaveHide() T.SaveEars() T.SaveHead() T.SaveForm() T.SaveMixes()
  if T.sync then T.sync.Share(0) T.sync.Changed() end
  T.Close()
  T.AskOver()
end
-- Escape, for every layout: first closes a box that is open on top, then the menu; asks when there is something to lose.
function T.Stamp() local o = T.form return (T.off and "0" or T.look.own .. T.Encode(T.look)) .. "|" .. o.wolf .. o.coat .. ":" .. o.wolftail .. o.shift .. o.over .. o.wild .. T.PickCode() .. T.SkinCode() .. "c" .. T.HideCode() .. T.EarsCode() .. "h" .. T.HeadNow() end
function T.Escape()
  for _, b in ipairs({T.codebox or false, T.looksbox or false, T.soundbox or false, T.creditsframe or false, T.catabox or false, T.dropbox or false, ColorPickerFrame or false, T.shown.list or false, T.shown.pages or false}) do if b and b:IsVisible() then return b:Hide() end end
  T.Leave()
end
-- page: the page of the game's options to go to from here
function T.Leave(page)
  T.goal = page
  if T.Stamp() == T.stamp then T.Close() if page then T.ShowOptions(page) end return end
  local p = StaticPopup_Show("OWOTAILS_UNSAVED")
  if p then p = type(p) == "table" and p or getglobal(p) T.Front(p) end
end
StaticPopupDialogs["OWOTAILS_UNSAVED"] = {text = "Leave without saving your new look?", button1 = "Leave", button2 = "Keep editing", timeout = 0, whileDead = 1, hideOnEscape = 1, OnAccept = function() local page = T.goal if T.shown then T.Close() end if page then T.ShowOptions(page) end end}
T.escape = CreateFrame("Frame", "OwOTailsEscape")      -- the game hides what is on its list when Escape is pressed
T.escape:Hide()
T.escape:SetScript("OnHide", function() if T.shown then T.escape:Show() T.Escape() end end)
tinsert(UISpecialFrames, "OwOTailsEscape")
function T.Close()
  local f = T.shown
  T.shown, T.dirty, T.ticked, T.skinat = nil, false, nil, nil
  T.escape:Hide() StaticPopup_Hide("OWOTAILS_UNSAVED")
  T.Veil()
  if T.codebox then T.codebox:Hide() end if T.looksbox then T.looksbox:Hide() end if T.soundbox then T.soundbox:Hide() end if T.creditsframe then T.creditsframe:Hide() end if T.catabox then T.catabox:Hide() end
  if f then f:Hide() end
  if ColorPickerFrame then ColorPickerFrame:Hide() end
  for w, strata in pairs(T.lifted) do w:SetFrameStrata(strata) T.lifted[w] = nil end
  T.peek = nil T.LoadForm() T.WearForm(true)
  T.Wear(T.Saved())
end
function T.SetPose(i)
  local f, p = T.shown, T.poses[i]
  if f then f.list:Hide() end
  if p.mood then if f then OwOTailWag(f.model, p.mood, 4, 1) end return end
  T.pose = i
  if not f then return end
  T.posing = true T.WearForm() T.posing = nil      -- the picture is a copy of the character
  f.model:SetPosition(0, 0, 0)      -- or the client puts its camera further back by as much as the model was moved, each time
  f.model:SetUnit("player")
  if T.tab == 7 then f.model:Undress() end      -- armour hides most of the fur
  if f.at and f.at.tab == T.tab then T.Place(f) f.fresh = .3 end
  f.poseAt = GetTime()
  f.poseIn = .1       -- the model has to load before it can play anything
  T.Push()
  OwOTailWag(f.model, p[4] or "none", 5, .85)
  T.Refresh()
end
function T.Face(f, on)   -- each layout has its own character: turn it only when that changes
  if f and on ~= (f.front or false) then f.front = on f.facing = on and .45 or 2.4 end
end
function T.SetPart(i, key) T[key or "part"] = i T.Refresh() end      -- key: "fpart" on the Face tab
function T.SetTab(i)   -- the ears are looked at from the front
  if T.dropbox then T.dropbox:Hide() end
  local f = T.shown
  if i >= 6 and not T.cata and not (i == 7 and T.tauren) then return T.GetCata() end
  if i == 7 and not T.cata then T.SetOwn(1) end
  T.Face(f, i == 2 or i == 3 or i >= 5)
  local function body() return T.IsWolf() and (T.tab >= 6 and T.cata or T.form.coat) end
  local was = (body() or 0) + (T.tab == 7 and 100 or 0)
  T.tab = i
  if f and f.model then T.Place(f) end
  if f and was ~= (body() or 0) + (i == 7 and 100 or 0) then T.SetPose(T.pose) if T.IsWolf() and T.SkinCode() ~= "" then T.skinat, T.skinend = GetTime() + .1, GetTime() + 6 end return T.Refresh() end
  T.Refresh()
end

-- ------------------------------------------------------------------------------------------------ pieces
function T.Show(f, on) if on then f:Show() else f:Hide() end end
function T.Tex(f, layer, file, w, h, l, r, t, b)
  local x = f:CreateTexture(nil, layer)
  if type(file) == "table" then x:SetTexture(file[1], file[2], file[3], file[4] or 1) else x:SetTexture(file) end
  if w then x:SetWidth(w) x:SetHeight(h) end
  if l then x:SetTexCoord(l, r, t, b) end
  return x
end
function T.Text(f, font, s, layer)
  local x = f:CreateFontString(nil, layer or "OVERLAY", font)
  if s then x:SetText(s) end
  return x
end
function T.Tip(b, title, text)
  b:SetScript("OnEnter", function()
    GameTooltip:SetOwner(this, "ANCHOR_RIGHT")
    GameTooltip:SetText(title, 1, .82, 0)
    if text then GameTooltip:AddLine(text, 1, 1, 1, 1) end
    GameTooltip:SetFrameStrata("TOOLTIP")
    GameTooltip:Show()
    if this.over then this.over:Show() end
  end)
  b:SetScript("OnLeave", function() GameTooltip:Hide() if this.over then this.over:Hide() end end)
end
local ARROWS = {
  glue = {"Interface\\Glues\\Common\\Glue-LeftArrow-Button-", "Interface\\Glues\\Common\\Glue-RightArrow-Button-", "Highlight", 32},
  book = {"Interface\\Buttons\\UI-SpellbookIcon-PrevPage-", "Interface\\Buttons\\UI-SpellbookIcon-NextPage-", nil, 26},
}
function T.Arrow(p, d, opt, kind)
  local b, a = CreateFrame("Button", nil, p), ARROWS[kind]
  if a then
    local base = d < 0 and a[1] or a[2]
    b:SetWidth(a[4]) b:SetHeight(a[4])
    b:SetNormalTexture(base .. "Up")
    b:SetPushedTexture(base .. "Down")
    b:SetHighlightTexture(a[3] and base .. a[3] or "Interface\\Buttons\\UI-Common-MouseHilight")
  else   -- flat
    b:SetWidth(24) b:SetHeight(24)
    local n = T.Tex(b, "ARTWORK", {1, 1, 1, .06}) n:SetAllPoints(b)
    local h = T.Tex(b, "HIGHLIGHT", {1, .82, .3, .25}) h:SetAllPoints(b)
    local t = T.Text(b, "GameFontNormal", d < 0 and "<" or ">") t:SetPoint("CENTER", b, "CENTER", 0, 0)
  end
  b:SetScript("OnClick", function() PlaySound("igMainMenuOptionCheckBoxOn") T.Step(opt, d) end)
  return b
end

-- A small padlock, the one of the chat windows. Its picture is dark, so a closed one gets gold light on top.
function T.Padlock(r, opt)
  local b = CreateFrame("Button", nil, r)
  b:SetWidth(16) b:SetHeight(20) b:SetPoint("LEFT", r, "LEFT", 0, 0)
  local file, glow = "Interface\\ChatFrame\\UI-ChatFrame-LockIcon", {}
  local lock = T.Tex(b, "ARTWORK", file, 16, 16) lock:SetPoint("CENTER", b, "CENTER", 0, 0)
  for i = 1, 3 do
    local g = T.Tex(b, "OVERLAY", file, 16, 16) g:SetPoint("CENTER", b, "CENTER", 0, 0)
    g:SetBlendMode("ADD") g:SetVertexColor(1, .75, .1) glow[i] = g
  end
  local light = T.Tex(b, "HIGHLIGHT", {1, .82, .3, .25}) light:SetAllPoints(b)
  b.Refresh = function()
    local on = T.locks[T.LockKey(opt)]
    lock:SetAlpha(on and 1 or .5)
    for _, g in ipairs(glow) do if on then g:Show() else g:Hide() end end
  end
  b:SetScript("OnClick", function() PlaySound("igMainMenuOptionCheckBoxOn") T.Lock(opt) end)
  T.Tip(b, "Lock", (opt.tab or 1) < 3 and "Randomize and the match buttons leave a locked line as it is." or "Randomize leaves a locked line as it is.")
  return b
end

-- One option. st: w, h, arrows ("glue", "book", "flat"), font, box = function(row) draws behind the label,
-- side = label left and value right of the middle, slider = real sliders.
function T.Row(p, opt, st, bkind)
  local r = CreateFrame("Frame", nil, p)
  r:SetWidth(st.w) r:SetHeight(st.h)
  if opt[1] == "eras" then      -- a button for each
    local n, b = table.getn(T.eras), {}
    for i, e in ipairs(T.eras) do
      local j = i
      b[i] = T.Button(r, e[1], st.w / n - 4, math.min(24, st.h), bkind, function() T.SetEra(j) end)
      b[i]:SetPoint("LEFT", r, "LEFT", (i - 1) * st.w / n + 2, 0) T.Tip(b[i], e[1], e[3])
    end
    r.eras = b
    r.Refresh = function() for i = 1, n do b[i]:SetAlpha(T.HasEra(i) and 1 or .45) if i == T.Era() then b[i]:LockHighlight() else b[i]:UnlockHighlight() end end end
    return r
  end
  if opt[1] == "parts" then
    local key = opt[2] local list = T[key .. "s"]
    local n, b = table.getn(list), {}
    for i, e in ipairs(list) do
      local j = i
      b[i] = T.Button(r, e[1], st.w / n - 4, math.min(24, st.h), bkind, function() T.SetPart(j, key) end)
      b[i]:SetPoint("LEFT", r, "LEFT", (i - 1) * st.w / n + 2, 0) T.Tip(b[i], e[1], e[2])
    end
    r.Refresh = function() for i = 1, n do if i == T[key] then b[i]:LockHighlight() else b[i]:UnlockHighlight() end end end
    return r
  end
  if opt[1] == "tick" then
    local c = CreateFrame("CheckButton", nil, r, "UICheckButtonTemplate")
    c:SetWidth(24) c:SetHeight(24) c:SetPoint("LEFT", r, "LEFT", 0, 0)
    local label = T.Text(r, st.w < 240 and "GameFontHighlightSmall" or st.font, opt[3]) label:SetPoint("LEFT", c, "RIGHT", 2, 0)
    c:SetHitRectInsets(0, -label:GetStringWidth() - 4, 0, 0)
    c:SetScript("OnClick", function() PlaySound("igMainMenuOptionCheckBoxOn") T.form[opt[2]] = this:GetChecked() and 1 or 0 T.ticked = true T.Refresh() end)
    T.Tip(c, opt[3], opt[4])
    r.check = c
    r.Refresh = function() c:SetChecked(T.form[opt[2]] == 1) end
    return r
  end
  local kind, key = opt[1], opt[2]
  local lock, x = T.Lockable(opt) and T.Padlock(r, opt), 16
  local prev, next = T.Arrow(r, -1, opt, st.arrows), T.Arrow(r, 1, opt, st.arrows)
  next:SetPoint("RIGHT", r, "RIGHT", 0, 0)
  if st.together then prev:SetPoint("RIGHT", next, "LEFT", 3, 0) else prev:SetPoint("LEFT", r, "LEFT", st.side and st.labelw or x, 0) end
  local mid = CreateFrame("Button", nil, r)
  if st.together then mid:SetPoint("LEFT", r, "LEFT", x, 0) mid:SetPoint("RIGHT", prev, "LEFT", 0, 0) else mid:SetPoint("LEFT", prev, "RIGHT", 2, 0) mid:SetPoint("RIGHT", next, "LEFT", -2, 0) end
  mid:SetHeight(st.h - 4)
  if st.box then st.box(mid) end
  local label = T.Text(r, st.font)
  if st.side then label:SetPoint("LEFT", r, "LEFT", 4 + x, 0) label:SetText(opt[3]) end
  local value = T.Text(mid, st.valuefont or st.font)
  value:SetPoint("CENTER", mid, "CENTER", 0, st.dy or 0)
  if kind == "color" or kind == "skincolor" then
    local own = kind == "skincolor"
    local edge = T.Tex(mid, "ARTWORK", {0, 0, 0, 1})
    local sw = T.Tex(mid, "OVERLAY", {1, 1, 1, 1}, st.side and 60 or 14, 14)
    if st.side then sw:SetPoint("CENTER", mid, "CENTER", 0, 0) else sw:SetPoint("RIGHT", mid, "RIGHT", -(st.swatch or 10), st.dy or 0) end
    edge:SetPoint("TOPLEFT", sw, "TOPLEFT", -1, 1) edge:SetPoint("BOTTOMRIGHT", sw, "BOTTOMRIGHT", 1, -1)
    mid:SetScript("OnClick", function() T.PickColor(key, own) end)
    r.Refresh = function() sw:SetTexture(T.RGB(own and T.form.hues[key] or not own and T.look.color[T.Hue(key)])) if opt.paint then sw:SetAlpha(.15 + .85 * T.form.strong[key - 14] / 63) end if not st.side then value:SetText(opt[3]) end end
  elseif kind == "choice" then
    mid:SetScript("OnClick", function() T.Drop(opt, mid) end)
    r.Refresh = function() local n = T[key .. "s"][((opt.tab or 1) >= 5 and T.form or T.look)[key] + 1] value:SetText(st.side and n or opt[3] .. ": " .. n) end
  elseif kind == "text" then
    prev:Hide() next:Hide()
    mid:SetScript("OnClick", function() T.Step(opt, 1) end)
    r.Refresh = function()
      if key == "sounds" then local c = T.SoundCode(T.look.sounds) ~= "" and "your choice" or "standard" return value:SetText(st.side and c or opt[3] .. ": " .. c) end
      local n = T.look.words == "" and "(your name)" or string.gsub(T.look.words, "\n", " / ") value:SetText(st.side and n or opt[3] .. ": " .. n)
    end
  elseif st.slider then
    prev:Hide() next:Hide()
    local s = CreateFrame("Slider", nil, r)
    s:SetOrientation("HORIZONTAL")
    s:SetPoint("LEFT", r, "LEFT", st.labelw + 2, 0) s:SetPoint("RIGHT", r, "RIGHT", opt.ramp and -62 or -44, 0)      -- "Gradient" is a long word
    s:SetHeight(16)
    s:SetMinMaxValues(0, 255) s:SetValueStep(1)
    st.slider(s)
    value:ClearAllPoints() value:SetPoint("RIGHT", r, "RIGHT", -2, 0)
    mid:EnableMouse(false)
    s:SetScript("OnValueChanged", function()
      if r.busy then return end
      T.Slid(opt, this:GetValue())
    end)
    T.Tip(s, opt[3], opt[4])
    r.Refresh = function() r.busy = true s:SetValue(T.Slides(opt)[key]) r.busy = nil value:SetText(opt[5](T.Slides(opt)[key])) end
  else
    mid:SetScript("OnClick", function() T.Slides(opt)[key] = 128 if key < 3 and not opt.tab then T.look.slide[key] = 116 end if opt.tab == 7 then local s = T.SkinOf() local r = s and (s[5] or s.lock) T.Slid(opt, r and r[key] or 128) elseif opt.tab == 6 then T.EarsChanged() else T.Changed() end end)
    r.Refresh = function() local n = opt[5](T.Slides(opt)[key]) value:SetText(st.side and n or opt[3] .. ": " .. n) end
  end
  T.Tip(mid, opt[3], opt[4])
  if lock then local fill = r.Refresh r.Refresh = function() fill() lock.Refresh() end end
  return r
end

-- The tabs and the options of all of them; place(frame, i) puts something in line i, 0 being the tabs.
function T.Rows(f, p, st, kind, place)
  local bar, n = CreateFrame("Frame", nil, p), {0, 0, 0, 0, 0, 0, 0}
  bar:SetWidth(st.w) bar:SetHeight(24) place(bar, 0)
  f.put = function(r, i) r:ClearAllPoints() place(r, i) end
  f.tabs = {}
  local all, x = 0, 1      -- as wide as their words need, and the rest shared out
  for i = 1, table.getn(T.tabs) do
    local t = i
    local b = T.Button(bar, T.tabs[i], 10, 24, kind, function() PlaySound("igMainMenuOptionCheckBoxOn") T.SetTab(t) end)
    if st.w < 240 then if b.label then b.label:SetFontObject(GameFontNormalSmall) else b:SetTextFontObject(GameFontNormalSmall) b:SetHighlightFontObject(GameFontHighlightSmall) end end
    f.tabs[i], b.need = b, b.label and b.label:GetStringWidth() or b:GetTextWidth()
    all = all + b.need
  end
  for i = 1, table.getn(f.tabs) do
    local b = f.tabs[i]
    local w = b.need + (st.w - all) / table.getn(f.tabs)
    b:SetWidth(w - 2) b:SetPoint("LEFT", bar, "LEFT", x, 0) x = x + w
  end
  local most = {0, 0, 0, 0, 0, 0, 0} for _, o in ipairs(T.options) do if not o.same then most[o.tab or 1] = most[o.tab or 1] + 1 end end
  most[7] = 0      -- never all of them at once
  for i = 1, table.getn(T.options) do
    local r, t = T.Row(p, T.options[i], st, kind), T.options[i].tab or 1
    if not T.options[i].same then n[t] = T.options[i].line or n[t] + 1 end
    place(r, n[t] * math.min(1, 12 / math.max(1, most[t])))      -- twelve lines fit; more move closer together
    table.insert(f.rows, r)
  end
end

function T.Icon(f, parent, i, size)
  local p = OwOTailsPresets[i]
  local b = CreateFrame("Button", nil, parent)
  b:SetWidth(size) b:SetHeight(size)
  b.preset = p
  local t = T.Tex(b, "ARTWORK", p.icon) t:SetAllPoints(b)
  b:SetHighlightTexture("Interface\\Buttons\\ButtonHilight-Square")
  b.glow = T.Tex(b, "OVERLAY", "Interface\\Buttons\\CheckButtonHilight")
  b.glow:SetAllPoints(b) b.glow:SetBlendMode("ADD") b.glow:Hide()
  b:SetScript("OnClick", function() PlaySound("igMainMenuOptionCheckBoxOn") T.Use(this.preset.code) end)
  T.Tip(b, p.name, p.text)
  table.insert(f.icons, b)
  return b
end

-- Buttons: "glue" (character creation), "panel" (ordinary), "flat"
function T.Button(p, text, w, h, kind, click)
  local b
  if kind == "panel" then
    b = CreateFrame("Button", nil, p, "UIPanelButtonTemplate")
    b:SetText(text)
  else
    b = CreateFrame("Button", nil, p)
    if kind == "glue" then
      local base = "Interface\\Glues\\Common\\Glue-Panel-Button-"
      local function set(f, file, blend) local t = T.Tex(b, "BACKGROUND", base .. file, nil, nil, 0, .578125, 0, .75) t:SetAllPoints(b) if blend then t:SetBlendMode("ADD") end f(b, t) end
      set(b.SetNormalTexture, "Up") set(b.SetPushedTexture, "Down") set(b.SetHighlightTexture, "Highlight", true)
    else
      local n = T.Tex(b, "BACKGROUND", {.13, .11, .09, .95}) n:SetAllPoints(b)
      local e = T.Tex(b, "BORDER", {.75, .6, .3, .9}, 1, 1) e:SetPoint("BOTTOMLEFT", b, "BOTTOMLEFT") e:SetPoint("BOTTOMRIGHT", b, "BOTTOMRIGHT")
      local g = T.Tex(b, "HIGHLIGHT", {1, .82, .4, .22}) g:SetAllPoints(b)
    end
    b.label = T.Text(b, "GameFontNormal", text)
    b.label:SetPoint("CENTER", b, "CENTER", 0, kind == "glue" and 3 or 0)
  end
  b:SetWidth(w) b:SetHeight(h)
  b:SetScript("OnClick", function() PlaySound("igMainMenuOptionCheckBoxOn") click() end)
  return b
end

function T.Dice(p, text, w, h, kind)
  local b = T.Button(p, text, w, h, kind, T.Random)
  T.Tip(b, "Randomize", "Changes the lines you see on this tab, and nothing else. Lines with a closed padlock stay as they are.")
  return b
end

-- Zooming goes to the middle of the body, and to the head while the ears are chosen
-- Opening angles of the cameras the character models bring along, male and female.
T.cams = {Human = {0.98, 1.07}, Orc = {0.92, 0.98}, Dwarf = {0.99, 1.06}, NightElf = {0.87, 0.83}, Scourge = {0.96, 0.95}, Tauren = {0.88, 0.98}, Gnome = {0.80, 0.84}, Troll = {0.80, 0.96}, Goblin = {0.97, 0.97}, BloodElf = {0.87, 0.95}}
T.cams.HighElf = T.cams.BloodElf
-- The backdrops: opening angle, and how steeply their camera looks down on the spot where the character stands.
T.spots = {Human = {1.4, .294}, Dwarf = {1.13, .165}, Gnome = {1.13, .165}, NightElf = {1.05, .254}, Orc = {1.13, .241}, Troll = {1.13, .241}, Tauren = {1.13, .238}, Scourge = {1.13, .249}, Goblin = {1.53, .245}, BloodElf = {1.3, .268}, HighElf = {1.3, .268}}
-- How much of the height fits a frame of that shape, for each yard away from a camera with that opening angle.
function T.Tall(angle, aspect) return 2 * math.tan(angle / math.sqrt(1 + aspect * aspect) / 2) end
function T.Cam() local _, race = UnitRace("player") return (T.cams[race] or T.cams.Human)[UnitSex("player") == 3 and 2 or 1] end
-- Puts the feet on that spot: looks where they are on the screen and corrects the height, a few times after the screen opens.
function T.Stand(f, pz)
  local _, race = UnitRace("player")
  local x, up, far = OwOTailFeet(f.model)
  if not up or math.abs(far) < .1 then return end
  local spot = T.spots[race] or T.spots.Human
  local h, w, top, bottom, width = f:GetHeight(), f:GetWidth(), f.stage[1], f.stage[2], f.stage[3]
  local inner = h - top - bottom
  local ground = (.5 + spot[2] / T.Tall(spot[1], w / h)) * h
  local miss = (.5 - (ground - top) / inner) * T.Tall(T.Cam(), width / inner) * math.abs(far) - (up - pz)
  f.modelz = math.max(-1.5, math.min(1, (f.modelz or 0) + miss * .5))
  f.settle = math.abs(miss) > .003 and f.settle - 1 or 0
  T.Place(f)
end
T.near = {[2] = {"head", 9, 0}, [6] = {"head", 6.5, -.6}, [3] = {"neck", 11, 1.3}}      -- Ears, Face and Collar: what to look at, how many times its half width fits the frame, and how far above it to look
-- How wide and high it is: GetWidth and GetHeight of a model held by its edges are other numbers, 5576 for a worgen on a screen of 768.
function T.Size(m)
  local l, r, t, b = m:GetLeft(), m:GetRight(), m:GetTop(), m:GetBottom()
  if l and r and t and b and r > l and t > b then return r - l, t - b end
  return m:GetWidth(), m:GetHeight()
end
function T.Focus(f, dt, px, pz)      -- glides there and stays with it while the character moves
  local n, m = T.near[T.tab], f.model
  if not n then if f.at then f.at, f.px, f.pz = nil, 0, 0 T.Place(f) end return end
  local x, up, far, r = OwOTailFeet(m, n[1])
  if not x then return end
  if f.fresh then      -- the body was copied anew: straight to where the last one stood, no gliding there again
    f.fresh = f.fresh - dt
    if f.fresh <= 0 then f.fresh = nil end
    if f.at and f.at.tab == T.tab and f.poseIn then return end      -- measured where it was put to be copied, not where it goes
  end
  if far < .02 then      -- another body stands behind the camera, where the last one was in front of it: from the middle again
    if f.at then f.at.x, f.at.y, f.at.z = 0, 0, 0 T.Place(f) end
    return
  end
  if not f.at or f.at.tab ~= T.tab then      -- glides from where it is, and what was moved is forgotten
    f.at = {x = f.at and f.at.x or f.zoom, y = (f.at and f.at.y or 0) + f.px, z = (f.at and f.at.z or f.modelz or 0) + f.pz, near = 1, tab = T.tab}
    f.px, f.pz, px, pz = 0, 0, 0, 0
  end
  local wd, ht = T.Size(m) local aspect = wd / ht
  local want = n[2] * f.at.near * r / math.min(1, aspect) / T.Tall(T.Cam(), aspect)
  local k, a = f.fresh and not f.poseIn and 1 or 1 - math.exp(-math.min(dt, .1) * 7), f.at
  a.x = math.max(-3, math.min(12, a.x + (far - want) * k)) a.y = math.max(-3, math.min(3, a.y - (x - px) * k)) a.z = math.max(-5, math.min(3, a.z - (up - pz + n[3] * r) * k))
  T.Place(f)
end
-- Moves the character dx, dy across the frame. px, pz: how far it was moved in the picture on the screen now, which is the one that is measured.
-- Some of it always stays in sight.
function T.Pan(f, dx, dy, px, pz)
  local m, n = f.model, T.near[T.tab]
  local x, up, far, r = OwOTailFeet(m, n and n[1])
  if not x or math.abs(far) < .02 then return end
  local wide = r
  if not n then      -- the whole body: from the feet to the head
    local _, top = OwOTailFeet(m, "head")
    r = math.max(.2, math.abs((top or up + 2) - up) / 2) up, wide = up + r, r * .4
  end
  local wd, ht = T.Size(m) local aspect = wd / ht
  local tall = T.Tall(T.Cam(), aspect) * math.abs(far)
  local s = m:GetEffectiveScale()
  local yard, w, h = tall / ht, tall * aspect * .4 + wide * .5, tall * .4 + r * .5
  x, up = x - px * s, up - pz * s
  f.px = math.max(-w - x, math.min(w - x, f.px * s + dx * yard)) / s f.pz = math.max(-h - up, math.min(h - up, f.pz * s + dy * yard)) / s
  T.Place(f)
end
function T.Place(f)
  local a = f.at
  f.model:SetPosition(a and a.x or f.zoom, (a and a.y or 0) + f.px, (a and a.z or f.modelz or 0) + f.pz)
end

-- The character, turned by dragging, moved with the right button or Shift, zoomed with the wheel. drag: the frame that takes the mouse.
function T.Preview(f, drag)
  local m = CreateFrame("DressUpModel", nil, f)
  f.model, f.facing, f.zoom, f.px, f.pz = m, 2.4, 0, 0, 0
  drag:EnableMouse(true) drag:EnableMouseWheel(true)
  drag:SetScript("OnMouseDown", function()
    f.turn, f.pan = nil, nil
    if arg1 == "RightButton" or IsShiftKeyDown() then f.pan = {GetCursorPosition()} else f.turn = GetCursorPosition() end
  end)
  drag:SetScript("OnMouseUp", function() f.turn, f.pan = nil, nil end)
  drag:SetScript("OnHide", function() f.turn, f.pan, f.px, f.pz = nil, nil, 0, 0 end)      -- centred again the next time
  drag:SetScript("OnMouseWheel", function()
    if f.at then f.at.near = math.max(.45, math.min(4, f.at.near * (1 - arg1 * .12))) return end
    f.zoom = math.max(-1, math.min(2.5, f.zoom + arg1 * .2)) T.Place(f) end)
  m:SetScript("OnUpdate", function()
    if f.turn then local x = GetCursorPosition() f.facing = f.facing + (x - f.turn) * .01 f.turn = x end
    if f.spin then f.facing = f.facing + f.spin * arg1 end
    m:SetFacing(f.facing)
    if f.stage and f.zoom ~= f.base then f.base, f.settle = f.base or f.zoom, f.base and 0 or 40 end
    local px, pz, s = f.px, f.pz, m:GetEffectiveScale()      -- as in the picture on the screen; the small window's models shrink with the UI scale, and what is measured with them
    if f.stage and f.settle > 0 and not f.at then T.Stand(f, pz) end
    if f.pan then
      local x, y = GetCursorPosition()
      T.Pan(f, (x - f.pan[1]) / s, (y - f.pan[2]) / s, px, pz) f.pan[1], f.pan[2] = x, y
    elseif px ~= 0 or pz ~= 0 then T.Pan(f, 0, 0, px, pz) end      -- zooming in leaves less room
    T.Focus(f, arg1, px * s, pz * s)
    if f.poseIn then
      f.poseIn = f.poseIn - arg1
      if f.poseIn <= 0 then f.poseIn = nil T.Place(f) end
    end
    T.wait = (T.wait or 0) + arg1
    if T.dirty and T.wait > .1 then T.wait = 0 T.Push() end
    if T.skinat then T.TickSkin() end
  end)
  -- these frames only play what is set on every update; 0 is the idle they play by themselves
  m:SetScript("OnUpdateModel", function()
    local s = T.poses[T.pose][2]
    if T.still then return this:SetSequenceTime(T.pose == 1 and 66 or s, 0) end
    if s > 0 then OwOTailPlay(this, s, (GetTime() - (f.poseAt or 0)) * 1000) end
  end)
  return m
end
function T.Turner(f, p, d, tex)
  local b = CreateFrame("Button", nil, p)
  b:SetWidth(50) b:SetHeight(50)
  local base = "Interface\\Glues\\CharacterCreate\\UI-RotationRight-Big-"
  for file, set in pairs({Up = b.SetNormalTexture, Down = b.SetPushedTexture}) do
    local t = T.Tex(b, "ARTWORK", base .. file) t:SetAllPoints(b)
    if d > 0 then t:SetTexCoord(1, 0, 0, 1) end
    set(b, t)
  end
  b:SetHighlightTexture("Interface\\Buttons\\UI-Common-MouseHilight")
  b:SetScript("OnMouseDown", function() f.spin = 2.5 * d end)
  b:SetScript("OnMouseUp", function() f.spin = nil end)
  return b
end

-- How solid the backdrop is, 0 to 100, the same for the three full screens. Below 100 a full screen shows the game world, without the rest of the UI.
T.solid = tonumber(OwOTailLoad("backdrop") or "") or 100
T.veiled = T.veiled or {}
function T.Veil(on)
  if not on then for f, a in pairs(T.veiled) do f:SetAlpha(a) T.veiled[f] = nil end return end
  for _, f in ipairs({UIParent:GetChildren()}) do
    if f:IsShown() and not T.veiled[f] and f ~= T.shown and not T.lifted[f] and f ~= GameTooltip and f ~= ColorPickerFrame and f ~= OwOColorsFrame and f ~= UIErrorsFrame then T.veiled[f] = f:GetAlpha() f:SetAlpha(0) end
  end
end
function T.Fade(f)
  local a = math.max(0, math.min(100, T.solid)) / 100
  if f.black then f.black:SetAlpha(a == 1 and 1 or 0) end
  if f.scene then f.scene:SetAlpha(a) if a == 0 then f.scene:Hide() else f.scene:Show() end end
  if f.Solid then f.Solid(a) end
  if f.fade then f.fade.busy = true f.fade:SetValue(T.solid) f.fade.busy = nil end
  T.Veil(f.black and a < 1)
end
function T.Fader(f, p)
  local r = CreateFrame("Frame", nil, p)
  r:SetWidth(170) r:SetHeight(20)
  T.Text(r, "GameFontNormalSmall", "Backdrop"):SetPoint("LEFT", r, "LEFT", 0, 0)
  local s = CreateFrame("Slider", nil, r)
  f.fade = s
  s:SetOrientation("HORIZONTAL") s:SetPoint("LEFT", r, "LEFT", 62, 0) s:SetPoint("RIGHT", r, "RIGHT", 0, 0) s:SetHeight(16)
  s:SetBackdrop({bgFile = "Interface\\Buttons\\UI-SliderBar-Background", edgeFile = "Interface\\Buttons\\UI-SliderBar-Border", tile = true, tileSize = 8, edgeSize = 8, insets = {left = 3, right = 3, top = 6, bottom = 6}})
  s:SetThumbTexture("Interface\\Buttons\\UI-SliderBar-Button-Horizontal")
  s:SetMinMaxValues(0, 100) s:SetValueStep(1)
  s:SetScript("OnValueChanged", function() if not this.busy then T.solid = this:GetValue() T.Fade(f) end end)
  s:SetScript("OnMouseUp", function() OwOTailSave("backdrop", string.format("%d", T.solid)) end)
  T.Tip(s, "Backdrop", "All the way to the left, you see the game world behind your character.")
  return r
end

function T.New(name, full)
  -- the fullscreen ones have no parent: always 768 units high, like the login screens, whatever the UI scale
  local f = CreateFrame("Frame", "OwOTails" .. name, not full and UIParent or nil)
  f.rows, f.icons, f.poses = {}, {}, {}
  f:SetFrameStrata(full and "FULLSCREEN" or "DIALOG")
  f:Hide()
  f:EnableMouse(true)
  if full then
    f:SetScale(1) f:SetAllPoints(UIParent)
    local bg = T.Tex(f, "BACKGROUND", {0, 0, 0, 1})
    f.black = bg
    bg:SetPoint("TOPLEFT", f, "TOPLEFT", -4, 4) bg:SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", 4, -4)
  end
  f:SetScript("OnHide", function() if T.shown == this then T.Close() end end)
  local id = T.Text(f, "GameFontDisableSmall", "build " .. OwOTailBuild())
  id:SetPoint("BOTTOMLEFT", f, "BOTTOMLEFT", full and 6 or 14, full and 3 or 9) id:SetAlpha(.6)
  return f
end
function T.Label(b, text) if b.label then b.label:SetText(text) else b:SetText(text) end end
-- What the character does: a button that opens a list, above it or below.
function T.PoseBar(f, p, w, h, kind, down)
  local b = T.Button(p, "Pose", w, h, kind, function() if f.list:IsVisible() then f.list:Hide() else if f.pages then f.pages:Hide() end f.list:Show() end end)
  f.poseButton = b
  local mark = b:CreateTexture(nil, "OVERLAY") mark:SetTexture("Interface\\ChatFrame\\UI-ChatIcon-ScrollDown-Up") mark:SetWidth(20) mark:SetHeight(20) mark:SetPoint("RIGHT", b, "RIGHT", -8, kind == "glue" and 3 or 0)
  local l, cols, n = CreateFrame("Frame", nil, p), 3, table.getn(T.poses)
  f.list = l
  l:SetWidth(cols * 92 + 20) l:SetHeight(math.ceil(n / cols) * 22 + 28) l:EnableMouse(true) T.Above(l, f, 40)
  l:SetBackdrop({bgFile = "Interface\\Tooltips\\UI-Tooltip-Background", edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border", tile = true, tileSize = 16, edgeSize = 16, insets = {left = 4, right = 4, top = 4, bottom = 4}})
  l:SetBackdropColor(.06, .05, .05, 1) l:SetBackdropBorderColor(.6, .5, .3)
  if down then l:SetPoint("TOP", b, "BOTTOM", 0, -2) else l:SetPoint("BOTTOM", b, "TOP", 0, 2) end
  local first = 1
  while not T.poses[first].mood do first = first + 1 end
  for i = 1, n do
    local k = i
    local c = T.Button(l, T.poses[i][1], 90, 20, "flat", function() PlaySound("igMainMenuOptionCheckBoxOn") T.SetPose(k) end)
    c:SetPoint("TOPLEFT", l, "TOPLEFT", 10 + math.mod(i - 1, cols) * 92, -10 - math.floor((i - 1) / cols) * 22 - (i >= first and 8 or 0))
    f.poses[i] = c
  end
  l:Hide() l:SetScript("OnHide", function() l:Hide() end)
  return b
end
-- Options: opens a list of our pages in the game's options.
function T.OptionsBar(f, p, w, h, kind, down)
  if not GameOptions then return end
  local l
  local b = T.Button(p, "Options", w, h, kind, function() if l:IsVisible() then l:Hide() else if f.list then f.list:Hide() end l:Show() end end)
  local mark = b:CreateTexture(nil, "OVERLAY") mark:SetTexture("Interface\\ChatFrame\\UI-ChatIcon-ScrollDown-Up") mark:SetWidth(20) mark:SetHeight(20) mark:SetPoint("RIGHT", b, "RIGHT", kind == "glue" and -10 or -2, kind == "glue" and 3 or 0)
  l = CreateFrame("Frame", nil, p)
  f.pages, f.pagesButton = l, b
  l:SetWidth(120) l:SetHeight(86) l:EnableMouse(true) T.Above(l, f, 40)
  l:SetBackdrop({bgFile = "Interface\\Tooltips\\UI-Tooltip-Background", edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border", tile = true, tileSize = 16, edgeSize = 16, insets = {left = 4, right = 4, top = 4, bottom = 4}})
  l:SetBackdropColor(.06, .05, .05, 1) l:SetBackdropBorderColor(.6, .5, .3)
  if down then l:SetPoint("TOPLEFT", b, "BOTTOMLEFT", 0, -2) else l:SetPoint("BOTTOM", b, "TOP", 0, 2) end
  l.rows = {}
  for i, name in ipairs({"General", "Performance", "Sounds"}) do
    local k = i
    l.rows[i] = T.Button(l, name, 100, 20, "flat", function() l:Hide() T.Leave(T.pages[k + 1]) end)
    l.rows[i]:SetPoint("TOPLEFT", l, "TOPLEFT", 10, 12 - i * 22)
  end
  l:Hide() l:SetScript("OnHide", function() l:Hide() end)
  return b
end
function T.StyleBar(p, w, h, kind, gap, down)
  local first, last
  for i = 1, table.getn(T.styles) do
    local s = T.styles[i]
    local b = T.Button(p, s[2], w, h, kind, function() T.Open(s[1]) end)
    if last then if down then b:SetPoint("TOP", last, "BOTTOM", 0, -(gap or 2)) else b:SetPoint("LEFT", last, "RIGHT", gap or 2, 0) end end
    first, last = first or b, b
  end
  return first
end
-- The place the character stands in: the character creation scene of their race.
local SCENES = {Human = "UI_Human", Dwarf = "UI_Dwarf", Gnome = "UI_Gnome", NightElf = "UI_NightElf", Orc = "UI_Orc", Troll = "UI_Orc", Tauren = "UI_Tauren", Scourge = "UI_Scourge", Goblin = "UI_Goblin", BloodElf = "UI_BloodElf", HighElf = "UI_BloodElf"}
function T.Scene(f)
  local _, race = UnitRace("player")
  local s = SCENES[race] or "UI_Human"
  local m = CreateFrame("Model", nil, f)
  m:SetAllPoints(f)
  local function load() m:SetModel("Interface\\Glues\\Models\\" .. s .. "\\" .. s .. ".mdx") m:SetCamera(0) m:SetSequence(0) end
  m:SetScript("OnShow", load)
  m:SetScript("OnUpdateModel", function() end)
  f.scene = m
  return m
end
function T.Beside(b, ...) if b then b:SetPoint(unpack(arg)) end end
function T.Above(f, base, n) f:SetFrameLevel(base:GetFrameLevel() + n) end

-- ------------------------------------------------------------------------------------------------ layouts
local PANEL = {bgFile = "Interface\\Tooltips\\UI-Tooltip-Background", edgeFile = "Interface\\Glues\\Common\\TextPanel-Border", tile = true, tileSize = 32, edgeSize = 32, insets = {left = 8, right = 4, top = 4, bottom = 8}}

-- 2004 character creation: banners with the species, arrows below, stories on the right
T.build.classic = function()
  local f = T.New("Classic", true)
  T.Scene(f)
  local stage = CreateFrame("Frame", nil, f) stage:SetAllPoints(f) T.Above(stage, f, 3)
  local m = T.Preview(f, stage)
  m:SetPoint("TOP", f, "TOP", 0, -40) m:SetPoint("BOTTOM", f, "BOTTOM", 0, -30) m:SetWidth(790) T.Above(m, f, 2) f.zoom, f.stage = -.4, {40, -30, 790}
  local logo = T.Text(stage, "GameFontNormalHuge", "Choose your tail") logo:SetPoint("TOP", f, "TOP", 0, -26)

  local p = CreateFrame("Frame", nil, stage)
  p:SetWidth(268) p:SetHeight(716) p:SetPoint("TOPLEFT", f, "TOPLEFT", 20, -20)
  p:EnableMouse(true)
  p:SetBackdrop(PANEL) p:SetBackdropColor(.05, .05, .08, .95) p:SetBackdropBorderColor(.5, .5, .5)      -- the same border as the boxes on the right: tiled, so it has no seams
  local bg = T.Tex(p, "BORDER", "Interface\\Glues\\CharacterCreate\\UI-CharacterCreate-Background")
  bg:SetPoint("TOPLEFT", p, "TOPLEFT", 9, -7) bg:SetPoint("BOTTOMRIGHT", p, "BOTTOMRIGHT", -7, 9) bg:SetVertexColor(.09, .09, .19)
  local ban = "Interface\\Glues\\CharacterCreate\\UI-CharacterCreate-Banners"
  local groups = {"Cats", "Dogs", "Critters", "Others"}
  for g = 1, 4 do
    local red = math.mod(g, 2) == 0
    -- the banner's slots are cut apart and put together again, one for each icon
    local function piece(y, h, from, to)
      local b = T.Tex(p, "ARTWORK", ban, 62, h, (red and 144 or 52) / 256, (red and 210 or 116) / 256, from / 512, to / 512)
      b:SetPoint("TOPLEFT", p, "TOPLEFT", 10 + (g - 1) * 62, -34 - y)
      return b
    end
    local b = piece(0, 5, 0, 5)
    local t = T.Text(p, "GameFontNormal", groups[g]) t:SetPoint("BOTTOM", b, "TOP", 0, 4)
    local n, all = 0, 0
    for i = 1, table.getn(OwOTailsPresets) do if OwOTailsPresets[i].group == groups[g] then all = all + 1 end end
    local step = math.min(45, 270 / all)      -- six fit; more get smaller
    for i = 1, table.getn(OwOTailsPresets) do
      if OwOTailsPresets[i].group == groups[g] then
        local ic = T.Icon(f, p, i, step - 3)
        local from = 5 + math.mod(n, 5) * 52
        ic:SetPoint("CENTER", piece(5 + n * step, step, from, from + 52), "CENTER", 0, 0)
        n = n + 1
      end
    end
    piece(5 + n * step, 43, 265, 308)
  end
  local lf = "Interface\\Glues\\CharacterCreate\\CharacterCreate-LabelFrame"
  local st = {w = 236, h = 28, arrows = "glue", font = "GameFontHighlightSmall", together = true, dy = -.5, swatch = 17, box = function(b)
    local l = T.Tex(b, "BACKGROUND", lf, 25, 58, 0, .1953125, 0, 1) l:SetPoint("LEFT", b, "LEFT", -12, -2)
    local r = T.Tex(b, "BACKGROUND", lf, 25, 58, .8046875, 1, 0, 1) r:SetPoint("RIGHT", b, "RIGHT", 10, -2)
    local c = T.Tex(b, "BACKGROUND", lf, 5, 58, .1953125, .8046875, 0, 1) c:SetPoint("LEFT", l, "RIGHT") c:SetPoint("RIGHT", r, "LEFT")
  end}
  T.Rows(f, p, st, "glue", function(r, i) r:SetPoint("TOP", p, "TOP", 0, -332 - i * 25.2) end)
  T.Dice(p, "Randomize", 146, 32, "glue"):SetPoint("BOTTOM", p, "BOTTOM", 0, 16)

  local s = CreateFrame("Frame", nil, stage)
  s:SetWidth(250) s:SetHeight(170) s:SetPoint("TOPRIGHT", f, "TOPRIGHT", -20, -24)
  s:SetBackdrop(PANEL) s:SetBackdropColor(.09, .09, .19) s:SetBackdropBorderColor(.5, .5, .5) s:EnableMouse(true)
  f.portrait = T.Tex(s, "OVERLAY", OwOTailsPresets[1].icon, 46, 46) f.portrait:SetPoint("TOPLEFT", s, "TOPLEFT", -4, 8)
  f.title = T.Text(s, "GameFontNormalLarge") f.title:SetPoint("TOPLEFT", s, "TOPLEFT", 50, -14)
  f.text = T.Text(s, "GameFontHighlight") f.text:SetPoint("TOPLEFT", s, "TOPLEFT", 18, -48) f.text:SetWidth(216) f.text:SetJustifyH("LEFT")
  local s2 = CreateFrame("Frame", nil, stage)
  s2:SetWidth(250) s2:SetHeight(248) s2:SetPoint("TOP", s, "BOTTOM", 0, -12)
  s2:SetBackdrop(PANEL) s2:SetBackdropColor(.09, .09, .19) s2:SetBackdropBorderColor(.5, .5, .5) s2:EnableMouse(true)
  T.Text(s2, "GameFontNormalLarge", "See it move"):SetPoint("TOPLEFT", s2, "TOPLEFT", 20, -16)
  T.PoseBar(f, s2, 200, 32, "glue", true):SetPoint("TOP", s2, "TOP", 0, -44)
  T.Text(s2, "GameFontNormalLarge", "Screen style"):SetPoint("TOPLEFT", s2, "TOPLEFT", 20, -112)
  T.StyleBar(s2, 150, 27, "glue", 0, true):SetPoint("TOP", s2, "TOP", 0, -134)
  local l = T.Turner(f, stage, -1) l:SetPoint("BOTTOM", f, "BOTTOM", -16, 14)
  T.Turner(f, stage, 1):SetPoint("LEFT", l, "RIGHT", -19, 0)
  T.Fader(f, stage):SetPoint("BOTTOMLEFT", p, "BOTTOMRIGHT", 14, 0)
  local back = T.Button(stage, "Back", 130, 34, "glue", T.Close) back:SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -50, 20)
  T.Beside(T.OptionsBar(f, stage, 130, 34, "glue"), "RIGHT", back, "LEFT", -14, 0)
  local ok = T.Button(stage, "Accept", 170, 40, "glue", T.Accept) ok:SetPoint("BOTTOM", back, "TOP", 0, 4)
  local none = T.NoTail(f, stage, 130, 34, "glue") none:SetPoint("BOTTOM", ok, "TOP", 0, 4)
  local mt, cd, ms, pr = T.Extras(stage, 150, 34, "glue") mt:SetPoint("BOTTOM", none, "TOP", 0, 4) ms:SetPoint("BOTTOM", mt, "TOP", 0, 0) cd:SetPoint("BOTTOM", ms, "TOP", 0, 0) pr:SetPoint("BOTTOM", cd, "TOP", 0, 0)
  return f
end

-- Modern: one tall panel on the right, sliders, thin gold lines
T.build.modern = function()
  local f = T.New("Modern", true)
  local shade = T.Tex(f, "BORDER", {1, 1, 1, 1}) shade:SetAllPoints(f) 
  f.Solid = function(a) shade:SetGradientAlpha("VERTICAL", .03, .03, .05, a, .13, .15, .2, a) end
  local stage = CreateFrame("Frame", nil, f) stage:SetAllPoints(f) T.Above(stage, f, 3)
  local m = T.Preview(f, stage)
  m:SetPoint("TOPLEFT", f, "TOPLEFT", 0, -50) m:SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -380, 70) f.zoom = -.75 T.Above(m, f, 2)
  local p = CreateFrame("Frame", nil, stage)
  p:SetWidth(380) p:SetPoint("TOPRIGHT", f, "TOPRIGHT") p:SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT") p:EnableMouse(true)
  local bg = T.Tex(p, "BACKGROUND", {.05, .045, .04, .92}) bg:SetAllPoints(p)
  local line = T.Tex(p, "ARTWORK", {.75, .6, .3, .9}, 2, 2) line:SetPoint("TOPLEFT", p, "TOPLEFT") line:SetPoint("BOTTOMLEFT", p, "BOTTOMLEFT")
  f.title = T.Text(p, "GameFontNormalHuge") f.title:SetPoint("TOPLEFT", p, "TOPLEFT", 24, -22)
  f.text = T.Text(p, "GameFontHighlightSmall") f.text:SetPoint("TOPLEFT", f.title, "BOTTOMLEFT", 0, -6) f.text:SetWidth(336) f.text:SetHeight(26) f.text:SetJustifyH("LEFT") f.text:SetJustifyV("TOP")
  for i = 1, table.getn(OwOTailsPresets) do
    T.Icon(f, p, i, 34):SetPoint("TOPLEFT", p, "TOPLEFT", 24 + math.mod(i - 1, 9) * 37.8, -88 - math.floor((i - 1) / 9) * 44)
  end
  local function rule(y) local t = T.Tex(p, "ARTWORK", {.75, .6, .3, .35}, 336, 1) t:SetPoint("TOPLEFT", p, "TOPLEFT", 24, y) end
  local st = {w = 336, h = 27, arrows = "flat", font = "GameFontNormal", valuefont = "GameFontHighlight", side = true, labelw = 116,
    box = function(b) local t = T.Tex(b, "BACKGROUND", {1, 1, 1, .05}) t:SetAllPoints(b) end,
    slider = function(s)
      local bar = T.Tex(s, "BACKGROUND", {1, 1, 1, .18}, 1, 3) bar:SetPoint("LEFT", s, "LEFT") bar:SetPoint("RIGHT", s, "RIGHT")
      local t = T.Tex(s, "ARTWORK", {1, .82, .35, 1}, 8, 16) s:SetThumbTexture(t)
    end}
  rule(-236)
  T.Rows(f, p, st, "flat", function(r, i) r:SetPoint("TOPLEFT", p, "TOPLEFT", 24, -241 - i * 28.4 - (i > 0 and 8 or 0)) end)
  rule(-273)
  T.Dice(p, "Randomize", 164, 24, "flat"):SetPoint("BOTTOMLEFT", p, "BOTTOMLEFT", 24, 60)
  T.NoTail(f, p, 164, 24, "flat"):SetPoint("BOTTOMRIGHT", p, "BOTTOMRIGHT", -20, 60)
  local mt, cd, ms, pr = T.Extras(p, 164, 24, "flat") mt:SetPoint("BOTTOMLEFT", p, "BOTTOMLEFT", 24, 88) ms:SetPoint("BOTTOMRIGHT", p, "BOTTOMRIGHT", -20, 88) cd:SetPoint("BOTTOMLEFT", p, "BOTTOMLEFT", 24, 116) pr:SetPoint("BOTTOMRIGHT", p, "BOTTOMRIGHT", -20, 116)
  T.Button(p, "Cancel", 164, 34, "flat", T.Close):SetPoint("BOTTOMLEFT", p, "BOTTOMLEFT", 24, 22)
  T.Button(p, "Accept", 164, 34, "flat", T.Accept):SetPoint("BOTTOMRIGHT", p, "BOTTOMRIGHT", -20, 22)
  local pose = T.PoseBar(f, stage, 200, 28, "flat") pose:SetPoint("BOTTOM", f, "BOTTOM", -190, 26)
  T.Beside(T.OptionsBar(f, stage, 100, 28, "flat"), "LEFT", pose, "RIGHT", 8, 0)
  T.StyleBar(stage, 96, 22, "flat", 6):SetPoint("TOPLEFT", f, "TOPLEFT", 20, -18)
  T.Fader(f, stage):SetPoint("TOPLEFT", f, "TOPLEFT", 446, -19)
  return f
end

-- Turtle's barbershop: its own frame art and banner over the character creation scene
T.build.barber = function()
  local f = T.New("Barber", true)
  T.Scene(f)
  local stage = CreateFrame("Frame", nil, f) stage:SetAllPoints(f) T.Above(stage, f, 3)
  local m = T.Preview(f, stage)
  m:SetPoint("TOP", f, "TOP", 0, -150) m:SetPoint("BOTTOM", f, "BOTTOM", 0, -30) m:SetWidth(790) T.Above(m, f, 2) f.zoom, f.stage = -.9, {150, -30, 790}   -- the head and ears stay under the banner
  local art, bart = "Interface\\Barbershop\\UI-Barbershop", "Interface\\Barbershop\\UI-Barbershop-Banner"
  local ban = CreateFrame("Frame", nil, stage) ban:SetWidth(381) ban:SetHeight(210) ban:SetPoint("TOP", f, "TOP", 2, 5)
  T.Tex(ban, "BACKGROUND", bart, nil, nil, 0, .744, 0, .82):SetAllPoints(ban)
  f.title = ban:CreateFontString(nil, "OVERLAY") f.title:SetFont("Fonts\\FRIZQT__.TTF", 16) f.title:SetTextColor(1, .82, 0) f.title:SetShadowOffset(1, -1)
  f.title:SetPoint("TOP", ban, "TOP", 0, -101)
  -- the frame art cut in three, so the middle can grow
  local function board(w, h)
    local b = CreateFrame("Frame", nil, stage) b:SetWidth(w) b:SetHeight(h) b:EnableMouse(true)
    local k = w / 265
    local t = T.Tex(b, "BACKGROUND", art, w, 82 * k, 0, .5176, 0, .16) t:SetPoint("TOP", b, "TOP")
    local d = T.Tex(b, "BACKGROUND", art, w, 89 * k, 0, .5176, .45, .6235) d:SetPoint("BOTTOM", b, "BOTTOM")
    local c = T.Tex(b, "BACKGROUND", art, w, 1, 0, .5176, .16, .45) c:SetPoint("TOP", t, "BOTTOM") c:SetPoint("BOTTOM", d, "TOP")
    return b
  end
  local p = board(330, 610) p:SetPoint("RIGHT", f, "RIGHT", -40, -20)
  local st = {w = 208, h = 30, arrows = "book", font = "GameFontHighlightSmall", box = function(b) local t = T.Tex(b, "BACKGROUND", {.12, .07, .02, .55}) t:SetPoint("TOPLEFT", b, "TOPLEFT", 0, -3) t:SetPoint("BOTTOMRIGHT", b, "BOTTOMRIGHT", 0, 3) end}
  T.Rows(f, p, st, "panel", function(r, i) r:SetPoint("TOP", p, "TOP", 0, -72 - i * 29.4) end)
  T.Dice(p, "Random", 86, 24, "panel"):SetPoint("BOTTOM", p, "BOTTOM", -46, 106)
  T.NoTail(f, p, 86, 24, "panel"):SetPoint("BOTTOM", p, "BOTTOM", 46, 106)
  T.Button(p, "Okay", 86, 24, "panel", T.Accept):SetPoint("BOTTOM", p, "BOTTOM", -46, 78)
  T.Button(p, "Exit", 86, 24, "panel", T.Close):SetPoint("BOTTOM", p, "BOTTOM", 46, 78)
  local q = board(330, 480) q:SetPoint("LEFT", f, "LEFT", 40, -20)
  for i = 1, table.getn(OwOTailsPresets) do
    T.Icon(f, q, i, 31):SetPoint("TOPLEFT", q, "TOPLEFT", 65 + math.mod(i - 1, 6) * 34, -78 - math.floor((i - 1) / 6) * 36)
  end
  local mt, cd, ms, pr = T.Extras(q, 102, 24, "panel") mt:SetPoint("BOTTOM", q, "BOTTOM", -53, 148) ms:SetPoint("BOTTOM", q, "BOTTOM", 53, 148) cd:SetPoint("BOTTOM", q, "BOTTOM", -53, 174) pr:SetPoint("BOTTOM", q, "BOTTOM", 53, 174)
  f.text = q:CreateFontString(nil, "OVERLAY") f.text:SetFont("Fonts\\FRIZQT__.TTF", 11) f.text:SetTextColor(.16, .09, .02)
  f.text:SetWidth(196) f.text:SetPoint("BOTTOM", q, "BOTTOM", 0, 78) f.text:SetHeight(64)
  local pose = T.PoseBar(f, stage, 200, 24, "panel") pose:SetPoint("BOTTOM", f, "BOTTOM", 0, 18)
  T.Beside(T.OptionsBar(f, stage, 96, 24, "panel"), "LEFT", pose, "RIGHT", 6, 0)
  T.StyleBar(stage, 90, 22, "panel", 4):SetPoint("TOPLEFT", f, "TOPLEFT", 16, -14)
  T.Fader(f, stage):SetPoint("TOPLEFT", f, "TOPLEFT", 20, -44)
  return f
end

-- A small window you can move, with the world still visible
T.build.window = function()
  local f = T.New("Window", false)
  f:SetWidth(720) f:SetHeight(560) f:SetPoint("CENTER", UIParent, "CENTER", 0, 10)
  f:SetBackdrop({bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background", edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border", tile = true, tileSize = 32, edgeSize = 32, insets = {left = 11, right = 12, top = 12, bottom = 11}})
  f:SetMovable(true) f:SetClampedToScreen(true) f:RegisterForDrag("LeftButton")
  f:SetScript("OnDragStart", function() this:StartMoving() end)
  f:SetScript("OnDragStop", function() this:StopMovingOrSizing() end)
  local head = T.Tex(f, "ARTWORK", "Interface\\DialogFrame\\UI-DialogBox-Header", 280, 64) head:SetPoint("TOP", f, "TOP", 0, 12)
  T.Text(f, "GameFontNormal", "OwO Tails"):SetPoint("TOP", head, "TOP", 0, -14)
  local x = CreateFrame("Button", nil, f, "UIPanelCloseButton") x:SetPoint("TOPRIGHT", f, "TOPRIGHT", -5, -5) x:SetScript("OnClick", T.Close)
  T.Beside(T.OptionsBar(f, f, 96, 20, "panel", true), "TOPLEFT", f, "TOPLEFT", 22, -14)
  local INSET = {bgFile = "Interface\\Tooltips\\UI-Tooltip-Background", edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border", tile = true, tileSize = 16, edgeSize = 16, insets = {left = 4, right = 4, top = 4, bottom = 4}}
  local v = CreateFrame("Frame", nil, f) v:SetWidth(320) v:SetHeight(330) v:SetPoint("TOPLEFT", f, "TOPLEFT", 22, -36)
  v:SetBackdrop(INSET) v:SetBackdropColor(.05, .05, .08, 1)
  v:SetBackdropBorderColor(.5, .5, .5)
  local m = T.Preview(f, v) m:SetPoint("TOPLEFT", v, "TOPLEFT", 5, -5) m:SetPoint("BOTTOMRIGHT", v, "BOTTOMRIGHT", -5, 5) T.Above(m, v, 1)
  T.PoseBar(f, f, 200, 22, "panel"):SetPoint("TOP", v, "BOTTOM", 0, -4)
  for i = 1, table.getn(OwOTailsPresets) do
    T.Icon(f, f, i, 23):SetPoint("TOPLEFT", v, "BOTTOMLEFT", math.mod(i - 1, 13) * 24.7, -32 - math.floor((i - 1) / 13) * 30)
  end
  f.title = T.Text(f, "GameFontNormalLarge") f.title:SetPoint("TOPLEFT", f, "TOPLEFT", 360, -38)
  f.text = T.Text(f, "GameFontHighlightSmall") f.text:SetPoint("TOPLEFT", f.title, "BOTTOMLEFT", 0, -4) f.text:SetWidth(330) f.text:SetHeight(26) f.text:SetJustifyH("LEFT") f.text:SetJustifyV("TOP")
  local st = {w = 336, h = 28, arrows = "book", font = "GameFontNormalSmall", valuefont = "GameFontHighlightSmall", side = true, labelw = 96, slider = function(s)
    s:SetBackdrop({bgFile = "Interface\\Buttons\\UI-SliderBar-Background", edgeFile = "Interface\\Buttons\\UI-SliderBar-Border", tile = true, tileSize = 8, edgeSize = 8, insets = {left = 3, right = 3, top = 6, bottom = 6}})
    s:SetThumbTexture("Interface\\Buttons\\UI-SliderBar-Button-Horizontal")
  end}
  T.Rows(f, f, st, "panel", function(r, i) r:SetPoint("TOPLEFT", f, "TOPLEFT", 358, -88 - i * 28.8) end)
  T.StyleBar(f, 82, 22, "panel", 2):SetPoint("BOTTOMLEFT", f, "BOTTOMLEFT", 20, 20)
  T.Dice(f, "Randomize", 82, 22, "panel"):SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -188, 52)
  T.NoTail(f, f, 82, 22, "panel"):SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -104, 52)
  local mt, cd, ms, pr = T.Extras(f, 100, 22, "panel") mt:SetPoint("BOTTOMLEFT", f, "BOTTOMLEFT", 20, 52) ms:SetPoint("LEFT", mt, "RIGHT", 4, 0) cd:SetPoint("LEFT", ms, "RIGHT", 4, 0) pr:SetPoint("LEFT", cd, "RIGHT", 4, 0)
  T.Button(f, "Accept", 82, 22, "panel", T.Accept):SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -104, 20)
  T.Button(f, "Cancel", 82, 22, "panel", T.Close):SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -20, 20)
  return f
end

-- ------------------------------------------------------------------------------------------------ open
function T.Open(style)
  if not T.build[style] then style = OwOTailLoad("style") end
  if not T.build[style] then style = "classic" end
  local old = T.shown
  if not old then
    local saved = T.Saved()
    local code = saved or T.Default()
    T.look = T.Decode(code) or T.Decode(T.Default()) or T.Decode(OwOTailsPresets[1].code)
    if code == "0" then T.look.when, T.look.ear, T.look.collar = 2, 0, 0 end      -- ears chosen from here on come without a tail
    T.off, T.before = T.Off(), nil
    T.look.own = saved and 1 or 0
    T.PickLists()      -- the body may be another one than at login
    T.LoadMixes() T.stamp = T.Stamp()
  end
  if T.codebox then T.codebox:Hide() end if T.looksbox then T.looksbox:Hide() end if T.soundbox then T.soundbox:Hide() end if T.creditsframe then T.creditsframe:Hide() end if T.catabox then T.catabox:Hide() end
  T.shown = nil          -- switching layouts keeps the edits
  if old then old:Hide() end
  if not T.frames[style] then T.frames[style] = T.build[style]() end
  OwOTailSave("style", style)
  T.shown = T.frames[style]
  T.Veil()
  T.shown:Show() T.escape:Show()
  T.Fade(T.shown)
  T.Face(T.shown, T.tab == 2 or T.tab == 3 or T.tab >= 5)
  T.SetOwn(T.tauren and (not T.cata or T.form.wolf == 0))      -- a tauren starts with what they are now
  if T.tab >= 6 and not T.cata and not (T.tab == 7 and T.tauren) then T.tab = 1 end
  T.SetPose(T.pose)
  if T.tab >= 5 and (T.IsOwn() and T.HideCode() or T.SkinCode()) ~= "" then T.skinat, T.skinend = GetTime() + .1, GetTime() + 6 end
end

SLASH_OWOWAG1 = "/wag"
SlashCmdList["OWOWAG"] = function() OwOTailWag("player", "wag", 5, 1) if T.sync then T.sync.Wag() end end
-- The game has /purr, /bark and /pat. These say what they do as a custom emote, which every OwO Tails nearby hears (sync.lua).
SLASH_OWOPET1, SLASH_OWOMEOW1, SLASH_OWOPANT1, SLASH_OWOHOWL1, SLASH_OWOHOWL2 = "/pet", "/meow", "/pant", "/howl", "/awoo"
SlashCmdList["OWOHOWL"] = function() SendChatMessage("howls.", "EMOTE") end
SlashCmdList["OWOPET"] = function() DoEmote("PAT") end
SlashCmdList["OWOMEOW"] = function() SendChatMessage("meows.", "EMOTE") end
SlashCmdList["OWOPANT"] = function() SendChatMessage("pants happily.", "EMOTE") end
-- The secret word itself is not in here, only what it adds up to.
function T.Sum(m)
  local a, b = 7, 11
  for i = 1, string.len(m) do local c = string.byte(m, i) a, b = math.mod(a * 131 + c, 2147483647), math.mod(b * 137 + c, 2147483629) end
  return a, b
end
function T.IsSecret(m) local a, b = T.Sum(m) return a == 1495592536 and b == 690609824 end
function T.UnlockWith(m)
  local a, b = T.Sum(m)
  for n, k in pairs(T.passes) do if a == k[1] and b == k[2] then
    local had = T.opened[n] T.opened[n] = true
    local s = "" for o in pairs(T.opened) do s = s .. o .. " " end OwOTailSave("unlocked", s)
    if T.shown then T.Refresh() end
    return DEFAULT_CHAT_FRAME:AddMessage("OwO Tails: " .. (had and "the Chimera is unlocked already." or "you unlocked the Chimera!") .. " Its heads are on the Race tab of /tails, for the Cataclysm worgen. It isn't finished yet.", .82, .55, .9)
  end end
  DEFAULT_CHAT_FRAME:AddMessage("OwO Tails: " .. (m == "" and "/tails unlock <passphrase>" or "that isn't a passphrase."), .82, .55, .9)
end
function T.Unlock()
  if not T.secret then
    T.secret = true OwOTailSave(T.Key() .. ".secret", "1")
    T.Personal() T.Close()
    for _, n in ipairs({"Classic", "Modern", "Barber", "Window"}) do local f = getglobal("OwOTails" .. n) if f then f:Hide() setglobal("OwOTails" .. n, nil) end end
    T.frames = {}      -- the screens are built again, with one more tail
  end
  DEFAULT_CHAT_FRAME:AddMessage("OwO Tails: you found the Mishi set! Its tail, fur and ears are now on this character's lists.", .82, .55, .9)
  if not T.shown then T.Open("") end
  for _, p in ipairs(OwOTailsPresets) do if p.secret then T.Use(p.code) end end
end
SLASH_OWOTAILS1, SLASH_OWOTAILS2 = "/tails", "/owotails"
SlashCmdList["OWOTAILS"] = function(m)
  m = string.lower(m or "")
  if m == "test" and OwOTailTest then return OwOTailTest.Open() end
  if m == "guild" and T.sync then return T.sync.List() end
  if m == "news" and T.News then return T.News() end
  if m == "version" then return DEFAULT_CHAT_FRAME:AddMessage("OwO Tails " .. T.version .. T.beta .. ", build " .. OwOTailBuild(), .82, .55, .9) end
  if T.Debug and (m == "debug" or string.sub(m, 1, 6) == "debug ") then return T.Debug(string.sub(m, 7)) end
  if m == "credits" then return T.Credits() end
  if T.IsSecret(m) then return T.Unlock() end
  local _, _, key = string.find(m, "^unlock%s*(.-)%s*$") if key then return T.UnlockWith(key) end
  if T.shown and m == "" then T.Close() else T.Open(m) end
end

for name, code in pairs(OwOTailsDefaults) do OwOTailDefault(name, code) end
T.Wear(T.Saved())
T.WearForm(true)
