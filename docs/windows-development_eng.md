# Windows Build Environment and Development History

This document tracks CANgaroo's Windows build environment, setup, verification scope, and future features. Update procedures and verification results together when the environment or functionality changes.

- Created / last updated: 2026-11-08 / 2026-12-11
- Repository: `E:\MyWorkspaces\CANgaroo`
- Current branch: `develop`; the initial `build/qt-20261108` branch was created from `master`.
- Target: Windows x64 / Qt 6.12.0 / MinGW / Release
- Language: English | [한국어](windows-development_kor.md)

## 1. Current status

| Item | Status | Evidence and scope |
| --- | --- | --- |
| Branch and remote tracking | Complete | `develop` tracks `origin/develop`; initial environment commit pushed |
| Qt Serial Port / Serial Bus | Complete | Installed by the user; both module files verified |
| pybind11 | Complete | Version 3.1.0 in `.deps/python/`; import verified with MinGW Python |
| Python development files | Complete | Python 3.9 headers and import library bundled with Qt tools |
| Release compilation and linking | Complete | Standard `cangaroo.exe` rebuilt after the 80% feature changes |
| Runtime deployment | Complete | windeployqt run; Python DLL and standard library copied |
| Process startup | Partially verified | Hidden process responded 15 seconds after launch |
| GUI display and clean exit | Not verified | No direct GUI interaction verified by the agent |
| Embedded Python scripts | Not verified | In-app script execution still needs testing |
| CAN / LIN communication | Not verified | Physical hardware tests required |
| Feature unit / mock API tests | Passed | CandleTimingTest 4/4; VectorTimingTest 9/9, including initialization/cleanup; existing full suite not run |
| Vector / Candlelight nominal 80% | Implemented | GUI presets and actual configuration path added; hardware validation pending |

Compilation success and feature validation are separate. Early limited process queries did not show the hidden test processes, leading to an incorrect assumption that they had exited. A later privileged query found those processes still running; they were then stopped. Process responsiveness does not establish successful GUI operation. The user subsequently closed the existing application, and the standard executable was rebuilt.

## 2. Installed environment and paths

| Component | Version / location | Purpose |
| --- | --- | --- |
| Qt | `E:\Qt\6.12.0\mingw_64` | Build and Qt runtime |
| MinGW | GCC 13.1.0 / `E:\Qt\Tools\mingw1310_64` | C/C++ compilation and linking |
| qmake | `E:\Qt\6.12.0\mingw_64\bin\qmake.exe` | Generate Makefiles |
| make | `E:\Qt\Tools\mingw1310_64\bin\mingw32-make.exe` | Parallel build |
| Build Python | 3.9.10 / `E:\Qt\Tools\mingw1310_64\opt\bin\python3.exe` | MinGW-compatible Python integration |
| Python headers | `E:\Qt\Tools\mingw1310_64\opt\include\python3.9` | Includes `Python.h` |
| Python import library | `E:\Qt\Tools\mingw1310_64\opt\lib\libpython3.9.dll.a` | MinGW linking |
| Python runtime | `E:\Qt\Tools\mingw1310_64\opt\bin\libpython3.9.dll` | Application runtime |
| Package installer Python | `C:\Users\hanun\AppData\Local\Programs\Python\Python315\python.exe` | pip download and installation |
| pybind11 | 3.1.0 / `.deps/python/pybind11` | C++ / Python binding headers |

Python 3.15 installs the header package; the application links against Python 3.9. To change the linked Python version, match headers, import library, DLL, standard library, and architecture, then rebuild.

Qt modules used include Core, Gui, Widgets, Xml, Charts, Svg, SerialPort, SerialBus, Network, and OpenGL-related modules. Optional PEAK, Kvaser, and ZsCanFd SDK configurations were not enabled. Vector and TinyCAN are included by default; hardware use may require additional vendor drivers. Vector requires the XL driver library at runtime.

## 3. Setup and troubleshooting history

| Issue | Applied resolution | Remaining work |
| --- | --- | --- |
| Missing Qt Serial Port / Serial Bus | User installed both Qt modules | Recheck after Qt updates |
| Missing pybind11 | Installed with pip `--target`, then moved from build to `.deps/python/` | Restore dependencies on a new clone |
| `python3-embed development package not found` | Disabled pkg-config integration through qmake arguments; supplied headers and library explicitly | Generalize Windows Python discovery |
| Python include auto-detection `SyntaxError` | Passed the pybind11 include directory explicitly | Original detection expression can still print a diagnostic |
| Cygwin sh / test selected during build | Restricted build-process PATH to Qt, MinGW, and Windows | System PATH unchanged |
| Candle `_snwprintf` compilation failure | Added `DEFINES+=STRSAFE_NO_DEPRECATE` | Consider replacing the deprecated API |
| Missing runtime DLLs next to EXE | Ran windeployqt and copied Python runtime files | Test on a clean Windows machine |
| Existing EXE locked during linking | Built a temporary executable; stopped remaining test processes after user closed the app; rebuilt standard EXE | Close the application before rebuilding |

Initial environment setup did not modify application sources or `.pro` files. FEAT-001 subsequently changed Vector/Candlelight sources, Vector qmake configuration, and test projects.

## 4. Reproduction steps

Run in PowerShell. Adjust machine-specific Qt, MinGW, Python, and repository paths on another PC. Check each command's exit status before proceeding.

### 4.1 Check branch and modules

```powershell
Set-Location E:\MyWorkspaces\CANgaroo
git status --short --branch
& E:\Qt\6.12.0\mingw_64\bin\qmake.exe -v
Get-ChildItem E:\Qt\6.12.0\mingw_64\modules -Filter '*Serial*'
```

Future features are intended to be developed on `develop`. Record feature scope and verification evidence below.

### 4.2 Install or restore pybind11

