Implement a polished, production-quality **Execution Trace Recorder** for ReCode, covering both the VS Code frontend and the C++ backend.

The current Windows implementation must use Microsoft's `TTD.exe`, but the architecture MUST NOT expose TTD-specific concepts through the generic core contract. The recorder must be designed so that another provider (for example Linux `rr`, Intel PT, or a future custom recorder) can be added later without redesigning the frontend.

Before coding, inspect the existing repository architecture, frontend conventions, RPC patterns, debugger services, tests, and existing `services/debugger/win_ttd` code. Reuse existing infrastructure and visual components wherever appropriate.

Also consult the current official Microsoft documentation for **"Time Travel Debugging - TTD.exe command line utility"** before finalizing the implementation. Do not blindly trust the option list below if the installed/current tool differs.

# 1. User workflow

The primary entry point is the ReCode project tree.

When the user right-clicks:

`recode/traces`

add:

`Record Trace...`

This opens a dedicated editor tab:

`ReCode Trace Recorder`

Do NOT put the main recorder controls into the VS Code status bar.

The recorder should feel like a first-class ReCode editor, consistent with the existing ReCode UI shown in the supplied screenshots.

The page should be visually rich, spacious, polished, and useful even before recording begins.

Think of it as a recording dashboard, not a plain settings form.

---

# 2. Main visual design

Design the editor around several visually distinct areas.

## Header / hero area

At the top show:

- title: `Execution Trace Recorder`
- selected provider badge, e.g. `Windows TTD`
- provider health:
  - Ready
  - TTD not found
  - Requires elevation
  - Invalid custom executable
  - Recording
- short description of what will be captured
- current output destination

Example concept:

`Execution Trace Recorder        [ Windows TTD · Ready ]`

Under it, have a prominent target selector and recording control.

The page should look intentional and modern, with cards, clear hierarchy, restrained use of icons, meaningful state colors using VS Code theme variables, subtle separators, progress indicators, and good empty states.

Do NOT hardcode colors incompatible with VS Code themes.

Support both dark and light themes.

---

# 3. Target selection: Launch vs Attach

Use a prominent segmented/card selector:

`Launch Process` | `Attach to Process`

Both should have excellent UX.

## Launch Process

Allow three convenient ways to select an executable:

1. select an executable known to the current ReCode project;
2. select from project-related executable artifacts if such metadata already exists;
3. `Browse...`, using the native VS Code file picker.

Do not build a custom fake file browser.

Fields:

- Executable
- Arguments
- Working directory
- optional environment overrides if this fits existing project/runtime abstractions

The selected executable should be displayed as a visually attractive target card with:

- file name
- full path
- architecture if known
- icon
- arguments summary

Remember that TTD's `-launch` mode must be the final TTD mode argument and is the mode that allows program arguments.

## Attach to Process

Do NOT build a giant process chooser inside the webview.

Use VS Code's native `window.showQuickPick()` UI so selecting a process feels like the normal upper VS Code search / command interface.

QuickPick entries should preferably display:

- process name
- PID
- executable path when available
- architecture when available
- maybe user/elevation information when available

Support search by process name and PID.

Have a refresh action.

After selection, show the process in the same polished target card used by Launch.

If permissions prevent access to a process, explain it clearly instead of failing with an opaque TTD error.

---

# 4. Large central Record control

Make recording the visual center of the page.

Use a large, attractive primary button:

`● START RECORDING`

When idle, it should be visually obvious what pressing it will do.

When recording:

`■ STOP RECORDING`

Do not rely only on color to distinguish states.

Recording states should include at least:

- Idle
- Preparing
- Launching / Attaching
- Initializing recorder
- Recording
- Stopping
- Finalizing
- Completed
- Failed

Use `-onInitCompleteEvent` if it provides a robust way to distinguish "TTD process launched" from "TTD actually initialized".

Do not pretend recording has started until the backend knows initialization has completed.

---

# 5. Beautiful live recording timeline

Make the timeline one of the most visually important parts of the editor.

When a maximum duration is configured, render a real time ruler:

`0s ----- 1s ----- 2s ----- 3s`

with a smooth recording fill and moving playhead.

Display:

- elapsed wall-clock recording time
- maximum duration
- percentage
- current `.run` file size
- maximum file size if enabled
- approximate write rate if practical
- recording mode
- output filename

