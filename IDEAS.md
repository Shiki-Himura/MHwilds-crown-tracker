# Ideas

Feature ideas to consider, not commitments. Move an idea to [TODO.md](TODO.md) when it has a clear scope.

| Idea | Why it might help |
| --- | --- |
| **Location and crown-size filters** | Show which monsters in a region still need a small or large crown, so players can plan a hunting route. |
| **Progress backup and restore** | Let players move their crown collection to another PC without copying Windows settings by hand. |
| **Crown quest hints** | Highlight verified guaranteed-crown quests and distinguish permanent quests from rotating events. |
| **Element targeting notes** | Explain when the best element depends on hitting a specific body part or waiting for a combat state. |
| **[WeaknessIndicator installer](#weaknessindicator-installer)** | Help players set up in-game weakness indicators from the original Qt Windows tracker. |

## WeaknessIndicator installer

1. **Mods → WeaknessIndicator** opens a separate installer window with instructions and a **Browse** button to select and validate the Monster Hunter Wilds game folder.
2. **Install REFramework** checks for an existing installation and skips it if present. Otherwise, it fetches and installs the official Monster Hunter Wilds release from the upstream REFramework repository.
3. A separate **Install** button gets the WeaknessIndicator archive through an authorized Nexus Mods download, or lets the player select a local archive if direct download is unavailable. It extracts to the game directory documented by the mod and reports progress. Both install steps silently skip existing files without overwriting them.
4. Only after verifying the installation does the installer show **100%** and enable **Finish** in the bottom-right corner to close the window. If an error occurs, the installer reports it and leaves **Finish** disabled.
