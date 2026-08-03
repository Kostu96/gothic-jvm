#include "runtime/native_methods.hpp"

#include "platform/display.hpp"
#include "runtime/frame.hpp"
#include "runtime/vm.hpp"

#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_render.h>

#include <stb/stb_image.h>

#include <chrono>
#include <print>

namespace {

void com_kostu96_gjvm_io_ResourceInputStream_init(VM& vm, Thread& thread) {
    auto name_reference = thread.current_frame().pop_stack_reference();
    auto stream_reference = thread.current_frame().pop_stack_reference();

    auto& name_instance = name_reference->as_instance();
    auto& name_native = std::get<StringNativeData>(name_instance.native_payload);
    auto& stream_instance = stream_reference->as_instance();

    try {
        ResourceInputStreamNativeData native_data{
            .buffer = vm.class_loader().load_resource(name_native.value),
            .position = 0
        };
        stream_instance.native_payload = native_data;
    }
    catch (const std::exception& e) {
        thread.throw_exception(vm, "java/io/IOException", e.what());
    }
}

void com_kostu96_gjvm_io_ResourceInputStream_read(VM& vm, Thread& thread) {
    auto stream_reference = thread.current_frame().pop_stack_reference();
    auto& stream_instance = stream_reference->as_instance();
    auto& stream_native = std::get<ResourceInputStreamNativeData>(stream_instance.native_payload);

    if (stream_native.position >= stream_native.buffer.size()) {
        thread.current_frame().push_stack(-1);
        return;
    }

    thread.current_frame().push_stack(static_cast<int32_t>(stream_native.buffer[stream_native.position++]));
}

void java_lang_Class_forName(VM& vm, Thread& thread) {
    auto name_reference = thread.current_frame().pop_stack_reference();
    auto& name_instance = name_reference->as_instance();
    auto& name_native = std::get<StringNativeData>(name_instance.native_payload);

    std::string name_copy = name_native.value;
    std::replace(name_copy.begin(), name_copy.end(), '.', '/');
    Class& cls = vm.class_loader().load(name_copy);
    Object* cls_obj = vm.heap().class_object_for(cls);
    thread.current_frame().push_stack(cls_obj);
}

void java_lang_Class_getName(VM& vm, Thread& thread) {
    auto cls_reference = thread.current_frame().pop_stack_reference();
    auto& mirror = cls_reference->as_class_mirror();
    Class& cls = mirror.mirrored;
    Object* str_obj = vm.heap().new_interned_string(cls.this_name());
    thread.current_frame().push_stack(str_obj);
}

void java_lang_Object_getClass(VM& vm, Thread& thread) {
    auto instance_reference = thread.current_frame().pop_stack_reference();
    auto& instance = instance_reference->as_instance();

    auto* class_obj = vm.heap().class_object_for(instance.type);
    thread.current_frame().push_stack(class_obj);
}

void java_lang_String_charAt(VM& vm, Thread& thread) {
    auto index = thread.current_frame().pop_stack_int32();
    auto str_reference = thread.current_frame().pop_stack_reference();

    auto& str_instance = str_reference->as_instance();
    auto& str_native = std::get<StringNativeData>(str_instance.native_payload);
    
    if (index < 0 || index >= str_native.value.size()) {
        // In a complete VM this would raise StringIndexOutOfBoundsException.
        throw std::runtime_error("charAt: index out of bounds");
    }
    auto ch = str_native.value[index];
    thread.current_frame().push_stack(static_cast<int32_t>(ch));
}

void java_lang_String_equalsNative(VM& vm, Thread& thread) {
    auto other_reference = thread.current_frame().pop_stack_reference();
    auto str_reference = thread.current_frame().pop_stack_reference();

    auto& str_native = std::get<StringNativeData>(str_reference->as_instance().native_payload);
    auto& other_native = std::get<StringNativeData>(other_reference->as_instance().native_payload);

    int32_t result = (str_native.value == other_native.value) ? 1 : 0;
    thread.current_frame().push_stack(result);
}

void java_lang_String_indexOf(VM& vm, Thread& thread) {
    auto index = thread.current_frame().pop_stack_int32();
    auto char_value = thread.current_frame().pop_stack_int32();
    auto str_reference = thread.current_frame().pop_stack_reference();

    auto& str_instance = str_reference->as_instance();
    auto& str_native = std::get<StringNativeData>(str_instance.native_payload);

    int32_t result_index = -1;
    for (int32_t i = index; i < str_native.value.size(); ++i) {
        if (static_cast<int32_t>(str_native.value[i]) == char_value) {
            result_index = i;
            break;
        }
    }
    thread.current_frame().push_stack(result_index);
}

void java_lang_String_init_byte_array(VM& vm, Thread& thread) {
    auto size = thread.current_frame().pop_stack_int32();
    auto offset = thread.current_frame().pop_stack_int32();
    auto byte_array_reference = thread.current_frame().pop_stack_reference();
    auto str_reference = thread.current_frame().pop_stack_reference();

    auto& byte_array = byte_array_reference->as_primitive_array();
    auto& str_instance = str_reference->as_instance();
    if (offset < 0 || size < 0 || offset + size > byte_array.length()) {
        // In a complete VM this would raise StringIndexOutOfBoundsException.
        throw std::runtime_error("String.init: offset and size out of bounds");
    }

    StringNativeData native_data;
    native_data.value.reserve(size);
    for (int32_t i = 0; i < size; ++i) {
        // byte[] widens signed; mask back to 0..255 so a high byte maps to its Latin-1 code point.
        native_data.value.push_back(
            static_cast<char16_t>(std::get<int32_t>(byte_array.get(offset + i)) & 0xFF));
    }
    str_instance.native_payload = native_data;
}

void java_lang_String_init_StringBuffer(VM& vm, Thread& thread) {
    auto buffer_reference = thread.current_frame().pop_stack_reference();
    auto str_reference = thread.current_frame().pop_stack_reference();

    auto& buffer_instance = buffer_reference->as_instance();
    auto& buffer_native = std::get<StringNativeData>(buffer_instance.native_payload);
    auto& str_instance = str_reference->as_instance();
    StringNativeData native_data;
    native_data.value = buffer_native.value;
    str_instance.native_payload = native_data;
}

void java_lang_String_init_char_array(VM& vm, Thread& thread) {
    auto size = thread.current_frame().pop_stack_int32();
    auto offset = thread.current_frame().pop_stack_int32();
    auto char_array_reference = thread.current_frame().pop_stack_reference();
    auto str_reference = thread.current_frame().pop_stack_reference();

    auto& char_array = char_array_reference->as_primitive_array();
    auto& str_instance = str_reference->as_instance();
    if (offset < 0 || size < 0 || offset + size > char_array.length()) {
        // In a complete VM this would raise StringIndexOutOfBoundsException.
        throw std::runtime_error("String.init: offset and size out of bounds");
    }
    StringNativeData native_data;
    native_data.value.reserve(size);
    for (int32_t i = 0; i < size; ++i) {
        native_data.value.push_back(
            static_cast<char16_t>(std::get<int32_t>(char_array.get(offset + i))));
    }
    str_instance.native_payload = native_data;
}

void java_lang_String_lastIndexOf(VM& vm, Thread& thread) {
    auto char_value = std::get<int32_t>(thread.current_frame().pop_stack());
    auto str_reference = thread.current_frame().pop_stack_reference();

    auto& str_instance = str_reference->as_instance();
    auto& str_native = std::get<StringNativeData>(str_instance.native_payload);

    int32_t result_index = -1;
    for (int32_t i = 0; i < str_native.value.size(); ++i) {
        if (static_cast<int32_t>(str_native.value[i]) == char_value) {
            result_index = i;
        }
    }
    thread.current_frame().push_stack(result_index);
}

void java_lang_String_replace(VM& vm, Thread& thread) {
    auto new_char = thread.current_frame().pop_stack_int32();
    auto old_char = thread.current_frame().pop_stack_int32();
    auto str_reference = thread.current_frame().pop_stack_reference();

    auto& str_instance = str_reference->as_instance();
    auto& str_native = std::get<StringNativeData>(str_instance.native_payload);
    std::string new_str;
    new_str.reserve(str_native.value.size());
    for (char16_t ch : str_native.value) {
        if (static_cast<int32_t>(ch) == old_char) {
            new_str.push_back(static_cast<char16_t>(new_char));
        }
        else {
            new_str.push_back(ch);
        }
    }
    Object* new_str_obj = vm.heap().new_interned_string(new_str);
    thread.current_frame().push_stack(new_str_obj);
}

void java_lang_String_substringNative(VM& vm, Thread& thread) {
    auto end_index = thread.current_frame().pop_stack_int32();
    auto begin_index = thread.current_frame().pop_stack_int32();
    auto str_reference = thread.current_frame().pop_stack_reference();

    auto& str_instance = str_reference->as_instance();
    auto& str_native = std::get<StringNativeData>(str_instance.native_payload);
    if (begin_index < 0 || end_index > str_native.value.size() || begin_index > end_index) {
        // In a complete VM this would raise StringIndexOutOfBoundsException.
        throw std::runtime_error("substring: index out of bounds");
    }
    auto substr = std::string_view(str_native.value).substr(begin_index, end_index - begin_index);
    Object* substr_obj = vm.heap().new_interned_string(substr);
    thread.current_frame().push_stack(substr_obj);
}

void java_lang_String_toUpperCase(VM& vm, Thread& thread) {
    auto str_reference = thread.current_frame().pop_stack_reference();

    auto& str_instance = str_reference->as_instance();
    auto& str_native = std::get<StringNativeData>(str_instance.native_payload);
    std::string upper_str;
    upper_str.reserve(str_native.value.size());
    for (char16_t ch : str_native.value) {
        upper_str.push_back(static_cast<char16_t>(std::toupper(ch)));
    }
    Object* upper_str_obj = vm.heap().new_interned_string(upper_str);
    thread.current_frame().push_stack(upper_str_obj);
}

void java_lang_StringBuffer_append(VM& vm, Thread& thread) {
    auto str_reference = thread.current_frame().pop_stack_reference();
    auto buffer_reference = thread.current_frame().peek_stack_reference();

    auto& str_instance = str_reference->as_instance();
    auto& str_native = std::get<StringNativeData>(str_instance.native_payload);
    auto& buffer_instance = buffer_reference->as_instance();
    auto& buffer_native = std::get<StringNativeData>(buffer_instance.native_payload);

    buffer_native.value.append(str_native.value);
    auto* size_field = buffer_instance.type.find_field("size", "I");
    buffer_instance.fields[size_field->slot] = static_cast<int32_t>(buffer_native.value.size());
}

void java_lang_StringBuffer_init(VM& vm, Thread& thread) {
    auto buffer_reference = thread.current_frame().pop_stack_reference();
    auto& buffer_instance = buffer_reference->as_instance();

    StringNativeData native_data;
    buffer_instance.native_payload = native_data;
}

void arraycopy_primitive(const PrimitiveArrayData& src_array, int32_t src_offset,
                         PrimitiveArrayData& dst_array, int32_t dst_offset, int32_t length) {
    if (src_offset < 0 || dst_offset < 0 || length < 0 ||
        src_offset + length > src_array.length() ||
        dst_offset + length > dst_array.length()) {
        // In a complete VM this would raise ArrayIndexOutOfBoundsException.
        throw std::runtime_error("System.arraycopy: index out of bounds");
    }

    if (src_array.element_type != dst_array.element_type) {
        // In a complete VM this would raise ArrayStoreException.
        throw std::runtime_error("System.arraycopy: incompatible array types");
    }

    // TODO(Kostu): optimize and check if element types are compatible. For now, we just copy the values.
    for (int32_t i = 0; i < length; ++i) {
        Value value = src_array.get(src_offset + i);
        dst_array.set(dst_offset + i, value);
    }
}

void arraycopy_instance(const InstanceArrayData& src_array, int32_t src_offset,
                        InstanceArrayData& dst_array, int32_t dst_offset, int32_t length) {
    if (src_offset < 0 || dst_offset < 0 || length < 0 ||
        src_offset + length > src_array.elements.size() ||
        dst_offset + length > dst_array.elements.size()) {
        // In a complete VM this would raise ArrayIndexOutOfBoundsException.
        throw std::runtime_error("System.arraycopy: index out of bounds");
    }

    if (&src_array.element_type != &dst_array.element_type) {
        // In a complete VM this would raise ArrayStoreException.
        throw std::runtime_error("System.arraycopy: incompatible array types");
    }

    for (int32_t i = 0; i < length; ++i) {
        dst_array.elements[dst_offset + i] = src_array.elements[src_offset + i];
    }
}

void java_lang_System_arraycopy(VM& vm, Thread& thread) {
    auto length = thread.current_frame().pop_stack_int32();
    auto dst_offset = thread.current_frame().pop_stack_int32();
    auto dst_array_reference = thread.current_frame().pop_stack_reference();
    auto src_offset = thread.current_frame().pop_stack_int32();
    auto src_array_reference = thread.current_frame().pop_stack_reference();

    if (std::holds_alternative<PrimitiveArrayData>(dst_array_reference->data) &&
        std::holds_alternative<PrimitiveArrayData>(src_array_reference->data)) {
        auto& dst_array = std::get<PrimitiveArrayData>(dst_array_reference->data);
        auto& src_array = std::get<PrimitiveArrayData>(src_array_reference->data);
        arraycopy_primitive(src_array, src_offset, dst_array, dst_offset, length);
    }
    else if (std::holds_alternative<InstanceArrayData>(dst_array_reference->data) &&
             std::holds_alternative<InstanceArrayData>(src_array_reference->data)) {
        auto& dst_array = std::get<InstanceArrayData>(dst_array_reference->data);
        auto& src_array = std::get<InstanceArrayData>(src_array_reference->data);
        arraycopy_instance(src_array, src_offset, dst_array, dst_offset, length);
    }
    else {
        // In a complete VM this would raise ArrayStoreException.
        throw std::runtime_error("System.arraycopy: incompatible array types");
    }
}

void java_lang_System_currentTimeMillis(VM& vm, Thread& thread) {
    std::chrono::milliseconds ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch());
    thread.current_frame().push_stack(static_cast<int64_t>(ms.count()));
}

