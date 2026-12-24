#include "services.hpp"
#include "otto/information.hpp"
#include <SDL.h>
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <thread>
#include <vector>

namespace desktop {
using namespace otto::ports;
using otto::Expression;
namespace {
constexpr unsigned rate = 16000;
constexpr std::size_t captureSamples = rate * 5;
using Clock = std::chrono::steady_clock;
struct Work {
    Request id;
    std::atomic_bool cancelled{false};
    Result result = Result::Pending;
    explicit Work(Request request) : id(request) {}
};
template <class Job, class Run> class Worker {
  public:
    explicit Worker(Run run) : run_(std::move(run)), thread_([this] { loop(); }) {}
    ~Worker() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stop_ = true;
            if (current_)
                current_->cancelled = true;
            if (next_)
                next_->cancelled = true;
        }
        ready_.notify_one();
        thread_.join();
    }
    void submit(std::shared_ptr<Job> job) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (current_)
            current_->cancelled = true;
        if (next_)
            next_->cancelled = true;
        next_ = std::move(job);
        ready_.notify_one();
    }
    Result result(const std::shared_ptr<Job>& job) {
        std::lock_guard<std::mutex> lock(mutex_);
        return job->result;
    }

  private:
    void loop() {
        std::unique_lock<std::mutex> lock(mutex_);
        for (;;) {
            ready_.wait(lock, [&] { return stop_ || next_; });
            if (stop_)
                return;
            current_ = std::move(next_);
            auto job = current_;
            lock.unlock();
            Result result = Result::Error;
            try {
                if (!job->cancelled)
                    result = run_(*job);
            } catch (...) {
            }
            lock.lock();
            job->result = job->cancelled ? Result::Cancelled : result;
            current_.reset();
        }
    }
    Run run_;
    std::mutex mutex_;
    std::condition_variable ready_;
    std::shared_ptr<Job> current_, next_;
    bool stop_ = false;
    std::thread thread_;
};
template <class Buffer> void discard(Buffer& bytes) {
    // Limit sensitive data lifetime, even when a job is replaced mid-request.
    volatile auto* p = bytes.data();
    for (std::size_t i = 0; i < bytes.size(); ++i)
        p[i] = 0;
}
struct Recording : Work {
    using Work::Work;
    std::atomic_bool active{false};
    std::vector<std::int16_t> samples;
    ~Recording() { discard(samples); }
};
struct RecordAudio {
    Result operator()(Recording& job) const {
        SDL_AudioSpec format{};
        format.freq = rate;
        format.format = AUDIO_S16SYS;
        format.channels = 1;
        format.samples = 512;
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
            return Result::Error;
        struct AudioGuard {
            SDL_AudioDeviceID device;
            ~AudioGuard() {
                if (device)
                    SDL_CloseAudioDevice(device);
                SDL_QuitSubSystem(SDL_INIT_AUDIO);
            }
        } audio{SDL_OpenAudioDevice(nullptr, 1, &format, nullptr, 0)};
        if (!audio.device || job.cancelled)
            return Result::Error;
        job.samples.resize(captureSamples);
        std::size_t count = 0;
        const auto deadline = Clock::now() + std::chrono::milliseconds(5550);
        if (job.cancelled)
            return Result::Cancelled;
        job.active = true;
        SDL_PauseAudioDevice(audio.device, 0);
        while (!job.cancelled && count < captureSamples && Clock::now() < deadline) {
            auto got = SDL_DequeueAudio(audio.device, job.samples.data() + count,
                                        static_cast<Uint32>((captureSamples - count) * 2));
            count += got / 2;
            std::this_thread::sleep_for(std::chrono::milliseconds(12));
        }
        SDL_PauseAudioDevice(audio.device, 1);
        job.active = false;
        job.samples.resize(count);
        return job.cancelled ? Result::Cancelled : count >= rate / 4 ? Result::Ready : Result::Error;
    }
};
struct Query : Work {
    using Work::Work;
    std::string endpoint, wav;
    ~Query() { discard(wav); }
    Clock::time_point deadline;
    Answer answer;
};
struct SendQuery {
    Result operator()(Query& job) const {
        const auto remaining =
            std::chrono::duration_cast<std::chrono::milliseconds>(job.deadline - Clock::now()).count();
        if (remaining <= 0)
            return Result::Timeout;
        std::string response;
        auto result =
            postAudio(job.endpoint, job.wav, static_cast<unsigned>(remaining), job.cancelled, response);
        if (result != Result::Ready)
            return result;
        return parseAnswer(response, job.answer) ? Result::Ready : Result::Error;
    }
};
void le(std::string& out, std::uint32_t value, unsigned length) {
    for (unsigned i = 0; i < length; ++i)
        out.push_back(static_cast<char>((value >> (8 * i)) & 255u));
}
std::string wave(PcmView pcm) {
    const auto bytes = static_cast<std::uint32_t>(2 * pcm.count);
    std::string out;
    out.reserve(44 + bytes);
    out += "RIFF";
    le(out, 36 + bytes, 4);
    out += "WAVEfmt ";
    le(out, 16, 4);
    le(out, 1, 2);
    le(out, 1, 2);
    le(out, rate, 4);
    le(out, rate * 2, 4);
    le(out, 2, 2);
    le(out, 16, 2);
    out += "data";
    le(out, bytes, 4);
    for (std::size_t i = 0; i < pcm.count; ++i)
        le(out, static_cast<std::uint16_t>(pcm.monoSamples[i]), 2);
    return out;
}
} // namespace
void Network::enable(bool enabled, std::uint64_t now) {
    state_ = enabled ? Connectivity::Connecting : Connectivity::Offline;
    reconnectAt_ = now + 900;
}
void Network::advance(std::uint64_t now) {
    if (state_ == Connectivity::Connecting && now >= reconnectAt_)
        state_ = Connectivity::Online;
}
struct Capture::Impl {
    explicit Impl(bool simulated) : fixture(simulated) {
        if (!fixture)
            worker = std::make_unique<Worker<Recording, RecordAudio>>(RecordAudio{});
    }
    bool fixture;
    unsigned polls = 0;
    std::shared_ptr<Recording> job;
    std::unique_ptr<Worker<Recording, RecordAudio>> worker;
};
Capture::Capture(bool fixture) : impl_(std::make_unique<Impl>(fixture)) {}
Capture::~Capture() = default;
bool Capture::start(ListeningIntent&&, Request id) {
    if (impl_->job)
        impl_->job->cancelled = true;
    impl_->job = std::make_shared<Recording>(id);
    impl_->polls = 0;
    if (impl_->fixture)
        impl_->job->samples.resize(rate / 2);
    return true;
}
bool Capture::active() const {
    return impl_->job && !impl_->job->cancelled &&
           (impl_->fixture ? impl_->polls < 30 : impl_->job->active.load());
}
Result Capture::poll(Request id, PcmView& out) {
    auto job = impl_->job;
    if (!job || job->id != id || job->cancelled)
        return Result::Cancelled;
    // The main loop presents the listening indicator before this first poll.
    // Focus loss between the gesture and this point never opens the microphone.
    if (!impl_->fixture && impl_->polls++ < 2) {
        if (impl_->polls == 2)
            impl_->worker->submit(job);
        return Result::Pending;
    }
    auto result = impl_->fixture ? (++impl_->polls < 30 ? Result::Pending : Result::Ready)
                                 : impl_->worker->result(job);
    if (result == Result::Ready)
        out = {job->samples.data(), job->samples.size(), rate};
    return result;
}
void Capture::release(Request id) {
    if (impl_->job && impl_->job->id == id)
        impl_->job.reset();
}
void Capture::cancel(Request id) {
    if (impl_->job && impl_->job->id == id) {
        impl_->job->cancelled = true;
        impl_->job.reset();
    }
}
struct Client::Impl {
    std::shared_ptr<Query> job;
    Worker<Query, SendQuery> worker{SendQuery{}};
};
Client::Client() : impl_(std::make_unique<Impl>()) {}
Client::~Client() = default;
bool Client::configure(Backend mode, std::string_view endpoint) {
    if (mode == Backend::Https && !validEndpoint(endpoint))
        return false;
    if (impl_->job)
        cancel(impl_->job->id);
    mockId_ = 0;
    mode_ = mode;
    if (endpoint.data() != endpoint_.data() || endpoint.size() != endpoint_.size())
        endpoint_ = endpoint;
    return true;
}
bool Client::submit(Request id, PcmView pcm, std::uint64_t deadline) {
    if (deadline <= now_ || !pcm.monoSamples || pcm.sampleRate != rate || pcm.count == 0 ||
        pcm.count > captureSamples)
        return false;
    if (mode_ == Backend::Mock) {
        mockId_ = id;
        mockReady_ = now_ + 1400;
        return true;
    }
    auto job = std::make_shared<Query>(id);
    job->endpoint = endpoint_;
    job->wav = wave(pcm);
    job->deadline =
        Clock::now() + std::chrono::milliseconds(std::min<std::uint64_t>(30000, deadline - now_));
    impl_->job = job;
    impl_->worker.submit(job);
    return true;
}
Result Client::poll(Request id, Answer& answer) {
    if (mode_ == Backend::Mock) {
        if (mockId_ != id)
            return Result::Cancelled;
        if (now_ < mockReady_)
            return Result::Pending;
        mockId_ = 0;
        return parseAnswer(R"({"lines":["42","6 X 7"],"reaction":"happy"})", answer) ? Result::Ready
                                                                                     : Result::Error;
    }
    const auto job = impl_->job;
    if (!job || job->id != id || job->cancelled)
        return Result::Cancelled;
    auto status = impl_->worker.result(job);
    if (status == Result::Ready)
        answer = job->answer;
    if (status != Result::Pending)
        impl_->job.reset();
    return status;
}
void Client::cancel(Request id) {
    if (mockId_ == id)
        mockId_ = 0;
    if (impl_->job && impl_->job->id == id) {
        impl_->job->cancelled = true;
        impl_->job.reset();
    }
}
} // namespace desktop
