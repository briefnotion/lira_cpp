Language: [English](README.md), [Español](README.es.md), [Français](README.fr.md), [Deutsch](README.de.md), [日本語](README.ja.md), [中文](README.zh.md), [Corporate](README.corporate.md), [Cajun](README.cajun.md), [CyberPunk](README.cyberpunk.md)

# lira_cpp

**lira_cpp** 是一个小巧、自成一体的 C++ 离线文本转语音类。它封装了本地的
`espeak-ng` 和 `aplay` 二进制程序，让程序只需调用 `speak("某段文字")` 即
可 —— 不联网、不下载模型，一切都不离开本机。

---

## 版本

**v0.2.0**（2026-08-11）

| 版本 | 日期 | 说明 |
|---------|------|-------|
| 0.2.0 | 2026-08-11 | `speakAsync` 现在会在一个常驻工作线程上排队,而不是打断/替换当前语音;`stop()` 会清空队列,并可靠地取消当前正在进行的语句,无论它是还在合成中还是已经在播放;当 `espeak-ng`/`aplay` 缺失(或出现其他合成/播放失败)时,现在会在 `stderr` 打印诊断信息,而不是静默失败。`main.cpp` 中的演示程序已改为使用 `speakAsync`。 |
| 0.1.0 | 2026-08-10 | 初始版本:`TextToSpeech` 类(`speak`、`speakAsync`、`stop`),以及 `main.cpp` 中的交互式测试程序。 |

版本历史记录在上面的表格中手动维护 —— 每次有实质性变化时请更新它。

---

## 依赖

- 支持 C++17 的编译器(GCC 或 Clang)以及 **CMake ≥ 3.16**
- **espeak-ng** —— 语音合成引擎
- **alsa-utils** —— 提供 `aplay`,用于播放生成的音频

```bash
sudo apt install espeak-ng alsa-utils
```

这两个都很常见,可能已经安装过了 —— 可以用下面的命令检查:

```bash
which espeak-ng aplay
```

不需要任何开发头文件或库;该类是通过调用命令行工具来实现的,而不是直接链
接 `libespeak-ng`(因此不需要 `-dev` 包)。

---

## 平台支持

这在设计上是仅限 Linux 的 —— `tts.cpp` 直接使用了 POSIX 的
`fork()`/`exec()`/`waitpid()`/`signal()`,并通过调用 `aplay`(ALSA 的一部
分)来播放。只要安装了 `espeak-ng` 和 `alsa-utils`,在以下系统上开箱即用
的把握很高:

- **Debian / Ubuntu** 及其衍生版本(Linux Mint、Pop!_OS、Raspberry Pi
  OS、elementary OS)—— `apt install espeak-ng alsa-utils`
- **Fedora / RHEL / CentOS Stream / Rocky / AlmaLinux** —— `dnf install
  espeak-ng alsa-utils`
- **Arch Linux / Manjaro** —— `pacman -S espeak-ng alsa-utils`
- **openSUSE** —— `zypper install espeak-ng alsa-utils`

可能可以运行,但有一些注意事项:

- **WSL2**(Windows 的 Linux 子系统)—— 内核是真正的 Linux,所以
  `fork`/`exec` 表现正常,但 `aplay` 是否真的能把声音传到你的扬声器,取决
  于 WSLg(Windows 11)或手动配置的 PulseAudio 桥接(较旧的 WSL2 环境)。
- **Linux 主机上的 Docker 容器** —— 进程处理没有问题;音频播放需要容器能
  访问主机的声音设备(例如 `--device /dev/snd`),而这在默认情况下是没有
  的。

目前不支持:

- **macOS** —— 没有 `aplay`/ALSA。`speak()` 会(按下文所述,在 `stderr`
  上给出诊断信息)干净地失败,而不是崩溃,但除非在 `playback()` 里换成
  `afplay`(或类似工具),否则不会有声音。
- **原生 Windows** —— 根本无法编译;`<unistd.h>`、`<sys/wait.h>` 和
  `<signal.h>` 在 WSL 这类 POSIX 层之外是不可用的。

---

## 构建

```bash
cd build
./cmak.sh   # cmake -S ../source -B ../build .
./m         # make -j 8
```

这会在 `build/` 中生成 `tts_demo` 可执行文件。

---

## 运行测试程序

```bash
./build/tts_demo
```

这是一个交互式循环:输入一行文字并按回车即可听到朗读。输入 `bye`、`exit`
或 `quit` 可以停止。

---

## 在自己的程序中使用 `TextToSpeech`

1. 将 `source/tts.hpp` 和 `source/tts.cpp` 复制(或软链接)到你的项目中,
   或者将本目录作为 CMake 子目录 / 静态库依赖添加进去。