void java_lang_System_getProperty(VM& vm, Thread& thread) {
    auto key_reference = thread.current_frame().pop_stack_reference();
    auto& key_native = std::get<StringNativeData>(key_reference->as_instance().native_payload);

    std::string value;
    if (key_native.value == "microedition.locale" ||
        key_native.value == "URL-PPTT" || // temp
        key_native.value == "URL-TEMPLATE-GAME") { // temp
        //value = "en-US";
        //Object* value_obj = vm.heap().new_interned_string(value);
        //thread.current_frame().push_stack(value_obj);
        thread.current_frame().push_stack(nullptr);
    }
    else {
        throw std::runtime_error(std::format("System.getProperty: unknown property key '{}'", key_native.value));
    }

}

void java_lang_Thread_sleep(VM& vm, Thread& thread) {
    auto millis = thread.current_frame().pop_stack_int64();
    // TODO(Kostu): impl
}

void java_lang_Thread_start(VM& vm, Thread& thread) {
    auto thread_reference = thread.current_frame().pop_stack_reference();
    auto& thread_instance = thread_reference->as_instance();
    
    auto& new_thread = vm.create_thread();
    auto run_method = thread_instance.type.find_method("run", "()V");
    Value thread_ref_value = thread_reference;
    new_thread.push_frame(*run_method, std::span{ &thread_ref_value, 1 });
}

