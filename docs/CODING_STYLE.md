# Robot Studio C++ Coding Style

Formatting is enforced by `.clang-format`; naming by `.clang-tidy`.
This document records the conventions and the reasons behind them,
including the few rules the tools cannot check.

## Naming

| Element | Style | Example |
|---|---|---|
| Namespaces | `snake_case` | `robot_studio::base` |
| Classes, structs, enums, type aliases | `CamelCase` | `ServoChannel`, `LogLevel` |
| Enumerators | `CamelCase` | `LogLevel::Warning`, `Direction::Inverted` |
| Functions and methods | `snake_case` | `set_pulse_width()`, `is_open()` |
| Variables and parameters | `snake_case` | `pulse_us`, `channel` |
| Private / protected data members | `m_` + `snake_case` | `m_port_name` |
| Public data members (plain structs) | `snake_case`, no prefix | `config.min_workers` |
| `constexpr` constants | `k` + `CamelCase` | `kMaxChannels` |
| Macros | `RS_` + `UPPER_CASE` | `RS_ASSERT` |
| Files | `snake_case` | `servo_channel.hpp`, `servo_channel.cpp` |

**Review rule (not detectable by clang-tidy):** never use a single ALL-CAPS word as an
enumerator (`ERROR`, `IN`, `MAIN`). clang-tidy accepts it as CamelCase, but such names
collide with macros from system headers (Windows defines `ERROR`, `IN`, `OUT`, `DELETE`).
See C++ Core Guidelines Enum.5.

## Headers

- Extensions: `.hpp` for headers, `.cpp` for sources.
- Include guards (`#ifndef`), named `ROBOT_STUDIO_<MODULE>_<FILE>_HPP`, with the
  name repeated in a comment on `#endif`:

  ```cpp
  #ifndef ROBOT_STUDIO_BASE_ASSERT_HPP
  #define ROBOT_STUDIO_BASE_ASSERT_HPP
  // ...
  #endif  // ROBOT_STUDIO_BASE_ASSERT_HPP
  ```
  The guard name must be unique across the whole project; the module + file name
  makes it so. When a file is renamed or moved, rename its guard.
- Public headers live in `include/robot_studio/<module>/` and are included as
  `#include <robot_studio/<module>/<file>.hpp>`.
- Include order (applied by clang-format): own header → Robot Studio → third-party → standard library.

## Layout

- **Allman braces**: every opening brace on its own line (namespaces, classes, functions,
  `if`/`for`/`while`, `do` inside macros).
- **Long parameter and argument lists**: one per line, closing `)` on its own line:

  ```cpp
  [[noreturn]] void assertion_failed(
      std::string_view expression,
      std::string_view message,
      const std::source_location& location
  );
  ```
  Signatures and calls that fit within 100 columns stay on one line.
- No indentation inside namespaces; close with `}  // namespace robot_studio::base`.
- 4-space indent, 100-column limit, `int* p` / `const Foo& f`.
- Never format by hand: run `clang-format -i` (or format-on-save) and accept its output.

## Comments and documentation

- Use Doxygen (`///` or `/** */`) for public APIs, but only when it adds information
  the signature does not already give: intent, units, preconditions, thread-safety,
  ownership, error behaviour. Do not write `@brief Gets the name` on `name()`.
- Document only what is implemented. Never describe planned features as if they exist.
- No commented-out code. Git keeps the history.
