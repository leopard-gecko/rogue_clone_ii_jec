# Rogue Clone II JEC

**Rogue Clone II JEC 001**

Rogueは、1980年頃に誕生した、文字や記号で描かれた迷宮を探索するコンピューターRPGです。怪物と戦い、さまざまな道具を使いながら、迷宮の奥に隠された「イェンダーの魔除け」を探します。

Rogue Clone II JECは、Tim Stoehr氏によるRogue 5.3のクローン（Version II）をもとに、現代のmacOS・Linux・Windowsに対応し、日本語と英語を切り替えられるようにした移植版です。原典のゲームシステムと操作体系を基本的に維持しています。

- オプション設定画面や `o` コマンドがない。
- すべての部屋は入ると明るくなり、出ると暗くなる（盲目時を除く）。
- 水薬・巻き物は使用すると識別され、識別の巻き物は1種類。
- 墓標の代わりに骸骨を表示する。
- 80列×24行の文字画面。ゲーム中に `E` で日英切替が可能。

## ビルド（macOS・Linux）

macOSではCommand Line Tools（未導入の場合は `xcode-select --install`）と標準ncursesを使用します。
Debian・Ubuntu系Linuxでは、開発環境を導入します。

```sh
sudo apt install build-essential libncurses-dev pkg-config
```

ソースを展開したディレクトリで、以下を実行します。

```sh
make
./rogue
```

実行ファイル名を `rogueclone2` にする場合：

```sh
make PROG=rogueclone2
./rogueclone2
```

`PROGRAM=rogueclone2` も使用できます。`make japanese` / `make english` は既定言語を指定するビルドです。`make original` は英語が既定で、ゲームルールは通常ビルドと同じです。

インストール先などを設定する場合：

```sh
./configure --program=rogueclone2 --prefix=/usr/local
make
make install
```

`make uninstall` でインストールしたプログラム・マニュアル・README・ライセンスを削除できます。ユーザーのゲームデータは削除しません。必要な権限を持つインストール先を指定してください。

## 起動・操作

端末は80列×24行以上に設定してください。以下は既定の `rogue` の例です。

| コマンド | 意味 |
|---|---|
| `./rogue` | 新規ゲーム |
| `./rogue rogue.save` | 保存したゲームの再開 |
| `./rogue -s` | スコア表示 |

`h j k l y u b n` で移動、大文字で連続移動、Ctrlとの組み合わせで怪物などに近づくまで移動します。`f` は危なくなるまで戦う、`F` はどちらかが倒れるまで戦う、`i` は持ちもの、`S` はセーブ、`Q` は終了、`X` は画面ダンプ、`v` はバージョン情報です。操作の詳細は `man rogue`（インストール後）や同梱の `rogue.6` も参照してください。

## 【運命の洞窟】への案内書

ゲームの遊び方、画面の見方、コマンド、戦闘、アイテム、オプションなどについては、[Rogue Clone II用の「【運命の洞窟】への案内書」](https://leopard-gecko.github.io/jrogue/guide.html?version=clone2)をご覧ください。Clone IIに対応した案内書は公開サイトで提供しています。

同梱の `rogue_bsd.doc` は原典の参考資料であり、Clone IIとは異なる操作・仕様も含まれます。

## 言語・ROGUEOPTS

起動時はOSのロケールに応じて自動選択します。環境変数 `ROGUEOPTS` で指定できます。

```sh
ROGUEOPTS='language=ja,name=ローグ,fruit=りんご🍎' ./rogue
ROGUEOPTS='language=en' ./rogue
```

ゲーム中は `E`（Shift-E）を押し、`j`（日本語）・`e`（英語）・Esc（取消）を選びます。ターンは消費しません。既定の果物は「ネバネバかび」／`slime-mold` に連動し、独自の果物名は維持されます。設定はカンマで区切ります。

| 設定 | 内容 |
|---|---|
| `language=ja/en/auto` | 日本語・英語・自動判定 |
| `name=名前` | プレイヤー名（最大29 UTF-8バイト） |
| `fruit=果物` | 好きな果物（最大30 UTF-8バイト） |
| `file=ファイル名` | セーブファイル名（最大253 UTF-8バイト） |
| `nojump` | 連続移動の途中経過を表示 |
| `noaskquit` | 終了シグナル時の確認を省略 |
| `noskull` / `notomb` | 骸骨を表示しない |

`./configure --default-language=auto/ja/en` はいずれか一つを指定します。明示した `ROGUEOPTS` の言語指定が優先します。複合絵文字・国旗の表示は保証しません。

## セーブ・スコア

既定ではカレントディレクトリに `rogue.save`、`rogue.scores`、`rogue.esave`、`rogue.screen` を作成します。実行ファイル名を指定すると既定のファイル名も連動します。

`make FILEDIR=...` または `./configure --file-dir=...` で保存先を指定できます。`SAVEFILE` / `SCOREFILE` / `ERRORFILE` / `SCREENFILE`、`SAVEDIR` / `SCOREDIR` / `ERRORDIR` / `SCREENDIR` も指定可能です。指定ディレクトリは `make install` 時に作成され、通常のビルドでは作成されません。`SAVEFILE=` はセーブ名の既定値を空にします。

通常、再開に成功するとセーブファイルは削除されます。異なるOS・ABI間でのセーブ互換性は保証しません。スコアは同じファイルを日英表示できます。古いスコアの判別可能な死因も翻訳します。新版のスコアを旧版で表示すると内部識別子が見える場合があります。更新前にゲームデータをバックアップしてください。

## 配布用アーカイブ

- `make dist.src`：ソースアーカイブ（tar.gz）。ローカルのビルド生成物やゲームデータを含みません。
- Windowsのビルド方法は `README_Windows.txt`、配布方法は `make dist.win`（UCRT64）を参照してください。

## 原典・ライセンス

原典はTim Stoehr氏によるRogue Clone IIです。原典の告知文・マニュアル・ソースの配布条件を残しています。1986年の告知文は `announce.txt`、その日本語訳は `announce_ja.txt` を参照してください。非商用の配布条件を含むため、詳細は `LICENSE.txt` を参照してください。
