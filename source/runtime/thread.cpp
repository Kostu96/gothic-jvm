#include "runtime/thread.hpp"

#include "runtime/class.hpp"
#include "runtime/object.hpp"
#include "runtime/vm.hpp"

#include <print>

void Thread::push_frame(const Method& method, std::span<const Value> args) {
    //std::println("Thread: pushing new frame {}.{}{} with {} argument(s)",
    //    method.owner.this_name(), method.name, method.descriptor, args.size());

    Frame frame(method);

    auto& locals = frame.locals();

    // Each argument maps onto locals using its precomputed slot width (long/double
    // occupy two slots); arg_slot_widths already includes the leading `this` slot.
    size_t local_index = 0;
    for (size_t i = 0; i < args.size() && i < method.arg_slot_widths.size(); ++i) {
        if (local_index < locals.size()) {
            locals[local_index] = args[i];
        }
        local_index += method.arg_slot_widths[i];
    }

    frames_.push_back(std::move(frame));
}

void Thread::throw_exception(VM& vm, std::string_view exception_class_name, std::optional<std::string> message) {
    auto& exception_class = vm.class_loader().load(exception_class_name);
    auto exception_obj = vm.heap().new_instance(exception_class);
    auto& exception_instance = std::get<InstanceData>(exception_obj->data);
    if (message.has_value()) {
        exception_instance.fields[0] = vm.heap().new_interned_string(*message);
    }

    auto& throwable_class = vm.class_loader().load("java/lang/Throwable");
    ThrowableNativeData native_data;
    for (int i = frames_.size() - 1; i >= 0; --i) {
        const auto& frame = frames_[i];
        if (frame.owner().is_subclass_of(throwable_class)) continue;
        ThrowableNativeData::StackTraceElement element{
            .method = &frame.method()
        };
        native_data.stack_trace.push_back(element);
    }
    exception_instance.native_payload = native_data;
    set_pending_exception(exception_obj);
}

bool Thread::dispatch_pending_exception(ClassLoader& class_loader) {
    auto& exc_instance = std::get<InstanceData>(pending_exception_->data);

    while (!is_terminated()) {
        Frame& frame = current_frame();
        size_t pc = frame.last_pc();
        for (const auto& e : frame.method().exception_table) {
            if (pc < e.start_pc || pc >= e.end_pc) continue;
            bool matches = (e.catch_type == 0); // 0 == catch-all (finally)
            if (!matches) {
                Class& handler_type =
                    frame.owner().resolve_class(e.catch_type, class_loader);
                matches = exc_instance.type.is_subclass_of(handler_type);
            }
            if (matches) {
                frame.operand_stack().clear();
                frame.push_stack(pending_exception_);
                frame.set_pc(e.handler_pc);
                pending_exception_ = nullptr;
                return true;
            }
        }
        pop_frame();
    }

    std::print(stderr, "Uncaught exception: {}", exc_instance.type.this_name());

    auto message_value = exc_instance.fields[0];
    if (std::holds_alternative<Object*>(message_value)) {
        auto* message_obj = std::get<Object*>(message_value);
        if (message_obj != nullptr) {
            auto& message_instance = std::get<InstanceData>(message_obj->data);
            auto& message_native = std::get<StringNativeData>(message_instance.native_payload);
            std::println(stderr, ": {}", message_native.value);
        }
    }

    auto& exc_native = std::get<ThrowableNativeData>(exc_instance.native_payload);
    for (const auto& elem : exc_native.stack_trace) {
        std::println(stderr, "  at {}.{}{}", elem.method->owner.this_name(),
            elem.method->name, elem.method->descriptor);
    }

    return false;
}
