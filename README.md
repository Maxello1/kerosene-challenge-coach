# Challenge Coach

**How close were you?** Drop from six stars after 5:12 and the HUD tells you that you missed Migraine by 48 seconds. The next attempt starts with that best time in view.

![Simulated Kerosene HUD with the Migraine timer and a failed attempt](workshop/thumbnail.png)

**v0.1.0 · Windows x64 · GTA VI story mode**

The primary target is VODKA 0.8.1 running Xbox Series build 1.0.2.1 with ViceHook 0.20.0 and Kerosene 0.14.0-alpha. The same ASI also supports ViceHook alone. No other add-on is required.

This preview has passed offline simulations. **Only GTA can confirm a challenge or unlock.** The mod reads game state and keeps its own estimates. It never grants rewards, changes wanted stars, sends phone codes or edits your saves. Other mods, cheats, mission conditions and previously earned progress can make the game's totals differ.

## Quick start on VODKA

1. Extract `ChallengeCoach-v0.1.0.zip`. Copy **only** `mods/ChallengeCoach.asi` into VODKA's existing `mods` folder, alongside `ViceHook.dll` and, if installed, `Kerosene.asi`. Leave your other files in place.
2. On your next normal launch, enter offline story mode. Open Kerosene with **F4** or **RB + D-pad Left**, then choose **Addons → Challenge Coach**.
3. Choose **Preview HUD** for an eight-second sample. **Migraine** is already pinned. Turn on any other goals you want to track at the same time.
4. For a short test, turn on **Practice mode** and **Warm-up**. Close the menu and reach one star through ordinary gameplay. Hold it for 30 seconds or lose it early to see the recap. Practice keeps separate records until the plugin unloads.
5. Turn off practice before starting a personal record attempt. Check **Personal records** for the last result, best and hit count.

**Without Kerosene**, use **Alt+C** to open or close the ViceHook menu. Use Up, Down and Enter to change a setting. Highlight a goal to read its stats. Backspace or Escape also closes the menu. With Kerosene loaded, its own menus and widget handle all controls.

## Goals

| Pin | Start | What counts locally |
| --- | --- | --- |
| **Migraine** | Reach six stars | Stay alive at six stars for 6:00. One hit per run. Keep going to improve the endurance record. |
| **Three-star escapes** | Reach exactly three stars | Lose all stars, then stay clear for 3 seconds. A fourth star ends the attempt. The clock stops at the first clear sample if the confirmation holds. Includes fastest escape, streak and 25/50 milestones. |
| **Warm-up** | Reach one or more stars | Hold at least one star for 0:30. This is a Coach drill. |
| **Jump practice** | Take off from the ground as the driver | Land a 31 m horizontal jump and settle on the wheels for 0.2 seconds. Try three qualifying landings in the same vehicle. Short jumps still show their distance. |
| **Landmark tour** | Pin the route and lose any wanted stars | Follow the compass to the nearest unvisited stop. Stay on foot within 75 m for 3 seconds. Visit all eight to enable a restart. |

The two wanted goals reflect published [Migraine](https://www.thatsgta.com/database/cheats/migraine/) and [three-star escape](https://www.leonidapedia.wiki/cheats/) requirements. The clear period and strict three-star peak are local scoring rules. Counts start with observations made while pinned. There is no import from GTA.

Jump practice uses the [Drawbridge Jump distance](https://www.powerpyx.com/gta-6-all-challenges-guide) as a training target. It samples the last grounded position and first landing position, so low frame rates affect measurements. It accepts jumps anywhere and cannot confirm the drawbridge, stunt or train conditions. The tour is a separate route using approximate horizontal coordinates. It does not read the game's exploration checklist. Shooting-range medals are outside this version.

## Controls and records

- The panel appears during relevant attempts and for eight game seconds after a result. An active tour also shows the next stop between chases. Use **Settings → HUD Widgets → Challenge Coach** to position it. An optional HUD shortcut starts unbound. Clean recording hides the display and notifications. **Turn Everything Off** stops tracking until you enable it again.
- **Cancel attempts** ends current runs without a hit. Return below the required level before retrying. Unpinning, changing practice mode or switching off tracking discards unfinished runs. A completed six-star goal stays recorded.
- The timer uses game time. A frozen game clock adds nothing. The Kerosene menu alone may leave the game running. Death, arrest, a player change, a detected teleport, a missing player or an unexpected clock gap above two seconds breaks continuity. A lost signal cannot award a hit. The personal best uses the last confirmed sample.
- Personal records, pins, HUD and notification settings live in `mods/ChallengeCoach/records.dat`, shared across characters and saves on that installation. A clean landing or completed run is saved immediately. Longer endurance records are finalized at the end of the chase. Active runs never resume across reloads. Practice scores stay in memory and do not affect these totals. GTA can still award progress while you practice.
- A locked or corrupt record switches the session to memory only. Keep the existing file for recovery. With the game closed, back it up and rename it to start fresh. To uninstall, remove `ChallengeCoach.asi` while the game is closed. Keep the data folder if you want your records later.

## Troubleshooting

If nothing appears, look for **Status** in the add-on menu. **Ready** means it is waiting for a pinned goal. Check the widget switch, clean recording mode and **Preview HUD**. **Waiting for story** means the player signal is unavailable. An unsupported game version or missing required native stops sampling. Missing vehicle calls disable only jump practice. When reporting problems, include the game and layer versions, selected goal, visible stars, status, last result and expected outcome.

## Build and verification

Use Visual Studio's x64 C++ tools. Place a [Kerosene SDK checkout](https://github.com/ACDevkit/Kerosene/tree/v0.14.0-alpha) next to this repository or set `KEROSENE_SDK`. Packaging also needs Node 18 or newer and the Kerosene Workshop tool. From the source directory in PowerShell, run

```powershell
$env:KEROSENE_SDK = (Resolve-Path '..\Kerosene').Path
.\build.cmd test
.\package.ps1
```

`build.cmd` builds the ASI only. `build.cmd test` also loads it into an isolated simulator. The test host rejects unknown native calls, exercises both interfaces, and records the HUD draw commands. Never put `build/sim/ViceHook.dll` into a game installation. Run `tools/preview.ps1` after the tests to redraw the cover. The cover uses simulated values and approximate Windows font rendering.

`package.ps1` rebuilds, runs the suite and checks a temporary local Workshop listing before hashing the contents of the release ZIP. Set `KWS` to an external `kws.mjs` path if your checkout contains only the headers. Run `tools/check-vodka.ps1 -Mods 'D:\GTA VI\VODKA\mods'` to inspect installed ViceHook exports without loading the DLL.

The offline suite covers 20, 60 and 144 simulated FPS, pauses, timer wrap, a 5:12 failure, six-minute success, lost signals, simultaneous pins, clean recording, interruptions, practice isolation, milestone counts, jump landings, all eight stops, damaged records and reloads. A live VODKA test is still needed for actual native behavior, HUD placement and comparison with in-game scoring.

Built with [Kerosene](https://kerosene.gg/docs/addons/) and [ViceHook](https://github.com/0x000NULL/vicehook). See the [landmark and native credits](notices/Landmarks.md), [Kerosene license](notices/Kerosene-LICENSE.txt), [ViceHook license](notices/ViceHook-LICENSE.txt) and [third-party notices](notices/ViceHook-NOTICE.md).
