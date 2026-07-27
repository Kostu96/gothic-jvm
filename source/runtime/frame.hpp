#pragma once
#include "runtime/value.hpp"

#include <cstddef>
#include <vector>

class Class;
struct Method;

class Frame {
public:
    explicit Frame(const Method& method);

    Frame(Frame&&) = default;

    Class& owner() const noexcept;
    const Method& method() const noexcept { return method_; }

    std::vector<Value>& locals() noexcept { return locals_; }
    const std::vector<Value>& locals() const noexcept { return locals_; }

    std::vector<Value>& operand_stack() noexcept { return operand_stack_; }
    const std::vector<Value>& operand_stack() const noexcept { return operand_stack_; }

    size_t pc() const noexcept { return pc_; }
    void set_pc(size_t pc) noexcept { pc_ = pc; }
    void branch(size_t offset) noexcept { pc_ += offset; }
    void rewind_pc() noexcept { pc_ = last_pc_; }

    void record_last_pc() noexcept { last_pc_ = pc_; }
    size_t last_pc() const noexcept { return last_pc_; }

    std::uint8_t pop_code_u8();
    std::uint16_t pop_code_u16();
    std::int32_t pop_code_i32();

    int32_t get_local_int32(uint16_t index) const;
    Object* get_local_reference(uint16_t index) const;
    void set_local_int32(uint16_t index, int32_t value);

    void push_stack(Value value) { operand_stack_.push_back(value); }
    Value pop_stack();
    int32_t pop_stack_int32();
    int64_t pop_stack_int64();
    float pop_stack_float();
    double pop_stack_double();
    Object* pop_stack_reference();
    Value peek_stack(uint16_t index = 0) const;
    Object* peek_stack_reference(uint16_t index = 0) const;

    Frame(const Frame&) = delete;
    Frame& operator=(const Frame&) = delete;
private:
    const Method& method_;
    std::vector<Value> locals_;
    std::vector<Value> operand_stack_;
    size_t pc_ = 0;
    size_t last_pc_ = 0;
};
