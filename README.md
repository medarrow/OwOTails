# OwO Tails

Furry tails for your character in the WoW 1.12.1 client (Turtle WoW 1.18.1). Everybody in the guild **OwO** has
one, and everybody who has the mod sees them.

![The customization screen](docs/menu.jpg)

- **23 tails** to start from (cats, dogs, critters, lizards, a bunny puff, bone and zombie...), then change the shape, markings, colours,
  length, thickness, bushiness, angle, swing and gravity.
- **They move:** tails swing with physics of their own, stay out of your legs and the ground, lie on your mount's back, float in the water, and curl around you when you
  sit or lie down, on chairs too.
- **They wag:** by themselves now and then, with `/wag`, and when somebody uses an emote like `/hug` or `/pat` on you. They
  puff up at a `/growl` and droop after a `/slap`.
- **Automatic tails:** every member of OwO has a tail that suits their race, class, hair and skin until they pick their own,
  also those who don't have the mod. Everybody sees the same one.
- **Ears** too, if you like: cat, fox, wolf, bunny, mouse, floppy, deer or snow leopard. You can size, move, turn and
  tilt them. They fit every race and hair style, twitch now and then, lie flat or hang with your mood, and stand on top
  of a helmet. You can hide your character's own ears, and wear ears without a tail.
- **Druid forms:** druids and shamans can keep their own tail in cat, bear, travel form, as a ghost wolf and so on, in place of the form's (Habits tab).
- **Collars:** plain, with studs or with spikes, with a round bell or a cowbell and a name plate or a tag. Bell and tag swing as you
  move, the bell jingles, and you can write your own text on the plate, in eight fonts and finishes. They fit the neck of every race.
