Language: [English](README.md), [Español](README.es.md), [Français](README.fr.md), [Deutsch](README.de.md), [日本語](README.ja.md), [中文](README.zh.md), [Corporate](README.corporate.md), [Cajun](README.cajun.md), [CyberPunk](README.cyberpunk.md)

# lira_cpp

**lira_cpp** は、オフラインで動作するテキスト読み上げ用の小さな自己完結型
C++クラスです。ローカルの `espeak-ng` と `aplay` バイナリをラップしているの
で、プログラムからは `speak("何かのテキスト")` を呼ぶだけで済みます —
ネットワーク通信もモデルのダウンロードも一切不要で、何もマシンの外に出ま
せん。

---

## バージョン

**v0.2.0**（2026-08-11）

| バージョン | 日付 | 備考 |
|---------|------|-------|
| 0.2.0 | 2026-08-11 | `speakAsync` は割り込み・置き換えではなく、常駐ワーカースレッド上でキューイングするようになった。`stop()` はキューをクリアし、合成中でも再生中でも進行中の発話を確実にキャンセルする。`espeak-ng`/`aplay` が見つからない場合（その他の合成・再生失敗も含む）は、無言で失敗する代わりに `stderr` に診断メッセージを出力するようになった。`main.cpp` のデモは `speakAsync` を使うように変更した。 |
| 0.1.0 | 2026-08-10 | 初版：`TextToSpeech` クラス（`speak`、`speakAsync`、`stop`）、`main.cpp` の対話式テストプログラム。 |

バージョン履歴は上の表で手動管理しています — 意味のある変更があったらその
都度更新してください。

---

## 依存関係

- C++17 対応コンパイラ（GCC または Clang）と **CMake ≥ 3.16**
- **espeak-ng** — 音声合成エンジン
- **alsa-utils** — 生成した音声を再生する `aplay` を提供

```bash
sudo apt install espeak-ng alsa-utils
```

どちらもよくあるパッケージなので、すでにインストール済みかもしれません —
以下で確認できます：

```bash
which espeak-ng aplay
```

開発用ヘッダーやライブラリは不要です。このクラスは `libespeak-ng` に直接リ
ンクするのではなく、コマンドラインツールを呼び出す方式なので、`-dev` パッ
ケージは必要ありません。

---

## 対応プラットフォーム

これは設計上 Linux 専用です — `tts.cpp` は POSIX の `fork()`/`exec()`/
`waitpid()`/`signal()` を直接使い、再生には(ALSA の一部である)`aplay` を呼
び出します。`espeak-ng` と `alsa-utils` がインストールされていれば、次の環
境ではそのまま動く可能性が高いです:

- **Debian / Ubuntu** 系(Linux Mint、Pop!_OS、Raspberry Pi OS、elementary
  OS など)— `apt install espeak-ng alsa-utils`
- **Fedora / RHEL / CentOS Stream / Rocky / AlmaLinux** — `dnf install
  espeak-ng alsa-utils`
- **Arch Linux / Manjaro** — `pacman -S espeak-ng alsa-utils`
- **openSUSE** — `zypper install espeak-ng alsa-utils`

動く可能性はあるが、注意が必要:

- **WSL2**(Windows Subsystem for Linux)— カーネル自体は本物の Linux なの
  で `fork`/`exec` は普通に動きますが、`aplay` が実際にスピーカーまで届く
  かどうかは WSLg(Windows 11)や、手動で設定した PulseAudio ブリッジ
  (古い WSL2 環境の場合)次第です。
- **Linux ホスト上の Docker コンテナ** — プロセス周りの扱いは問題ありませ
  んが、音声を再生するにはコンテナがホストのサウンドデバイスにアクセスで
  きる必要があり(例:`--device /dev/snd`)、デフォルトではそうなっていま
  せん。

このままでは対応していない:

- **macOS** — `aplay`/ALSA がありません。`speak()` は(異常終了するのでは
  なく)下記の `stderr` 診断メッセージつきできれいに失敗しますが、
  `playback()` 内で `afplay`(または同等のもの)に差し替えない限り音は出
  ません。
- **Windows(ネイティブ)** — そもそもコンパイルできません。`<unistd.h>`、
  `<sys/wait.h>`、`<signal.h>` は WSL のような POSIX 層の外では利用できま
  せん。

---

## ビルド

```bash
cd build
./cmak.sh   # cmake -S ../source -B ../build .
./m         # make -j 8
```

これにより `build/` に `tts_demo` 実行ファイルが生成されます。

---

## テストプログラムの実行

```bash
./build/tts_demo
```

対話式のループになっています。1行入力して Enter を押すと読み上げられま
す。`bye`、`exit`、`quit` のいずれかを入力すると終了します。

---

## 自分のプログラムで `TextToSpeech` を使う

1. `source/tts.hpp` と `source/tts.cpp` を自分のプロジェクトにコピー（また
   はシンボリックリンク）するか、このディレクトリを CMake のサブディレク
   トリ／静的ライブラリ依存として追加してください。
2. `pthread` にリンクしてください（`std::thread` に必要）— `source/
   CMakeLists.txt` の `tts` ターゲットを使えば自動的に処理されます。