void java_lang_Throwable_init(VM& vm, Thread& thread) {
    auto throwable_reference = thread.current_frame().pop_stack_reference();
    auto& throwable_instance = throwable_reference->as_instance();
    
    auto& throwable_class = vm.class_loader().load("java/lang/Throwable");

    ThrowableNativeData native_data;
    for (int i = thread.frames().size() - 1; i >= 0; --i) {
        const auto& frame = thread.frames()[i];
        if (frame.owner().is_subclass_of(throwable_class)) continue;
        ThrowableNativeData::StackTraceElement element{
            .method = &frame.method()
        };
        native_data.stack_trace.push_back(element);
    }
    throwable_instance.native_payload = native_data;
}

void javax_microedition_lcdui_Canvas_flush(VM& vm, Thread& thread) {
    thread.current_frame().pop_stack(); // this
    vm.display()->flush();
}

void javax_microedition_lcdui_Canvas_getHeight(VM& vm, Thread& thread) {
    thread.current_frame().pop_stack(); // this
    int32_t height = vm.display()->height();
    thread.current_frame().push_stack(height);
}

void javax_microedition_lcdui_Canvas_getWidth(VM& vm, Thread& thread) {
    thread.current_frame().pop_stack(); // this
    int32_t width = vm.display()->width();
    thread.current_frame().push_stack(width);
}

