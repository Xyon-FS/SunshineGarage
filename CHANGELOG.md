# Changelog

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

## v1.0.0 · 2026-12-26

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
