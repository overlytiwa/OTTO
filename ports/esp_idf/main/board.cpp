#include "board.hpp"
namespace otto::device {
namespace {
class Unconfigured final : public Board {
    bool initialize() override { return false; }
    bool powerRequested() const override { return false; }
    void pixels(int, int, int, int, const std::uint32_t*) override {}
    bool poll(ports::Touch&) override { return false; }
    int batteryPercent() const override { return -1; }
    void setDimmed(bool) override {}
    ports::Connectivity status() const override { return ports::Connectivity::Offline; }
    void advance(std::uint64_t) override {}
    bool start(ports::ListeningIntent&&, ports::Request) override { return false; }
    bool active() const override { return false; }
    void cancel(ports::Request) override {}
    void release(ports::Request) override {}
    bool submit(ports::Request, ports::PcmView, std::uint64_t) override { return false; }
    ports::Result poll(ports::Request, ports::PcmView&) override { return ports::Result::Error; }
    ports::Result poll(ports::Request, ports::Answer&) override { return ports::Result::Error; }
};
} // namespace
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak))
#endif
Board&
board() {
    static Unconfigured stub;
    return stub;
}
} // namespace otto::device