void javax_microedition_lcdui_Font_init(VM& vm, Thread& thread) {
    thread.current_frame().pop_stack(); // this
    // TODO(Kostu): implement font initialization
}

void javax_microedition_lcdui_Graphics_drawImageNative(VM& vm, Thread& thread) {
    auto y = thread.current_frame().pop_stack_int32();
    auto x = thread.current_frame().pop_stack_int32();
    auto img_reference = thread.current_frame().pop_stack_reference();
    auto gfx_reference = thread.current_frame().pop_stack_reference();

    auto& img_native = std::get<ImageNativeData>(img_reference->as_instance().native_payload);
    auto& gfx_native = std::get<GraphicsNativeData>(gfx_reference->as_instance().native_payload);

    SDL_Rect dst_rect{
        .x = x, .y = y,
        .w = img_native.sdl_surface->w, .h = img_native.sdl_surface->h
    };
    SDL_BlitSurface(img_native.sdl_surface, nullptr, gfx_native.sdl_surface, &dst_rect);
}

void javax_microedition_lcdui_Graphics_drawRectNative(VM& vm, Thread& thread) {
    auto height = thread.current_frame().pop_stack_int32();
    auto width = thread.current_frame().pop_stack_int32();
    auto y = thread.current_frame().pop_stack_int32();
    auto x = thread.current_frame().pop_stack_int32();
    auto gfx_reference = thread.current_frame().pop_stack_reference();

    auto& gfx_instance = gfx_reference->as_instance();
    auto& gfx_native = std::get<GraphicsNativeData>(gfx_instance.native_payload);
    auto* color_field = gfx_instance.type.find_field("color", "I");
    auto color = std::get<int32_t>(gfx_instance.fields[color_field->slot]);
    SDL_SetRenderDrawColor(gfx_native.sdl_renderer,
        (color >> 16) & 0xFF,
        (color >> 8) & 0xFF,
        color & 0xFF,
        (color >> 24) & 0xFF);

    const SDL_FRect rect{
        .x = static_cast<float>(x), .y = static_cast<float>(y),
        .w = static_cast<float>(width), .h = static_cast<float>(height)
    };
    SDL_RenderRect(gfx_native.sdl_renderer, &rect);
    SDL_FlushRenderer(gfx_native.sdl_renderer);
}

