# OTTO 0.3.0 review

The simulator presents the software display alone. Keep physical controls outside its 320 × 480 drawing and touch coordinates. See BUILD.md for reproduction.

## What changed

- The neutral face spans x = 80–239 and y = 192–283 at the replay threshold. Its spacing and stepped smile follow the supplied photograph. The renderer uses a fixed cell pattern and a small, separable light-spill filter.
- Reading and writing have separate gaze, timing and reactions. Ink stays on the page, the pencil lifts between lines and repeated touches leave a single continuous withdrawal. Autonomous clips vary tempo and direction. Double taps trigger an asymmetric wink.
- A request suspends autonomous scheduling while the display and gesture clocks continue. The indicator covers capture initialization. Capture storage is released after submission. Pending gestures expire and cancellation drops late results. Power-off starts from the composed scene.
- The portable board adapter resolves the three poll overloads. Release of a completed recording is independent of cancellation of a submitted query.

## Verification and remaining work

The Linux entry point runs the SDL replay against the real LVGL framebuffer. Core and interaction tests include all expressions, all activities, one hour of seeded behavior, repeated touch interruption and the answer lifecycle. A dummy SDL microphone and a loopback HTTPS service exercise the worker paths. See tests/README.md for details.

The supplied Windows build targets x64 using LLVM-MinGW. Native Windows launch, WinHTTP, hardware microphone permissions, touchscreen events and real-world frame timing still need a Windows machine. The Linux compatibility runtime could not start here. No live model service is bundled or provisioned.

The ESP32-S3 code is a porting skeleton. The host board test exercises the interface and stub. The actual SDK build, component selection, display and touch drivers, microphone, Wi-Fi provisioning, network adapter, battery sensing, low-power mode and board measurements remain open. See ports/esp_idf/README.md.
