# Regression coverage

Run `./scripts/verify.sh linux-release` from the project root. The five CTest cases can also be run with `ctest --preset linux-release`.

- **core** checks 13 distinct poses, eight clips in both directions, 80 timed interruptions, 40 repeated prop interruptions, 4 ms pencil and ink continuity, gaze, blinking, startup, sleep, breathing, wake and shutdown. A seeded hour with naps disabled compares two host frame cadences.
- **board_stub** checks all three poll interfaces on the safe unconfigured ESP32-S3 adapter with a host compiler.
- **interaction** checks tap timing and movement limits, drag, double and rapid taps, wake suppression, repeated prop touches, cancellation, offline behavior, a delayed answer, dismissal during a fade, power changes, deadlines and response validation.
- **capture** opens the SDL dummy microphone, reads and releases a capture, then cancels a second active recording.
- **simulator** drives 1,990 frames through the normal SDL entry point at a simulated 30 fps. It reads the LVGL framebuffer back through SDL and checks display edges, calibrated neutral bounds, props, gaze, dimming, the recording indicator, mock reply, power and developer-window routing.

The additional Linux fixture uses Python, OpenSSL and loopback only. It verifies an asynchronous request from a recognized gesture through the production HTTPS worker, WAV framing and a returned answer. It also checks certificate and hostname rejection, HTTP errors, redirects, content type, response limits, cancellation and timeout. It exercises libcurl. WinHTTP needs native Windows validation.
