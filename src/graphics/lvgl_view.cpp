#include "otto/lvgl_view.hpp"
#include <algorithm>
namespace otto {
LvglView::LvglView(lv_display_t* d, Appearance style)
    : screen_(lv_display_get_screen_active(d)), appearance_(style) {
    lv_obj_remove_style_all(screen_);
    lv_obj_remove_flag(screen_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen_, lv_color_hex(style.glass), 0);
    lv_obj_set_style_bg_opa(screen_, LV_OPA_COVER, 0);
    bitmap_.header.magic = LV_IMAGE_HEADER_MAGIC;
    bitmap_.header.cf = LV_COLOR_FORMAT_A8;
    bitmap_.header.w = columns;
    bitmap_.header.h = rows;
    bitmap_.header.stride = columns;
    bitmap_.data = light_.data();
    bitmap_.data_size = static_cast<std::uint32_t>(light_.size());
    lv_obj_add_event_cb(screen_, draw, LV_EVENT_DRAW_MAIN, this);
}
LvglView::~LvglView() {
    lv_obj_remove_event_cb_with_user_data(screen_, draw, this);
}
void LvglView::setBrightness(float level) {
    appearance_.brightness = std::clamp(level, 0.f, 1.f);
}
bool LvglView::present(const Scene& scene, const ports::Feedback& feedback) {
    drawFace(raw_, scene, appearance_);
    drawInformation(raw_, feedback, appearance_.brightness);
    const auto& src = raw_.cells;
    int left = columns, right = -1, top = rows, bottom = -1;
    // A low-energy separable kernel spreads light beyond the hard cell edges.
    // No frame history, so moving eyes never leave trails on the glass.
    constexpr int weights[] = {12, 10, 7, 4, 1};
    for (int y = 0; y < rows; ++y) {
        const auto* row = src.data() + y * columns;
        for (int x = 0; x < columns; ++x) {
            int value = row[x] * weights[0];
            for (int k = 1; k <= 4; ++k) {
                if (x >= k)
                    value += row[x - k] * weights[k];
                if (x + k < columns)
                    value += row[x + k] * weights[k];
            }
            blur_[y * columns + x] = static_cast<std::uint8_t>((value + 28) / 56);
        }
    }
    // Diff the whole light field, including spill, to clear old pixels on partial displays.
    for (int y = 0; y < rows; y++)
        for (int x = 0; x < columns; x++) {
            const int i = y * columns + x;
            int halo = blur_[i] * weights[0];
            for (int k = 1; k <= 4; ++k) {
                if (y >= k)
                    halo += blur_[i - k * columns] * weights[k];
                if (y + k < rows)
                    halo += blur_[i + k * columns] * weights[k];
            }
            const auto v = static_cast<std::uint8_t>(
                std::clamp(src[i] + int(appearance_.halo * halo / 56.f + .5f), 0, 255));
            if (!first_ && v == light_[i])
                continue;
            light_[i] = v;
            left = std::min(left, x);
            right = std::max(right, x);
            top = std::min(top, y);
            bottom = std::max(bottom, y);
        }
    if (right < left)
        return false;
    first_ = false;
    lv_area_t dirty{std::max(0, (left - 1) * pitch), std::max(0, (top - 1) * pitch),
                    std::min(panelWidth, (right + 2) * pitch) - 1,
                    std::min(panelHeight, (bottom + 2) * pitch) - 1};
    lv_obj_invalidate_area(screen_, &dirty);
    return true;
}
void LvglView::draw(lv_event_t* event) {
    auto& self = *static_cast<LvglView*>(lv_event_get_user_data(event));
    lv_draw_image_dsc_t image;
    lv_draw_image_dsc_init(&image);
    image.src = &self.bitmap_;
    image.scale_x = image.scale_y = LV_SCALE_NONE * pitch;
    image.antialias = false;
    image.recolor = lv_color_hex(self.appearance_.phosphor);
    constexpr int offset = pitch / 2;
    const lv_area_t area{offset, offset, columns - 1 + offset, rows - 1 + offset};
    lv_draw_image(lv_event_get_layer(event), &image, &area);
}
} // namespace otto
