# Challenge Coach release kit

[Listing metadata](workshop.json) · [1280 × 720 HUD preview](thumbnail.png)

## Listing copy

**Challenge Coach • GTA VI story mode • v0.3.0 preview**

Survived 5:12 at six stars? You were 48 seconds short. Challenge Coach tracks the timer while you play, remembers the best run and tells you what stopped the last one.

Browse all 80 story challenges and 62 cheat requirements. Pin one alongside your timers and practice goals. Wanted tracking uses live signals. Use Log pinned progress for actions the game does not report, such as individual medals or missed kills. Practice mode keeps separate session stats. The game decides what unlocks.

Copy `ChallengeCoach.asi` next to `ViceHook.dll`. Open **Kerosene → Addons → Challenge Coach** or press **Alt+C** with ViceHook alone. Targets VODKA 0.8.1, GTA VI Xbox Series 1.0.2.1, ViceHook 0.20.0 and Kerosene API 1.3. Tested in offline simulations. Live game verification pending.

## Before posting

- Check **Preview HUD**, Warm-up, a three-star escape, the original six-star condition, switching characters, pausing and a plugin restart during a normal VODKA session. Confirm the results against GTA's own messages. Record differences and update the testing note in the listing.
- Use [GitHub Releases](https://docs.github.com/en/repositories/releasing-projects-on-github/about-releases) as the download source. Tag the exact tested commit, then attach `dist/ChallengeCoach-v0.3.0.zip` and its `.sha256`. Include the preview above. Keep the test host out of the download.
- Ask the [Kerosene Workshop](https://kerosene.gg/workshop/addons/) team to connect the release repository. Use the **larp family** target for VODKA. The [Workshop guide](https://github.com/ACDevkit/Kerosene/blob/v0.14.0-alpha/docs/WORKSHOP.md) explains sync and review. The Workshop inspector flags direct ViceHook native calls generically. Challenge Coach uses read-only game queries. Its only persistent changes are to its own records files.
- Submit the GitHub release to [aVIary](https://github.com/CrumbleCode/aVIary-registry/issues/new/choose). The [registry rules](https://github.com/CrumbleCode/aVIary-registry/blob/main/CONTRIBUTING.md) require public source and an eligible open-source license or written permission to link the download. Choose terms before submission. The SDK notices cover third-party work only.
- For a broader audience, list the same ZIP in [LibertyCity's GTA 6 Scripts](https://libertycity.net/files/gta-6/mods/scripts/). Keep the version, supported build and checksum aligned with GitHub.

Local builds stay offline. A pushed version tag runs the release workflow, which checks the corresponding archive in `release/` and publishes that ZIP and its checksum to GitHub Releases. The [Discord forum post](Discord.md) is a draft.