```powershell
.\scripts\windows\install-deps.ps1 -PythonExe 'C:\Users\hanun\AppData\Local\Programs\Python\Python315\python.exe'
```

The script uses `scripts/windows/requirements.txt` (`pybind11==3.1.0`) and installs into `.deps/python/` with `--upgrade`. The bundled MinGW Python has no pip, so another Python interpreter installs this header package. Equivalent direct installation:

```powershell
& 'C:\Users\hanun\AppData\Local\Programs\Python\Python315\python.exe' -m pip install --target E:\MyWorkspaces\CANgaroo\.deps\python pybind11==3.1.0
```

### 4.3 Build

```powershell
& E:\MyWorkspaces\CANgaroo\scripts\windows\build-qt.ps1
```

The tracked script automatically locates the repository, creates the build directory, and accepts `-QtDir`, `-MinGWDir`, and `-Jobs`. Python linking currently remains fixed to version 3.9. The initial script was committed in `04d5b59`.

Dependencies live under `.deps/python/`; generated output lives under `build/`. Both are ignored by Git. Deleting only build preserves dependencies. After a new clone or deletion of `.deps/`, reinstall dependencies first.

The equivalent low-level configuration is:

```powershell
$env:PATH = 'E:\Qt\6.12.0\mingw_64\bin;E:\Qt\Tools\mingw1310_64\bin;E:\Qt\Tools\mingw1310_64\opt\bin;C:\Windows\System32;C:\Windows'
$env:PYTHONPATH = 'E:\MyWorkspaces\CANgaroo\.deps\python'
New-Item -ItemType Directory -Force E:\MyWorkspaces\CANgaroo\build\qt-mingw-release\src | Out-Null
Set-Location E:\MyWorkspaces\CANgaroo\build\qt-mingw-release\src
& E:\Qt\6.12.0\mingw_64\bin\qmake.exe E:\MyWorkspaces\CANgaroo\src\src.pro `
    'CONFIG+=release' 'CONFIG+=c++20' 'CONFIG-=debug_and_release' `
    -after 'CONFIG-=link_pkgconfig' 'PKGCONFIG=' `
    'INCLUDEPATH+=E:/Qt/Tools/mingw1310_64/opt/include/python3.9' `
    'INCLUDEPATH+=E:/MyWorkspaces/CANgaroo/.deps/python/pybind11/include' `
    'LIBS+=E:/Qt/Tools/mingw1310_64/opt/lib/libpython3.9.dll.a' `
    'DEFINES+=STRSAFE_NO_DEPRECATE'
if ($LASTEXITCODE -ne 0) { throw 'qmake failed' }
& E:\Qt\Tools\mingw1310_64\bin\mingw32-make.exe -j8
if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
```

The app was built directly from `src/src.pro`. A complete root `cangaroo.pro` build with all tests has not been verified. Environment changes affect only the current process; the build script restores its PATH/PYTHONPATH afterward.

### 4.4 Prepare the local runtime directory

Recommended: run `.\scripts\windows\copy-runtime.ps1` from the repository root after closing the app. See section 19. The commands below retain the initial manual setup as a reference.

```powershell
$env:PATH = 'E:\Qt\6.12.0\mingw_64\bin;E:\Qt\Tools\mingw1310_64\bin;' + $env:PATH
$binDir = 'E:\MyWorkspaces\CANgaroo\build\qt-mingw-release\bin'
& E:\Qt\6.12.0\mingw_64\bin\windeployqt.exe --release --no-translations "$binDir\cangaroo.exe"
if ($LASTEXITCODE -ne 0) { throw 'Qt deployment failed' }
Copy-Item E:\Qt\Tools\mingw1310_64\opt\bin\libpython3.9.dll $binDir -Force
New-Item -ItemType Directory -Force "$binDir\lib" | Out-Null
Copy-Item E:\Qt\Tools\mingw1310_64\opt\lib\python3.9 "$binDir\lib" -Recurse -Force
```

Keep the entire bin directory. Copying only the EXE omits Qt/MinGW DLLs, platform plugins, and Python runtime files. The application locates bundled Python using `lib/python3.9/os.py`.

windeployqt reported missing Direct3D 12 `dxcompiler.dll` / `dxil.dll`; effects on features using those components have not been tested. Qt translations were excluded with `--no-translations`.

## 5. Artifacts and logs

| Item | Repository-relative path |
| --- | --- |
| Standard executable | `build/qt-mingw-release/bin/cangaroo.exe` |
| Temporary feature executable | `build/qt-mingw-release/bin/cangaroo-samplepoint80.exe` |
| Build script | `scripts/windows/build-qt.ps1` |
| Dependency installer / version pin | `scripts/windows/install-deps.ps1`, `scripts/windows/requirements.txt` |
| pybind11 files | `.deps/python/` |
| Initial compiler log | `build/qt-mingw-release/src/build.log` |
| Compatibility rebuild log | `build/rebuild.log` |
| Startup stderr / stdout | `build/startup-error.log`, `build/startup-output.log` |
| Feature final build log | `build/sample-point-final-build.log` |
| Standard EXE rebuild log | `build/sample-point-standard-build.log` |
| Candle test results | `build/tests/candle-timing-results.txt` |
| Vector test results | `build/tests/vector-timing-results.txt` |

Logs are local and may be overwritten. Summarize significant failures and verification evidence in the history below.

## 6. Follow-up work

- [ ] Verify visible main window, menus, and clean application shutdown.
- [ ] Run embedded Python scripts and import standard library modules.
- [ ] Verify CAN communication and logging using virtual or physical adapters.
- [ ] Verify DBC/LDF loading and Trace/Graph behavior.
- [ ] Run the deployed bin directory on Windows without Qt installed.
- [x] Build and run the new Candle / Vector feature tests individually.
- [ ] Run the entire existing Windows unit test suite.
- [x] Add repository discovery and Qt/MinGW path and Jobs parameters to the build script.
- [ ] Generalize Python 3.9 paths and automate runtime deployment.
- [ ] Improve Windows Python auto-detection and pkg-config handling.
- [ ] Consider replacing the deprecated Candle formatting function.
- [ ] Complete physical Vector/Candlelight tests for FEAT-001.

