#include "otto/book_activities.hpp"
#include <algorithm>
#include <cmath>

namespace otto {
namespace {
constexpr float pi = 3.14159265f;
Props book(float t, Prop kind) {
    Props b;
    b.kind = kind;
    // Dip to get a grip, carry the weight up, open the cover, draw it nearer to look.
    b.lift = track(t, {{.68f, 0},
                       {1.07f, .19f},
                       {1.21f, .15f},
                       {1.98f, 1, Ease::Settle},
                       {2.33f, .99f},
                       {2.61f, 1},
                       {7.64f, 1},
                       {8.15f, 1.035f},
                       {8.6f, 1},
                       {9.96f, 1},
                       {10.52f, 1.09f},
                       {11.19f, 1.09f},
                       {11.7f, 1},
                       {12.01f, 1.03f},
                       {13.07f, 0}});
    b.open = track(t, {{1.62f, 0}, {2.43f, 1, Ease::Soft}, {11.31f, 1}, {12.02f, 0, Ease::Soft}});
    b.page = track(t, {{7.79f, 0}, {8.5f, 1, Ease::Soft}});
    return b;
}

void pencil(Props& b, float t) {
    // Ink is cumulative across both pages. Moving back to the margin never erases a stroke.
    b.marks = track(t, {{2.68f, 0},
                        {3.10f, .46f, Ease::Soft},
                        {3.18f, .46f},
                        {3.64f, 1, Ease::Soft},
                        {3.98f, 1},
                        {4.52f, 1.54f, Ease::Soft},
                        {6.09f, 1.54f},
                        {6.58f, 2, Ease::Soft},
                        {6.94f, 2},
                        {7.61f, 3, Ease::Soft},
                        {8.88f, 3},
                        {9.35f, 3.57f, Ease::Soft},
                        {9.42f, 3.57f},
                        {9.95f, 4, Ease::Soft}});
    auto line = [&](int row, float amount) {
        b.pencilX = 3 + inkWidth(row) * amount;
        b.pencilY = inkY(row, b.pencilX);
    };
    auto move = [&](float a, float z, float x, float y, float arc) {
        float w = ease(Ease::Soft, (t - a) / (z - a));
        b.pencilX = mix(b.pencilX, x, w);
        b.pencilY = mix(b.pencilY, y, w) - 4 * w * (1 - w) * arc;
    };
    if (t < 2.68f) {
        b.pencilX = 17;
        b.pencilY = 7;
        move(2.05f, 2.68f, 3, inkY(0, 3), 5);
    } else if (t < 3.98f) {
        line(0, b.marks);
        move(3.64f, 3.98f, 3, inkY(1, 3), 3.1f);
    } else if (t < 6.94f) {
        line(1, b.marks - 1);
        const float think = track(t, {{4.52f, 0}, {5.12f, 1, Ease::Settle}, {5.72f, 1}, {6.09f, 0}});
        b.pencilX += 5.5f * think;
        b.pencilY -= 9 * think;
        move(6.58f, 6.94f, 3, inkY(2, 3), 3);
    } else if (t < 8.88f) {
        line(2, b.marks - 2);
        move(7.61f, 8.01f, 17, -4, 2.3f);
        move(8.39f, 8.88f, 3, inkY(0, 3), 4.2f);
    } else {
        line(0, b.marks - 3);
        move(9.95f, 10.5f, 17, -2, 3.4f);
        move(11.15f, 11.76f, 17, 7, 0);
    }
    b.penLean = track(t, {{2.1f, .1f},
                          {2.68f, .65f},
                          {4.52f, .65f},
                          {5.22f, .25f},
                          {5.61f, .25f},
                          {6.09f, .65f},
                          {7.61f, .65f},
                          {8.08f, .22f},
                          {8.45f, .22f},
                          {8.88f, .65f},
                          {9.95f, .65f},
                          {10.52f, .14f}});
    b.penLean += .055f * std::sin(8 * pi * b.marks);
}

Pose carry(float t, int side, float concentration) {
    Pose p = blend({}, expression(Expression::Focused), concentration);
    p.y = track(t, {{.12f, 0},
                    {.47f, -.75f},
                    {1.08f, 5.15f},
                    {1.37f, 5.15f},
                    {2.04f, -1.3f, Ease::Settle},
                    {2.63f, .4f},
                    {9.9f, .4f},
                    {10.49f, 1.7f},
                    {10.93f, -.92f},
                    {11.65f, -.92f},
                    {12.52f, 2.6f},
                    {13.24f, 0}});
    p.tilt = side * track(t, {{.2f, 0},
                              {1.05f, .072f},
                              {2.45f, .015f},
                              {9.84f, .015f},
                              {10.55f, -.06f},
                              {11.24f, 0},
                              {12.48f, .039f},
                              {13.19f, 0}});
    p.stretch += track(t, {{.65f, 0},
                           {1.13f, -.08f},
                           {1.88f, .066f},
                           {2.4f, 0},
                           {12.f, 0},
                           {12.57f, -.052f},
                           {13.16f, 0}});
    p.gazeY = track(t, {{0, 0},
                        {.31f, 4.5f},
                        {.92f, 6},
                        {2.44f, 5.3f},
                        {10.11f, 5.3f},
                        {10.82f, 1.1f},
                        {11.47f, 1.1f},
                        {11.93f, 4.5f},
                        {12.61f, 4.5f},
                        {13.08f, 0}});
    p.gazeX = track(t, {{0, 0}, {.39f, -1.8f}, {1.35f, -1.8f}, {2.4f, 0}});
    blink(p, t - 1.11f);
    blink(p, t - 11.66f);
    return p;
}
} // namespace

Scene writing(float t, int side) {
    auto b = book(t, Prop::Notebook);
    pencil(b, t);
    auto p = carry(t, side,
                   track(t, {{0, 0},
                             {.68f, .64f},
                             {2.65f, 1},
                             {4.51f, 1},
                             {5.17f, .08f},
                             {5.74f, .08f},
                             {6.15f, 1},
                             {9.93f, 1},
                             {10.72f, 0}}));
    const float thought = track(t, {{4.6f, 0}, {5.07f, 1}, {5.72f, 1}, {6.04f, 0}});
    const float follow = track(t, {{1.93f, 0}, {2.56f, 1}, {10.18f, 1}, {10.75f, 0}});
    p.gazeX = mix(p.gazeX, (b.pencilX - 7) * .37f, follow);
    p.gazeX = mix(p.gazeX, side * -3.6f, thought);
    p.gazeY = mix(p.gazeY, -3.8f, thought);
    p.tilt -= side * .09f * thought;
    p.y -= track(t, {{4.66f, 0}, {5.26f, 3.35f}, {5.75f, 3.35f}, {6.28f, 0}});
    p.mouth.dx += track(t, {{2.3f, 0},
                            {2.96f, 1.5f},
                            {4.46f, 1.5f},
                            {5.15f, -.74f},
                            {6.36f, 1.3f},
                            {9.85f, 1.3f},
                            {10.53f, 0}});
    p.left.open *= 1 - .25f * thought;
    blink(p, t - 5.81f);
    blink(p, t - 8.19f);
    const auto smile = expression(Expression::Happy);
    const float pride = track(t, {{10.36f, 0}, {10.96f, 1}, {11.64f, 1}, {12.94f, 0}});
    p.mouth = blend(p, smile, pride).mouth;
    const auto eyes =
        blend(p, smile, track(t, {{10.53f, 0}, {11.09f, .91f}, {11.5f, .91f}, {12.17f, 0}}));
    p.left = eyes.left;
    p.right = eyes.right;
    return {p, b};
}

Scene reading(float t, int side) {
    auto b = book(t, Prop::Book);
    auto p = carry(t, side,
                   track(t, {{0, 0},
                             {.63f, .53f},
                             {2.6f, .72f},
                             {4.42f, .72f},
                             {4.72f, 0},
                             {5.66f, 0},
                             {6.21f, .64f},
                             {8.54f, .64f},
                             {8.92f, 0}}));
    // Read in short runs. A distraction interrupts a line and we find the same spot again.
    p.gazeX += track(t, {{1.96f, 0},
                         {2.38f, -3.4f},
                         {2.8f, -1.25f},
                         {2.98f, -1.25f},
                         {3.35f, 1.1f},
                         {3.67f, 3.2f},
                         {3.88f, -3.34f},
                         {4.35f, -1.26f},
                         {6.1f, -1.26f},
                         {6.44f, .7f},
                         {6.52f, .7f},
                         {6.97f, 3.5f},
                         {7.21f, -2.95f},
                         {7.86f, 3.51f},
                         {8.45f, -3.18f},
                         {8.9f, -.63f},
                         {9.36f, -.63f},
                         {9.88f, 2.7f},
                         {10.83f, 0}});
    const float distracted = track(t, {{4.39f, 0}, {4.61f, 1, Ease::Out}, {5.62f, 1}, {5.94f, 0}});
    const float lean = track(t, {{4.54f, 0}, {5.02f, 1}, {5.46f, 1}, {6.13f, 0}});
    p.gazeX = mix(p.gazeX, side * 4.4f, distracted);
    p.gazeY = mix(p.gazeY, -2.8f, distracted);
    p.x += side * 3.1f * lean;
    p.tilt -= side * .095f * lean;
    p.y -= 1.55f * lean;
    p.right.open += .16f * distracted;
    p.left.open -= .19f * lean;
    blink(p, t - 5.76f);
    blink(p, t - 7.02f);
    const auto surprise = track(t, {{8.81f, 0}, {9.01f, .9f, Ease::Out}, {9.33f, .9f}, {9.76f, 0}});
    p = blend(p, expression(Expression::Surprised), surprise);
    p.y -= track(t, {{8.82f, 0}, {9.1f, 2.15f, Ease::Settle}, {9.34f, 2.15f}, {9.81f, 0}});
    p = blend(p, expression(Expression::Amused),
              track(t, {{9.66f, 0}, {10.16f, .95f}, {10.61f, .95f}, {11.49f, 0}}));
    p.mouth =
        blend(p, expression(Expression::Happy), track(t, {{10.61f, 0}, {11.36f, .8f}, {12.98f, 0}}))
            .mouth;
    return {p, b};
}
Scene daydream(float t, int side) {
    Pose p = blend({}, expression(Expression::Affectionate),
                   track(t, {{0, 0}, {1.38f, .65f}, {4.5f, .65f}, {5.55f, 0}}));
    p.gazeY = track(t, {{0, 0}, {1.14f, -4}, {3.2f, -5}, {4.35f, -2}, {5.5f, 0}});
    p.gazeX = side * track(t, {{0, 0}, {1.85f, -3}, {3.9f, 3.3f}, {5.5f, 0}});
    p.x = .6f * p.gazeX;
    p.tilt = .032f * std::sin(t * 1.41f) * track(t, {{0, 0}, {1, 1}, {4.8f, 1}, {5.6f, 0}});
    blink(p, t - 4.45f, .84f);
    return {p};
}
} // namespace otto
