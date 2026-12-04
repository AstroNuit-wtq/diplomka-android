# DIPLOMKA Android ARM64 — 2.9.10

Native C++20 / NDK application (ImGui + Camera2 + MobileNet-SSD + VESC + robot UDP control).

**Repository:** https://github.com/AstroNuit-wtq/diplomka-android

## What changed in 2.9.10

- **Bottom action dock restored** — horizontal scrollable row of labelled tiles at the bottom of the screen (Camera, Navigation, Flash, Full screen, Journal, Emergency STOP, Restart, Collect log, VESC, SSH/Wi-Fi, Robot).
- Touch + inertial horizontal scrolling of the dock.
- **Status panel pin** — button «Статус» / «Скрыть» next to the LIVE badge. While pinned, the upper diagnostic table does **not** auto-hide after 3 seconds.
- **Robot connection fixes** — trimmed host/token, clearer errors, `IPPROTO_UDP`, optional `connect()` on the datagram socket, complete `AndroidManifest.xml` with `INTERNET` and Bluetooth permissions.

See `CHANGELOG_2.9.10.md`.

## Build

Use the delivery workflow (place full `Diplomka_Android_Source.zip` in the repo root and the workflow under `.github/workflows/`). Local build needs JDK 17, Android SDK 35, NDK 30.0.16248370, CMake 3.22.1, Gradle 8.9, OpenCV Android 4.10.0 arm64-v8a, and the MobileNet-SSD model under `app/src/main/assets/dnn/`.

The original source package may omit some generated/binary pieces (camera_engine, full assets); the workflow downloads models and expects a complete source tree.

## Connecting to the robot (машинка)

1. Phone and Raspberry Pi on the same Wi-Fi.
2. On Pi: start the UDP control server and create a 32-hex pairing key (`tools/create_robot_pairing_key.py`).
3. In the app: open **Машинка**, enter Pi IP, port `28767`, and the key → **ПОДКЛЮЧИТЬСЯ**.
4. Status shows heartbeat when the Pi acknowledges packets.

## License / third-party

See `THIRD_PARTY_NOTICES.md`.
