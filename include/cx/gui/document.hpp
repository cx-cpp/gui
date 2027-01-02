#pragma once
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace cx::gui {

namespace detail {
struct DocState;
}  // namespace detail

struct ColorRange {
    int start = 0;
    int end = 0;
    std::string name;
};

class Document {
public:
    Document();
    ~Document();
    Document(const Document&) = delete;
    Document& operator=(const Document&) = delete;
    Document(Document&& other) noexcept;
    Document& operator=(Document&& other) noexcept;

    const std::string& text() const;
    void setText(std::string text);
    int lineCount() const;
    std::string_view line(int index) const;
    int version() const;
    void setSaved();
    bool getModified() const;
    void onChange(std::function<void()> function);
    void setColors(int line, std::vector<ColorRange> ranges);

private:
    friend struct detail::DocState;
    std::shared_ptr<detail::DocState> state_;
};

}  // namespace cx::gui
