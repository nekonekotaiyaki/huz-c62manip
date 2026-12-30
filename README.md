# huz-c62manip

Application manipulator for Huz on HuC62 chipset Emulation System

エミュレータ（`huz`）の設定と起動をする、画面付きのアプリです。環境変数や設定ファイルを触らずに、遊んだり、開発したりできます。

## できること
- **遊ぶ:** `bios.bin` で起動します。メニューが出ます
- **開発:** `rom.bin` で起動して、デバッガ（`huzdb`）を待ちます
- **開発用のコマンド画面:** `huz/bin` に PATH を通した、コマンドプロンプトを開きます
- **CD:** `.cde` ファイルを一覧に登録して、選びます。ウィンドウへのドロップでも追加できます
- **ディスクの入れ替え:** 動かしたままで、CD を入れ替えたり、取り出したりできます。動いている間のドロップは、すぐに入れ替わります
- **リセット:** 「遊ぶ」で動いているものを、最初からやり直します
- **パッド:** 1P と 2P の、キーボードかコントローラーの割り当てを、実際に押して決めます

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
| `user/huz.log` | 「遊ぶ」で動かしたときの、`huz` の出力 |

`play.cfg` と `dev.cfg` は、CD とパッドのところだけを書き換えます（ディスクの入れ替えに使う `control` がなければ、足します）。ほかの項目は、手で直したものがそのまま残ります。
コメントは、書き換えるときに消えます。

マウスとマルチタップは、画面では設定できません。設定ファイルに書いてあれば、そのまま使われます。

## Build
MSYS2 の UCRT64 のシェルで、gcc / cmake / ninja / SDL2 を用意します。

    pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-SDL2
    tools/rebuild.sh

`bin/manip.exe` ができます。フォントと絵は、実行ファイルに入っています。

## 予定
1. セーブデータ（バックアップメモリ）のファイルの管理

## License
GPLv3。全文は [`LICENSE`](./LICENSE) を参照してください。

使っているもののライセンスは、[`THIRD_PARTY_LICENSES.txt`](./THIRD_PARTY_LICENSES.txt) にあります。

(C)2026 Huz Project
