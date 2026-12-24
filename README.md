# OwO Tails

Furry tails for your character in the WoW 1.12.1 client (Turtle WoW 1.18.1). Everybody in the guild **OwO** has
one, and everybody who has the mod sees them.

![The customization screen](docs/menu.jpg)

- **21 tails** to start from (cats, dogs, critters, lizards, a bunny puff...), then change the shape, markings, colours,
  length, thickness, bushiness, angle and swing.
- **They move:** tails swing with physics of their own, stay out of your legs and the ground, and curl around you when you
  sit or lie down.
- **They wag:** by themselves now and then, with `/wag`, and when somebody uses an emote like `/hug` or `/pat` on you. They
  puff up at a `/growl` and droop after a `/slap`.
- **Automatic tails:** every member of OwO has a tail that suits their race, class, hair and skin until they pick their own,
  also those who don't have the mod. Everybody sees the same one.
- **Ears** too, if you like: cat, fox, wolf, bunny, mouse, floppy, deer or snow leopard. You can size, move, turn and
  tilt them. They fit every race and hair style, twitch now and then, lie flat or hang with your mood, and stand on top
  of a helmet. You can hide your character's own ears, and wear ears without a tail.
- **Four screens** to pick from: 2004 character creation, modern, barbershop and a small window.
- **Match my hair** gives the tail your character's own colours. **Tail code** lets you copy your design or paste a
  friend's.
- Low-poly tails in the style of the original models, or smooth **HD tails** in the options.

It only changes what players with the mod see. The game itself is not touched.

## Install

You need a client that loads DLLs from `dlls.txt`, through [VanillaFixes](https://github.com/hannesmann/vanillafixes).
`customassets.dll` is not needed: OwO Tails loads its own models. The two work side by side. If you only added it for
OwO Tails 0.1.0 you can take it out of `dlls.txt`; keep it if you use other loose files in `Data` or patches with long names.

1. Close the game.
2. Unzip `OwOTails.dll` into your game folder, next to `WoW.exe`.
3. Open `dlls.txt` there and add a line with `OwOTails.dll`.
4. Start the game the way you normally do. VanillaFixes may ask once if you want to load the new DLL.

Everything is inside the DLL. When the game starts it writes the models and icons to `Interface\AddOns\OwOTails`, because
the game can only read them from there.

To update, replace `OwOTails.dll`. If you had 0.1.0 you can delete `Data\OwOTails`: it isn't used any more. To remove the
mod, delete its line in `dlls.txt`, `OwOTails.dll`, `OwOTails.ini` and `Interface\AddOns\OwOTails`.

## Use

- `/tails`, the minimap button or the button on the character sheet opens the screen. Press **Accept** to keep your tail.
- `/wag` wags your tail.
- `/tails guild` lists the guild members whose tails you have received.
- Escape > Options has an **OwO Tails** page: how many tails to show, how far, physics, HD tails, buttons.

**Sharing:** your tail code goes out as a hidden addon message on the guild channel when you log in, press Accept, or
somebody else logs in and asks. It can take up to 40 seconds to arrive. Your client remembers the last tail of every guild
member, so you see it right away the next time, also for members who are not running the mod just then.
`/wag` is sent the same way. Nothing else is sent,
and nobody outside your guild gets it. Automatic tails are not sent at all: every client works them out by itself.

**No tail, please:** press **No tail** and Accept. Members without the mod can have `[notail]` in their public guild note.

If something goes wrong, add this to `OwOTails.ini` next to `WoW.exe`, restart, and look in `OwOTails.log`:

```ini
[debug]
log=1
```

## Build

Run `build.cmd` with Visual Studio 2022 (C++) installed. The result is `build\OwOTails.dll`, with the models, patterns and
icons from `assets` inside.

Hooks use [MinHook](https://github.com/TsudaKageyu/minhook) (BSD licence, in `external`).
