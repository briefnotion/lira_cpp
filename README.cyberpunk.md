Language: [English](README.md), [Español](README.es.md), [Français](README.fr.md), [Deutsch](README.de.md), [日本語](README.ja.md), [中文](README.zh.md), [Corporate](README.corporate.md), [Cajun](README.cajun.md), [CyberPunk](README.cyberpunk.md)

# lira_cpp // OFFLINE VOICE-STACK, ZERO UPLINK

Jack it into your build, choom. **lira_cpp** is a stripped-down,
self-contained C++ class that puts a voice in your machine without ever
phoning home. It wraps two local binaries - `espeak-ng` and `aplay` - behind
one clean call: `speak("some text")`. No net traffic, no model to pull down
off some corpo server, nothing leaves this box. Ever.

---

## Build Log

**Current build: v0.2.0** (2026-08-11)

| Version | Date | Notes |
|---------|------|-------|
| 0.2.0 | 2026-08-11 | `speakAsync` stopped ghosting whatever was already running its mouth - now it queues clean on a worker thread that never sleeps, and waits its turn like everything else in the stack. `stop()` flushes the whole queue and kills the current line dead, don't matter if it's still cooking in synthesis or already blasting out the speakers - either way it goes dark. Miss a binary - `espeak-ng`, `aplay`, whatever - and the rig doesn't just choke silent no more, it screams the problem straight to `stderr`. `main.cpp` runs on `speakAsync` now. |
| 0.1.0 | 2026-08-10 | First build off the bench: `TextToSpeech` class (`speak`, `speakAsync`, `stop`), interactive test rig in `main.cpp`. |

Version history's tracked by hand in the log above - update it yourself
every time something real changes.

---

## What You Need Wired In

- A C++17 compiler (GCC or Clang) and **CMake ≥ 3.16**
- **espeak-ng** - the synth engine, does the actual talking
- **alsa-utils** - drops `aplay` on your system, pushes the audio out

```bash
sudo apt install espeak-ng alsa-utils
```

Both run common enough you might already be carrying them - check your rig:

```bash
which espeak-ng aplay
```

No dev headers, no libraries to chase down. This thing shells straight out
to the command-line tools instead of hard-linking `libespeak-ng` - so no
`-dev` package, no extra weight.

---

## Turf This Rig Runs On

Built Linux-only, no apology - `tts.cpp` goes straight to POSIX
`fork()`/`exec()`/`waitpid()`/`signal()`, no abstraction layer between you
and the kernel, and shells out to `aplay` (ALSA turf) to push the sound.
High confidence it runs clean out the gate, long as `espeak-ng` and
`alsa-utils` are already wired in, on:

- **Debian / Ubuntu** and its offspring (Linux Mint, Pop!_OS, Raspberry Pi
  OS, elementary OS) - `apt install espeak-ng alsa-utils`
- **Fedora / RHEL / CentOS Stream / Rocky / AlmaLinux** - `dnf install
  espeak-ng alsa-utils`
- **Arch Linux / Manjaro** - `pacman -S espeak-ng alsa-utils`
- **openSUSE** - `zypper install espeak-ng alsa-utils`

Should run, but watch your six:

- **WSL2** (Linux running inside Windows) - kernel underneath's the real
  deal, so `fork`/`exec` hold up fine, but whether `aplay` actually punches
  audio out your speakers comes down to WSLg (Windows 11) or a PulseAudio
  bridge you wire up yourself (older WSL2 rigs).
- **Docker containers on a Linux host** - process handling's clean; audio
  needs the container handed access to the host's sound device (`--device
  /dev/snd`), and that's not granted by default.

Dead on arrival, as shipped:

- **macOS** - no `aplay`, no ALSA, full stop. `speak()` dies clean (throws
  the `stderr` diagnostic covered below) instead of crashing the whole
  rig, but you get zero audio unless you rip out `playback()` and wire in
  `afplay` yourself.
- **Windows (native, no WSL)** - doesn't even compile. `<unistd.h>`,
  `<sys/wait.h>`, `<signal.h>` don't exist outside a POSIX layer like WSL.

---

## Compiling the Rig

```bash
cd build
./cmak.sh   # cmake -S ../source -B ../build .
./m         # make -j 8
```

Spits out the `tts_demo` executable in `build/`. Ready to run.

---

## Running the Demo

```bash
./build/tts_demo
```

Interactive loop, no frills: type a line, hit Enter, hear it back through
the speakers. Type `bye`, `exit`, or `quit` to pull the plug.

---

## Wiring `TextToSpeech` Into Your Own Build

1. Drop (or symlink) `source/tts.hpp` and `source/tts.cpp` straight into
   your project, or pull this whole directory in as a CMake subdirectory /
   static-lib dependency.
2. Link `pthread` (`std::thread` won't run without it) - handled
   automatic if you build off the `tts` target in `source/CMakeLists.txt`.

```cpp
#include "tts.hpp"

