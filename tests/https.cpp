#include "services.hpp"
#include "otto/interaction.hpp"
#include <string_view>
#include <atomic>
#include <thread>
#include <chrono>
#include <cstdio>
#include <string>
namespace {
bool asynchronous(const char* url) {
    using namespace otto::ports;
    otto::Companion app;
    desktop::Capture capture(true);
    desktop::Client client;
    desktop::Network link;
    Interaction ui(app, capture, client, link);
    if (!client.configure(desktop::Backend::Https, url))
        return false;
    ui.power(true);
    app.advance(3500);
    ui.touch({Touch::Kind::Down, 160, 240, 3500});
    ui.touch({Touch::Kind::Up, 160, 240, 3560});
    bool listening = false, thinking = false;
    for (std::uint64_t now = 3560; now < 13000; now += 20) {
        app.advance(20);
        client.clock(now);
        ui.advance(now);
        listening = listening || ui.feedback().recording;
        if (ui.phase() == InteractionPhase::Thinking) {
            thinking = true;
            std::this_thread::sleep_for(std::chrono::milliseconds(4));
        }
        if (ui.phase() == InteractionPhase::Error)
            return false;
        if (ui.visible())
            return listening && thinking &&
                   std::string_view(ui.feedback().answer.lines[0].data()) == "TRUSTED TLS";
    }
    return false;
}
} // namespace
int main(int argc, char** argv) {
    if (argc != 3)
        return 2;
    if (std::string_view(argv[2]) == "worker")
        return asynchronous(argv[1]) ? 0 : 1;
    std::atomic_bool cancelled{false};
    const bool abort = std::string(argv[2]) == "cancel";
    std::thread interrupt;
    if (abort)
        interrupt = std::thread([&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(180));
            cancelled = true;
        });
    const auto start = std::chrono::steady_clock::now();
    std::string answer;
    auto result = desktop::postAudio(argv[1], "RIFF-local-fixture", 2500, cancelled, answer);
    using otto::ports::Result;
    if (abort) {
        interrupt.join();
        return result == Result::Cancelled &&
                       std::chrono::steady_clock::now() - start < std::chrono::milliseconds(1300)
                   ? 0
                   : 1;
    }
    if (std::string(argv[2]) == "timeout")
        return result == Result::Timeout ? 0 : 1;
    if (std::string(argv[2]) == "reject")
        return result == Result::Error ? 0 : 1;
    otto::ports::Answer parsed;
    if (result != Result::Ready || !desktop::parseAnswer(answer, parsed)) {
        std::fprintf(stderr, "HTTPS result %d\n", int(result));
        return 1;
    }
    std::puts(parsed.lines[0].data());
}
