#pragma once
#include "services.hpp"
#include "otto/interaction.hpp"
#include "otto/lvgl_view.hpp"
#include <SDL.h>
#include <string>

namespace desktop {
class Panel {
  public:
    ~Panel();
    void toggle();
    bool event(const SDL_Event&, otto::Companion&, otto::ports::Interaction&, Client&, Network&,
               otto::LvglView&, std::uint64_t now);
    void paint(const otto::Companion&, const otto::ports::Interaction&, const Client&, const Network&);
    float speed() const { return speed_; }
    Uint32 windowId() const { return open_ ? SDL_GetWindowID(window_) : 0; }
    int battery() const { return battery_; }

  private:
    void hide();
    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    std::string endpoint_, notice_;
    bool open_ = false, editing_ = false;
    unsigned pose_ = 0, activity_ = 1;
    int battery_ = 100;
    float brightness_ = 1, speed_ = 1;
};
} // namespace desktop