## 7. Feature tracker

| ID | Work | Status | Branch | Evidence |
| --- | --- | --- | --- | --- |
| ENV-001 | Windows Qt environment | Build complete; functional verification pending | Initial `build/qt-20261108`, then `develop` | Release linking and partial process startup check |
| FEAT-001 | Vector / Candlelight nominal 80% | Implemented; hardware verification pending | `develop` | Calculation/mock tests and Release build; details below |

Use Planned, In progress, Verification pending, Complete, or On hold. Record evidence before marking a feature complete.

## 8. Feature record template

### FEAT-XXX: Feature name

- Created / updated: YYYY-MM-DD / YYYY-MM-DD
- Status: Planned
- Branch:
- Issue / commit:
- Purpose and user scenario:
- Scope:
- Changed files:
- Environment / dependency changes:
- UI / settings / file-format changes:
- Hardware or driver requirements:
- Effects on existing functionality:

#### Implementation

- [ ] Agree on requirements and acceptance criteria.
- [ ] Implement.
- [ ] Update documentation.
- [ ] Verify and record results.

#### Verification

| Date | Environment / equipment | Procedure or command | Expected | Actual | Result / log |
| --- | --- | --- | --- | --- | --- |
| YYYY-MM-DD | | | | | Not run |

#### Known issues and follow-up

- Issue / reproduction conditions:
- Impact:
- Workaround:
- Follow-up:

#### Rollback

- Code rollback procedure:
- Settings / data compatibility considerations:

## 9. Environment and development history

| Date | ID | Change | Outcome / remaining work |
| --- | --- | --- | --- |
| 2026-11-08 | ENV-001 | Created initial branch; installed/checked modules; linked MinGW Python and pybind11; added compatibility flags | Release EXE generated |
| 2026-11-08 | ENV-001 | Deployed Qt/MinGW and Python runtime files | Process responsive at 15 seconds; GUI/functionality not verified |
| 2026-11-08 | ENV-001 | Moved build script to `scripts/windows/`; created build directory automatically | Script survives build deletion |
| 2026-11-08 | ENV-002 | Moved pybind11 into `.deps/python/`; pinned version and added installation script | Included in initial environment commit |
| 2026-11-08 | GIT-001 | Created develop; configured local author; committed and pushed `04d5b59` | Complete |
| 2026-11-08 | DOC-001 | Created build documentation and feature template | Verification scope recorded |
| 2026-11-08 | FEAT-001 | Added Vector/Candlelight nominal 80% and tests | Build and tests passed; hardware verification pending |
| 2026-11-08 | BUILD-002 | Built temporary EXE, then standard cangaroo.exe | Complete |
| 2026-11-08 | DOC-002 | Renamed Korean document with `_kor`, filled gaps, created `_eng` counterpart | Versioned with feature changes |

## 10. References

- [Project README](../README.md)
- [Root qmake project](../cangaroo.pro)
- [App qmake project](../src/src.pro)
- [Python integration](../src/core/PythonEngine.cpp)
- [Test projects](../tests/tests.pro)
- [Detailed 80% feature record, Korean](can-sample-point.md)
- [Vector backend origin, modifications, and license](../src/driver/VectorDriver/qtvectorcan/README.md)

## 11. Dependency directory separation

- `.deps/python/`: installed pybind11 files moved from `build/python-deps`; ignored by Git.
- `scripts/windows/requirements.txt`: tracked version pin.
- `scripts/windows/install-deps.ps1`: tracked installation/restoration procedure.
- `scripts/windows/build-qt.ps1`: tracked build procedure; repository root detected automatically.
- Python development files remain in the Qt installation. Deployment copies the Python DLL and standard library beside the output executable.
- Deleting build requires rebuilding and redeploying runtime files. `git clean -fdx` also removes ignored `.deps/`; restore it with the dependency installer.
- Update requirements and this document when adding, removing, or changing dependencies. `--upgrade` installs the version specified in requirements into the target directory.

## 12. Git state and 80% feature details

### 12.1 Repository and commits

- Origin fetch/push: `git@github.com:ungkyu/CANgaroo.git`
- GitHub: https://github.com/ungkyu/CANgaroo
- Current branch / upstream: `develop` / `origin/develop`
- Initial environment commit: `04d5b59` — `build: add Windows Qt build scripts and dependency setup`
- That pushed commit contains `.gitignore`, the original Korean document, build/installation scripts, and requirements.
- Repository-local author: `ungkyu.han <hanungkyu@gmail.com>`.
- Follow-up change set: 80% support, tests, and bilingual documentation. Commit title: `feat: add 80% CAN sample point support and bilingual docs`. Check Git for the actual commit ID and remote synchronization status.
- `windows-development.md` was renamed to `windows-development_kor.md`; this file is its English counterpart. Maintain both together.

### 12.2 FEAT-001: nominal sample point 80%

**Vector:** added nominal 80.0% alongside 87.5%. An app-local backend derived from Qt Serial Bus v6.12.0 replaces the stock plugin for this integration; the installed Qt plugin is unchanged. Classic CAN uses `xlCanSetChannelParams`; CAN FD uses `xlCanFdSetConfiguration`. Selected timing is applied before channel activation, without a later bitrate setter overwriting it.

Missing initialization access, XL configuration errors, and FD sample points that cannot be represented exactly cause connection failure. Vector FD data 5/10 Mbps has 16/8 TQ with the current 80 MHz timing clock, so those data presets expose 87.5% rather than inexact 80%. Old saved 80% settings for those combinations must be reselected. Existing FD nominal combinations such as 800 kbps / 87.5% can also be inexact and are rejected.

