# Isoria design decisions

## What came from the archive

The game design document and epics define a solo, real-time, isometric MMO encounter. One player and three autonomous companions fill tank, damage, healer and support slots. The player chooses classes and a controlled hero before combat. All classes are available immediately. Each enemy has its own threat table. The player can watch the rankings, target either side, reposition and use eight abilities.

The objective is to defeat every enemy. Only a full party wipe ends the attempt in defeat. A fallen player can observe surviving companions or restart. Either outcome offers a fresh attempt with the same party or a return to composition. There is no score, timer, loot, leveling, death penalty or mid-fight character switching. The design defers audio, networking, sandbox encounters and additional zones.

The specific combat stories supply the Knight, Priest and first mob stats, the damage and healing coefficients, the threat and decay rules, the cast-delay threshold and the HUD behavior. The final four-person open arena takes precedence over the earlier smaller movement test scene. The supplied archive contains planning and implementation notes, without the Unity project, scenes, or licensed sprites.

## Decisions for the Blood version

- **Runtime.** Blood 0.0.28 uses `package.blood` and `package.lock`. Native `ui` provides rectangles, layout splits, hit testing, color conversion, interpolation and animation timing. Blood rasterizes an RGBA surface at 1280×800. The small C host in `native/desktop.c` loads SDL2 for a resizable desktop window, input, frame pacing and optional captures. This avoids requiring a functioning WebGPU driver. Gameplay and drawing stay in Blood.
- **Art.** Original layered pixel characters include eight facings, gear, idle, walk and attack poses. Blood generates the mountain skyline, castle, stone terrace, arena, torches, particles and hero emblems. Four-bit glyph masks keep text legible without loading font files at runtime. The aspect-fit viewport preserves the Steam Deck layout on larger displays.
- **Encounter.** The Hollow Court contains three separate pairs of patrolling enemies. Bone Knights have 150 HP each, Warlocks 560 and Horned Brutes 990. Approaching within 115 logical pixels or hitting or taunting a foe engages its pair. The player can bring multiple groups into combat. The front slot sets the pace when controlled manually. The AI tank advances between pulls.
- **Party.** Knight or Paladin fills the front slot. Wizard, Archer or Summoner fills damage. Priest, Paladin or Bard fills healing. Summoner, Bard or Priest fills support. This gives 54 compositions before selecting the player. Slots express intent. The class determines actual behaviors, so taking Bard for healing trades direct heals for songs and regeneration. Repeated classes have independent resources, skills and threat entries.
- **Timing.** The simulation advances at 60 fixed ticks per second. It limits catch-up to 0.2 seconds per rendered frame and freezes when paused. Individual hero decisions run every 12–30 ticks. The Bone Knight uses the 0.6-second reaction delay from story 2.2. The deterministic battle seed is 8347. A replay with identical tick inputs gets the same combat rolls.
- **Positioning.** One world unit corresponds to 40 logical pixels. Player speed is 164 px/s, AI heroes 102, pursuers 123 and patrols 18. Diagonals are normalized. Bodies separate at 41 pixels. The unobstructed arena uses direct movement toward role-specific destinations with a 12-pixel arrival tolerance. There are no navigation obstacles to route around. Pillars are decoration outside the battlefield.
- **Inputs.** A tap of F uses skill eight and a hold of 250 ms inspects the battlefield. Inspection shows weapon reach, enemy pull radii or target lines, and skill descriptions. The controller equivalent is LT. The default stick dead zone is 20%, adjustable in 5-point steps. Only control preferences persist. Restart discards combat state.
- **Pacing.** The original 5–15 minute loop includes observation and party changes. Individual fights can be faster, especially with active damage skills. There are no artificial delays between pulls.

## Combat model

| Rule | Implementation |
|---|---|
| Base strike | Weapon + 0.5 × STR + 0.3 × AGI + 0.4 × INT, then skill scaling and a seeded ±15% roll |
| Healing | Base healing + 0.6 × WIS, capped at missing HP |
| Damage threat | One point per actual HP lost on the affected mob, after shields and overkill |
| Healing threat | Half of actual HP restored on each engaged enemy, including healing over time |
| Taunt | Three times the highest threat with a floor of one, using the shipped value recorded at the end of story 3.4 |
| Decay | Multiply by 0.95 every two seconds and floor values below 0.001 to zero |
| Cast delay | Above 98% of the living party mean, non-tank AI holds offensive abilities or sheds threat. Emergency aid takes priority. The final survivor can keep acting |
| Cooldowns | 0.6-second shared lockout, individual cooldowns per skill and 1.8 mana regenerated per second |
| Charged skills | Comet, Snipe, Radiance and Crescendo require 0.6 seconds stationary. Cancellation costs no mana or cooldown |
| Periodic effects | One tick per second for six seconds, credited to the source. Death ends incoming effects and removes the fallen hero from targeting |

The detailed healing stories resolve the GDD's overhealing example. Excess healing adds zero threat. A large effective heal can still draw multiple enemies. To keep repeated taunts numerically stable, a lead of at least 3,000 is rescaled to 1,000 before tripling. The whole table and previous samples scale together. Rankings and ratios survive this operation.

The AI evaluates current needs, including a Paladin's emergency heal below 30% health and a Summoner's missing wisp. Tanks try to retake enemies from vulnerable allies. Damage dealers follow the tank's focus and flank. Healers seek the lowest health fraction, and threatened back-line characters retreat. Each enemy pursues its highest living threat. The HUD sorts equal entries stably and shows a signed one-second delta, resetting its baseline on selection.

## Code map and verification

| Files | Responsibility |
|---|---|
| `state.blood` | Immutable profiles, roster, ability kits and target cycling |
| `combat.blood`, `ai.blood` | Combat, threat, periodic effects, autonomous decisions, movement and end conditions |
| `main.blood`, `input.blood`, `platform.blood`, `settings.blood` | Fixed-step loop, scenes, controls, window boundary and preferences |
| `paint.blood`, `world.blood`, `hud.blood`, `menu.blood` | Software drawing, actor ordering, bars, targeting, aggro and menus |
| `scenery.blood`, `sprite*.blood`, `icons.blood`, `glyphs.blood` | Procedural scenes and embedded art |
| `*_tests.blood` and inline tests | Deterministic gameplay, visual bounds, input, persistence and state transitions |

Verification on Linux included a native X11 window in a virtual display, SDL dummy rendering, and an external simulation sweep. The sweep used each composition with three idle non-tank player choices, four fallen-player choices and two additional cases where both tank and player had fallen. All 486 reached a terminal state. These intentionally adverse scenarios measure progress and recovery, not an expected player win rate. Physical Steam Deck frame rate and Windows executable behavior were not measured.
