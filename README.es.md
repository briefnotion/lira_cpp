Language: [English](README.md), [Español](README.es.md), [Français](README.fr.md), [Deutsch](README.de.md), [日本語](README.ja.md), [中文](README.zh.md), [Corporate](README.corporate.md), [Cajun](README.cajun.md), [CyberPunk](README.cyberpunk.md)

# lira_cpp

**lira_cpp** es una clase C++ pequeña y autocontenida para texto a voz sin
conexión. Envuelve los binarios locales `espeak-ng` y `aplay` para que un
programa pueda simplemente llamar a `speak("algún texto")` — sin llamadas de
red, sin modelos que descargar, nada sale de la máquina.

---

## Versión

**v0.2.0** (2026-08-11)

| Versión | Fecha | Notas |
|---------|------|-------|
| 0.2.0 | 2026-08-11 | `speakAsync` ahora encola en un hilo de trabajo persistente en lugar de interrumpir/reemplazar; `stop()` vacía la cola y cancela de forma fiable la locución en curso, ya sea mientras se sintetiza o mientras se reproduce; si faltan `espeak-ng`/`aplay` (u otros fallos de síntesis/reproducción) ahora se imprime un diagnóstico en `stderr` en lugar de fallar en silencio. La demo en `main.cpp` pasó a usar `speakAsync`. |
| 0.1.0 | 2026-08-10 | Versión inicial: clase `TextToSpeech` (`speak`, `speakAsync`, `stop`), programa de prueba interactivo en `main.cpp`. |

El historial de versiones se lleva a mano en la tabla de arriba — actualízala
cuando cambie algo significativo.

---

## Dependencias

- Un compilador C++17 (GCC o Clang) y **CMake ≥ 3.16**
- **espeak-ng** — el motor de texto a voz
- **alsa-utils** — provee `aplay`, usado para reproducir el audio generado

```bash
sudo apt install espeak-ng alsa-utils
```

Ambos son lo bastante comunes como para que ya puedan estar instalados —
compruébalo con:

```bash
which espeak-ng aplay
```

No se necesitan cabeceras ni bibliotecas de desarrollo; la clase invoca las
herramientas de línea de comandos en lugar de enlazar directamente contra
`libespeak-ng` (no hace falta el paquete `-dev`).

---

## Compatibilidad de plataformas

Esto es solo para Linux por construcción — `tts.cpp` usa directamente
`fork()`/`exec()`/`waitpid()`/`signal()` de POSIX, e invoca `aplay` (parte de
ALSA) para la reproducción. Alta confianza de que funciona de fábrica,
siempre que `espeak-ng` y `alsa-utils` estén instalados, en:

- **Debian / Ubuntu** y derivados (Linux Mint, Pop!_OS, Raspberry Pi OS,
  elementary OS) — `apt install espeak-ng alsa-utils`
- **Fedora / RHEL / CentOS Stream / Rocky / AlmaLinux** — `dnf install
  espeak-ng alsa-utils`
- **Arch Linux / Manjaro** — `pacman -S espeak-ng alsa-utils`
- **openSUSE** — `zypper install espeak-ng alsa-utils`

Debería funcionar, con matices:

- **WSL2** (Subsistema de Windows para Linux) — el núcleo es Linux real, así
  que `fork`/`exec` se comportan con normalidad, pero que `aplay` llegue de
  verdad a tus altavoces depende de WSLg (Windows 11) o de un puente
  PulseAudio configurado a mano (en configuraciones de WSL2 más antiguas).
- **Contenedores Docker en un host Linux** — la gestión de procesos funciona
  bien; la reproducción de audio necesita que el contenedor tenga acceso al
  dispositivo de sonido del host (p. ej. `--device /dev/snd`), lo cual no
  ocurre por defecto.

No compatible tal cual:

- **macOS** — no hay `aplay`/ALSA. `speak()` falla de forma limpia (con el
  diagnóstico en `stderr` descrito más abajo) en lugar de fallar de forma
  abrupta, pero no habrá audio sin sustituir `afplay` (o similar) dentro de
  `playback()`.
- **Windows (nativo)** — no compila; `<unistd.h>`, `<sys/wait.h>` y
  `<signal.h>` no están disponibles fuera de una capa POSIX como WSL.

---

## Compilación

```bash
cd build
./cmak.sh   # cmake -S ../source -B ../build .
./m         # make -j 8
```

Esto genera el ejecutable `tts_demo` en `build/`.

---

## Ejecutar el programa de prueba

```bash
./build/tts_demo
```

Es un bucle interactivo: escribe una línea y pulsa Enter para escucharla.
Escribe `bye`, `exit` o `quit` para detenerlo.

---

## Usar `TextToSpeech` en tu propio programa

1. Copia (o enlaza simbólicamente) `source/tts.hpp` y `source/tts.cpp` en tu
   proyecto, o añade este directorio como subdirectorio de CMake / dependencia
   de biblioteca estática.
2. Enlaza contra `pthread` (necesario para `std::thread`) — se gestiona
   automáticamente si usas el objetivo `tts` de `source/CMakeLists.txt`.