void javax_microedition_lcdui_Graphics_drawRegion(VM& vm, Thread& thread) {
    auto anchor = thread.current_frame().pop_stack_int32();
    auto y_dest = thread.current_frame().pop_stack_int32();
    auto x_dest = thread.current_frame().pop_stack_int32();
    auto transform = thread.current_frame().pop_stack_int32();
    auto height = thread.current_frame().pop_stack_int32();
    auto width = thread.current_frame().pop_stack_int32();
    auto y_src = thread.current_frame().pop_stack_int32();
    auto x_src = thread.current_frame().pop_stack_int32();
    auto img_reference = thread.current_frame().pop_stack_reference();
    auto gfx_reference = thread.current_frame().pop_stack_reference();

    auto& img_native = std::get<ImageNativeData>(img_reference->as_instance().native_payload);
    auto& gfx_native = std::get<GraphicsNativeData>(gfx_reference->as_instance().native_payload);

    SDL_Rect src_rect{
        .x = x_src, .y = y_src,
        .w = width, .h = height
    };
    SDL_Rect dst_rect{
        .x = x_dest, .y = y_dest,
        .w = width, .h = height
    };

    enum Anchor {
        HCENTER = 1,
        VCENTER = 2,
        LEFT = 4,
        RIGHT = 8,
        TOP = 16,
        BOTTOM = 32,
        BASELINE = 64
    };

    if ((anchor & RIGHT) != 0) {
        dst_rect.x -= width;
    }
    else if ((anchor & HCENTER) != 0) {
        dst_rect.x -= width / 2;
    }

    if ((anchor & BOTTOM) != 0) {
        dst_rect.y -= height;
    }
    else if ((anchor & VCENTER) != 0) {
        dst_rect.y -= height / 2;
    }

    enum Transform {
        NONE          = 0b000,
        ROT_90        = 0b101,
        ROT_180       = 0b011,
        ROT_270       = 0b110,
        MIRROR        = 0b010,
        MIRROT_ROT90  = 0b111,
        MIRROT_ROT180 = 0b001,
        MIRROT_ROT270 = 0b100
    };

    SDL_Surface* surface_copy = SDL_DuplicateSurface(img_native.sdl_surface);

    if (transform == MIRROR || transform == MIRROT_ROT90 || transform == MIRROT_ROT180 || transform == MIRROT_ROT270) {
        SDL_FlipSurface(surface_copy, SDL_FLIP_HORIZONTAL);
    }

    SDL_Surface* rotated_surface = nullptr;
    bool rotated = false;
    if (transform == ROT_90 || transform == MIRROT_ROT90) {
        rotated_surface = SDL_RotateSurface(surface_copy, 90);
        rotated = true;
    }
    if (transform == ROT_180 || transform == MIRROT_ROT180) {
        rotated_surface = SDL_RotateSurface(surface_copy, 180);
        rotated = true;
    }
    if (transform == ROT_270 || transform == MIRROT_ROT270) {
        rotated_surface = SDL_RotateSurface(surface_copy, 270);
        rotated = true;
    }

    SDL_BlitSurface(rotated ? rotated_surface : surface_copy, &src_rect, gfx_native.sdl_surface, &dst_rect);
    
    if (rotated) {
        SDL_DestroySurface(rotated_surface);
    }
    SDL_DestroySurface(surface_copy);
}

void javax_microedition_lcdui_Graphics_drawStringNative(VM& vm, Thread& thread) {
    auto y = thread.current_frame().pop_stack_int32();
    auto x = thread.current_frame().pop_stack_int32();
    auto str_reference = thread.current_frame().pop_stack_reference();
    auto gfx_reference = thread.current_frame().pop_stack_reference();

    auto& str_native = std::get<StringNativeData>(str_reference->as_instance().native_payload);
    auto& gfx_instance = gfx_reference->as_instance();
    auto& gfx_native = std::get<GraphicsNativeData>(gfx_instance.native_payload);
    
    // TODO(Kostu): set color once
    auto* color_field = gfx_instance.type.find_field("color", "I");
    auto color = std::get<int32_t>(gfx_instance.fields[color_field->slot]);
    SDL_SetRenderDrawColor(gfx_native.sdl_renderer,
        (color >> 16) & 0xFF,
        (color >> 8) & 0xFF,
        color & 0xFF,
        (color >> 24) & 0xFF);

    SDL_RenderDebugText(gfx_native.sdl_renderer,
                        static_cast<float>(x), static_cast<float>(y),
                        str_native.value.c_str());
    SDL_FlushRenderer(gfx_native.sdl_renderer);
}

void javax_microedition_lcdui_Graphics_fillRect(VM& vm, Thread& thread) {
    auto height = thread.current_frame().pop_stack_int32();
    auto width = thread.current_frame().pop_stack_int32();
    auto y = thread.current_frame().pop_stack_int32();
    auto x = thread.current_frame().pop_stack_int32();
    auto gfx_reference = thread.current_frame().pop_stack_reference();

    auto& gfx_instance = gfx_reference->as_instance();
    auto& gfx_native = std::get<GraphicsNativeData>(gfx_instance.native_payload);

    auto* color_field = gfx_instance.type.find_field("color", "I");
    auto color = std::get<int32_t>(gfx_instance.fields[color_field->slot]);
    SDL_SetRenderDrawColor(gfx_native.sdl_renderer,
        (color >> 16) & 0xFF,
        (color >> 8) & 0xFF,
        color & 0xFF,
        (color >> 24) & 0xFF);
    
    const SDL_FRect rect{
        .x = static_cast<float>(x), .y = static_cast<float>(y),
        .w = static_cast<float>(width), .h = static_cast<float>(height)
    };
    SDL_RenderFillRect(gfx_native.sdl_renderer, &rect);
    SDL_FlushRenderer(gfx_native.sdl_renderer);
}

