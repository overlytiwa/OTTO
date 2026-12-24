#include "board.hpp"
#include <cstdio>

int main() {
    using namespace otto::ports;
    auto& board = otto::device::board();
    Touch input{};
    PcmView audio{};
    Answer answer{};
    // The unconfigured port must never start a device or leak an uninitialized event.
    if (board.initialize() || board.powerRequested() || board.active() ||
        board.status() != Connectivity::Offline || board.poll(input) ||
        board.poll(1, audio) != Result::Error || board.poll(1, answer) != Result::Error)
        return 1;
    std::puts("Board touch, capture and answer overloads dispatch safely on the host.");
}
