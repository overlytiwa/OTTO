#include "otto/companion.hpp"
#include "otto/book_activities.hpp"
#include "otto/face.hpp"
#include "otto/services.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <type_traits>
using namespace otto;
namespace {
void check(bool ok, const char* what, int line) {
    if (!ok) {
        std::fprintf(stderr, "Line %d failed: %s\n", line, what);
        std::exit(1);
    }
}
#define CHECK(condition) check((condition), #condition, __LINE__)

Companion awake() {
    Companion app;
    CHECK(!app.isOn());
    CHECK(!app.play(Activity::Peek));
    app.power(true);
    app.advance(140);
    CHECK(app.phase() == Phase::Starting && app.scene().gain == 0 && app.scene().beamLight > .5f);
    app.advance(360);
    CHECK(app.scene().beam > .72f);
    app.advance(3000);
    CHECK(app.phase() == Phase::Idle);
    return app;
}
Grid::Cells image(const Scene& s) {
    Grid grid;
    drawFace(grid, s);
    return grid.cells;
}
void expressions() {
    static_assert(!std::is_default_constructible<ports::ListeningIntent>::value);
    static_assert(!std::is_copy_constructible<ports::ListeningIntent>::value);
    auto neutral = image({});
    CHECK(neutral[53 * columns + 22] == 255 && neutral[53 * columns + 57] == 255);
    CHECK(neutral[53 * columns + 40] == 0 && neutral[69 * columns + 40] > 200);
    std::set<Grid::Cells> variants;
    for (int i = 0; i < int(Expression::Count); i++) {
        auto id = static_cast<Expression>(i);
        auto app = awake();
        CHECK(app.preview(id));
        app.advance(1100);
        CHECK(image(app.scene()) == image({expression(id)}));
        variants.insert(image(app.scene()));
        app.advance(1500);
        CHECK(image(app.scene()) == neutral);
    }
    CHECK(variants.size() == static_cast<unsigned>(Expression::Count));
    Pose p;
    blink(p, .07f);
    CHECK(p.left.open == 0 && p.right.open == 0);
    CHECK(ease(Ease::Settle, .83f) > 1);
    Scene writing;
    writing.props = {Prop::Notebook, 1, 1, .4f, .7f, 12, 14};
    auto pause = transition(writing, {}, .42f);
    CHECK(pause.props.lift > 0 && pause.props.lift < 1 && pause.props.pencilX == 12 &&
          pause.props.marks == .7f);
    CHECK(transition(writing, {}, 1).props.kind == Prop::None);
}
void interruptions() {
    for (int i = 1; i < int(Activity::Count); i++) {
        auto id = static_cast<Activity>(i);
        const auto& c = clip(id);
        for (int side : {-1, 1}) {
            auto whole = awake();
            CHECK(whole.play(id, side));
            whole.advance(c.durationMs + 4);
            if (id == Activity::Doze)
                CHECK(whole.dimmed());
            else
                CHECK(whole.phase() == Phase::Idle && image(whole.scene()) == image({}));
            for (auto percent : {5, 28, 51, 76, 96}) {
                auto app = awake();
                CHECK(app.play(id, side));
                app.advance(c.durationMs * percent / 100);
                auto before = image(app.scene());
                app.contactDown(0, 0);
                CHECK(before == image(app.scene()));
                CHECK(app.phase() == Phase::Attending || app.phase() == Phase::Waking);
                app.advance(2650);
                CHECK(app.phase() == Phase::Attending && app.scene().face.x < -7);
                app.contactMove(319, 479);
                app.advance(600);
                CHECK(app.scene().face.x > 8 && app.scene().face.y > 11);
                app.contactUp();
                app.advance(1700);
                CHECK(app.phase() == Phase::Idle && image(app.scene()) == image({}));
            }
        }
    }
}
void storyboard() {
    // The ink and pencil share paper coordinates even as the whole book moves.
    auto previous = writing(0, 1).props;
    for (unsigned ms = 4; ms <= 13300; ms += 4) {
        auto p = writing(ms * .001f, 1).props;
        CHECK(p.marks >= previous.marks && p.page >= previous.page);
        CHECK(std::hypot(p.pencilX - previous.pencilX, p.pencilY - previous.pencilY) < .50f);
        if (p.marks > previous.marks) {
            int line = std::min(3, int(previous.marks)), row = line % 3;
            CHECK(std::abs(p.pencilX - 3 - inkWidth(row) * (p.marks - line)) < .01f);
            CHECK(std::abs(p.pencilY - inkY(row, p.pencilX)) < .01f);
        }
        previous = p;
    }
    CHECK(previous.marks == 4 && previous.page == 1 && previous.lift == 0);
    CHECK(writing(5.4f, 1).face.gazeY < 0 && writing(6.5f, 1).face.gazeY > 4);
    CHECK(reading(5.15f, 1).face.gazeX > 4 && reading(6.07f, 1).face.gazeX < 0);
    CHECK(reading(9.1f, 1).face.mouth.gap > 3);
    auto wink = clip(Activity::Wink).sample(.5f, 1).face;
    CHECK(wink.left.open < .1f && wink.right.open > 1);
    for (auto activity : {Activity::Writing, Activity::Reading}) {
        for (auto ms : {900,  1850, 2150, 2670, 3650, 4540, 5230,  6220,  6830,  7650,
                        7800, 8100, 8290, 8490, 8980, 9570, 10550, 11330, 11840, 12540}) {
            auto app = awake();
            CHECK(app.play(activity));
            app.advance(ms);
            const auto prop = app.scene().props;
            app.contactDown(319, 0);
            app.advance(100);
            CHECK(app.scene().props.marks == prop.marks);
            CHECK(app.scene().face.gazeX > 1);
            app.contactUp();
            app.advance(60);
            app.contactDown(0, 479);
            app.advance(200);
            CHECK(app.scene().props.lift <= prop.lift);
            app.advance(200);
            CHECK(app.scene().props.kind == Prop::None);
            auto grid = image(app.scene());
            CHECK(*std::max_element(grid.begin() + 88 * columns, grid.end()) == 0);
        }
    }
}

void lifecycle() {
    Companion app({12, 2000, .34f});
    app.power(true);
    app.advance(5600);
    CHECK(app.activity() == Activity::Doze);
    app.advance(10000);
    CHECK(app.dimmed() && app.scene().gain < .35f);
    auto breathe = app.scene().face.y;
    app.advance(1100);
    CHECK(app.scene().face.y != breathe);
    app.contactDown(120, 220);
    app.contactUp();
    CHECK(app.phase() == Phase::Waking);
    app.advance(wakeMs + 40);
    CHECK(app.phase() == Phase::Idle);
    app.power(false);
    app.advance(950);
    CHECK(app.scene().beamLight > .5f && app.scene().gain == 0);
    app.advance(500);
    CHECK(!app.isOn() && app.phase() == Phase::Off);
    app.contactDown(16, 20);
    app.contactUp();
    app.advance(500);
    auto dark = image(app.scene());
    CHECK(*std::max_element(dark.begin(), dark.end()) == 0);
    app.power(true);
    app.advance(1100);
    app.power(false);
    app.advance(200);
    app.power(true);
    app.advance(4000);
    CHECK(app.phase() == Phase::Idle);
}
void longRun() {
    Settings config{1949, 0, .4f};
    Companion a(config), b(config);
    a.power(true);
    b.power(true);
    Activity previous = Activity::None;
    std::array<int, static_cast<unsigned>(Activity::Count)> counts{};
    int blinks = 0;
    bool shut = false;
    // Same elapsed clock with different host frame cadences.
    for (int i = 0; i < 36000; i++) {
        a.advance(100);
        b.advance(16);
        b.advance(17);
        b.advance(34);
        b.advance(33);
        CHECK(a.phase() == b.phase() && a.activity() == b.activity());
        CHECK(a.scene().face.x == b.scene().face.x &&
              a.scene().face.left.open == b.scene().face.left.open);
        if (a.phase() == Phase::Idle) {
            bool closed = a.scene().face.left.open < .35f;
            if (closed && !shut)
                blinks++;
            shut = closed;
        }
        if (a.phase() == Phase::Acting && a.elapsedMs() < 100) {
            CHECK(a.activity() != previous);
            previous = a.activity();
            ++counts[static_cast<unsigned>(previous)];
        }
    }
    CHECK(counts[1] > 5 && counts[2] > 5 && counts[3] > 5 && counts[4] == 0 && blinks > 50);
    for (unsigned i = 1; i < counts.size(); ++i) {
        auto activity = static_cast<Activity>(i);
        if (activity != Activity::Doze)
            CHECK(counts[i] >= 5);
        std::printf("%s %d\n", clip(activity).name, counts[i]);
    }
    std::printf("1h simulated: %d peeks, %d ideas, %d smiles, %d sampled lid closures.\n", counts[1],
                counts[2], counts[3], blinks);
}
} // namespace
int main() {
    expressions();
    interruptions();
    storyboard();
    lifecycle();
    longRun();
    std::puts("All poses, 80 interruptions plus 40 repeated prop interruptions, prop withdrawal, power, "
              "sleep and wake passed.");
}
