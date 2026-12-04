# DIPLOMKA Android 2.9.10 — bottom dock + pinned status panel

- Restored the bottom action dock with horizontal touch/inertial scrolling of labelled tiles (Camera, Navigation, Flash, Full screen, Journal, STOP, Restart, Log, VESC, SSH, Robot).
- Camera preview height is recalculated to leave room for the dock.
- Added a «Статус» / «Скрыть» toggle next to the LIVE badge. While the status table is pinned it does not auto-close after 3 seconds; unpinning (or the previous auto-timer when unpinned) still collapses it.
- Robot UDP client: trims host/token input, clearer Russian error messages, uses IPPROTO_UDP, optional connect() on the datagram socket, and requires INTERNET in the manifest.
- Added a complete AndroidManifest.xml with CAMERA, INTERNET, network state, Bluetooth (including BLUETOOTH_CONNECT) and location permissions.
