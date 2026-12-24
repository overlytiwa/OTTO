#pragma once
#include "otto/face.hpp"
#include "otto/interaction.hpp"
#include <string_view>
namespace otto {
bool answerCharacter(char);
void drawText(Grid&, std::string_view, int x, int y, float gain);
void drawInformation(Grid&, const ports::Feedback&, float brightness);
} // namespace otto
