#include "panel.hpp"
#include "otto/information.hpp"
#include <algorithm>
#include <array>
#include <cmath>
namespace desktop {
using namespace otto;
using namespace otto::ports;
namespace {
constexpr const char* poses[] = {"NEUTRAL", "HAPPY",        "CURIOUS", "SURPRISED", "CONFUSED",
                                 "AMUSED",  "EMBARRASSED",  "SAD",     "FOCUSED",   "SLEEPY",
                                 "ANNOYED", "AFFECTIONATE", "EXCITED"};
constexpr const char* phases[] = {"OFF",    "STARTING", "IDLE",      "ACTING",
                                  "ASLEEP", "WAKING",   "ATTENDING", "STOPPING"};
constexpr const char* interactionStates[] = {"QUIET",  "RECORDING", "THINKING", "REACTION",
                                             "ANSWER", "ERROR",     "RETURNING"};

void text(SDL_Renderer* renderer, int x, int y, std::string value, bool bright = true) {
    for (char& c : value)
        if (c >= 'a' && c <= 'z')
            c = char(c - 'a' + 'A');
    constexpr int columnsPerLine = 19, scale = 3;
    for (std::size_t cursor = 0; cursor < value.size(); cursor += columnsPerLine) {
        Grid bitmap;
        drawText(bitmap, std::string_view(value).substr(cursor, columnsPerLine), 0, 0, 1);
        SDL_SetRenderDrawColor(renderer, bright ? 233 : 162, bright ? 177 : 139, bright ? 104 : 109,
                               255);
        for (int row = 0; row < 5; ++row)
            for (int col = 0; col < columns - 1; ++col) {
                if (!bitmap.cells[row * columns + col])
                    continue;
                SDL_Rect rect{x + int(cursor) * 12 + col * scale, y + row * scale, scale, scale};
                SDL_RenderFillRect(renderer, &rect);
            }
    }
}
} // namespace
Panel::~Panel() {
    hide();
    if (renderer_)
        SDL_DestroyRenderer(renderer_);
    if (window_)
        SDL_DestroyWindow(window_);
}
void Panel::hide() {
    if (editing_)
        SDL_StopTextInput();
    editing_ = false;
    if (open_)
        SDL_HideWindow(window_);
    open_ = false;
}
void Panel::toggle() {
    if (open_) {
        hide();
        return;
    }
    if (!window_) {
        window_ = SDL_CreateWindow("OTTO Development", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                   780, 479, SDL_WINDOW_HIDDEN);
        if (window_)
            renderer_ = SDL_CreateRenderer(window_, -1, 0);
    }
    if (!renderer_)
        return;
    open_ = true;
    SDL_ShowWindow(window_);
    SDL_RaiseWindow(window_);
}
bool Panel::event(const SDL_Event& e, Companion& app, Interaction& interaction, Client& client,
                  Network& network, LvglView& view, std::uint64_t now) {
    if (!window_)
        return false;
    const auto id = SDL_GetWindowID(window_);
    if (e.type == SDL_WINDOWEVENT && e.window.windowID == id) {
        if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST || e.window.event == SDL_WINDOWEVENT_CLOSE)
            interaction.touch({Touch::Kind::Cancel, 0, 0, now});
        if (e.window.event == SDL_WINDOWEVENT_CLOSE)
            hide();
        return true;
    }
    if ((e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEBUTTONUP) && e.button.windowID == id)
        return true;
    if (e.type == SDL_MOUSEMOTION && e.motion.windowID == id)
        return true;
    if (e.type == SDL_TEXTINPUT && e.text.windowID == id) {
        if (editing_)
            for (const unsigned char c : std::string_view(e.text.text))
                if (c > 32 && c < 127 && endpoint_.size() < 255)
                    endpoint_ += static_cast<char>(c);
        return true;
    }
    if (e.type != SDL_KEYDOWN || e.key.windowID != id)
        return false;
    const auto key = e.key.keysym.sym;
    if (!open_ || (e.key.repeat && key != SDLK_BACKSPACE))
        return true;
    if (key == SDLK_F1 || key == SDLK_ESCAPE) {
        interaction.cancel();
        hide();
        return true;
    }
    if (editing_) {
        if (key == SDLK_BACKSPACE && !endpoint_.empty())
            endpoint_.pop_back();
        if (key == SDLK_RETURN) {
            interaction.cancel();
            const bool valid = client.configure(Backend::Https, endpoint_);
            notice_ = valid ? "HTTPS ENDPOINT APPLIED" : "ENTER AN HTTPS URL";
            if (valid) {
                editing_ = false;
                SDL_StopTextInput();
            }
        }
        return true;
    }
    if (key == SDLK_LEFT || key == SDLK_RIGHT || key == SDLK_UP || key == SDLK_DOWN)
        interaction.cancel(false);
    switch (key) {
    case SDLK_LEFT:
        pose_ = (pose_ + int(Expression::Count) - 1) % int(Expression::Count);
        app.preview(static_cast<Expression>(pose_));
        break;
    case SDLK_RIGHT:
        pose_ = (pose_ + 1) % int(Expression::Count);
        app.preview(static_cast<Expression>(pose_));
        break;
    case SDLK_UP:
        activity_ = activity_ == 1 ? int(Activity::Count) - 1 : activity_ - 1;
        app.play(static_cast<Activity>(activity_));
        break;
    case SDLK_DOWN:
        activity_ = activity_ + 1 == int(Activity::Count) ? 1 : activity_ + 1;
        app.play(static_cast<Activity>(activity_));
        break;
    case SDLK_p:
        if (app.isOn() || battery_ > 0)
            interaction.power(!app.isOn());
        break;
    case SDLK_a:
        speed_ = std::max(.25f, speed_ - .25f);
        break;
    case SDLK_s:
        speed_ = std::min(2.f, speed_ + .25f);
        break;
    case SDLK_j:
        brightness_ = std::max(.15f, brightness_ - .1f);
        view.setBrightness(brightness_);
        break;
    case SDLK_k:
        brightness_ = std::min(1.f, brightness_ + .1f);
        view.setBrightness(brightness_);
        break;
    case SDLK_b:
        battery_ = battery_ == 0 ? 100 : std::max(0, battery_ - 10);
        if (battery_ == 0) {
            interaction.power(false);
        }
        break;
    case SDLK_n:
        network.enable(network.status() == Connectivity::Offline, now);
        break;
    case SDLK_h:
        endpoint_ = client.endpoint().empty() ? "https://" : client.endpoint();
        notice_.clear();
        editing_ = true;
        SDL_StartTextInput();
        break;
    case SDLK_o:
        interaction.cancel();
        client.configure(Backend::Mock, client.endpoint());
        notice_ = "LOCAL MOCK";
        break;
    case SDLK_m:
        interaction.cancel(false);
        client.configure(Backend::Mock, client.endpoint());
        notice_ = interaction.microphoneTest() ? "LOCAL MIC TEST STARTED" : "WAKE OTTO AND CONNECT MOCK";
        break;
    default:
        break;
    }
    return true;
}
void Panel::paint(const Companion& app, const Interaction& interaction, const Client& client,
                  const Network& network) {
    if (!open_)
        return;
    SDL_SetRenderDrawColor(renderer_, 34, 25, 18, 255);
    SDL_RenderClear(renderer_);
    const auto connected = network.status();
    text(renderer_, 22, 20, "OTTO DEVELOPMENT");
    text(renderer_, 22, 61,
         std::string("STATE  ") + phases[int(app.phase())] + "   " +
             interactionStates[int(interaction.phase())]);
    text(renderer_, 22, 88, std::string("ACTIVITY  ") + clip(app.activity()).name);
    text(renderer_, 22, 115,
         std::string("LINK SIM  ") +
             (connected == Connectivity::Online    ? "ONLINE"
              : connected == Connectivity::Offline ? "OFFLINE"
                                                   : "CONNECTING") +
             "   BATTERY  " + std::to_string(battery_) + "%");
    text(renderer_, 22, 142,
         "SPEED  " + std::to_string(int(speed_ * 100)) + "%   BRIGHTNESS  " +
             std::to_string(int(std::lround(brightness_ * 100))) + "%");
    text(renderer_, 22, 189, std::string("LEFT/RIGHT  EXPRESSION  ") + poses[pose_], false);
    text(renderer_, 22, 216,
         std::string("UP/DOWN  TRY ACTIVITY  ") + clip(static_cast<Activity>(activity_)).name, false);
    text(renderer_, 22, 243, "A/S  SPEED     J/K  BRIGHTNESS     P  POWER", false);
    text(renderer_, 22, 270, "B  BATTERY     N  NETWORK          F1  CLOSE", false);
    text(renderer_, 22, 310, client.mode() == Backend::Mock ? "BACKEND  LOCAL MOCK" : "BACKEND  HTTPS");
    text(renderer_, 22, 336, "H  EDIT ENDPOINT    O  MOCK    M  LOCAL MIC TEST", false);
    auto url = editing_ ? endpoint_ : client.endpoint();
    if (url.size() > 60)
        url = url.substr(url.size() - 60);
    if (!url.empty())
        text(renderer_, 22, 369, url, false);
    if (editing_)
        text(renderer_, 22, 402, notice_.empty() ? "ENTER  APPLY HTTPS" : notice_);
    else if (!notice_.empty())
        text(renderer_, 22, 402, notice_);
    SDL_RenderPresent(renderer_);
}
} // namespace desktop
