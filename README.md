Language: [English](README.md), [Español](README.es.md), [Français](README.fr.md), [Deutsch](README.de.md), [日本語](README.ja.md), [中文](README.zh.md), [Corporate](README.corporate.md), [Cajun](README.cajun.md), [CyberPunk](README.cyberpunk.md)

# lira_cpp

**lira_cpp** is a small, self-contained C++ class for offline text-to-speech.
It wraps the local `espeak-ng` and `aplay` binaries so a program can just call
`speak("some text")` — no network calls, no models to download, nothing
leaves the machine.

---

## Version

**v0.2.0** (2026-08-11)

| Version | Date | Notes |
|---------|------|-------|
| 0.2.0 | 2026-08-11 | `speakAsync` now queues onto a persistent worker thread instead of interrupting/replacing; `stop()` clears the queue and reliably cancels an in-flight utterance whether it's mid-synthesis or mid-playback; missing `espeak-ng`/`aplay` (or other synth/playback failures) now print a `stderr` diagnostic instead of failing silently. `main.cpp` demo switched to `speakAsync`. |
| 0.1.0 | 2026-08-10 | Initial version: `TextToSpeech` class (`speak`, `speakAsync`, `stop`), interactive test program in `main.cpp`. |

Version history is tracked by hand in the table above — bump it whenever
something meaningfully changes.

---

## Dependencies

- A C++17 compiler (GCC or Clang) and **CMake ≥ 3.16**
- **espeak-ng** — the TTS engine
- **alsa-utils** — provides `aplay`, used to play the generated audio

```bash
sudo apt install espeak-ng alsa-utils
```

Both are common enough that they may already be installed — check with:

```bash
which espeak-ng aplay
```

No development headers or libraries are required; the class shells out to
the command-line tools rather than linking against `libespeak-ng` directly
(no `-dev` package is needed).

---

## Platform support

This is Linux-only by construction — `tts.cpp` uses POSIX `fork()`/`exec()`/
`waitpid()`/`signal()` directly, and shells out to `aplay` (part of ALSA) for
playback. High confidence it works out of the box, given `espeak-ng` and
`alsa-utils` are installed, on:

- **Debian / Ubuntu** and derivatives (Linux Mint, Pop!_OS, Raspberry Pi OS,
  elementary OS) — `apt install espeak-ng alsa-utils`
- **Fedora / RHEL / CentOS Stream / Rocky / AlmaLinux** — `dnf install
  espeak-ng alsa-utils`
- **Arch Linux / Manjaro** — `pacman -S espeak-ng alsa-utils`
- **openSUSE** — `zypper install espeak-ng alsa-utils`

Should work, with caveats:

- **WSL2** (Windows Subsystem for Linux) — the kernel is real Linux, so
  `fork`/`exec` behave normally, but whether `aplay` actually reaches your
  speakers depends on WSLg (Windows 11) or a manually configured PulseAudio
  bridge (older WSL2 setups).
- **Docker containers on a Linux host** — process handling is fine; audio
  playback needs the container given access to the host's sound device (e.g.
  `--device /dev/snd`), which isn't there by default.

Not supported as-is:

- **macOS** — no `aplay`/ALSA. `speak()` fails cleanly (with the `stderr`
  diagnostic described below) rather than crashing, but you won't get audio
  without swapping in `afplay` (or similar) inside `playback()`.
- **Windows (native)** — doesn't compile; `<unistd.h>`, `<sys/wait.h>`, and
  `<signal.h>` aren't available outside a POSIX layer like WSL.

---

## Building

```bash
cd build
./cmak.sh   # cmake -S ../source -B ../build .
./m         # make -j 8
```

This produces the `tts_demo` executable in `build/`.

---

## Running the test program

```bash
./build/tts_demo
```

It's an interactive loop: type a line and press enter to hear it spoken.
Type `bye`, `exit`, or `quit` to stop.

