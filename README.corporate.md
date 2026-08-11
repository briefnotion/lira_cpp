Language: [English](README.md), [Español](README.es.md), [Français](README.fr.md), [Deutsch](README.de.md), [日本語](README.ja.md), [中文](README.zh.md), [Corporate](README.corporate.md), [Cajun](README.cajun.md), [CyberPunk](README.cyberpunk.md)

# lira_cpp: An Offline Text-to-Speech Enablement Layer

## Executive Summary

**lira_cpp** is a lightweight, self-contained C++ solution that delivers
on-device text-to-speech capability with zero external dependencies beyond
locally-installed, industry-standard tooling. By wrapping the `espeak-ng`
and `aplay` binaries behind a single-call `speak("some text")` interface,
this offering eliminates network round-trips, model-download overhead, and
any associated data-residency concerns — nothing leaves the host machine, by
design.

---

## Release Cadence

**Current release: v0.2.0** (2026-08-11)

| Version | Date | Notes |
|---------|------|-------|
| 0.2.0 | 2026-08-11 | This release delivers three (3) key enhancements to the `TextToSpeech` component: (1) `speakAsync` now enqueues onto a persistent worker thread rather than interrupting/replacing in-flight work, improving continuity of the end-user experience; (2) `stop()` now reliably clears the queue and cancels the in-flight utterance regardless of whether it is mid-synthesis or mid-playback, closing a previously-identified edge case; (3) missing-dependency scenarios (`espeak-ng`/`aplay` not present, or other synthesis/playback failures) now surface a `stderr` diagnostic rather than failing silently, improving supportability. The `main.cpp` reference implementation has been updated to leverage `speakAsync`. |
| 0.1.0 | 2026-08-10 | Initial release: `TextToSpeech` component (`speak`, `speakAsync`, `stop`), plus an interactive proof-of-concept in `main.cpp`. |

Version history is maintained manually in the table above. Stakeholders are
asked to update it upon any materially significant change, in accordance
with our lightweight, low-overhead change-management process.

---

## Dependency Landscape

- A C++17-compliant compiler (GCC or Clang) and **CMake ≥ 3.16**
- **espeak-ng** — the text-to-speech synthesis engine
- **alsa-utils** — delivers `aplay`, the downstream audio-playback component

```bash
sudo apt install espeak-ng alsa-utils
```

Both are broadly available in mainstream package repositories and may
already be present in your environment — validate with:

```bash
which espeak-ng aplay
```

No development headers or libraries are required as part of this
integration; the component invokes the command-line tooling directly rather
than linking against `libespeak-ng`, eliminating the need for a `-dev`
package dependency.

---

## Platform Support Matrix

This solution is Linux-only by architectural design — `tts.cpp` directly
consumes POSIX `fork()`/`exec()`/`waitpid()`/`signal()` primitives, and
delegates playback to `aplay` (an ALSA-ecosystem component). We maintain
high confidence in out-of-the-box functionality, contingent on `espeak-ng`
and `alsa-utils` being present, across the following environments:

- **Debian / Ubuntu** and derivative distributions (Linux Mint, Pop!_OS,
  Raspberry Pi OS, elementary OS) — `apt install espeak-ng alsa-utils`
- **Fedora / RHEL / CentOS Stream / Rocky / AlmaLinux** — `dnf install
  espeak-ng alsa-utils`
- **Arch Linux / Manjaro** — `pacman -S espeak-ng alsa-utils`
- **openSUSE** — `zypper install espeak-ng alsa-utils`

Anticipated to function, subject to environment-specific caveats:

- **WSL2** (Windows Subsystem for Linux) — the underlying kernel is a
  genuine Linux kernel, so `fork`/`exec` semantics hold; however, whether
  `aplay` successfully routes audio to your output device is contingent on
  WSLg (Windows 11) or a manually provisioned PulseAudio bridge (in
  legacy WSL2 configurations).
- **Docker containers on a Linux host** — process-lifecycle handling
  performs as expected; audio playback requires the container be granted
  access to the host's sound device (e.g. `--device /dev/snd`), which is
  not provisioned by default and represents a configuration action item
  for the deploying team.

Explicitly out of scope for this release:

- **macOS** — no `aplay`/ALSA dependency chain available. `speak()` will
  fail gracefully (surfacing the `stderr` diagnostic detailed below) rather
  than crashing, but no audio output should be expected without a
  supplemental engineering investment to substitute `afplay` (or a
  comparable component) within `playback()`.
- **Windows (native)** — does not compile; `<unistd.h>`, `<sys/wait.h>`,
  and `<signal.h>` are unavailable outside a POSIX compatibility layer such
  as WSL. Native Windows support is not currently on the roadmap.

---

## Build Process

```bash
cd build
./cmak.sh   # cmake -S ../source -B ../build .
./m         # make -j 8
```

This produces the `tts_demo` deliverable in `build/`.

---

## Running the Reference Implementation

```bash
./build/tts_demo
```

This is an interactive session: enter a line and press Enter to hear it
synthesized and played back. Enter `bye`, `exit`, or `quit` to terminate the
session.

---

## Integrating `TextToSpeech` Into Your Own Solution

