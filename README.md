# gothic-jvm

A small, educational **Java Virtual Machine** written in modern **C++23**. It parses
`.class` files, builds a runtime model of classes, and interprets JVM bytecode. The default
workload is a J2ME-style MIDlet: the `HG` main class from `gothic3thebeginning/`, external game
data that lives outside the repo and is never committed. The goal is to implement *just enough* of
a VM to bring that MIDlet to life.

> ⚠️ **Status: early and partial.** Only a subset of JVM opcodes is implemented, a handful
> of standard-library methods are backed by C++ "native" callbacks, there is no garbage
> collector, and runtime errors surface as C++ exceptions rather than Java ones. This is a
> learning project, not a production VM.

## What works today

- Parsing `.class` files (constant pool, fields, methods, the `Code` attribute, modified UTF-8).
- Classpath-based class loading with caching, plus synthesized array and primitive classes.
- Lazy, superclass-first class initialization (`<clinit>`) driven off an explicit per-thread
  frame stack rather than C++ recursion.
- A stackless, budgeted bytecode interpreter — `run(thread, n)` executes up to `n` instructions
  against a thread's explicit frame stack — covering constants, loads/stores, integer/long math,
  branches, `tableswitch`/`lookupswitch`, field access, object/array creation, monitors, `athrow`,
  and `invokevirtual`/`invokespecial`/`invokestatic`/`invokeinterface`.
- A rudimentary cooperative scheduler: `VM::run` round-robins every live green thread a
  1000-instruction quantum at a time, and `java.lang.Thread.start` spawns new green threads (each an
  explicit frame stack). There is still no yielding, blocking, or priorities — `Thread` declares a
  `State` enum and an id, but neither is used yet, and `Thread.sleep` is a no-op.
- Bytecode-level exceptions: `athrow` plus `Code` exception-table dispatch make `try`/`catch`/
  `finally` work (handler types are matched by walking the superclass chain). `Throwable` now
  captures a method-level stack trace, and an uncaught exception prints its type, message and frames
  to stderr and cleanly stops the VM. The VM also synthesizes real Java exceptions for divide-by-zero
  (`ArithmeticException`), null receivers on virtual/interface calls and on `getfield`/`putfield`,
  null array references in the array load/store opcodes, null operands to `arraylength` and the
  monitor opcodes, static-vs-instance field mismatches and non-static `invokestatic` targets
  (`IncompatibleClassChangeError`), `monitorexit` by a non-owning thread
  (`IllegalMonitorStateException`) and negative `multianewarray` dimensions
  (`NegativeArraySizeException`). Traces still lack line numbers, and most other VM-internal
  faults still surface as C++ exceptions.
- Type-checked locals, operand stack, fields and arrays: loads/stores go through typed `Frame`
  accessors, `getfield`/`putfield`/`putstatic` pop the value matching the field's descriptor type,
  and the array opcodes verify the array's element type — so a mistyped slot fails loudly instead of
  silently corrupting state. Instance fields are also pre-seeded with their JVM defaults at
  allocation, so a field the constructor never assigns reads back as `0`/`null`.
- Real `java.lang.String`/`StringBuffer` objects backed by native C++ payloads; string constants
  are interned and deduplicated.
- A set of native methods (timing, canvas size, `Class.forName`/`getClass`, `String`/`StringBuffer`
  operations, resource streaming, MIDP `Graphics`/`Image` drawing with PNG decoding via stb_image,
  and in-memory MIDP RMS record stores).
- An SDL3 window with a 2D renderer that opens on startup, plus a MIDP `Canvas` repaint model: the
  abstract `Canvas.paint(Graphics)` is driven from Java (`repaint()` sets a flag; `serviceRepaints()`
  synchronously calls `paint(Display.getGraphics())` on the running green thread, then flushes). The
  drawing primitives (`Graphics.fillRect`/`drawRect`/`drawString`/`drawImage`, `Image` surfaces) do
  real work into a 240×320 framebuffer, which is now **blitted to the window** via an interthread
  flush/render handoff (`Canvas.flush()` → `Display::flush()` → `Display::render()`). The MIDlet
  loading screen is visible.

## Getting started

### Prerequisites

- A C++23-capable compiler (developed with MSVC / Visual Studio 2022).
- CMake ≥ 3.28.
- A JDK providing `javac` (old enough to accept `-source 1.3 -target 1.1`) — CMake compiles the
  bootstrap `java_classes/*.java` sources at build time.