---

## Using `TextToSpeech` in your own program

1. Copy (or symlink) `source/tts.hpp` and `source/tts.cpp` into your project,
   or add this directory as a CMake subdirectory / static library dependency.
2. Link against `pthread` (required by `std::thread`) — handled automatically
   if you use `source/CMakeLists.txt`'s `tts` target.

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

### API

| Method | Behavior |
|--------|----------|
| `speak(text)` | Synthesizes and plays `text` directly, blocking until playback finishes or `stop()` is called. Returns `false` on failure. Does not go through the queue. |
| `speakAsync(text)` | Queues `text` on a background worker thread and returns immediately. If nothing is currently speaking, playback starts right away; otherwise `text` plays after everything already queued ahead of it. Does not interrupt speech in progress — call `stop()` for that. |
| `stop()` | Clears anything queued via `speakAsync()` and interrupts the utterance currently in flight, whether it's still being synthesized or already playing. No-op if nothing is playing and the queue is already empty. |
| `isSpeaking()` | Returns whether audio is currently playing. |
| `setVoice(voice)` | Sets the `espeak-ng` voice (e.g. `"en-us"`, `"en-gb"`). Takes effect on the next `speak()`. |
| `setSpeed(wpm)` | Sets speaking rate in words per minute. Takes effect on the next `speak()`. |

---

## How it works

Each `speak()` call:

1. Forks and execs `espeak-ng`, feeding it the text over a stdin pipe (not
   argv, not a shell string — no command-injection risk) and asking it to
   write a WAV file to a temp path.
2. Checks whether `stop()` was called while step 1 was in progress; if so,
   the WAV is discarded and the utterance is dropped without ever playing.
3. Otherwise, forks and execs `aplay` on that WAV file, tracking its PID.
4. `stop()` sends `SIGTERM` to that PID, which unblocks the waiting call.
5. The temp WAV file is deleted afterward either way.

`speakAsync()` doesn't call `speak()` directly — it pushes the text onto an
internal queue and wakes a single persistent worker thread (created once,
in the constructor), which pulls one item at a time off the queue and runs
it through `speak()`. That means:

- Calling `speakAsync()` while something is already speaking appends the new
  text to the queue instead of cutting off the current utterance.
- `stop()` clears the queue (so nothing pending survives it) and interrupts
  whatever's currently in flight per the two-step check above, regardless of
  whether that's mid-synthesis or mid-playback.

If `espeak-ng` or `aplay` can't be run (not installed, bad voice, etc.), the
fork/exec failure is caught the same way any other failure is — `speak()`
returns `false` — and a diagnostic is printed to `stderr` (e.g. `tts:
'espeak-ng' not found - is it installed?`) so the failure isn't silent. This
never throws or aborts, so a host program that ignores the return value
simply gets no audio rather than a crash.

---

## Source layout

```
source/
├── tts.hpp          TextToSpeech class declaration.
├── tts.cpp          Implementation (fork/exec espeak-ng + aplay).
├── main.cpp         Interactive test program.
└── CMakeLists.txt   Build definition (tts library + tts_demo executable).

build/
├── cmak.sh          Shortcut: cmake -S ../source -B ../build .
└── m                Shortcut: make -j 8
```

---

## Notes & limitations

- Each `speak()` call spawns two short-lived processes (`espeak-ng`, `aplay`),
  which is simple and reliable but not the lowest-latency option. If that
  overhead ever matters, the next step would be linking `libespeak-ng`
  directly in-process (the runtime `.so` is already installed; only the
  `-dev` headers are missing) instead of shelling out.
- `espeak-ng`'s voice is robotic-sounding but fully offline. If a more
  natural voice is wanted later, `pico2wave` or `festival` are drop-in
  alternatives at the process level (same fork/exec approach, different
  binary).

---

## License

GNU General Public License v3.0 - see [LICENSE](LICENSE).
