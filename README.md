# TyzenTube

![TyzenTube folded ribbon](sce_sys/launch-background-source.png)

**TyzenTube is a native YouTube client for PS5 homebrew.** Browse with a DualSense controller, build a watch queue without leaving playback, or switch to an audio spectrum for music and podcasts.

[Releases](https://github.com/vexashen/TyzenTube/releases) · [Controller guide](#controller-guide) · [Build instructions](#build-and-package) · [Report a problem](https://github.com/vexashen/TyzenTube/issues)

| Release candidate | Title ID | Console version | Section |
| --- | --- | --- | --- |
| 1.36.1 | `PPSA97425` | `01.036.001` | Media |


See the [1.36 onboarding and accessibility changes](release/NOTES.md). This build is a console test candidate.

On first launch, choose **Search as guest** or **Sign in**. Press Square to toggle reduced motion before continuing. Guest mode remembers your choice. You can connect an account later in Settings.
**Testing status** — The native build, archive and host previews have been checked. This candidate needs console testing before distribution. This project requires a PS5 homebrew environment that can mount native application folders.

## Highlights

- Browse shelves, watch videos and manage a queue while a mini-player stays on screen.
- Personalize Home, reorder sidebar sections and keep favorites, pinned searches and themes with each recognized profile.
- Turn on Audio only for an audio-reactive spectrum in Aurora, Sunset, Glacier or Podcast style.

## Interface previews

![Home](docs/screens/TyzenTube-02-home.png)

[Player](docs/screens/TyzenTube-15-controls.png) · [Settings](docs/screens/TyzenTube-13-settings.png) · [Opening a video](docs/screens/TyzenTube-15-player.png)

These desktop renders use sample content. Startup time depends on stream availability, network conditions and the decoder. Preloading is optional under Settings → Developer.

## Install the release candidate

Choose **TyzenTube-PS5-1.36.1.zip** from the release assets when available. GitHub’s automatic source archives do not include the executable.

1. Close the app. Back up existing data privately before changing installations.
2. Extract **TyzenTube-PS5-1.36.1.zip** directly into **/data/homebrew/**. The archive already contains **PPSA97425/**. Verify that the result is **/data/homebrew/PPSA97425/eboot.bin**.
3. Rescan in ShadowMount and look under Media. Check the version in Settings.

This title has a new identity. Keep any older installation and its data until you have tested the new one. Do not copy an old folder over this release or overwrite another title. The earlier private ID PPSA98642 conflicts with YmirStation. Profiles, account sessions and watch positions do not migrate automatically. You may need to sign in again.

## Controller guide

| Where | Control | Action |
| --- | --- | --- |
| Browsing | D-pad, Cross, Circle | Navigate, confirm, back with default bindings |
| Home | Square | Open card actions, favorite a channel or hide a shelf |
| Home or mini-player | R3 | Open the watch queue |
| Queue | L1 or R1, Square | Move or remove the selected item |
| Playback | L3 | Toggle the mini-player with default shortcuts |
| Mini-player | L1 or R1, Triangle | Move or resize |
| Search | R3 | Pin or unpin the current search |
| Sidebar | L1 or R1, Triangle | Reorder sections or remove a pin |

Find profile export, import, themes and the audio visualizer in Settings → User interface. Profile exports are local, unencrypted snapshots of viewing preferences and shortcuts. Keep them private.

## Make it yours

- **Home** — Choose Recommended, Continue first, Subscriptions first or Grid. Hide a shelf from its card menu and restore it from Settings → User interface.
- **Shortcuts** — Pin up to eight channels and eight searches per profile. Move the twelve main sidebar sections with the shoulder buttons.
- **Queue** — Use Play next to put a video first or Add to queue to append it. The queue holds 50 distinct videos and clears on a profile switch or restart.
- **Mini-player** — Browse Home while a video plays. Choose one of three sizes and four corners. Square adds the focused video. Circle restores full screen.
- **Return to playback** — Press L3 within ten seconds of exiting. Eligible videos stay paused for the first five seconds. Later returns can require reopening the stream.
- **Audio only** — Choose a spectrum style under Settings → User interface. Podcast uses shorter bars and fewer effects. Turn on reduced motion for a calmer background.
- **Profile backups** — Export before making changes. Select Import twice within five seconds to restore the current profile. Guest preferences apply until a channel is confirmed.

## Troubleshooting

| Symptom | First check |
| --- | --- |
| Missing Media tile | Check for a duplicate PPSA97425 folder, confirm that eboot.bin sits at its root, then rescan. |
| Wrong version | Check Settings for TyzenTube v1.36.1 and verify which title ID is mounted. |
| Slow start or buffering | Use Square during playback with default controls to inspect playback metrics. Try a lower quality and compare another video. |
| Settings appear different | Check which channel is signed in. Guest and confirmed profiles have separate preferences. |

When reporting a problem, include the app version, firmware, launcher version, reproduction steps and whether it happens as a guest. Remove personal data and tokens from any screenshots.

## Privacy and limitations

Guest browsing is available. Signing in contacts Google and YouTube. Connected features can contact third parties, including SponsorBlock. The app can store account tokens in its sandbox and in an installation-folder backup. Keep auth.json, yt-token.json, logs, QR codes, pairing information and profile exports out of releases and support posts. Turn off network log sharing when finished. Do not distribute an installation copied from a console.

Availability, authentication, video quality and playback depend on external services. Audio only can still fetch a small video stream. TyzenTube checks this repository for published releases after launch. Disable checks in Settings → General. Install updates manually. Diagnostics runs network tests, but report uploads require Triangle.

## Build and package

Use Linux with LLVM 19, Ninja, GNU Make, Python 3, Git, curl and the dependencies in the build scripts. The first command restores large assets from lossless chunks and checks their SHA-256 hashes. It preserves existing files. Run from the repository root.

```sh
python3 tools/restore-assets.py
export PS5_CLANG=clang USE_CCACHE=0
make deps
make pacbrew
make
make test-integration
python3 tools/package-tyzen.py
```

The normal make ZIP is flat for legacy uploaders. Use the **TyzenTube-PS5-1.36.1.zip** generated by the last command for the catalog. See [release preparation](release/REVIEW.md). To regenerate artwork, use ImageMagick 7, Pillow, a C++17 compiler and Inter Bold with `bash tools/brand-assets.sh /path/to/Inter_700Bold.ttf`.

## Credits

TyzenTube is an independent fork of [ytps5-sponsorblock](https://github.com/animatian112/ytps5-sponsorblock), derived from [ytps5](https://github.com/haasele/ytps5) and the PS5 homebrew UI and native app boilerplate projects. It is not affiliated with Sony, YouTube, Google, Samsung, the Linux Foundation or the separate TizenTube project. Product names belong to their owners.

Project code is licensed under GPL-3.0-or-later. See [LICENSE](LICENSE), [third-party notices](THIRD_PARTY_NOTICES.md), the licenses under assets and [additional acknowledgements](release/third-party). The new ribbon artwork was generated for this fork with AI assistance. The TyzenTube wordmark uses Inter Bold.
