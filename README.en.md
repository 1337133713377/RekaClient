<p align="center"><img src="docs/logo.png" width="128" alt=""></p>
<h1 align="center">Rekaclient</h1>
<p align="center">A free client for Minecraft Bedrock on Windows: information on the screen, settings for more FPS and a menu inside the game.<br><a href="README.md">Version française</a></p>

> [!NOTE]
> Rekaclient is a **modified version of [Flarial Client](https://github.com/flarialmc/dll-oss)**, changed since 27 December 2026. The Flarial team did not make it and does not support it: please do not report the problems of Rekaclient to them.
> This is not an official Minecraft product. It is not approved by or associated with Mojang or Microsoft.

## Install

1. Download `Rekaclient.exe` from the [releases](../../releases).
2. Open it and click **Play**: the game starts and the client loads by itself.
3. Once you are in a world, press **K** to open the menu.

The menu is in French or in English, like your Windows. You can choose the language in its settings.

In the menu, "Move the HUD" (or the **L** key) lets you move the modules with the mouse. The wheel changes their size, a right click opens their settings.

**Updates:** the launcher looks for new versions when it opens, then every 6 hours. When there is one, an **Update** button appears under "Play": a click installs it and starts Rekaclient again. You can also look for one now in the settings. Nothing is installed without you, and your settings are kept. This button does not exist before 1.2.0: download the new version by hand one last time.

**Does Windows show a warning?** That is expected: the program is not signed, because signatures cost money. Some antivirus programs are also wary of clients, since they load into a running game. The code is public: you can read it and [build it yourself](#build).

**To remove it**, delete `Rekaclient.exe` and the folder `%LOCALAPPDATA%\Rekaclient`. In the game, also delete the "Rekaclient" packs (**Settings → Storage → Resource Packs**).

## Cosmetics

<p align="center"><img src="docs/launcher.png" width="720" alt="The Cosmetics page of Rekaclient"></p>

Open the **Cosmetics** page of Rekaclient, choose what you like, then click **Play**. There are more than 370 of them, and a search to find them:

- **Knives** instead of the swords: the **karambit**, the **butterfly** and the **M9 bayonet**, in real 3D, with 49 skins and their animations (taking it out, looking at it and striking). Sneak to inspect the knife, or choose a key (from Minecraft 1.26.70). A colored part always shows what the sword is made of.
  - **Hold it like in CS2**: your arm, with your skin, holds the knife. Turn it off to hold it like a sword, without the arm.
  - **Size of the knife**: from 60 % to 200 %. It grows around the fist, so the handle stays in your hand.
  - **FOV of the hands**: from 50° to 100°, for everything that you hold. The one of the game is 70°. A double click on the slider goes back to it.
- **Wings** that beat faster when you run or glide, **objects that turn around your head**, **hats**, **face** (glasses, masks, beard), **capes**, **back** (katanas, jetpack, guitar, tails), **auras** and **companions**.
- **Your own cape**: in **Capes**, click "Your Own Cape" and choose a picture on your PC.
- **Outfits**: keep up to 12 of them and change with one click. **Copy the code** gives a line to send to a friend, who puts it on with **Paste a code**.
- A **title screen** with our name and a night landscape. It is on by default: you can turn it off in the settings of Rekaclient.

What to know:

- **Only you can see them.** The other players see your skin and your normal sword.
- The game reads the cosmetics when it starts: after a change, close Minecraft and start it again from Rekaclient. The "Cosmetics" page of the menu in the game also saves your choices for the next time.
- The knives work from version 1.20 of the game. The rest, with the CS2 hold and the FOV of the hands, needs 1.26.70: before that, turn off **Hold it like in CS2**.
- They are resource packs, which Rekaclient makes and turns on for you. If they do not show up, activate "Rekaclient" and "Rekaclient - Cosmetics" in **Settings → Global Resources**. Another pack that changes the player or the swords, or the one of a server, may take their place.
- They have hardly been tried in the game yet. If something is in the wrong place, report it with a screenshot.

## Get more FPS

Open the **Performance** page of Rekaclient (the bolt). **Mega FPS** turns on the first three settings at once, and your own settings come back when you turn it off. Close Minecraft first.

- **Limit of the render distance**: this helps the most, but you do not see as far. Mega FPS sets it to 8 chunks. It never goes above the one that you had.
- **Light graphics**: turns off Vibrant Visuals, V-Sync and the expensive effects of the game.
- **Fewer particles**: no smoke, explosions, falling leaves or drops. Hits, potions and totems stay.
- **Choose the graphics card**: opens the settings of Windows. Useful on a laptop that has two.
- **Unlimited FPS**, in the settings of the menu (on by default): ignores V-Sync. Turn it off if the picture tears or if your PC gets too hot.
- **High Priority**, in the same place (on by default): the game goes before the other open programs.

**To know what you gain**, turn on the **FPS Test** plugin in the menu of the game. Stay at the same place, press J and wait for 20 seconds. Do it again after changing a setting: it gives you the difference. We do not announce any number, because it depends on your PC.

## Game versions

| Version | What works |
| --- | --- |
| 1.26.70 to 1.26.79 | The basic modules and those of the "also" list, adapted to this version. Tried in the game with 1.26.71, but not yet module by module |
| Older, from 1.20 | Every module, with the data of Flarial Client. Not tried with Rekaclient yet |
| Newer or unknown | The basic modules, which read nothing from the game |

- **Basic modules:** FPS, CPS, Keystrokes, Clock, Memory, Stopwatch, Motion Blur, Saturation, Cinematic Camera, Meds, DVD Screen, Deepfry, Lewis.
- **Plugins**, on every version: FPS Test, FPS Graph, Background Saver, Now Playing (the music on your PC), Crosshair Overlay, Screen Filter, Countdown, Session Info, CPS Record, Notes, Date, Battery, CPU Usage.
  - **For fun:** Music Visualizer (bars that dance with your music), Screen Pet (a cat, a fox, a duck... at the bottom of the screen), Falling Particles (snow, petals, hearts...), Click Effects, RGB Border, Fireworks, Dice.
  - **For survival:** Ore Guide (the height of each ore), Portal Calculator, Challenges, Speedrun Timer, Checklist.
  - **To practise:** Click Test, Reaction Test, Counter (your wins, with two keys).
  - **To film:** Hide Box (covers your coordinates), Custom Picture (your logo), Cinema Bars, Screen Grid.
  - **For your PC and for you:** Music Keys (changes the music from the game), Stutter Counter, Network Speed, Video Memory, Internet Ping, World Clock, Analog Clock, Days Until, Key Counter, Break Reminder.
- **Also on 1.26.7x:** FreeLook (look around without turning, with the key of your choice; some servers do not allow it), FOV Changer, Zoom, Fullbright, Toggle Sprint, Toggle Sneak, Coordinates, DirectionHUD, Speed Display, Pitch Display, Time Changer, Fog Color, SnapLook, Auto Perspective, Java Dynamic FOV, Mouse Strokes, CPS Limiter, Null Movement, Modern Handling, Sens Multiplier, Disable Mouse Wheel, Upside Down.

If a game update changes too much, Rekaclient notices it and only keeps the basic modules.

## Good to know

- The menu opens in a world, not in the main menu of the game.
- With the basic modules alone, the game still receives the clicks while the menu is open.
- Lua scripts and chat commands do not work on 1.26.7x. Only install scripts you trust: they can act on the whole computer.
- Use one client at a time: Rekaclient does not load if Flarial, Latite or Onix is already in the game. It does not work with MSI Afterburner / RivaTuner either.
- Every server has its own rules. Some forbid clients, or modules such as Null Movement and CPS Limiter: check before you play.

## Privacy

No account, no ads, no statistics. Crash reports stay in `%LOCALAPPDATA%\Rekaclient\logs`. When it opens, then every 6 hours, the launcher asks GitHub whether there is a newer version. GitHub sees your IP address, like any website, and nothing else is sent. You can turn this off in its settings. In the game, the client only uses the Internet for the modules of The Hive (`api.playhive.com`), which only exist on older versions of the game. A Lua script can use it too.

## Build

You need Windows 10 or 11, [Git](https://git-scm.com) and [Visual Studio 2022](https://visualstudio.microsoft.com/downloads/) (or its "Build Tools") with "Desktop development with C++".

```bat
git clone https://github.com/1337133713377/RekaClient.git
cd RekaClient
.\build.bat
```

The result is `build\Rekaclient.exe`. The first build takes about 3 minutes on a recent PC, longer on an older one: the libraries are downloaded from GitHub.

### Publish a version

1. Increase the number in `CMakeLists.txt`, and write the text of the version in `docs/releases/<number>.md`. `{SHA256}` is replaced there by the fingerprint of the program.
2. Merge these changes into `main`: **the version is published by itself**. So try the program before.

GitHub builds the program, checks its number and puts it online with its text. The players get it with the **Update** button. A change in `main` without a new number does not publish anything.

To withdraw a bad version, delete `Rekaclient.exe` from its page: it is not offered any more, and does not come back by itself. To repair a version or to put it back, open the **Actions** tab, choose **Publier une version**, then **Run workflow**.

## License

[GNU AGPL 3.0](LICENSE), like Flarial Client: you can use, change and share this program, as long as you also give its source code under the same license. It comes without any warranty.

Thank you to everyone who made [Flarial Client](https://github.com/flarialmc/dll-oss), and to the authors of the [software, fonts and icons used here](THIRD_PARTY.md).
