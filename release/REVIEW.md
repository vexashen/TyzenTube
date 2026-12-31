# Release checklist

Candidate version 1.36.4 • console version 01.036.004 • proposed tag v1.36.4 • PPSA97425

1. Verify the ID again at https://github.com/darkxex/ps5-homebrew-catalog/tree/main/apps before publication. No record was found for the proposed ID during preparation. It has not been reserved. The old ID is in use by YmirStation.
2. Test the exact ZIP on a PS5. Check the Media tile, selection wallpaper, cold start, controller, sign-in, guest playback, seeking, account switching, audio spectrum, queue, backgrounding and relaunch. Check that the old installation remains accessible. Record firmware, launcher and results. Replace the pending-test line in the release notes only after testing.
3. Review the similar name of the existing TizenTube project, artwork rights, and third-party notices. Review the upstream TV authentication implementation and its bundled fallback client identifiers, service terms, SponsorBlock attribution and third-party redistribution requirements before publishing. Do not claim approval or endorsement.
4. Commit the matching source to vexashen/TyzenTube and retain license files. Check the detected license and publish the exact source corresponding to the distributed binary. Never upload local credentials, console data or development dependencies.
5. Publish the release with tag v1.36.4, using NOTES.md as the draft. Attach the wrapped application ZIP and corresponding source. Recheck the release digest. Never replace an already listed asset.
6. Generate a catalog record with the supplied make-record.py using the actual owner, repository and credited author. Review against https://github.com/darkxex/ps5-homebrew-catalog and run its current validation tools. Submit only apps/PPSA97425.json in the catalog pull request. The source owner should submit it.
7. Explain functional differences from the parent project, including local profile portability, queue editing, audio spectrum and floating playback. Verify upstream overlap and document why a separate listing is appropriate. A cosmetic fork alone is insufficient. Acceptance is a maintainer decision.

No release, reservation or catalog submission was made during preparation.

## First-run checks

Test with no saved session. Choose guest, relaunch into Search and sign in through Settings. Test Square and confirm reduced motion persists. Verify restored accounts skip onboarding. Check network loss, expired pairing and retries. Run a long playback session and check memory, seeking and resume after suspend. Test with ShadowMount and kstuff lite 1.11 on the target firmware.

## Catalog pull request draft

Add TyzenTube (PPSA97425) to Video

TyzenTube is an independent fork of animatian112/ytps5-sponsorblock, based on haasele/ytps5. It supports transferring per-profile preferences without transferring login tokens, reordering a watch queue, browsing with a floating player and listening with a spectrum display. The first-run flow offers guest search and reduced motion before sign-in. Source and license notices accompany the build.

Before posting, add the tested firmware, launcher, results, upstream comparison and release link. Regenerate the record if the ZIP changes.
