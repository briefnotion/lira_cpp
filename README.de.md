Language: [English](README.md), [Español](README.es.md), [Français](README.fr.md), [Deutsch](README.de.md), [日本語](README.ja.md), [中文](README.zh.md), [Corporate](README.corporate.md), [Cajun](README.cajun.md), [CyberPunk](README.cyberpunk.md)

# lira_cpp

**lira_cpp** ist eine kleine, in sich geschlossene C++-Klasse für
Offline-Text-zu-Sprache. Sie kapselt die lokalen Programme `espeak-ng` und
`aplay`, sodass ein Programm einfach `speak("irgendein Text")` aufrufen kann
— keine Netzwerkzugriffe, keine Modelle zum Herunterladen, nichts verlässt
die Maschine.

---

## Version

**v0.2.0** (2026-08-11)

| Version | Datum | Hinweise |
|---------|------|-------|
| 0.2.0 | 2026-08-11 | `speakAsync` reiht jetzt in einem dauerhaften Worker-Thread ein, statt zu unterbrechen/zu ersetzen; `stop()` leert die Warteschlange und bricht die gerade laufende Äußerung zuverlässig ab, egal ob sie noch synthetisiert oder schon abgespielt wird; fehlende `espeak-ng`/`aplay`-Binaries (oder andere Synthese-/Wiedergabefehler) geben jetzt eine Diagnosemeldung auf `stderr` aus, statt still zu scheitern. Die Demo in `main.cpp` verwendet jetzt `speakAsync`. |
| 0.1.0 | 2026-08-10 | Erste Version: Klasse `TextToSpeech` (`speak`, `speakAsync`, `stop`), interaktives Testprogramm in `main.cpp`. |

Die Versionshistorie wird von Hand in der obigen Tabelle gepflegt — bei jeder
relevanten Änderung dort aktualisieren.

---

## Abhängigkeiten

- Ein C++17-Compiler (GCC oder Clang) und **CMake ≥ 3.16**
- **espeak-ng** — die Sprachsynthese-Engine
- **alsa-utils** — stellt `aplay` bereit, zum Abspielen des erzeugten Audios

```bash
sudo apt install espeak-ng alsa-utils
```

Beide sind verbreitet genug, dass sie eventuell schon installiert sind —
prüfen mit:

```bash
which espeak-ng aplay
```

Es werden keine Entwickler-Header oder -Bibliotheken benötigt; die Klasse
ruft die Kommandozeilenwerkzeuge auf, statt direkt gegen `libespeak-ng` zu
linken (kein `-dev`-Paket nötig).

---

## Plattformunterstützung

Dies ist konstruktionsbedingt nur für Linux gedacht — `tts.cpp` verwendet
direkt POSIX-`fork()`/`exec()`/`waitpid()`/`signal()` und ruft für die
Wiedergabe `aplay` (Teil von ALSA) auf. Hohe Zuversicht, dass es sofort
funktioniert, sofern `espeak-ng` und `alsa-utils` installiert sind, auf:

- **Debian / Ubuntu** und Derivaten (Linux Mint, Pop!_OS, Raspberry Pi OS,
  elementary OS) — `apt install espeak-ng alsa-utils`
- **Fedora / RHEL / CentOS Stream / Rocky / AlmaLinux** — `dnf install
  espeak-ng alsa-utils`
- **Arch Linux / Manjaro** — `pacman -S espeak-ng alsa-utils`
- **openSUSE** — `zypper install espeak-ng alsa-utils`

Sollte funktionieren, mit Einschränkungen:

- **WSL2** (Windows-Subsystem für Linux) — der Kernel ist echtes Linux, daher
  verhalten sich `fork`/`exec` normal, aber ob `aplay` tatsächlich die
  Lautsprecher erreicht, hängt von WSLg (Windows 11) oder einer manuell
  eingerichteten PulseAudio-Brücke (bei älteren WSL2-Setups) ab.
- **Docker-Container auf einem Linux-Host** — die Prozessverwaltung
  funktioniert einwandfrei; für die Audiowiedergabe muss der Container
  Zugriff auf das Sound-Gerät des Hosts erhalten (z. B. `--device
  /dev/snd`), was standardmäßig nicht der Fall ist.

Nicht unterstützt, so wie es ist:

- **macOS** — kein `aplay`/ALSA. `speak()` schlägt sauber fehl (mit der unten
  beschriebenen `stderr`-Diagnose), statt abzustürzen, aber ohne Ersatz von
  `afplay` (o. ä.) in `playback()` gibt es keinen Ton.
- **Windows (nativ)** — lässt sich nicht kompilieren; `<unistd.h>`,
  `<sys/wait.h>` und `<signal.h>` sind außerhalb einer POSIX-Schicht wie WSL
  nicht verfügbar.

---

## Bauen

```bash
cd build
./cmak.sh   # cmake -S ../source -B ../build .
./m         # make -j 8
```

Das erzeugt die ausführbare Datei `tts_demo` in `build/`.

---

## Das Testprogramm ausführen

```bash
./build/tts_demo
```

Das ist eine interaktive Schleife: eine Zeile eingeben und Enter drücken, um
sie zu hören. `bye`, `exit` oder `quit` eingeben, um zu beenden.

---

## `TextToSpeech` im eigenen Programm verwenden

1. `source/tts.hpp` und `source/tts.cpp` in das eigene Projekt kopieren (oder
   verlinken), oder dieses Verzeichnis als CMake-Unterverzeichnis /
   statische Bibliotheksabhängigkeit hinzufügen.
2. Gegen `pthread` linken (von `std::thread` benötigt) — geschieht
   automatisch, wenn das `tts`-Target aus `source/CMakeLists.txt` verwendet
   wird.

