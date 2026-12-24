#pragma once
#include <string>

#include "color.hpp"
#include "cx/gui/ui.hpp"

namespace cx::gui {

inline constexpr float kPadding = 8;
inline constexpr float kGap = 8;
inline constexpr float kWidgetWidth = 160;
inline constexpr float kWidgetHeight = 28;
inline constexpr float kBoxSize = 20;
inline constexpr float kBoxMargin = 4;
inline constexpr float kBoxGap = 8;
inline constexpr float kTextPadX = 12;
inline constexpr float kTextPadY = 6;
inline constexpr float kMarkSize = 12;
inline constexpr float kDotSize = 10;
inline constexpr float kRingWidth = 2;
inline constexpr float kBarPad = 4;
inline constexpr float kPanelPad = 4;
inline constexpr float kSeparatorHeight = 9;
inline constexpr float kShortcutGap = 32;
inline constexpr float kTitleWidth = 80;
inline constexpr float kCheckIndent = 20;
inline constexpr int kAimDelayMs = 300;

inline constexpr float kScrollBar = 10;
inline constexpr float kScrollThumb = 20;
inline constexpr float kScrollStep = 48;

inline constexpr Color kBackground{11, 12, 15, 255};
inline constexpr Color kIdle{60, 64, 72, 255};
inline constexpr Color kHover{75, 80, 90, 255};
inline constexpr Color kPressed{40, 44, 52, 255};
inline constexpr Color kAccent{91, 140, 255, 255};
inline constexpr Color kText{230, 232, 236, 255};
inline constexpr Color kDim{150, 155, 165, 255};
inline constexpr Color kDisabled{105, 109, 118, 255};
inline constexpr Color kBar{24, 26, 32, 255};
inline constexpr Color kCloseHover{196, 43, 28, 255};
inline constexpr int kTitleIcon = 10;
inline constexpr float kTitleButtonWidth = 46;
inline constexpr float kTitleHeight = 34;
inline constexpr float kSliderWidth = 140;
inline constexpr float kSliderHeight = 6;
inline constexpr float kSliderExtra = 8;
inline constexpr float kArrowSize = 9;
inline constexpr float kSmallCorner = 4;
inline constexpr float kFrameEdge = 5;
inline constexpr float kFrameCorner = 12;
inline constexpr Color kPanel{34, 37, 44, 255};
inline constexpr Color kBorder{70, 75, 85, 255};
inline constexpr Color kSelection{48, 78, 145, 255};

inline bool hasFont(const TextStyle& s) { return s.font && s.font->ok(); }

inline bool hasBold(const TextStyle& s) { return s.bold_font && s.bold_font->ok(); }

inline const Font& face(const TextStyle& s) { return s.bold && hasBold(s) ? *s.bold_font : *s.font; }

inline float textWidth(const TextStyle& s, const std::string& text) { return hasFont(s) ? face(s).measure(text, s.size) : 0; }

inline float textHeight(const TextStyle& s) { return hasFont(s) ? face(s).lineHeight(s.size) : 0; }

inline float lineStep(const TextStyle& s) { return s.line_px > 0 ? s.line_px : textHeight(s) * s.line_scale; }

inline void drawText(DrawList& list, const TextStyle& s, float x, float y, const std::string& text, Color color) {
    list.text(face(s), x, y, text, s.size, color, s.bold && !hasBold(s));
}

inline Color textColor(const TextStyle& s, bool disabled) {
    if (!s.color) return disabled ? kDisabled : kText;
    return disabled && !s.color_state ? fade(*s.color, 0.5f) : *s.color;
}

inline Color dimColor(const TextStyle& s, bool disabled) {
    if (!s.color) return disabled ? kDisabled : kDim;
    return fade(*s.color, disabled ? 0.4f : 0.65f);
}

inline Color accentColor(const TextStyle& s, bool disabled) {
    if (!s.accent) return disabled ? kDisabled : kAccent;
    return disabled ? fade(*s.accent, 0.5f) : *s.accent;
}

inline float alignFactor(TextAlign align) { return align == TextAlign::Left ? 0.f : align == TextAlign::Center ? 0.5f : 1.f; }

}  // namespace cx::gui
