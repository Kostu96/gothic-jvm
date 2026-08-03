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
    enum class State { Runnable, Sleeping, Blocked, Terminated };

    explicit Thread(uint32_t id) : id_(id) {}

    uint32_t id() const noexcept { return id_; }
    State state() const noexcept { return state_; }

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
    uint32_t id_;
    State state_ = State::Runnable;
    std::vector<Frame> frames_;
    Object* pending_exception_ = nullptr;
};
