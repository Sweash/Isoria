# Isoria specification

Every rule and value with its origin. **Plan** names the document in the planning archive, **ASSUMPTION** marks a gap filled here, **DEFERRED** marks planned work that is not built. `DESIGN_DECISIONS.md` explains the reasoning.

## Goal and flow

| Area | Rule or value | Origin |
|---|---|---|
| Goal | Defeat all enemies. No timer, no score | gdd.md, Win/Loss Conditions |
| Defeat | Full party wipe | gdd.md |
| Restart | Instant, no penalty, same party or a new one | gdd.md, Failure Recovery |
| Flow | Compose, fight, read the HUD, adjust, fight again | gdd.md, Core Gameplay Loop |
| Damage rolls | A new seed per attempt, so the same party can play out differently | ASSUMPTION from "new emergent outcome" |
| Fight report | Damage, healing, damage taken, enemy focus and interrupts per hero after each attempt. No rating | ASSUMPTION from "failure is a data point" |
| Arena | One open scene, three groups of two | gdd.md, 2 to 3 groups of 2 to 3 |

## Party and combat

| Area | Rule or value | Origin |
|---|---|---|
| Knight, Priest, Bone Knight | HP, mana, attributes and reaction | 2-2-character-data-assets.md |
| Other classes | Derived from role and neighbours | ASSUMPTION |
| Warlock | 720 HP, 80 mana, weapon 10 | ASSUMPTION |
| Horned Brute | 1250 HP, 20 mana, weapon 15 | ASSUMPTION |
| Damage | Weapon + 0.5 STR + 0.3 AGI + 0.4 INT, plus or minus 15% | 2-4-damage-formula.md |
| Healing | Base + 0.6 WIS | 2-5-healing-dot-hot.md |
| Threat | 1 per damage, 0.5 per point healed, taunt 3 times the top value, 5% decay every 2 s | 3-1 to 3-6 |
| Taunt factor | 3.0. Story 3-4 first says 1.5, its completion notes keep 3.0 | 3-4-taunt-ability.md |
| Cast delay | Above 98% of the party mean the AI holds | 3-8-cast-delay.md |
| Paladin | Heals below 30% health, otherwise tanks | epics.md, E5 |
| Support position | Next to the non-tank closest to drawing an enemy | game-architecture.md, Role-Aware Positioning |
| Input response | A press up to 200 ms early still counts | gdd.md, Input Feel (150 to 200 ms) |
| Assist | A hostile skill without a target takes the tank's enemy and never wakes a group | ASSUMPTION |
| Rest between groups | The AI tank waits for 80% health and half the healer's mana, at most 15 s | ASSUMPTION from "party repositions" in gdd.md |

## Enemy spells

The plan gives every enemy mana "for future AI caster logic" (4-2-floating-mob-bars.md) but names no spells. These are the assumptions.

| Enemy | Spell | Cost | Cast time | Effect |
|---|---|---|---|---|
| Bone Knight | Heavy Blow | 20 | 0.9 s | 1.8 times a normal hit |
| Warlock | Shadow Bolt | 26 | 1.3 s | 2.2 times a normal hit |
| Horned Brute | Quake | 20 | 1.4 s | 1.5 times a normal hit on everyone within 98 pixels |

The first spell comes at least 2.8 s after the pull, the next at least 7 s after the last. **Stagger** interrupts. The enemy then loses the spell and its mana. The knight reacts early, damage dealers only late and only if the knight cannot, so a player interrupt matters.

## Display and input

| Area | Rule or value | Origin |
|---|---|---|
| Party frames, enemy bars, target ring, aggro panel | As in stories 4-1 to 4-5 | E4 |
| Threat log | Names hero and action behind each target change | gdd.md, USP 3 "the player can see why the mob switches targets" |
| Threat values on the inspect lines | Shown while inspecting | game-architecture.md, Aggro overlay |
| Badge on the portrait | Number of enemies on this hero, blue for tanks, red for others | ASSUMPTION from "threatened" in E6 |
| Threat warning | Tells the player to hold back above 85% of the top value | ASSUMPTION from "Observe then Act" |
| Cast bars and ground marks | For heroes and enemies | ASSUMPTION for the enemy spells |
| Controls | Keyboard, mouse and gamepad, rebindable, adjustable dead zone | gdd.md |
| Fullscreen | F11 on the desktop | ASSUMPTION for 1080p and Steam Deck |
| Saving | Control settings only | game-architecture.md, Save / Load |

## Conflicts

- **Reaction times** differ between the change proposal and story 2-2. The story is more specific and wins.
- **Priest role**: healer and support in the change proposal, healer only in story 2-2. The story wins.
- **Web** is out of scope in the GDD. The browser build is an extra way to try the same game. Desktop stays the main target.

## Deferred

Sound, zones, death shrine, sandbox, companion switching, loot and networking are post-MVP in the plan and not built.
