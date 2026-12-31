> Archived development history through 1.24. Never use these old installation paths for TyzenTube 1.25. See the root README for the current package.

# TizenTube PS5 v1.24.0
Unofficial native fork of https://github.com/animatian112/ytps5-sponsorblock.
Independent of Samsung, YouTube and other TizenTube projects.
Modified 2026-12-30. New artwork, TV sidebar, clock and card styling,
Media metadata, manual updates, distinct HTTP 401 handling, video and
same-language audio fallback, retry and sign-in controls. No ProsperoWeb.
This build reuses PPSA98642. Close the prior version first. Extract the flat
PPSA98642.zip into /data/homebrew/PPSA98642/ exactly once and rescan.
Keep any yt-token.json private. If the launcher retains the old Games entry,
refresh its registration. Look under Media. No console tests performed.
Build on Linux with LLVM 19, Ninja and prerequisites in the upstream README.
Export PS5_CLANG=clang and USE_CCACHE=0, then make pacbrew and make.
The OpenGL archive uses the original pinned checksum with a JVK3R mirror.
See LICENSE and THIRD_PARTY_NOTICES.md. Upstream README IDs do not apply.

## 1.2 changes
Square on a failed video tries automatic format selection with a lower
resolution ceiling. Cross retries the requested title. The temporary cap clears
on the next video or when choosing a quality. If playback breaks twice with
automatic quality enabled, the second reconnect can also lower resolution.
The standard sign-in flow is still required for restricted streams.
The Cinema header shows watch progress and quality when supplied by the feed.
To run the recovery tests from the project directory, use
clang++ -std=c++20 -Isrc tests/recovery_smoke.cpp src/app/playback_end.cpp -o /tmp/recovery && /tmp/recovery

## 1.3 changes
Guest Home shows up to 12 unfinished videos from the current recommendations
when resume is on. The list uses existing local positions. Channel cards
stand in for missing thumbnail images. Search suggestions clip cleanly and
fit long labels. The player highlights the focused button and shows its
quality in a badge. Desktop snapshots use sample data and a mock player.

## 1.4 changes
Settings > User interface offers Cinema, Compact and Large cards. Each sets
the layout, grid density, title lines and rounded corners. Settings >
SponsorBlock includes Sponsors only, Ask first and Quiet skips. A preset
enables SponsorBlock and changes the eight timed category rules. Highlight,
whole-video notices, reporting and excluded channels are preserved.

In Settings > Remote control, enable casting and choose Get a TV code.
Use the YouTube mobile app's Watch on TV menu to link. The number hides
after two minutes on this page or when leaving the panel. Hiding it does
not revoke the code or unpair phones. No real phone or PS5 was available
for verification. The pairing log no longer prints codes. The network
worker can interrupt an idle poll for a new code. Media retry delays
can be cut short by seeking outside the buffer or stopping playback.

Preset serialization test on Linux:
clang++ -std=c++20 -Isrc tests/presets_smoke.cpp src/core/settings.cpp -o /tmp/presets && /tmp/presets

## 1.5 playback update
The loading watchdog now checks the deadline and changes the player state
under one lock. It no longer copies video metadata on every frame.
High resolution decoder startup errors request another format up to 1080p.
Hardware reset failures can trigger software recovery. If NV12 upload fails,
the current app session disables GPU conversion and retries at the playhead.
When Step down when lagging is enabled, two four-second periods of at least
12 late frames each trigger a temporary resolution reduction. Startup,
pauses and large seeks reset the measuring window. This setting does not
change your saved resolution. Last frames can drain before playback ends.

On the console, try one public video at 1080p first. Settings > Developer >
Stats for nerds shows the requested format, active decoder, queue, late
frames, update and upload timing, and time to first upload. If the video
works, compare it with Hardware mode using the same video. Try a seek,
pause and resume, then switch videos. No hardware throughput or live
YouTube results are claimed. HTTP 403 responses may still occur.

Run the policy tests from the project directory:
clang++ -std=c++20 -Isrc -ffunction-sections -Wl,--gc-sections tests/playback_policy_smoke.cpp src/yt/codec.cpp src/yt/types.cpp -o /tmp/policy && /tmp/policy

## 1.6 Cinema Home
Home shows the focused video's title, duration, metadata and playback progress.
Press Cross to play (Circle if swapped) or Square for more options.
The backdrop fades between selections and uses original artwork while waiting
for thumbnails. Compact mode remains available. Desktop previews use sample data.
PS5 playback and Media placement still require console verification.

