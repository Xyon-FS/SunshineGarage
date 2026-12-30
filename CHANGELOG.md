# Changelog

## v1.1.0-rc.3

- Keep the garage available when a complete scan finds multiple vehicles at one position. In this case, select the vehicle manually in Scooter Bros.
- Log shared garage positions in `garagename.log` under `[SG-POS-01]`. See [bug reports](CONTRIBUTING.md#report-a-problem-or-suggest-an-idea).

## v1.1.0-rc.2

I tested this release candidate on PS5 with GTA VI `01.002.001`. Support for `01.003.001` is experimental and untested on hardware. Back up your save before trying it. On `01.003.001`, startup requires an exact match for all SDK references from `01.002.001` and the existing phone checks. A mismatch stops the app for that session. Please report issues on [GitHub](https://github.com/Xyon-FS/SunshineGarage/issues) with your game version and the exact message.

- Keep the garage list when the phone reports the same Home transition twice.
- Recover from closing Sunshine during a garage refresh or the first scan, including repeated cancellations. Restart the scan on reopening only when the interrupted state can be verified.
- Tolerate brief pauses in game updates and keep the last navigation tap if the same vehicle view resumes promptly.
- Log Home focus changes and elapsed time for startup and My Stats, including time spent waiting for the game.

## v1.1.0-rc.1

Release candidate for GTA VI `01.002.001` on PS5.

- Add translucent Glass arrows that briefly press inward when switching vehicles.
- Keep the phone Home screen covered during consecutive vehicle requests.
- Prevent Reminders from taking focus when reopening Sunshine after using the camera.
- Show the opening screen again after cancelling a photo.
- Check for My Stats readiness more frequently while waiting and distinguish waiting for GTA from reading the stats.

- Check the game session before reusing saved runtime state after a restart.
- Guard photo transfers while graphics memory is unavailable and reject unsafe client transfers.
- Preserve stack alignment when the phone updates text.
- Keep the original texture before updating a photo and retry transient failures without waiting for the normal repaint cooldown.
- Reject malformed session headers and drop pending requests when the game process changes.
- Preload neighboring vehicle photos while the garage is idle, prioritizing the direction of travel through the list.
- Rotate three thumbnail textures and keep the preview visible while both halves of the high-resolution photo update.
- Remember which vehicles use catalog images and skip repeated file checks when browsing them.
- Preserve verified startup progress across a short interruption, then recheck game activity before loading the garage.
- Document the Leonida Enhanced Edition test performed before photo preloading was added.

## v1.0.0 Â· 2026-12-26

- Allow retrieval of same-name vehicles across sections and hand off ambiguous selections to Scooter Bros.
- Keep Active and Impounded badges independent of the quote loading bar on return.
- Document shared runtime resources and potential conflicts with other phone mods.
- Add the interactive vehicle demo, contribution guide and GitHub issue forms.
- Show the Sunshine Garage name on the phone home screen.
- Improve photo clarity and smooth transitions between personal and catalog photos.
- Refine the Specs and My Stats selector and driving record cards.
- Give the phone runtime and garage app distinct process names.
- Browse registered vehicles with catalog images or personal photos.
- Request retrieval for active, impounded and garaged vehicles.
- Identify active and impounded vehicles at a glance.
- Save new personal photos at their original resolution with a separate preview.
- View animated performance ratings and historical driving records.
- Reuse model statistics until Sunshine closes.