void javax_microedition_lcdui_Graphics_init(VM& vm, Thread& thread) {
    auto gfx_reference = thread.current_frame().pop_stack_reference();

    auto& gfx_instance = gfx_reference->as_instance();
    GraphicsNativeData native_data{
        .sdl_renderer = SDL_CreateSoftwareRenderer(vm.display()->framebuffer()),
        .sdl_surface = vm.display()->framebuffer()
    };
    gfx_instance.native_payload = native_data;
}

void javax_microedition_lcdui_Graphics_init_Image(VM& vm, Thread& thread) {
    auto img_reference = thread.current_frame().pop_stack_reference();
    auto gfx_reference = thread.current_frame().pop_stack_reference();

    auto& img_native = std::get<ImageNativeData>(img_reference->as_instance().native_payload);
    GraphicsNativeData native_data{
        .sdl_renderer = SDL_CreateSoftwareRenderer(img_native.sdl_surface),
        .sdl_surface = img_native.sdl_surface
    };
    gfx_reference->as_instance().native_payload = native_data;
}

void javax_microedition_lcdui_Image_createImage_byte_array(VM& vm, Thread& thread) {
    auto size = thread.current_frame().pop_stack_int32();
    auto offset = thread.current_frame().pop_stack_int32();
    auto byte_array_reference = thread.current_frame().pop_stack_reference();
    
    auto& byte_array = byte_array_reference->as_primitive_array();
    if (offset < 0 || size < 0 || offset + size > byte_array.length()) {
        // In a complete VM this would raise ArrayIndexOutOfBoundsException.
        throw std::runtime_error("Image.createImage: offset and size out of bounds");
    }
    auto& elements = std::get<std::vector<int8_t>>(byte_array.elements);

    int width, height, channels;
    auto pixels = stbi_load_from_memory(
        reinterpret_cast<const stbi_uc*>(elements.data()) + offset, size, &width, &height, &channels, 4);
    for (int i = 0; i < width * height; ++i) {
        uint8_t* pixel = reinterpret_cast<uint8_t*>(pixels) + i * 4;
        std::swap(pixel[0], pixel[2]);
    }
    ImageNativeData native_data{
        .sdl_surface = SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_ARGB8888, pixels, width * 4)
    };
    auto* img_obj = vm.heap().new_instance(vm.class_loader().load("javax/microedition/lcdui/Image"));
    img_obj->as_instance().native_payload = native_data;
    thread.current_frame().push_stack(img_obj);
}

void javax_microedition_lcdui_Image_createImage_InputStream(VM& vm, Thread& thread) {
    auto stream_reference = thread.current_frame().pop_stack_reference();

    auto& stream_native = std::get<ResourceInputStreamNativeData>(stream_reference->as_instance().native_payload);

    int width, height, channels;
    auto pixels = stbi_load_from_memory(
        stream_native.buffer.data(), static_cast<int>(stream_native.buffer.size()), &width, &height, &channels, 4);

    for (int i = 0; i < width * height; ++i) {
        uint8_t* pixel = reinterpret_cast<uint8_t*>(pixels) + i * 4;
        std::swap(pixel[0], pixel[2]);
    }

    ImageNativeData native_data{
        .sdl_surface = SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_ARGB8888, pixels, width * 4)
    };

    auto* img_obj = vm.heap().new_instance(vm.class_loader().load("javax/microedition/lcdui/Image"));
    img_obj->as_instance().native_payload = native_data;
    thread.current_frame().push_stack(img_obj);
}

void javax_microedition_lcdui_Image_getHeight(VM& vm, Thread& thread) {
    auto img_reference = thread.current_frame().pop_stack_reference();

    auto& img_native = std::get<ImageNativeData>(img_reference->as_instance().native_payload);
    int32_t height = static_cast<int32_t>(img_native.sdl_surface->h);
    thread.current_frame().push_stack(height);
}

void javax_microedition_lcdui_Image_getRGB(VM& vm, Thread& thread) {
    auto height = thread.current_frame().pop_stack_int32();
    auto width = thread.current_frame().pop_stack_int32();
    auto y = thread.current_frame().pop_stack_int32();
    auto x = thread.current_frame().pop_stack_int32();
    auto scan_length = thread.current_frame().pop_stack_int32();
    auto offset = thread.current_frame().pop_stack_int32();
    auto rgb_array_reference = thread.current_frame().pop_stack_reference();
    auto img_reference = thread.current_frame().pop_stack_reference();

    auto& rgb_data = rgb_array_reference->as_primitive_array();
    auto& img_native = std::get<ImageNativeData>(img_reference->as_instance().native_payload);

    if (SDL_MUSTLOCK(img_native.sdl_surface)) {
        SDL_LockSurface(img_native.sdl_surface);
    }
    for (int row = 0; row < height; ++row) {
        auto* src = reinterpret_cast<const Uint32*>(
            static_cast<const Uint8*>(
                img_native.sdl_surface->pixels) + (y + row) * img_native.sdl_surface->pitch);
        for (int col = 0; col < width; ++col) {
            int dst = offset + row * scan_length + col; // scanlength may be negative
            rgb_data.set(dst, static_cast<int32_t>(src[x + col]));
        }
    }
    if (SDL_MUSTLOCK(img_native.sdl_surface)) {
        SDL_UnlockSurface(img_native.sdl_surface);
    }
}

