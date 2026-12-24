#include "otto/display.hpp"
#include "otto/lvgl_view.hpp"
#include "panel.hpp"
#include "services.hpp"
#include <SDL.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#endif

namespace {
using namespace otto;
using namespace otto::ports;
using namespace desktop;

struct Display {
    std::array<std::uint32_t, panelWidth * 24> tile{};
    std::array<std::uint32_t, panelWidth * panelHeight> pixels{};
    lv_display_t* handle = lv_display_create(panelWidth, panelHeight);
    Display() {
        lv_display_set_color_format(handle, LV_COLOR_FORMAT_XRGB8888);
        lv_display_set_buffers(handle, tile.data(), nullptr, sizeof(tile),
                               LV_DISPLAY_RENDER_MODE_PARTIAL);
        lv_display_set_user_data(handle, this);
        lv_display_set_flush_cb(handle, [](lv_display_t* d, const lv_area_t* area, std::uint8_t* data) {
            auto& host = *static_cast<Display*>(lv_display_get_user_data(d));
            auto* src = reinterpret_cast<const std::uint32_t*>(data);
            for (int y = area->y1; y <= area->y2; ++y)
                for (int x = area->x1; x <= area->x2; ++x)
                    host.pixels[y * panelWidth + x] = displayPixel(*src++, x, y);
            lv_display_flush_ready(d);
        });
    }
    ~Display() { lv_display_delete(handle); }
};

struct Controls {
    bool contact = false, quit = false;
    int x = 0, y = 0;
    Expression next = Expression::Happy;
    void cancel(Interaction& session, std::uint64_t now) {
        contact = false;
        session.touch({Touch::Kind::Cancel, x, y, now});
    }
    void process(const SDL_Event& e, Companion& app, Interaction& session, Panel& panel,
                 std::uint64_t now, bool shortcuts) {
        switch (e.type) {
        case SDL_QUIT:
            quit = true;
            break;
        case SDL_WINDOWEVENT:
            if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
                cancel(session, now);
            if (e.window.event == SDL_WINDOWEVENT_CLOSE)
                quit = true;
            break;
        case SDL_FINGERDOWN:
            if (SDL_GetNumTouchFingers(e.tfinger.touchId) > 1)
                cancel(session, now);
            break;
        case SDL_MOUSEBUTTONDOWN:
            if (e.button.button == SDL_BUTTON_LEFT && e.button.x >= 0 && e.button.x < panelWidth &&
                e.button.y >= 0 && e.button.y < panelHeight && !contact) {
                contact = true;
                x = e.button.x;
                y = e.button.y;
                session.touch({Touch::Kind::Down, x, y, now});
            }
            break;
        case SDL_MOUSEMOTION:
            if (contact) {
                x = e.motion.x;
                y = e.motion.y;
                session.touch({Touch::Kind::Move, x, y, now});
            }
            break;
        case SDL_MOUSEBUTTONUP:
            if (contact && e.button.button == SDL_BUTTON_LEFT) {
                contact = false;
                x = e.button.x;
                y = e.button.y;
                session.touch({Touch::Kind::Up, x, y, now});
            }
            break;
        case SDL_KEYDOWN:
            if (e.key.repeat)
                break;
            if (e.key.keysym.sym == SDLK_ESCAPE) {
                quit = true;
                break;
            }
            if (e.key.keysym.sym == SDLK_p) {
                contact = false;
                if (app.isOn() || panel.battery() > 0)
                    session.power(!app.isOn());
                break;
            }
            if (e.key.keysym.sym == SDLK_F1) {
                cancel(session, now);
                panel.toggle();
                break;
            }
            if (!shortcuts)
                break;
            switch (e.key.keysym.sym) {
            case SDLK_1:
                app.play(Activity::Peek);
                break;
            case SDLK_2:
                app.play(Activity::Idea, -1);
                break;
            case SDLK_3:
                app.play(Activity::Smile);
                break;
            case SDLK_4:
                app.play(Activity::Doze);
                break;
            case SDLK_5:
                app.play(Activity::Writing);
                break;
            case SDLK_6:
                app.play(Activity::Reading);
                break;
            case SDLK_7:
                app.play(Activity::Daydream);
                break;
            case SDLK_e:
                if (app.preview(next))
                    next = static_cast<Expression>((int(next) + 1) % int(Expression::Count));
                break;
            default:
                break;
            }
            break;
        default:
            break;
        }
    }
};
// The demo and smoke test use the same SDL queue and screen rendering as ordinary play.
void script(int frame) {
    auto key = [](SDL_Keycode code) {
        SDL_Event e{};
        e.type = SDL_KEYDOWN;
        e.key.keysym.sym = code;
        SDL_PushEvent(&e);
    };
    auto pointer = [](unsigned type, int x, int y) {
        SDL_Event e{};
        e.type = type;
        if (type == SDL_MOUSEMOTION) {
            e.motion.x = x;
            e.motion.y = y;
        } else {
            e.button.x = x;
            e.button.y = y;
            e.button.button = SDL_BUTTON_LEFT;
        }
        SDL_PushEvent(&e);
    };
    if (frame == 137)
        key(SDLK_1);
    if (frame == 307)
        key(SDLK_5);
    if (frame == 720)
        key(SDLK_6);
    if (frame == 1030)
        pointer(SDL_MOUSEBUTTONDOWN, 47, 90);
    if (frame >= 1039 && frame <= 1077) {
        float w = ease(Ease::Smooth, (frame - 1039) / 38.f);
        pointer(SDL_MOUSEMOTION, 47 + int(w * 230), 90 + int(w * 270));
    }
    if (frame == 1080)
        pointer(SDL_MOUSEBUTTONUP, 277, 360);
    if (frame == 1150)
        key(SDLK_4);
    for (int tap : {1463, 1580, 1780, 1830, 1837}) {
        if (frame == tap)
            pointer(SDL_MOUSEBUTTONDOWN, 145, 190);
        if (frame == tap + 2)
            pointer(SDL_MOUSEBUTTONUP, 145, 190);
    }
    if (frame == 1910 || frame == 1970)
        key(SDLK_p);
}

bool inspect(int frame, const Companion& app, const Interaction& session,
             const std::vector<std::uint32_t>& pixels) {
    const auto lit =
        std::count_if(pixels.begin(), pixels.end(), [](auto c) { return ((c >> 16) & 255) > 135; });
    if (frame == 0 || frame == 1960)
        return lit == 0;
    if (frame == 14)
        return lit > 250;
    if (frame == 119) {
        int left = panelWidth, right = -1, top = panelHeight, bottom = -1;
        for (int y = 0; y < panelHeight; ++y)
            for (int x = 0; x < panelWidth; ++x) {
                auto c = pixels[y * panelWidth + x];
                if (((c >> 16) & 255) > 135) {
                    left = std::min(left, x);
                    right = std::max(right, x);
                    top = std::min(top, y);
                    bottom = std::max(bottom, y);
                }
                if (x < 40 || x >= 280 || y < 140 || y >= 340)
                    if (c != displayPixel(Appearance{}.glass, x, y))
                        return false;
            }
        return app.phase() == Phase::Idle && lit > 1800 && lit < 3200 && left == 80 && right == 239 &&
               top == 192 && bottom == 283;
    }
    if (frame == 185)
        return app.activity() == Activity::Peek && app.scene().face.x > 7;
    if (frame == 410)
        return app.activity() == Activity::Writing && app.scene().props.lift > .9f &&
               std::count_if(pixels.begin() + 315 * panelWidth, pixels.begin() + 410 * panelWidth,
                             [](auto c) { return ((c >> 16) & 255) > 135; }) > 60;
    if (frame == 965)
        return app.activity() == Activity::Reading && app.scene().props.page > 0;
    if (frame == 1040)
        return app.phase() == Phase::Attending && app.scene().props.lift < 1;
    if (frame == 1050)
        return app.scene().props.kind == Prop::None;
    if (frame == 1079)
        return app.scene().face.x > 4 && session.phase() == InteractionPhase::Quiet;
    if (frame == 1448)
        return app.dimmed() && app.scene().gain < .42f;
    if (frame == 1472)
        return app.phase() == Phase::Waking && session.phase() == InteractionPhase::Quiet;
    if (frame == 1600)
        return session.feedback().recording && ((pixels[67 * panelWidth + 267] >> 16) & 255) > 135;
    if (frame == 1630)
        return session.phase() == InteractionPhase::Thinking;
    if (frame == 1720)
        return session.visible() && lit > 1200 && lit < 5000;
    if (frame == 1783)
        return session.phase() == InteractionPhase::Returning;
    if (frame == 1860)
        return session.phase() == InteractionPhase::Quiet && app.activity() == Activity::Wink;
    if (frame == 1933)
        return app.phase() == Phase::Stopping;
    if (frame == 1978)
        return app.phase() == Phase::Starting;
    return true;
}

int runSession(SDL_Renderer* renderer, SDL_Texture* texture, bool smoke, bool film, bool still) {
    const bool fixed = smoke || film || still;
    Settings config;
    if (!fixed)
        config.seed = static_cast<std::uint32_t>(SDL_GetPerformanceCounter());
    Companion app(config);
    auto display = std::make_unique<Display>();
    LvglView view(display->handle);
    Capture capture(fixed);
    Client client;
    desktop::Network network;
    Interaction interaction(app, capture, client, network);
    if (!fixed) {
        if (const char* endpoint = SDL_getenv("OTTO_ENDPOINT"); endpoint && *endpoint) {
            if (!client.configure(Backend::Https, endpoint))
                std::fprintf(stderr, "OTTO_ENDPOINT is invalid\n");
        }
    }
    Panel panel;
    Controls controls;
    interaction.power(true);
    std::vector<std::uint32_t> readback(fixed ? panelWidth * panelHeight : 0);
    auto last = SDL_GetTicks64();
    auto deadline = last;
    float carry = 0;
    for (int frame = 0; !controls.quit; ++frame) {
        const auto realTime = SDL_GetTicks64();
        const auto now = fixed ? std::uint64_t(frame) * 1000 / 30 : realTime;
        if (fixed)
            script(frame);
        if (smoke && frame >= 1980 && frame <= 1984) {
            constexpr SDL_Keycode actions[] = {SDLK_F1, SDLK_b, SDLK_n, SDLK_RIGHT, SDLK_F1};
            SDL_Event key{};
            key.type = SDL_KEYDOWN;
            key.key.windowID = panel.windowId();
            key.key.keysym.sym = actions[frame - 1980];
            SDL_PushEvent(&key);
        }
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (panel.event(event, app, interaction, client, network, view, now))
                continue;
            auto eventTime = now;
            if (!fixed) {
                const auto age = static_cast<Uint32>(now) - event.common.timestamp;
                if (age < 2000 && age <= now)
                    eventTime -= age;
            }
            controls.process(event, app, interaction, panel, eventTime, fixed);
        }
        if (controls.quit)
            break;
        const auto ms = fixed ? now - (frame ? std::uint64_t(frame - 1) * 1000 / 30 : 0)
                              : std::min<Uint64>(100, realTime - last);
        last = realTime;
        lv_tick_inc(static_cast<std::uint32_t>(ms));
        carry += float(ms) * panel.speed();
        const auto ticks = static_cast<std::uint32_t>(carry);
        app.advance(ticks);
        carry -= ticks;
        client.clock(now);
        interaction.advance(now);
        if (view.present(interaction.scene(), interaction.feedback()) || frame == 0) {
            lv_refr_now(display->handle);
            if (SDL_UpdateTexture(texture, nullptr, display->pixels.data(), panelWidth * 4) != 0)
                return 2;
        }
        if (SDL_RenderClear(renderer) != 0 || SDL_RenderCopy(renderer, texture, nullptr, nullptr) != 0)
            return 2;
        if (fixed) {
            if (SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_ARGB8888, readback.data(),
                                     panelWidth * 4) != 0)
                return 2;
            if (smoke && frame == 0 && panel.windowId() != 0)
                return 3;
            if (smoke && frame == 1984 &&
                (panel.windowId() != 0 || panel.battery() != 90 ||
                 network.status() != Connectivity::Offline)) {
                std::fputs("Developer panel routing check failed.\n", stderr);
                return 3;
            }
            if (smoke && !inspect(frame, app, interaction, readback)) {
                std::fprintf(stderr, "Replay failed on frame %d, phase %d, interaction %d\n", frame,
                             int(app.phase()), int(interaction.phase()));
                return 3;
            }
            if ((film || (still && frame == 119)) &&
                std::fwrite(readback.data(), 4, readback.size(), stdout) != readback.size())
                return 4;
        }
        SDL_RenderPresent(renderer);
        panel.paint(app, interaction, client, network);
        if (fixed) {
            if ((still && frame >= 119) || (film && frame >= 1969) || (smoke && frame >= 1989))
                break;
        } else {
            deadline += frame % 3 == 0 ? 16 : 17;
            const auto current = SDL_GetTicks64();
            if (deadline > current)
                SDL_Delay(static_cast<Uint32>(deadline - current));
            else if (current - deadline > 100)
                deadline = current;
        }
    }
    interaction.cancel(false);
    if (smoke)
        std::fprintf(stderr, "Display-only replay passed 1990 frames and developer panel routing.\n");
    return 0;
}
int run(int argc, char** argv) {
    const bool smoke = argc == 2 && !std::strcmp(argv[1], "--smoke");
    const bool film = argc == 2 && !std::strcmp(argv[1], "--film");
    const bool still = argc == 2 && !std::strcmp(argv[1], "--still");
    const bool hidden = smoke || film || still;
#ifdef _WIN32
    if (film || still)
        _setmode(_fileno(stdout), _O_BINARY);
#endif
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "1");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    if (hidden)
        SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        std::fprintf(stderr, "%s\n", SDL_GetError());
        return 1;
    }
    lv_init();
    SDL_Window* window =
        SDL_CreateWindow("OTTO", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, panelWidth, panelHeight,
                         hidden ? SDL_WINDOW_HIDDEN : SDL_WINDOW_SHOWN);
    SDL_Renderer* renderer =
        window ? SDL_CreateRenderer(window, -1, hidden ? SDL_RENDERER_SOFTWARE : 0) : nullptr;
    SDL_Texture* texture = renderer
                               ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                                                   SDL_TEXTUREACCESS_STREAMING, panelWidth, panelHeight)
                               : nullptr;
    int status = 2;
    if (texture && SDL_RenderSetLogicalSize(renderer, panelWidth, panelHeight) == 0)
        status = runSession(renderer, texture, smoke, film, still);
    if (status == 2) {
        std::fprintf(stderr, "SDL: %s\n", SDL_GetError());
        if (!hidden)
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "OTTO", SDL_GetError(), window);
    }
    if (texture)
        SDL_DestroyTexture(texture);
    if (renderer)
        SDL_DestroyRenderer(renderer);
    if (window)
        SDL_DestroyWindow(window);
    lv_deinit();
    SDL_Quit();
    return status;
}
} // namespace
#ifdef _WIN32
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    return run(__argc, __argv);
}
#else
int main(int argc, char** argv) {
    return run(argc, argv);
}
#endif
