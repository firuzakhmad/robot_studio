# Robot Studio Roadmap

Robot Studio is a lightweight, cross-platform desktop application for configuring,
calibrating, visualizing and controlling robots. Its core does not depend on ROS 2;
ROS 2 support is an optional extension.

This roadmap describes **plans**. A feature is only available once its phase is marked done.

Status legend: ✅ done · 🔄 in progress · ⏳ planned

---

## Guiding principles

1. **The core is independent of ROS 2.** `libs/*` and `apps/studio` never include or link
   ROS 2. The application is fully usable without ROS 2 installed.
2. **ROS 2 is an optional, compile-time extension** in `extensions/ros2`, enabled with
   `-DROBOT_STUDIO_WITH_ROS2=ON` (default `OFF`). CI builds both variants, so any accidental
   ROS dependency in the core breaks the build.
3. **URDF is the robot description format.** No competing format.
4. **ROS conventions everywhere**: SI units, radians, URDF joint names, and an explicit source
   for every joint value (commanded, estimated, measured, or external).
5. **No abstraction without a second real use.**
6. **Incremental delivery**: every step is small, explained, tested, and approved before the next.

---

## Phase 0 — Professional workspace ✅

Repository skeleton, CMake with presets (`dev`, `release`, `asan`, `tsan`), strict warnings,
sanitizers, vcpkg, GoogleTest, clang-format, clang-tidy, clangd editor setup, pre-commit hook.

## Phase 1 — Foundation library `libs/base` 🔄

| Step | Content | Status |
|---|---|---|
| 1.1 | `RS_ASSERT` / `RS_VERIFY` with replaceable failure handler | ✅ |
| 1.2 | RAII helpers: `ScopeGuard`, `UniqueHandle<Traits>` | 🔄 |
| 1.3 | `Result<T, E>` / `Status` for expected failures | ⏳ |
| 1.4 | Logger: levels, sinks (console, file, in-memory buffer for the GUI console), thread-safe | ⏳ |
| 1.5 | Cross-thread primitives: latest-value snapshot buffer and command queue (used by the ROS 2 executor thread and later the serial I/O thread) | ⏳ |

A general thread pool is deferred until a real consumer needs it (expected: asynchronous mesh
loading in Phase 3 or 4).

## Phase 2 — Application shell ⏳

Window (GLFW), Dear ImGui with docking, layout persistence, log console panel, settings.

## Phase 3 — 3D viewport ⏳

Camera navigation, grid and axes, mesh rendering (Assimp), lighting, rendering inside an
ImGui panel.

## Phase 4 — Robot model ⏳

| Step | Content |
|---|---|
| 4.1 | URDF loading **from a file and from a string** (choose urdfdom or tinyxml2 + own parser) |
| 4.2 | Mesh resource resolver: `file://` and relative paths in the core; pluggable so extensions can add schemes (ROS 2 adds `package://`) |
| 4.3 | Kinematic model and forward kinematics |
| 4.4 | Robot state: joint positions with timestamps and a source tag (commanded / estimated / measured / external) |
| 4.5 | **Robot connection interface** in `libs/app`: supplies robot description and joint-state snapshots, accepts joint commands, reports connection status. First implementation: offline (URDF file + joint sliders) |
| 4.6 | Viewport integration: articulated robot, joint sliders panel, frame display, selection |

## Gate before Phase 5 — GitHub and CI ⏳

Public repository and CI on Linux (GCC, Clang), macOS (Apple Clang) and Windows (MSVC),
including format and clang-tidy checks. Required before the first public release.

## Phase 5 — ROS 2 extension ⏳

| Step | Content | Release |
|---|---|---|
| 5.0 | Investigation, recorded as a decision document: ROS 2 development environment on macOS (planned: arm64 Ubuntu VM), target distribution(s) (Jazzy and/or Lyrical), dependency strategy (vcpkg vs ROS-provided libraries, in-process vs separate bridge process), packaging for ROS users | |
| 5.1 | Extension skeleton: CMake option, ROS 2 executor on its own thread, connection lifecycle, CI builds with the extension ON and OFF | |
| 5.2 | Subscribe to `/robot_description` and load the robot model (with `package://` resolution) | |
| 5.3 | Subscribe to `/joint_states` and show the live robot in the viewport, with connection status | |
| 5.4 | Integration tests against a real ROS 2 graph (e.g. `robot_state_publisher` with a test URDF) | **v0.1 — read-only** |
| 5.5 | Joint control: send trajectories to a ros2_control `joint_trajectory_controller`, behind an explicit "enable control" switch, with URDF joint limits applied | **v0.2 — control** |

## Phase 6 — Servo core `libs/servo` ⏳

Calibration (pulse ranges, center, inversion), position ↔ pulse mapping, configuration
validation, motion estimator.

## Phase 7 — SSC-32 hardware backend ⏳

Serial transport (POSIX + Win32), SSC-32 protocol, dedicated I/O thread, mock-transport tests,
hardware tests when hardware is available. Third implementation of the robot connection interface.

## Phase 8 — Calibration and live control ⏳

Calibration panel, channel mapping, live joint control of real servos, profiles save/load.

## Phase 9 — Growth ⏳

- Additional hardware (PCA9685, Arduino-based controllers)
- ROS 2 extension growth: TF frames, topic monitor, controller manager integration, Gazebo
- Physics simulation via an established engine (MuJoCo first candidate)
- Performance, documentation, stable releases

---

## Change log

- **2026-11-27** — ROS 2 extension moved from Phase 8 to Phase 5, right after the robot model,
  to provide early value to ROS 2 users. Added to Phase 4: URDF from string, pluggable mesh
  resource resolver, timestamps and source tag on joint state, robot connection interface.
  Phase 1.5 changed from thread pool to cross-thread primitives (thread pool deferred).
  GitHub + CI made a required gate before Phase 5. First ROS release is read-only (v0.1);
  joint control follows in v0.2. Core independence from ROS 2 is unchanged.