void javax_microedition_lcdui_Image_getWidth(VM& vm, Thread& thread) {
    auto img_reference = thread.current_frame().pop_stack_reference();

    auto& img_native = std::get<ImageNativeData>(img_reference->as_instance().native_payload);
    int32_t width = static_cast<int32_t>(img_native.sdl_surface->w);
    thread.current_frame().push_stack(width);
}

void javax_microedition_lcdui_Image_init(VM& vm, Thread& thread) {
    auto height = thread.current_frame().pop_stack_int32();
    auto width = thread.current_frame().pop_stack_int32();
    auto img_reference = thread.current_frame().pop_stack_reference();
    
    ImageNativeData native_data{
        .sdl_surface = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_ARGB8888)
    };
    img_reference->as_instance().native_payload = native_data;
}

void javax_microedition_rms_RecordStore_addRecord(VM& vm, Thread& thread) {
    auto size = thread.current_frame().pop_stack_int32();
    auto offset = thread.current_frame().pop_stack_int32();
    auto data_array_reference = thread.current_frame().pop_stack_reference();
    auto record_store_reference = thread.current_frame().pop_stack_reference();

    auto& data_array = data_array_reference->as_primitive_array();
    auto& record_store_native = std::get<RecordStoreNativeData>(record_store_reference->as_instance().native_payload);
    
    if (offset < 0 || size < 0 || offset + size > data_array.length()) {
        // In a complete VM this would raise ArrayIndexOutOfBoundsException.
        throw std::runtime_error("RecordStore.addRecord: offset and size out of bounds");
    }

    auto& elements = std::get<std::vector<int8_t>>(data_array.elements);
    int32_t record_id = record_store_native.record_store->add_record(
        std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(elements.data()) + offset, size));
    thread.current_frame().push_stack(record_id);
}

void javax_microedition_rms_RecordStore_getNumRecords(VM& vm, Thread& thread) {
    auto record_store_reference = thread.current_frame().pop_stack_reference();

    auto& record_store_native = std::get<RecordStoreNativeData>(record_store_reference->as_instance().native_payload);
    int32_t num_records = static_cast<int32_t>(record_store_native.record_store->size());
    thread.current_frame().push_stack(num_records);
}

void javax_microedition_rms_RecordStore_openRecordStore(VM& vm, Thread& thread) {
    auto create_if_necessary = thread.current_frame().pop_stack_int32();
    auto name_reference = thread.current_frame().pop_stack_reference();

    auto& name_native = std::get<StringNativeData>(name_reference->as_instance().native_payload);

    auto* record_store_obj = vm.heap().new_instance(vm.class_loader().load("javax/microedition/rms/RecordStore"));
    
    auto* record_store = vm.record_store_manager().open_record_store(name_native.value, create_if_necessary != 0);
    if (record_store == nullptr) {
        thread.throw_exception(vm, "javax/microedition/rms/RecordStoreNotFoundException", std::format("RecordStore '{}' not found", name_native.value));
        return;
    }
    
    RecordStoreNativeData native_data{
        .record_store = record_store
    };
    record_store_obj->as_instance().native_payload = native_data;
    thread.current_frame().push_stack(record_store_obj);
}

void javax_microedition_rms_RecordStore_setRecord(VM& vm, Thread& thread) {
    auto size = thread.current_frame().pop_stack_int32();
    auto offset = thread.current_frame().pop_stack_int32();
    auto data_array_reference = thread.current_frame().pop_stack_reference();
    auto record_id = thread.current_frame().pop_stack_int32();
    auto record_store_reference = thread.current_frame().pop_stack_reference();

    auto& data_array = data_array_reference->as_primitive_array();
    auto& record_store_native = std::get<RecordStoreNativeData>(record_store_reference->as_instance().native_payload);

    if (offset < 0 || size < 0 || offset + size > data_array.length()) {
        // In a complete VM this would raise ArrayIndexOutOfBoundsException.
        throw std::runtime_error("RecordStore.addRecord: offset and size out of bounds");
    }

    auto& elements = std::get<std::vector<int8_t>>(data_array.elements);
    record_store_native.record_store->set_record(
        record_id, std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(elements.data()) + offset, size));
}

}

