# Monster Hunter Crown Tracker

A Qt desktop tracker for small and large crowns in **Monster Hunter Wilds**. Crown
progress is stored locally.

![Monster Hunter Wilds Crown Tracker dashboard](docs/screenshots/tracker.png)

## Features

- Mark crowns as **Needed** or **Owned** on each monster card. Gold indicators
  beside the monster's name show owned crowns.
- Search by monster name or select **Still needed** to filter the roster.
- Select a monster's icon to open its details, including known locations, a
  named hunt and its minimum Hunter Rank. Select the hunt name to open its
  community Wilds Wiki quest page. Click outside the card or press **Esc** to
  dismiss it.
- See the highest normal elemental hitzone values on the monster icon, including
  ties. Hover over a badge to read its name.
- Switch between the muted sage and dark woodland themes with **Dark mode**.
  The tracker remembers your choice.

Alpha Doshaguma tracks only the large gold crown, which is guaranteed in the
[story hunt](https://www.powerpyx.com/monster-hunter-wilds-trophy-guide-roadmap/).
Regular Doshaguma tracks both sizes. Flora and fauna requirements remain a
placeholder.

### About the monster data

The rank shown is for the named hunt, not a universal free-roam unlock or a
guarantee of a crown; story progress can still be required. Title-update unlock
prerequisites are shown separately. See the Wilds Wiki's
[assignments](https://monsterhunterwilds.wiki.fextralife.com/Assignments),
[optional quests](https://monsterhunterwilds.wiki.fextralife.com/Optional_Quests),
and [patch notes](https://monsterhunterwilds.wiki.fextralife.com/Patch_Notes).

Element values were cross-checked against the
[Wilds Wiki](https://monsterhunterwilds.wiki.fextralife.com/Large_Monsters) and
[Kiranico](https://mhwilds.kiranico.com/data/monsters). They are best-case
body-part values, not whole-monster rankings. For example, Dragon's peak is on
Gore Magala's antenna and Guardian Doshaguma's forelegs. Arkveld uses its
charged-chain hitzone, and Alpha Doshaguma uses Doshaguma's species data.

Rimechain Peak is a quest area, not a crown-farming location in the tracker.
Its confirmed hunts are [Jin Dahaad](https://monsterhunterwilds.wiki.fextralife.com/The_Rimechain_Trial),
which [does not award size crowns](https://www.powerpyx.com/monster-hunter-wilds-all-monsters/),
and [Omega Planetes](https://monsterhunterwilds.wiki.fextralife.com/Planetes_Protocol_(Savage)),
for which no size crowns were verified. The Nerscylla in the Omega fight is a
clone, not a normal Nerscylla hunt.

### Progress migration

On the first launch after updating, the tracker imports crowns stored by older
versions. If an old position could refer to two different monsters, choose the
correct monster for each crown or leave it unassigned. The original entries are
retained in the `legacyCrownBackup` settings group. **Reset Crowns** clears
current progress without reimporting that backup.

## WeaknessIndicator installer (Windows)

The tracker can install the separately downloaded
[WeaknessIndicator mod](https://www.nexusmods.com/monsterhunterwilds/mods/367)
and [REFramework](https://github.com/praydog/REFramework).

1. Close Monster Hunter Wilds and open **Mods → WeaknessIndicator** in the tracker.
2. Select **Select game folder** and choose the folder containing `MonsterHunterWilds.exe`.
3. Select **Open Nexus Mods**, download the WeaknessIndicator ZIP in your browser,
   then select it with **Select mod archive** (ZIP or RAR). RAR extraction requires
   7-Zip or WinRAR to be installed. The installer checks for REFramework,
   downloads and installs the official Wilds release if missing, then installs
   the mod into the selected game folder. The installer does not sign in to Nexus or
   accept download credentials.
5. Select **Finish** once REFramework and the copied files have been verified.

For PAK-based downloads, the installer creates or reuses `pak_mods` in the game
folder and puts every `.pak` file directly inside it, keeping its original name
even if the ZIP nests it. Other files keep their relative paths. A ZIP without
a non-empty PAK or a Lua script under `reframework/autorun` is rejected.

For manual PAK installation, install REFramework, create `pak_mods` next to
`MonsterHunterWilds.exe`, and extract the `.pak` files directly into that folder.
Keep their original names; do not put the PAKs beside the executable.

The installer never overwrites existing files; differing files are reported as
conflicts. Verification is a file check, not an in-game compatibility test.
The installer does not launch the game.

## Building and packaging

Build `MonsterHunterCrownTracker.pro` with Qt Creator using a Qt kit with
Widgets and C++17 support. On Windows, the installer also uses Qt Network.

To package a Windows build, run `deploy.bat` after building in Qt Creator. It
packages the newest tracker executable under `build` without rebuilding it.
Open `MonsterHunterCrownTracker.exe` from the new
`dist\MonsterHunterCrownTracker-portable-*` folder, and keep the entire folder
together when moving it. Crown progress remains in your Windows user settings,
not in the portable folder.

For a custom build location, run:

```bat
deploy.bat "<built executable>" "<Qt kit bin directory>"
```

## Contributing

See [TODO.md](TODO.md) for actionable work and [IDEAS.md](IDEAS.md) for
potential features.

- Update the version in the About dialog (`MainWindow::on_actionAbout_triggered`
  in `mainwindow.cpp`) with each app change. Use a patch bump for small updates.
- Add a monster to `roster` in `crownprogress.cpp` with its locations, hunt rank,
  quest name, best elements, and any prerequisite or crown-size exception. Keep
  existing IDs stable because saved progress and icon paths use them. Do not edit
  the frozen legacy slot mapping when changing the roster.
- Add `<id>.png` under `MHWilds_Icons` and register it in `MHWildsIcons.qrc`.
  The app and QtTest runner share this manifest through `tracker.pri`.
- Add detail fields in `monsterdetailssheet.cpp` and theme rules in
  `dashboardtheme.cpp`. `MainWindow` coordinates the dashboard and filters.

## Credits

- **WeaknessIndicator** is by **celuloid**. Download it from its
  [Nexus Mods page](https://www.nexusmods.com/monsterhunterwilds/mods/367).
- **REFramework** is by [praydog and contributors](https://github.com/praydog/REFramework)
  and is distributed under its own [MIT license](https://github.com/praydog/REFramework/blob/master/LICENSE).
- Monster Hunter Wilds and its associated artwork are the property of Capcom.
  Monster data references are linked above.

## License

The tracker's original code and documentation are available under the
[MIT License](LICENSE). Third-party mods, frameworks, artwork, and other
assets remain subject to their respective owners' rights and license terms;
the tracker license does not grant rights to them.
