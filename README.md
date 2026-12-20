# Challenge Coach

[Download the latest release](https://github.com/Maxello1/kerosene-challenge-coach/releases/latest) · [Report a tracking issue](https://github.com/Maxello1/kerosene-challenge-coach/issues)

**How close were you?** Drop from six stars after 5:12 and the HUD tells you that you missed Migraine by 48 seconds. The next attempt starts with that best time in view.

![Simulated Kerosene HUD with the Migraine timer and Speed Kills log](workshop/thumbnail.png)

**v0.3.0 · 80 story challenges · 62 cheat requirements · Windows x64 · GTA VI story mode**

The primary target is VODKA 0.8.1 running Xbox Series build 1.0.2.1 with ViceHook 0.20.0 and Kerosene 0.14.0-alpha. The same ASI also supports ViceHook alone. No other add-on is required.

This preview has passed offline simulations. **Only GTA can confirm a challenge or unlock.** The mod reads game state and keeps its own estimates. It never grants rewards, changes wanted stars, sends phone codes or edits your saves. Other mods, cheats, mission conditions and previously earned progress can make the game's totals differ.

## Quick start on VODKA

1. Extract `ChallengeCoach-v0.3.0.zip`. Copy **only** `mods/ChallengeCoach.asi` into VODKA's existing `mods` folder, alongside `ViceHook.dll` and, if installed, `Kerosene.asi`. Leave your other files in place.
2. On your next normal launch, enter offline story mode. Open Kerosene with **F4** or **RB + D-pad Left**, then choose **Addons → Challenge Coach**.
3. Choose **Preview HUD** for an eight-second sample. **Migraine** is already pinned. Turn on any other goals you want to track at the same time.
4. For a short test, turn on **Practice mode** and **Warm-up**. Close the menu and reach one star through ordinary gameplay. Hold it for 30 seconds or lose it early to see the recap. Practice keeps separate records until the plugin unloads.
5. Turn off practice before starting a personal record attempt. Check **Personal records** for the last result, best and hit count.

**Without Kerosene**, use **Alt+C** to open or close the ViceHook menu. Use Up, Down and Enter to change a setting. Highlight a goal to read its stats. Backspace or Escape also closes the menu. With Kerosene loaded, its own menus and widget handle all controls.

## Tracking a story challenge or cheat requirement

Open **All challenges** and pick one of eight story categories or seven unlock groups. Select a goal to pin its card, then return to the main Coach page. Your current entry has a `>` beside it. Completed entries have a `✓`. You can keep all five original pins alongside one catalogue goal. Picking a new entry ends unfinished timed runs.

**For example**, choose Combat → Speed Kills. The first observed enemy kill starts a 30-second timer. Get two more before it expires. Bind **Log pinned progress** as a fallback for missed events. Use **Subtract progress** for corrections. For a route with a starting line, choose **Start / reset run** at the start instead. Check the help text for conditions you need to verify yourself.

With ViceHook alone, open **Alt+C → All challenges**, use Left and Right on the category and goal rows, then Enter on **Pin selection**. **Alt+L** logs progress without opening the menu. Backspace returns to the main page.

| What the card tracks | How to use it |
| --- | --- |
| Wanted stars | Migraine and both three-star unlocks use the same live records as the original pins. Selecting one starts the relevant watcher. For Cop Car Theft, enter a stolen police vehicle while wanted and press Start. Coach checks stars and vehicle continuity for five minutes. |
| Movement and balance | Foot Travel and Pro Swimmer estimate horizontal metres. Pro Cyclist starts while riding one of seven bicycle models. The fallback bike signal can include motorcycles if model lookup is unavailable. Throttled watches speed and distance. Nest Egg reads the BuckMe checking balance when available. |
| Confirmation after measurement | Confirm the vehicle for Top Speed, the location for drawbridge jumps and the moving train for Train Jump. Coach measures distance while you drive. For Wheelie and Cop Tow, start the meter yourself and confirm the condition at the end. Fall and parachute cards show estimated height when available. |
| Combat | Speed Kills, Melee Combat, Drive-Bys, Unlimited Focus, Attack Force and Vehicle Force use nearby hostile targets and source of death while pinned. Alligator Kills uses four animal model keys. Fast kills, knockouts, wildlife variants and enemies outside the observed pool may need manual logging. |
| Throwables and vehicles | All Explosive Weapons and Exploding Bottles watch for a single ammo drop while the relevant throwable is equipped. Item loss can give false positives. Drive the matching model to log the Bulldozer, Interstate Ambulance, Pumper or Ridgway. Other variants may need confirmation. |
| Timed and daily logs | Log qualifying events or the route finish. Coach checks elapsed time, midnight when the date signal is available, changes of driver vehicle, some health drops and reloads. You judge exact weapons, locations, damage sources, broken streaks and activity outcomes. Use Start to reset a broken streak. For partner time, Start toggles timing and saves whole minutes. |
| Collections, scores and purchases | Log each qualifying event or amount. Use **Change amount** to cycle powers of ten and **Subtract progress** to correct mistakes. Confirm distinct items yourself. Log a range medal once at its highest earned tier. Watches and explosive hits feed both related milestones. |
| Story rewards | The five-goal, ten-goal and all-80 unlock cards count your local story entries and suggest another goal. Use **Mark complete** for a goal already completed in GTA. This only records your confirmation. Wanted and category totals come from Coach records. |

Manual entries are available because the supported interfaces do not provide a verified, complete stream of challenge events. Coach cannot import your entire save, identify every qualifying action or decide whether the game awarded a cheat. The catalogue includes Super Jump and does not require Cheat Deck.

Targets were checked against the [PowerPyx challenge guide](https://www.powerpyx.com/gta-6-all-challenges-guide/), [LeonidaPedia challenge index](https://www.leonidapedia.wiki/challenges/), [cheat requirements](https://www.leonidapedia.wiki/cheats/), [Pro Angler list](https://gta-hub.eu/en/gta6/news/gta-6-fishing-rainbow-candy-fish-all-35-fish) and [space debris guide](https://games.gg/grand-theft-auto-vi/guides/grand-theft-auto-6-powdered-sugar-cheat-space-debris-locations/). Follow the Progress screen in your build if it differs.

## Original pins

| Pin | Start | What counts locally |
| --- | --- | --- |
| **Migraine** | Reach six stars | Stay alive at six stars for 6:00. One hit per run. Keep going to improve the endurance record. |
| **Three-star escapes** | Reach exactly three stars | Lose all stars, then stay clear for 3 seconds. A fourth star ends the attempt. The clock stops at the first clear sample if the confirmation holds. Includes fastest escape, streak and 25/50 milestones. |
| **Warm-up** | Reach one or more stars | Hold at least one star for 0:30. This is a Coach drill. |
| **Jump practice** | Take off from the ground as the driver | Land a 31 m horizontal jump and settle on the wheels for 0.2 seconds. Try three qualifying landings in the same vehicle. Short jumps still show their distance. |
| **Landmark tour** | Pin the route and lose any wanted stars | Follow the compass to the nearest unvisited stop. Stay on foot within 75 m for 3 seconds. Visit all eight to enable a restart. |

The two wanted goals reflect published [Migraine](https://www.thatsgta.com/database/cheats/migraine/) and [three-star escape](https://www.leonidapedia.wiki/cheats/) requirements. The clear period and strict three-star peak are local scoring rules. Counts start with observations made while pinned. There is no import from GTA.

Jump practice samples the last grounded position and first landing position, so low frame rates affect measurements. It accepts jumps anywhere. The tour is a separate route using approximate horizontal coordinates. It does not read the game's exploration checklist.

## Controls and records

- With multiple goals, the panel uses compact rows. Completions show a checkmark for 2.8 game seconds. Failed runs recap for 4.5 seconds. A new qualifying event or manual entry wakes an expired goal.
- Warm-up stops at 30 seconds. Migraine hides at six minutes while the endurance record continues quietly until that chase ends. A completed timer, all 50 escapes or the finished tour stays off the HUD across launches. Toggle a finished chase pin off and back on to replay it for the session, or use Practice mode. A completed catalogue entry stays checked until explicitly corrected.
- An active tour also shows the next stop between chases. Use **Settings → HUD Widgets → Challenge Coach** to position it. An optional HUD shortcut starts unbound. Clean recording hides the display and notifications. **Turn Everything Off** stops tracking until you enable it again.
- **Cancel attempts** ends current runs without a hit. Return below the required level before retrying. Unpinning, changing practice mode or switching off tracking discards unfinished runs. A completed six-star goal stays recorded.
- The timer uses game time. A frozen game clock adds nothing. The Kerosene menu alone may leave the game running. Death, arrest, a player change, a detected teleport, a missing player or an unexpected clock gap above two seconds breaks continuity. A lost signal cannot award a hit. The personal best uses the last confirmed sample.
- Personal records, pins, HUD and notification settings live in `mods/ChallengeCoach/records.dat`, shared across characters and saves on that installation. A clean landing or completed run is saved immediately. Longer endurance records are finalized at the end of the chase. Active runs never resume across reloads. Practice scores stay in memory and do not affect these totals. GTA can still award progress while you practice.
- Catalogue selection, totals and best counts live separately in `mods/ChallengeCoach/challenges.dat`. Both v0.1.0 and v0.2.0 records remain compatible. Distance updates save at 100 m checkpoints, when changing goals and at clean shutdown. Timed runs and other uninterrupted streaks start fresh after a reload.
- A locked or corrupt file disables saving for that file. Keep it for recovery. With the game closed, back it up and rename it to start fresh. To uninstall, remove `ChallengeCoach.asi` while the game is closed. Keep the data folder if you want your records later.

## Troubleshooting

**Wanted stars.** The HUD draws the detected count. Migraine shows a waiting card at one through five stars, then starts its timer at six. In Kerosene, compare **Detected stars** with GTA. **Star readings** shows the player ped (P), player index (I), last Kerosene event (E) and raw wanted score (S). Auto combines fresh events with ViceHook polling. A score of 17,010 is still five stars, as described in [Kerosene's wanted-level research](https://kerosene.gg/research/player/wanted-level/). If only one source matches GTA, try **Star source** for this session. Switching discards an active chase. Events mode relies on receiving the next event to clear a chase. Look for `[Challenge Coach]` changes in `ViceHook.log`. No game settings are changed.

If nothing appears, look for **Status** in the add-on menu. **Ready** means it is waiting for a pinned goal. Check the widget switch, clean recording mode and **Preview HUD**. **Waiting for story** means the player signal is unavailable. An unsupported game version or missing required native stops sampling. Missing vehicle calls affect driving and jump measurements. When reporting problems, include the game and layer versions, selected goal, visible stars, status, last result and expected outcome.

## Build and verification

Use Visual Studio's x64 C++ tools. Place a [Kerosene SDK checkout](https://github.com/ACDevkit/Kerosene/tree/v0.14.0-alpha) next to this repository or set `KEROSENE_SDK`. Packaging also needs Node 18 or newer and the Kerosene Workshop tool. From the source directory in PowerShell, run

```powershell
$env:KEROSENE_SDK = (Resolve-Path '..\Kerosene').Path
.\build.cmd test
.\package.ps1
```

`build.cmd` builds the ASI only. `build.cmd test` also loads it into an isolated simulator. The test host rejects unknown native calls, exercises both interfaces, and records the HUD draw commands. Never put `build/sim/ViceHook.dll` into a game installation. Run `tools/preview.ps1` after the tests to redraw the cover. The cover uses simulated values and approximate Windows font rendering.

`package.ps1` rebuilds, runs the suite and checks a temporary local Workshop listing before hashing the contents of the release ZIP. Set `KWS` to an external `kws.mjs` path if your checkout contains only the headers. Run `tools/check-vodka.ps1 -Mods 'D:\GTA VI\VODKA\mods'` to inspect installed ViceHook exports without loading the DLL.

The offline suite covers 20, 60 and 144 simulated FPS, pauses, timer wrap, a 5:12 failure, six-minute success, lost signals, simultaneous pins, clean recording, interruptions, practice isolation, milestone counts, jump landings, all eight stops, damaged records and reloads. The suite also exercises live-to-dead attribution, missing game signals, the compact HUD, checkmark expiry, automatic retries, all 142 selections and saved completions. A live VODKA test is still needed for the new detection and HUD changes.

Built with [Kerosene](https://kerosene.gg/docs/addons/) and [ViceHook](https://github.com/0x000NULL/vicehook). See the [landmark and native credits](notices/Landmarks.md), [Kerosene license](notices/Kerosene-LICENSE.txt), [ViceHook license](notices/ViceHook-LICENSE.txt) and [third-party notices](notices/ViceHook-NOTICE.md).
