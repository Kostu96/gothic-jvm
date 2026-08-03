#include "runtime/interpreter.hpp"

#include "runtime/class.hpp"
#include "runtime/frame.hpp"
#include "runtime/heap.hpp"
#include "runtime/object.hpp"
#include "runtime/opcodes.hpp"
#include "runtime/vm.hpp"

#include <algorithm>
#include <format>
#include <print>
#include <stdexcept>
#include <string_view>

namespace {

PrimitiveArrayData::ElementType primitive_array_element_type(std::string_view primitive_name) {
    using enum PrimitiveArrayData::ElementType;
    if (primitive_name == "boolean") return Boolean;
    if (primitive_name == "char")    return Char;
    if (primitive_name == "float")   return Float;
    if (primitive_name == "double")  return Double;
    if (primitive_name == "byte")    return Byte;
    if (primitive_name == "short")   return Short;
    if (primitive_name == "int")     return Int;
    if (primitive_name == "long")    return Long;
    throw std::runtime_error(
        "multianewarray: unsupported primitive component '" + std::string(primitive_name) + "'");
}

}

// TODO(Kostu): move this to utils
//template<class... Ts> struct overloaded : Ts... { using Ts::operator()...; };
//template<class... Ts> overloaded(Ts...) -> overloaded<Ts...>;

