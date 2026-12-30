# Isoria

Choose a hero and lead three AI companions through the Hollow Court. Each enemy tracks its own threat table. Watch who draws its attention, then decide when to taunt, heal, hold a cast or draw another group into the fight.

![Isoria party selection with a Knight, Wizard, Priest and Summoner](docs/party.png)

## Play

On a Linux desktop, use [Blood 0.0.28](https://github.com/anomalyco/blood/releases/tag/v0.0.28), Clang 19 and the SDL2 runtime (`libsdl2-2.0-0` on Debian). The first source build needs access to GitHub for the packages pinned in `package.lock`. From the project root run

```sh
blood run
```

For a standalone executable, run `blood build` and then `./isoria`. The prebuilt Linux archive only needs the SDL2 runtime and a compatible x86-64 Linux desktop with glibc 2.36 or newer. Unzip it, enter the extracted folder and run `./isoria`. If needed, use `chmod +x isoria` first. **F11** switches to fullscreen.

**In the browser.** `node tools/build.mjs` writes `dist/index.html`, a single file with the same game that opens with a double click. It needs Node.js 18, Clang and `wasm-ld` (package `lld` on Debian). Set `BLOOD` if `blood` is not on your `PATH`.

**First fight.** Choose the Knight, enter battle, click a Bone Knight and press **2** to taunt. Approach with WASD, use **1** to strike and **Q** to cleave when both enemies are close. Click the other enemy to compare its threat table. If you choose a different slot, the AI tank leads the pulls. Follow it to stay within range.

![Combat with the selected enemy's threat table, party frames and ability bar](docs/combat.png)

## Controls

| Action | Mouse and keyboard | Gamepad |
|---|---|---|
| Choose controlled hero | Click the hero, Left / Right or Tab | D-pad Left / Right |
| Change class | Click class arrows or Up / Down | D-pad Up / Down |
| Enter battle | Enter or click the button | A or Start |
| Move | WASD or arrows | Left stick |
| Select | Click a unit or party frame, click empty ground to clear | RB cycles living heroes then enemies |
| Cycle forward / backward | Tab / Shift+Tab | RB / LB+RB |
| Use skills | 1 2 3 4, Q E R F, or click a skill | A B X Y, then LB with each |
| Inspect range, pulls and skills | Hold F and use Left / Right, or hover a skill | Hold LT and use D-pad Left / Right |
| Pan | Drag with middle or right button | Right stick |
| Pause / restart / change party | Esc, then arrows and Enter or click | Start, then D-pad and A |
| Controls from party selection | Gear icon or Esc | LB |

Tap F for the eighth skill. Holding it for a quarter second opens inspection instead. Click a combat binding to reassign it. Occupied keys swap. Settings are saved in `.isoria-controls` in the launch directory. Delete that file or choose **Defaults** to reset.

**Read the fight.** A gold arrow marks your hero. Selecting an enemy shows red rings and its sorted aggro table. The gold AT marker identifies who it attacks. Delta shows recent threat change. Target an ally for healing or shielding, or keep an enemy targeted to help the most injured ally automatically. Blue bars show mana. A gold status diamond means empowered, red means weakened. Moving interrupts a charged spell without consuming its cost.

**Stop their spells.** Enemies cast too. A violet bar shows the spell, a line shows whom a Shadow Bolt will hit and a red circle shows the reach of a Quake. **Stagger** interrupts any of them. Otherwise step out of the circle or get a shield ready.

**Know why.** The log on the left names the hero and the action behind every target change. The number on a portrait counts the enemies on that hero. After the fight, a report compares damage, healing and enemy focus, so you can see what a different party changes.

## Development

```sh
blood check
blood test
blood lint
blood build
node tools/build.mjs && node tools/smoke.mjs   # browser build, plays 3600 frames
blood run isoria.sweep.main                     # plays all parties and prints balance figures
```

On Linux without a visible display, run `SDL_VIDEODRIVER=dummy ISORIA_FRAMES=60 ISORIA_CAPTURE=frame.bmp ./isoria` for a bounded rendering check. Omit these variables for interactive play.

For Windows x64, follow [Blood's experimental Windows setup](https://github.com/anomalyco/blood/blob/v0.0.28/docs/windows-bootstrap.md). Use a Visual Studio x64 developer prompt with the C++ tools, Windows SDK, Clang and lld-link. Build with `blood build -o isoria.exe`, place the official 64-bit [SDL2 runtime](https://github.com/libsdl-org/SDL/releases?q=release-2) DLL named `SDL2.dll` beside the executable and run `.\isoria.exe`. Windows linking and physical Steam Deck performance remain unverified.

See the [specification](SPEC.md) for every rule with its origin and [Design decisions](DESIGN_DECISIONS.md) for formulas, scope and implementation choices. [Blood](docs/Blood-LICENSE.txt) and the bundled glyphs from [Cinzel](fonts/Cinzel-OFL.txt), [Alegreya](fonts/Alegreya-OFL.txt) and [Open Sans](fonts/OpenSans-OFL.txt) have separate license notices.
