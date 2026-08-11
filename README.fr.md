Language: [English](README.md), [Español](README.es.md), [Français](README.fr.md), [Deutsch](README.de.md), [日本語](README.ja.md), [中文](README.zh.md), [Corporate](README.corporate.md), [Cajun](README.cajun.md), [CyberPunk](README.cyberpunk.md)

# lira_cpp

**lira_cpp** est une petite classe C++ autonome pour la synthèse vocale hors
ligne. Elle enveloppe les binaires locaux `espeak-ng` et `aplay` pour qu'un
programme puisse simplement appeler `speak("un texte")` — sans appel réseau,
sans modèle à télécharger, rien ne quitte la machine.

---

## Version

**v0.2.0** (2026-08-11)

| Version | Date | Notes |
|---------|------|-------|
| 0.2.0 | 2026-08-11 | `speakAsync` met désormais en file d'attente sur un thread de travail persistant au lieu d'interrompre/remplacer ; `stop()` vide la file et annule de façon fiable l'énoncé en cours, qu'il soit encore en synthèse ou déjà en lecture ; l'absence de `espeak-ng`/`aplay` (ou tout autre échec de synthèse/lecture) affiche désormais un message de diagnostic sur `stderr` au lieu d'échouer silencieusement. La démo `main.cpp` utilise maintenant `speakAsync`. |
| 0.1.0 | 2026-08-10 | Version initiale : classe `TextToSpeech` (`speak`, `speakAsync`, `stop`), programme de test interactif dans `main.cpp`. |

L'historique des versions est tenu à la main dans le tableau ci-dessus —
mettez-le à jour lorsqu'un changement significatif survient.

---

## Dépendances

- Un compilateur C++17 (GCC ou Clang) et **CMake ≥ 3.16**
- **espeak-ng** — le moteur de synthèse vocale
- **alsa-utils** — fournit `aplay`, utilisé pour lire l'audio généré

```bash
sudo apt install espeak-ng alsa-utils
```

Les deux sont assez courants pour être déjà installés — vérifiez avec :

```bash
which espeak-ng aplay
```