Example concept:

    0s            1s            2s            3s
    |-------------|-------------|-------------|
    ████████████████████░░░░░░░░░░░░░░░░░░░░
                        ▲
                      1.42 s

    ● RECORDING
    Time: 1.42 / 3.00 s
    Size: 287 MB / 2048 MB

For recordings without a maximum duration, use a continuously growing/scrolling time scale rather than a meaningless percentage progress bar.

The UI should animate smoothly without excessive RPC traffic.

File size can be sampled periodically by the backend or frontend through recording status RPC.

Do not update at absurdly high frequency.

---

# 6. Capture limits

Create a dedicated **Capture Limits** card.

Support independently configurable:

## Maximum duration

Example:

`Maximum duration: [✓] 3.0 seconds`

This is a generic ReCode feature, NOT a TTD-specific core concept.

TTD.exe does not provide a direct max-time CLI switch.

Implement this in a generic recording coordinator:

- start recording;
- start a backend timer;
- when the duration expires, request stop through `IExecutionTraceRecorder`;
- record the completion reason as `DurationLimitReached`.

This should work for future providers too.

Prefer backend-side enforcement so recording is still stopped correctly if the VS Code webview closes.

Support sensible units:
- milliseconds where useful
- seconds
- minutes

The UI can provide presets such as:
- 3 sec
- 5 sec
- 10 sec
- 30 sec
- 1 min
- Unlimited

but also allow arbitrary values.

## Maximum trace size

Expose maximum trace file size.

For Windows TTD map it to:

`-maxFile <MB>`

Show the actual units clearly.

Do not conflate maximum duration and maximum size.

The UI should clearly state:

`Recording stops when the first enabled limit is reached`

for full capture mode, subject to the actual documented TTD behavior verified during implementation.

---

# 7. Recording strategy

Create a visually clear strategy selector.

## Full Trace

Record execution from the beginning of capture.

## Rolling Buffer

Map to TTD:

`-ring`
`-maxFile <MB>`

Explain visually:

"Keep only the most recent execution history within the configured size."

This is particularly useful for reverse engineering:

- start recording;
- reproduce behavior;
- stop after the interesting event;
- retain only the recent execution window.

When Rolling Buffer is selected, make maximum buffer size prominent.

Microsoft currently documents ring-buffer max sizes separately from full recording; validate values before invoking TTD and provide good validation errors.

---

# 8. Output and trace naming

Create a polished **Output** card.

Fields:

- trace directory
- trace name
- resulting `.run` path

Default destination should be the current project's `recode/traces` directory.

Support naming strategies:

- Explicit name
- Automatic numeric sequence:
  `jump_001.run`
  `jump_002.run`
  `jump_003.run`
- Timestamp-based naming

TTD provides:

`-timestampFilename`

but generic naming should preferably be handled at the ReCode layer where practical.

Never overwrite an existing `.run` silently.

After successful recording, the created trace should immediately appear in the ReCode tree.

Completed state should show a result card:

- filename
- path
- duration
- size
- target
- completion reason

Actions:

- `Open Trace`
- `Record Again`
- `New Recording`
- `Reveal in Explorer`
- `Delete`

`Record Again` should preserve the settings and automatically generate the next safe trace filename.

---

# 9. Advanced settings

Do not dump all options into the main flow.

Use clean collapsible sections.

Suggested groups:

## Process

- Record child processes
- Target-only / target + children

For TTD:

`-children`

TTD records child processes into separate trace files. Represent this correctly in the generic result model.

## Module filtering

Allow zero or more modules.

TTD supports repeated:

`-module <module>`

Explain that module filtering reduces recording overhead by recording while execution is within selected modules and code called from them, according to TTD semantics.

Use a token/chip UI for modules rather than a multiline comma-separated textbox.

## Replay CPU compatibility

Expose:

- Default
- Most Conservative
- Most Aggressive
- Intel/AMD AVX Required
- Intel/AMD AVX2 Required

TTD mapping:

`-replayCpuSupport Default`
`-replayCpuSupport MostConservative`
`-replayCpuSupport MostAggressive`
`-replayCpuSupport IntelAvxRequired`
`-replayCpuSupport IntelAvx2Required`

Provide short explanatory descriptions.

Default should remain Microsoft's `Default`.

Do not encourage users to change this casually.

## Virtual CPUs

TTD:

