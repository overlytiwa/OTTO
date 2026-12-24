#include "otto/face.hpp"
#include "otto/book_activities.hpp"
#include <algorithm>
#include <cmath>
namespace otto {
namespace {
float unit(float x) {
    return std::clamp(x, 0.f, 1.f);
}
// A fixed phosphor cell changes only in intensity as an edge crosses it.
float box(float x, float y, float w, float h, float bevel = 0) {
    float dx = std::abs(x) - .5f * w, dy = std::abs(y) - .5f * h;
    return ease(Ease::Soft, .5f - std::max({dx, dy, (dx + dy + bevel) * .7071f}));
}
struct Basis {
    float cx, cy, sine, cosine;
    template <class Paint>
    void stamp(Grid& grid, float dx, float dy, float radius, float gain, Paint paint) const {
        float x0 = cx + dx * cosine - dy * sine, y0 = cy + dx * sine + dy * cosine;
        int right = std::min(columns, int(x0 + radius + 1)),
            bottom = std::min(rows, int(y0 + radius + 1));
        for (int y = std::max(0, int(y0 - radius)); y < bottom; y++) {
            for (int x = std::max(0, int(x0 - radius)); x < right; x++) {
                float u = x + .5f - x0, v = y + .5f - y0;
                grid.light(x, y, gain * paint(u * cosine + v * sine, v * cosine - u * sine));
            }
        }
    }
};
void eye(Grid& g, const Basis& basis, const Eye& e, const Pose& face, const Appearance& style,
         float side, float gain) {
    float squash = 1 / std::sqrt(std::max(.55f, face.stretch));
    float w = std::max(1.f, style.eyeWidth * e.width * squash);
    float h = 1.65f + (style.eyeHeight - 1.65f) * std::max(0.f, e.open) * face.stretch;
    float x = face.gazeX + side * style.spacing * .5f * squash, y = face.gazeY - e.lift;
    basis.stamp(g, x, y, .5f * (w + h) + 4, gain, [=](float u, float v) {
        float q = std::clamp(2 * u / w, -1.f, 1.f);
        float center = e.slant * q * .67f + e.bend * (q * q - .38f);
        return box(u, v - center, w, h, std::min(.95f, h * .23f));
    });
}
void mouth(Grid& g, const Basis& basis, const Pose& face, const Appearance& style, float gain) {
    const auto& m = face.mouth;
    float w = std::max(3.f, style.mouthWidth * m.width), rise = style.smileRise * m.curve;
    float dx = m.dx + .17f * face.gazeX,
          dy = (style.mouthY - style.eyeY) * face.stretch + m.dy + .14f * face.gazeY;
    basis.stamp(g, dx, dy, w * .65f + 10, gain, [=](float u, float v) {
        float x = std::abs(u), y = v - m.skew * u * 2 / w;
        float edge = std::clamp(w * .195f, 1.8f, 3.3f);
        float middle = box(u, y - rise - 1, w - 2 * edge + .38f, 2, .3f);
        float upright =
            box(x - (w - edge) * .5f, y - .27f * rise - .97f, edge, .6f * std::abs(rise) + 1.5f, .55f);
        float stepped = std::max(middle, upright);
        if (m.gap <= .01f)
            return stepped;
        float oval = box(u, y - 1.6f, w, 2 + m.gap, std::min(2.f, .32f * w));
        return mix(stepped, oval, unit(m.gap * .75f));
    });
}
} // namespace
void Grid::light(int x, int y, float value) {
    if (x < 0 || x >= columns || y < 0 || y >= rows || value <= 0)
        return;
    auto& cell = cells[y * columns + x];
    cell = std::max(cell, static_cast<std::uint8_t>(unit(value) * 255 + .5f));
}
void Grid::stroke(float x0, float y0, float x1, float y1, float w, float gain) {
    float dx = x1 - x0, dy = y1 - y0, denominator = std::max(.00001f, dx * dx + dy * dy);
    int right = std::min(columns, int(std::max(x0, x1) + w + 1)),
        bottom = std::min(rows, int(std::max(y0, y1) + w + 1));
    for (int y = std::max(0, int(std::min(y0, y1) - w)); y < bottom; y++) {
        for (int x = std::max(0, int(std::min(x0, x1) - w)); x < right; x++) {
            float u = x + .5f - x0, v = y + .5f - y0, t = unit((u * dx + v * dy) / denominator);
            float a = u - t * dx, b = v - t * dy;
            light(x, y, gain * unit((w + 1) * .5f - std::sqrt(a * a + b * b)));
        }
    }
}
void drawFace(Grid& g, const Scene& scene, const Appearance& style) {
    g.cells.fill(0);
    float gain = unit(scene.gain * style.brightness);
    if (gain > 0) {
        const auto& p = scene.face;
        Basis b{columns * .5f + p.x, style.eyeY + p.y, std::sin(p.tilt), std::cos(p.tilt)};
        eye(g, b, p.left, p, style, -1, gain);
        eye(g, b, p.right, p, style, 1, gain);
        mouth(g, b, p, style, gain);
        drawProps(g, scene.props, gain);
    }
    if (scene.beamLight > 0) {
        float half = columns * .5f * scene.beam;
        g.stroke(columns * .5f - half, rows * .5f + .5f, columns * .5f + half, rows * .5f + .5f, 1,
                 scene.beamLight * style.brightness);
    }
}
} // namespace otto
