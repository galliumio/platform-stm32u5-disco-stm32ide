# platform-stm32u5-disco

Self-contained STM32CubeIDE project for **B-U585I-IOT02A**, based on ST `Tx_CMSIS_Wrapper` (ThreadX and CMSIS-RTOS2), with vendor HAL/CMSIS/ThreadX copied in-tree and a **Gallium thin framework** (`Src/framework/`).

## Open in STM32CubeIDE

1. **File → Import → General → Existing Projects into Workspace**
2. Select root: `platform-stm32u5-disco-stm32ide` (folder containing `.project`)
3. Project name: **platform-stm32u5-disco**
4. **Project → Build Project** (Debug)

Debug launch: `platform-stm32u5-disco.launch` (expects `Debug/platform-stm32u5-disco.elf` after build).

## Runtime modes (LED1 / LED2)

**Demo ping** and **SimpleAct** both use the board LEDs — only one app mode runs at a time.

| Goal | Preprocessor (Project → Properties → C/C++ Build → Settings → MCU GCC Compiler → Preprocessor) |
|------|-----------------------------------------------------------------------------------------------------|
| **SimpleAct** milestone (default intent) | leave `APP_ENABLE_DEMO_PING` unset or `=0` |
| **Demo** ping-pong | `-DAPP_ENABLE_DEMO_PING=1` |

Defaults and guards live in `Src/main.cpp`: `APP_ENABLE_SIMPLE_ACT` is off when demo is on; `APP_ENABLE_TEST_THREAD` follows SimpleAct (harness posts Start/Stop to SimpleAct). Defining both demo and SimpleAct triggers a compile-time `#error`.

## Layout (summary)

| Path | Role |
|------|------|
| `Inc/` | `main.h`, `app_hsmn.h` (HSMN and priorities), `stm32u5xx_hal_conf.h`, `tx_user.h`, `bsp.h` |
| `Src/main.cpp` | Board init, `Fw::Init()` / actives / `Fw::Start()` |
| `Src/stm32u5xx_it.cpp` | Interrupt handlers (C++) |
| `Src/stm32u5xx_hal_msp.c`, `Src/stm32u5xx_hal_timebase_tim.c` | Cube MSP / timebase (C) |
| `Src/tx_initialize_low_level.S` | ThreadX low-level init |
| `Src/app/SimpleAct/` | **SimpleAct** — UXF/SCXML chart, generated `simple_act.h`, model, actions |
| `Src/app/Demo/` | Optional **Demo** actives (hand-coded ping, no SCXML yet) |
| `Src/app/test_thread.cpp` | Temporary worker that exercises SimpleAct Start/Stop |
| `Src/system/include/` | CMSIS and STM32U5 HAL headers |
| `Src/system/src/cmsis/` | Startup, `system_stm32u5xx.c` |
| `Src/system/src/newlib/` | `syscalls.c`, `sysmem.c` |
| `Src/system/src/stm32u5xx/` | HAL sources (trimmed Cube subset in build) |
| `Src/system/BSP/` | Vendored board/component sources (excluded from build) |
| `Src/threadx/` | Eclipse ThreadX **6.5.2.202603_rel** (MIT) |
| `Src/cmsis_rtos_threadx/` | ST CMSIS-RTOS2 wrapper (`cmsis_os2.c`; tick glue) |
| `Src/framework/include/` | Portable Gallium API (`fw_active`, `fw_evt`, `fw_os_port`, …) |
| `Src/framework/source/` | `fw.cpp`, `fw_active`, `fw_model`, … |
| `Src/framework/threadx/` | U5 port + **`fw_os_types.h`** (`-I` selects placement types) |
| `Src/framework/linux/` | Host port + **`fw_os_types.h`** (not built on U5) |
| `Src/framework/include/` | **`fw_os_params.h`** (portable param/handle types) |
| `tools/` | `scxmlcc_all.bat` / `.ps1`, `scxmlcc_path.bat.example` → copy to `scxmlcc_path.bat` (gitignored) |

**Language:** Application and framework use **C++17** (`-fno-exceptions`, `-fno-rtti`, `-DFW_PORT_THREADX`). Cube/CMSIS/ThreadX/HAL stay **C**; final link uses **G++**.

## SCXML / scxmlcc (Gallium charts)

**SimpleAct** (`Src/app/SimpleAct/`):

| File | Role |
|------|------|
| `simple_act.uxf` | Behavior source of truth (pseudocode) |
| `simple_act.scxml` | Structure for scxmlcc (regen from UXF when chart changes) |
| `simple_act.h` | Generated state machine (`--gallium`; do not edit) |
| `simple_act_event_map.h` | Generated event map (same run) |
| `SimpleAct*.h/cpp`, `SimpleActInterface.h`, `SimpleActActions.cpp` | Active, model, interface events, transition actions |

**Manual (one chart):**

```bat
set SCXMLCC=C:\path\to\scxmlcc\build\src\Release\scxmlcc.exe
"%SCXMLCC%" --gallium -i Src\app\SimpleAct\simple_act.scxml -o Src\app\SimpleAct\simple_act.h
```

**All charts under `Src/app`:**

```bat
tools\scxmlcc_all.bat
```

**STM32CubeIDE pre-build** — Debug/Release runs **`tools/scxmlcc_all.bat`** before each build.

**`SCXMLCC`:** required. Set the environment variable to the full path of your `scxmlcc.exe` (Gallium build). Optional local override: copy **`tools/scxmlcc_path.bat.example`** to **`tools/scxmlcc_path.bat`** (gitignored) and edit the path. CubeIDE: **Project → Properties → C/C++ Build → Environment**, or a user/system variable if the IDE inherits it. If `SCXMLCC` is missing, pre-build prints instructions and fails.

After `.scxml` changes: **Clean → Build**, or `powershell -File tools\scxmlcc_all.ps1 -ProjRoot . -Force`.

## License

Original source and documentation in this repository (copyright Lawrence Lo) are under the [MIT License](LICENSE).

Bundled STM32 HAL/CMSIS, ST CMSIS-RTOS2 wrapper, Eclipse ThreadX, and BSP components keep their own licenses — see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
