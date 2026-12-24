#pragma once
#include "otto/information.hpp"
#include <lvgl.h>
namespace otto {
// Construct after LVGL display creation and destroy before deleting that display.
class LvglView {
  public:
    explicit LvglView(lv_display_t*, Appearance appearance = {});
    ~LvglView();
    LvglView(const LvglView&) = delete;
    LvglView& operator=(const LvglView&) = delete;
    bool present(const Scene&, const ports::Feedback& = {});
    void setBrightness(float);

  private:
    static void draw(lv_event_t*);
    lv_obj_t* screen_;
    Appearance appearance_;
    Grid raw_{};
    Grid::Cells blur_{};
    alignas(4) Grid::Cells light_{};
    lv_image_dsc_t bitmap_{};
    bool first_ = true;
};
} // namespace otto