1. Copy (or symlink) `source/tts.hpp` and `source/tts.cpp` into your
   codebase, or onboard this directory as a CMake subdirectory / static
   library dependency.
2. Link against `pthread` (a hard requirement of `std::thread`) — this is
   handled automatically if you consume the `tts` target defined in
   `source/CMakeLists.txt`.

```cpp
#include "tts.hpp"

int main() {
    TextToSpeech tts;                 // defaults: voice "en-us", 170 wpm
    tts.speak("Hello there.");        // blocks until finished

    tts.speakAsync("A longer line."); // runs on a background thread
    // ... do other work ...
    tts.stop();                       // interrupt if still speaking

    tts.setVoice("en-gb");
    tts.setSpeed(150);
}
```

### API Surface

| Method | Behavior |
|--------|----------|
| `speak(text)` | Synthesizes and plays `text` directly, blocking the calling thread until playback completes or `stop()` is invoked. Returns `false` on failure. Bypasses the queue entirely by design. |
| `speakAsync(text)` | Enqueues `text` onto a background worker thread and returns control to the caller immediately. If no utterance is currently in flight, playback commences without delay; otherwise `text` is serviced after all previously-queued items, preserving first-in-first-out ordering. Does not interrupt in-progress speech — that is the explicit responsibility of `stop()`. |
| `stop()` | Clears the full contents of the `speakAsync()` queue and cancels the utterance currently in flight, regardless of whether it is still being synthesized or already being played back. A no-op if no playback is active and the queue is already empty. |
| `isSpeaking()` | Returns a boolean indicating whether audio playback is currently active. |
| `setVoice(voice)` | Configures the `espeak-ng` voice profile (e.g. `"en-us"`, `"en-gb"`). Takes effect on the subsequent `speak()` invocation. |
| `setSpeed(wpm)` | Configures the speech rate, expressed in words per minute. Takes effect on the subsequent `speak()` invocation. |

---

## Operational Mechanics

Each `speak()` invocation executes the following process:

1. Forks and executes `espeak-ng`, transmitting the input text via a
   standard-input pipe (deliberately not via `argv` or a shell string,
   eliminating command-injection exposure as an attack surface) and
   directing it to persist a WAV artifact to a temporary path.
2. Evaluates whether `stop()` was invoked while step 1 was in flight; if so,
   the WAV artifact is discarded and the utterance is deprioritized without
   ever reaching the playback stage.
3. Otherwise, forks and executes `aplay` against the resulting WAV artifact,
   tracking its process ID for downstream lifecycle management.
4. `stop()` transmits a `SIGTERM` signal to that process ID, which
   unblocks the waiting call.
5. The temporary WAV artifact is removed as a cleanup step in either
   outcome.

`speakAsync()` does not invoke `speak()` directly on the calling thread —
instead, it places the text onto an internal queue and signals a single
persistent worker thread (instantiated once, at construction time), which
dequeues one item at a time and routes it through `speak()`. The practical
implications of this architecture are as follows:

- Invoking `speakAsync()` while an utterance is already in progress appends
  the new text to the queue rather than displacing the current utterance,
  preserving continuity of the end-user experience.
- `stop()` clears the queue in full (ensuring no pending work item survives
  the call) and cancels whatever is currently in flight per the two-stage
  evaluation described above, whether that is the synthesis phase or the
  playback phase.

Should `espeak-ng` or `aplay` be unavailable at runtime (not installed, an
invalid voice profile specified, etc.), the resulting fork/exec failure is
handled through the same failure path as any other error condition —
`speak()` returns `false` — and a diagnostic message is surfaced on
`stderr` (e.g. `tts: 'espeak-ng' not found - is it installed?`) to ensure
the failure is not silent and remains supportable. This design never throws
an exception and never aborts the process, so a host application that does
not inspect the return value simply experiences an absence of audio output
rather than an unplanned outage.

---

## Solution Architecture / Source Layout

```
source/
├── tts.hpp          TextToSpeech component interface declaration.
├── tts.cpp          Implementation (fork/exec of espeak-ng + aplay).
├── main.cpp         Interactive reference implementation.
└── CMakeLists.txt   Build definition (tts library + tts_demo executable).

build/
├── cmak.sh          Convenience script: cmake -S ../source -B ../build .
└── m                Convenience script: make -j 8
```

---

## Known Constraints & Forward-Looking Considerations

- Each `speak()` invocation spins up two (2) short-lived processes
  (`espeak-ng`, `aplay`) — a simple and reliable pattern, though not the
  lowest-latency option available. Should this overhead become a
  materially blocking concern, the recommended next step would be linking
  `libespeak-ng` directly in-process (the runtime `.so` is already present
  in the target environment; only the `-dev` headers remain unaddressed)
  rather than continuing to shell out to external processes.
- The `espeak-ng` voice profile carries a robotic quality but delivers
  fully offline operation with no compromise on data residency. Should a
  more natural-sounding voice become a stated requirement in the future,
  `pico2wave` and `festival` represent drop-in alternatives at the process
  level (same fork/exec integration pattern, different binary dependency).

---

## Licensing

This solution is distributed under the terms of the GNU General Public
License v3.0 - refer to [LICENSE](LICENSE) for the complete legal text.