Aucun en-tête ni bibliothèque de développement n'est nécessaire ; la classe
invoque les outils en ligne de commande plutôt que de se lier directement à
`libespeak-ng` (le paquet `-dev` n'est pas requis).

---

## Compatibilité des plateformes

Ce projet est conçu pour Linux uniquement — `tts.cpp` utilise directement
`fork()`/`exec()`/`waitpid()`/`signal()` de POSIX, et invoque `aplay` (qui
fait partie d'ALSA) pour la lecture. Confiance élevée que ça fonctionne dès
l'installation, à condition que `espeak-ng` et `alsa-utils` soient
installés, sur :

- **Debian / Ubuntu** et dérivés (Linux Mint, Pop!_OS, Raspberry Pi OS,
  elementary OS) — `apt install espeak-ng alsa-utils`
- **Fedora / RHEL / CentOS Stream / Rocky / AlmaLinux** — `dnf install
  espeak-ng alsa-utils`
- **Arch Linux / Manjaro** — `pacman -S espeak-ng alsa-utils`
- **openSUSE** — `zypper install espeak-ng alsa-utils`

Devrait fonctionner, avec quelques réserves :

- **WSL2** (sous-système Windows pour Linux) — le noyau est un vrai noyau
  Linux, donc `fork`/`exec` se comportent normalement, mais le fait que
  `aplay` atteigne réellement vos haut-parleurs dépend de WSLg (Windows 11)
  ou d'un pont PulseAudio configuré manuellement (anciennes configurations
  WSL2).
- **Conteneurs Docker sur un hôte Linux** — la gestion des processus
  fonctionne bien ; la lecture audio nécessite que le conteneur ait accès au
  périphérique audio de l'hôte (p. ex. `--device /dev/snd`), ce qui n'est
  pas le cas par défaut.

Non pris en charge tel quel :

- **macOS** — pas de `aplay`/ALSA. `speak()` échoue proprement (avec le
  diagnostic sur `stderr` décrit plus bas) plutôt que de planter, mais vous
  n'aurez pas d'audio sans remplacer `afplay` (ou équivalent) dans
  `playback()`.
- **Windows (natif)** — ne compile pas ; `<unistd.h>`, `<sys/wait.h>` et
  `<signal.h>` ne sont pas disponibles en dehors d'une couche POSIX comme
  WSL.

---

## Compilation

```bash
cd build
./cmak.sh   # cmake -S ../source -B ../build .
./m         # make -j 8
```

Cela produit l'exécutable `tts_demo` dans `build/`.

---

## Exécuter le programme de test

```bash
./build/tts_demo
```

C'est une boucle interactive : tapez une ligne et appuyez sur Entrée pour
l'entendre. Tapez `bye`, `exit` ou `quit` pour arrêter.

---

## Utiliser `TextToSpeech` dans votre propre programme

1. Copiez (ou créez un lien symbolique vers) `source/tts.hpp` et
   `source/tts.cpp` dans votre projet, ou ajoutez ce répertoire comme
   sous-répertoire CMake / dépendance de bibliothèque statique.
2. Liez avec `pthread` (requis par `std::thread`) — géré automatiquement si
   vous utilisez la cible `tts` de `source/CMakeLists.txt`.

```cpp
#include "tts.hpp"

int main() {
    TextToSpeech tts;                 // par défaut : voix "en-us", 170 mots/min
    tts.speak("Hello there.");        // bloque jusqu'à la fin

    tts.speakAsync("A longer line."); // s'exécute sur un thread en arrière-plan
    // ... faire autre chose ...
    tts.stop();                       // interrompt si ça parle encore

    tts.setVoice("en-gb");
    tts.setSpeed(150);
}
```

### API

| Méthode | Comportement |
|--------|----------|
| `speak(text)` | Synthétise et lit `text` directement, en bloquant jusqu'à la fin de la lecture ou jusqu'à l'appel de `stop()`. Renvoie `false` en cas d'échec. Ne passe pas par la file d'attente. |
| `speakAsync(text)` | Met `text` en file d'attente sur un thread de travail en arrière-plan et retourne immédiatement. Si rien n'est en train de parler, la lecture démarre tout de suite ; sinon, `text` est lu après tout ce qui est déjà en file devant lui. N'interrompt pas la parole en cours — utilisez `stop()` pour cela. |
| `stop()` | Vide tout ce qui est en file via `speakAsync()` et interrompt l'énoncé actuellement en cours, qu'il soit encore en synthèse ou déjà en lecture. Ne fait rien si rien n'est en cours de lecture et que la file est déjà vide. |
| `isSpeaking()` | Renvoie si de l'audio est en cours de lecture. |
| `setVoice(voice)` | Définit la voix `espeak-ng` (p. ex. `"en-us"`, `"en-gb"`). Prend effet au prochain `speak()`. |
| `setSpeed(wpm)` | Définit le débit de parole en mots par minute. Prend effet au prochain `speak()`. |

---

## Fonctionnement

Chaque appel à `speak()` :

1. Fait un `fork` puis un `exec` de `espeak-ng`, en lui transmettant le texte
   via un tube sur l'entrée standard (ni via `argv`, ni via une chaîne de
   shell — aucun risque d'injection de commande), et en lui demandant
   d'écrire un fichier WAV vers un chemin temporaire.
2. Vérifie si `stop()` a été appelé pendant que l'étape 1 était en cours ; si
   oui, le WAV est jeté et l'énoncé est abandonné sans jamais être lu.
3. Sinon, fait un `fork` puis un `exec` de `aplay` sur ce fichier WAV, en
   suivant son PID.
4. `stop()` envoie `SIGTERM` à ce PID, ce qui débloque l'appel en attente.
5. Le fichier WAV temporaire est supprimé ensuite, dans tous les cas.

`speakAsync()` n'appelle pas `speak()` directement — elle place le texte dans
une file d'attente interne et réveille un unique thread de travail persistant
(créé une seule fois, dans le constructeur), qui retire un élément à la fois
de la file et le fait passer par `speak()`. Cela signifie que :

- Appeler `speakAsync()` pendant que quelque chose parle déjà ajoute le
  nouveau texte à la file au lieu de couper l'énoncé en cours.
- `stop()` vide la file (rien de ce qui est en attente n'y survit) et
  interrompt ce qui est en cours selon la vérification en deux étapes
  ci-dessus, que ce soit en phase de synthèse ou de lecture.

Si `espeak-ng` ou `aplay` ne peuvent pas être exécutés (non installés,
mauvaise voix, etc.), l'échec du `fork`/`exec` est intercepté comme n'importe
quel autre échec — `speak()` renvoie `false` — et un message de diagnostic
est affiché sur `stderr` (p. ex. `tts: 'espeak-ng' not found - is it
installed?`) pour que l'échec ne soit pas silencieux. Cela ne lève jamais
d'exception et n'abandonne jamais brutalement, donc un programme hôte qui
ignore la valeur de retour se retrouve simplement sans audio plutôt qu'avec
un plantage.

---

## Structure des sources

```
source/
├── tts.hpp          Déclaration de la classe TextToSpeech.
├── tts.cpp          Implémentation (fork/exec de espeak-ng + aplay).
├── main.cpp         Programme de test interactif.
└── CMakeLists.txt   Définition de compilation (bibliothèque tts + exécutable tts_demo).

build/
├── cmak.sh          Raccourci : cmake -S ../source -B ../build .
└── m                Raccourci : make -j 8
```

---

## Remarques et limites

- Chaque appel à `speak()` lance deux processus de courte durée (`espeak-ng`,
  `aplay`), ce qui est simple et fiable mais pas la solution la plus rapide.
  Si cette surcharge devenait un problème, l'étape suivante serait de lier
  `libespeak-ng` directement dans le processus (la bibliothèque `.so`
  d'exécution est déjà installée ; seuls les en-têtes `-dev` manquent) plutôt
  que d'invoquer des processus externes.
- La voix de `espeak-ng` a un son robotique mais fonctionne entièrement hors
  ligne. Si une voix plus naturelle était souhaitée plus tard, `pico2wave` ou
  `festival` sont des alternatives directes au niveau processus (même
  approche fork/exec, autre binaire).

---

## Licence

GNU General Public License v3.0 - voir [LICENSE](LICENSE).