```cpp
#include "tts.hpp"

int main() {
    TextToSpeech tts;                 // デフォルト：音声 "en-us"、170 wpm
    tts.speak("Hello there.");        // 再生が終わるまでブロックする

    tts.speakAsync("A longer line."); // バックグラウンドスレッドで実行
    // ... 他の処理を行う ...
    tts.stop();                       // まだ話していれば中断する

    tts.setVoice("en-gb");
    tts.setSpeed(150);
}
```

### API

| メソッド | 動作 |
|--------|----------|
| `speak(text)` | `text` を直接合成・再生し、再生が終わるか `stop()` が呼ばれるまでブロックする。失敗時は `false` を返す。キューは経由しない。 |
| `speakAsync(text)` | `text` をバックグラウンドのワーカースレッドにキューイングし、即座に戻る。その時点で何も話していなければすぐに再生を開始し、そうでなければ、すでにキューに入っているものがすべて終わってから `text` が再生される。進行中の発話を中断することはない — そのためには `stop()` を使うこと。 |
| `stop()` | `speakAsync()` でキューに入れたものをすべてクリアし、現在進行中の発話（合成中でも再生中でも）を中断する。何も再生しておらずキューもすでに空であれば何もしない。 |
| `isSpeaking()` | 現在音声が再生中かどうかを返す。 |
| `setVoice(voice)` | `espeak-ng` の音声を設定する（例：`"en-us"`、`"en-gb"`）。次回の `speak()` から有効になる。 |
| `setSpeed(wpm)` | 発話速度を1分あたりの単語数で設定する。次回の `speak()` から有効になる。 |

---

## 仕組み

`speak()` を1回呼ぶたびに、次のことが起こります：

1. `espeak-ng` を `fork`/`exec` し、テキストを標準入力へのパイプ経由で渡し
   （`argv` でもシェル文字列でもないため、コマンドインジェクションのリス
   クはない）、一時パスへ WAV ファイルを書き出すよう指示する。
2. ステップ1の実行中に `stop()` が呼ばれたかどうかを確認する。呼ばれてい
   た場合、その WAV は破棄され、その発話は一度も再生されることなく取り消
   される。
3. そうでなければ、その WAV ファイルに対して `aplay` を `fork`/`exec` し、
   その PID を追跡する。
4. `stop()` はその PID に `SIGTERM` を送り、待機中の呼び出しのブロックを
   解除する。
5. 一時的な WAV ファイルは、どちらの場合でもその後削除される。

`speakAsync()` は `speak()` を直接呼ぶわけではありません — テキストを内部
のキューに入れ、（コンストラクタで一度だけ作られる）常駐のワーカースレッ
ド1本を起こします。このスレッドはキューから1件ずつ取り出し、それを
`speak()` に渡して処理します。つまり：

- 何かをすでに話している最中に `speakAsync()` を呼ぶと、現在の発話を打ち
  切るのではなく、新しいテキストがキューに追加される。
- `stop()` はキューをクリアするので（保留中のものは何も生き残らない）、
  上記の2段階チェックに従って、合成中でも再生中でも現在進行中のものを中
  断する。

`espeak-ng` や `aplay` が実行できない場合（未インストール、音声が不正な場
合など）、`fork`/`exec` の失敗は他のあらゆる失敗と同様に捕捉され —
`speak()` は `false` を返す — かつ `stderr` に診断メッセージ（例：`tts:
'espeak-ng' not found - is it installed?`）が出力されるため、失敗が無言の
ままになることはありません。これは例外を投げることも異常終了することもな
いので、戻り値を無視するホストプログラムは、クラッシュする代わりに単に音
声が出ないだけになります。

---

## ソースの構成

```
source/
├── tts.hpp          TextToSpeech クラスの宣言。
├── tts.cpp          実装（espeak-ng + aplay の fork/exec）。
├── main.cpp         対話式のテストプログラム。
└── CMakeLists.txt   ビルド定義（tts ライブラリ + tts_demo 実行ファイル）。

build/
├── cmak.sh          ショートカット: cmake -S ../source -B ../build .
└── m                ショートカット: make -j 8
```

---

## 注意点・制限事項

- `speak()` を1回呼ぶたびに、短命なプロセスを2つ（`espeak-ng`、`aplay`）
  起動します。これはシンプルで信頼性がありますが、レイテンシが最小という
  わけではありません。このオーバーヘッドが問題になった場合、次の一手は
  外部プロセスを呼び出す代わりに `libespeak-ng` をプロセス内に直接リンク
  することです（実行時の `.so` はすでにインストール済みで、足りないのは
  `-dev` ヘッダーだけです）。
- `espeak-ng` の音声はロボットっぽく聞こえますが、完全にオフラインで動作
  します。もっと自然な声が後で欲しくなった場合、`pico2wave` や
  `festival` がプロセスレベルでそのまま置き換えられる選択肢です（同じ
  fork/exec のアプローチで、バイナリだけが異なります）。

---

## ライセンス

GNU General Public License v3.0 - [LICENSE](LICENSE) を参照。
