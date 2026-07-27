#pragma once
#include "runtime/frame.hpp"

#include <optional>
#include <span>
#include <string>
#include <string_view>

class ClassLoader;
class VM;

class Thread {
public:
    Thread() = default;

    Frame& current_frame() noexcept { return frames_.back(); }
    void push_frame(const Method& method, std::span<const Value> args);
    void pop_frame() noexcept { frames_.pop_back(); }
    std::span<const Frame> frames() const noexcept { return frames_; }

    bool is_terminated() const noexcept { return frames_.empty(); }

    void throw_exception(VM& vm, std::string_view exception_class_name, std::optional<std::string> message = std::nullopt);
    void set_pending_exception(Object* e) noexcept { pending_exception_ = e; }
    bool has_pending_exception() const noexcept { return pending_exception_ != nullptr; }
    bool dispatch_pending_exception(ClassLoader& class_loader);
private:
    std::vector<Frame> frames_;
    Object* pending_exception_ = nullptr;
};
