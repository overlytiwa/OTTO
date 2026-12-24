#include "otto/interaction.hpp"
#include "services.hpp"
#include <cstdio>
#include <cstdlib>
#include <string_view>
using namespace otto;
using namespace otto::ports;
namespace {
#define CHECK(expr)                                                                                     \
    do {                                                                                                \
        if (!(expr)) {                                                                                  \
            std::fprintf(stderr, "%d: %s\n", __LINE__, #expr);                                          \
            std::exit(1);                                                                               \
        }                                                                                               \
    } while (false)
struct Audio final : AudioCapture {
    int starts = 0, stops = 0, releases = 0;
    void release(Request) override { ++releases; }
    bool running = false, ready = false;
    std::int16_t sample = 0;
    bool start(ListeningIntent&&, Request) override {
        ++starts;
        return running = true;
    }
    bool active() const override { return running; }
    void cancel(Request) override {
        running = false;
        ++stops;
    }
    Result poll(Request, PcmView& pcm) override {
        if (!ready)
            return Result::Pending;
        running = false;
        pcm = {&sample, 1, 16000};
        return Result::Ready;
    }
};
struct Client final : AiClient {
    int sends = 0, stops = 0;
    bool ready = false;
    bool submit(Request, PcmView, std::uint64_t) override {
        ++sends;
        return true;
    }
    void cancel(Request) override { ++stops; }
    Result poll(Request, Answer& answer) override {
        if (!ready)
            return Result::Pending;
        CHECK(desktop::parseAnswer(R"({"lines":["21 C","CLEAR"],"reaction":"happy"})", answer));
        return Result::Ready;
    }
};
struct Network final : ports::Network {
    bool online = true;
    Connectivity status() const override {
        return online ? Connectivity::Online : Connectivity::Offline;
    }
    void advance(std::uint64_t) override {}
};
struct Fixture {
    Companion app;
    Audio audio;
    Client client;
    Network network;
    Interaction ui{app, audio, client, network};
    std::uint64_t now = 3500;
    Fixture() {
        app.power(true);
        app.advance(3500);
    }
    void wait(std::uint32_t ms) {
        now += ms;
        app.advance(ms);
        ui.advance(now);
    }
    void touch(Touch::Kind kind, int x = 120) { ui.touch({kind, x, 220, now}); }
    void tap() {
        touch(Touch::Kind::Down);
        wait(60);
        touch(Touch::Kind::Up);
    }
    void start() {
        tap();
        wait(390);
        CHECK(ui.feedback().recording);
    }
};
void gestures() {
    Fixture f;
    f.tap();
    f.wait(200);
    CHECK(f.audio.starts == 0);
    f.tap();
    f.wait(390);
    CHECK(f.audio.starts == 0 && f.app.phase() == Phase::Acting);
    f.wait(1500);
    f.tap();
    f.wait(30);
    f.tap();
    f.wait(30);
    f.tap();
    f.wait(400);
    CHECK(f.audio.starts == 0);
    f.touch(Touch::Kind::Down);
    f.wait(90);
    f.touch(Touch::Kind::Move, 230);
    f.wait(100);
    f.touch(Touch::Kind::Up, 230);
    f.wait(400);
    CHECK(f.audio.starts == 0);
    f.tap();
    f.touch(Touch::Kind::Cancel);
    f.wait(400);
    CHECK(f.audio.starts == 0);
    f.app.contactUp();
    f.app.play(Activity::Doze);
    f.wait(7300);
    CHECK(f.app.phase() == Phase::Asleep);
    f.tap();
    f.wait(2500);
    CHECK(f.audio.starts == 0 && f.app.phase() == Phase::Idle);
    CHECK(f.app.play(Activity::Writing));
    f.wait(3200);
    f.tap();
    f.wait(330);
    CHECK(f.audio.starts == 0 && f.app.scene().props.kind == Prop::Notebook);
    f.wait(190);
    CHECK(f.audio.starts == 1);
    f.tap();
    f.wait(600);
    CHECK(f.audio.stops == 1 && f.audio.starts == 1);
}
void requestLifecycle() {
    Fixture f;
    f.start();
    f.audio.ready = true;
    f.wait(20);
    CHECK(f.ui.phase() == InteractionPhase::Thinking && f.client.sends == 1);
    f.client.ready = true;
    f.wait(40);
    f.wait(850);
    CHECK(f.ui.visible() && std::string_view(f.ui.feedback().answer.lines[0].data()) == "21 C");
    f.tap();
    f.wait(620);
    CHECK(!f.ui.visible() && f.audio.starts == 1);
    f.client.ready = false;
    f.ui.setTimeout(1000);
    f.start();
    f.wait(20);
    f.wait(1100);
    CHECK(f.ui.phase() == InteractionPhase::Error && f.client.stops == 1);
    f.wait(2900);
    f.wait(600);
    f.network.online = false;
    f.tap();
    f.wait(400);
    CHECK(f.ui.phase() == InteractionPhase::Error && f.audio.starts == 2);
    f.wait(2900);
    f.wait(600);
    f.network.online = true;
    f.start();
    f.wait(30);
    f.app.power(false);
    f.wait(10);
    CHECK(f.client.stops == 2 && f.ui.phase() == InteractionPhase::Quiet);
}
void privacy() {
    using K = Touch::Kind;
    using I = InteractionPhase;
    for (auto length : {5, 34, 321, 1000}) {
        Fixture f;
        f.touch(K::Down);
        f.wait(length);
        f.touch(K::Up);
        f.wait(400);
        CHECK(!f.audio.starts);
    }
    for (int end : {-1, 320}) {
        Fixture f;
        const int origin = end < 0 ? 0 : 319;
        f.touch(K::Down, origin);
        f.wait(60);
        f.touch(K::Up, end);
        f.wait(400);
        CHECK(!f.audio.starts);
    }
    Fixture diagonal;
    diagonal.touch(K::Down, 120);
    diagonal.wait(80);
    diagonal.ui.touch({K::Up, 130, 230, diagonal.now});
    diagonal.wait(510);
    CHECK(!diagonal.audio.starts);
    Fixture delayed;
    delayed.tap();
    delayed.wait(2400);
    CHECK(!delayed.audio.starts);
    Fixture prop;
    CHECK(prop.app.play(Activity::Writing));
    prop.wait(3270);
    prop.tap();
    prop.wait(50);
    prop.tap();
    prop.wait(325);
    CHECK(prop.audio.starts == 0 && prop.app.scene().props.kind == Prop::Notebook);
    prop.wait(120);
    CHECK(prop.app.activity() == Activity::Wink && !prop.audio.starts);
    Fixture pending;
    CHECK(pending.app.play(Activity::Reading));
    pending.wait(8080);
    pending.tap();
    pending.wait(328);
    pending.touch(K::Cancel);
    pending.wait(1500);
    CHECK(pending.audio.starts == 0);
    Fixture cancel;
    cancel.start();
    cancel.touch(K::Cancel);
    cancel.wait(900);
    CHECK(!cancel.audio.running && cancel.audio.stops == 1 && !cancel.client.sends);
    Fixture lost;
    lost.start();
    lost.network.online = false;
    lost.wait(25);
    CHECK(!lost.ui.feedback().recording && lost.audio.stops == 1 && lost.client.sends == 0);
    lost.network.online = true;
    lost.wait(3200);
    lost.wait(750);
    CHECK(lost.audio.starts == 1 && lost.client.sends == 0);
    Fixture slow;
    slow.start();
    slow.audio.ready = true;
    slow.wait(7500);
    CHECK(slow.ui.phase() == I::Error && !slow.client.sends && slow.audio.stops == 1);
    Fixture dropped;
    dropped.start();
    dropped.audio.ready = true;
    dropped.wait(20);
    CHECK(dropped.client.sends == 1 && dropped.audio.releases == 1);
    dropped.network.online = false;
    dropped.wait(20);
    CHECK(dropped.client.stops == 1 && dropped.ui.phase() == I::Error);
    Fixture late;
    late.start();
    late.audio.ready = true;
    late.wait(20);
    late.tap();
    late.client.ready = true;
    late.wait(620);
    late.wait(1000);
    CHECK(late.ui.phase() == I::Quiet && late.client.stops == 1 && late.audio.starts == 1);
    Fixture boot;
    boot.start();
    boot.ui.power(false);
    boot.wait(50);
    boot.ui.power(true);
    boot.wait(4200);
    CHECK(boot.audio.stops == 1 && !boot.client.sends && boot.ui.phase() == I::Quiet && boot.app.isOn());
}
void responseComposition() {
    Fixture f;
    f.ui.setTimeout(30000);
    f.start();
    f.audio.ready = true;
    f.wait(20);
    const float initial = f.ui.scene().face.gazeY;
    for (int i = 0; i < 200; i++) {
        f.wait(100);
        CHECK(f.ui.phase() == InteractionPhase::Thinking);
        CHECK(f.app.activity() == Activity::None && f.ui.scene().props.kind == Prop::None);
    }
    CHECK(f.ui.scene().face.gazeY < initial);
    f.client.ready = true;
    f.wait(10);
    f.wait(820);
    CHECK(f.ui.visible());
    f.wait(110);
    auto partial = f.ui.feedback().text;
    CHECK(partial > 0 && partial < 1);
    f.touch(Touch::Kind::Down);
    CHECK(f.ui.feedback().text == partial);
    f.touch(Touch::Kind::Up);
    f.wait(610);
    CHECK(f.ui.phase() == InteractionPhase::Quiet && !f.ui.feedback().text);
    f.start();
    f.wait(20);
    f.wait(20);
    f.wait(900);
    f.wait(510);
    CHECK(f.ui.scene().gain == 0 && f.ui.feedback().text == 1);
    f.ui.power(false);
    CHECK(f.ui.feedback().text == 1 && f.ui.scene().gain == 0);
    f.wait(400);
    CHECK(f.ui.feedback().text == 0 && f.ui.scene().gain == 0);
    Fixture expires;
    expires.start();
    expires.audio.ready = true;
    expires.client.ready = true;
    expires.wait(30);
    expires.wait(30);
    expires.wait(810);
    expires.wait(7600);
    expires.wait(540);
    CHECK(expires.ui.phase() == InteractionPhase::Quiet && expires.app.phase() == Phase::Idle);
    CHECK(expires.app.play(Activity::Idea));
}
void protocol() {
    Answer answer;
    CHECK(desktop::parseAnswer(R"( {"reaction":"amused","lines":["7.4 c","21%","3+4=7"]} )", answer));
    CHECK(std::string_view(answer.lines[0].data()) == "7.4 C");
    for (auto bad : {"[]", R"({"lines":[]})", R"({"lines":[""]})", R"({"lines":["   "]})",
                     R"({"lines":["12345678901234567"]})", R"({"lines":["A","B","C","D"]})",
                     R"({"lines":["A"],"lines":["B"]})", R"({"lines":["A"],"reaction":"unknown"})",
                     R"({"lines":["A"],"html":"X"})", R"({"lines":["A"],})", R"({"lines":["A"]} more)",
                     R"({"lines":["\u0041"]})", R"({"lines":[12]})"})
        CHECK(!desktop::parseAnswer(bad, answer));
    CHECK(desktop::validEndpoint("https://example.com/v1/otto"));
    CHECK(desktop::validEndpoint("https://[::1]:8090/otto"));
    for (auto invalid : {"https://:443/path", "https://?nohost", "https://host:0", "https://host:65536",
                         "https://localhost:/test", "https://host:qqq", "https://[::1]other:30",
                         "https://a..b", "https://x y", "https://host/\n"})
        CHECK(!desktop::validEndpoint(invalid));
    CHECK(!desktop::validEndpoint("http://example.com/v1/otto"));
    CHECK(!desktop::validEndpoint("https://user:secret@example.com/v1/otto"));
    CHECK(!desktop::validEndpoint("https://example.com/#fragment"));
}
} // namespace
int main() {
    gestures();
    requestLifecycle();
    privacy();
    responseComposition();
    protocol();
    std::puts("Gestures, mic gating, request lifecycle and answer validation passed.");
}
