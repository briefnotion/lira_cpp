Language: [English](README.md), [Español](README.es.md), [Français](README.fr.md), [Deutsch](README.de.md), [日本語](README.ja.md), [中文](README.zh.md), [Corporate](README.corporate.md), [Cajun](README.cajun.md), [CyberPunk](README.cyberpunk.md)

# lira_cpp - Dat Li'l Talkin' Machine, Cher

Awright now, gather 'round. **lira_cpp** is a li'l bitty self-contained C++
class dat talks right outta your computer without needin' no internet, no
sir. Wraps up the local `espeak-ng` and `aplay` programs so all your code
gotta do is holler `speak("somethin' or 'nother")` and it just talks - no
network callin' home, no models to go download, nothin' leaves dis machine,
I garontee.

---

## Version

**v0.2.0** (2026-08-11)

| Version | Date | Notes |
|---------|------|-------|
| 0.2.0 | 2026-08-11 | Fixed it up good, cher. `speakAsync` don't go cuttin' off what's already talkin' no more - now it just lines up nice and polite on a li'l worker thread and waits its turn. `stop()` clears out dat whole line and shuts thangs up quick, don't matter if it's still cookin' up the words or already talkin' - either way it hushes right up. And if `espeak-ng` or `aplay` ain't on the machine, it don't just sit there dumb no more - it hollers out on `stderr` and tells ya what's missin'. `main.cpp` demo uses `speakAsync` now too. |
| 0.1.0 | 2026-08-10 | First go at it: `TextToSpeech` class (`speak`, `speakAsync`, `stop`), got a li'l interactive test program in `main.cpp` too. |

We keep the whole version history right dere in dat table by hand - just
update it yourself when somethin' worth mentionin' changes, cher.

---

## What You Gonna Need

- A C++17 compiler (GCC or Clang'll do fine) and **CMake ≥ 3.16**
- **espeak-ng** - dat's the thing that does the talkin'
- **alsa-utils** - gives ya `aplay`, what plays the sound out loud

```bash
sudo apt install espeak-ng alsa-utils
```

Both of dem's common enough you might already got 'em - check like dis:

```bash
which espeak-ng aplay
```

Don't need no fancy dev headers or libraries, no. Dis thing just calls the
programs straight up 'stead of linkin' to `libespeak-ng` direct, so you
ain't gotta go findin' no `-dev` package nowhere.

---

## Where She'll Run

Dis here's built for Linux and Linux alone, no two ways 'bout it -
`tts.cpp` goes straight to POSIX `fork()`/`exec()`/`waitpid()`/`signal()`,
and hollers out to `aplay` (part of ALSA) to get the sound playin'. Good and
confident she'll run right outta the box, long as you got `espeak-ng` and
`alsa-utils` on there, on:

- **Debian / Ubuntu** and kin (Linux Mint, Pop!_OS, Raspberry Pi OS,
  elementary OS) - `apt install espeak-ng alsa-utils`
- **Fedora / RHEL / CentOS Stream / Rocky / AlmaLinux** - `dnf install
  espeak-ng alsa-utils`
- **Arch Linux / Manjaro** - `pacman -S espeak-ng alsa-utils`
- **openSUSE** - `zypper install espeak-ng alsa-utils`

Oughta work, but keep an eye on it:

- **WSL2** (dat Linux thing inside Windows) - the kernel underneath's real
  Linux, so `fork`/`exec` behave just fine, but whether `aplay` actually
  makes it out your speakers depends on WSLg (Windows 11) or you settin'
  up a PulseAudio bridge by hand (older WSL2 setups).
- **Docker containers on a Linux box** - process handlin's fine and dandy;
  but for the sound to come out, the container's gotta be given access to
  the host's sound device (like `--device /dev/snd`), and dat ain't there
  by default, no.

Don't count on dis workin' as-is:

- **macOS** - ain't no `aplay`/ALSA over dere. `speak()` fails clean (with
  dat `stderr` message we talked about below) 'stead of fallin' over dead,
  but you ain't gettin' no sound 'less you swap in `afplay` (or somethin'
  like it) inside `playback()`.
- **Windows (straight up, no WSL)** - won't even compile, no. `<unistd.h>`,
  `<sys/wait.h>`, and `<signal.h>` just ain't there outside a POSIX layer
  like WSL.

---

## Buildin' It

```bash
cd build
./cmak.sh   # cmake -S ../source -B ../build .
./m         # make -j 8
```

Dat'll spit out the `tts_demo` program right there in `build/`.

---

## Runnin' the Test Program

```bash
./build/tts_demo
```

It's just a li'l loop: type somethin', hit Enter, and she'll say it right
back at ya. Type `bye`, `exit`, or `quit` when you done.

---

## Usin' `TextToSpeech` in Your Own Program

1. Copy (or symlink, if you fancy) `source/tts.hpp` and `source/tts.cpp`
   into your project, or just add dis whole directory as a CMake
   subdirectory / static library, whichever suits ya.