`-numVCpu <number>`

Microsoft currently documents defaults of approximately:

- x64 / ARM64: 55
- x86: 32

This setting affects recorder memory overhead, and lowering it can significantly harm tracing performance.

Therefore:

- default: `Automatic / TTD default`
- optional `Custom`
- clearly mark as advanced
- never invent a lower "optimized" value

## Children

TTD:

`-children`

## Timestamp filenames

TTD:

`-timestampFilename`

This may be hidden when ReCode itself handles deterministic naming.

## Maximum concurrent recordings

TTD has:

`-maxConcurrentRecordings <count>`

Only expose this if it meaningfully fits ReCode's recorder/session architecture. Do not add UI merely because a CLI switch exists.

---

# 10. TTD options that should NOT become generic concepts blindly

TTD also exposes options such as:

- `-monitor`
- `-cmdLineFilter`
- `-cleanup`
- `-wait`
- `-passThroughExit`
- `-tracingOff`
- `-recordmode Automatic|Manual`
- `-accepteula`

Do not automatically expose every one of these in the initial main UI.

Evaluate them carefully.

`-monitor` may be useful as a future/advanced third target mode, but Launch and Attach are the required primary flows.

`-recordmode Manual` is intended for applications using TTD's in-process recording API. It is NOT the same thing as our ReCode manual Start/Stop UX.

`-tracingOff` by itself is not a generic pause/resume mechanism for our headless UI. Do not invent a Pause button unless the backend genuinely has a documented reliable way to resume tracing.

`-cleanup` is administrative/internal.

Do not silently invoke `-accepteula` to accept Microsoft's license on behalf of the user. If TTD is not initialized because its EULA has not been accepted, surface a clear setup/error message.

---

# 11. TTD executable selection

The Windows provider must NOT bundle or copy `TTD.exe` into the ReCode repository.

Default behavior:

execute:

`TTD.exe`

using normal Windows `PATH` resolution.

Add a frontend/provider setting:

`TTD executable`

with:

- `Use system PATH (recommended)`
- `Custom executable`

For Custom executable:

- provide a normal VS Code file picker;
- allow the user to select a specific `TTD.exe`;
- persist this preference using the project's established settings mechanism;
- backend must use exactly that executable instead of PATH resolution.

Display provider state:

`Windows TTD · System PATH`
or
`Windows TTD · C:\Tools\TTD\TTD.exe`

Validate the executable before attempting a recording, for example using a lightweight `-help`/availability check as appropriate.

Do not copy it into the project.

Do not modify PATH globally.

---

# 12. TTD invocation

The TTD implementation belongs behind the generic contract.

Typical attach invocation conceptually looks like:

`TTD.exe [generic translated options] -noUI -out <trace> -attach <PID>`

Typical launch invocation:

`TTD.exe [generic translated options] -noUI -out <trace> -launch <exe> <arguments...>`

Ensure argument ordering matches current TTD requirements.

Never build a single shell command string with unsafe quoting.

Use a proper Windows process creation abstraction / argument list.

Paths may contain spaces and arbitrary normal Windows characters.

Capture stdout/stderr/diagnostic output so failures are actionable.

TTD commonly writes useful recording diagnostics that should be available through a collapsible:

`Recording diagnostics`

panel after failure.

Do not display a terminal window.

Use `-noUI` because ReCode owns the recording UI.

Stopping an attach recording should use the supported TTD stop mechanism, e.g. conceptually:

`TTD.exe -stop <PID>`

but encapsulate this inside the provider.

Important: current Microsoft documentation states that once TTD attaches to a process, it cannot fully remove itself from that process. Stopping tracing is not equivalent to completely detaching the injected recorder. Do not kill the target by default, but surface this limitation unobtrusively in the UI/help text.

---

# 13. Backend architecture

Do NOT create a core interface called `ITtdRecorder`.

TTD is an implementation detail.

Create/refine generic portable domain values and a contract, for example:

`IExecutionTraceRecorder`

Exact naming should follow the existing codebase conventions.

Possible conceptual model:

```cpp
enum class TraceTargetKind {
    Launch,
    Attach
};

struct TraceLaunchTarget {
    std::filesystem::path executable;
    std::vector<std::string> arguments;
    std::optional<std::filesystem::path> working_directory;
};

struct TraceAttachTarget {
    ProcessId process_id;
};

enum class TraceRetentionMode {
    Full,
    Rolling
};

struct TraceLimits {
    std::optional<std::chrono::milliseconds> max_duration;
    std::optional<std::uint64_t> max_file_bytes;
};

struct TraceRecordingOptions {
    // generic target
    // generic output
    // limits
    // retention strategy
    // children
    // module filters where portable
};
```

Do not copy this literally if the existing project has better domain types.

The contract should cover generic operations such as:

- provider metadata
- provider capabilities
- validate/configure
- start recording
- stop recording
- query recording state
- recording completion/result

Use async/task patterns consistent with the existing backend.

---

# 14. Capabilities

Provider capabilities are important.

The frontend must not contain checks like:

`if (provider === "ttd")`

for generic functionality.

Return provider capabilities from the backend.

Conceptually:

```text
AttachToProcess
LaunchProcess
MaximumDuration
MaximumFileSize
RollingBuffer
ChildProcesses
ModuleFiltering
ReplayCpuCompatibility
VirtualCpuConfiguration
...
```

Where useful distinguish:

- Native
- Emulated
- Unsupported

For example Windows TTD might report:

`MaximumDuration = Emulated`

because ReCode enforces it with a backend timer.

`MaximumFileSize = Native`

`RollingBuffer = Native`

`ChildProcesses = Native`

The frontend should enable/disable/hide controls according to capabilities.

This is essential for adding future Linux recorders.

---

# 15. Coordinator / orchestration layer

Do not put generic session lifecycle logic into `WinTtdRecorder`.

Have a recorder coordinator/service above providers.

Conceptually:

```text
VS Code
   ↓ RPC

TraceRecordingCoordinator
   ↓

IExecutionTraceRecorder
   ↓

WinTtdRecorder
   ↓

TTD.exe
```

The coordinator should own generic concerns such as:

- session IDs
- lifecycle
- max-duration timer
- safe output naming
- progress/status
- completion reason
- cancellation
- cleanup
- provider selection
- active-session bookkeeping

`WinTtdRecorder` should remain a relatively thin adapter translating generic recording options into TTD behavior.

---

# 16. Session state

Use an explicit state model.

For example:

```text
Idle
Preparing
Initializing
Recording
Stopping
Finalizing
Completed
Failed
Cancelled
```

Expose useful state over RPC.

Recording progress should contain things such as:

- session id
- provider
- target
- start timestamp
- elapsed duration
- current trace path
- current file size if available
- configured limits
- stop/completion reason
- diagnostics on failure

Do not make the frontend infer lifecycle from process existence.

---

# 17. RPC

Add clean, focused RPC endpoints according to existing `runtime/rpc` conventions.

Likely operations:

- list trace recorder providers/capabilities
- validate recorder configuration
- list candidate project executables if backend owns that information
- list processes if this belongs in the backend
- start recording
- stop recording
- get recording session/status
- get provider availability/configuration

Avoid one giant RPC endpoint with arbitrary JSON options.

Keep DTOs explicit and versionable.

---

# 18. Native VS Code UX

Prefer native VS Code UI for things VS Code already does well:

- `showQuickPick()` for Attach process selection
- `showOpenDialog()` for executable selection
- `showOpenDialog()` for custom `TTD.exe`
- existing VS Code settings APIs where appropriate

Use the custom webview/editor for the actual rich recorder dashboard.

Do not recreate native file dialogs or command-palette search inside HTML.

---

# 19. Presets

Add configurable recording presets.

Built-ins could include:

### Short Interaction
- max duration: 3 sec
- full trace
- sensible size safety limit

### Function Investigation
- max duration: 10 sec
- full trace

### Rolling Gameplay
- unlimited time
- rolling trace
- configurable ring size

### Custom

Allow users to save their own presets if this fits the existing settings architecture.

Presets should fill settings, not bypass validation.

---

# 20. UX details

Pay attention to small details.

Examples:

- Disable Start until required target/output fields are valid.
- Show inline validation rather than modal errors where possible.
- Do not lose configured options when a recording finishes.
- `Record Again` should be one click.
- Preserve the previous target.
- Show why an option is unavailable.
- Use tooltips for advanced TTD options.
- Clearly distinguish ReCode-emulated features from provider-native features in diagnostics/help, but do not clutter the normal UI.
- Use accessible labels and keyboard navigation.
- Respect VS Code reduced-motion/accessibility preferences.
- Avoid excessive animation.
- Make resizing the editor graceful.
- Support narrow and wide layouts.
- Avoid huge dead areas on large displays.
- Make the page visually pleasant at the widths shown in the supplied screenshots.