## 1.7 Startup and controls
Separate VOD audio and video requests can now overlap. After open or seek,
recorded playback can start with 250 ms of queued audio and two pictures.
Live keeps 600 ms and four pictures. These are queue targets, not delays or
guaranteed startup times. A smaller queue may expose stalls on uneven links.
A single seek waits 220 ms for another press, repeated seeks wait 320 ms.
A time label works without a storyboard. Loading and buffer indicators distinguish
opening a stream from waiting for more frames.

Compare the same public 1080p video three times per build. In Settings >
Developer > Stats for nerds, record first upload and watch for late frames
and stalls in the first minute. Ready measures time from requesting the video
until the player is handed to the screen. First upload includes ready plus
time to upload a picture, excluding TV display latency. Neither measures access
denials. A 403 still requires a separate diagnosis.

Host test for request overlap (Linux with libcurl and FFmpeg headers):
g++ -std=c++20 -Isrc tests/range_overlap_smoke.cpp src/platform/ps5/range_stream.cpp -lcurl -pthread -o /tmp/range-test
python3 tests/range_overlap_fixture.py /tmp/range-test

## 1.8 Focused video preload
Enabled by default in Settings > Developer > Preload focused videos.
Home, Search, Subscriptions and History can send the selected video ID to
YouTube before Play, using the current login when available. This uses data
and may affect recommendations. Live cards, Shorts, channels and playlists
are excluded. In v1.8 no media bytes, decoder or watch-history ping were started by
this feature. One background lookup may involve multiple HTTP requests.
The selection must settle for 0.8 seconds and new lookups are spaced at least
six seconds apart. One matching result is eligible for reuse for 30 seconds.
Pressing Play before a result is available uses the normal startup path.
Disabling stops further lookups and clears cached details. A request already
in progress can finish. Failed cached opens get a fresh lookup.

For console comparison, enable Stats for nerds. Compare Ready and First
upload for the same public video with preloading off and then on after
leaving focus still for several seconds. The log records "startup: focused
video metadata hit" on reuse. Network and console performance may vary.

## 1.9 Video prebuffer
Settings > Developer > Preload focused videos now also requests up to
512 KiB of compressed video for an eligible selection. This is on by default
and respects the saved v1.8 toggle. Turn it off to avoid background usage.
The app can send selected IDs to YouTube even when you never press Play.
The lookup limits and 30-second validity period above still apply.

Only direct HTTPS video formats are eligible. Live streams, audio-only
mode, deferred streams, and formats requiring URL processing use normal
startup. Play does not wait for an unfinished preload. An accepted partial
response must start at byte zero, have the right length, and match the final
stream URL before the player uses it. The next read continues at the first
uncached byte. The decoder and sound start on Play. The prefix can end in
the middle of a frame, and some files require additional reads or seeking.

When testing on PS5, compare three runs of the same video from the beginning
with preloading on and off. With it on, pause on the card for a few seconds
before pressing Play. Check the log for "startup: reused" and compare First
upload under Stats for nerds. Metadata hits alone do not prove video reuse.
There is no measured PS5 speedup or confirmed fix for YouTube access errors.

Host range test with libcurl and FFmpeg headers installed
g++ -std=c++20 -Isrc tests/prefix_smoke.cpp src/platform/ps5/range_stream.cpp src/platform/ps5/http_curl.cpp -lcurl -pthread -o /tmp/prefix-test
python3 tests/prefix_fixture.py /tmp/prefix-test

## 1.10 Launch and browsing performance
Home builds the visible layout only. Row and grid cards now request images
near the selection during updates, avoiding a full-feed queue on creation.
During the first 90 frames, navigation and slow frames, the app schedules
up to two thumbnail workers and uploads one image per frame. Images farther
down can fill in later. Cache maintenance starts after 300 frames or when
needed due to disk pressure or repeated writes.

The main loop overlaps fallback font loading with setup. Larger files use
256 KiB reads. The icon pack stores existing pixel data for direct upload,
with a PNG fallback. After changing icons, regenerate the pack before make
with python3 tools/pack-icons.py (requires Pillow).

Compare the same account on two launches. Try moving right as soon as the
first row appears. In /download0/hui/dev/yt.log the boot lines report time
to first swap, wait for the font thread, and frame statistics for the first
five seconds after that swap. The input-frame peak measures frame processing
including swap, not physical controller-to-screen latency. No console timing
has been measured for this build.

