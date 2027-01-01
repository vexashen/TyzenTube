# TyzenTube 1.38.0 — Playback and performance

- Reuse downloaded data on short rewinds and prioritize audio when its buffer runs low.
- Show controller icons in more places, including About and playback recovery.
- Recover a failed audio track independently before falling back to a full seek.
- Shorten seek input delays and adjust initial buffering when downloaded bytes cover at least 1.5 seconds of video at its average bitrate.
- Allow next-video preparation when at least two seconds are downloaded and the player is healthy, even with a short decoded frame queue.
- Show the estimated download buffer, queued audio, audio recovery count and time from seek to first picture in the performance panel. Square opens it by default during normal playback.
- Prioritize recent thumbnails across the upload batch and discard stale work sooner during navigation.
- Clear saved thumbnails in Settings → Developer. Cached images on disk are removed in the background. Visible images can remain in memory.

Extract PPSA97425.zip into /data/homebrew/ and check for PPSA97425/eboot.bin. Back up existing data first. Keep older installations under other IDs separate. Account sessions do not automatically migrate across title IDs.

This independent PS5 homebrew client derives from animatian112/ytps5-sponsorblock and haasele/ytps5. See README.md and the bundled license notices. The maintainer tested this build on PS5.
