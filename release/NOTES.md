# TyzenTube 1.27.0 · console test candidate

- Start opening a compatible video and audio pair as soon as one is available. If opening fails, retry with full selection. Keep the stream availability timer when necessary.
- Preload after half a second on a card, including more topic and playlist screens. Turn this off in Settings → Developer to limit background traffic.
- Show a ribbon backdrop, video details when available and the current startup stage. Refresh Home and Settings accents and honor reduced motion during tab changes.
- Reduce thumbnail backlog and release spare frames after resolution changes. Avoid copying signed media URLs on each UI refresh.
- Includes the 1.26 library, account refresh and playlist artwork fixes. The inherited Google API key remains removed.
- SponsorBlock still depends on community segment data and category preferences.

Update the existing PPSA97425 folder. Preserve account data privately. Test account persistence, quality selection, captions, long playback, startup and segment skipping on the console before public distribution.