## 1.11 Performance monitor and browsing
Settings > Developer > Performance monitor is off by default. It shows
average FPS, mean and maximum frame time for the last sampling window
(about half a second), the app's live heap allocation in MiB, and a graph
of 36 frames. The graph is green up to 18 ms, amber through 33.34 ms and
red above that. Heap excludes graphics allocations outside the app heap.
During playback the second line shows active decoding mode, source height,
video buffered ahead in seconds, and the total frames dropped late.
Stats for nerds still includes the time to first upload. The monitor costs
some rendering time. Disable it for ordinary viewing.

Home can show up to 150 locally saved guest cards on the next launch.
Account caches remain separate. Only shelves near the visible window and
selection animate. The player updates nearby recommendation images when
the shelf is shown. Under load, new hq720 backdrop images can be reduced
in resolution in memory. Matching, cold mqdefault card textures can be
refilled at cache capacity. Playback takes priority over Home fetches in
the same job batch and can stop additional Home pages. An in-progress
network call can still take time. Hardware decoding policy is unchanged.

Test with the same account twice. Scroll immediately on the second launch,
then compare the graph with navigation at rest. Try the same 1080p video
and compare the buffer and late-frame count over 60 seconds. No PS5 timing
or YouTube access result is implied by desktop tests.

## 1.12 Text rendering and scrolling
Left-aligned text now computes its width as it places glyphs. Simple title
truncation accumulates prefix widths while contextual text keeps the original
shaping path. Common ASCII characters skip emoji matching unless they could
begin a keycap. A bounded 256-slot in-memory cache reuses fitted video card
titles and subtitles. UTF-8 truncation removes the whole last code point.

For the desktop text test, run from the source directory with a C++20 compiler
and compare output to the same test compiled against the v1.11 font sources.
clang++ -O2 -std=c++20 -Isrc tests/text_perf_smoke.cpp src/gfx/font.cpp src/gfx/emoji.cpp src/gfx/bidi.cpp src/core/save_file.cpp -o /tmp/text-test
/tmp/text-test > /tmp/text-results
The console monitor remains available in Settings > Developer. This update
does not change playback formats, decoding or network behavior.

Run bash tools/bench-scroll.sh on Linux to reproduce the 600-card desktop
fixture. The input walks down and up 60 shelves with 10 cards each. Thumbnail
lookups are intercepted, so the benchmark excludes networking, GPU rendering
and display synchronization. It measures the CPU work of 1,440 updates and
draw-list preparations. Discard the first pass when comparing warm runs.

## 1.13 Rendering and frame pacing
Startup now initializes only the graphics programs that the interface uses.
The Search keyboard skips a redundant scene replay and blur. Glyphs and
images fully outside the current clip rectangle are skipped, with a small
margin for antialiasing. The renderer sets fixed texture assignments once
and avoids setting up unused mesh and video programs on each layer.

Thumbnail uploads share a 768 KiB per-frame budget with at most three images.
A larger first upload can proceed alone. Startup, navigation, video playback
and the eight frames after a frame over 24 ms use at most one upload per frame.
Thumbnails can take longer to appear during a sustained slowdown.
The display still uses synchronized swaps. Decoder and network settings are
unchanged.

On the desktop, the same 43 snapshots submitted 18,601 shapes versus 21,743
in v1.12. These counts do not measure console FPS or startup latency. Compare
the Performance monitor peaks while scrolling Home and opening Search.
Run the upload scheduling smoke test from the project root using
g++ -std=c++20 -Isrc tests/upload_budget_smoke.cpp -o /tmp/uploads && /tmp/uploads

## 1.14 Playback responsiveness

Eligible VP9 streams try Videodec2 before starting software decoder threads. Hardware decoding remains experimental. Unsupported high resolutions can fall back to lower streams.

On demand, the initial audio target is 180 ms and the seek target is 140 ms. Sustained empty audio raises the target to 350 then 550 ms. Each 20 seconds of stable audio lowers it one step. Live stays at 600 ms. Picture targets respect queue capacity. Single seek taps wait 160 ms and repeated taps wait 280 ms.

With focused preloading enabled, autoplay can prepare one upcoming video during the last 4–15 seconds. After 12 seconds without a new picture during normal on-demand viewing, the player can reopen at the current position using the existing retry budget.

These are policy settings. Measure launch, first picture and seek latency separately on console. Test an uncached video, a repeat play, a long pause and several seeks with the performance monitor enabled.