NativeMethods::NativeMethods() {
    storage_.insert({
        { "com/kostu96/gjvm/io/ResourceInputStream.init(Ljava/lang/String;)V",
           com_kostu96_gjvm_io_ResourceInputStream_init },
        { "com/kostu96/gjvm/io/ResourceInputStream.read()I",
           com_kostu96_gjvm_io_ResourceInputStream_read },

        { "java/lang/Class.forName(Ljava/lang/String;)Ljava/lang/Class;", java_lang_Class_forName },
        { "java/lang/Class.getName()Ljava/lang/String;", java_lang_Class_getName },
        { "java/lang/Object.getClass()Ljava/lang/Class;", java_lang_Object_getClass },
        { "java/lang/String.charAt(I)C", java_lang_String_charAt },
        { "java/lang/String.equalsNative(Ljava/lang/String;)Z", java_lang_String_equalsNative },
        { "java/lang/String.indexOf(II)I", java_lang_String_indexOf },
        { "java/lang/String.init([BII)V", java_lang_String_init_byte_array },
        { "java/lang/String.init(Ljava/lang/StringBuffer;)V", java_lang_String_init_StringBuffer },
        { "java/lang/String.init([CII)V", java_lang_String_init_char_array },
        { "java/lang/String.lastIndexOf(I)I", java_lang_String_lastIndexOf },
        { "java/lang/String.replace(CC)Ljava/lang/String;", java_lang_String_replace },
        { "java/lang/String.substringNative(II)Ljava/lang/String;", java_lang_String_substringNative },
        { "java/lang/String.toUpperCase()Ljava/lang/String;", java_lang_String_toUpperCase },
        { "java/lang/StringBuffer.append(Ljava/lang/String;)Ljava/lang/StringBuffer;", java_lang_StringBuffer_append },
        { "java/lang/StringBuffer.init()V", java_lang_StringBuffer_init },
        { "java/lang/System.arraycopy(Ljava/lang/Object;ILjava/lang/Object;II)V", java_lang_System_arraycopy },
        { "java/lang/System.currentTimeMillis()J", java_lang_System_currentTimeMillis },
        { "java/lang/System.getProperty(Ljava/lang/String;)Ljava/lang/String;", java_lang_System_getProperty },
        { "java/lang/Thread.sleep(J)V", java_lang_Thread_sleep },
        { "java/lang/Thread.start()V", java_lang_Thread_start },
        { "java/lang/Throwable.init()V", java_lang_Throwable_init },
        
        { "javax/microedition/lcdui/Canvas.flush()V", javax_microedition_lcdui_Canvas_flush },
        { "javax/microedition/lcdui/Canvas.getHeight()I", javax_microedition_lcdui_Canvas_getHeight },
        { "javax/microedition/lcdui/Canvas.getWidth()I", javax_microedition_lcdui_Canvas_getWidth },
        { "javax/microedition/lcdui/Font.init()V", javax_microedition_lcdui_Font_init },
        { "javax/microedition/lcdui/Graphics.drawImageNative(Ljavax/microedition/lcdui/Image;II)V",
           javax_microedition_lcdui_Graphics_drawImageNative },
        { "javax/microedition/lcdui/Graphics.drawRectNative(IIII)V", javax_microedition_lcdui_Graphics_drawRectNative },
        { "javax/microedition/lcdui/Graphics.drawRegion(Ljavax/microedition/lcdui/Image;IIIIIIII)V",
           javax_microedition_lcdui_Graphics_drawRegion },
        { "javax/microedition/lcdui/Graphics.drawStringNative(Ljava/lang/String;II)V",
           javax_microedition_lcdui_Graphics_drawStringNative },
        { "javax/microedition/lcdui/Graphics.fillRect(IIII)V", javax_microedition_lcdui_Graphics_fillRect },
        { "javax/microedition/lcdui/Graphics.init()V", javax_microedition_lcdui_Graphics_init },
        { "javax/microedition/lcdui/Graphics.init(Ljavax/microedition/lcdui/Image;)V",
           javax_microedition_lcdui_Graphics_init_Image },
        { "javax/microedition/lcdui/Image.createImage([BII)Ljavax/microedition/lcdui/Image;",
           javax_microedition_lcdui_Image_createImage_byte_array },
        { "javax/microedition/lcdui/Image.createImage(Ljava/io/InputStream;)Ljavax/microedition/lcdui/Image;",
           javax_microedition_lcdui_Image_createImage_InputStream },
        { "javax/microedition/lcdui/Image.getHeight()I", javax_microedition_lcdui_Image_getHeight },
        { "javax/microedition/lcdui/Image.getRGB([IIIIIII)V", javax_microedition_lcdui_Image_getRGB },
        { "javax/microedition/lcdui/Image.getWidth()I", javax_microedition_lcdui_Image_getWidth },
        { "javax/microedition/lcdui/Image.init(II)V", javax_microedition_lcdui_Image_init },
        { "javax/microedition/rms/RecordStore.addRecord([BII)I", javax_microedition_rms_RecordStore_addRecord },
        { "javax/microedition/rms/RecordStore.getNumRecords()I", javax_microedition_rms_RecordStore_getNumRecords },
        { "javax/microedition/rms/RecordStore.openRecordStore(Ljava/lang/String;Z)Ljavax/microedition/rms/RecordStore;",
           javax_microedition_rms_RecordStore_openRecordStore },
        { "javax/microedition/rms/RecordStore.setRecord(I[BII)V", javax_microedition_rms_RecordStore_setRecord }
    });
}

const NativeMethods::Callback* NativeMethods::find(std::string_view class_name,
                                                   std::string_view name,
                                                   std::string_view descriptor) const {
    std::string key = std::string(class_name) + "." + std::string(name) + std::string(descriptor);
    auto it = storage_.find(key);
    if (it != storage_.end()) {
        return &it->second;
    }

    return nullptr;
}
