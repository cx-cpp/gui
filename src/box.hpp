#pragma once
#include <vector>

#include "cx/gui/ui.hpp"

namespace cx::gui {

using namespace detail;

class Box : public Node {
public:
    Box(const char* type, bool row) : type_(type), row_(row) {}

    const char* type() const override { return type_; }
    bool stretches() const override { return true; }
    void measure(const TextStyle& style) override;
    float heightFor(float width) override;
    float narrowWidth(bool broken) const override;
    void place(float x, float y) override;
    void paint(DrawList& list, const TextStyle& style) const override;
    Node* hit(float x, float y) override;

private:
    enum class Fit { Natural, Words, Letters };

    struct Item {
        Node* node = nullptr;
        float base = 0;
        float low = 0;
        float broken = 0;
        float high = 0;
        float main = 0;
        float cross = 0;
        float margin_main = 0;
        float margin_cross = 0;
        float main_pos = 0;
        float cross_pos = 0;
    };

    struct Result {
        float width = 0;
        float height = 0;
        std::vector<Item> items;
    };

    Result flex(float width, float height, Fit fit = Fit::Natural) const;
    static float widthOf(const Node& node, Fit fit);
    void placeAbsolute(Node& child) const;

    const char* type_;
    bool row_;
};

}  // namespace cx::gui
