# Project Duality — Combat Sandbox Plan

Engine: Unreal Engine 5.8.4 · Language: C++ (kept simple and readable) · Single-player
Starting point: Third Person C++ template · Project/module name: `Duality`

Guiding rule: **less is more.** Small classes with one job each. Characters, attacks and
numbers are **data**, set up in the editor, so the team can add content without writing code.

---

## 1. Phases

| Phase | Contents |
|---|---|
| **1 – Sandbox (current)** | One playable character. Full core combat, a basic enemy, a training dummy, a debug HUD, and the character stat sheet menu. |
| 2 – Systems | Skills 1–4, ultimate, item shortcuts, limit break, party (AI companions who keep fighting) + character switching, reserve team, death/reload screen. |
| 3 – Rewards & specials | Loot drops (shape by type, color by rarity), coins, SP orbs, pickup magnet, end-of-combat rewards UI, Celestial transformation, Friede's last stand, elemental affinities. |

---

## 2. Controls (placeholder — all rebindable)

| Action | PlayStation | Keyboard / Mouse | Phase |
|---|---|---|---|
| Move | Left stick | W A S D | 1 |
| Camera | Right stick | Mouse | 1 |
| Light attack (tap = combo, hold = charge) | Square | Left mouse | 1 |
| Heavy attack (tap = combo, hold = charge) | Triangle | Right mouse | 1 |
| Magic (tap = combo, hold = charge) | Circle | E | 1 |
| Jump | X | Space | 1 |
| Dodge | R1 | Left Shift | 1 |
| Block / parry (hold) | L1 | Q | 1 |
| Lock-on | R3 | Middle mouse | 1 |
| Ground slam (in air) | Square + Triangle | Left + right mouse | 1 |
| Character menu (stat sheet) | Options | C | 1 |
| Skills 1–4 | R2 + Square/Triangle/Circle/X | 1 / 2 / 3 / 4 | 2 |
| Ultimate skill | R2 + R1 | R | 2 |
| Items 1–4 | D-pad Left/Up/Right/Down | Z / X / V / G | 2 |
| Character switch | L2 | Tab | 2 |
| Limit break | L3 + R3 | F | 2 |
| Area map | Touchpad | M | later |
| Main menu | Options (hold/second press TBD) | P in editor, Esc in packaged builds | later |

Notes:
- Esc stops Play-In-Editor, so menus avoid it while testing.
- "Two buttons together" (ground slam) uses a ~0.1 s window so it's comfortable on a mouse.

---

## 3. Code layout

```
Source/Duality/
├── Core/
│   ├── DualityGameMode            Spawns player, sets HUD
│   └── DualityPlayerController    Input setup, opens/closes character menu (pauses game)
├── Characters/
│   ├── CombatCharacter            Shared base for player, companions, enemies
│   ├── PlayerCharacter            Camera + turns input into combat actions
│   ├── EnemyCharacter             Enemy ("Is Training Dummy" checkbox disables AI)
│   └── EnemyAIController          Chase → telegraph → attack → recover
├── Combat/
│   ├── CombatTypes.h              Attack data, stat block, combat state enums
│   ├── StatsComponent             HP, MP, limit gauge, level/EXP, stats, damage + crit math
│   ├── CombatComponent            Combos, aerial, launch, slam, charge, dodge, block, parry, counters, magic
│   ├── LockOnComponent            Target finding, camera tracking, target switching
│   └── MagicProjectile            Basic ranged magic shot
├── Data/
│   └── CharacterData              Data asset: one character's stats, growth and moveset
└── UI/
    ├── DualityHUD                 Debug overlay: bars, combo count, PARRY / PERFECT DODGE pop-ups
    └── CharacterMenuWidget        Stat sheet (level, EXP, all stats)
```

Player, companions and enemies are the **same base class** with the same components.
The only difference is the controller: player input, companion AI, or enemy AI.
Switching characters (Phase 2) = handing player control to another party member.

---

## 4. Stats & leveling

Players don't assign stats — **stats grow automatically on level up.**

Stats: **HP, MP, Attack, Defense, Magic Attack, Magic Defense, Speed, Luck**

Each character's data asset holds:
- **Base stats** (level 1 values)
- **Growth per level** for each stat

`Stat at level N = Base + Growth × (N − 1)` — simple to start; can be swapped for curve
assets later if designers want non-linear growth without changing any other code.

- Leveling up refills HP and MP.
- EXP needed for next level comes from one function, easy to retune.
- **Speed** → movement speed only for now. It lives in the same stat block as everything
  else, so it can drive attack speed/dodge distance later.