## 1.15 Home and History

The profile fades in with the left panel. Search stays visible. The top right shows a smaller logo and optional clock. Glow gives the rows 48 more vertical units at 1080p. Rows and grids reuse thumbnail addresses between frames.

History asks for more when about three rows remain. It can read nested TV continuation tokens and drops overlapping video IDs on subsequent pages. Paging ends on repeated tokens, no new videos, or a missing continuation. Test signed in with more than a page of history.

## 1.16 Channel portraits

Home shelves and feed grids show UC channel entries with circular, center-cropped artwork, a circular selection ring and centered labels. Missing portraits use a letter or profile silhouette. Video cards keep their usual shape. The grid skips video branding requests for channel entries. Video placeholders reuse fitted text.

## 1.17 Browsing

On Home, History and Subscriptions, holding the D-pad on cards gradually reduces the repeat interval from 110 to 90 to 72 ms. The initial delay stays at 350 ms. Single presses and playback controls keep their existing behavior.

When refreshing a grid or a matching shelf, restore the selected video by ID. If it disappears, keep the closest valid index. No viewing positions are written to disk by this feature.

Thumbnail requests favor recent frames and prioritize focused cards within a frame, then nearby cards, then lookahead. Ready images compete for the same bounded upload budget. Check returning to Home after playback and scrolling down a long History on the console.

## 1.18 Cinema and History

Cinema samples a 10 by 6 grid of pixels on the thumbnail worker and blends a subdued tint into the page. The player and account storage are unchanged. Browse cards use labeled placeholders while images load.

Under Settings > User interface, enable Reduce browsing motion to snap between cards, skip browsing zoom and remove Cinema fades. This does not disable every animation in the app.

In History, Triangle jumps to the next loaded video with 3–95% watched and wraps around. It skips live streams and the current card. Progress depends on the account feed. YouTube's ordering is preserved.

## 1.19 Playback controls

Press R3 during normal video playback to open Quick quality. Auto and one SDR format per available resolution are offered. The full Video formats panel still lists individual streams. Changing formats reopens playback at the current position. Above 1080p remains experimental.

Seek previews favor 320-pixel source frames where available. The preview fits inside a 456 by 310 area at 1080p. A timestamp appears while the image loads or when no storyboard is available.

After four seconds of waiting, Square can reopen a stalled video at the current position. For on-demand picture freezes, automatic retries are limited to two before a healthy playback interval resets the budget. The second may lower the cap when automatic quality recovery is enabled and no manual override is active. The log records stall timing, buffered seconds and resolution.

Returning to an unchanged signed-in Home skips a redundant feed rebuild. Guest resume updates still refresh.

## 1.20 Player and browsing

Look for TizenTube v1.20.0 above the tiles on the Settings screen. The installed version comes from the packaged content version (01.020.000). Under Settings > Player, assign L3, R3, Touchpad and Square independently. Choose Off, Mini-player, Quick quality, Replay 10s, Performance or Pause / play.

Default controls during playback

- L3 opens Home with the current video in the upper right. Use the D-pad and confirm a video to switch. Circle or L3 restores full screen. This mode is limited to Home videos inside the app. It has no separate decoder or second audio stream.
- Touchpad replays ten seconds on recorded videos. Press again before the original position to jump back.
- R3 opens Quick quality.
- Square toggles playback metrics. A stall of four seconds takes priority and Square retries the stream.
- The performance panel reports first texture upload, active decoder and video height, buffer ahead, waits of at least 550 ms, dropped frames and mean player update duration. Wait time includes initial loading and can include seeks. Player update time covers the most recent logging interval. These are app measurements, not network speed tests.

Viewing settings including playback speed, end behavior, resolution preference, subtitle appearance and language, zoom, seeking and resume options use local view-CHANNEL.bin files for confirmed YouTube channel IDs. Shared settings apply if the ID is unavailable. Controller shortcuts remain global. Watch positions are separate from these preferences. Account preference files are not included in the existing settings backup.

Search reuses matching completions and matches later words in recent queries when history is enabled. The thumbnail cache targets 96 MiB of RGBA texture data and protects recently used images from eviction. Active images can temporarily exceed that target.

Console checks: compare two accounts after sign-in, browse while video plays, switch videos, reopen the player, and check the dashboard during a long session. The host preview uses simulated playback.

## 1.22.0 • 30 December 2026

