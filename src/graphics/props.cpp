#include "otto/book_activities.hpp"
#include <algorithm>
#include <cmath>
#include <utility>
namespace otto {
void drawProps(Grid& grid, const Props& b, float gain) {
    if (b.kind == Prop::None || b.lift <= 0)
        return;
    constexpr float pi = 3.14159265f, width = 15, top = -8, bottom = 6;
    const bool writing = b.kind == Prop::Notebook;
    const float open = std::clamp(b.open, 0.f, 1.f);
    // Keep the weight centered as the front cover pivots about the spine.
    const float x = columns * .5f - width * .5f * (1 - open), y = 137.f - 43.f * b.lift;
    auto line = [&](float x0, float y0, float x1, float y1, float light = 1.f, float thickness = 1.06f) {
        grid.stroke(x + x0, y + y0, x + x1, y + y1, thickness, light * gain);
    };
    auto leaf = [&](float end, float lift, float light) {
        line(0, top, end, top - 2 - lift, light);
        line(end, top - 2 - lift, end, bottom - 2 - .76f * lift, light);
        line(end, bottom - 2 - .76f * lift, 0, bottom, light);
    };
    auto print = [&](int side, bool next, float amount, float light) {
        for (int row = 0; row < 3; ++row) {
            const float len = inkWidth((row + int(next) + (side < 0)) % 3);
            for (auto span : {std::pair<float, float>{0, .48f}, {.69f, 1.f}}) {
                auto a = side * (3 + span.first * len) * amount;
                auto z = side * (3 + span.second * len) * amount;
                line(a, inkY(row, std::abs(a)), z, inkY(row, std::abs(z)), light, .87f);
            }
        }
    };
    auto ink = [&](float marks, float proportion, float raise, float light) {
        for (int row = 0; row < 3; ++row) {
            const float len = inkWidth(row);
            const float filled = std::clamp(marks - row, 0.f, 1.f) * len;
            // A gap between words belongs to the page, not to the moving endpoint.
            for (auto span : {std::pair<float, float>{0, .46f}, {.59f, 1.f}}) {
                const float begin = span.first * len, end = std::min(filled, span.second * len);
                if (end <= begin)
                    continue;
                float xa = 3 + begin, xb = 3 + end;
                line(xa * proportion, inkY(row, xa) - raise * xa / width, xb * proportion,
                     inkY(row, xb) - raise * xb / width, light, .98f);
            }
        }
    };

    const float show = ease(Ease::Soft, (open - .32f) / .41f);
    const float fold = std::cos(pi * open), arc = std::sin(pi * open);
    const float turn = std::sin(pi * b.page), side = std::cos(pi * b.page);
    leaf(width, 0, .85f);
    line(0, bottom + 1.7f, width, bottom - .3f, .57f);
    line(0, top, 0, bottom + 1.45f, .82f);
    if (fold >= 0)
        leaf(width * fold, 5.5f * arc, .98f);
    if (fold < 0) {
        leaf(width * fold, 5.5f * arc, .92f);
        line(0, bottom + 1.7f, width * fold, bottom - .3f - 4 * arc, .57f);
    }
    if (show > 0) {
        const float left = show * std::max(0.f, -fold);
        if (left > 0)
            print(-1, b.page > .5f, -fold, .57f * left * (1 - .87f * std::max(0.f, -side)));
        if (writing) {
            // The first three lines travel with the leaf. The fourth belongs to the new page.
            ink(b.marks, std::max(0.f, side), 5.5f * turn, show * .83f * std::max(0.f, side));
            if (b.page >= .5f)
                ink(b.marks - 3, 1, 0, show * .83f);
        } else {
            print(1, false, std::max(0.f, side), .59f * show * std::max(0.f, side));
            print(1, true, 1, .59f * show * (1 - std::max(0.f, side)));
        }
        if (b.page > 0 && b.page < 1)
            leaf(width * side, 6 * turn, show * (.76f + .24f * turn));
        if (side < 0)
            print(-1, true, -side, .53f * left * -side);
    }

    auto grip = [&](float x0, float y0, int direction) {
        line(x0 + .5f * direction, y0 + .55f, x0 + direction, y0 + 2.53f, .86f, 2.65f);
        line(x0 + .6f * direction, y0 + .35f, x0 - direction * 1.2f, y0 - .23f, 1, 1.9f);
    };
    grip(width * std::min(0.f, fold) - .8f, .8f - 2.8f * arc, -1);
    if (!writing) {
        grip(width + .65f - 3.1f * turn, .8f - 6.15f * turn, 1);
    } else {
        const float u = std::sin(b.penLean), v = -std::cos(b.penLean);
        const auto px = b.pencilX, py = b.pencilY;
        line(px, py, px + u * 2, py + v * 2, .98f, .92f);
        line(px + u * 1.75f, py + v * 1.75f, px + u * 10.65f, py + v * 10.65f, .97f, 1.63f);
        line(px + u * 11.75f, py + v * 11.75f, px + u * 12.6f, py + v * 12.6f, .68f, 1.94f);
        grip(px + u * 5 + 1.26f, py + v * 5, 1);
    }
}
} // namespace otto