**Candlelight / gs_usb:** calculate exact nominal 80% entries using the device's BRP range/increment and TSEG1/TSEG2 limits while preserving the original bit period. This also runs when applying saved settings without opening the GUI. Existing presets remain; the Candle FD data table is unchanged.

170 MHz / 500 kbps and 48 MHz / 800 kbps can represent 80%. A 48 MHz / 500 kbps bit occupies 96 clock cycles, so exact 80% is impossible; the GUI does not offer it. Exact 80% cannot be forced on every hardware/bitrate combination without changing the clock or bitrate.

### 12.3 Changed file groups

| Group | Main paths | Purpose |
| --- | --- | --- |
| Initial setup, committed | `.gitignore`, `scripts/windows/*.ps1`, `scripts/windows/requirements.txt` | Dependency separation, version pinning, install/build |
| Candlelight | `src/driver/CandleApiDriver/CandleApiInterface.*`, `CandleApiTiming.*` | Capability-constrained 80% calculation, presets, actual configuration |
| Vector | `src/driver/VectorDriver/VectorInterface.*`, `VectorDriver.cpp`, `VectorDriver.pri`, `VectorTiming.h` | Pass GUI values, integrate backend, calculate integer TQ segments |
| Qt-derived backend | `src/driver/VectorDriver/qtvectorcan/` | Extended XL configuration; provenance/modifications/license recorded in README |
| Tests | `tests/candle_timing/`, `tests/vector_timing/`, `tests/tests.pro` | Calculation and mock XL coverage; Candle test registered on Windows |
| Documentation | `docs/windows-development_kor.md`, `docs/windows-development_eng.md`, `docs/can-sample-point.md` | Progress, reproduction, detailed feature history |

### 12.4 Verification and artifacts

- CandleTimingTest: 4 passed / 0 failed. VectorTimingTest: 9 passed / 0 failed. Totals include Qt Test initialization and cleanup entries.
- Vector tests use mocked XL APIs, covering selected timing delivery, permission/API failure before activation, prevention of bitrate overwrites, exact integer TQ, and FD segment bounds.
- Test executables: `build/tests/candle_timing_test.exe`, `build/tests/vector_timing_test.exe`.
- Each new `tests/<name>/<name>.pro` project was built individually with qmake and mingw32-make. Include Qt/MinGW bin directories in PATH when running tests.
- A running standard EXE initially blocked linking, so `cangaroo-samplepoint80.exe` was generated temporarily.
- After the user closed the app and the remaining hidden test processes were stopped, the standard build script compiled/linked `cangaroo.exe` successfully.
- Latest standard executable: `build/qt-mingw-release/bin/cangaroo.exe`, build verified at 18:30 KST on 2026-11-08.
- Manual selection of the new GUI presets, settings save/reload, and physical Vector/Candlelight communication remain unverified.

## 13. FEAT-002: Initialize Tx Generator intervals from DBC cycle times (2026-11-08)

- Parse per-message `BA_ "GenMsgCycleTime" BO_ <ID> <ms>;` and use it as the initial interval when adding a DBC message.
- If the message has no explicit value, use `BA_DEF_DEF_ "GenMsgCycleTime" <ms>;` when present. If neither is defined, register **0 ms**.
- Explicit values override defaults, including explicit zero. Negative, fractional, and out-of-int-range message values are treated as zero.
- Store the cycle time in the message model and copy it during database updates. Extended-ID DBC message attributes are supported.
- Newly added DBC messages no longer receive a hardcoded 100 ms interval. Existing generator rows and saved user intervals are not automatically overwritten.
- Allow zero in the Interval spin box and expand its maximum to 2,147,483,647 ms, preventing large DBC intervals from being truncated when selected.
- **0 ms means unspecified / no cyclic transmission.** It is not converted into a 1 ms transmit loop. Starting cyclic transmission at zero is rejected; changing a running row to zero stops its cyclic transmission. Send Once remains available.
- Manual message addition still uses the Interval control, initially 100 ms.
- DBC parser tests: 37 passed / 0 failed, including initialization/cleanup. Coverage includes missing/explicit/default values, precedence, zero, negative/fractional/overflow values, unrelated IDs/scopes, large intervals, extended IDs, and database updates.
- Test results: `build/tests/dbc-cycle-time-results.txt`. Application build log: `build/dbc-cycle-time-build.log`.
- GUI interaction and hardware transmission timing require separate verification. Commit title: `feat: initialize Tx intervals from DBC cycle times`. Check Git for the actual commit ID and remote synchronization status.
- Release compilation/linking completed: FEAT-002 is included in the standard `build/qt-mingw-release/bin/cangaroo.exe`.

## 14. FEAT-003: Tx Generator search and duplicate removal (2026-11-08)

- Added a search box above the transmission list. Search message names, hexadecimal/decimal CAN IDs, and interfaces without case sensitivity. All whitespace-separated terms must match, potentially across different columns.
- Filtering affects visibility only: hidden messages continue transmitting. Reapply the filter after list rebuilds, additions, and row updates.
- Hidden rows are deselected and a hidden current item is cleared. Select All selects visible rows only, preventing hidden rows from remaining targets for bulk transmission, edits, or removal.
- Reapply the existing Available Messages search after refreshing the left-hand DBC list, and clear hidden selections there as well.
- The Remove Duplicates button examines the entire transmission list, including filtered-out rows.
- Duplicate identity: **same interface + CAN ID + Standard/Extended + Classic/FD + BRS + RTR + payload (including length) + interval**. Preserve different channels, data, or intervals even when the CAN ID matches.
- Display names and RUN/STOP states are excluded from the key. Preserve the first registered row's configuration/state and remove later duplicates. Saved interface names distinguish unresolved interfaces.
- The result dialog reports total rows removed and each removed row's original row number, name, CAN ID, interface, interval, payload, and whether it was transmitting. Show the first eight entries in the summary and the complete list under Details. Also report when no duplicates exist.
- Refresh the send schedule after removal. Removed running rows stop generating future repetitions; frames already queued in the driver cannot be recalled.
- Main files: `TxGeneratorWindow.cpp/.h/.ui/.pri`, `TxGeneratorListUtils.h`, `tests/tx_generator_list/`, `tests/tests.pro`.
- TxGeneratorListTest: 4 passed / 0 failed, including initialization/cleanup. Covered whitespace/case/multi-term/ID searches and duplicate keys that preserve differences in interface, frame format, payload, and interval.
- Test results: `build/tests/tx-generator-list-results.txt`. Application build log: `build/tx-generator-list-build.log`.
- Manual GUI interaction and hardware transmission behavior remain unverified. Commit title: `feat: add Tx Generator search and duplicate removal`. Check Git for the actual commit ID and remote synchronization status.
- Standard cangaroo.exe Release compilation/linking completed after retrying an initial output-file access denial.

