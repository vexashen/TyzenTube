# Release checklist

Candidate version 1.38.0 • console version 01.038.000 • proposed tag v1.38.0 • PPSA97425

1. Verify the update retains PPSA97425, Media category and the existing profile data paths.
2. Test the exact ZIP on a PS5. Check the Media tile, selection wallpaper, cold start, controller, sign-in, guest playback, seeking, account switching, audio spectrum, queue, backgrounding and relaunch. Check that the old installation remains accessible. Record firmware, launcher and results. Replace the pending-test line in the release notes only after testing.
3. Review the similar name of the existing TizenTube project, artwork rights, and third-party notices. Review the upstream TV authentication implementation and its bundled fallback client identifiers, service terms, SponsorBlock attribution and third-party redistribution requirements before publishing. Do not claim approval or endorsement.
4. Commit the matching source to vexashen/TyzenTube and retain license files. Check the detected license and publish the exact source corresponding to the distributed binary. Never upload local credentials, console data or development dependencies.
5. Publish the release with tag v1.38.0, using NOTES.md as the draft. Attach the wrapped application ZIP and corresponding source. Recheck the release digest. Never replace an already listed asset.
6. Generate a catalog record with the supplied make-record.py using the actual owner, repository and credited author. Review against https://github.com/darkxex/ps5-homebrew-catalog and run its current validation tools. Submit only apps/PPSA97425.json in the catalog pull request. The source owner should submit it.
7. Explain functional differences from the parent project, including local profile portability, queue editing, audio spectrum and floating playback. Verify the existing catalog entry and submit a version update only.

No release, reservation or catalog submission was made during preparation.

## First-run checks

Test with no saved session. Choose guest, relaunch into Search and sign in through Settings. Test Square and confirm reduced motion persists. Verify restored accounts skip onboarding. Check network loss, expired pairing and retries. Run a long playback session and check memory, seeking and resume after suspend. Test with ShadowMount and kstuff lite 1.11 on the target firmware.

## Catalog pull request draft

Add TyzenTube (PPSA97425) to Video

TyzenTube is an independent fork of animatian112/ytps5-sponsorblock, based on haasele/ytps5. It supports transferring per-profile preferences without transferring login tokens, reordering a watch queue, browsing with a floating player and listening with a spectrum display. The first-run flow offers guest search and reduced motion before sign-in. Source and license notices accompany the build.

Before posting, add the tested firmware, launcher, results, upstream comparison and release link. Regenerate the record if the ZIP changes.
