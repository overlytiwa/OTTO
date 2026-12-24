#include "services.hpp"
#include "otto/information.hpp"
#include <algorithm>
#include <array>

namespace desktop {
namespace {
class Json {
  public:
    explicit Json(std::string_view data) : data_(data) {}
    bool consume(char expected) {
        spaces();
        if (data_.empty() || data_.front() != expected)
            return false;
        data_.remove_prefix(1);
        return true;
    }
    bool string(std::string_view& value) {
        if (!consume('"'))
            return false;
        auto end = data_.find('"');
        if (end == data_.npos)
            return false;
        value = data_.substr(0, end);
        for (unsigned char c : value)
            if (c < 32 || c >= 127 || c == '\\')
                return false;
        data_.remove_prefix(end + 1);
        return true;
    }
    bool done() {
        spaces();
        return data_.empty();
    }

  private:
    void spaces() {
        auto first = data_.find_first_not_of(" \n\t\r");
        data_.remove_prefix(first == data_.npos ? data_.size() : first);
    }
    std::string_view data_;
};
} // namespace
bool validEndpoint(std::string_view url) {
    if (url.size() > 255 || url.substr(0, 8) != "https://")
        return false;
    url.remove_prefix(8);
    auto authority = url.substr(0, url.find_first_of("/?"));
    if (authority.empty() || authority.find_first_of("@%") != authority.npos)
        return false;
    bool literal = authority.front() == '[';
    const auto end = literal ? authority.find(']') : authority.find(':');
    if (literal && (end == authority.npos || end <= 1))
        return false;
    auto host = literal ? authority.substr(1, end - 1) : authority.substr(0, end);
    if (host.empty() || host.front() == '.' || host.find("..") != host.npos)
        return false;
    for (char c : host) {
        const bool digit = c >= '0' && c <= '9';
        if (digit || c == '.')
            continue;
        if (literal) {
            if (c != ':' && !(c >= 'a' && c <= 'f') && !(c >= 'A' && c <= 'F'))
                return false;
        } else if (c != '-' && !(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z'))
            return false;
    }
    if (literal && host.find(':') == host.npos)
        return false;
    authority.remove_prefix(host.size() + (literal ? 2 : 0));
    if (!authority.empty()) {
        if (authority.front() != ':' || authority.size() < 2 || authority.size() > 6)
            return false;
        unsigned port = 0;
        for (char c : authority.substr(1)) {
            if (c < '0' || c > '9')
                return false;
            port = port * 10 + (c - '0');
        }
        if (!port || port > 65535)
            return false;
    }
    return std::all_of(url.begin(), url.end(),
                       [](unsigned char c) { return c > 32 && c < 127 && c != '\\' && c != '#'; });
}
bool parseAnswer(std::string_view text, otto::ports::Answer& destination) {
    if (text.size() > 2048)
        return false;
    Json json(text);
    if (!json.consume('{'))
        return false;
    otto::ports::Answer result;
    bool haveLines = false, haveReaction = false;
    do {
        std::string_view key, value;
        if (!json.string(key) || !json.consume(':'))
            return false;
        if (key == "lines" && !haveLines) {
            haveLines = true;
            if (!json.consume('['))
                return false;
            std::size_t row = 0;
            do {
                if (row >= result.lines.size() || !json.string(value) || value.empty() ||
                    value.size() > 16 || value.find_first_not_of(' ') == value.npos)
                    return false;
                for (std::size_t i = 0; i < value.size(); ++i) {
                    char c = value[i];
                    if (c >= 'a' && c <= 'z')
                        c = char(c - 'a' + 'A');
                    if (!otto::answerCharacter(c))
                        return false;
                    result.lines[row][i] = c;
                }
                ++row;
            } while (json.consume(','));
            if (!json.consume(']'))
                return false;
        } else if (key == "reaction" && !haveReaction) {
            haveReaction = true;
            if (!json.string(value))
                return false;
            constexpr std::array<std::string_view, 13> moods = {
                "neutral", "happy",   "curious", "surprised", "confused",     "amused", "embarrassed",
                "sad",     "focused", "sleepy",  "annoyed",   "affectionate", "excited"};
            auto it = std::find(moods.begin(), moods.end(), value);
            if (it == moods.end())
                return false;
            result.reaction = static_cast<otto::Expression>(it - moods.begin());
        } else
            return false;
    } while (json.consume(','));
    if (!haveLines || !json.consume('}') || !json.done())
        return false;
    destination = result;
    return true;
}
} // namespace desktop
