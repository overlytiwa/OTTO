#pragma once
#include "otto/services.hpp"
namespace otto::device {
struct Board : ports::TouchInput, ports::Power, ports::Network, ports::AudioCapture, ports::AiClient {
    using ports::AiClient::poll;
    using ports::AudioCapture::poll;
    using ports::TouchInput::poll;
    // One request id identifies both stages. Board cancellation stops either one.
    virtual void cancel(ports::Request) override = 0;
    virtual bool initialize() = 0;
    virtual bool powerRequested() const = 0;
    // Rectangle is inclusive; the packed pixels already carry the phosphor pattern.
    // Consume before returning. A DMA port can move flush_ready to its completion callback.
    virtual void pixels(int x0, int y0, int x1, int y1, const std::uint32_t*) = 0;
};
Board& board();
} // namespace otto::device
