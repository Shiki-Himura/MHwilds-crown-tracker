# MonsterHunterCrownTracker

Track small and large crowns for Monster Hunter Wilds. Crown progress is stored locally.
Select a crown button on a monster card to switch it between **Needed** and **Owned**.
Alpha Doshaguma tracks only the large gold crown, which is guaranteed in the
[story hunt](https://www.powerpyx.com/monster-hunter-wilds-trophy-guide-roadmap/).
Regular Doshaguma still tracks both sizes.
The small and large crown indicators beside each monster's name are gold when owned.
Search by monster name or switch to **Still needed** to see monsters missing either crown.
Select a monster's icon to slide its details card up from the bottom of the tracker,
with a larger icon centered above the monster's name.
Click outside the card or press **Esc** to dismiss it. The card lists known locations
and the minimum Hunter Rank for a named hunt. Select the hunt name to open its
community Wilds Wiki quest page in your default browser. That rank is not a universal free-roam
unlock or a guarantee of a crown; story progress can still be required. Title-update
unlock prerequisites are shown separately from the quest rank. See the Wilds Wiki's
[assignments](https://monsterhunterwilds.wiki.fextralife.com/Assignments),
[optional quests](https://monsterhunterwilds.wiki.fextralife.com/Optional_Quests), and
[patch notes](https://monsterhunterwilds.wiki.fextralife.com/Patch_Notes).
Element badges on the lower-right of the monster icon show the highest normal
elemental hitzone values, including ties. Hover over a badge to read its name.
The values were cross-checked against the
[Wilds Wiki](https://monsterhunterwilds.wiki.fextralife.com/Large_Monsters) and
[Kiranico](https://mhwilds.kiranico.com/data/monsters). These are best-case body-part
values, not whole-monster rankings; for example, Dragon's peak is on Gore Magala's
antenna and Guardian Doshaguma's forelegs. Arkveld uses its charged-chain hitzone,
and Alpha Doshaguma uses Doshaguma's species data. Flora and fauna requirements
remain a placeholder.

Rimechain Peak is a quest area, not a crown-farming location in the tracker.
Its confirmed hunts are [Jin Dahaad](https://monsterhunterwilds.wiki.fextralife.com/The_Rimechain_Trial),
which [does not award size crowns](https://www.powerpyx.com/monster-hunter-wilds-all-monsters/),
and [Omega Planetes](https://monsterhunterwilds.wiki.fextralife.com/Planetes_Protocol_(Savage)),
for which no size crowns were verified. The Nerscylla in the Omega fight is a clone,
not a normal Nerscylla hunt.
Use **Dark mode** in the header to switch between the muted sage theme and the dark woodland
theme. The tracker remembers your choice.
Monster icons in `MHWilds_Icons` are named after their stable roster IDs, such as
`guardian-doshaguma.png`.

On first launch after updating, the tracker imports crowns stored by older versions. If an old
position could refer to two different monsters, choose the correct monster for each crown or
leave it unassigned. The original entries are retained in the `legacyCrownBackup` settings group.
Reset Crowns clears current progress without reimporting that backup.

## WeaknessIndicator (Windows)

Close Monster Hunter Wilds and open **Mods → WeaknessIndicator** in the Qt tracker. Use **Browse** to choose the folder containing `MonsterHunterWilds.exe`. Click **Install REFramework** to check for an existing copy or download the official Wilds release.

Use **Open Nexus Mods** to download the WeaknessIndicator ZIP through your browser, then select it with **Install**. The installer does not sign in to Nexus or accept download credentials. It extracts into the selected game folder, preserving the ZIP's relative paths. Existing files are never overwritten; a file that differs from the archive is reported as a conflict.

**Finish** is enabled only after the installer verifies REFramework and checks the copied files against the selected ZIP. This is a file check, not an in-game compatibility test. The installer does not launch the game.

## Extending the tracker

See [TODO.md](TODO.md) for actionable work and [IDEAS.md](IDEAS.md) for potential features.

- Update the version in the About dialog (`MainWindow::on_actionAbout_triggered`
  in `mainwindow.cpp`) with each app change. Use a patch bump for small updates.
- Add a monster to `roster` in `crownprogress.cpp` with its locations, hunt rank,
  quest name, best elements, and any prerequisite or crown-size exception. Keep existing IDs
  stable because saved progress and icon paths use them. Do not edit the frozen
  legacy slot mapping when changing the roster.
- Add `<id>.png` under `MHWilds_Icons` and register it in `MHWildsIcons.qrc`.
  The app and QtTest runner share this manifest through `tracker.pri`.
- Add detail fields in `monsterdetailssheet.cpp` and theme rules in
  `dashboardtheme.cpp`. `MainWindow` coordinates the dashboard and filters.

To package a Windows build, build the app in Qt Creator and run `deploy.bat`.
It packages the newest tracker executable under `build` without rebuilding it.
Open `MonsterHunterCrownTracker.exe` from the new `dist\MonsterHunterCrownTracker-portable-*`
folder, and keep that entire folder together when moving it. Crown progress is
still saved in your Windows user settings, not in the portable folder.
For a custom build location, run `deploy.bat "<built executable>" "<Qt kit bin directory>"`.