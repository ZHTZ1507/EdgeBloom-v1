# EdgeBloom Auto Deco

Geode SDK v6.1.0 targets GD 2.2091, not 2.209. Use a matching game and loader. Source only; not build-tested or playtested.

1. On Windows install Visual Studio 2022 with Desktop development with C++, Windows SDK, Git, CMake 3.25+, and Geode CLI. Configure a Geode game profile with `geode config setup` if needed.
2. In Developer PowerShell, from the extracted EdgeBloom folder, run:

```powershell
git clone --branch v6.1.0 --recursive https://github.com/geode-sdk/geode.git ../geode-6.1.0
$env:GEODE_SDK = (Resolve-Path ../geode-6.1.0).Path
geode build
Get-ChildItem build -Recurse -Filter *.geode
```

3. If not automatically installed, copy the package to the game's `geode/mods` folder. Restart the game.
4. Test on a duplicate level. Place a small rectangle of default ID 1 blocks. Open Deco at top center, cycle settings, then Decorate Level. Select all layers to inspect the result. Repeat without changing settings to check deduplication. Press Ctrl+Z after closing the popup, check the original layout, then test redo and save/reload before using on larger levels.

Existing channels 1 and 2 may look identical until configured. Changing styles is additive, not a replacement: undo before switching. Only normal, unscaled grid-aligned ID 1 blocks are supported. The 10,000-piece guard cancels before insertion; a lower game limit can result in partial insertion. Compare the reported counts. Decorations are static and do not inherit movement groups. No AI, live preview, music triggers or third-party assets are included.
