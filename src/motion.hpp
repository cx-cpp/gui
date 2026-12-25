#pragma once
#include <optional>
#include <string>
#include <vector>

#include "cx/gui/ui.hpp"

namespace cx::gui {

using namespace detail;

struct MotionValue {
    float v[4] = {0, 0, 0, 0};
    int unit = -1;

    bool operator==(const MotionValue&) const = default;
};

namespace detail {

class Motion {
public:
    MotionValue glide(int slot, const MotionValue& target, const std::vector<Transition>& transitions, Animation& clock);

private:
    struct Track {
        bool known = false;
        MotionValue from;
        MotionValue to;
        MotionValue shown;
        double start = 0;
        Transition rule;
    };

    std::vector<Track> tracks_;
};

}  // namespace detail

bool animatable(const std::string& property);
void glideLayout(Node& node, Animation& clock);
std::optional<Color> glideBackground(const Node& node, std::optional<Color> color, Animation& clock);
Color glideText(const Node& node, Color color, Animation& clock);
Color glideBorder(const Node& node, int side, Color color, Animation& clock);

}  // namespace cx::gui
