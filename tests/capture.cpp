#include "services.hpp"
#include "otto/interaction.hpp"
#include <SDL.h>
#include <cstdio>
namespace {
using namespace desktop;
using namespace otto;
using namespace otto::ports;
bool check() {
    // The dummy capture device supplies silence. The production worker still opens,
    // dequeues and closes it, with a token from the normal recognizer.
    Capture capture(false);
    GestureRecognizer gesture;
    gesture.feed({Touch::Kind::Down, 10, 10, 100}, Phase::Idle);
    gesture.feed({Touch::Kind::Up, 10, 10, 160}, Phase::Attending);
    if (gesture.advance(486) != Gesture::Single || !gesture.listen(capture, 1))
        return false;
    const auto deadline = SDL_GetTicks64() + 8000;
    PcmView pcm{};
    bool recording = false;
    while (SDL_GetTicks64() < deadline) {
        recording = recording || capture.active();
        auto result = capture.poll(1, pcm);
        if (result == Result::Ready) {
            if (!recording || capture.active() || pcm.count < 4000 || pcm.sampleRate != 16000)
                return false;
            capture.release(1);
            if (capture.poll(1, pcm) != Result::Cancelled)
                return false;
            gesture.feed({Touch::Kind::Down, 10, 10, 900}, Phase::Idle);
            gesture.feed({Touch::Kind::Up, 10, 10, 960}, Phase::Attending);
            if (gesture.advance(1286) != Gesture::Single || !gesture.listen(capture, 2))
                return false;
            const auto secondDeadline = SDL_GetTicks64() + 2100;
            while (!capture.active() && SDL_GetTicks64() < secondDeadline) {
                if (capture.poll(2, pcm) != Result::Pending)
                    return false;
                SDL_Delay(5);
            }
            if (!capture.active())
                return false;
            capture.cancel(2);
            return !capture.active() && capture.poll(2, pcm) == Result::Cancelled;
        }
        if (result != Result::Pending)
            return false;
        SDL_Delay(10);
    }
    return false;
}
} // namespace
int main() {
    if (SDL_setenv("SDL_AUDIODRIVER", "dummy", 1) != 0)
        return 2;
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_TIMER) != 0)
        return 2;
    const bool ok = check();
    SDL_Quit();
    if (ok)
        std::puts("SDL capture worker opened, captured and cancelled with the dummy device.");
    return ok ? 0 : 1;
}