- The GoogleTest submodule under `third_party/gtest`.
- SDL3 is fetched and built automatically by CMake (`FetchContent`), so no manual install is
  needed — but the first configure clones and builds SDL from source, which takes a while.

### Clone

```
git clone --recurse-submodules <repo-url>
```

If you already cloned without submodules:

```
git submodule update --init --recursive
```

### Build

```
cmake -S . -B build
cmake --build build
```

The build also drives `javac` (the `java_classes` CMake target) to compile the hand-maintained
runtime classes under `java_classes/` into `build/java_classes/`.

### Test

```
ctest --test-dir build
```

Tests currently cover only the binary reader (see `tests/`).

### Run

The `app` executable takes an optional main class followed by optional classpath entries:

```
app <main-class> [<classpath-entry> ...]
```

With no arguments it defaults to the `HG` MIDlet and looks for classes under
`<cwd>/gothic3thebeginning`. Because the classpath is assembled from the **current working
directory**, run it from a directory that contains `java_classes/` and `gothic3thebeginning/`;
the build compiles `java_classes/` into `build/java_classes/` for you, but you must supply the
`gothic3thebeginning/` MIDlet data yourself (it is external and never committed).

## How it works

1. `main` opens the SDL3 `Display` (window + renderer), constructs a `VM`, sets the chosen main
   class, connects the display, and configures the classpath.
2. `VM::run` (on a background thread) walks a small bootstrap state machine: it initializes
   `java/lang/String`, then the main class, then instantiates the MIDlet, runs its `<init>`, and
   calls `startApp()` — each step scheduled as frames on the VM's main `Thread`.
3. A `Thread` is an explicit JVM call stack (a stack of `Frame`s). The `Interpreter` runs a
   bounded number of instructions against the top frame and returns; `VM::run` round-robins every
   live thread a quantum at a time (a rudimentary cooperative green-thread scheduler), and
   `Thread.start` spawns more. Method calls and class `<clinit>`s push frames instead of recursing
   in C++.
4. `main` runs the window event/render loop (`clear` → `render` → `present`, where `render` blits
   the framebuffer to the window) until the user closes the window, then — via the `std::jthread`
   destructor — requests stop through a `std::stop_token` the VM polls, and joins the background
   thread.

```mermaid
flowchart LR
    A[main.cpp] --> B[VM]
    B --> C[ClassLoader]
    B --> D[Heap]
    B --> E[Interpreter]
    B --> H[Thread]
    C -->|parses| F[ClassFile]
    H -->|stack of| G[Frame]
    E -->|runs| H
    E -->|allocates via| D
```

Core components:

- **ClassLoader / ClassFile** — resolve and parse `.class` files off the classpath.
- **Class / Method / Field** — the runtime model, including lazy constant-pool resolution.
- **Interpreter / Thread / Frame** — the bytecode engine, a green thread's explicit call stack,
  and per-call activation records.
- **Heap / Object** — object and array allocation; `Object` is a tagged union of instance,
  primitive-array, instance-array, and `java.lang.Class`-mirror data.

## Project layout

```
source/
  main.cpp            # entry point
  class_loader/       # .class parsing + classpath class loading
  platform/           # SDL3 window + 2D renderer wrapper (Display) + in-memory MIDP RMS
  runtime/            # VM, interpreter, threads, classes, heap, objects, frames
  utils/              # big-endian binary reader
tests/                # GoogleTest unit tests
java_classes/         # all runtime library classes (.java, compiled by CMake)
third_party/gtest/    # GoogleTest (submodule)
third_party/stb/      # vendored stb_image (PNG decoding for Image.createImage)
```

## Limitations & roadmap

Known gaps:

- **Cooperative green threads, minimal scheduling.** `VM::run` round-robins every live thread a
  1000-instruction quantum at a time and `java.lang.Thread.start` spawns new green threads, but
  there is no yielding, blocking, priorities, or thread-state model (the `Thread::State` enum is
  declared but never left `Runnable`), `Thread.sleep` returns immediately, and the monitor opcodes
  never block.