## 15. FEAT-004: Separate live message editor (2026-11-08)

### Usage and when changes apply

- Preserve the existing double-click editor and its OK/Cancel behavior.
- Select a row in the right-hand transmission list and click **Live Edit** to open a separate non-modal dialog. Selecting multiple rows opens one dialog per message.
- Reopening the same row raises its existing dialog. Separately registered rows remain independently editable, even when CAN IDs match.
- Commit a signal or data-byte cell with Enter or by selecting another cell to apply the value immediately. No additional OK is required. Interval changes apply through the spin buttons or when numeric entry is committed.
- While stopped, update values/intervals only: do not transmit a frame or start RUN automatically.
- While cyclic transmission is running, the next scheduled frame uses the latest data. Interval changes update the existing scheduler without adding an immediate extra transmission.
- Setting interval to zero stops that message's cyclic transmission. Setting it positive afterward does not restart it; use the existing RUN button.
- Closing the dialog preserves applied values and does not change transmission state.
- The live dialog edits payload bytes, signal values, and interval only. ID, DLC, Standard/Extended, RTR/FD/BRS, and interface are displayed but must be changed through the existing editor.

### Synchronization and lifecycle

- Synchronize changes from the list, existing OK editor, random payload action, and transmission state to open dialogs. Avoid rebuilding active data editors for status/interval-only changes.
- Bind dialogs to runtime UUIDs rather than row indices so preceding-row removal or list rebuilds cannot redirect edits to another message.
- Close dialogs for removed messages, including duplicate removal. Also close them on project load, setup changes, and Generator object destruction.
- In live mode only, reject invalid hex-byte cells and non-finite signal values. Preserve the original RawTx editing mode.

### Implementation and verification

- New files: `TxLiveEditDialog.h/.cpp`, `TxLiveEditUtils.h`, `tests/tx_live_edit/`.
- Integration: `TxGeneratorWindow.h/.cpp/.ui/.pri`, `RawTxWindow.h/.cpp`, `tests/tests.pro`.
- TxLiveEditTest: 5 passed / 0 failed, including initialization/cleanup. Verified that payload edits preserve ID/length/interface/frame format, positive interval edits do not start a stopped message, running interval edits retain state, and zero stops without a later automatic restart.
- Test results: `build/tests/tx-live-edit-results.txt`. Application build log: `build/tx-live-edit-build.log`.
- Standard `build/qt-mingw-release/bin/cangaroo.exe` Release compilation/linking completed.
- Multi-dialog GUI interaction, editing/removing rows, and physical cyclic transmission have not yet been verified.
- Commit title: `feat: add separate live editors for Tx Generator messages`. Check Git for the actual commit ID and remote synchronization status.

## 16. FEAT-005: Signal List tab in Available Messages (2026-11-08)

- Tab order: **Message List → Signal List → Layout View**. Preserve existing message search and layout functionality.
- List signals from the DBCs associated with the currently selected interface. Columns: Signal, Message, CAN ID, and DBC.
- Search a signal name to identify its owning CAN message name and ID. Also support message names, hexadecimal/decimal IDs, and DBC names. Searches are case-insensitive and require all whitespace-separated terms to match.
- Select signals and click the existing **Add DBC Message** button, or double-click a signal row, to add the owning CAN message to the right-hand transmission list.
- Allow multi-selection. When multiple selected signals belong to one message, add that message only once per operation. Keep definitions from different DBCs distinct.
- Repeatedly adding a message already in the transmission list remains allowed, matching existing behavior; use Remove Duplicates when required.
- New messages retain existing DBC GenMsgCycleTime/default handling, falling back to zero when unspecified. Adding messages never starts transmission.
- Switching tabs updates the Add button based on that tab's selection. Filtering clears hidden selections/current rows; interface/DBC list refreshes preserve search text.
- Main files: `TxSignalListWidget.h/.cpp`, `TxGeneratorWindow.h/.cpp/.ui/.pri`, `tests/tx_signal_list/`, `tests/tests.pro`.
- TxSignalListTest: 5 passed / 0 failed, including initialization/cleanup. Qt offscreen widget tests cover owning-message lookup, identically named signals in distinct messages, deduplicated parent selection, filter persistence/selection cleanup, extended-ID display, and double-click addition requests.
- Test results: `build/tests/tx-signal-list-results.txt`. Application build log: `build/tx-signal-list-build.log`.
- The offscreen platform reported font/size-hint warnings, but all tests passed. Full-application manual GUI and hardware transmission checks remain separate work.
- Commit title: `feat: add signal lookup and source licensing notices`. Check Git for the actual commit ID and remote synchronization status.
- Standard cangaroo.exe Release compilation/linking completed. Block selection signals while replacing DBC lists to avoid previewing stale selections.

## 17. Source-publication licensing notices (2026-11-08)

