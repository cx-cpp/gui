#include "cx/gui/app.hpp"

#include <SDL3/SDL.h>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>

#include "cx/gui/ui.hpp"
#include "style.hpp"

namespace cx::gui {

namespace {

constexpr int kCascade = 32;

double now() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

std::string programName() {
#ifdef _WIN32
    wchar_t path[1024];
    DWORD size = GetModuleFileNameW(nullptr, path, 1024);
    if (size == 0 || size >= 1024) return {};
    std::filesystem::path exe(std::wstring(path, size));
#else
    std::error_code error;
    std::filesystem::path exe = std::filesystem::read_symlink("/proc/self/exe", error);
    if (error) return {};
#endif
    std::u8string name = exe.stem().u8string();
    return std::string(name.begin(), name.end());
}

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

App::App(std::string title, int width, int height) : title_(std::move(title)), width_(width), height_(height) {}

void App::applyStyle(Ui& ui) {
    if (style_path_.empty()) return;
    if (style_watch_)
        ui.watchStyle(style_path_);
    else
        ui.loadStyle(style_path_);
}

bool App::useStyle(const std::string& path, bool watch) {
    style_path_ = path;
    style_watch_ = watch;
    style_error_.clear();
    bool ok = true;
    for (const auto& entry : entries_)
        if (!entry->ui->closed_) {
            applyStyle(*entry->ui);
            ok = ok && entry->ui->styleError().empty();
        }
    return ok;
}

bool App::loadStyle(const std::string& path) { return useStyle(path, false); }

bool App::watchStyle(const std::string& path) { return useStyle(path, true); }

const std::string& App::styleError() const {
    for (const auto& entry : entries_)
        if (!entry->ui->closed_ && !style_path_.empty()) {
            style_error_ = entry->ui->styleError();
            break;
        }
    return style_error_;
}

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
    bool owned = entry->parent != nullptr;
    entries_.push_back(std::move(entry));
    if (!ui.closed_) applyStyle(ui);
    if (!ui.closed_ && !owned) {
        std::vector<std::shared_ptr<const Component>> parts = components_;
        for (const auto& part : parts) part->attach(ui);
    }
    return ui;
}

Ui& App::open(const std::string& title, int width, int height, std::function<void(Ui&)> build) { return open(title, width, height, WindowOptions{}, std::move(build)); }

Ui& App::open(const std::string& title, int width, int height, const WindowOptions& options, std::function<void(Ui&)> build) {
    Ui& ui = open(title, width, height, options);
    ui.open_build_ = build;
    if (build) build(ui);
    return ui;
}

void App::add(const Component& component) {
    auto part = std::make_shared<const Component>(component);
    components_.push_back(part);
    std::vector<Ui*> open;
    for (const auto& entry : entries_)
        if (!entry->ui->closed_ && !entry->parent) open.push_back(entry->ui.get());
    for (Ui* ui : open) part->attach(*ui);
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
    if (entries_.empty()) open(title_.empty() ? programName() : title_, width_, height_);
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