int main() {
    TextToSpeech tts;                 // defaults: voice "en-us", 170 wpm
    tts.speak("Hello there.");        // holds the line 'til it's done

    tts.speakAsync("A longer line."); // runs off on its own thread
    // ... keep working ...
    tts.stop();                       // cut it dead if it's still talking

    tts.setVoice("en-gb");
    tts.setSpeed(150);
}
```

### Interface

| Method | Behavior |
|--------|----------|
| `speak(text)` | Synthesizes and plays `text` direct, holds the calling thread until playback's done or `stop()` lands. Returns `false` on a fail. Never touches the queue. |
| `speakAsync(text)` | Drops `text` on the worker thread's queue and returns instant - no wait. Nothing running its mouth right now? Playback starts immediate. Something already talking? `text` waits in line behind whatever's ahead of it. Doesn't cut off what's already running - that's `stop()`'s job. |
| `stop()` | Flushes everything sitting in the `speakAsync()` queue and kills whatever's currently running - mid-synthesis or mid-playback, doesn't matter which. No-op if nothing's playing and the queue's already dead empty. |
| `isSpeaking()` | Reads back whether audio's live right now. |
| `setVoice(voice)` | Sets the `espeak-ng` voice profile (`"en-us"`, `"en-gb"`, whatever). Kicks in on the next `speak()`. |
| `setSpeed(wpm)` | Sets the talk rate, words per minute. Kicks in on the next `speak()`. |

---

## Under the Hood

Every `speak()` call runs this sequence:

1. Forks and execs `espeak-ng`, feeding it the text over a stdin pipe -
   never through `argv`, never through a shell string, so there's zero
   command-injection surface to exploit - and tells it to dump a WAV file
   to a temp path.
2. Checks if `stop()` landed while step 1 was still running. If it did,
   the WAV gets trashed and the whole line dies right there - never makes
   it to the speakers.
3. If not, forks and execs `aplay` against that WAV, tracking its PID the
   whole way.
4. `stop()` fires a `SIGTERM` straight at that PID, which snaps the
   waiting call loose.
5. The temp WAV gets deleted after, clean, no matter how it went down.

`speakAsync()` doesn't call `speak()` direct - it drops the text on an
internal queue and pings a single worker thread that's always alive
(spun up once, at construction, and never killed 'til the object dies).
That thread pulls one item at a time off the queue and runs it through
`speak()`. Net effect:

- Fire `speakAsync()` while something's already talking, and the new text
  just gets stacked on the queue - doesn't cut the current line off.
- `stop()` wipes the queue clean (nothing pending survives it) and kills
  whatever's live right now per the two-stage check above - synthesis
  phase or playback phase, either way it's dead.

If `espeak-ng` or `aplay` can't run - not installed, bad voice profile,
whatever - the fork/exec failure gets caught same as any other error -
`speak()` returns `false` - and a diagnostic drops straight to `stderr`
(`tts: 'espeak-ng' not found - is it installed?`) so the failure isn't
buried silent. No exceptions thrown, no crash, no abort. A host program
that ignores the return value just runs quiet with no audio - it doesn't
go down.

---

## Rig Layout

```
source/
├── tts.hpp          TextToSpeech class declaration.
├── tts.cpp          Implementation (fork/exec espeak-ng + aplay).
├── main.cpp         Interactive test rig.
└── CMakeLists.txt   Build definition (tts library + tts_demo executable).

build/
├── cmak.sh          Shortcut: cmake -S ../source -B ../build .
└── m                Shortcut: make -j 8
```

---

## Known Limits

- Every `speak()` call burns two short-lived processes (`espeak-ng`,
  `aplay`) - simple, reliable, but not the lowest-latency path available.
  If that overhead ever starts costing you, next move is linking
  `libespeak-ng` straight into the process (runtime `.so`'s already on the
  box, just missing the `-dev` headers) instead of shelling out.
- `espeak-ng`'s voice reads robotic, flat, no warmth - but it's 100%
  offline, no compromise. Want something more natural down the line,
  `pico2wave` or `festival` slot in clean at the process level - same
  fork/exec pattern, different binary.

---

## Legal Firmware

Runs under GNU General Public License v3.0 - full text's in
[LICENSE](LICENSE) if the corpo lawyers come knocking.