- After leaving a video with Back, press L3 within ten seconds to return. For the first five seconds a healthy on-demand player stays paused with its picture and decoder ready. After that, the app reopens at the saved timestamp. Live streams can return to the live edge. A new selection or profile change cancels recovery.
- L3 defaults to mini-player during playback. L1 and R1 rotate through four corners, Triangle cycles three sizes, Square queues the highlighted Home video and R3 opens the queue. Back returns to full screen. Placement and size are saved.
- On Home press R3 for the watch queue. On a video card use the More menu for Play next, Add to queue or Watch queue. Up and Down select, L1 and R1 move, Square removes, Confirm plays, R3 closes. The queue holds 50 distinct videos in memory and clears on a profile change or restart. The playback mode still controls autoplay.
- Under Settings > User interface choose OLED Black or Midnight Blue and a Home preference. Continue first and Subscriptions first use available shelves. Grid displays the Home feed. Home preference follows recognized account profiles.
- Optional Ambient video light samples 24 points from a decoded frame up to five times per second. It shrinks the Fit picture to 96 percent and softly colors the margins. Fill and Stretch keep their original size.
- Loading cards pulse, channel headers use available banner art with a gradient fallback, and one regular notification appears at a time. Reduce browsing motion disables the loading pulse and poster animation.
- With focused preloading enabled, eligible autoplay transitions prepare the next poster alongside metadata. The player expands available video artwork and fades it into playback. Streaming and decoding still take time. Continuous gapless playback is not guaranteed.

## 1.23.0 • Audio visualizer

Turn on Audio only in the player or under Settings > Player. After the controls fade, the title and channel appear below the spectrum. Turn Audio only off to return to the picture. The existing playback path can still fetch and decode a small video stream.

The mixer copies the video stream before volume adjustment, separate from menu sounds. A bounded single-producer queue drops visual samples when full. On the UI thread, a 2048-point Hann-windowed FFT measures 64 bands at up to 30 updates per second. Interpolated bars, reflections and ambient color follow the audio. Pause and silence let the bars settle. Reduce browsing motion fixes the background and limits bar travel. OLED Black darkens the glow.

For a host preview set TIZEN_SPECTRUM=1 when running tools/host-snapshots.sh for player. The preview uses synthetic samples. The standalone tests/spectrum_smoke.cpp checks silence, three tone frequencies, both channels and pause decay.

## 1.24.0 • Personalization • 30 December 2026

This is a private test build with the same title ID as 1.23. Close the app and extract the contents of PPSA98642.zip into /data/homebrew/PPSA98642/ before rescanning. Do not delete saved data.

- Open Settings > User interface to choose a color scheme, Home layout and audio spectrum for this profile. Aurora, Sunset and Glacier are full displays with a playback progress line for videos of known length. Podcast uses 64 shorter bars without the star field or reflections.
- In the expanded sidebar L1 moves a section up and R1 moves it down. Twelve built-in sections can move. Search, Home, the shortcut groups and Settings stay anchored. Hidden sidebar sections retain their place.
- On Home press Square on a card and select Hide this Home shelf. Restore one or all under Settings > User interface. Up to 48 shelf labels are stored. Identical names share a filter and translated or renamed shelves may appear again.
- The same menu offers Favorite channel. In Search, enter a query and press R3 to pin it or remove a pin. Select a pinned search from the sidebar to run it. Triangle removes a highlighted favorite or search. Each list holds eight entries.
- Live videos and channel cards can be filtered in User interface. The Shorts and watched Home filters remain in General. These preferences affect the local display. YouTube still supplies recommendations. This update does not separate local watch positions, search history, channel groups or blocked channels.
- The active confirmed channel gets a local profile. Guest is used until a channel is confirmed. The first visit migrates older viewing preferences. Old shared channel pins stay with Guest. Each new profile starts with guest display defaults and empty shortcut lists.
- Export profile writes a single local snapshot per profile, replacing its previous export. Import profile requires selecting it twice within five seconds. This restores the saved display, sidebar, filters, shortcuts and viewing preferences for the current profile. The console app sees /download0/hui/export-CHANNEL.bin or /download0/hui/export-guest.bin. These files contain personal searches and channel names. They exclude authentication, history and device settings. They are checked for corruption but are not encrypted. General > Back up settings is a separate legacy operation.
- Suggested console checks include two-account switching, shelf recovery, restarting after a sidebar move, reopening a pinned search, restoring a changed theme and listening in Podcast mode. The test environment uses simulated media and accounts.