- **Luck** → crit chance now; loot quality in Phase 3.
- Damage: Attack vs Defense (physical), Magic Attack vs Magic Defense (magic),
  × attack multiplier, × crit bonus if it crits.
- Debug console commands for testing: `DualityGiveExp <amount>`, `DualitySetLevel <n>`.

---

## 5. Combat rules (Phase 1)

**Attacks are rows of data.** Each attack holds: name, damage multiplier, physical/magic,
range, wind-up / hit window / recovery times, next-input window, MP cost, limit gain,
knockback, launch force, and an *optional* animation slot.
A character's combo length = how many rows are in that combo list.

Per character moveset lists: light combo, heavy combo, aerial light, aerial heavy,
magic combo, light counter, heavy counter, launcher, ground slam, charged light,
charged heavy, charged magic.

Combat plays with **no animations** (timing comes from the data). When animations
arrive, drop them into the slot and the hit timing can follow them.

| Mechanic | Rule (all timings tunable) |
|---|---|
| Entering combat | Near an enemy, locked on, or hit/were hit. Leaves combat a few seconds after no enemies are engaged. |
| Combos | Tap to chain hits within the input window. Attacks steer toward the locked-on target if in range. Light and heavy can be mixed into strings. |
| Charged attack | Hold ~0.4 s from neutral → stationary charge, weapon glow (placeholder) → release for one powerful attack. Magic works the same way. |
| Aerial | Light/heavy in the air use the aerial combo lists. |
| Launcher | Heavy within a short window after jumping launches the enemy upward. |
| Ground slam | Light + heavy together in the air. |
| Dodge | Moves a set distance in the stick/WASD direction. |
| Perfect dodge | Enemy hit lands within ~0.2 s of pressing dodge → no damage, counter window opens. |
| Block | Holding block reduces damage. |
| Parry | Enemy hit lands within ~0.15 s of pressing block → no damage, attacker stunned, counter window opens. |
| Weapon counter | Light or heavy within ~0.6 s after perfect dodge/parry → character's light/heavy counter. |
| Magic | Ranged combo; costs MP per hit; unusable when out of MP. |
| Limit gauge | Fills from hits, perfect dodges, parries and counters. (Limit break itself = Phase 2.) |

**Enemy (Phase 1):** chases, shows a clear telegraph before attacking (so parry and perfect
dodge can be practiced), can be stunned, takes knockback/launch, dies.
**Training dummy:** same enemy class with AI turned off.

---

## 6. Phase 1 status: built

Playable in `Lvl_ThirdPerson`: one hero, two grunts, one training dummy.
Default game mode is `DualityGameMode` (C++).

### How to extend it (no C++ needed)

| I want to... | Do this |
|---|---|
| Make a new character / enemy type | Duplicate `Content/Duality/Characters/DA_Hero` or `Content/Duality/Enemies/DA_Grunt` and edit stats and combo lists. |
| Change combo length | Add/remove entries in that data asset's combo list. |
| Tune an attack | Edit its entry: damage, wind-up, recovery, range, knockback, launch, MP cost. |
| Give an enemy different stats | Select it in the level, set **Character Data** to a different asset. |
| Use real art for a character | Make a Blueprint child of `PlayerCharacter` or `EnemyCharacter`, set its mesh and anim Blueprint, assign its Character Data. |
| Add attack animations | Put an animation or montage in an attack's **Animation** slot (the anim Blueprint needs a `DefaultSlot` node to show plain sequences). |
| Tune dodge / parry / counter windows | Select the character > **Combat** component > Combat\|Timing. |
| Turn off debug spheres | Combat component > **Show Debug Shapes**. |
| Restyle the stat sheet | Make a Widget Blueprint child of `CharacterMenuWidget` with a Text Block named `StatsText`. |
| Change a key | `Source/Duality/Core/DualityInputSetup.cpp`, one line per key. |

Note: the player pawn currently spawns from C++ with default data. To use `DA_Hero`, make a
Blueprint child of `PlayerCharacter`, assign `DA_Hero`, and set it as Default Pawn Class in a
Blueprint child of `DualityGameMode`.

### Testing console commands (press ` in game)
`DualityGiveExp 500` · `DualitySetLevel 10` · `DualityHeal`

## 7. Next steps

- Playtest and tune numbers (timing windows, damage, enemy aggression).
- Phase 2: skills 1–4, ultimate, items, limit break, party + character switching, reserve team.