2. Gotta link against `pthread` (needed for `std::thread`) - happens
   automatic if you use the `tts` target outta `source/CMakeLists.txt`.

```cpp
#include "tts.hpp"

int main() {
    TextToSpeech tts;                 // defaults: voice "en-us", 170 wpm
    tts.speak("Hello there.");        // waits 'til it's done talkin'

    tts.speakAsync("A longer line."); // runs off on its own thread
    // ... go do somethin' else ...
    tts.stop();                       // hush it up if it's still goin'

    tts.setVoice("en-gb");
    tts.setSpeed(150);
}
```

### What It Can Do

| Method | What Happens |
|--------|----------|
| `speak(text)` | Says `text` right then, and don't give control back 'til it's done talkin' or somebody calls `stop()`. Comes back `false` if somethin' went wrong. Don't go through the line-up neither. |
| `speakAsync(text)` | Puts `text` in line on a worker thread and comes on back right away, don't wait for nothin'. If ain't nothin' talkin' at the moment, it starts right up; if somethin's already goin', `text` waits its turn behind whatever's ahead of it. Don't cut off what's already talkin' - dat's what `stop()` is for. |
| `stop()` | Clears out the whole line you built up with `speakAsync()` and hushes whatever's talkin' right now, don't matter if it's still cookin' up the words or already playin' out loud. Don't do nothin' if ain't nothin' playin' and the line's already empty. |
| `isSpeaking()` | Tells ya if it's talkin' right now or not. |
| `setVoice(voice)` | Sets which `espeak-ng` voice to use (like `"en-us"` or `"en-gb"`). Kicks in next time you call `speak()`. |
| `setSpeed(wpm)` | Sets how fast it talks, words a minute. Kicks in next time you call `speak()`. |

---

## How She Works

Every time you call `speak()`:

1. She forks off and starts up `espeak-ng`, feedin' it the words through a
   pipe on standard input (not through `argv`, and not by buildin' up no
   shell string neither - so ain't no way for nobody to sneak a command in
   dere), and tells it to write out a WAV file someplace temporary.
2. Checks real quick if somebody called `stop()` while step 1 was still
   cookin'; if dey did, she throws dat WAV right out and drops the whole
   thing 'fore it ever gets a chance to talk.
3. If not, she forks off `aplay` on dat WAV file and keeps track of its
   PID.
4. `stop()` sends a `SIGTERM` at dat PID, which wakes the waitin' call
   right up.
5. Dat temporary WAV file gets thrown out after, no matter which way it
   went.

`speakAsync()` don't call `speak()` direct her own self - she drops the
text into a li'l line inside and wakes up one worker thread dat's always
runnin' (only made once, when you first build the thing), and dat thread
pulls one item off the line at a time and runs it through `speak()`. So
what dat means is:

- Callin' `speakAsync()` while somethin's already talkin' just tacks the
  new text on the end of the line, 'stead of cuttin' off what's goin' on
  now.
- `stop()` clears dat whole line out (so nothin' waitin' makes it through)
  and hushes whatever's goin' on right now per dat two-step check up
  above, don't matter if it's still cookin' the words or already talkin'
  out loud.

If `espeak-ng` or `aplay` can't be found (not installed, bad voice picked,
whatever), dat fork/exec failin' gets caught same as any other trouble -
`speak()` comes back `false` - and she hollers out a li'l message on
`stderr` (somethin' like `tts: 'espeak-ng' not found - is it installed?`)
so it don't just fail quiet-like. Never throws nothin', never crashes
neither, so a program dat don't even bother checkin' what came back just
don't get no sound, 'stead of fallin' clean over.

---

## How It's Laid Out

```
source/
├── tts.hpp          TextToSpeech class, what it looks like.
├── tts.cpp          How it's built (fork/exec of espeak-ng + aplay).
├── main.cpp         Li'l interactive test program.
└── CMakeLists.txt   Build stuff (tts library + tts_demo program).

build/
├── cmak.sh          Shortcut: cmake -S ../source -B ../build .
└── m                Shortcut: make -j 8
```

---

## Thangs to Watch For

- Every `speak()` call fires up two short li'l processes (`espeak-ng`,
  `aplay`) - simple and it holds up fine, but it ain't the fastest thing
  goin'. If dat overhead ever starts botherin' ya, next step'd be linkin'
  `libespeak-ng` right into the program (the runtime `.so`'s already
  there, just missin' them `-dev` headers) 'stead of callin' out to
  outside programs.
- `espeak-ng`'s voice sounds a bit robot-like, but she works fully offline,
  no doubt about it. If ya want somethin' more natural-soundin' down the
  road, `pico2wave` or `festival` swap right in at the process level -
  same fork/exec way of doin' thangs, just a different program is all.

---

## License, Cher

Dis here's under the GNU General Public License v3.0 - go on and check
[LICENSE](LICENSE) if ya want the whole thing spelled out proper.