- Maintainer policy: publish this fork's source, tests, scripts and documentation only; no planned EXE/DLL/SDK distribution.
- Preserve original LICENSE, copyright and component-specific SPDX alternatives; no blanket root-license replacement.
- Add GPL-2.0-or-later identifiers to new application/test/build code, and dated change notices to modified files.
- Correct the Vector README's GPLv2-only selection; select Qt's offered GPLv3 alternative for the combined open-source Qt Charts configuration.
- Add GPLv2/GPLv3/LGPLv3 texts under LICENSES, THIRD_PARTY_NOTICES.md, docs/licensing_kor.md, docs/licensing_eng.md, and README guidance.
- Do not claim that proprietary driver combinations or all firmware have passed a complete rights audit; see licensing documents for scope and unresolved items.
- No behavioral changes: notices, comments and documentation only. Group these notices with Signal List under `feat: add signal lookup and source licensing notices`. Check Git for the actual commit ID and remote synchronization status.

## 18. FEAT-006: CAN nominal 80% + CAN FD data 75% combination (2026-11-09)

- Add 75.0% to Candlelight/gs_usb and Vector FD data-phase sample points. Preserve nominal sample point options and existing data presets.
- Candlelight: preserve the actual bit period of each existing FD bitrate while calculating exact 75% BRP/TSEG values. Add results to `_fdTimings`, shared by GUI presets and USB configuration of saved settings.
- Use the existing FD table's conservative limits (TSEG1≤31, TSEG2≤16, BRP≤32). This does not implement additional device-specific data capability queries; physical validation remains required.
- Supported calculations: 160MHz existing rates 1/2/4/5/8Mbps; 80MHz 1/2/4/5Mbps; 48MHz 1/2/3/4Mbps. Do not duplicate the existing 16MHz 75% presets.
- Exact 75% is impossible for the existing 170MHz rates 1/2/5/10Mbps, 125MHz rates 1/2.5/5Mbps, and 80MHz 8Mbps; do not add misleading presets.
- Vector: add 75% for FD data 0.5/1/2/4/5/10Mbps and accept 750 in the XL backend's data sample point key. Nominal accepted values remain unchanged. Pass actual 75% data segments to the XL API.
- Vector 8Mbps uses 10 TQ with the 80MHz timing clock and cannot represent exact 75%. Do not advertise it; reject an impossible saved request before channel activation.
- Tests: CandleTimingTest 22 passed / 0 failed; VectorTimingTest 16 passed / 0 failed, including initialization/cleanup. Covered exact ratios, bit-period preservation, FD segment bounds, mocked XL configuration delivery, and rejection of inexact combinations.
- Results: `build/tests/candle_timing-fd75-results.txt`, `build/tests/vector_timing-fd75-results.txt`. Application build log: `build/fd75-build.log`.
- Manual GUI interaction and physical CAN communication remain unverified. Commit title: `feat: support 80% nominal and 75% CAN FD data sample points`. Check Git for the actual commit ID and remote synchronization status.
- Standard `build/qt-mingw-release/bin/cangaroo.exe` Release compilation/linking completed.

- The requested combination is **CAN Nominal sample point 80.0% + CAN FD Data sample point 75.0%**; for example, nominal 500kbps / 80% and data 2Mbps / 75%.
- Vector mock XL API tests configure nominal=800 and data=750 simultaneously. Candlelight combines existing nominal 80% timings with the new data 75% timings, only where both can be represented by the device clock and bitrate combination.

## 19. BUILD-003: Local Windows runtime copy script (2026-11-09)

- Add `scripts/windows/copy-runtime.ps1`. Keep compilation in build-qt.ps1 and local runtime preparation in a separate script.
- Default target: beside `build/qt-mingw-release/bin/cangaroo.exe`. Run windeployqt for Release DLLs/plugins/compiler runtime; copy Python 3.9 runtime/extension dependency DLLs and standard library from the MinGW opt installation.
- Accept `-QtDir`, `-MinGWDir`, and `-ExePath`; detect the repository root automatically.
- Validate inputs and core outputs; fail on errors. Merge the standard library with robocopy without purging destination files. Restore PATH afterward.
- Copy modules available in the installed kit; do not provide missing extensions. The current kit's missing `_ssl` is not repaired by copying. Optional resources such as Tcl/Tk require separate verification.
- Do not copy vendor adapter SDKs/drivers such as Vector XL. This prepares local execution only; it does not publish binaries or commit runtime files.

```powershell
# From the repository root
.\scripts\windows\build-qt.ps1
.\scripts\windows\copy-runtime.ps1

# When the EXE is in another directory
.\scripts\windows\copy-runtime.ps1 -ExePath '.\build\local-run\cangaroo.exe'
```

- Verified deployment into build/runtime-smoke initially containing only the EXE, including Qt DLLs, qwindows, MinGW and Python runtime files. Also applied to the standard bin directory.
- Executed a copied Python interpreter with minimal PATH and verified the copied standard library and json/encodings/math/zlib. Physical CAN hardware was outside this check.
- Logs: `build/runtime-copy-smoke.log`, `build/runtime-copy.log`. Test interpreter and generated runtime files remain ignored under build.
- Commit title: `build: add Windows runtime copy script`. Check Git for the actual commit ID and remote synchronization status.

## 20. FEAT-007: Selected signals from multiple CAN messages in one live panel (2026-11-10)

