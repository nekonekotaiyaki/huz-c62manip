# huz-c62manip

[English](./README.md)

Application manipulator for Huz on HuC62 chipset Emulation System

エミュレータ（`huz`）の設定と起動をする、画面付きのアプリです。環境変数や設定ファイルを触らずに、遊んだり、開発したりできます。

ファンが作っている、非公式のプロジェクトです。元のハードウェアとソフトウェアの権利を持つ会社とは関係がなく、承認も支援も受けていません。会社名と製品名は、それぞれの持ち主のものです。元の ROM、SDK のバイナリ、マニュアルは、入っていません。

## リポジトリの一覧
| リポジトリ | 中身 | ライセンス |
|---|---|---|
| [huz-c62emu](https://github.com/nekonekotaiyaki/huz-c62emu) | エミュレータ `huz` | GPLv3 以降 |
| **huz-c62manip** | 設定と起動をする、画面付きのアプリ | GPLv3 以降 |
| [huz-c62env](https://github.com/nekonekotaiyaki/huz-c62env) | ROM、設定のひな形、全部を集める `make_huz.sh` | GPLv3 以降 |
| [huz-c62dev](https://github.com/nekonekotaiyaki/huz-c62dev) | 開発ツール（コンパイラー、アセンブラー、リンカー、デバッガー） | GPLv3 以降 |
| [huz-c62sdk](https://github.com/nekonekotaiyaki/huz-c62sdk) | ゲームに入れるライブラリ、ヘッダー、見本のゲーム | zlib |
| [huz-c62tool](https://github.com/nekonekotaiyaki/huz-c62tool) | 画像、音声、動画の変換と、CD のイメージ作り | GPLv3 以降 |

遊ぶときも、ゲームを作るときも、[huz-c62env](https://github.com/nekonekotaiyaki/huz-c62env) から始めてください。`make_huz.sh` が、各リポジトリでできたものを集めて、そのまま使える `huz/` フォルダーを作ります。

## できること
- **遊ぶ:** `bios.bin` で起動します。メニューが出ます
- **開発:** `rom.bin` で起動して、デバッガ（`huzdb`）を待ちます
- **開発用のコマンド画面:** `huz/bin` に PATH を通した、コマンドプロンプトを開きます
- **CD:** `.cde` ファイルを一覧に登録して、選びます。ウィンドウへのドロップでも追加できます
- **ディスクの入れ替え:** 動かしたままで、CD を入れ替えたり、取り出したりできます。動いている間のドロップは、すぐに入れ替わります
- **リセット:** 「遊ぶ」で動いているものを、最初からやり直します
- **パッド:** 1P と 2P の、キーボードかコントローラーの割り当てを、実際に押して決めます
- **セーブデータ:**
  - カードを何枚でも作って、差し替えられます（1枚 128KB）
  - 内蔵と全部のカードの控えを取って、あとで戻せます。戻す前のものも、自動で控えに残ります
  - ゲームごとの一覧、コピー、削除は、`bios.bin` の「ファイルメンテナンス」でできます

## 使い方
`huz` フォルダー（`bin/`、`rom/`、`user/` があるところ）に `manip.exe` を置いて、起動します。
フォルダーは、huz-c62env の `tools/make_huz.sh` で作れます。

    manip                       # 実行ファイルのあるフォルダーを使う
    manip <huz フォルダー>      # 場所を指定する

## 設定ファイル
| ファイル | 内容 |
|---|---|
| `user/play.cfg` | 「遊ぶ」の設定（`huz` の設定ファイル） |
| `user/dev.cfg` | 「開発」の設定（同じ） |
| `user/manip.cfg` | CD の一覧 |
| `user/cards/` | 作ったカード。名前を変えたり、消したりするときは、ファイルをそのまま扱う |
| `user/backup/` | 控え。日時のフォルダーごと。要らなくなったら、フォルダーごと消してよい |
| `user/huz.log` | 「遊ぶ」で動かしたときの、`huz` の出力 |

`play.cfg` と `dev.cfg` は、CD とパッドとカードのところだけを書き換えます（ディスクの入れ替えに使う `control` がなければ、足します）。ほかの項目は、手で直したものがそのまま残ります。
コメントは、書き換えるときに消えます。

マウスとマルチタップは、画面では設定できません。設定ファイルに書いてあれば、そのまま使われます。

## Build
MSYS2 の UCRT64 のシェルで、gcc / cmake / ninja / SDL2 を用意します。

    pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-SDL2
    tools/rebuild.sh

`bin/manip.exe` ができます。フォントと絵は、実行ファイルに入っています。

## License
GNU General Public License v3.0 以降（GPL-3.0-or-later）。第3版か、それより後の版の、どちらかを選んで、その条件で使えます。無保証です。
全文は [`LICENSE`](./LICENSE) を参照してください。

使っているもののライセンスは、[`THIRD_PARTY_LICENSES.txt`](./THIRD_PARTY_LICENSES.txt) にあります。

(C)2026 Huz Project
