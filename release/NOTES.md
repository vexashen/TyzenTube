# TyzenTube 1.35.0 · Release readiness candidate

- Account switches and token imports defer replacing the saved session until refresh succeeds. A rejected candidate cannot delete the prior session. A revoked grant can still require sign-in.
- Saves keep the previous destination on a failed rename. Settings and each profile can fall back to their last validated copy. Older recognized settings migrate on startup. A normal app exit flushes pending settings. An interrupted launch defers the update check to 30 seconds.
- General includes an automatic GitHub release check toggle. The default check runs after 12 seconds outside the player. Settings → Updates can check on demand. Only published releases trigger notifications. Installation remains manual because this build does not ship an installer helper.
- Settings → Developer → System health and diagnostics shows live metrics, account state and previous exit status. Network tests contact external services. The report stays local unless Triangle is pressed to upload it for QR sharing.
- Includes the v1.33 playback controls and preload changes and v1.34 decoder, buffer and retry fixes.

Before public release, verify switching real accounts, a forced exit, storage errors, update notices, dashboard metrics and sustained playback on a PS5. An interrupted exit marker is not a crash diagnosis.