- Preserve per-message Live Edit and the existing double-click OK/Cancel editor. Open a single non-modal window with **Signal Panel** below the transmission list.
- The left side lists signals from DBC messages already registered in the transmission list. Search signal/message/ID/interface, select multiple entries, and use **Add Selected Signals** or double-click to pin them on the right.
- Show message name and source row number, CAN ID, interface, signal, value, unit, interval and transmission state. Pin only desired signals; do not duplicate the same signal of the same registered message.
- Commit a Value cell with Enter or focus change to update only that signal's bits in the current authoritative message. Preserve other signals, ID/format/interface, interval and transmission state.
- Stopped messages only change values: never start RUN or send automatically. Running messages use new values on the next existing scheduled send. The panel has no direct send/start control.
- Synchronize existing Live Edit, OK editor, Randomize Data, interval and RUN/STOP changes. Runtime UUIDs distinguish separately registered rows even when names/IDs match.
- **Remove from Panel** removes displayed signals only, leaving the CAN message and transmission intact. Removing a source transmission row also removes its pins.
- Closing/reopening preserves session selection. Project reload, setup changes and Generator destruction reset it. Project persistence of the selected signal layout is outside this change.
- Reject invalid/non-finite numbers, DBC/bit-range violations, inactive multiplexed signals and RTR signal edits. Display actual quantized physical values after committing edits.
- New files: `TxSignalPanel.h/.cpp`, `tests/tx_signal_panel/`. Integration: `TxGeneratorWindow.h/.cpp/.ui/.pri`, `tests/tests.pro`.
- TxSignalPanelTest: 6 passed / 0 failed, including initialization/cleanup. Qt offscreen coverage includes multiple messages with matching IDs, partial-bit edits, other-bit/state/interval preservation, duplicate pin prevention, filtering, removing pins versus messages, reopen behavior, source deletion and queued refresh, signed/scaled/64-bit bounds, and multiplexer activation.
- Results: `build/tests/tx-signal-panel-results.txt`. Application log: `build/tx-signal-panel-build.log`. Offscreen font/size-hint warnings occurred; physical transmission and full-application manual GUI checks remain separate.
- Commit title: `feat: add multi-message live signal panel`. Check Git for the actual commit ID and remote synchronization status.
- Standard `build/qt-mingw-release/bin/cangaroo.exe` Release compilation/linking completed.

## 21. FEAT-008: BLF trace replay (2026-12-10)

- Add Vector BLF (`*.blf`) to Replay > Load. Map BLF CAN1/CAN2 channels to output interfaces, then press Play. Existing speed, RX/TX filters, loop and measurement Autoplay settings apply.
- Opening a file does not transmit. Playback starts with Play or the existing measurement-start Autoplay behavior. Physical transmission requires open interfaces and appropriate CAN/CAN FD settings. Error frames are loaded for display but are not sent to hardware, following existing Replay behavior.
- Implement native C++ BlfReader with no additional Python runtime packages. Read uncompressed/zlib containers, objects spanning containers, object header versions 1/2, and 10-microsecond/nanosecond timestamps.
- Support CAN_MESSAGE(1), CAN_MESSAGE2(86), CAN_ERROR_EXT(73), CAN_FD_MESSAGE(100), CAN_FD_MESSAGE_64(101). Preserve standard/extended ID, RTR, RX/TX, FD/BRS/ESI, up to 64 payload bytes and original one-based channel numbers. Read times relative to file start, convert to microseconds and stable-sort by timestamp.
- Skip non-CAN events; this is not support for every BLF object/compression variant. Reject truncation, invalid sizes/compression/DLC and prevent partial replay on failure. Bound each object/container to 64 MiB. The complete message list remains in memory, as with existing Replay; large-file memory use remains a consideration.
- Add zlib development headers/link library as a build dependency. The current MinGW kit supplies zlib 1.2.13; the resulting executable introduces no additional zlib DLL dependency. Update README, THIRD_PARTY_NOTICES and LICENSES/Zlib.txt. Source-only publication policy remains unchanged.
- Use python-can 4.6.1 as a format reference and optional fixture generator only. Its local .deps/blf-test installation is ignored and unnecessary at application runtime. Store the generator and synthetic BLF fixtures in tests/blf_reader.
- BlfReaderTest: 7 passed / 0 failed including initialization/cleanup. Cover independent python-can fixtures, raw/zlib input, channels, FD, RTR, errors, split objects, timestamp units and malformed input. Results: `build/tests/blf-reader-results.txt`.
- Standard Release compilation/linking completed: `build/qt-mingw-release/bin/cangaroo.exe`; log: `build/blf-replay-build.log`. User-provided files, full manual GUI operation and physical CAN replay remain unverified.
- Commit title: `feat: add BLF trace replay support`. Check Git history for the actual commit ID and remote synchronization status.
- The inherited Windows pybind11 path auto-detection command in src.pro prints a Python SyntaxError. build-qt.ps1 supplies explicit pybind11/Python include paths and the import library, and qmake/make completed with exit code 0. Cleanup of that inherited auto-detection command is outside this BLF change.

## 22. SYNC-001: Rebase validation against the fork parent (2026-12-10)

- Commit and push BLF support on the original develop as `77ee534` (`feat: add BLF trace replay support`).
- Register `https://github.com/Schildkroet/CANgaroo.git`, the GitHub fork parent, as upstream. Synchronize with this direct parent rather than the top-level ancestor HubertD/cangaroo.
- At fetch time upstream/master is `f77bfb6` (2026-12-08). Since common ancestor `7be6596`, it contains 36 upstream commits while the original develop contains 10 fork commits.
- Preserve local/remote develop and rebase the 10 fork commits onto upstream/master on separate branch `integration/upstream-20261210`. This includes upstream version 0.7.3, Hardware dialog, a shared Python interpreter, driver fixes and 144MHz Candle timing presets.
- Resolve conflicts by retaining both upstream driver/Python tests and fork tests in tests/tests.pro. In DbcParser.h/.cpp combine explicit ProtocolType precedence/J1939 defaults with GenMsgCycleTime defaults/per-message periods. Add a regression test for mixed attributes in either declaration order.
- Upstream also fixes the Windows pybind11 include-path discovery; the Python SyntaxError recorded for the earlier BLF build no longer occurs on this integration branch.
- Keep the rebased result on a separate review branch. No force push replacing published develop commit IDs was performed. Build outputs produced while on integration refer to the integrated code.
- Integrated Release build succeeded (exit 0), log: `build/upstream-rebase-build.log`. Passed DBC 39, Candle timing 22, Vector timing 16, Tx Generator list 4, Live Edit 5, Signal List 5, Signal Panel 6, BLF 7 and Python engine 6 tests, including each suite's initialization/cleanup. Results: `build/tests/rebase-*-results.txt`. Qt deprecation/offscreen warnings remain; physical communication and full manual GUI validation were not performed.
- Upstream CandleDriverTest simulated gs_usb tests also passed: 287 passed / 0 failed. Across 10 test executables: 397 passed / 0 failed, including initialization/cleanup. Results: `build/tests/rebase-candle_driver-results.txt`. Commit validation notes and the additional regression test as `test: validate upstream rebase integration` and push integration/upstream-20261210.