- **JVM-internal errors surface as C++ exceptions.** Array-store and out-of-bounds
  conditions throw `std::runtime_error` instead of Java exceptions (null receivers, null array
  references, divide-by-zero, monitor misuse, negative array sizes and static/instance field
  mismatches are the exception — they raise real Java throwables).
  Explicit `athrow` and the parsed exception table *do* work (`try`/`catch`/`finally` dispatch), and
  `Throwable` captures a method-level stack trace that an uncaught exception prints to stderr before
  stopping the VM; the trace still carries no line numbers and handler matching walks only the
  superclass chain. VM-synthesized exceptions skip the Java constructor (the message is written
  straight into the `Throwable.message` slot), and some of the classes they name
  (`ArithmeticException`, `IncompatibleClassChangeError`, `IllegalMonitorStateException`,
  `NegativeArraySizeException`) are not yet ported to `java_classes/`, so
  raising one fails to load the class.
- **No garbage collection** — the heap only grows.
- **Partial type/opcode coverage.** Many opcodes are unimplemented (the interpreter throws on
  anything it doesn't know); `checkcast` performs no type check and now throws outright on a
  non-null operand, and there is no `instanceof`; `invokespecial` `super`-dispatch (`ACC_SUPER`) is
  still unimplemented; `Float`/`Double` constant-pool entries fail to load.
- **Unbound `native` methods.** A few methods declared `native` in the bootstrap sources have no
  C++ binding yet (`System.identityHashCode`, `System.exit`, `Class.isInterface`), so calling them
  throws.
- **Runtime library classes are compiled from source, and some are missing.** Every stdlib class
  the VM loads comes from a hand-maintained `.java` source under `java_classes/` (compiled by
  CMake). A CLDC-ish subset of `java.io`, `java.lang`, `java.util` and the MIDP packages is in
  place; anything else (`java.util.Calendar`/`Date`/`Timer`, `javax.microedition.io`, most of the
  `java.lang` exception hierarchy such as `IndexOutOfBoundsException`, …) is simply absent and is
  being added over time — a MIDlet that needs one will fail to load it until then.
  **Note:** the javac step passes no `-bootclasspath`, so sources referencing a not-yet-ported class
  (e.g. `ByteArrayInputStream` → `IndexOutOfBoundsException`) compile fine against the host JDK and
  only fail at runtime, when the class loader cannot find the class.
  The `gothic3thebeginning/` MIDlet data is external, never committed,
  and must be supplied at `<cwd>/gothic3thebeginning`.
- **MIDP graphics presentation is wired up but rough.** `Display` owns a 240×320 framebuffer
  surface; the abstract `Canvas.paint(Graphics)` is driven from Java via
  `repaint()`/`serviceRepaints()`, which paints and then flushes so `Display::render()` blits the
  framebuffer to the window. Rough edges remain: `render()` reads framebuffer pixels without
  locking against the painting thread; only `fillRect` flushes its software renderer, so
  `drawRect`/`drawString` output may not land; and a bare `repaint()` without `serviceRepaints()`
  never paints.
- **Test coverage** is limited to the binary reader.

Roadmap:

- Flesh out the cooperative scheduler (yielding, blocking monitors, thread states) on top of the
  existing round-robin green threads.
- Give exceptions real object state (run the Java constructor for VM-synthesized throwables, add
  line numbers) and synthesize the remaining VM-level exceptions (`ArrayStoreException`,
  `ArrayIndexOutOfBoundsException`, `NegativeArraySizeException`, …) instead of throwing
  `std::runtime_error`. Port the exception classes the VM already names
  (`ArithmeticException`, `IncompatibleClassChangeError`, `IndexOutOfBoundsException`,
  `IllegalArgumentException`) to `java_classes/`.
- Implement `super`-calls (`ACC_SUPER`) and `checkcast`/`instanceof` type checks.
- Parse `Float`/`Double` constants and widen opcode coverage.
- Harden framebuffer presentation (lock or double-buffer the framebuffer against the painting
  thread, flush the software renderer for all `Graphics` primitives, and free the presentation
  texture on shutdown).
- Bind the remaining `native` methods, start on garbage collection, and restore parser/interpreter
  test coverage.

## For contributors and AI agents

A detailed, always-current technical reference — architecture, type signatures, the exact list of
implemented opcodes, conventions, and known gaps — lives in [CLAUDE.md](CLAUDE.md). It is written
for AI coding agents but is equally useful as a deep map of the codebase for human contributors.