---

# 21. Security / correctness

Treat executable paths, arguments, and output paths safely.

Never concatenate an unescaped shell command.

Avoid `cmd.exe /c` unless absolutely necessary.

Do not expose arbitrary shell execution through RPC.

Validate:

- output directory
- filename
- PID
- executable existence
- custom TTD path
- option ranges

Prevent accidental overwrite.

Do not automatically terminate the target process when stopping recording.

Handle backend shutdown with an active recording deliberately and document the chosen behavior.

---

# 22. Error UX

Make errors useful.

Examples:

`TTD.exe was not found in PATH.`

Actions:

`Choose TTD.exe...`
`Retry`

Or:

`Recording requires elevated privileges for this target.`

Or:

`The selected output file already exists.`

Or:

`TTD initialization failed.`

Then provide expandable diagnostics containing the underlying recorder output.

Never dump raw implementation exceptions directly into the main page.

---

# 23. Testing

Tests are mandatory.

Backend unit tests should cover at least:

- generic capability model
- option validation
- launch translation
- attach translation
- safe argument handling
- custom TTD executable resolution
- PATH fallback
- max-duration automatic stop
- manual stop race with duration stop
- failed recorder startup
- initialization failure
- output collision
- rolling mode translation
- max-file translation
- child-process option
- repeated module options
- replay CPU support mapping
- `numVCpu`
- cancellation
- process unexpectedly exiting
- backend/session cleanup

Do not require real TTD.exe for most unit tests.

Abstract process spawning sufficiently to test generated invocation and lifecycle deterministically.

Add focused integration tests for the actual TTD provider only where the repository already has infrastructure for them.

Frontend tests should cover:

- launch/attach mode switching
- project executable selection
- Browse flow
- process QuickPick flow
- custom TTD path
- invalid provider state
- capability-driven option visibility
- duration/size settings
- timeline state
- Start/Stop state transitions
- completed recording
- failed recording
- Record Again
- settings persistence

Add/update E2E tests following the project's existing E2E approach.

Existing tests must continue passing.

---

# 24. Documentation

Document:

- generic trace recorder architecture
- Windows TTD provider
- PATH vs custom `TTD.exe`
- supported TTD options
- generic vs provider-specific options
- capability model
- recording lifecycle
- max-duration emulation
- limitations of TTD attach
- how to add another recorder provider

Update relevant README/API documentation rather than creating disconnected duplicate docs.

---

# 25. Important architectural rule

The desired direction is:

```text
                     ReCode Trace Recorder UI
                               |
                              RPC
                               |
                   TraceRecordingCoordinator
                               |
                    IExecutionTraceRecorder
                               |
             +-----------------+------------------+
             |                                    |
       WinTtdRecorder                       Future recorder
             |
          TTD.exe
```

The frontend must be provider-agnostic.

`core` must be provider-agnostic.

TTD CLI argument knowledge belongs in the Windows TTD implementation.

Generic orchestration belongs above the provider.

---

# 26. Visual quality bar

Do not treat design as secondary.

Spend real effort on the recorder UI.

It should feel closer to a polished profiler/recording tool than a settings page.

Use:

- strong target cards
- provider/status badges
- a large primary Record control
- live timeline
- time ruler
- file-size progress
- clear recording pulse/state
- attractive completed-session summary
- collapsible advanced sections
- tasteful iconography
- excellent spacing and typography
- responsive layout
- native VS Code interactions where appropriate

Reuse the visual language of the existing ReCode editors shown in the supplied screenshots, but improve information hierarchy where necessary.

Avoid visual noise. "Many settings" does not mean "show everything at once."

The default flow should be extremely simple:

1. `Record Trace...`
2. choose Launch or Attach
3. select target
4. optionally choose a preset
5. press the large Record button
6. reproduce the behavior
7. recording stops manually or at a configured limit
8. open the resulting trace

Advanced users should nevertheless be able to configure nearly every meaningful recording option without leaving this editor.

First inspect the current frontend/backend implementation and existing tests. Then implement the feature end-to-end rather than creating a disconnected mock UI.