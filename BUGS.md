# Known bugs

## Silent wrong behavior

1. **`bipush`/`sipush` don't sign-extend** (`source/runtime/interpreter.cpp`, `op_bipush`/`op_sipush`).
   The operand is read with `pop_code_u8()`/`pop_code_u16()` and widened unsigned, so
   `bipush -5` pushes 251 and `sipush -1000` pushes 64536. Every small negative constant in game
   code is wrong. Fix: cast through `int8_t`/`int16_t`.

2. **Backward `ifnull`/`ifnonnull` jumps go forward** (`source/runtime/interpreter.cpp`,
   `op_ifnull`/`op_ifnonnull`). Unlike every other branch, the offset isn't cast to `int16_t`, so
   a backward jump lands ~64 KB ahead. Loops like `while (node != null)` break.

3. **`drawRegion` draws the wrong sprite for any transform** (`source/runtime/native_methods.cpp`,
   `javax_microedition_lcdui_Graphics_drawRegion`). It flips/rotates the *whole* image and then
   cuts out `src_rect` at the original coordinates, which on a sprite sheet is a different frame.
   It should extract the region first, then transform it, and swap width/height for 90/270. It
   also duplicates the whole image surface on every draw call.

4. **Non-ASCII strings break.** `StringNativeData::value` is a `std::string`, so `charAt`/`indexOf`/
   `lastIndexOf` return negative values for bytes >= 0x80 (MSVC `char` is signed), and chars above
   0xFF are truncated. Constant-pool strings are stored as raw MUTF-8, so `length()` is wrong for
   multi-byte characters. Likely affects the Polish `.lng` text. Storing `std::u16string` (with the
   commented-out `decode_modified_utf8` in `class_file.cpp`) fixes both.

5. **`Thread.sleep` does nothing** (`java_lang_Thread_sleep` in `native_methods.cpp`). A normal
   MIDlet loop (`update(); repaint(); serviceRepaints(); sleep(50)`) runs uncapped, so game speed
   depends on interpreter speed.

## Crash / undefined behavior

6. **`aaload`/`aastore` don't check bounds** (`source/runtime/interpreter.cpp`). `elements[index]`
   is raw vector indexing, so a bad index corrupts the heap. Primitive arrays do check, but throw a
   C++ `std::out_of_range` instead of `ArrayIndexOutOfBoundsException`.

7. **`idiv`/`irem` with `INT_MIN / -1`** is a hardware fault on x86; Java defines the result
   (`INT_MIN` and `0`). `iadd`/`imul`/`ineg` overflow is also technically undefined in C++ (it
   wraps on MSVC in practice).

8. **The thread list can reallocate while `VM::run` loops over it** (`source/runtime/vm.cpp`).
   `Thread.start` -> `VM::create_thread` -> `threads_.emplace_back` runs during the range-for over
   `threads_`, which is undefined behavior once the vector reallocates. Iterate by index instead.

9. **Natives dereference null arguments without checking.** For example `Class.forName(null)` or
   `drawImage(null, ...)` crash with an access violation instead of throwing an NPE.

10. **`Image.createImage` doesn't check whether decoding failed** (`native_methods.cpp`). If
    stb_image fails, `pixels` is null and `width`/`height` are uninitialized before the swap loop.
    `createImage(InputStream)` also only works for `ResourceInputStream` (any other stream throws
    `bad_variant_access`) and ignores the stream's current position.

## Java library

11. **`Graphics.drawString` NPEs unless the game called `setFont` first**
    (`java_classes/javax/microedition/lcdui/Graphics.java`). The `font` field starts as null and is
    used unconditionally for TOP/BASELINE anchors.

12. **`Thread.start` only looks for `run()` in the object's own class**
    (`java_lang_Thread_start` in `native_methods.cpp`). If `run` is inherited from an intermediate
    superclass, `find_method` returns null and it is dereferenced.

# Missing pieces

- **Opcodes:** about 70 of the roughly 200 JVM opcodes have no case in
  `source/runtime/interpreter.cpp`. The ones a CLDC game is likely to need first:
  - `l2i` (needed for any `(int)(System.currentTimeMillis() - t)`).
  - `lmul`/`ldiv`/`lrem`/`lshl`/`lshr`/`lushr`/`lor`/`lneg`, `lload`/`laload`.
  - `if_acmpeq`, `swap`, `dup_x2`, `dup2_x1`, `wide`.
  - `jsr`/`ret`: `-target 1.1` compiles `finally` blocks with these.
  - No float/double support at all (loads, stores, arithmetic, conversions, `Float`/`Double`
    constant-pool tags). CLDC 1.0 doesn't need them; CLDC 1.1 does.
- **`invokevirtual` on an abstract class that gets the method from an interface:**
  `Class::resolve_method` only walks superclasses, never superinterfaces, so it fails with
  "method not found".
- **Arrays as objects:** calling a method on an array, or `checkcast`/`instanceof` with an array or
  class mirror as the value, hits `Object::as_instance()` and throws. `checkcast`/`instanceof`
  against an interface or array target is not implemented yet either.
- **Interfaces with a static initializer are rejected at load time** (`Class` ctor). Obfuscated
  MIDlets sometimes keep constant tables in interfaces.
- **Return opcodes are stricter than the spec:** `ireturn`/`lreturn`/`areturn`/`return` require the
  operand stack to hold exactly the result, but the spec allows leftover values. javac output is
  fine; obfuscator output may not be.
- **Inconsistent error types:** `newarray`/`anewarray` with a negative size throw a C++
  `std::runtime_error` (from `Heap`), while `multianewarray` raises
  `java/lang/NegativeArraySizeException`.
