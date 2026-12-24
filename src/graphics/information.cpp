#include "otto/interaction.hpp"
#include "otto/face.hpp"
#include <algorithm>
#include <string_view>
namespace otto {
namespace {
constexpr std::string_view alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-+.%/:!?= ";
constexpr unsigned glyphs[] = {
    0x2bed, 0x6bae, 0x3923, 0x6b6e, 0x79a7, 0x79a4, 0x396b, 0x5bed, 0x7497, 0x126a, 0x5bad, 0x4927,
    0x5fed, 0x5ffd, 0x2b6a, 0x6ba4, 0x2b73, 0x6bad, 0x388e, 0x7492, 0x5b6f, 0x5b6a, 0x5bfd, 0x5aad,
    0x5a92, 0x72a7, 0x7b6f, 0x2c97, 0x62a7, 0x628e, 0x5bc9, 0x798e, 0x39aa, 0x7292, 0x2aaa, 0x2ace,
    0x01c0, 0x05d0, 0x0002, 0x52a5, 0x12a4, 0x0410, 0x2482, 0x6282, 0x0e38, 0x0000};
static_assert(alphabet.size() == sizeof(glyphs) / sizeof(*glyphs));
} // namespace
bool answerCharacter(char c) {
    return alphabet.find(c) != std::string_view::npos;
}
static void paintText(Grid& grid, std::string_view text, int x, int y, float gain, int scale) {
    for (char c : text) {
        auto i = alphabet.find(c);
        if (i == std::string_view::npos)
            i = alphabet.find('?');
        for (int row = 0; row < 5; ++row)
            for (int col = 0; col < 3; ++col) {
                if (glyphs[i] & (1u << (14 - row * 3 - col)))
                    for (int v = 0; v < scale; v++)
                        for (int u = 0; u < scale; u++)
                            grid.light(x + col * scale + u, y + row * scale + v, gain);
            }
        x += 4 * scale;
    }
}
void drawText(Grid& g, std::string_view text, int x, int y, float gain) {
    paintText(g, text, x, y, gain, 1);
}
void drawInformation(Grid& grid, const ports::Feedback& feedback, float brightness) {
    if (feedback.recording)
        grid.stroke(67, 17, 67, 17, 1.9f, brightness * .84f);
    if (feedback.text <= 0)
        return;
    int count = 0;
    for (const auto& line : feedback.answer.lines)
        if (line[0])
            ++count;
    const auto& first = feedback.answer.lines[0];
    const int length = int(std::find(first.begin(), first.end(), '\0') - first.begin());
    const bool numeric = length && ((first[0] >= '0' && first[0] <= '9') || first[0] == '-');
    int scale = (!feedback.error && numeric && length <= 8) ? (length <= 5 ? 3 : 2) : 1;
    int y = feedback.error ? 84 : (rows - count * 8 + 3 - (scale - 1) * 5) / 2;
    for (const auto& line : feedback.answer.lines) {
        auto end = std::find(line.begin(), line.end(), '\0');
        const int n = int(end - line.begin());
        if (!n)
            continue;
        paintText(grid, std::string_view(line.data(), n), (columns - (n * 4 - 1) * scale) / 2, y,
                  brightness * feedback.text, scale);
        y += scale * 5 + 3;
        scale = 1;
    }
}
} // namespace otto