void Interpreter::run(Thread& thread, size_t num_instructions) {
    while (num_instructions-- > 0 && !thread.is_terminated()) {
        auto& frame = thread.current_frame();
        frame.record_last_pc();

        const auto opcode = frame.pop_code_u8();
        switch (opcode) {
        case op_nop: break;
        case op_aconst_null: {
            frame.push_stack(static_cast<Object*>(nullptr));
        } break;
        case op_iconst_m1: {
            frame.push_stack(static_cast<int32_t>(-1));
        } break;
        case op_iconst_0: {
            frame.push_stack(static_cast<int32_t>(0));
        } break;
        case op_iconst_1: {
            frame.push_stack(static_cast<int32_t>(1));
        } break;
        case op_iconst_2: {
            frame.push_stack(static_cast<int32_t>(2));
        } break;
        case op_iconst_3: {
            frame.push_stack(static_cast<int32_t>(3));
        } break;
        case op_iconst_4: {
            frame.push_stack(static_cast<int32_t>(4));
        } break;
        case op_iconst_5: {
            frame.push_stack(static_cast<int32_t>(5));
        } break;
        case op_lconst_0: {
            frame.push_stack(static_cast<int64_t>(0));
        } break;
        case op_lconst_1: {
            frame.push_stack(static_cast<int64_t>(1));
        } break;
        case op_fconst_0: {
            frame.push_stack(static_cast<float>(0.0));
        } break;
        case op_fconst_1: {
            frame.push_stack(static_cast<float>(1.0));
        } break;
        case op_fconst_2: {
            frame.push_stack(static_cast<float>(2.0));
        } break;
        case op_dconst_0: {
            frame.push_stack(static_cast<double>(0.0));
        } break;
        case op_dconst_1: {
            frame.push_stack(static_cast<double>(1.0));
        } break;
        case op_bipush: {
            auto value = frame.pop_code_u8();
            frame.push_stack(static_cast<int32_t>(value));
        } break;
        case op_sipush: {
            auto value = frame.pop_code_u16();
            frame.push_stack(static_cast<int32_t>(value));
        } break;
        case op_ldc: {
            const auto index = frame.pop_code_u8();
            const auto value = frame.owner().resolve_constant(index, vm_.class_loader(), vm_.heap());
            frame.push_stack(value);
        } break;
        case op_ldc_w: {
            const auto index = frame.pop_code_u16();
            const auto value = frame.owner().resolve_constant(index, vm_.class_loader(), vm_.heap());
            frame.push_stack(value);
        } break;
        case op_ldc2_w: {
            const auto index = frame.pop_code_u16();
            const auto value = frame.owner().resolve_constant(index, vm_.class_loader(), vm_.heap());
            frame.push_stack(value);
        } break;
        case op_iload: {
            auto index = frame.pop_code_u8();
            auto value = frame.get_local_int32(index);
            frame.push_stack(value);
        } break;

        case op_aload: {
            auto index = frame.pop_code_u8();
            auto value = frame.get_local_reference(index);
            frame.push_stack(value);
        } break;
        case op_iload_0: {
            if (0 >= frame.locals().size()) {
                throw std::runtime_error(std::format("iload_0: local variable index 0 out of bounds (max {})", frame.locals().size() - 1));
            }
            auto value = std::get_if<int32_t>(&frame.locals()[0]);
            if (!value) {
                throw std::runtime_error(std::format("iload_0: local variable at index 0 is not an int32_t"));
            }
            frame.push_stack(*value);
        } break;
        case op_iload_1: {
            if (1 >= frame.locals().size()) {
                throw std::runtime_error(std::format("iload_1: local variable index 1 out of bounds (max {})", frame.locals().size() - 1));
            }
            auto value = std::get_if<int32_t>(&frame.locals()[1]);
            if (!value) {
                throw std::runtime_error(std::format("iload_1: local variable at index 1 is not an int32_t"));
            }
            frame.push_stack(*value);
        } break;
        case op_iload_2: {
            if (2 >= frame.locals().size()) {
                throw std::runtime_error(std::format("iload_2: local variable index 2 out of bounds (max {})", frame.locals().size() - 1));
            }
            auto value = std::get_if<int32_t>(&frame.locals()[2]);
            if (!value) {
                throw std::runtime_error(std::format("iload_2: local variable at index 2 is not an int32_t"));
            }
            frame.push_stack(*value);
        } break;
        case op_iload_3: {
            if (3 >= frame.locals().size()) {
                throw std::runtime_error(std::format("iload_3: local variable index 3 out of bounds (max {})", frame.locals().size() - 1));
            }
            auto value = std::get_if<int32_t>(&frame.locals()[3]);
            if (!value) {
                throw std::runtime_error(std::format("iload_3: local variable at index 3 is not an int32_t"));
            }
            frame.push_stack(*value);
        } break;
        case op_lload_0: {
            if (0 >= frame.locals().size()) {
                throw std::runtime_error(std::format("lload_0: local variable index 0 out of bounds (max {})", frame.locals().size() - 1));
            }
            auto value = std::get_if<int64_t>(&frame.locals()[0]);
            if (!value) {
                throw std::runtime_error(std::format("lload_0: local variable at index 0 is not an int64_t"));
            }
            frame.push_stack(*value);
        } break;
        case op_lload_1: {
            if (1 >= frame.locals().size()) {
                throw std::runtime_error(std::format("lload_1: local variable index 1 out of bounds (max {})", frame.locals().size() - 1));
            }
            auto value = std::get_if<int64_t>(&frame.locals()[1]);
            if (!value) {
                throw std::runtime_error(std::format("lload_1: local variable at index 1 is not an int64_t"));
            }
            frame.push_stack(*value);
        } break;
        case op_lload_2: {
            if (2 >= frame.locals().size()) {
                throw std::runtime_error(std::format("lload_2: local variable index 2 out of bounds (max {})", frame.locals().size() - 1));
            }
            auto value = std::get_if<int64_t>(&frame.locals()[2]);
            if (!value) {
                throw std::runtime_error(std::format("lload_2: local variable at index 2 is not an int64_t"));
            }
            frame.push_stack(*value);
        } break;
        case op_lload_3: {
            if (3 >= frame.locals().size()) {
                throw std::runtime_error(std::format("lload_3: local variable index 3 out of bounds (max {})", frame.locals().size() - 1));
            }
            auto value = std::get_if<int64_t>(&frame.locals()[3]);
            if (!value) {
                throw std::runtime_error(std::format("lload_3: local variable at index 3 is not an int64_t"));
            }
            frame.push_stack(*value);
        } break;

        case op_aload_0: {
            if (0 >= frame.locals().size()) {
                throw std::runtime_error(std::format("aload_0: local variable index 0 out of bounds (max {})", frame.locals().size() - 1));
            }
            auto value = std::get_if<Object*>(&frame.locals()[0]);
            if (!value) {
                throw std::runtime_error(std::format("aload_0: local variable at index 0 is not an Object*"));
            }
            frame.push_stack(*value);
        } break;
        case op_aload_1: {
            if (1 >= frame.locals().size()) {
                throw std::runtime_error(std::format("aload_1: local variable index 1 out of bounds (max {})", frame.locals().size() - 1));
            }
            auto value = std::get_if<Object*>(&frame.locals()[1]);
            if (!value) {
                throw std::runtime_error(std::format("aload_1: local variable at index 1 is not an Object*"));
            }
            frame.push_stack(*value);
        } break;
        case op_aload_2: {
            if (2 >= frame.locals().size()) {
                throw std::runtime_error(std::format("aload_2: local variable index 2 out of bounds (max {})", frame.locals().size() - 1));
            }
            auto value = std::get_if<Object*>(&frame.locals()[2]);
            if (!value) {
                throw std::runtime_error(std::format("aload_2: local variable at index 2 is not an Object*"));
            }
            frame.push_stack(*value);
        } break;
        case op_aload_3: {
            if (3 >= frame.locals().size()) {
                throw std::runtime_error(std::format("aload_3: local variable index 3 out of bounds (max {})", frame.locals().size() - 1));
            }
            auto value = std::get_if<Object*>(&frame.locals()[3]);
            if (!value) {
                throw std::runtime_error(std::format("aload_3: local variable at index 3 is not an Object*"));
            }
            frame.push_stack(*value);
        } break;
        case op_iaload: {
            auto index = frame.pop_stack_int32();

            auto reference = frame.pop_stack_reference();
            if (reference == nullptr) {
                auto message = std::format("iaload: null reference for index {}", index);
                thread.throw_exception(vm_, "java/lang/NullPointerException", message);
                break;
            }

            auto& array = reference->as_primitive_array();
            if (array.element_type != PrimitiveArrayData::ElementType::Int) {
                throw std::runtime_error("iaload: array is not of type int");
            }

            frame.push_stack(array.get(index));
        } break;

        case op_aaload: {
            auto index = frame.pop_stack_int32();

            auto reference = frame.pop_stack_reference();
            if (reference == nullptr) {
                auto message = std::format("aaload: null reference for index {}", index);
                thread.throw_exception(vm_, "java/lang/NullPointerException", message);
                break;
            }

            auto& array = reference->as_instance_array();

            frame.push_stack(array.elements[index]);
        } break;
        case op_baload: {
            auto index = frame.pop_stack_int32();
            auto reference = frame.pop_stack_reference();

            if (reference == nullptr) {
                auto message = std::format("baload: null reference for index {}", index);
                thread.throw_exception(vm_, "java/lang/NullPointerException", message);
                break;
            }

            auto& array = reference->as_primitive_array();
            if (array.element_type != PrimitiveArrayData::ElementType::Byte && array.element_type != PrimitiveArrayData::ElementType::Boolean) {
                throw std::runtime_error("baload: array is not of type byte or boolean");
            }

            frame.push_stack(array.get(index));
        } break;
        case op_caload: {
            auto index = frame.pop_stack_int32();
            auto reference = frame.pop_stack_reference();

            if (reference == nullptr) {
                auto message = std::format("caload: null reference for index {}", index);
                thread.throw_exception(vm_, "java/lang/NullPointerException", message);
                break;
            }

            auto& array = reference->as_primitive_array();
            if (array.element_type != PrimitiveArrayData::ElementType::Char) {
                throw std::runtime_error("caload: array is not of type char");
            }

            frame.push_stack(array.get(index));
        } break;
        case op_saload: {
            auto index = frame.pop_stack_int32();
            auto reference = frame.pop_stack_reference();

            if (reference == nullptr) {
                auto message = std::format("saload: null reference for index {}", index);
                thread.throw_exception(vm_, "java/lang/NullPointerException", message);
                break;
            }

            auto& array = reference->as_primitive_array();
            if (array.element_type != PrimitiveArrayData::ElementType::Short) {
                throw std::runtime_error("saload: array is not of type short");
            }

            frame.push_stack(array.get(index));
        } break;
        case op_istore: {
            auto index = frame.pop_code_u8();
            frame.locals()[index] = frame.pop_stack_int32();
        } break;
        case op_lstore: {
            auto index = frame.pop_code_u8();
            frame.locals()[index] = frame.pop_stack_int64();
        } break;

        case op_astore: {
            auto index = frame.pop_code_u8();
            frame.locals()[index] = frame.pop_stack_reference();
        } break;
        case op_istore_0: {
            frame.locals()[0] = frame.pop_stack_int32();
        } break;
        case op_istore_1: {
            frame.locals()[1] = frame.pop_stack_int32();
        } break;
        case op_istore_2: {
            frame.locals()[2] = frame.pop_stack_int32();
        } break;
        case op_istore_3: {
            frame.locals()[3] = frame.pop_stack_int32();
        } break;
        case op_lstore_0: {
            frame.locals()[0] = frame.pop_stack_int64();
        } break;
        case op_lstore_1: {
            frame.locals()[1] = frame.pop_stack_int64();
        } break;
        case op_lstore_2: {
            frame.locals()[2] = frame.pop_stack_int64();
        } break;
        case op_lstore_3: {
            frame.locals()[3] = frame.pop_stack_int64();
        } break;

        case op_astore_0: {
            frame.locals()[0] = frame.pop_stack_reference();
        } break;
        case op_astore_1: {
            frame.locals()[1] = frame.pop_stack_reference();
        } break;
        case op_astore_2: {
            frame.locals()[2] = frame.pop_stack_reference();
        } break;
        case op_astore_3: {
            frame.locals()[3] = frame.pop_stack_reference();
        } break;
        case op_iastore: {
            auto value = frame.pop_stack_int32();
            auto index = frame.pop_stack_int32();

            auto reference = frame.pop_stack_reference();
            if (reference == nullptr) {
                auto message = std::format("iastore: null reference for index {}", index);
                thread.throw_exception(vm_, "java/lang/NullPointerException", message);
                break;
            }

            auto& array = reference->as_primitive_array();
            if (array.element_type != PrimitiveArrayData::ElementType::Int) {
                throw std::runtime_error("iastore: array is not of type int");
            }

            array.set(index, value);
        } break;
        case op_lastore: {
            auto value = frame.pop_stack_int64();
            auto index = frame.pop_stack_int32();

            auto reference = frame.pop_stack_reference();
            if (reference == nullptr) {
                auto message = std::format("lastore: null reference for index {}", index);
                thread.throw_exception(vm_, "java/lang/NullPointerException", message);
                break;
            }

            auto& array = reference->as_primitive_array();
            if (array.element_type != PrimitiveArrayData::ElementType::Long) {
                throw std::runtime_error("lastore: array is not of type long");
            }

            array.set(index, value);
        } break;
        
        case op_aastore: {
            auto object = frame.pop_stack_reference();
            auto index = frame.pop_stack_int32();
            auto reference = frame.pop_stack_reference();

            if (reference == nullptr) {
                auto message = std::format("aastore: null reference for index {}", index);
                thread.throw_exception(vm_, "java/lang/NullPointerException", message);
                break;
            }

            auto& array = reference->as_instance_array();
            if (object != nullptr) {
                if (auto* instance = std::get_if<InstanceData>(&object->data)) {
                    if (instance->type.kind() == Class::Kind::Array) {
                        throw std::runtime_error("aastore: asignability check for arrays is not implemented.");
                    }

                    if (array.element_type.is_interface()) {
                        throw std::runtime_error("aastore: asignability check for interfaces is not implemented.");
                    }

                    if (!instance->type.is_subclass_of(array.element_type)) {
                        thread.throw_exception(vm_, "java/lang/ArrayStoreException",
                            "aastore: value type is not assignment compatible with array component type.");
                        break;
                    }
                }
            }

            array.elements[index] = object;
        } break;
        case op_bastore: {
            auto value = frame.pop_stack_int32();
            auto index = frame.pop_stack_int32();

            auto reference = frame.pop_stack_reference();
            if (reference == nullptr) {
                auto message = std::format("bastore: null reference for index {}", index);
                thread.throw_exception(vm_, "java/lang/NullPointerException", message);
                break;
            }

            auto& array = reference->as_primitive_array();
            if (array.element_type != PrimitiveArrayData::ElementType::Byte &&
                array.element_type != PrimitiveArrayData::ElementType::Boolean) {
                throw std::runtime_error("bastore: array is not of type byte or boolean");
            }

            const auto element = static_cast<int32_t>(value &
                (array.element_type == PrimitiveArrayData::ElementType::Boolean ? 0x1 : 0xFF));
            array.set(index, element);
        } break;
        case op_castore: {
            auto value = frame.pop_stack_int32();
            auto index = frame.pop_stack_int32();

            auto reference = frame.pop_stack_reference();
            if (reference == nullptr) {
                auto message = std::format("castore: null reference for index {}", index);
                thread.throw_exception(vm_, "java/lang/NullPointerException", message);
                break;
            }

            auto& array = reference->as_primitive_array();
            if (array.element_type != PrimitiveArrayData::ElementType::Char) {
                throw std::runtime_error("castore: array is not of type char");
            }

            const auto element = static_cast<int32_t>(value & 0xFFFF);
            array.set(index, element);
        } break;
        case op_sastore: {
            auto value = frame.pop_stack_int32();
            auto index = frame.pop_stack_int32();

            auto reference = frame.pop_stack_reference();
            if (reference == nullptr) {
                auto message = std::format("sastore: null reference for index {}", index);
                thread.throw_exception(vm_, "java/lang/NullPointerException", message);
                break;
            }

            auto& array = reference->as_primitive_array();
            if (array.element_type != PrimitiveArrayData::ElementType::Short) {
                throw std::runtime_error("sastore: array is not of type short");
            }

            const auto element = static_cast<int32_t>(value & 0xFFFF);
            array.set(index, element);
        } break;
        case op_pop: {
            frame.pop_stack();
        } break;
        case op_pop2: {
            auto value1 = frame.pop_stack();
            if (!std::holds_alternative<int64_t>(value1) && !std::holds_alternative<double>(value1)) {
                frame.pop_stack();
            }
        } break;
        case op_dup: {
            frame.push_stack(frame.peek_stack());
        } break;

        case op_dup2: {
            auto value1 = frame.peek_stack();
            if (std::holds_alternative<int64_t>(value1) || std::holds_alternative<double>(value1)) {
                // If the top value is a long or double, we only need to duplicate it once.
                frame.push_stack(value1);
            }
            else {
                auto value2 = frame.peek_stack(1);
                frame.push_stack(value2);
                frame.push_stack(value1);
            }
        } break;
        case op_dup_x1: {
            auto value1 = frame.pop_stack();
            auto value2 = frame.pop_stack();
            frame.push_stack(value1);
            frame.push_stack(value2);
            frame.push_stack(value1); // TODO(Kostu): add ability to insert at arbitrary position in stack
        } break;

        case op_iadd: {
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            frame.push_stack(value1 + value2);
        } break;
        case op_ladd: {
            auto value2 = frame.pop_stack_int64();
            auto value1 = frame.pop_stack_int64();
            frame.push_stack(value1 + value2);
        } break;

        case op_isub: {
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            frame.push_stack(value1 - value2);
        } break;
        case op_lsub: {
            auto value2 = frame.pop_stack_int64();
            auto value1 = frame.pop_stack_int64();
            frame.push_stack(value1 - value2);
        } break;

        case op_imul: {
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            frame.push_stack(value1 * value2);
        } break;

        case op_idiv: {
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            if (value2 == 0) {
                thread.throw_exception(vm_, "java/lang/ArithmeticException", "division by zero");
                break;
            }
            frame.push_stack(value1 / value2);
        } break;

        case op_irem: {
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            if (value2 == 0) {
                thread.throw_exception(vm_, "java/lang/ArithmeticException", "division by zero");
                break;
            }
            frame.push_stack(value1 % value2);
        } break;

        case op_ineg: {
            auto value = frame.pop_stack_int32();
            frame.push_stack(-value);
        } break;

        case op_ishl: {
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            frame.push_stack(value1 << (value2 & 0x1F));
        } break;

        case op_ishr: {
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            frame.push_stack(value1 >> (value2 & 0x1F));
        } break;

        case op_iushr: {
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            frame.push_stack(static_cast<int32_t>(static_cast<uint32_t>(value1) >> (value2 & 0x1F)));
        } break;

        case op_iand: {
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            frame.push_stack(value1 & value2);
        } break;
        case op_land: {
            auto value2 = frame.pop_stack_int64();
            auto value1 = frame.pop_stack_int64();
            frame.push_stack(value1 & value2);
        } break;
        case op_ior: {
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            frame.push_stack(value1 | value2);
        } break;

        case op_ixor: {
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            frame.push_stack(value1 ^ value2);
        } break;
        case op_lxor: {
            auto value2 = frame.pop_stack_int64();
            auto value1 = frame.pop_stack_int64();
            frame.push_stack(value1 ^ value2);
        } break;
        case op_iinc: {
            auto index = frame.pop_code_u8();
            auto constant = static_cast<int8_t>(frame.pop_code_u8());
            frame.set_local_int32(index, frame.get_local_int32(index) + constant);
        } break;
        case op_i2l: {
            auto value = frame.pop_stack_int32();
            frame.push_stack(static_cast<int64_t>(value));
        } break;

        case op_i2b: {
            auto value = frame.pop_stack_int32();
            frame.push_stack(static_cast<int32_t>(static_cast<int8_t>(value))); // signed narrowing
        } break;
        case op_i2c: {
            auto value = frame.pop_stack_int32();
            frame.push_stack(static_cast<int32_t>(value & 0xFFFF)); // char is unsigned
        } break;
        case op_i2s: {
            auto value = frame.pop_stack_int32();
            frame.push_stack(static_cast<int32_t>(static_cast<int16_t>(value))); // signed narrowing
        } break;
        case op_lcmp: {
            auto value2 = frame.pop_stack_int64();
            auto value1 = frame.pop_stack_int64();
            frame.push_stack(static_cast<int32_t>((value1 > value2) - (value1 < value2)));
        } break;

        case op_ifeq: {
            auto offset = static_cast<int16_t>(frame.pop_code_u16());
            auto value = frame.pop_stack_int32();
            if (value == 0) {
                frame.branch(offset - 3); // -3 to account for the size of the instruction itself
            }
        } break;
        case op_ifne: {
            auto offset = static_cast<int16_t>(frame.pop_code_u16());
            auto value = frame.pop_stack_int32();
            if (value != 0) {
                frame.branch(offset - 3); // -3 to account for the size of the instruction itself
            }
        } break;
        case op_iflt: {
            auto offset = static_cast<int16_t>(frame.pop_code_u16());
            auto value = frame.pop_stack_int32();
            if (value < 0) {
                frame.branch(offset - 3); // -3 to account for the size of the instruction itself
            }
        } break;
        case op_ifge: {
            auto offset = static_cast<int16_t>(frame.pop_code_u16());
            auto value = frame.pop_stack_int32();
            if (value >= 0) {
                frame.branch(offset - 3); // -3 to account for the size of the instruction itself
            }
        } break;
        case op_ifgt: {
            auto offset = static_cast<int16_t>(frame.pop_code_u16());
            auto value = frame.pop_stack_int32();
            if (value > 0) {
                frame.branch(offset - 3); // -3 to account for the size of the instruction itself
            }
        } break;
        case op_ifle: {
            auto offset = static_cast<int16_t>(frame.pop_code_u16());
            auto value = frame.pop_stack_int32();
            if (value <= 0) {
                frame.branch(offset - 3); // -3 to account for the size of the instruction itself
            }
        } break;
        case op_if_icmpeq: {
            auto offset = static_cast<int16_t>(frame.pop_code_u16());
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            if (value1 == value2) {
                frame.branch(offset - 3); // -3 to account for the size of the instruction itself
            }
        } break;
        case op_if_icmpne: {
            auto offset = static_cast<int16_t>(frame.pop_code_u16());
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            if (value1 != value2) {
                frame.branch(offset - 3); // -3 to account for the size of the instruction itself
            }
        } break;
        case op_if_icmplt: {
            auto offset = static_cast<int16_t>(frame.pop_code_u16());
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            if (value1 < value2) {
                frame.branch(offset - 3); // -3 to account for the size of the instruction itself
            }
        } break;
        case op_if_icmpge: {
            auto offset = static_cast<int16_t>(frame.pop_code_u16());
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            if (value1 >= value2) {
                frame.branch(offset - 3); // -3 to account for the size of the instruction itself
            }
        } break;
        case op_if_icmpgt: {
            auto offset = static_cast<int16_t>(frame.pop_code_u16());
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            if (value1 > value2) {
                frame.branch(offset - 3); // -3 to account for the size of the instruction itself
            }
        } break;
        case op_if_icmple: {
            auto offset = static_cast<int16_t>(frame.pop_code_u16());
            auto value2 = frame.pop_stack_int32();
            auto value1 = frame.pop_stack_int32();
            if (value1 <= value2) {
                frame.branch(offset - 3); // -3 to account for the size of the instruction itself
            }
        } break;

        case op_if_acmpne: {
            auto offset = static_cast<int16_t>(frame.pop_code_u16());
            auto value2 = frame.pop_stack_reference();
            auto value1 = frame.pop_stack_reference();
            if (value1 != value2) {
                frame.branch(offset - 3); // -3 to account for the size of the instruction itself
            }
        } break;
        case op_goto: {
            auto offset = static_cast<int16_t>(frame.pop_code_u16());
            frame.branch(offset - 3); // -3 to account for the size of the instruction itself
        } break;

        case op_tableswitch: {
            size_t padding = (4 - (frame.pc() % 4)) % 4;
            frame.branch(padding); // skip padding bytes
            auto def = frame.pop_code_i32();
            auto low = frame.pop_code_i32();
            auto high = frame.pop_code_i32();
            auto offsets = std::vector<int32_t>(high - low + 1);
            for (int32_t& offset : offsets) {
                offset = frame.pop_code_i32();
            }
            auto index = frame.pop_stack_int32();
            if (index < low || index > high) {
                frame.set_pc(frame.last_pc() + def);
            }
            else {
                frame.set_pc(frame.last_pc() + offsets[index - low]);
            }
        } break;
        case op_lookupswitch: {
            size_t padding = (4 - (frame.pc() % 4)) % 4;
            frame.branch(padding); // skip padding bytes
            auto def = frame.pop_code_i32();
            auto npairs = frame.pop_code_i32();
            std::vector<std::pair<int32_t, int32_t>> pairs(npairs);
            for (auto& [match, offset] : pairs) {
                match = frame.pop_code_i32();
                offset = frame.pop_code_i32();
            }
            auto key = frame.pop_stack_int32();
            auto it = std::find_if(pairs.begin(), pairs.end(), [key](const auto& pair) { return pair.first == key; });
            if (it != pairs.end()) {
                frame.set_pc(frame.last_pc() + it->second);
            }
            else {
                frame.set_pc(frame.last_pc() + def);
            }
        } break;
        case op_ireturn: {
            if (frame.operand_stack().size() != 1) {
                throw std::runtime_error("ireturn: operand stack should have exactly one value");
            }
            auto ret = frame.pop_stack_int32();
            switch (thread.current_frame().method().return_type) {
                using enum Method::ReturnType;
            case Boolean: ret &= 0x1; break;
            case Byte: ret = static_cast<int8_t>(ret); break;
            case Char: ret &= 0xFFFF; break;
            case Short: ret = static_cast<int16_t>(ret); break;
            case Int: break;
            default:
                throw std::runtime_error("ireturn: method return type is not boolean, byte, char, short, or int");
            }
            thread.pop_frame();
            thread.current_frame().push_stack(ret);
        } break;
        case op_lreturn: {
            if (frame.operand_stack().size() != 1) {
                throw std::runtime_error("lreturn: operand stack should have exactly one value");
            }
            auto ret = frame.pop_stack_int64();
            if (thread.current_frame().method().return_type != Method::ReturnType::Long) {
                throw std::runtime_error("lreturn: method return type is not long");
            }
            thread.pop_frame();
            thread.current_frame().push_stack(ret);
        } break;

        case op_areturn: {
            if (frame.operand_stack().size() != 1) {
                throw std::runtime_error("areturn: operand stack should have exactly one value");
            }
            auto ret = frame.pop_stack_reference();
            if (thread.current_frame().method().return_type != Method::ReturnType::Reference) {
                throw std::runtime_error("areturn: method return type is not reference");
            }
            thread.pop_frame();
            thread.current_frame().push_stack(ret);
        } break;
        case op_return: {
            if (!frame.operand_stack().empty()) {
                throw std::runtime_error("return: operand stack should be empty");
            }
            if (frame.method().is_class_initializer) {
                frame.method().owner.set_initialized();
            }
            thread.pop_frame();
        } break;
        case op_getstatic: {
            auto index = frame.pop_code_u16();
            auto& field = frame.owner().resolve_field(index, vm_.class_loader());
            if (!field.is_static) {
                thread.throw_exception(vm_, "java/lang/IncompatibleClassChangeError", std::format(
                    "field {}.{}:{} is not static", field.owner.this_name(), field.name, field.descriptor));
                break;
            }

            if (field.owner.needs_initialization()) {
                frame.rewind_pc();
                field.owner.ensure_initialized(thread);
            }
            else {
                frame.push_stack(field.value);
            }
        } break;
        case op_putstatic: {
            auto index = frame.pop_code_u16();
            auto& field = frame.owner().resolve_field(index, vm_.class_loader());
            if (!field.is_static) {
                thread.throw_exception(vm_, "java/lang/IncompatibleClassChangeError", std::format(
                    "field {}.{}:{} is not static", field.owner.this_name(), field.name, field.descriptor));
                break;
            }

            if (field.owner.needs_initialization()) {
                frame.rewind_pc();
                field.owner.ensure_initialized(thread);
            }
            else {
                switch (field.type) {
                case Field::Type::Boolean: {
                    field.value = frame.pop_stack_int32() & 0x1;
                } break;
                case Field::Type::Byte:
                case Field::Type::Char:
                case Field::Type::Short:
                case Field::Type::Int: {
                    field.value = frame.pop_stack_int32();
                } break;
                case Field::Type::Long: {
                    field.value = frame.pop_stack_int64();
                } break;
                case Field::Type::Float: {
                    field.value = frame.pop_stack_float();
                } break;
                case Field::Type::Double: {
                    field.value = frame.pop_stack_double();
                } break;
                case Field::Type::Reference: {
                    field.value = frame.pop_stack_reference();
                } break;
                }
            }
        } break;
        case op_getfield: {
            auto index = frame.pop_code_u16();
            auto& field = frame.owner().resolve_field(index, vm_.class_loader());
            if (field.is_static) {
                thread.throw_exception(vm_, "java/lang/IncompatibleClassChangeError", std::format(
                    "field {}.{}:{} is static", field.owner.this_name(), field.name, field.descriptor));
                break;
            }

            auto reference = frame.pop_stack_reference();
            if (reference == nullptr) {
                thread.throw_exception(vm_, "java/lang/NullPointerException", std::format(
                    "getfield: null reference for field {}.{}:{}", field.owner.this_name(), field.name, field.descriptor));
                break;
            }

            frame.push_stack(reference->as_instance().fields[field.slot]);
        } break;
        case op_putfield: {
            auto index = frame.pop_code_u16();
            auto& field = frame.owner().resolve_field(index, vm_.class_loader());
            if (field.is_static) {
                thread.throw_exception(vm_, "java/lang/IncompatibleClassChangeError", std::format(
                    "field {}.{}:{} is static", field.owner.this_name(), field.name, field.descriptor));
                break;
            }

            auto reference = frame.peek_stack_reference(1);
            if (reference == nullptr) {
                thread.throw_exception(vm_, "java/lang/NullPointerException", std::format(
                    "putfield: null reference for field {}.{}:{}", field.owner.this_name(), field.name, field.descriptor));
                break;
            }

            auto& instance = reference->as_instance();
            switch (field.type) {
            case Field::Type::Boolean: {
                instance.fields[field.slot] = frame.pop_stack_int32() & 0x1;
            } break;
            case Field::Type::Byte:
            case Field::Type::Char:
            case Field::Type::Short:
            case Field::Type::Int: {
                instance.fields[field.slot] = frame.pop_stack_int32();
            } break;
            case Field::Type::Long: {
                instance.fields[field.slot] = frame.pop_stack_int64();
            } break;
            case Field::Type::Float: {
                instance.fields[field.slot] = frame.pop_stack_float();
            } break;
            case Field::Type::Double: {
                instance.fields[field.slot] = frame.pop_stack_double();
            } break;
            case Field::Type::Reference: {
                instance.fields[field.slot] = frame.pop_stack_reference();
            } break;
            }

            frame.pop_stack(); // pop the reference after storing the field value
        } break;
        case op_invokevirtual: {
            auto index = frame.pop_code_u16();
            const Method& resolved_method = frame.owner().resolve_method(index, vm_.class_loader());
            virtual_dispatch(thread, resolved_method);
        } break;
        case op_invokespecial: {
            auto index = frame.pop_code_u16();
            const Method& method = frame.owner().resolve_method(index, vm_.class_loader());
            bool is_constructor = (method.name == "<init>");
            bool is_interface = method.owner.is_interface();
            bool is_superclass = (&method.owner == frame.owner().super());
            if (!is_constructor && !is_interface && is_superclass && frame.owner().treat_super_specially()) {
                throw std::runtime_error("invokespecial: ACC_SUPER semantics not implemented yet");
            }

            invoke(thread, method);
        } break;
        case op_invokestatic: {
            auto index = frame.pop_code_u16();
            const Method& method = frame.owner().resolve_method(index, vm_.class_loader());
            if (!method.is_static) {
                thread.throw_exception(vm_, "java/lang/IncompatibleClassChangeError", std::format(
                    "method {}.{}{} is not static", method.owner.this_name(), method.name, method.descriptor));
                break;
            }

            if (method.owner.needs_initialization()) {
                frame.rewind_pc();
                method.owner.ensure_initialized(thread);
            }
            else {
                invoke(thread, method);
            }
        } break;
        case op_invokeinterface: {
            auto index = frame.pop_code_u16();
            auto count = frame.pop_code_u8();
            auto reserved = frame.pop_code_u8(); // reserved byte, should be 0
            const Method& resolved_method = frame.owner().resolve_interface_method(index, vm_.class_loader());
            virtual_dispatch(thread, resolved_method);
        } break;

        case op_new: {
            auto index = frame.pop_code_u16();
            Class& target = frame.owner().resolve_class(index, vm_.class_loader());
            if (target.needs_initialization()) {
                frame.rewind_pc();
                target.ensure_initialized(thread);
            }
            else {
                Object* instance = vm_.heap().new_instance(target);
                frame.push_stack(instance);
            }
        } break;
        case op_newarray: {
            auto type = frame.pop_code_u8();
            auto count = frame.pop_stack_int32();
            Object* array =
                vm_.heap().new_primitive_array(static_cast<PrimitiveArrayData::ElementType>(type), count);
            frame.push_stack(array);
        } break;
        case op_anewarray: {
            auto index = frame.pop_code_u16();
            Class& target = frame.owner().resolve_class(index, vm_.class_loader());

            auto count = frame.pop_stack_int32();
            Object* array = vm_.heap().new_instance_array(target, count);
            frame.push_stack(array);
        } break;
        case op_arraylength: {
            auto reference = frame.pop_stack_reference();
            if (reference == nullptr) {
                thread.throw_exception(vm_, "java/lang/NullPointerException", "arraylength: null reference");
                break;
            }

            int32_t length = 0;
            if (auto* primitive_array = std::get_if<PrimitiveArrayData>(&reference->data)) {
                length = primitive_array->length();
            }
            else if (auto* instance_array = std::get_if<InstanceArrayData>(&reference->data)) {
                length = static_cast<int32_t>(instance_array->elements.size());
            }
            else {
                throw std::runtime_error("arraylength: object is not an array reference");
            }
            frame.push_stack(length);
        } break;
        case op_athrow: {
            auto* exc = frame.pop_stack_reference();
            if (exc == nullptr) {
                thread.throw_exception(vm_, "java/lang/NullPointerException", "athrow: exception object is null");
                break;
            }
            thread.set_pending_exception(exc);
        } break;
        case op_checkcast: {
            auto index = frame.pop_code_u16();
            auto reference = frame.peek_stack_reference();

            if (reference == nullptr) {
                break;
            }

            Class& target = frame.owner().resolve_class(index, vm_.class_loader());
            if (target.is_interface() || target.kind() == Class::Kind::Array) {
                throw std::runtime_error("checkcast: interface or array casting not implemented yet");
            }

            if (!reference->as_instance().type.is_subclass_of(target)) {
                thread.throw_exception(vm_, "java/lang/ClassCastException", std::format(
                    "checkcast: object of type {} cannot be cast to {}", reference->as_instance().type.this_name(), target.this_name()));
                break;
            }
        } break;
        case op_instanceof: {
            auto index = frame.pop_code_u16();
            auto reference = frame.pop_stack_reference();

            if (reference == nullptr) {
                frame.push_stack(static_cast<int32_t>(0));
                break;
            }

            Class& target = frame.owner().resolve_class(index, vm_.class_loader());
            if (target.is_interface() || target.kind() == Class::Kind::Array) {
                throw std::runtime_error("instanceof: interface or array checking not implemented yet");
            }

            frame.push_stack(static_cast<int32_t>(reference->as_instance().type.is_subclass_of(target)));
        } break;
        case op_monitorenter: {
            auto* reference = frame.pop_stack_reference();
            if (reference == nullptr) {
                thread.throw_exception(vm_, "java/lang/NullPointerException", "monitorenter: object is null");
                break;
            }
            
            if (reference->monitor.owner_id == 0) {
                reference->monitor.owner_id = thread.id();
                reference->monitor.recursion_count = 1;
            }
            else if (reference->monitor.owner_id == thread.id()) {
                reference->monitor.recursion_count++;
            }
            else {
                // In a complete VM this would block the thread until the monitor is available.
                throw std::runtime_error("monitorenter: monitor is already owned by another thread");
            }
        } break;
        case op_monitorexit: {
            auto* reference = frame.pop_stack_reference();
            if (reference == nullptr) {
                thread.throw_exception(vm_, "java/lang/NullPointerException", "monitorexit: object is null");
                break;
            }

            if (reference->monitor.owner_id == thread.id()) {
                reference->monitor.recursion_count--;
                if (reference->monitor.recursion_count == 0) {
                    reference->monitor.owner_id = 0;
                }
            }
            else {
                thread.throw_exception(vm_, "java/lang/IllegalMonitorStateException",
                    "monitorexit: monitor is not owned by the current thread");
                break;
            }
        } break;

        case op_multianewarray: {
            auto index = frame.pop_code_u16();
            auto dimensions = frame.pop_code_u8();
            if (dimensions < 1) {
                throw std::runtime_error("multianewarray: dimensions must be at least 1");
            }

            Class& target = frame.owner().resolve_class(index, vm_.class_loader());

            std::vector<int32_t> counts(dimensions);
            bool any_negative = false;
            for (int i = dimensions - 1; i >= 0; --i) {
                counts[i] = frame.pop_stack_int32();
                if (counts[i] < 0) {
                    any_negative = true;
                }
            }
            if (any_negative) {
                thread.throw_exception(vm_, "java/lang/NegativeArraySizeException", "multianewarray: negative size");
                break;
            }

            auto allocate =
                [&](this const auto& self, Class& array_class, int level) -> Object* {
                Class& component = *array_class.component_type();

                if (component.kind() == Class::Kind::Primitive) {
                    return vm_.heap().new_primitive_array(
                        primitive_array_element_type(component.this_name()), counts[level]);
                }

                Object* array = vm_.heap().new_instance_array(component, counts[level]);
                if (level + 1 < dimensions) {
                    auto& elements = array->as_instance_array().elements;
                    for (int32_t i = 0; i < counts[level]; ++i) {
                        elements[i] = self(component, level + 1);
                    }
                }

                return array;
            };

            Object* array = allocate(target, 0);
            frame.push_stack(array);
        } break;
        case op_ifnull: {
            auto offset = frame.pop_code_u16();
            auto reference = frame.pop_stack_reference();
            if (reference == nullptr) {
                frame.branch(offset - 3); // -3 to account for the opcode and offset bytes
            }
        } break;
        case op_ifnonnull: {
            auto offset = frame.pop_code_u16();
            auto* reference = frame.pop_stack_reference();
            if (reference != nullptr) {
                frame.branch(offset - 3); // -3 to account for the opcode and offset bytes
            }
        } break;
        default:
            throw std::runtime_error(std::format(
                "Interpreter: unimplemented opcode 0x{:02X} at pc={} in {}.{}{}",
                opcode, frame.last_pc(),
                frame.owner().this_name(), frame.method().name, frame.method().descriptor));
        }

        if (thread.has_pending_exception()) {
            if (!thread.dispatch_pending_exception(vm_.class_loader())) {
                return;
            }
        }
    }
}