2. 链接 `pthread`(`std::thread` 所需)—— 如果使用 `source/CMakeLists.txt`
   中的 `tts` 目标,这一步会自动处理。

```cpp
#include "tts.hpp"

int main() {
    TextToSpeech tts;                 // 默认:语音 "en-us",170 词/分钟
    tts.speak("Hello there.");        // 阻塞直到播放完成

    tts.speakAsync("A longer line."); // 在后台线程中运行
    // ... 做其他工作 ...
    tts.stop();                       // 如果仍在说话,则中断

    tts.setVoice("en-gb");
    tts.setSpeed(150);
}
```

### API

| 方法 | 行为 |
|--------|----------|
| `speak(text)` | 直接合成并播放 `text`,阻塞直到播放结束或调用了 `stop()`。失败时返回 `false`。不经过队列。 |
| `speakAsync(text)` | 将 `text` 加入后台工作线程的队列,并立即返回。如果此刻没有任何语音在播放,会马上开始播放;否则 `text` 会在它前面已排队的内容都播放完后才播放。不会打断正在进行的语音 —— 打断请用 `stop()`。 |
| `stop()` | 清空通过 `speakAsync()` 排队的所有内容,并中断当前正在进行的语句,无论它是还在合成中还是已经在播放。如果没有任何内容在播放且队列已为空,则什么都不做。 |
| `isSpeaking()` | 返回当前是否有音频正在播放。 |
| `setVoice(voice)` | 设置 `espeak-ng` 的语音(例如 `"en-us"`、`"en-gb"`)。在下一次 `speak()` 时生效。 |
| `setSpeed(wpm)` | 以每分钟词数设置语速。在下一次 `speak()` 时生效。 |

---

## 工作原理

每次调用 `speak()` 时:

1. `fork` 并 `exec` 出 `espeak-ng`,通过标准输入管道把文本传给它(不是通
   过 `argv`,也不是拼接 shell 字符串 —— 因此没有命令注入风险),并让它
   把 WAV 文件写到一个临时路径。
2. 检查在第 1 步执行期间是否调用过 `stop()`;如果是,该 WAV 会被丢弃,该
   语句会在从未播放过的情况下被放弃。
3. 否则,针对该 WAV 文件 `fork` 并 `exec` 出 `aplay`,并跟踪它的 PID。
4. `stop()` 会向该 PID 发送 `SIGTERM`,从而解除正在等待的调用的阻塞。
5. 临时 WAV 文件之后无论哪种情况都会被删除。

`speakAsync()` 并不直接调用 `speak()` —— 它把文本推入一个内部队列,并唤醒
一个单独的常驻工作线程(仅在构造函数中创建一次),该线程每次从队列中取出
一项,并通过 `speak()` 来处理。这意味着:

- 在已经有语音在播放时调用 `speakAsync()`,会把新文本追加到队列中,而不
  是打断当前正在进行的语句。
- `stop()` 会清空队列(因此没有任何待处理项能在调用后存活),并按照上面
  的两步检查中断当前正在进行的内容,无论它处于合成阶段还是播放阶段。

如果 `espeak-ng` 或 `aplay` 无法运行(未安装、语音无效等),`fork`/`exec`
的失败会像其他任何失败一样被捕获 —— `speak()` 会返回 `false` —— 并且会在
`stderr` 打印一条诊断信息(例如 `tts: 'espeak-ng' not found - is it
installed?`),这样失败就不会是静默的。这不会抛出异常,也不会导致程序中
止,因此忽略返回值的宿主程序只会没有声音,而不会崩溃。

---

## 源码结构

```
source/
├── tts.hpp          TextToSpeech 类的声明。
├── tts.cpp          实现(fork/exec espeak-ng + aplay)。
├── main.cpp         交互式测试程序。
└── CMakeLists.txt   构建定义(tts 库 + tts_demo 可执行文件)。

build/
├── cmak.sh          快捷脚本: cmake -S ../source -B ../build .
└── m                快捷脚本: make -j 8
```

---

## 说明与限制

- 每次调用 `speak()` 都会启动两个短生命周期进程(`espeak-ng`、`aplay`),
  简单可靠,但不是延迟最低的方案。如果这部分开销将来成为问题,下一步可
  以考虑直接在进程内链接 `libespeak-ng`(运行时的 `.so` 已经安装好了,
  只是缺少 `-dev` 头文件),而不是通过外部进程调用。
- `espeak-ng` 的声音听起来比较机械化,但完全离线可用。如果以后需要更自
  然的声音,`pico2wave` 或 `festival` 是进程级别的直接替代方案(同样的
  fork/exec 方式,只是换一个二进制程序)。

---

## 许可证

GNU General Public License v3.0 - 参见 [LICENSE](LICENSE)。
