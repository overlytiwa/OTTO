#include "otto/interaction.hpp"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <cmath>

namespace otto::ports {
namespace {
constexpr std::uint64_t tapGap = 325;
constexpr int dragPixels = 12;
bool awake(Phase phase) {
    return phase == Phase::Idle || phase == Phase::Acting || phase == Phase::Attending;
}
} // namespace
void GestureRecognizer::feed(Touch touch, Phase phase) {
    if (touch.kind == Touch::Kind::Cancel) {
        cancel();
        return;
    }
    if (touch.kind == Touch::Kind::Down) {
        intent_ = false;
        if (!awake(phase) || touch.timeMs < ended_ || touch.timeMs - ended_ > tapGap)
            taps_ = 0;
        if (pressed_) {
            cancel();
            return;
        }
        pressed_ = true;
        eligible_ = awake(phase) && touch.x >= 0 && touch.x < panelWidth && touch.y >= 0 &&
                    touch.y < panelHeight;
        began_ = touch.timeMs;
        x_ = touch.x;
        y_ = touch.y;
        return;
    }
    if (!pressed_)
        return;
    const auto dx = static_cast<std::int64_t>(touch.x) - x_,
               dy = static_cast<std::int64_t>(touch.y) - y_;
    if (touch.timeMs < began_ || touch.x < 0 || touch.x >= panelWidth || touch.y < 0 ||
        touch.y >= panelHeight || std::abs(dx) > dragPixels || std::abs(dy) > dragPixels ||
        dx * dx + dy * dy > dragPixels * dragPixels) {
        eligible_ = false;
        taps_ = 0;
    }
    if (touch.kind == Touch::Kind::Up) {
        pressed_ = false;
        if (eligible_ && touch.timeMs - began_ >= 35 && touch.timeMs - began_ <= 320) {
            taps_ = std::min(3u, taps_ + 1);
            ended_ = touch.timeMs;
        } else
            taps_ = 0;
    }
}
Gesture GestureRecognizer::advance(std::uint64_t now) {
    if (!taps_ || pressed_ || now < ended_ || now - ended_ < tapGap)
        return Gesture::None;
    if (now - ended_ > 1400) {
        cancel();
        return Gesture::None;
    }
    const unsigned count = taps_;
    taps_ = 0;
    intent_ = count == 1;
    return count == 1 ? Gesture::Single : count == 2 ? Gesture::Double : Gesture::Rapid;
}
bool GestureRecognizer::listen(AudioCapture& capture, Request id) {
    if (!intent_)
        return false;
    intent_ = false;
    return capture.start(ListeningIntent{}, id);
}
void GestureRecognizer::cancel() {
    taps_ = 0;
    pressed_ = eligible_ = intent_ = false;
}

Interaction::Interaction(Companion& companion, AudioCapture& audio, AiClient& ai, Network& network)
    : companion_(companion), audio_(audio), ai_(ai), network_(network) {}
bool Interaction::microphoneTest() {
    if (phase_ != InteractionPhase::Quiet || !awake(companion_.phase()) ||
        companion_.activity() == Activity::Doze || network_.status() != Connectivity::Online)
        return false;
    pending_ = Gesture::None;
    if (!gestures_.testMicrophone(audio_, ++request_)) {
        error("MIC UNAVAILABLE");
        return false;
    }
    enter(InteractionPhase::Listening);
    return true;
}
void Interaction::setTimeout(std::uint32_t ms) {
    timeoutMs_ = std::clamp(ms, 1000u, 30000u);
}
void Interaction::enter(InteractionPhase phase) {
    source_ = scene();
    returnText_ = feedback().text;
    errorWasShowing_ = phase_ == InteractionPhase::Error;
    phase_ = phase;
    companion_.engage(true);
    since_ = now_;
}
void Interaction::touch(Touch event) {
    now_ = std::max(now_, event.timeMs);
    if (event.kind == Touch::Kind::Cancel) {
        cancel(companion_.isOn());
        companion_.contactUp();
        swallow_ = false;
        return;
    }
    if (event.kind == Touch::Kind::Down) {
        pending_ = Gesture::None;
        if (phase_ != InteractionPhase::Quiet) {
            cancel();
            swallow_ = true;
        }
    }
    if (swallow_) {
        gestures_.cancel();
        if (event.kind == Touch::Kind::Up)
            swallow_ = false;
    } else {
        gestures_.feed(event,
                       companion_.activity() == Activity::Doze ? Phase::Asleep : companion_.phase());
    }
    switch (event.kind) {
    case Touch::Kind::Down:
        companion_.contactDown(event.x, event.y);
        break;
    case Touch::Kind::Move:
        companion_.contactMove(event.x, event.y);
        break;
    case Touch::Kind::Up:
        companion_.contactMove(event.x, event.y);
        companion_.contactUp();
        break;
    case Touch::Kind::Cancel:
        break;
    }
}
void Interaction::cancel(bool restoreFace) {
    gestures_.cancel();
    pending_ = Gesture::None;
    if (phase_ == InteractionPhase::Listening)
        audio_.cancel(request_);
    if (phase_ == InteractionPhase::Thinking)
        ai_.cancel(request_);
    if (!restoreFace) {
        phase_ = InteractionPhase::Quiet;
        companion_.engage(false);
        swallow_ = false;
    } else if (phase_ != InteractionPhase::Quiet && phase_ != InteractionPhase::Returning)
        enter(InteractionPhase::Returning);
}
void Interaction::power(bool on) {
    if (companion_.isOn() == on)
        return;
    const Scene visible = scene();
    shutdownText_ = on ? Feedback{} : feedback();
    shutdownText_.recording = false;
    cancel(false);
    companion_.power(on, visible);
}
void Interaction::error(const char* line) {
    answer_ = {};
    std::strncpy(answer_.lines[0].data(), line, 16);
    enter(InteractionPhase::Error);
}
void Interaction::show(const Answer& answer, std::uint64_t now) {
    if (!awake(companion_.phase()))
        return;
    if (phase_ == InteractionPhase::Listening || phase_ == InteractionPhase::Thinking)
        cancel();
    now_ = std::max(now_, now);
    answer_ = answer;
    enter(InteractionPhase::Reaction);
}
void Interaction::advance(std::uint64_t now) {
    now_ = std::max(now_, now);
    network_.advance(now_);
    if (!companion_.isOn()) {
        cancel(false);
        return;
    }
    if (!awake(companion_.phase())) {
        cancel(false);
        return;
    }
    auto elapsed = now_ - since_;
    switch (phase_) {
    case InteractionPhase::Quiet: {
        if (auto recognized = gestures_.advance(now_); recognized != Gesture::None) {
            pending_ = recognized;
            pendingUntil_ = now_ + 2500;
        }
        if (pending_ == Gesture::None)
            break;
        if (now_ > pendingUntil_) {
            cancel(false);
            break;
        }
        // A second tap can arrive while the pen is still clearing the page.
        if (companion_.scene().props.kind != Prop::None)
            break;
        auto response = pending_;
        pending_ = Gesture::None;
        if (response == Gesture::Double) {
            companion_.play(Activity::Wink);
        } else if (response == Gesture::Rapid) {
            companion_.preview(Expression::Annoyed);
        } else if (network_.status() != Connectivity::Online) {
            gestures_.cancel();
            error("OFFLINE");
        } else if (gestures_.listen(audio_, ++request_)) {
            enter(InteractionPhase::Listening);
        } else {
            error("MIC UNAVAILABLE");
        }
        break;
    }
    case InteractionPhase::Listening: {
        const bool offline = network_.status() != Connectivity::Online;
        if (offline || elapsed >= 7500) {
            audio_.cancel(request_);
            error(offline ? "OFFLINE" : "MIC TIMED OUT");
            break;
        }
        PcmView pcm{};
        const auto result = audio_.poll(request_, pcm);
        if (result == Result::Pending)
            break;
        const bool usable = result == Result::Ready && pcm.monoSamples && pcm.count > 0;
        deadline_ = now_ + timeoutMs_;
        // submit() takes ownership of its own copy. Drop capture storage on every exit.
        const bool accepted = usable && ai_.submit(request_, pcm, deadline_);
        audio_.release(request_);
        if (accepted)
            enter(InteractionPhase::Thinking);
        else
            error(usable ? "TRY AGAIN" : "NO AUDIO");
        break;
    }
    case InteractionPhase::Thinking: {
        if (network_.status() != Connectivity::Online || now_ >= deadline_) {
            ai_.cancel(request_);
            error(network_.status() == Connectivity::Online ? "TIMED OUT" : "OFFLINE");
            break;
        }
        Answer answer;
        const auto result = ai_.poll(request_, answer);
        if (result == Result::Ready) {
            answer_ = answer;
            enter(InteractionPhase::Reaction);
        } else if (result != Result::Pending)
            error(result == Result::Timeout ? "TIMED OUT" : "TRY AGAIN");
        break;
    }
    case InteractionPhase::Reaction:
        if (elapsed >= 800)
            enter(InteractionPhase::Answer);
        break;
    case InteractionPhase::Answer:
        if (elapsed >= 7600)
            enter(InteractionPhase::Returning);
        break;
    case InteractionPhase::Error:
        if (elapsed >= 2800)
            enter(InteractionPhase::Returning);
        break;
    case InteractionPhase::Returning:
        if (elapsed >= 530) {
            gestures_.cancel();
            phase_ = InteractionPhase::Quiet;
            companion_.engage(false);
        }
        break;
    }
}
Scene Interaction::scene() const {
    const auto& base = companion_.scene();
    float t = float(now_ - since_) * .001f;
    if (phase_ == InteractionPhase::Quiet)
        return base;
    if (phase_ == InteractionPhase::Returning)
        return transition(source_, base, t / .52f);
    Scene target;
    if (phase_ == InteractionPhase::Listening) {
        target.face = blend({}, expression(Expression::Curious), .58f);
        target.face.gazeY = -.7f;
        blink(target.face, t - 1.9f);
        blink(target.face, t - 4.4f);

    } else if (phase_ == InteractionPhase::Thinking) {
        target.face = expression(Expression::Focused);
        target.face.gazeY = track(
            t, {{0, 0}, {.37f, -3.8f}, {1.8f, -3.8f}, {2.24f, -2.5f}, {3.9f, -2.5f}, {4.5f, -3.4f}});
        target.face.gazeX = track(t, {{0, 0}, {.55f, -2.8f}, {2.f, -2.8f}, {2.3f, 1.5f}});
        blink(target.face, t - 2.08f);
        // Long requests can outlast the first glance. Space out the later blinks.
        if (t > 5.5f)
            blink(target.face, std::fmod(t - 5.5f, 4.27f), .86f);
        target.face.tilt = track(
            t, {{0, 0}, {.82f, -.053f}, {2.06f, -.053f}, {2.86f, .042f}, {4.24f, .042f}, {5.11f, 0}});
        target.face.mouth.dx +=
            track(t, {{.3f, 0}, {1.05f, 1.4f}, {2.1f, 1.4f}, {2.6f, -1.2f}, {4.6f, -1.2f}, {5.1f, 0}});
    } else if (phase_ == InteractionPhase::Reaction)
        target.face = expression(answer_.reaction);
    else if (phase_ == InteractionPhase::Error) {
        target.face = expression(Expression::Confused);
        target.face.y = -8;
        target.gain = .72f;
    } else
        target.gain = 0;
    return transition(source_, target, t / .34f);
}
Feedback Interaction::feedback() const {
    float t = float(now_ - since_) * .001f;
    Feedback result;
    if (companion_.phase() == Phase::Stopping) {
        result = shutdownText_;
        result.text *= 1 - ease(Ease::Soft, companion_.elapsedMs() / 310.f);
        return result;
    }
    // Show the indicator throughout the authorized capture window, including device open.
    result.recording = phase_ == InteractionPhase::Listening;
    if (phase_ == InteractionPhase::Answer || phase_ == InteractionPhase::Error) {
        result.answer = answer_;
        result.text = ease(Ease::Soft, t / .32f);
        if (phase_ == InteractionPhase::Error)
            result.error = true;
    } else if (phase_ == InteractionPhase::Returning) {
        result.answer = answer_;
        result.text = returnText_ * (1 - ease(Ease::Out, t / .34f));
        result.error = errorWasShowing_;
    }
    return result;
}
} // namespace otto::ports
