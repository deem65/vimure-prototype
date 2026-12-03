# Vimure — Recording Engine Capstone

**Version:** 0.1.0  
**Language:** C++20  
**Platform:** Windows 10/11  
**APIs:** Win32, COM, D3D11, DXGI, Media Foundation, WASAPI

## 1. Objective

Develop a native Windows instant replay application that continuously captures the desktop and system audio, maintains a rolling buffer of encoded multimedia in RAM, and saves the most recent footage to an MP4 file when a global hotkey is pressed.

The application must continue recording while previous clips are being saved.

This capstone focuses exclusively on the recording engine. Lua scripting, graphical interfaces, and additional application features are outside its scope.

## 2. Recording Specifications

| Property | Requirement |
|---|---|
| Video source | Primary desktop monitor |
| Resolution | Native monitor resolution |
| Target frame rate | 60 FPS |
| Video codec | H.264 |
| Video processing | Prefer GPU-accelerated processing and encoding |
| Audio sources | System audio and microphone |
| Audio output | Single mixed AAC track |
| Audio sample rate | 48 kHz |
| Audio channels | Stereo |
| Replay duration | 30 seconds, configurable in code |
| Rolling storage | RAM, compressed media |
| Output container | MP4 |
| Saving | Dedicated asynchronous worker |
| Controls | Global save hotkey, graceful application shutdown |

The application should attempt the target configuration but report unsupported hardware or encoder capabilities rather than silently failing.

## 3. Functional Requirements

### FR-01 — Application Initialization

The application must:

- Initialize COM and Media Foundation.
- Create the necessary Direct3D 11 device and context.
- Initialize desktop capture through DXGI.
- Initialize audio capture through WASAPI.
- Initialize appropriate video and audio encoders.
- Register a global save hotkey.
- Cleanly release all resources on shutdown.

Any initialization failure must produce a useful error message.

### FR-02 — Video Capture

Use DXGI Desktop Duplication to capture the primary monitor.

Requirements:

- Capture desktop updates continuously.
- Handle `DXGI_ERROR_WAIT_TIMEOUT` appropriately.
- Release acquired desktop frames correctly.
- Support periods where the desktop remains unchanged.
- Preserve accurate capture or presentation timestamps.
- Avoid unnecessary CPU readbacks.

Video processing should convert the captured BGRA images to a format compatible with the selected H.264 encoder, such as NV12.

Implement frame scheduling suitable for a nominal 60 FPS output. The implementation must account for dropped frames and irregular desktop updates.

### FR-03 — H.264 Encoding

Configure an H.264 encoder using Media Foundation.

Requirements:

- Prefer hardware encoding when supported.
- Configure compatible input/output media types.
- Timestamp encoded samples correctly.
- Produce an independently decodable starting point at approximately one-second intervals.
- Identify and verify valid H.264 clip-start boundaries.
- Retain codec configuration needed by the MP4 writer.

A low-latency configuration without B-frames is recommended for the first implementation.

Do not assume every sample marked as a keyframe is necessarily an IDR.

### FR-04 — Audio Capture

Capture two sources:

1. System audio through WASAPI loopback.
2. Microphone audio through a capture endpoint.

Requirements:

- Retrieve packets using `IAudioCaptureClient`.
- Preserve packet timing information.
- Handle silent packets.
- Detect and report discontinuities.
- Avoid blocking capture on expensive processing operations.

If the microphone is unavailable, the application should continue with system audio when possible and report that the microphone was disabled.

### FR-05 — Audio Mixing and AAC Encoding

Combine system audio and microphone audio into a single output stream.

Requirements:

- Convert incompatible source formats into a common PCM representation.
- Resample when necessary.
- Align audio samples according to their timestamps.
- Support independent volume gains.
- Handle absent or silent sources.
- Avoid uncontrolled clipping.
- Convert mixed PCM into a format accepted by the AAC encoder.
- Encode the mixed audio into AAC samples.

The resulting output must contain one audio track.

Advanced noise reduction, compression, and intelligent gain control are not required.

### FR-06 — Rolling Replay Buffer

Maintain a rolling collection of encoded H.264 and AAC samples in memory.

Requirements:

- Store compressed data rather than raw multimedia.
- Retain approximately the configured replay duration.
- Preserve any additional samples required for valid H.264 decoding.
- Evict obsolete samples safely.
- Track memory usage.
- Apply a bounded-memory policy.
- Ensure sample data remains valid while referenced by save jobs.

The rolling buffer must continue updating during MP4 saving.

### FR-07 — Replay Saving

Register a global hotkey, such as `Ctrl + Alt + F7`.

When activated, Vimure must:

1. Record the requested clip endpoint.
2. Determine the clip's starting boundary.
3. Select the required encoded video and audio samples.
4. Retain those samples independently of the rolling buffer.
5. Queue a save job without blocking capture.
6. Rebase sample timestamps to a common clip origin.
7. Write H.264 and AAC samples into an MP4 container.
8. Finalize the file and report success or failure.

Use Media Foundation's `IMFSinkWriter` for MP4 output.

Avoid re-encoding the selected replay.

#### Consecutive-save policy

Vimure must implement the following behavior:

- **First save:** Select the preceding valid IDR near the start of the configured replay window.
- **Repeated save within the replay duration:** Select the first valid IDR at or after the previous accepted save's endpoint.
- **Save after a longer interval:** Use the normal replay window.
- **No valid starting boundary:** Handle the request explicitly rather than producing an invalid clip.

