# gothic-jvm — Agent Reference (CLAUDE.md)

> **Audience — agents only.** This file is the technical single-source-of-truth for AI
> coding agents. The human-facing overview and build/run walkthrough live in
> [README.md](README.md). Keep onboarding prose there; keep precise, terse technical facts
> (types, signatures, opcode tables, invariants, gaps) here.
>
> **Maintenance note:** Keep this file current. After any major change (new opcodes, runtime
> components, native callbacks, build/test layout, API renames), update the relevant sections
> so agents don't have to re-read every file. If the change is user-visible, update README.md too.

## What this is

A toy/educational **Java Virtual Machine** in modern **C++23**. It parses `.class` files,
builds a runtime model of classes, and interprets bytecode. Only a subset of opcodes and a
handful of native methods are implemented. The default workload is a J2ME-style MIDlet
(`gothic3thebeginning/HG`).

Standard/runtime library classes (`java.lang.Object`, `java.lang.String`, `javax.microedition.*`,
…) are hand-maintained **`.java` sources** under `java_classes/`, compiled to `.class` by CMake and
loaded off the classpath at runtime. Methods marked `ACC_NATIVE` in them are bound to C++ callbacks
(see [Native callbacks](#native-callbacks)).

- **Language:** C++23 (`cxx_std_23`)
- **Build:** CMake (min 3.28), MSVC/Visual Studio solution generated under `build/`
- **Windowing/rendering:** SDL3 (window + 2D renderer + event loop), via CMake `FetchContent`
  (`GIT_TAG release-3.4.12`, shared lib; DLL copied next to `app`/`app_tests` on Windows).
  Wrapped by `Display` (see [Windowing](#windowing)).
- **Image decoding:** stb_image (`third_party/stb`, vendored header + `stb_impl.cpp` in
  `app_lib`) — decodes PNG resources for the `Image.createImage` native.
- **Tests:** GoogleTest (`third_party/gtest`, submodule), via `gtest_discover_tests`
- **Executable:** `app` (entry `source/main.cpp`); core logic in static lib `app_lib`

## Build & test

```
cmake -S . -B build
cmake --build build
ctest --test-dir build        # or run the app_tests target
```

`CMakeLists.txt` fetches/builds **SDL3** (before defining `app_lib`), links it into `app_lib`
as `SDL3::SDL3` (PUBLIC, so `app` and `app_tests` inherit it), and on Windows copies `SDL3.dll`
next to both binaries (POST_BUILD). It also `add_subdirectory(java_classes)`, which uses
`find_package(Java)` + a `javac` custom command (`-source 1.3 -target 1.1`) to compile the
runtime `.java` sources into `build/java_classes/` (target `java_classes`, on which `app`
depends). The only test, `tests/test_binary_reader.cpp`, builds its inputs in memory.

### Runtime data / classpath

The classpath is assembled from the **current working directory**:

1. `VM` ctor adds `<cwd>/java_classes` only (no eager class load; loading is deferred to `run`).
2. `main.cpp` adds either the CLI-provided classpath entries, or (no extra args)
   `<cwd>/gothic3thebeginning`.

On-disk assets:
- `java_classes/` (repo root) — **all** runtime library classes, kept as **`.java` sources** and
  compiled by CMake into `build/java_classes/`. All 54 sources on disk are listed in
  `java_classes/CMakeLists.txt` (the earlier duplicate `java/io/OutputStream` entry has been
  replaced by the previously-missing `java/io/DataOutput.java`):
  `com/kostu96/gjvm/{UnimplementedError}`, `com/kostu96/gjvm/io/ResourceInputStream`,
  `com/kostu96/gjvm/media/BasePlayer`, `com/nokia/mid/ui/FullCanvas`,
  `java/io/{ByteArrayInputStream,ByteArrayOutputStream,DataInput,DataInputStream,InputStream,IOException,OutputStream}`,
  `java/lang/{Class,ClassNotFoundException,Error,Exception,Integer,NullPointerException,Object,Runnable,Runtime,RuntimeException,String,StringBuffer,System,Thread,Throwable,VirtualMachineError}`,
  `java/util/{Hashtable,Random,Stack,Vector}`,
  `javax/microedition/lcdui/{Canvas,Command,CommandListener,Display,Displayable,Font,Graphics,Image}`,
  `javax/microedition/media/{Control,Controllable,Manager,MediaException,Player,PlayerListener}`,
  `javax/microedition/midlet/{MIDlet,MIDletStateChangeException}`,
  `javax/microedition/rms/{InvalidRecordIDException,RecordStore,RecordStoreException,RecordStoreFullException,RecordStoreNotFoundException,RecordStoreNotOpenException}`.
  Unimplemented library methods throw `com/kostu96/gjvm/UnimplementedError` (a
  `VirtualMachineError`) rather than silently returning. `java/lang/Thread` declares the MIDP
  priority constants (`MIN_PRIORITY = 0`, `NORM_PRIORITY = 1`, `MAX_PRIORITY = 2`) and both
  `start()` and `sleep(long)` are `native`; the remaining `java.lang.Thread` API
  (`currentThread`, `join`, `interrupt`, `setPriority`, `yield`, …) is commented out.
- There is no vendored `.class` pool: every class the VM loads must be either a compiled
  `java_classes/` source or supplied on the runtime classpath. The CLDC-ish `java/io` +
  `java/util` subset above is present; anything else (`java/util/{Calendar,Date,Timer,…}`,
  `javax/microedition/io/*`, `java/lang/{IndexOutOfBoundsException,ArrayIndexOutOfBoundsException,
  IllegalArgumentException,ArithmeticException,IncompatibleClassChangeError,
  IllegalMonitorStateException,NegativeArraySizeException,…}`) is still
  **missing** and is being added as `.java` sources over time — a MIDlet that needs one will fail
  to load it until it is ported.
  **Latent trap:** the javac step passes no `-bootclasspath`, so sources compile fine against the
  host JDK's `java.lang` even when the class has no `java_classes/` source — e.g.
  `ByteArrayInputStream`/`DataInputStream`/`InputStream`/`OutputStream` `throw new
  IndexOutOfBoundsException()`, `Vector`/`Graphics` `throw new IllegalArgumentException(...)`, and
  `Thread::throw_exception` names `java/lang/ArithmeticException`,
  `java/lang/IncompatibleClassChangeError`, `java/lang/IllegalMonitorStateException` and
  `java/lang/NegativeArraySizeException`. Each of those only fails at **runtime**, when the
  `ClassLoader` cannot resolve the class off the classpath.
- `gothic3thebeginning/` — the MIDlet workload (`HG.class` default main class, obfuscated
  single-letter classes, `.mid`/`.mdl`/`.lng` data, `icon.png`/`s00.png`/`s01.png`, `META-INF/`).
  **Never committed** — it is external game data that must be supplied from outside the repo at
  `<cwd>/gothic3thebeginning`. `main.cpp` currently hardcodes it as the default classpath entry to
  ease development; the plan is to pass the MIDlet path as a command-line argument instead.
- `build/java_classes/` — the javac output for the `<cwd>/java_classes` classpath entry when running
  from `build/`. `build/gothic3thebeginning/` is the externally-supplied MIDlet data placed next to
  the binary by hand. Both live under the git-ignored `build/` tree.

## Directory layout

```
source/
  main.cpp                      # entry: open Display; VM vm; add classpath; run vm.run on a jthread; window loop (clear/render/present)
  class_loader/
    class_file.{hpp,cpp}        # ClassFile: raw parse of constant pool, fields, methods, Code attr, MUTF-8 decode
    constant_pool_entry.hpp     # ConstantPoolEntry variant (Utf8/Integer/Long/Class/String/refs/NameAndType)
    class_loader.{hpp,cpp}      # ClassLoader: classpath resolve + cache; array classes via load_array
  platform/
    display.{hpp,cpp}           # Display: owns SDL_Window + SDL_Renderer + framebuffer_ surface; process_events/clear/present; flush/render blit framebuffer -> window
    record_store.{hpp,cpp}      # RecordStore: named in-memory record list (add_record/size) backing MIDP RMS
    record_store_manager.{hpp,cpp} # RecordStoreManager: name -> RecordStore map; open_record_store(name, create)
  runtime/
    vm.{hpp,cpp}                # VM: owns NativeMethods/ClassLoader/Heap/Interpreter + threads_; bootstrap state machine
    thread.{hpp,cpp}            # Thread: a green thread = an explicit call stack (vector<Frame>)
    class.{hpp,cpp}             # Class/Method/Field; CP resolution; ensure_initialized; binds ACC_NATIVE callbacks
    native_methods.{hpp,cpp}    # NativeMethods: "<class>.<name><descriptor>" -> C++ callback registry
    interpreter.{hpp,cpp}       # budgeted dispatch loop: run(Thread&, num_instructions) / invoke(Thread&, Method)
    frame.{hpp,cpp}             # Frame: locals, operand stack, pc, code readers; movable
    heap.{hpp,cpp}              # Heap: instances/arrays + interned Strings + canonical Class mirrors
    object.{hpp,cpp}            # Object = variant<InstanceData, PrimitiveArrayData, InstanceArrayData, ClassMirrorData> + Monitor
    opcodes.hpp                 # op_* bytecode opcode constants
    value.hpp                   # Value = variant<monostate,int32,int64,float,double,Object*>
    runtime_constant_pool_entry.hpp  # resolved CP cache types (Class/String/Field/Method/InterfaceMethod)
  utils/
    binary_reader.{hpp,cpp}     # big-endian u8/u16/u32, string/bytes, bounds-checked
tests/                          # CMakeLists.txt, test_binary_reader.cpp
java_classes/                   # all runtime library classes (.java, compiled by CMake); gothic3thebeginning MIDlet data is external
third_party/gtest/              # vendored GoogleTest (submodule)
third_party/stb/                # vendored stb_image (stb_image.h + stb_impl.cpp) for PNG decode
build/                          # generated VS solution/projects + build/java_classes (javac output) + externally-supplied gothic3thebeginning
```

## Architecture & flow

> **Execution model: green threads on an explicit frame stack.** The interpreter is *stackless
> and budgeted*: each `Thread` owns its own call stack (`std::vector<Frame>`), and
> `Interpreter::run` executes a bounded number of instructions against the top frame and returns.
> `VM::run` round-robins **every** live thread in `threads_`, giving each a 1000-instruction quantum
> per loop iteration — a rudimentary cooperative scheduler. `Thread.start()` spawns additional
> green threads (see [Native callbacks](#native-callbacks)); `Thread` now carries an (unused)
> `id_` + `State` enum, but there is still no yielding, blocking, priorities, or thread-state
> transitions.

1. `main.cpp` (`args <main_class> [<class_path_entry>...]`) opens the SDL3 `Display` (240x320
   logical, scale 2 -> 480x640 window + renderer), default-constructs a `VM`, calls
   `set_main_class` and `set_display`, and configures the classpath (default main class `HG`;
   no extra args -> classpath `<cwd>/gothic3thebeginning`, else each extra arg is an entry). It
   runs `vm.run(stop_token)` on a **background `std::jthread`** (SDL must own the thread that
   created the window/pumps events, and a MIDlet's `startApp()` may never return) and spins the
   window event/render loop on the main thread (`process_events` -> `clear(255,255,255)` ->
   `render()` -> `present()`, where `render()` blits the framebuffer to the window). The window
   loop also exits when the JVM thread's lambda finishes (an `std::atomic_flag finished` it sets on
   exit), e.g. after an uncaught exception. On window close, the `std::jthread` destructor requests
   stop (via the `std::stop_token` `VM::run` polls) and joins the JVM thread; the lambda prints any
   escaping exception to stderr.
2. `VM` ctor wires its owned `NativeMethods` into the `ClassLoader` and adds `<cwd>/java_classes`.
   It does **not** eagerly load or initialize any class.
3. `VM::run(std::stop_token)` is a **bootstrap state machine** driving a `while (true)` loop that
   returns as soon as `stop_token.stop_requested()` (checked at the top of each iteration). It
   emplaces one `Thread` into `threads_`, loads `java/lang/String` (registered with the heap via
   `Heap::set_string_class` so literals can be interned) and the main class, then each iteration
   runs *every* non-terminated thread for 1000 instructions (`interpreter_.run(thread, 1000)`) while
   advancing phases on the main thread, each guarded by `Thread::is_terminated()` (frame stack
   drained empty): `Boot` inits `String`; `Phase1` inits the main class; `Phase2` `new_instance`s
   the MIDlet and pushes its `<init>()V`; `Phase3` pushes `startApp()V`; `Phase4` is terminal (its
   `return` is commented out, so the loop keeps spinning to service any threads spawned via
   `Thread.start` until stop is requested — though it also `return`s early if any thread still
   `has_pending_exception()` after its quantum, i.e. an uncaught exception). Class init and
   lifecycle entries are scheduled as pushed frames, not synchronous C++ calls.
4. `Interpreter` holds a `VM&`. `run(Thread&, num_instructions)` executes up to that many opcodes
   against `thread.current_frame()`, stopping early if the thread terminates (stop is polled by
   `VM::run` between 1000-instruction quanta, not per-instruction). Method calls do **not** recurse
   in C++: `invoke(Thread&, const
   Method&)` runs a native (`Method::native_callback` with `thread.current_frame()`), or for
   bytecode pops `arg_slot_widths.size()` operand entries and `Thread::push_frame`s a new `Frame`.
   `invokevirtual`/`invokeinterface` route through `virtual_dispatch`, which peeks the receiver,
   walks its superclass chain via `find_method`, and calls `invoke`. Returns
   (`ireturn`/`areturn`/`return`) `pop_frame` and push any result onto the caller's stack. After
   each instruction it dispatches any pending exception (see
   [Exception handling](#exception-handling)).
5. Class init is stackless and lazy (see [Class initialization](#class-initialization)).
6. `ClassLoader::load` checks a cache, routes `[`-prefixed names to `load_array`, otherwise
   resolves `binary/name` -> `<entry>/binary/name.class` across classpath entries and constructs
   a `Class` (which recursively loads its super + interfaces).

### Key types
- **Value** (`value.hpp`): JVM slot = `variant<monostate, int32_t, int64_t, float, double, Object*>`.
  `Object*` is the reference type (`nullptr` == null); doubles/longs occupy a single slot.
- **Object** (`object.hpp`): tagged union `variant<InstanceData, PrimitiveArrayData,
  InstanceArrayData, ClassMirrorData>` in `.data`, plus a `Monitor{Thread* owner; uint32_t
  recursion_count}` (used by `monitorenter`/`monitorexit`).
  - `InstanceData`: `Class& type` + `vector<Value> fields` (by field slot) + `native_payload`
    (`NativePayload = variant<monostate, ThrowableNativeData, ResourceInputStreamNativeData,
    StringNativeData, ImageNativeData, GraphicsNativeData, RecordStoreNativeData>`).
    `String`/`StringBuffer` carry `StringNativeData{value}` (raw `std::string`), `ResourceInputStream`
    carries `{buffer, position}`, `Image` carries an `SDL_Surface*`, `Graphics` carries an
    `SDL_Renderer*` + `SDL_Surface*`, `RecordStore` carries a non-owning `RecordStore*` (into the
    `RecordStoreManager`), and any `Throwable` carries `ThrowableNativeData{ vector<StackTraceElement>
    stack_trace }` where `StackTraceElement` is just `{ const Method* method }` (captured at
    construction — see [Native callbacks](#native-callbacks)).
  - `PrimitiveArrayData`: variant of typed element vectors (boolean/byte→int8, char→char16,
    short→int16, int→int32, long→int64, float, double) plus an `ElementType element_type` tag
    (matching JVM `newarray` atype codes 4..11) recorded by the ctor; `get`/`set` widen/narrow to
    `Value` purely from the storage type — `byte`/`short` sign-extend, `char` zero-extends, and
    `boolean` shares the `int8_t` storage but is masked to 0/1 on store.
    The array opcodes check `element_type` before touching the elements.
  - `InstanceArrayData`: `Class& element_type` + `vector<Object*>`.
  - `ClassMirrorData`: the mirrored `Class&` (the `java/lang/Class` object identity).
  - Checked accessors `Object::as_instance()` / `as_primitive_array()` / `as_instance_array()` /
    `as_class_mirror()` return the alternative or throw `std::runtime_error` — used by the
    field/array opcodes and by essentially every native callback instead of raw `std::get_if`.
- **Class** (`Kind`: `Ordinary`, `Array`, `Primitive`): built from a parsed `ClassFile` via
  `Class(const char*, ClassLoader&)`, or synthesized via `Class(std::string, Class* component
  = nullptr)` — non-null component -> `Array`, null -> `Primitive`; both start `Initialized`.
  Holds `super_`/`interfaces_`, `treat_super_specially_` (`ACC_SUPER`), `is_interface_`
  (`ACC_INTERFACE`), static + instance `Field`s (instance fields get sequential `slot`s
  continuing the super's `instance_field_count_`), `Method`s, a lazily-resolved
  `runtime_constant_pool_`, and (arrays only) `component_type_`. API: `find_method`/`find_field`
  (this class only), `resolve_class/field/method` (cached CP resolution; field/method resolution
  walk the full superclass + superinterface hierarchy), `resolve_interface_method` (cached; walks
  the target interface's superinterface hierarchy, backing `invokeinterface`), `resolve_constant(index, class_loader,
  heap)` (ints/longs re-read from the `ClassFile`; `String`s interned via
  `Heap::new_interned_string`; `Class` constants -> heap mirror). Predicates/accessors: `kind()`,
  `is_interface()`, `is_subclass_of(other)` (walks the `super_` chain; used by exception handler
  matching), `treat_super_specially()`, `component_type()`, `this_name()`,
  `super()`/`super_name()`, `instance_field_count()`,
  `set_default_instance_field_values(vector<Value>&)` (walks super-first and writes each non-static
  slot's JVM default — `0`/`0L`/`0.0f`/`0.0`/`null` — used by `Heap::new_instance`; without it a
  never-assigned field would read back as `monostate`). Init API: `needs_initialization()` (true
  only when `Loaded`), `ensure_initialized(Thread&)`, `set_initialized()`.
- **Method**: `owner`, name, descriptor, `return_type` (`Method::ReturnType` parsed from the
  descriptor: `Void`/`Boolean`/`Byte`/`Char`/`Short`/`Int`/`Long`/`Float`/`Double`/`Reference`;
  checked by `ireturn`/`lreturn`/`areturn`), `arg_slot_widths` (per-argument local-slot widths incl.
  leading `this`; long/double = 2, else 1; computed at parse time — its `.size()` is the operand
  count `invoke` pops), `max_stack`/`max_locals`, `is_static`, `is_native`,
  `is_class_initializer` (`<clinit>`/`()V`/static), `code` span, `exception_table` span,
  `native_callback` (`const NativeMethods::Callback*`; `nullptr` when not native or unbound).
- **Field**: `owner`, `is_static`, name, descriptor, `type` (`Field::Type` parsed from the
  descriptor: `Boolean`/`Byte`/`Char`/`Short`/`Int`/`Long`/`Float`/`Double`/`Reference`; drives the
  typed pop in `putstatic`/`putfield`), `Value value` (static storage), `slot` (instance index).
- **Heap**: owns all `Object`s via `unique_ptr`; `new_instance` (sizes `fields` to
  `instance_field_count()` **and** seeds them via `Class::set_default_instance_field_values`),
  `new_primitive_array`,
  `new_instance_array`, `new_interned_string(str)` (see [Strings](#string-modeling); dedupes via
  `string_objects_`), `class_object_for(Class&)` (lazily creates/caches one canonical
  `java/lang/Class` mirror per `Class`). Requires the String class registered via
  `set_string_class` before any string is interned.
- **Frame** (movable): `owner()` (derived from `method().owner`; the frame no longer stores a
  separate `Class&`)/`method()`, `locals()`, `operand_stack()`, `pc()`/`set_pc(pc)`
  (jumps use `branch(offset)`; `set_pc` also used to jump to an exception `handler_pc`),
  `record_last_pc()`/`last_pc()` (the interpreter snapshots the current pc before each instruction;
  used by lazy class init and exception dispatch to locate the faulting instruction) and
  `rewind_pc()` (rewind pc to `last_pc_`, i.e. the start of the current instruction, for lazy class
  init), `pop_code_u8/u16/i32` (the `i32` reader backs `tableswitch`/`lookupswitch`),
  `push_stack`/`pop_stack`/`peek_stack(index = 0)` (depth-indexed from
  top). **Typed accessors** (all throw `std::runtime_error` on a bounds/type mismatch, which is how
  the loads/stores now assert slot types): `get_local_int32(index)`, `get_local_reference(index)`,
  `set_local_int32(index, value)` (used by `iinc`; requires the slot to already hold an `int32_t`),
  `pop_stack_int32()`, `pop_stack_int64()`, `pop_stack_float()`, `pop_stack_double()`,
  `pop_stack_reference()`, `peek_stack_reference(index = 0)`. Ctor is
  `explicit Frame(const Method&)`; it sizes `locals` to `max_locals`, reserves
  `max_stack`.
- **Thread** (`thread.{hpp,cpp}`): a green thread = explicit JVM call stack. Owns
  `std::vector<Frame> frames_`; `current_frame()`, `frames()` (a read-only `std::span<const Frame>`
  over the whole stack, used by `Throwable.init` to capture a stack trace),
  `push_frame(method, span<const Value> args)`
  (lays `args` into locals via `arg_slot_widths`), `pop_frame()`, `is_terminated()`
  (`frames_.empty()`). Also carries scheduling scaffolding that is **declared but not yet used**:
  `enum class State { Runnable, Sleeping, Blocked, Terminated }` with `id()`/`state()` accessors
  (`id_` is never assigned — it is left uninitialized — and `state_` never leaves `Runnable`).
  Also carries a single **pending exception** slot (`Object*`) and owns the
  whole exception path: `throw_exception(VM&, class_name, optional<message>)` (allocate + capture a
  stack trace + set pending), `set_pending_exception`, `has_pending_exception`, and
  `dispatch_pending_exception(ClassLoader&)` (see [Exception handling](#exception-handling)).
  Because `Frame`s live in a `vector`,
  `push_frame` can reallocate and invalidate a held `Frame&` — the interpreter re-fetches
  `current_frame()` each instruction, and init-triggering opcodes rewind pc *before* calling
  `ensure_initialized`. The `VM` owns `threads_` (a `vector<unique_ptr<Thread>>`) and round-robins
  all live threads 1000 instructions at a time; `Thread.start` appends new threads via
  `VM::create_thread` (which `emplace_back`s into `threads_` — a latent reallocation hazard while
  `VM::run` iterates that vector).
- **Runtime constant pool** (`runtime_constant_pool_entry.hpp`): `RuntimeClassInfo`,
  `RuntimeFieldRefInfo`, `RuntimeMethodRefInfo`, `RuntimeStringInfo` cache the resolved pointer on
  first resolution. `RuntimeIntegerInfo`/`RuntimeLongInfo` are tags only (value re-read from the
  `ClassFile`). `RuntimeInterfaceMethodRefInfo` caches the resolved interface `Method*`, backing
  `invokeinterface`.
- **Display** (`platform/display.{hpp,cpp}`): wraps SDL3. Ctor `Display(title, width, height,
  scale)` -> `SDL_Init(SDL_INIT_VIDEO)` + `SDL_CreateWindowAndRenderer` (window `width*scale` x
  `height*scale`, vsync on) and allocates a `framebuffer_` `SDL_Surface` at the **logical** size
  (`SDL_PIXELFORMAT_ARGB8888`, i.e. 240x320) as the MIDP screen back buffer; dtor tears them down.
  `width()`/`height()` return the **logical** size; `framebuffer()` exposes the back-buffer surface
  (the screen `Graphics` renders into it — see [Windowing](#windowing)). `process_events()` returns
  `false` on quit/close; `clear(r,g,b)`/`present()` drive the 2D renderer; `renderer()` exposes it.
  Non-owned by `VM` (a `Display*` via `set_display`), so the VM can run headless in tests.
  **Framebuffer -> window handoff:** `flush()` (called on the JVM thread via the `Canvas.flush()`
  native) sets `fb_ready_` under `fb_mutex_` and notifies `fb_cv_`; `render()` (called on the main
  thread each window-loop iteration) waits up to 16ms on `fb_cv_`, and when `fb_ready_` (re)creates
  an `SDL_Texture` from `framebuffer_` (cached in a function-local `static`), then
  `SDL_RenderTexture`s it into the window renderer scaled to `width_*scale_` x `height_*scale_`.
  Only the `fb_ready_` flag is mutex-guarded — the framebuffer *pixels* are read (texture upload)
  without synchronizing against the painting JVM thread, so a partially-painted frame is possible.
- **RecordStore / RecordStoreManager** (`platform/record_store.{hpp,cpp}`,
  `record_store_manager.{hpp,cpp}`): the MIDP RMS backend, owned by `VM`
  (`record_store_manager()`). `RecordStore(name)` holds a `vector<Record>` (each `Record` = a
  `vector<uint8_t>`); `add_record(span<const uint8_t>)` appends and returns the new 1-based record
  id, `set_record(record_id, span<const uint8_t>)` overwrites an existing record, `size()` the
  count. `RecordStoreManager` maps `name -> RecordStore` (`unordered_map`);
  `open_record_store(name, create_if_necessary)` returns the existing store, creates one when
  missing and `create_if_necessary`, or `nullptr` otherwise. All in-memory; nothing is persisted.

### Windowing
`main.cpp` constructs one stack `Display` (240x320 logical, scale 2 -> 480x640 window, title
`gothic-jvm`), wires it in with `set_display`, runs `vm.run(stop_token)` on a background
`std::jthread`, and spins the window event/render loop on the **main thread**
(`while (process_events()) { clear(255,255,255); render(); present(); }`). SDL owns the main thread;
the JVM runs concurrently and reads `width_`/`height_` (set once in the ctor) race-free. On close,
the `std::jthread` destructor requests stop through the `std::stop_token` that `VM::run` polls
between 1000-instruction quanta, then joins the JVM thread (no exception-based unwind anymore).
Native callbacks reach the screen through `vm.display()` (Canvas size) and the MIDP
`Graphics`/`Image` natives, which do **real** 2D drawing. `Display` owns a `framebuffer_`
`SDL_Surface` (logical 240x320, ARGB8888) as the screen back buffer, and the screen `Graphics` —
obtained in Java via the `Display.getGraphics()` singleton (`new Graphics()` -> native
`Graphics.init()V`) — wraps that framebuffer in an `SDL_CreateSoftwareRenderer`. `Image.init`
allocates its own offscreen `SDL_Surface` (ARGB8888) and `Graphics.init(Image)` wraps *that*
surface, so image-backed `Graphics` remain offscreen. `Graphics.fillRect`/`drawRectNative`/
`drawStringNative`/`drawImageNative` render into whichever surface their `Graphics` is bound to;
`Image.getRGB` reads pixels back.

**The framebuffer is now presented to the window.** The repaint model lives **in Java**:
`Canvas.paint(Ljavax/microedition/lcdui/Graphics;)V` is abstract; `Canvas.repaint()`/`repaint(IIII)`
set a `repaintPending` flag; `serviceRepaints()` — called synchronously on the running green thread
— clears the flag, calls `paint(Display.getGraphics())` inline (no scheduler frame-push, no
blocking), and then calls the private native `Canvas.flush()`. `Canvas.flush()` -> `Display::flush()`
raises `fb_ready_` (under `fb_mutex_`) and notifies `fb_cv_`; the main thread's `Display::render()`
picks that up and blits `framebuffer_` to the window (texture upload + scaled `SDL_RenderTexture`).
This is the interthread present/handoff that was previously missing, and it is what makes the MIDlet
loading screen visible. `Display.java` still models `getDisplay`/`setCurrent`/`getGraphics` with
`setCurrent` only storing `current` (unused by C++), and a bare `repaint()` without a following
`serviceRepaints()` still never paints (the paint+flush only happen inside `serviceRepaints()`).
Remaining rough edges: `render()` reads framebuffer pixels without locking against the painting
thread, and only `fillRect` flushes its software renderer (`SDL_FlushRenderer`) — `drawRectNative`/
`drawStringNative` queue commands without flushing, so their output may not land in the framebuffer.

### String modeling
`java/lang/String` has a single `size:I` field plus a `StringNativeData` payload holding the raw
`std::string`. `Heap::new_interned_string(str)` allocates a String instance, sets `size`, stashes
the payload directly (no `<init>`), and dedupes via the heap's `string_objects_` map.
`Class::resolve_constant` uses this to intern `String` constants (`ldc` of a string yields a live
object) and caches the result (`RuntimeStringInfo.resolved`). Java-level constructors
`String(char[], offset, size)` and `String(StringBuffer)` route to native `init` methods that
fill the payload; `StringBuffer` is likewise backed by `StringNativeData`, and `Integer.toString`
builds a `char[]` then a `String`. The String class must be registered with the heap
(`Heap::set_string_class`, done in `VM::run`'s bootstrap) before any string is interned.

### Class initialization
Class init is **stackless and lazy**, driven off the running `Thread`'s frame stack:
- `needs_initialization()` is true only in `InitState::Loaded`. `Initializing`/`Initialized` both
  mean "proceed"; `Failed` throws.
- The init-triggering opcodes (`getstatic`, `putstatic`, `invokestatic`, `new`) check it and, when
  true, `frame.rewind_pc()` to rewind to the start of the current instruction, call
  `ensure_initialized(thread)`, and fall through. The instruction re-executes after init
  completes; checking before any effect keeps the retry idempotent.
- `ensure_initialized` sets `Initializing`, pushes the `<clinit>()V` frame (or flips straight to
  `Initialized` when there is none), then recurses into `super_` — pushing *this* class's clinit
  **before** the super's so the super runs first (super-class-first).
- When a `<clinit>` frame's `return` executes, `op_return` sees `Method::is_class_initializer` and
  calls `set_initialized()`.
- Caveats: `Failed` is effectively unreachable (a throwing `<clinit>` becomes a
  `std::runtime_error` that kills the thread and leaves the class stuck in `Initializing`);
  interfaces are not walked (only `super_`); no cross-thread init locking.

### Implemented opcodes (dispatched in `interpreter.cpp`)
Constants: `nop` (0x00), `aconst_null` (0x01), `iconst_m1..5` (0x02–0x08), `lconst_0/1`
(0x09–0x0A), `fconst_0/1/2` (0x0B–0x0D), `dconst_0/1` (0x0E–0x0F), `bipush` (0x10), `sipush`
(0x11), `ldc` (0x12), `ldc_w` (0x13), `ldc2_w` (0x14).
Loads: `iload` (0x15), `aload` (0x19), `iload_0..3` (0x1A–0x1D), `lload_0..3` (0x1E–0x21),
`aload_0..3` (0x2A–0x2D), `iaload` (0x2E), `aaload` (0x32), `baload` (0x33), `caload` (0x34),
`saload` (0x35).
Stores: `istore` (0x36), `lstore` (0x37), `astore` (0x3A), `istore_0..3` (0x3B–0x3E), `lstore_0..3`
(0x3F–0x42), `astore_0..3` (0x4B–0x4E), `iastore` (0x4F), `lastore` (0x50), `aastore` (0x53, partial
`ArrayStoreException`-style check), `bastore` (0x54), `castore` (0x55), `sastore` (0x56).

**Local/stack typing:** the load/store opcodes no longer move raw `Value`s around — they go through
the typed `Frame` accessors (`get_local_int32`/`get_local_reference`,
`pop_stack_int32`/`pop_stack_int64`/`pop_stack_reference`), so a slot holding the wrong alternative
(or an out-of-range index) throws `std::runtime_error` instead of silently propagating. The
`iload_0..3`/`lload_0..3`/`aload_0..3` cases open-code the same check inline with per-opcode
messages.
**Array typing:** every `*aload`/`*astore` resolves its array via `Object::as_primitive_array()` /
`as_instance_array()` and then asserts `PrimitiveArrayData::element_type` matches the opcode
(`baload`/`bastore` accept `Byte` or `Boolean`), and raises a real `java/lang/NullPointerException`
(with a message) on a null array reference via `Thread::throw_exception` (then `break`s out of the
case). Narrowing stores **mask**: `bastore` uses `value & 0x1` for boolean arrays and `value & 0xFF`
for byte arrays, `castore`/`sastore` use `value & 0xFFFF`; sign is restored on the way *out* by
the storage type itself — byte arrays hold `int8_t` and short arrays `int16_t`, so `baload`/`saload`
sign-extend while `caload` (char16) zero-extends. Natives that need a raw unsigned buffer out of a
`byte[]` (`Image.createImage([BII)`, `RecordStore.addRecord`/`setRecord`) `reinterpret_cast` the
`int8_t` data pointer, and `String.init([BII)V` masks each element back to `0..255`.
**Field typing:** `putstatic`/`putfield` switch on `Field::type` and pop the matching alternative
(`Boolean` masked to `0x1`); `getfield`/`putfield` resolve the receiver via `pop_stack_reference()`/
`peek_stack_reference(1)` and raise a real `java/lang/NullPointerException` on null. A static/
instance mismatch raises `java/lang/IncompatibleClassChangeError` instead of `std::runtime_error`.
Instance field slots are pre-seeded with their JVM defaults at allocation time
(`Class::set_default_instance_field_values`), so a field the constructor never assigns reads back
as `0`/`null` rather than `monostate`.
Stack/math: `pop` (0x57), `pop2` (0x58; pops one slot for a category-2 long/double top, else two),
`dup` (0x59), `dup_x1` (0x5A; TODO
comment about arbitrary-position insert), `dup2` (0x5C; both the category-2 long/double top and the
two-slot category-1 forms), `iadd` (0x60), `ladd` (0x61), `isub` (0x64), `lsub` (0x65), `imul`
(0x68), `idiv` (0x6C), `irem` (0x70), `ineg` (0x74), `ishl` (0x78), `ishr` (0x7A), `iushr` (0x7C),
`iand` (0x7E), `land` (0x7F), `ior` (0x80), `ixor` (0x82), `lxor` (0x83), `iinc` (0x84; via
`Frame::set_local_int32`), `i2l` (0x85), `i2b` (0x91, sign-extends), `i2c` (0x92, zero-extends),
`i2s` (0x93, sign-extends), `lcmp` (0x94).
Branches: `ifeq` (0x99), `ifne` (0x9A), `iflt` (0x9B), `ifge` (0x9C), `ifgt` (0x9D), `ifle` (0x9E),
`if_icmpeq` (0x9F), `if_icmpne` (0xA0), `if_icmplt` (0xA1), `if_icmpge` (0xA2), `if_icmpgt` (0xA3),
`if_icmple` (0xA4), `goto` (0xA7), `ifnull` (0xC6), `ifnonnull` (0xC7).
Switches: `tableswitch` (0xAA), `lookupswitch` (0xAB) — both skip the 4-byte-alignment padding,
read their table off the code stream, and jump relative to `last_pc()`.
Returns: `ireturn` (0xAC), `lreturn` (0xAD), `areturn` (0xB0), `return` (0xB1). Returns are
stackless: `pop_frame` then (for `ireturn`/`lreturn`/`areturn`) push the result onto the caller's
stack; a `return` from a `<clinit>` frame marks its owner class `Initialized`. Returning from the
outermost frame empties the thread's stack, terminating it. `ireturn`/`lreturn`/`areturn` validate
the frame's `Method::return_type` and `ireturn` narrows the result to it (boolean `& 0x1`, byte
`int8_t`, char `& 0xFFFF`, short `int16_t`).
Fields/calls: `getstatic` (0xB2), `putstatic` (0xB3), `getfield` (0xB4), `putfield` (0xB5),
`invokevirtual` (0xB6) and `invokeinterface` (0xB9), both routed through the shared
`virtual_dispatch` (walks `find_method` up the receiver's superclass chain; a null receiver raises a
VM-synthesized `java/lang/NullPointerException` via the pending-exception path; a `ClassMirrorData`
receiver dispatches against `java/lang/Class`; `invokeinterface` first resolves the interface
method via `resolve_interface_method` and skips its `count`/reserved operand bytes),
`invokespecial` (0xB7, resolved via `resolve_method`; throws for the not-yet-implemented
`ACC_SUPER` super-invoke), `invokestatic` (0xB8; a non-static resolved method raises
`java/lang/IncompatibleClassChangeError`). `getstatic`/`putstatic`/`invokestatic`/`new`
guard on `needs_initialization()` and, when true, rewind pc + `ensure_initialized` instead of
acting; the `invoke*` opcodes push a frame via the shared `Interpreter::invoke`.
Object/array/monitor: `new` (0xBB), `newarray` (0xBC), `anewarray` (0xBD), `arraylength` (0xBE;
null reference -> NPE),
`athrow` (0xBF, sets the thread's pending exception — see [Exception handling](#exception-handling)),
`checkcast` (0xC0, resolves the class; a `null` operand passes, but a **non-null** operand now
throws `std::runtime_error("checkcast: casting not implemented yet")` instead of silently
succeeding), `monitorenter` (0xC2)/
`monitorexit` (0xC3) (a simple non-blocking monitor: owner `Thread*` + recursion count; a null
reference raises NPE, `monitorexit` by a non-owner raises
`java/lang/IllegalMonitorStateException`, and `monitorenter` still throws `std::runtime_error`
when the monitor is held by another thread), `multianewarray` (0xC5, recursive allocation via a
self-recursive lambda; any negative dimension raises `java/lang/NegativeArraySizeException`).

Notes:
- `op_lload` (0x16) is declared in `opcodes.hpp` but has no dispatch case.
- `ldc`/`ldc_w`/`ldc2_w` resolve `Integer`/`Long`/`String`/`Class` constants through the runtime
  constant pool; a `String` constant interns a live `java/lang/String` and a `Class` constant
  pushes the heap `java/lang/Class` mirror.
- The interpreter traces class loads (`ClassLoader`) and frame pushes (`Thread`) to stdout; it does
  **not** print a per-opcode/operand-stack trace, and the per-native-call trace in
  `Interpreter::invoke` is commented out.
- Unknown opcodes throw `std::runtime_error`. The faults that route through the Java exception
  machinery below are: explicit `athrow` (including a null operand -> NPE), `idiv`/`irem`
  division by zero -> `java/lang/ArithmeticException`, a null `invokevirtual`/`invokeinterface`
  receiver -> NPE, a null array reference in every `*aload`/`*astore` -> NPE, a null receiver in
  `getfield`/`putfield` -> NPE, a null reference in `arraylength`/`monitorenter`/`monitorexit` ->
  NPE, a static/instance field mismatch in
  `getstatic`/`putstatic`/`getfield`/`putfield` **and** a non-static `invokestatic` target ->
  `java/lang/IncompatibleClassChangeError`, `monitorexit` by a non-owning thread ->
  `java/lang/IllegalMonitorStateException`, a negative `multianewarray` dimension ->
  `java/lang/NegativeArraySizeException`, and a
  few natives. Still raw `std::runtime_error`: ArrayStore, index out of bounds, wrong array element
  type, wrong local/stack slot type, missing field/method, a non-null `checkcast` operand, and
  `monitorenter` on a monitor owned by another thread.
- The interpreter no longer uses raw `std::get<Object*>`/`std::get<int32_t>` on the operand stack —
  every pop/peek goes through the typed `Frame` accessors. The remaining `std::get_if` uses are the
  open-coded `iload_0..3`/`lload_0..3`/`aload_0..3` local reads, the `pop2`/`dup2` category checks,
  the `aastore` element-type check, and the array-kind / `ClassMirrorData` dispatch in
  `arraylength` and `virtual_dispatch`.

### Exception handling
The whole exception path now lives on `Thread` (`throw_exception` + `dispatch_pending_exception`);
`Interpreter` only calls into it:
- `Thread` carries one **pending exception** slot (`Object*`). `athrow` pops a reference and calls
  `set_pending_exception` (a null operand instead raises an NPE via `throw_exception` and `break`s);
  the interpreter and the natives synthesize VM-level exceptions through
  `Thread::throw_exception(VM&, class_name, optional<message>)` — used for `idiv`/`irem` by zero
  (`ArithmeticException`), a null `invokevirtual`/`invokeinterface` receiver, a null array reference
  in every `*aload`/`*astore`, a null receiver in `getfield`/`putfield`, a null reference in
  `arraylength`/`monitorenter`/`monitorexit`, a static/instance field mismatch **or a non-static
  `invokestatic` target** (`IncompatibleClassChangeError`), `monitorexit` by a non-owning thread
  (`IllegalMonitorStateException`), a negative `multianewarray` dimension
  (`NegativeArraySizeException`), `RecordStore.openRecordStore`
  (`RecordStoreNotFoundException`) and `ResourceInputStream.init` (`java/io/IOException`).
- `Thread::throw_exception` loads the named class, `Heap::new_instance`s it, writes an interned
  message String into `fields[0]` when a message is given, captures a stack trace into a
  `ThrowableNativeData` payload (same walk as the `Throwable.init()V` native: skip frames whose
  owner `is_subclass_of(Throwable)`), and sets the pending slot. It does **not** run the Java
  constructor, so `fields[0]` only happens to be `Throwable.message` (slot 0 of the root class).
- After **every** dispatched instruction `Interpreter::run` checks `thread.has_pending_exception()`
  and, if set, calls `thread.dispatch_pending_exception(vm_.class_loader())`.
- `dispatch_pending_exception` (returns `bool`) walks the frame stack from the top: for the current
  frame it scans
  `method().exception_table` for an entry whose `[start_pc, end_pc)` covers `frame.last_pc()` and
  whose `catch_type` matches (`catch_type == 0` is catch-all/`finally`; otherwise the entry's
  class is resolved and matched via `exc_class.is_subclass_of(handler_type)`). On a match it clears
  the operand stack, pushes the exception, `set_pc(handler_pc)`, clears the pending slot, and
  returns `true`. On no match it `pop_frame`s and continues outward.
- If the stack drains with no handler, `dispatch_pending_exception` prints `Uncaught exception:
  <name>`, then `: <message>` when the instance's `fields[0]` holds a non-null String, plus one
  `  at <owner>.<name><descriptor>` line per captured `ThrowableNativeData::stack_trace` element to
  **stderr**, then returns `false`. `Interpreter::run`
  returns early on `false` (abandoning the thread with its frames intact), and `VM::run` also
  returns as soon as a thread still `has_pending_exception()` after its quantum — so an uncaught
  exception terminates the VM loop (and, via the `main.cpp` `finished` flag, the window loop) rather
  than throwing a C++ `std::runtime_error`.
- Caveats: the uncaught printer assumes `fields[0]` is the `Throwable.message` String and
  unconditionally `std::get<ThrowableNativeData>`s the payload — safe now that both
  `Thread::throw_exception` and the `Throwable.init()V` native attach one, but a `Throwable`
  allocated by some other path (e.g. a native doing a bare `Heap::new_instance`) would still die
  with `std::bad_variant_access`; without a message the class-name line is not newline-terminated,
  so the first `at ...` line runs into it. Exception *object* state is otherwise limited — only a
  method-level `stack_trace` (no bci / line numbers) is captured, and the message is whatever the
  Java ctor stored; superinterface handler types are matched only through `super_`
  (`is_subclass_of` walks the superclass chain, not interfaces); there is no `NoClassDefFoundError`,
  `ArrayIndexOutOfBoundsException` or `ArrayStoreException`. Several of the classes
  `throw_exception` names (`ArithmeticException`, `IncompatibleClassChangeError`,
  `IllegalMonitorStateException`, `NegativeArraySizeException`) have **no `java_classes/` source**,
  so raising one currently fails to load the class.

### Native callbacks
Native bindings live in `NativeMethods` (`native_methods.{hpp,cpp}`). The `VM` owns one instance
and hands it to the `ClassLoader` (`native_methods()`). Its ctor fills an
`unordered_map<std::string, Callback>` keyed by `"<class>.<name><descriptor>"`; `find(class, name,
descriptor)` returns a `const Callback*` (or `nullptr`). When `Class` parses an `ACC_NATIVE`
method it stores that pointer in `Method::native_callback`. Callback functions are free functions
in an anonymous namespace, named after their fully-qualified Java method. They pop their arguments
through the typed `Frame` accessors (`pop_stack_int32`/`pop_stack_int64`/`pop_stack_reference`,
`peek_stack_reference`) and unwrap references via `Object::as_instance()`/`as_primitive_array()`/
`as_class_mirror()`, so a wrong-typed slot throws instead of silently misreading. Registered:
- `com/kostu96/gjvm/io/ResourceInputStream.init(Ljava/lang/String;)V` — loads the named resource off
  the classpath (`ClassLoader::load_resource`) into the instance payload; on failure sets a pending
  `java/io/IOException`. `.read()I` returns the next byte. Bound to private `native` methods called
  from a plain constructor.
- `java/lang/Class.forName(Ljava/lang/String;)Ljava/lang/Class;` — replaces `.` with `/`, loads
  the class, and pushes its heap `Class` mirror.
- `java/lang/Class.getName()Ljava/lang/String;` — interns a String of the mirrored name.
- `java/lang/Object.getClass()Ljava/lang/Class;` — canonical heap `Class` mirror (InstanceData
  receiver only).
- `java/lang/String.charAt(I)C`, `String.lastIndexOf(I)I`, `String.indexOf(II)I` — operate on the
  payload string. (`String.indexOf` is registered but `String.java` declares no such method, so
  that binding never attaches.)
- `java/lang/String.init([BII)V` / `String.init([CII)V` / `String.init(Ljava/lang/StringBuffer;)V`
  — fill the payload from a `byte[]` / `char[]` / `StringBuffer`.
- `java/lang/String.replace(CC)Ljava/lang/String;` / `String.toUpperCase()Ljava/lang/String;` /
  `String.substringNative(II)Ljava/lang/String;` — return a fresh interned String (Java-level
  `substring(...)` delegates to `substringNative`).
- `java/lang/StringBuffer.init()V` / `StringBuffer.append(Ljava/lang/String;)Ljava/lang/StringBuffer;`
  — initialize/append the payload string and update `size:I`.
- `java/lang/System.currentTimeMillis()J` — real wall-clock millis.
- `java/lang/System.arraycopy(Ljava/lang/Object;ILjava/lang/Object;II)V` — dispatches on the two
  references' `Object` alternative: two `PrimitiveArrayData`s go to `arraycopy_primitive`, two
  `InstanceArrayData`s to `arraycopy_instance`. Both bounds-check and reject mismatched element
  types (`PrimitiveArrayData::element_type` / `&InstanceArrayData::element_type`) with a
  `std::runtime_error` standing in for `ArrayIndexOutOfBoundsException`/`ArrayStoreException`; a
  mixed pair (one primitive, one instance array) throws the same `"incompatible array types"`
  error.
- `java/lang/System.getProperty(Ljava/lang/String;)Ljava/lang/String;` — returns `null` for
  `microedition.locale` (the previous `"en-US"` return is commented out); throws for any other key.
- `java/lang/Thread.sleep(J)V` — pops the millis and does nothing (`TODO(Kostu): impl`); it is a
  `native` declaration in `Thread.java` now, not the old empty Java body.
- `java/lang/Thread.start()V` — spawns a new green thread via `VM::create_thread` and pushes the
  receiver's `run()V` frame onto it.
- `java/lang/Throwable.init()V` — called from both `Throwable` constructors; captures a stack trace
  into the instance's `ThrowableNativeData` by walking `thread.frames()` from the top down, skipping
  frames whose owner `is_subclass_of(Throwable)` (the ctor chain) and recording each remaining
  `&frame.method()` as a `StackTraceElement`. Printed to stderr when the exception goes uncaught.
- `javax/microedition/lcdui/Canvas.getWidth()I` / `getHeight()I` — return the connected
  `Display`'s size (no null-display fallback; dereferences `vm.display()`).
- `javax/microedition/lcdui/Canvas.flush()V` — private native called at the end of Java
  `serviceRepaints()`; `vm.display()->flush()` signals the main thread to blit the framebuffer to
  the window (see [Windowing](#windowing)).
- `javax/microedition/lcdui/Font.init()V` — no-op stub.
- `javax/microedition/lcdui/Image.init(II)V` — allocates an offscreen `SDL_Surface` (ARGB8888);
  `Image.getWidth()I` / `Image.getHeight()I` return the surface's width/height;
  `Image.getRGB([IIIIIII)V` reads pixels back into an `int[]`;
  `Image.createImage(Ljava/io/InputStream;)Ljavax/microedition/lcdui/Image;` decodes a PNG from a
  `ResourceInputStream` buffer via stb_image (RGBA->ARGB) and wraps it in an `SDL_Surface`, and
  `Image.createImage([BII)Ljavax/microedition/lcdui/Image;` does the same from a `byte[]` slice.
- `javax/microedition/lcdui/Graphics.init()V` — the no-arg screen `Graphics`: wraps the `Display`
  `framebuffer_` in an `SDL_CreateSoftwareRenderer` (bound via Java `new Graphics()` behind the
  `Display.getGraphics()` singleton).
- `javax/microedition/lcdui/Graphics.init(Ljavax/microedition/lcdui/Image;)V` — wraps the Image's
  offscreen surface in an `SDL_CreateSoftwareRenderer`.
- `javax/microedition/lcdui/Graphics.fillRect(IIII)V` / `drawRectNative(IIII)V` /
  `drawStringNative(Ljava/lang/String;II)V` — set the draw color from the Graphics `color:I` field,
  then `SDL_RenderFillRect` / `SDL_RenderRect` / `SDL_RenderDebugText`. `fillRect` then calls
  `SDL_FlushRenderer` so its queued command actually lands in the target surface (the fix that made
  screen clears work); `drawRectNative`/`drawStringNative` do **not** flush yet, so their output may
  not appear. `fillRect` unpacks `color:I` correctly as `(R,G,B,A) = (>>16, >>8, &0xFF, >>24)`;
  `drawRectNative`/`drawStringNative` still use the wrong `(>>24, >>16, >>8, &0xFF)` order (`color`
  is `0xAARRGGBB` with alpha forced to `0xFF` by Java `setColor`). The public `Graphics.drawString(...)`
  computes anchor offsets in Java and delegates to `drawStringNative`; `Graphics.drawRect(...)` guards
  negative sizes and delegates to `drawRectNative` (which also does a debug
  `SDL_SaveBMP(..., "debug.bmp")` of the target surface on every call). `Graphics.setClip` is a
  Java-level no-op.
- `javax/microedition/lcdui/Graphics.drawImageNative(Ljavax/microedition/lcdui/Image;II)V` —
  `SDL_BlitSurface`s the Image's surface onto the Graphics' target surface at `(x, y)`. The public
  `Graphics.drawImage(...)` computes anchor offsets in Java but currently passes the un-adjusted
  `x, y` to the native (the computed `lx/ly` are unused).
- `javax/microedition/lcdui/Graphics.drawRegion(Ljavax/microedition/lcdui/Image;IIIIIIII)V` —
  `SDL_BlitSurface`s a `(x_src, y_src, width, height)` sub-rect of the Image onto the Graphics'
  target surface, applying the MIDP `anchor` bits (`HCENTER`/`VCENTER`/`RIGHT`/`BOTTOM`) to the
  destination point. The `transform` bits are applied to a `SDL_DuplicateSurface` copy of the
  Image's surface — mirrored in place via `SDL_FlipSurface(SDL_FLIP_HORIZONTAL)`, rotated into a
  further surface via `SDL_RotateSurface(90/180/270)` — and both temporaries are destroyed after
  the blit, so the Image's own surface is never mutated. Note the `src_rect`/`dst_rect` extents
  stay `width` x `height` even for the 90/270 rotations.
- `javax/microedition/rms/RecordStore.openRecordStore(Ljava/lang/String;Z)Ljavax/microedition/rms/RecordStore;`
  (static) — creates a `RecordStore` instance whose payload points at the
  `RecordStoreManager`-owned store for that name; when the store is missing and `createIfNecessary`
  is false it sets a pending `RecordStoreNotFoundException` (see [Exception handling](#exception-handling)).
- `javax/microedition/rms/RecordStore.addRecord([BII)I` / `setRecord(I[BII)V` — append
  `data[offset, offset+size)` as a new 1-based record (returned) / overwrite an existing record id;
  `getNumRecords()I` returns the count.

## Conventions
- Headers `.hpp`, sources `.cpp`; include via paths rooted at `source/` (e.g.
  `#include "runtime/vm.hpp"`).
- `snake_case` members with trailing underscore (`class_loader_`); types `PascalCase`; opcode
  constants `op_snake_case`.
- Native callbacks named after their Java method (`java_lang_Object_getClass`, etc.).
- Copy deleted on owning types; raw pointers are non-owning, `unique_ptr` for ownership.
- Big-endian reads in `BinaryReader`; class file magic `0xCAFEBABE`; UTF-8 constants are
  (modified) UTF-8.

## Known gaps / WIP
- **Rudimentary scheduler, no real concurrency model.** The interpreter is stackless (runs an
  instruction budget against a thread's frame stack) and `VM::run` round-robins every live thread
  in `threads_` for a 1000-instruction quantum each. `Thread.start` spawns green threads via
  `VM::create_thread`, and `Thread` now declares `id()`/`state()` + `enum class State { Runnable,
  Sleeping, Blocked, Terminated }` — but `id_` is never assigned, `state_` never leaves `Runnable`,
  and there are still no ready/blocked queues, yield
  points, priorities, or `java/lang/Thread` scheduling; `Thread.sleep(J)V` is a native no-op and
  `monitorenter`/`monitorexit` never
  block. `VM::create_thread` `emplace_back`s into `threads_` while `VM::run` iterates it — a latent
  vector-reallocation hazard — and `Phase4`'s `return` is commented out, so `run()` spins forever
  servicing threads until the `std::stop_token` is signaled (it never returns on its own after
  `startApp` unwinds).
- **Lazy class init caveats:** `InitState::Failed` is effectively unreachable; interfaces are not
  initialized (only the `super_` chain); no cross-thread init locking. An interface that carries a
  `<clinit>` is rejected at parse time (`Class` throws). `VM::run`'s bootstrap dereferences
  `find_method("<init>"/"startApp", "()V")` without a null check.
- **Type checks not enforced:** `checkcast` resolves its target but performs no check — and now
  hard-`throw`s `std::runtime_error` on any **non-null** operand instead of passing it through, so
  a MIDlet that casts anything at all stops the VM; there is no
  `instanceof`. `aastore` does a partial element-type check. Local/operand slot types and array
  element types *are* now asserted by the typed `Frame`/`Object` accessors, but the failure mode is
  `std::runtime_error`, not a `VerifyError`.
- **`invokespecial` `ACC_SUPER` unimplemented** (throws). `invokeinterface` *is* implemented
  (backed by `resolve_interface_method` + `RuntimeInterfaceMethodRefInfo`).
- **Constant pool coverage is partial:** `Float` (tag 4) and `Double` (tag 6) are not parsed and
  throw "Unsupported constant pool tag". `get_constant` only returns Integer/Long.
- **Exceptions are partial:** `athrow` and `Code` `exception_table` handler dispatch work (see
  [Exception handling](#exception-handling)); `Throwable` captures a method-level stack trace and an
  uncaught exception prints `Uncaught exception: <name>` (plus `: <message>` and one
  `at <owner>.<name><descriptor>` line per frame) to stderr and cleanly terminates the VM loop (not
  a C++ `std::runtime_error`). `Thread::throw_exception` synthesizes VM-level exceptions
  (`ArithmeticException` on `idiv`/`irem` by zero, NPE for a null virtual receiver / null array
  reference / null `getfield`/`putfield` receiver / null `arraylength`/`monitorenter`/`monitorexit`
  operand, `IncompatibleClassChangeError` on a static vs. instance field mismatch or a non-static
  `invokestatic` target, `IllegalMonitorStateException` on `monitorexit` by a non-owner,
  `NegativeArraySizeException` on a negative `multianewarray` dimension) and now attaches a
  `ThrowableNativeData` stack trace itself, so the
  uncaught printer no longer hits `std::bad_variant_access` — but it still skips the Java ctor and
  blind-writes the message into `fields[0]`, assuming `Throwable.message` is slot 0. **Several of
  the class names it throws (`java/lang/ArithmeticException`,
  `java/lang/IncompatibleClassChangeError`, `java/lang/IllegalMonitorStateException`,
  `java/lang/NegativeArraySizeException`) have no `java_classes/` source yet, so raising one
  fails to load the class.** Still limited: the trace has no bci/line numbers, handler matching
  walks only the superclass chain (not interfaces), and the remaining VM-internal faults
  (ArrayStore, index OOB, wrong array element type, wrong slot type, missing method/field,
  a non-null `checkcast` operand, `monitorenter` on a monitor owned by another thread) throw
  `std::runtime_error`. No
  `NoSuchMethodError`/`AbstractMethodError` modeling.
- **No garbage collection;** the heap only grows.
- **Framebuffer presentation is wired up but rough.** `Display::flush()` (JVM thread, via the
  `Canvas.flush()` native at the end of `serviceRepaints()`) hands the framebuffer to
  `Display::render()` (main thread) through `fb_mutex_`/`fb_cv_`/`fb_ready_`, which blits it to the
  window — the MIDlet loading screen is now visible. Rough edges: `render()` reads framebuffer
  pixels without locking against the painting thread (only the `fb_ready_` flag is guarded), so
  torn frames are possible; the presentation texture is cached in a function-local `static` (one
  per process, never freed on shutdown); only `fillRect` calls `SDL_FlushRenderer`, so
  `drawRectNative`/`drawStringNative` may not land; and a bare `Canvas.repaint()` without a
  following `serviceRepaints()` still never paints (paint+flush only happen inside
  `serviceRepaints()`).
- **Unbound `native` methods** (throw "Failed to call native" if invoked):
  `java/lang/System.{identityHashCode,exit}`, `java/lang/Class.isInterface`. The
  `java/lang/String.indexOf(II)I` binding is registered but `String.java` declares no matching
  method, so it is dead. (`System.gc` is a Java-level no-op stub, not native.)
- **The javac step compiles, but against the host JDK.** `java_classes/CMakeLists.txt` now lists all
  54 sources (the duplicate `java/io/OutputStream` was replaced by `java/io/DataOutput.java`) and
  the `java_classes` target builds. Because no `-bootclasspath` is passed, sources referencing
  classes with no `java_classes/` source (`IndexOutOfBoundsException`, `IllegalArgumentException`)
  still compile — they only fail at runtime when the `ClassLoader` cannot find them. There is no
  vendored `.class` pool, so any standard class not yet ported to `java_classes/` is simply missing
  until it is added as a `.java` source or provided on the runtime classpath. The MIDlet data
  (`gothic3thebeginning/`) is external and never committed; `main.cpp` hardcodes it as the default
  classpath entry for now.
- **Dead / TODO code:** `decode_modified_utf8` in `class_file.cpp` is defined but unused;
  `Class::resolve_constant` has an unreachable fallback block after its `std::visit` return;
  `Thread::sleep(J)V` pops its argument and returns immediately; `Graphics.drawImage`
  computes anchor offsets `lx/ly` but passes the un-adjusted `x, y` to `drawImageNative`;
  `drawRectNative` dumps `debug.bmp` on every call; the color-channel unpack is now correct in
  `fillRect` (`(R,G,B,A) = (>>16, >>8, &0xFF, >>24)`) but `drawRectNative`/`drawStringNative` still
  map the `color:I` as `(A,R,G,B)` (wrong order); and the `overloaded` visitor TODO, empty
  `Font.init` body, commented
  `Graphics` translation offsets, a shared "set color once" note, and a `Heap::new_interned_string`
  interning TODO persist. (The commented-out `Canvas.repaint`/`serviceRepaints` native functions
  and registrations have now been deleted.)
- **Test coverage:** only `tests/test_binary_reader.cpp` (builds inputs in memory); no
  class-file/`Class` parsing or interpreter coverage.
