#pragma once
#include "otto/services.hpp"
#include <atomic>
#include <memory>
#include <string>
#include <string_view>
namespace desktop {
enum class Backend { Mock, Https };
class Network final : public otto::ports::Network {
  public:
    void enable(bool enabled, std::uint64_t now);
    void advance(std::uint64_t now) override;
    otto::ports::Connectivity status() const override { return state_; }

  private:
    otto::ports::Connectivity state_ = otto::ports::Connectivity::Online;
    std::uint64_t reconnectAt_ = 0;
};
class Capture final : public otto::ports::AudioCapture {
  public:
    explicit Capture(bool fixture = false);
    ~Capture() override;
    bool start(otto::ports::ListeningIntent&&, otto::ports::Request) override;
    bool active() const override;
    void release(otto::ports::Request) override;
    otto::ports::Result poll(otto::ports::Request, otto::ports::PcmView&) override;
    void cancel(otto::ports::Request) override;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
class Client final : public otto::ports::AiClient {
  public:
    Client();
    ~Client() override;
    bool configure(Backend, std::string_view endpoint);
    void clock(std::uint64_t now) { now_ = now; }
    const std::string& endpoint() const { return endpoint_; }
    Backend mode() const { return mode_; }
    bool submit(otto::ports::Request, otto::ports::PcmView, std::uint64_t deadline) override;
    otto::ports::Result poll(otto::ports::Request, otto::ports::Answer&) override;
    void cancel(otto::ports::Request) override;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    Backend mode_ = Backend::Mock;
    std::string endpoint_;
    std::uint64_t now_ = 0, mockReady_ = 0;
    otto::ports::Request mockId_ = 0;
};

bool validEndpoint(std::string_view url);
bool parseAnswer(std::string_view text, otto::ports::Answer& answer);
otto::ports::Result postAudio(const std::string& endpoint, const std::string& wav, unsigned timeoutMs,
                              const std::atomic_bool& cancelled, std::string& json);
} // namespace desktop