## 23. FIX-001: Candlelight bus-load display (2026-12-10)

- Working branch: `integration/upstream-20261210`. Account for observed RX frames and matched TX echoes in CandleApiInterface. Previously CAN traffic did not update its accumulated bits, leaving Load at zero.
- Do not count USB submission itself. Failed writes, transmissions without echoes, unmatched echoes and error/overflow notifications do not add normal-frame occupancy. Never count the same TX at both submission and echo.
- For CAN FD+BRS, charge arbitration and ACK/EOF overhead at nominal bitrate and the estimated remaining data phase at the actually applied FD data bitrate, including automatic timing selection. Without BRS use nominal bitrate throughout. RTR DLC does not contribute data bytes.
- This is an estimate using approximate overhead/stuffing. Unreported errors/retries and USB reception losses cannot be reconstructed. Firmware may echo TX before actual ACK, so this is not a guarantee of measured physical bus occupancy.
- CAN Bus Interface Status updates Load (%) from occupancy deltas about every 500ms, bounded to 0–100%. Drivers without occupancy support retain their existing calculation. The separate Graph Bus Load calculation is outside this change.
- Reset bits/occupancy on measurement open and Clear statistics. Rebaseline after Clear and handle counter decreases without unsigned underflow causing a 100% spike. Do not change transmission scheduling, bit timing or TX-error counting behavior.

### TX-error inquiry findings

- TX errors are not the CAN controller TEC. They increment when the shared USB write lock exceeds 200ms, a USB transmission fails (including the 150ms frame-write wait), or the pending TX echo queue exceeds 256 entries. The counter alone cannot distinguish these paths; default logging does not record each failure reason.
- Add messages one by one or increase intervals to isolate conditions. Correlate ACK/Bit/Stuff/CRC/BusOff events and RX overruns in Trace. Error-frame availability depends on firmware support.
- Verify actual reception using another interface. Check an ACK-capable peer, matching nominal/data bitrate and sample point settings, termination/wiring and direct USB/cable conditions. Do not attribute the cause to a particular USB2CANFDV2 firmware version without evidence.
- No diagnostic/per-reason logging feature was added for this inquiry.
- References: https://github.com/candle-usb/candleLight_fw/blob/master/README.md (echo limitations), https://docs.kernel.org/networking/can.html (error frames/bus state).
- Validation: CandleDriverTest 289 passed / 0 failed including initialization/cleanup. Cover RX/TX single counting, exclusion of unconfirmed/failed/error events, RTR, FD BRS phase rates/automatic selection, reset/open and percentage limits/counter decreases. Results: `build/tests/candle-bus-load-results.txt`. Standard Release EXE build succeeded (exit 0), log: `build/candle-bus-load-build.log`. Physical USB2CANFDV2 and full manual GUI validation were not performed. Commit title: `fix: report Candlelight bus load with CAN FD rate correction`. Remote branch: `integration/upstream-20261210`. Check Git history for the actual commit ID and push status.

## 24. FIX-002: Show only checked interfaces in runtime lists (2026-12-11)

- Working branch: `integration/upstream-20261210`. Exclude unchecked interfaces and discovered-but-unconfigured adapters from CAN interface status and runtime interface selection.
- Add MeasurementSetup::getEnabledBusInterfaces(): preserve setup order, omit duplicate IDs and InvalidBusInterfaceId. A device referenced by multiple networks is active when at least one reference is checked.
- Status lists only enabled, present interfaces and uses enabled entries for effective bitrates. Rebuild immediately after setup/project changes; clear the tree when all are unchecked. Do not start periodic device statistics queries while measurement is stopped.
- Filter Tx Generator, RawTx message editor, Replay output mappings and Gateway Source/Destination choices. Refresh open widgets when setup changes.
- Preserve valid choices. If the selected adapter becomes disabled, clear the Tx Generator/RawTx/Gateway selection and reset Replay to Trace only. Never silently reroute to another enabled adapter. Reject DBC/Manual additions with an empty Tx Generator selection instead of interpreting it as interface ID 0.
- Preserve registered transmission messages. Retain a disabled saved Gateway target's original ID/name for saving and restoring when checked again.
- Keep setup device-add/selection and Hardware discovery lists intact so users can re-enable devices. Do not filter Backend's discovery inventory globally. Historical Trace filters and Graph signal lists are outside this runtime-combo change.
- EnabledInterfacesTest: 9 passed / 0 failed including initialization/cleanup. Exercise actual status/Tx Generator/RawTx/Replay/Gateway widgets offscreen with fake adapters: checkbox changes, all unchecked, unconfigured devices, duplicate/invalid IDs, selection restoration, preventing implicit rerouting and Gateway target persistence. Results: `build/tests/enabled-interfaces-results.txt`.
- The test backend creates no hardware or BusTrace, causing an unused Gateway connection warning; offscreen font warnings also occur. Actual transmission and full-application manual GUI validation were not performed.
- Standard Release EXE build succeeded (exit 0). Log: `build/enabled-interfaces-build.log`. Commit title: `fix: hide unchecked interfaces from runtime selections`. Remote branch: `integration/upstream-20261210`. Check Git history for the actual commit ID and push status.
