#include "cx/gui/app.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <chrono>
#include <cmath>

#include "cx/gui/ui.hpp"
#include "style.hpp"

namespace cx::gui {

namespace {

constexpr int kCascade = 32;

double now() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

}  // namespace

struct App::Entry {
    std::unique_ptr<Window> window;
    std::unique_ptr<Renderer> renderer;
    std::unique_ptr<Ui> ui;
    Entry* parent = nullptr;
    bool modal = false;
    bool started = false;
    bool got_events = false;
    bool left = false;
};

App::App() = default;

App::~App() {
    while (!entries_.empty())
        for (std::size_t i = entries_.size(); i-- > 0;) {
            Entry* entry = entries_[i].get();
            bool has_child = false;
            for (const auto& other : entries_) has_child = has_child || other->parent == entry;
            if (!has_child) entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
        }
}

Ui& App::open(const std::string& title, int width, int height, const WindowOptions& options) {
    auto entry = std::make_unique<Entry>();
    for (const auto& other : entries_)
        if (other->ui.get() == options.parent) entry->parent = other.get();
    entry->modal = entry->parent && options.modal;
    int x = SDL_WINDOWPOS_UNDEFINED;
    int y = SDL_WINDOWPOS_UNDEFINED;
    int px = 0;
    int py = 0;
    if (entry->parent && entry->parent->window->position(px, py)) {
        Size size = entry->parent->window->size();
        x = px + (size.width - width) / 2;
        y = py + (size.height - height) / 2;
    } else if (!entry->parent) {
        for (std::size_t i = entries_.size(); i-- > 0;)
            if (!entries_[i]->ui->closed_ && !entries_[i]->parent && entries_[i]->window->position(px, py)) {
                x = px + kCascade;
                y = py + kCascade;
                break;
            }
    }
    entry->window = std::unique_ptr<Window>(new Window(title.c_str(), width, height, options, x, y));
    entry->renderer = std::make_unique<Renderer>(*entry->window);
    entry->ui = std::make_unique<Ui>(*entry->window, *entry->renderer);
    entry->ui->app_ = this;
    entry->ui->open_title_ = title;
    entry->ui->open_width_ = width;
    entry->ui->open_height_ = height;
    entry->ui->open_options_ = options;
    if (!entries_.empty()) entry->ui->fonts_ = entries_.front()->ui->fonts_;
    if (!entry->window->ok() || !entry->renderer->ok()) {
        error_ = entry->window->ok() ? entry->renderer->error() : entry->window->error();
        entry->ui->closed_ = true;
        entry->ui->close_told_ = true;
    }
    Ui& ui = *entry->ui;
    entries_.push_back(std::move(entry));
    return ui;
}

Ui& App::open(const std::string& title, int width, int height, std::function<void(Ui&)> build) { return open(title, width, height, WindowOptions{}, std::move(build)); }

Ui& App::open(const std::string& title, int width, int height, const WindowOptions& options, std::function<void(Ui&)> build) {
    Ui& ui = open(title, width, height, options);
    ui.open_build_ = build;
    if (build) build(ui);
    return ui;
}

void App::quit() { quit_ = true; }

std::size_t App::windows() const {
    std::size_t count = 0;
    for (const auto& entry : entries_) count += entry->ui->closed_ ? 0 : 1;
    return count;
}

const std::string& App::error() const { return error_; }

App::Entry* App::find(unsigned window) const {
    for (const auto& entry : entries_)
        if (window && entry->window->id() == window) return entry.get();
    return nullptr;
}

bool App::blocked(const Entry& entry) const {
    for (const auto& other : entries_)
        if (other->parent == &entry && other->modal && !other->ui->closed_) return true;
    return false;
}

void App::update(Entry& entry) {
    if (entry.ui->closed_) return;
    if (!entry.started) {
        entry.started = true;
        entry.ui->start();
        return;
    }
    entry.ui->tick();
}

void App::sweep() {
    for (bool again = true; again;) {
        again = false;
        bool quitting = quit_;
        bool user = system_quit_;
        quit_ = false;
        system_quit_ = false;
        for (std::size_t i = 0, count = entries_.size(); i < count; ++i) {
            Entry& entry = *entries_[i];
            if (entry.ui->closed_) continue;
            if (entry.parent && entry.parent->ui->closed_)
                entry.ui->closed_ = true;
            else if (quitting)
                entry.ui->requestClose(user);
        }
        for (std::size_t i = entries_.size(); i-- > 0;) {
            Entry& entry = *entries_[i];
            if (entry.ui->closed_ && !entry.ui->close_told_) {
                entry.ui->tellClosed();
                again = true;
                break;
            }
        }
        again = again || quit_;
    }
    for (bool again = true; again;) {
        again = false;
        for (std::size_t i = entries_.size(); i-- > 0;) {
            Entry* entry = entries_[i].get();
            if (!entry->ui->closed_) continue;
            bool has_child = false;
            for (const auto& other : entries_) has_child = has_child || other->parent == entry;
            if (has_child) continue;
            entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
            again = true;
        }
    }
}

void App::run() {
    if (running_) return;
    running_ = true;
    bool waiting = false;
    Window::watchLive([this, &waiting](unsigned window) {
        if (!waiting) return;
        if (Entry* entry = find(window)) entry->ui->dirty_ = true;
        for (std::size_t i = 0; i < entries_.size(); ++i)
            if (entries_[i]->started) update(*entries_[i]);
    });
    Window::Routed routed;
    while (true) {
        sweep();
        if (entries_.empty()) break;
        for (std::size_t i = 0; i < entries_.size(); ++i) {
            Entry& entry = *entries_[i];
            if (!entry.started) update(entry);
            bool block = blocked(entry);
            if (block && !entry.left) {
                Event leave;
                leave.type = EventType::MouseLeave;
                entry.ui->handle(leave);
            }
            entry.left = block;
        }
        sweep();
        if (entries_.empty()) break;
        double wait = -1;
        for (const auto& entry : entries_) {
            if (entry->ui->closed_) continue;
            double left = entry->ui->waitTime();
            if (left >= 0) wait = wait < 0 ? left : std::min(wait, left);
        }
        waiting = true;
        bool got = Window::waitAny(routed, wait < 0 ? -1 : static_cast<int>(std::ceil(wait)));
        waiting = false;
        if (!got && wait < 0) break;
        for (; got; got = Window::waitAny(routed, 0)) {
            if (routed.quit) {
                quit_ = true;
                system_quit_ = true;
                continue;
            }
            Entry* entry = find(routed.window);
            if (!entry) {
                if (routed.event.type == EventType::Expose)
                    for (const auto& other : entries_) other->ui->dirty_ = true;
                continue;
            }
            if (entry->ui->closed_) continue;
            if (!entry->started) update(*entry);
            EventType type = routed.event.type;
            if (blocked(*entry) && type != EventType::Close && type != EventType::Resize && type != EventType::Expose) {
                if (type == EventType::MouseDown)
                    for (const auto& other : entries_)
                        if (other->parent == entry && other->modal && !other->ui->closed_) other->window->raise();
                continue;
            }
            if (type == EventType::MouseMove) entry->window->applyCursor();
            entry->ui->handle(routed.event);
            entry->got_events = true;
        }
        double end = now() + kAimDelayMs;
        for (const auto& entry : entries_)
            if (entry->got_events) {
                entry->got_events = false;
                entry->ui->aim_end_ = end;
            }
        sweep();
        for (std::size_t i = 0; i < entries_.size(); ++i) update(*entries_[i]);
    }
    Window::watchLive(nullptr);
    quit_ = false;
    running_ = false;
}

}  // namespace cx::gui
