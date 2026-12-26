# OpenTS-A

**OpenTS-A** brings *Command & Conquer: Tiberian Sun* and its *Firestorm* expansion to Android. It’s a free, unofficial port of [OpenTS](https://github.com/OpenTS-Developers/OpenTS), maintained by **GEARS0FUMP45**.

Play the original campaigns and skirmishes with Modern Touch controls or a mouse and keyboard. Multiplayer includes LAN matches and experimental public lobbies, with room codes, chat, player profiles and match history.

**In development:** Co-Commanders is a campaign co-op mode where two players share one faction while using independent cameras, colour-coded selections and separate production queues. Check the release notes for what’s available in each build.

## Install on Android

1. On a **64-bit ARM device running Android 8.0 or newer**, download the Android **APK** under **Assets** on the [latest release page](https://github.com/g0ump45/OpenTS-A/releases/latest). Open it and follow Android’s installation prompts.
2. Launch OpenTS-A, choose your game language and tap **Download freeware game files**. Keep the setup screen open until installation finishes.
3. If you prefer a manual install, download the game-files ZIP from [GitHub Releases](https://github.com/g0ump45/OpenTS-A/releases) and select it with **Choose installation ZIP**. You can also import an existing installation folder. See the [game-file guide](docs/ANDROID-GAME-FILES.md) for compatible files and language options.

For updates, use **Check for updates** in the app or install the latest release APK over your existing installation. If Android reports a signing mismatch, back up your saves and game files before uninstalling an older test build. For multiplayer, use matching builds and game data.

For Russian, select **Русский** and import your existing Russian installation as a folder or ZIP. See [Russian game-file import](docs/ANDROID-GAME-FILES.md#import-a-russian-installation).

See the [Android build guide](docs/ANDROID-BUILD.md) if you want to build from source.

## Modern Touch controls

| Gesture | Action |
| --- | --- |
| Tap a unit | Select it |
| Tap the ground or an enemy with units selected | Move or attack |
| Hold and drag | Pan the battlefield by default |
| Double-tap a unit | Select units of the same type |
| Drag on the second tap | Draw a selection box by default |
| Pinch | Zoom the battlefield |
| Long-press the ground | Attack-move |
| Stationary two-finger tap, lifting both within 250 ms | Right-click at the first finger’s position |
| Hold a production icon for half a second, then release | Pause production. Repeat to cancel |
| Touch near a battlefield edge | Scroll when edge scrolling is enabled |

Turn **Swap pan / box drag** off to select with a single drag and pan by dragging on the second tap. Open **Groups +** beside the production sidebar to assign or recall control groups. Tap **Base** to centre the camera on your base.

USB and Bluetooth mice and keyboards support game shortcuts, drag selection and wheel zoom. Open **Options → Game Controls → Touch Controls → Controls Guide** or see the [full touch-control guide](manual/content/systems/android-touch-controls.md).

## Support

Support is optional. All features stay free. Donations do not buy game files or content. Support development on [Ko-fi](https://ko-fi.com/gears0fump45) or [GitHub Sponsors](https://github.com/sponsors/g0ump45). You can also find **Support Development** under **About OpenTS-A** in the game.

## Special thanks

Thank you to [BaikalMine](https://github.com/BaikalMine) for [Russian language support](https://github.com/g0ump45/OpenTS-A/pull/7), Cyrillic fonts and testing with Russian game files.

A big thank-you to **Mark Feuerborn** for his ideas, suggestions, testing and bug reports. Mark's suggestions brought OpenTS-A to multiple devices while he also put LAN multiplayer through its paces across Android, the Retroid Pocket 6 and the VisionFive 2. His detailed logs and screenshots helped me track down menu overlaps and investigate minimap alerts and multiplayer desyncs.

Mark also ported **Dune II to an ESP32 microcontroller**. Check out his project on [Mark Feuerborn’s GitHub](https://github.com/MarkFeuerborn).

## Credits and licence

Thanks to the [OpenTS developers](https://github.com/OpenTS-Developers/OpenTS) for the engine behind this port.

**Westwood Studios** created Tiberian Sun and Firestorm, and **Electronic Arts** published them. OpenTS-A is an unofficial project and is independent of Electronic Arts. Game names and assets belong to their respective rights holders.

See [LICENSE.md](LICENSE.md) for GPLv3 and additional terms, and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for third-party notices.
