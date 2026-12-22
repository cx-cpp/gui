#pragma once
#include <string>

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
inline constexpr Color kPanel{34, 37, 44, 255};
inline constexpr Color kBorder{70, 75, 85, 255};
inline constexpr Color kSelection{48, 78, 145, 255};

inline bool hasFont(const TextStyle& s) { return s.font && s.font->ok(); }

inline float textWidth(const TextStyle& s, const std::string& text) { return hasFont(s) ? s.font->measure(text, s.size) : 0; }

inline float textHeight(const TextStyle& s) { return hasFont(s) ? s.font->lineHeight(s.size) : 0; }

}  // namespace cx::gui
