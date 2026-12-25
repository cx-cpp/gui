#pragma once
#include <optional>
#include <string>

#include "cx/gui/ui.hpp"

namespace cx::gui {

class Part : public Node {
public:
    enum class Kind { Plain, Text, Bar };

    explicit Part(const char* name, bool shade = false, Kind kind = Kind::Plain);

    const char* type() const override;
    bool shades() const override;
    std::optional<Color> background(const TextStyle& style) const override;
    void paint(DrawList& list, const TextStyle& style) const override;
    void drawShape(DrawList& list, const TextStyle& style, const Rect& in) const;

    float outerWidth(float content, float parent = -1) const;
    float outerHeight(float content, float parent = -1) const;
    float textWidth(const TextStyle& style) const;
    float textHeight(const TextStyle& style) const;
    Edges margins() const;
    Rect inner() const;
    bool shown() const { return !layout.hidden; }
    void at(float x, float y, float width, float height) { rect = Rect{x, y, width, height}; }

    std::string text;
    mutable std::optional<Color> fill;

private:
    bool shade_;
    Kind kind_;
};

ImagePtr shapeIcon(MarkShape shape, float width, float height, float stroke, Color color);

class ScrollBar {
public:
    ScrollBar();
    ScrollBar(const ScrollBar&) = delete;
    ScrollBar& operator=(const ScrollBar&) = delete;

    Node& node() { return track_; }
    void prepare(const TextStyle& style);
    bool shown() const { return track_.shown(); }
    float width() const;
    float space() const;
    Edges margins() const { return track_.margins(); }
    Rect thumbOf(const Rect& track, float view, float content, float offset) const;
    void place(const Rect& track, float view, float content, float offset);
    void draw(DrawList& list, const TextStyle& style, bool colored_track) const;
    const Rect& track() const { return track_.rect; }

private:
    Part track_;
    Part thumb_;
};

}  // namespace cx::gui