This policy intentionally avoids overlapping video between rapid consecutive saves, although small gaps may occur because of IDR boundaries.

The logical requested interval must never exceed the configured replay duration. A normal save may include a small amount of earlier footage for IDR padding.

If a save request is rejected, it must not advance the previous-save endpoint.

### FR-08 — Concurrency

Separate latency-sensitive capture work from expensive processing and disk operations.

The design must include:

- Producer-consumer communication.
- Bounded work queues.
- Appropriate synchronization primitives.
- Independent MP4 saving.
- Safe ownership of shared samples and GPU resources.
- Graceful worker shutdown.

The exact number of threads is an implementation decision.

A slow MP4 writer must not block the continuous capture pipeline.

### FR-09 — Error Handling

The application must gracefully handle expected failures, including:

- Unsupported encoder capabilities.
- Hotkey registration conflicts.
- Desktop duplication access loss.
- Audio capture discontinuities.
- Microphone disconnection.
- Queue capacity exhaustion.
- MP4 writing and finalization failures.

A recoverable failure should not unnecessarily terminate unrelated components.

## 4. Nonfunctional Requirements

**Memory:** The application must not accumulate unlimited queued frames, encoded samples, or save jobs.

**Reliability:** No intentional loss of audio under normal supported recording conditions. Video frame drops should be monitored and minimized.

**Synchronization:** Audio and video must share a coherent recording timeline and remain acceptably synchronized throughout saved clips.

**Responsiveness:** Hotkey handling and continuous capture must remain responsive during clip saving.

**Resource safety:** All COM objects, WASAPI buffers, DXGI frames, GPU textures, threads, and file handles must be released appropriately.

**Performance:** Target 2560×1440 at 60 FPS on the development machine, subject to hardware and encoder support. Report actual achieved performance.

## 5. Implementation Milestones

Complete these sequentially. Each milestone should produce something testable.

### M1 — Foundation

Initialize Win32, COM, Media Foundation, and D3D11. Implement the application lifecycle, logging, hotkey registration, and graceful shutdown.

**Acceptance:** The application starts, registers its hotkey, reports initialization failures, and exits without leaking or mishandling resources.

### M2 — Video Capture

Implement continuous DXGI capture, GPU resource management, and timestamps.

**Acceptance:** Desktop updates are captured correctly, including after long periods of inactivity.

### M3 — Video Encoding

Connect the captured frames to the H.264 encoder.

**Acceptance:** The application produces correctly timed encoded samples with verified independent decoding boundaries.

A temporary ordinary video file may be used to test this milestone.

### M4 — Audio Engine

Implement system loopback capture, microphone capture, format conversion, synchronization, mixing, and AAC encoding.

**Acceptance:** A test recording contains audible system and microphone audio with no obvious gaps or clipping under normal conditions.

### M5 — Rolling Buffer

Implement encoded-sample retention, IDR-aware eviction, snapshots, and bounded memory usage.

**Acceptance:** The application continuously retains usable recent media without unbounded memory growth.

### M6 — Instant Replay

Implement save requests, consecutive-save behavior, timestamp rebasing, and the dedicated MP4 Sink Writer worker.

**Acceptance:** Pressing the hotkey saves a playable MP4 containing the requested recent footage, while continuous recording continues uninterrupted.

### M7 — Reliability Testing

Test extended recording, rapid save requests, silence, static desktop scenes, audio interruptions, overloaded queues, encoder failures, and shutdown during an active save.

**Acceptance:** Expected failures are handled and reported without crashes, corrupted shared state, or runaway memory usage.

## 6. Final Acceptance Tests

The finished prototype must pass the following scenarios:

| Test | Expected result |
|---|---|
| Record desktop activity for over 30 seconds | Rolling buffer retains recent encoded media |
| Press save hotkey | Playable MP4 is produced |
| Save while recording continues | Capture remains active |
| Save twice within 30 seconds | Second clip follows the consecutive-save rule |
| Save again after more than 30 seconds | Normal replay-window selection is used |
| Leave desktop unchanged | Recording timeline remains valid |
| Play system audio and speak into microphone | Both are audible in one AAC track |
| Disconnect microphone | Failure is handled without unnecessarily losing system audio |
| Trigger rapid saves | Save-job queue remains bounded |
| Exit while a save is pending | Application follows a defined, safe shutdown policy |

Validate output using an actual media player and inspect the encoded file's tracks, timestamps, duration, and codec information.

## 7. Deliverables

Submit:

- C++ source code and build configuration.
- A working native executable.
- At least one playable MP4 demonstrating desktop capture with mixed audio.
- A brief architecture description showing thread responsibilities and data flow.
- A short testing report covering successful scenarios, observed limitations, and unresolved bugs.

The implementation should be your own. External documentation and debugging references are allowed.

## 8. Out of Scope

The following are deliberately excluded from this capstone:

- Lua integration and scripting commands.
- microui or any graphical settings interface.
- Video editing tools.
- Advanced adaptive audio mixing.
- Multi-monitor recording.
- Network streaming.
- Installer and automatic updates.
- Extensive production-level device-recovery support.

These features can be considered after the core recording engine works.

---

## Completion Criteria

The capstone is complete when Vimure can reliably:

**Capture → Encode → Buffer → Snapshot → Mux → Save**

The goal is not merely to demonstrate individual API calls. The goal is to integrate them into a functioning native Windows instant replay system.
