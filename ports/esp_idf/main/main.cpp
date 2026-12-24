#include "board.hpp"
#include "otto/display.hpp"
#include "otto/lvgl_view.hpp"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <algorithm>
#include <array>

extern "C" void app_main() {
    using namespace otto;
    auto& board = device::board();
    if (!board.initialize()) {
        ESP_LOGW("otto", "Connect a Board implementation for the selected components");
        return;
    }
    lv_init();
    static std::array<std::uint32_t, panelWidth * 24> tile{};
    auto* display = lv_display_create(panelWidth, panelHeight);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_buffers(display, tile.data(), nullptr, sizeof(tile), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_user_data(display, &board);
    lv_display_set_flush_cb(display, [](lv_display_t* d, const lv_area_t* area, std::uint8_t* pixels) {
        auto* src = reinterpret_cast<std::uint32_t*>(pixels);
        auto* cursor = src;
        for (int y = area->y1; y <= area->y2; ++y)
            for (int x = area->x1; x <= area->x2; ++x, ++cursor)
                *cursor = displayPixel(*cursor, x, y);
        auto& target = *static_cast<device::Board*>(lv_display_get_user_data(d));
        target.pixels(area->x1, area->y1, area->x2, area->y2, src);
        lv_display_flush_ready(d);
    });
    static Companion companion;
    static LvglView view(display);
    ports::Interaction interaction(companion, board, board, board);
    auto last = esp_timer_get_time() / 1000;
    bool powered = false, dimmed = false;
    for (;;) {
        auto now = esp_timer_get_time() / 1000;
        auto ms = static_cast<std::uint32_t>(std::min<std::int64_t>(100, now - last));
        last = now;
        if (board.powerRequested() != powered) {
            powered = !powered;
            interaction.power(powered);
        }
        ports::Touch touch;
        for (int count = 0; count < 32 && board.poll(touch); ++count)
            interaction.touch(touch);
        lv_tick_inc(ms);
        companion.advance(ms);
        interaction.advance(now);
        if (view.present(interaction.scene(), interaction.feedback()))
            lv_refr_now(display);
        if (companion.dimmed() != dimmed) {
            dimmed = companion.dimmed();
            board.setDimmed(dimmed);
        }
        vTaskDelay(std::max<TickType_t>(1, pdMS_TO_TICKS(16)));
    }
}