```cpp
#include "tts.hpp"

int main() {
    TextToSpeech tts;                 // Standard: Stimme "en-us", 170 wpm
    tts.speak("Hello there.");        // blockiert bis zum Ende

    tts.speakAsync("A longer line."); // läuft in einem Hintergrund-Thread
    // ... andere Arbeit erledigen ...
    tts.stop();                       // unterbricht, falls noch gesprochen wird

    tts.setVoice("en-gb");
    tts.setSpeed(150);
}
```

### API

| Methode | Verhalten |
|--------|----------|
| `speak(text)` | Synthetisiert und spielt `text` direkt ab, blockiert bis die Wiedergabe endet oder `stop()` aufgerufen wird. Gibt bei Fehlern `false` zurück. Läuft nicht über die Warteschlange. |
| `speakAsync(text)` | Reiht `text` in einem Hintergrund-Worker-Thread ein und kehrt sofort zurück. Wird gerade nichts gesprochen, beginnt die Wiedergabe sofort; andernfalls wird `text` abgespielt, nachdem alles bereits davor Eingereihte fertig ist. Unterbricht laufende Sprache nicht — dafür ist `stop()` da. |
| `stop()` | Leert alles über `speakAsync()` Eingereihte und unterbricht die gerade laufende Äußerung, egal ob sie noch synthetisiert oder schon abgespielt wird. Tut nichts, wenn nichts abgespielt wird und die Warteschlange bereits leer ist. |
| `isSpeaking()` | Gibt zurück, ob gerade Audio abgespielt wird. |
| `setVoice(voice)` | Legt die `espeak-ng`-Stimme fest (z. B. `"en-us"`, `"en-gb"`). Wirkt sich auf den nächsten `speak()`-Aufruf aus. |
| `setSpeed(wpm)` | Legt die Sprechgeschwindigkeit in Wörtern pro Minute fest. Wirkt sich auf den nächsten `speak()`-Aufruf aus. |

---

## Funktionsweise

Jeder `speak()`-Aufruf:

1. Startet `espeak-ng` per `fork`/`exec`, übergibt ihm den Text über eine
   Pipe auf der Standardeingabe (nicht über `argv`, nicht als
   Shell-String — kein Risiko einer Command-Injection) und lässt ihn eine
   WAV-Datei an einen temporären Pfad schreiben.
2. Prüft, ob `stop()` aufgerufen wurde, während Schritt 1 lief; falls ja,
   wird die WAV-Datei verworfen und die Äußerung fallengelassen, ohne
   jemals abgespielt zu werden.
3. Andernfalls wird `aplay` per `fork`/`exec` auf dieser WAV-Datei
   gestartet, dessen PID wird nachverfolgt.
4. `stop()` sendet `SIGTERM` an diese PID, was den wartenden Aufruf
   entblockiert.
5. Die temporäre WAV-Datei wird danach in jedem Fall gelöscht.

`speakAsync()` ruft `speak()` nicht direkt auf — es legt den Text in eine
interne Warteschlange und weckt einen einzelnen dauerhaften Worker-Thread
(einmalig im Konstruktor erzeugt), der jeweils ein Element aus der
Warteschlange holt und über `speak()` laufen lässt. Das bedeutet:

- Ein Aufruf von `speakAsync()`, während bereits gesprochen wird, hängt den
  neuen Text an die Warteschlange an, statt die laufende Äußerung
  abzuschneiden.
- `stop()` leert die Warteschlange (nichts Anstehendes überlebt den Aufruf)
  und unterbricht das gerade Laufende gemäß der zweistufigen Prüfung oben,
  egal ob in der Synthese- oder der Wiedergabephase.

Falls `espeak-ng` oder `aplay` nicht ausgeführt werden können (nicht
installiert, ungültige Stimme usw.), wird der `fork`/`exec`-Fehlschlag genau
wie jeder andere Fehler abgefangen — `speak()` gibt `false` zurück — und
eine Diagnosemeldung wird auf `stderr` ausgegeben (z. B. `tts: 'espeak-ng'
not found - is it installed?`), damit der Fehler nicht stumm bleibt. Das
wirft nie eine Exception und bricht nie ab, sodass ein Host-Programm, das
den Rückgabewert ignoriert, einfach ohne Audio dasteht statt abzustürzen.

---

## Quellcode-Struktur

```
source/
├── tts.hpp          Deklaration der Klasse TextToSpeech.
├── tts.cpp          Implementierung (fork/exec von espeak-ng + aplay).
├── main.cpp         Interaktives Testprogramm.
└── CMakeLists.txt   Build-Definition (Bibliothek tts + ausführbare Datei tts_demo).

build/
├── cmak.sh          Abkürzung: cmake -S ../source -B ../build .
└── m                Abkürzung: make -j 8
```

---

## Hinweise & Einschränkungen

- Jeder `speak()`-Aufruf startet zwei kurzlebige Prozesse (`espeak-ng`,
  `aplay`), was einfach und zuverlässig, aber nicht die Option mit der
  geringsten Latenz ist. Sollte dieser Overhead je relevant werden, wäre der
  nächste Schritt, `libespeak-ng` direkt im Prozess einzubinden (die
  Laufzeit-`.so` ist bereits installiert; es fehlen nur die
  `-dev`-Header), statt externe Prozesse zu starten.
- Die Stimme von `espeak-ng` klingt robotisch, ist aber vollständig
  offlinefähig. Falls später eine natürlichere Stimme gewünscht wird, sind
  `pico2wave` oder `festival` direkte Alternativen auf Prozessebene (gleicher
  fork/exec-Ansatz, anderes Programm).

---

## Lizenz

GNU General Public License v3.0 - siehe [LICENSE](LICENSE).
