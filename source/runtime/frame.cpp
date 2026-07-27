#include "runtime/frame.hpp"

#include "runtime/class.hpp"

#include <format>

Frame::Frame(const Method& method) :
    method_(method),
    locals_(method.max_locals)
{
    operand_stack_.reserve(method.max_stack);
}

Class& Frame::owner() const noexcept {
    return method_.owner;
}

std::uint8_t Frame::pop_code_u8() {
    return std::to_integer<uint8_t>(method_.code[pc_++]);
}

std::uint16_t Frame::pop_code_u16() {
    const auto high = std::to_integer<std::uint16_t>(method_.code[pc_++]);
    const auto low = std::to_integer<std::uint16_t>(method_.code[pc_++]);
    return (high << 8) | low;
}

std::int32_t Frame::pop_code_i32() {
    const auto b1 = std::to_integer<std::int32_t>(method_.code[pc_++]);
    const auto b2 = std::to_integer<std::int32_t>(method_.code[pc_++]);
    const auto b3 = std::to_integer<std::int32_t>(method_.code[pc_++]);
    const auto b4 = std::to_integer<std::int32_t>(method_.code[pc_++]);
    return (b1 << 24) | (b2 << 16) | (b3 << 8) | b4;
}

int32_t Frame::get_local_int32(uint16_t index) const {
    if (index >= locals_.size()) {
        throw std::runtime_error(std::format("Frame: local variable index {} out of bounds (max {})", index, locals_.size() - 1));
    }

    Value value = locals_[index];
    if (!std::holds_alternative<int32_t>(value)) {
        throw std::runtime_error(std::format("Frame: local variable at index {} is not an int32_t", index));
    }

    return std::get<int32_t>(value);
}

Object* Frame::get_local_reference(uint16_t index) const {
    if (index >= locals_.size()) {
        throw std::runtime_error(std::format("Frame: local variable index {} out of bounds (max {})", index, locals_.size() - 1));
    }

    Value value = locals_[index];
    if (!std::holds_alternative<Object*>(value)) {
        throw std::runtime_error(std::format("Frame: local variable at index {} is not an Object*", index));
    }

    return std::get<Object*>(value);
}

void Frame::set_local_int32(uint16_t index, int32_t value) {
    if (index >= locals_.size()) {
        throw std::runtime_error(std::format("Frame: local variable index {} out of bounds (max {})", index, locals_.size() - 1));
    }

    if (!std::holds_alternative<int32_t>(locals_[index])) {
        throw std::runtime_error(std::format("Frame: local variable at index {} is not an int32_t", index));
    }

    locals_[index] = value;
}

Value Frame::pop_stack() {
    Value value = operand_stack_.back();
    operand_stack_.pop_back();
    
    return value;
}

int32_t Frame::pop_stack_int32() {
    Value value = pop_stack();
    if (!std::holds_alternative<int32_t>(value)) {
        throw std::runtime_error("Frame: stack value is not an int32_t");
    }

    return std::get<int32_t>(value);
}

int64_t Frame::pop_stack_int64() {
    Value value = pop_stack();
    if (!std::holds_alternative<int64_t>(value)) {
        throw std::runtime_error("Frame: stack value is not an int64_t");
    }

    return std::get<int64_t>(value);
}

float Frame::pop_stack_float() {
    Value value = pop_stack();
    if (!std::holds_alternative<float>(value)) {
        throw std::runtime_error("Frame: stack value is not a float");
    }

    return std::get<float>(value);
}

double Frame::pop_stack_double() {
    Value value = pop_stack();
    if (!std::holds_alternative<double>(value)) {
        throw std::runtime_error("Frame: stack value is not a double");
    }

    return std::get<double>(value);
}

Object* Frame::pop_stack_reference() {
    Value value = pop_stack();
    if (!std::holds_alternative<Object*>(value)) {
        throw std::runtime_error("Frame: stack value is not an Object*");
    }

    return std::get<Object*>(value);
}

Value Frame::peek_stack(uint16_t index) const {
    if (index >= operand_stack_.size()) {
        throw std::runtime_error(std::format("Frame: stack index {} out of bounds (max {})", index, operand_stack_.size() - 1));
    }
    return operand_stack_[operand_stack_.size() - 1 - index];
}

Object* Frame::peek_stack_reference(uint16_t index) const {
    Value value = peek_stack(index);
    if (!std::holds_alternative<Object*>(value)) {
        throw std::runtime_error("Frame: stack value is not an Object*");
    }

    return std::get<Object*>(value);
}