- **Worgen:** `/worgen` or the Race tab turns you into one, with a matching tail, and by itself in combat if you like. Guild
  members with the mod see it too. There are four plain furs from 2004 and five from Northrend in armour of their own, with models
  that Turtle WoW already has, and the **Cataclysm** worgen, which wears your own gear and has furs, faces, manes, ears and beards to
  choose from. It needs one [extra step](#the-cataclysm-worgen). It is only a look.
  Druids and shamans can choose to stay a worgen when they shapeshift.
  With **Running Wild** you run on all fours instead of sitting on your mount: choose it on the Race tab, or type `/worgen runwild`.
  It can also start whenever you move clearly faster than a normal run, as with Sprint (`/worgen runwild fast`), and `/worgen runwild force` does it all the time. If you installed the Cataclysm worgen before 0.7.0, install it once more for this.
- **Furs and eyes of your own** for the Cataclysm worgen. The Skin tab has patterns such as fox, tiger, snow leopard, husky or
  Hellhound in colours you mix yourself, and underwear with patterns; the Face tab has the eyes: iris, pupil, white and a glow,
  and makeup: nose colour, eyeshadow, eyeliner, brows, lips, blush, freckles and more. Its ears can be shaped and coloured too.
  Others with this version see them, and can choose to see all of them, only the lore-friendly ones, or none.
- **Four screens** to pick from: 2004 character creation, modern, barbershop and a small window.
  The backdrop of the full screens can fade to show the game world.
  Drag to turn your character, right-drag (or Shift and drag) to move it, and use the wheel to zoom.
- **Match colours** gives the tail your character's own colours, **Match shape** a kind of tail that suits your race and
  class. **Randomize** changes the lines you see on the current tab, and nothing else. Small padlocks keep a line as it
  is when you press one of the three. **Tail code** lets you copy your design or paste a
  friend's.
- **Edge and Reach**: two sliders that make the borders of a pattern sharp or soft and its markings smaller or larger.
- **Claws** in a colour of your own, for hands and feet together (Skin tab).
- **Presets** keep whole looks under a name, with a small portrait: tail, ears, collar, habits, worgen, face and fur.
  They work on all your characters, you can load just some parts of one, and **Copy code** gives a friend the whole look.
- Low-poly tails in the style of the original models, or smooth **HD tails** in the options.

It only changes what players with the mod see. The game itself is not touched.

## Install

You need a client that loads DLLs from `dlls.txt`, through [VanillaFixes](https://github.com/hannesmann/vanillafixes).
`customassets.dll` is not needed: OwO Tails loads its own models. The two work side by side. If you only added it for
OwO Tails 0.1.0 you can take it out of `dlls.txt`; keep it if you use other loose files in `Data` or patches with long names.

**The easy way:** [OwO Craft](https://medarrow.github.io/OwOCraft/), our mod updater for Windows, Mac and Linux. Tick OwO Tails and press the button. It finds your game folder,
adds the line to `dlls.txt`, can get the [Cataclysm worgen](#the-cataclysm-worgen) too, and keeps the mod up to date. It needs no GitHub account or token.

**By hand:**

1. Close the game.
2. Unzip the whole download into your game folder, the one with `WoW.exe`. If Windows asks, replace the files.
   Everything lands in its place.
3. The first time only: open `dlls.txt` there and add a line with `OwOTails.dll`.
4. Start the game the way you normally do. VanillaFixes may ask once if you want to load the new DLL.

The models, icons and sounds are in `Interface\AddOns\OwOTails`, because the game can only read them from there. They are
inside the DLL too: if some are missing or old, it writes them again when the game starts.

To update, unzip the new download over the old one. If you had 0.1.0 you can delete `Data\OwOTails`: it isn't used any more. To remove the
mod, delete its line in `dlls.txt`, `OwOTails.dll`, `OwOTails.ini` and `Interface\AddOns\OwOTails`.

### The Cataclysm worgen

In [OwO Craft](https://medarrow.github.io/OwOCraft/), tick **Cataclysm worgen** on the Client page. Or, in the game, the grey **Worgen** button on the Race tab explains
a short way to get it, with a link to copy. The steps for the small program in the zip are below.

Its models, furs, helmets and voices are Blizzard's, so they are not part of OwO Tails. These programs fetch them
from another project on GitHub, [mod-worgoblin](https://github.com/heyitsbench/mod-worgoblin), and make them fit this client. You do
this once, and an update of OwO Tails doesn't undo it.

1. Close the game.
2. Start `OwOTails-Worgen.exe` in your game folder, next to `WoW.exe`. It isn't signed, so Windows may say it protected
   your PC: "More info", then "Run anyway".
3. Check that the first line shows your game folder, and press **Install**. It downloads about 56 MB.
4. When it says "Done", start the game, type `/tails` and open the **Worgen** tab. The **Cataclysm** button isn't grey any more.

If the download doesn't work, get the [whole project as a zip](https://github.com/heyitsbench/mod-worgoblin/archive/refs/heads/master.zip)
(it is large), choose "I have that project as a zip already", pick the zip and press **Install**.

Without this step everything else works, and you see a guildmate's Cataclysm worgen as the nearest Northrend one. To take it out again,
delete the folder `Interface\AddOns\OwOTails\worgen`, and `Worgen_M.m2` and `Worgen_F.m2` in `Interface\AddOns\OwOTails\models`.

## Use

- `/tails`, the minimap button or the button on the character sheet opens the screen. Press **Accept** to keep your tail.
- `/wag` wags your tail.
- `/purr`, `/meow`, `/bark`, `/pant` and `/howl` can be heard by everybody near you who has OwO Tails, from where you stand and
  fading with distance. So can typing "meow", "purr", "woof" or "awooo" in say, yell or guild chat. `/pat` or `/pet` somebody and a cat purrs,
  a dog pants. /say is quieter and closer, /yell carries further. "Voice" on the Habits tab chooses for your character, or keeps it quiet, and "Sounds" lets
  you listen to them and tick as many as you like for each kind and for the bells: recordings, the game's own animals, or generated ones. The
  arrow beside a sound shows its variations. Each time one of the ticked ones is picked at random, the same one for everybody who hears it.
  The options choose what you hear.
- A paw shows when your mouse is over somebody who has OwO Tails too. The options have it as the cursor, on the tooltip, or off, and
  three paws to choose from.
- `/tails news` shows what changed. OwO Tails tells you when somebody in your guild has a newer version (it can't look on
  the internet itself). Beta versions are not announced.
- `/tails debug` (`on`, `off`) shows the hidden messages to and from your guild in your own chat window, and `/tails debug sound` where
  each sound comes from: its type, distance and volume, with a mark in the world if AVR's `avr.dll` is loaded. Off again after a reload.
- `/tails guild` lists the guild members, and the players outside your guild, whose tails you have received.
- Escape > Options (or the **Options** button in the tail screens) has an **OwO Tails** category: **General** (what to show, the paw, buttons), **Performance** (sharp textures, the size of worgen skins, how many tails, how
  far, physics, HD tails) and **Sounds** (whose bells and voices you hear, how loud, how far, and how quickly they fade with distance).

**Sharing:** your tail code goes out as a hidden addon message on the guild channel when you log in, press Accept, or
somebody else logs in and asks. It can take up to 40 seconds to arrive. Your client remembers the last tail of every guild
member, so you see it right away the next time, also for members who are not running the mod just then.
`/wag` is sent the same way. Automatic tails are not sent at all: every client works them out by itself.

**Outside your guild:** players in other guilds, or in none, see each other's tails too. Your look goes out once on the LFT channel (hidden from chat by default, and used by other addons too) after you log in or
change it, and to your party or raid. Somebody who logged in after you gets it as a hidden private message once you see them. Options > OwO Tails > General
chooses whose tails you see (everyone, friends and guild, or guild only) and whether you see what strangers wrote on their collar. Players on your
ignore list are silent, and their collar says IGNORED.

**No tail, please:** press **No tail** and Accept. Ears and a collar stay if you chose them, so you can have ears without a tail. Members without the mod can have `[notail]` in their public guild note.

If something goes wrong, add this to `OwOTails.ini` next to `WoW.exe`, restart, and look in `OwOTails.log`:

```ini
[debug]
log=1
```

## Build

Run `build.cmd` with Visual Studio 2022 (C++) installed. The result is `build\OwOTails.dll`, with the models, patterns and
icons from `assets` inside. `installer\build.cmd` makes `build\OwOTails-Worgen.exe` with the C# compiler that is part of Windows.

Hooks use [MinHook](https://github.com/TsudaKageyu/minhook) (BSD licence, in `external`).

## Credits

Who made the sounds and code used here: [CREDITS.md](CREDITS.md). One recording, the dog panting, may not be used commercially. In the game, `/tails credits` or
"Credits" in the Sounds box and the options shows who made the sounds and painted the skins.