```cpp
#include "tts.hpp"

int main() {
    TextToSpeech tts;                 // valores por defecto: voz "en-us", 170 wpm
    tts.speak("Hello there.");        // bloquea hasta terminar

    tts.speakAsync("A longer line."); // corre en un hilo en segundo plano
    // ... hacer otro trabajo ...
    tts.stop();                       // interrumpe si aún está hablando

    tts.setVoice("en-gb");
    tts.setSpeed(150);
}
```

### API

| Método | Comportamiento |
|--------|----------|
| `speak(text)` | Sintetiza y reproduce `text` directamente, bloqueando hasta que termina la reproducción o se llama a `stop()`. Devuelve `false` si falla. No pasa por la cola. |
| `speakAsync(text)` | Encola `text` en un hilo de trabajo en segundo plano y regresa de inmediato. Si nada se está hablando en ese momento, la reproducción empieza enseguida; si no, `text` se reproduce después de todo lo que ya está en la cola por delante. No interrumpe el habla en curso — para eso está `stop()`. |
| `stop()` | Vacía todo lo encolado vía `speakAsync()` e interrumpe la locución actualmente en curso, ya sea que todavía se esté sintetizando o ya se esté reproduciendo. No hace nada si no se está reproduciendo nada y la cola ya está vacía. |
| `isSpeaking()` | Devuelve si actualmente se está reproduciendo audio. |
| `setVoice(voice)` | Fija la voz de `espeak-ng` (p. ej. `"en-us"`, `"en-gb"`). Tiene efecto a partir del próximo `speak()`. |
| `setSpeed(wpm)` | Fija la velocidad de habla en palabras por minuto. Tiene efecto a partir del próximo `speak()`. |

---

## Cómo funciona

Cada llamada a `speak()`:

1. Hace `fork` y `exec` de `espeak-ng`, pasándole el texto por una tubería de
   entrada estándar (no por `argv`, ni como cadena de shell — sin riesgo de
   inyección de comandos) y pidiéndole que escriba un archivo WAV en una ruta
   temporal.
2. Comprueba si se llamó a `stop()` mientras transcurría el paso 1; si es así,
   se descarta el WAV y la locución se abandona sin llegar a reproducirse.
3. En caso contrario, hace `fork` y `exec` de `aplay` sobre ese archivo WAV,
   siguiendo su PID.
4. `stop()` envía `SIGTERM` a ese PID, lo que desbloquea la llamada en espera.
5. El archivo WAV temporal se borra después, en cualquier caso.

`speakAsync()` no llama a `speak()` directamente — coloca el texto en una cola
interna y despierta a un único hilo de trabajo persistente (creado una vez, en
el constructor), que va sacando un elemento a la vez de la cola y lo pasa por
`speak()`. Esto significa que:

- Llamar a `speakAsync()` mientras algo ya se está hablando añade el nuevo
  texto a la cola en lugar de cortar la locución en curso.
- `stop()` vacía la cola (así nada pendiente sobrevive a la llamada) e
  interrumpe lo que esté en curso según la comprobación de dos pasos de
  arriba, ya sea que esté en fase de síntesis o de reproducción.

Si `espeak-ng` o `aplay` no se pueden ejecutar (no están instalados, voz
incorrecta, etc.), el fallo de `fork`/`exec` se captura igual que cualquier
otro fallo — `speak()` devuelve `false` — y se imprime un diagnóstico en
`stderr` (p. ej. `tts: 'espeak-ng' not found - is it installed?`) para que el
fallo no sea silencioso. Esto nunca lanza excepciones ni aborta, así que un
programa anfitrión que ignore el valor de retorno simplemente se queda sin
audio en vez de sufrir un cierre inesperado.

---

## Estructura del código fuente

```
source/
├── tts.hpp          Declaración de la clase TextToSpeech.
├── tts.cpp          Implementación (fork/exec de espeak-ng + aplay).
├── main.cpp         Programa de prueba interactivo.
└── CMakeLists.txt   Definición de compilación (biblioteca tts + ejecutable tts_demo).

build/
├── cmak.sh          Atajo: cmake -S ../source -B ../build .
└── m                Atajo: make -j 8
```

---

## Notas y limitaciones

- Cada llamada a `speak()` lanza dos procesos de vida corta (`espeak-ng`,
  `aplay`), lo cual es simple y fiable pero no la opción de menor latencia.
  Si esa sobrecarga llegara a importar, el siguiente paso sería enlazar
  `libespeak-ng` directamente en el proceso (la biblioteca `.so` en tiempo de
  ejecución ya está instalada; solo faltan las cabeceras `-dev`) en lugar de
  invocarlo como proceso externo.
- La voz de `espeak-ng` suena robótica pero es completamente sin conexión. Si
  más adelante se quisiera una voz más natural, `pico2wave` o `festival` son
  alternativas directas a nivel de proceso (el mismo enfoque de fork/exec,
  otro binario).

---

## Licencia

GNU General Public License v3.0 - ver [LICENSE](LICENSE).