void Interpreter::virtual_dispatch(Thread& thread, const Method& resolved_method) {
    auto& frame = thread.current_frame();
    auto receiver = frame.peek_stack_reference(resolved_method.arg_slot_widths.size() - 1);
    if (receiver == nullptr) {
        auto message = std::format("Interpreter: null receiver for {}.{}{}",
            resolved_method.owner.this_name(), resolved_method.name, resolved_method.descriptor);
        thread.throw_exception(vm_, "java/lang/NullPointerException", message);
        return;
    }

    Class* receiver_class = nullptr;
    if (auto* instance = std::get_if<InstanceData>(&receiver->data)) {
        receiver_class = &instance->type;
    }
    else if (std::holds_alternative<ClassMirrorData>(receiver->data)) {
        receiver_class = &vm_.class_loader().load("java/lang/Class");
    }
    else {
        throw std::runtime_error("Interpreter: receiver is not an instance");
    }

    auto find_method_in_superclasses = [&](Class* cls) -> const Method* {
        while (cls != nullptr) {
            const Method* method = cls->find_method(resolved_method.name, resolved_method.descriptor);
            if (method != nullptr) {
                return method;
            }
            cls = cls->super();
        }
        return nullptr;
        };
    const Method* method = find_method_in_superclasses(receiver_class);
    if (method == nullptr) {
        // In a complete VM this would raise NoSuchMethodError / AbstractMethodError.
        throw std::runtime_error(std::format(
            "Interpreter: no method {}.{}{}",
            resolved_method.owner.this_name(), resolved_method.name, resolved_method.descriptor));
    }

    invoke(thread, *method);
}

void Interpreter::invoke(Thread& thread, const Method& method) {
    if (method.is_native) {
        if (method.native_callback) {
            (*(method.native_callback))(vm_, thread);
        }
        else {
            throw std::runtime_error(std::format(
                "Failed to call native: {}.{}{}", method.owner.this_name(), method.name, method.descriptor));
        }
    }
    else {
        std::vector<Value> args(method.arg_slot_widths.size());
        for (size_t i = method.arg_slot_widths.size(); i > 0; --i) {
            args[i - 1] = thread.current_frame().pop_stack();
        }
        thread.push_frame(method, args);
    }
}
