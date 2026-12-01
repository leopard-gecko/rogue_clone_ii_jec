# Rogue Clone II JEC — Windows ビルド用 README (001)

対象: Windows 10/11 (64-bit), MSYS2 UCRT64, Windows Terminal

## 1. ビルド

MSYS2 UCRT64 のシェルを開き、以下を実行してください。

```sh
pacman -Syu
pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pdcurses
```

MSYS2 自体の更新後に再起動を求められた場合は、UCRT64 を開き直してください。
ソースを展開したディレクトリで次を実行してください。

```sh
make
```

明示的に Windows 用 Makefile を指定する場合:

```sh
make -f Makefile.win
```

既定の実行ファイルは rogueclone2.exe です。VT バックエンド
(-lpdcurses_vt) のみを使用します。Windows 版に ./configure は不要です。
Unix 版とは別の .win.o と windows/filedefs.win.h を用いるため、
Unix 用の config.mk や filedefs.h を参照しません。

```sh
make clean
make PROG=rogueclone2
make japanese
make english
make original
```

PROGRAM= も PROG= と同様に使用できます。DEFAULT_LANGUAGE=0 は Windows の
ユーザーインターフェース言語から自動判定します。1 は日本語、2 は英語です。
make original は英語が初期設定で、ゲームルールは通常版と同じです。

## 2. 起動

Windows Terminal のシェルから起動する場合は、端末の表示領域を
80列×24行以上にしてください。エクスプローラー等から直接起動した場合は
VT の80列×24行へのサイズ変更要求を起動時とcurses初期化後に送ります。
端末側が要求を拒否する場合は手動で調整してください。シェルからの起動では
サイズ変更を行いません。

```sh
./rogueclone2.exe
```

UCRT64 で言語を指定する例:

```sh
ROGUEOPTS='language=ja,name=ローグ' ./rogueclone2.exe
ROGUEOPTS='language=en' ./rogueclone2.exe
```

E でゲーム中の言語選択を開始し、j/e/Esc で選択・取消を行います。
o コマンドやオプション画面はありません。通常のキー操作は従来と同じです。
Ctrl-Z による POSIX のジョブ制御は Windows では利用できません。

## 3. Windowsでの環境変数の設定

環境変数 ROGUEOPTS で起動時の設定を指定できます。
複数の設定項目はカンマで区切ります。

PowerShellで一時的に設定する場合：

```powershell
$env:ROGUEOPTS = 'language=ja,name=勇者,fruit=りんご'
.\rogueclone2.exe
```

コマンドプロンプトで一時的に設定する場合：

```cmd
set "ROGUEOPTS=language=ja,name=Hero,fruit=apple"
rogueclone2.exe
```

どちらも、そのシェルから起動したゲームに適用されます。
設定を解除する場合は、PowerShellでは Remove-Item Env:ROGUEOPTS、
コマンドプロンプトでは set "ROGUEOPTS=" を実行します。

ダブルクリック起動にも適用する場合：

1. Win + R を押し、sysdm.cpl と入力してEnterを押します。
2. ［詳細設定］→［環境変数］を開きます。
3. ［ユーザー環境変数］で［新規］（設定済みなら［編集］）を選びます。
4. 変数名に ROGUEOPTS、変数値に設定内容を入力します。
   例：language=ja,name=勇者,fruit=りんご
   変数値に引用符や set などのコマンドは入力しません。
5. ［OK］で確定し、ゲームと既存の端末を開き直します。
   反映されない場合はWindowsにサインインし直してください。

設定を解除する場合は、同じ画面で ROGUEOPTS を削除します。

設定項目：

| 設定項目 | 内容 |
| --- | --- |
| `language=ja` | 日本語表示 |
| `language=en` | 英語表示 |
| `language=auto` | OSの言語に応じて自動選択 |
| `name=名前` | プレイヤー名（最大29 UTF-8バイト） |
| `fruit=果物` | 好きな果物（最大30 UTF-8バイト） |
| `file=ファイル名` | セーブ時の既定ファイル名（最大253 UTF-8バイト） |
| `nojump` | 連続移動の途中経過を表示 |
| `noaskquit` | 終了シグナル時の確認を省略 |
| `noskull / notomb` | 骸骨を表示しない（どちらも同じ設定） |

file= はセーブ時の既定名の指定であり、起動時の自動再開指定ではありません。
既定の果物名は表示言語に連動します。独自の果物名は維持されます。
ゲーム中の言語変更には E コマンドを使用してください。

## 4. 保存ファイル

既定ではカレントディレクトリを使用します。

```text
rogueclone2.save
rogueclone2.scores
rogueclone2.esave
rogueclone2.screen
```

PROG/PROGRAM、FILEDIR、SAVEFILE、SCOREFILE、ERRORFILE、SCREENFILE、
SAVEDIR、SCOREDIR、ERRORDIR、SCREENDIR も指定できます。
Windows の絶対パスは C:/Users/... の形式を推奨します。
例（指定ディレクトリはあらかじめ作成してください）：

```sh
make PROG=rogueclone2 FILEDIR='C:/Rogue Data'
```

実行時の ~ は USERPROFILE に展開します。保存先の長さ制限は従来と同じです。
日本語の環境変数、コマンドライン引数、ファイル名は Win32 の Unicode API
で扱います。通常の再開に成功するとセーブファイルを削除します。
ログイン名は従来の 29 UTF-8 バイト制限が残ります。

## 5. Windows 固有の処理

通常の描画時にカーソルを一時的に隠し、描画後と終了時には端末の
既定のカーソル形状を要求します。端末プロファイルに依存するため、
任意の起動前カーソル形状を厳密に復元するものではありません。
日本語入力・単独の絵文字入力は、文字列入力時の UTF-16 イベント処理と
VT への UTF-8 描画補正を利用します。国旗・複合絵文字は対象外です。
スコア画面ではスペース入力待ちを行います。骸骨画面の -more-/--続く-- の
表示位置は原典の方式を維持しています。連続戦闘時の死亡でも入力待ちを行います。
X コマンドの画面ダンプは PDCurses の文字セルを UTF-8 に変換します。
通常のコマンド待ちではウィザードの Ctrl-C を維持し、連続移動・戦闘等
ではターン境界でコンソール入力の Ctrl-C を調べます。先に他の入力が
キューにある場合や非コンソール端末では中断できない場合があります。
Ctrl-Break はコンソール制御イベントとして受け取れた場合に、次の
安全な処理位置で .esave を作成します。端末閉鎖・ログオフ・シャットダウン
に伴う強制終了からの保存は保証しません。

## 6. 配布用ZIP

```sh
pacman -S --needed zip mingw-w64-ucrt-x86_64-binutils
make dist.win
```

rogue_clone-ii.jec.001_win.zip を生成します。展開先の「Rogue Clone II」には
rogueclone2.exe、README_ja.txt、README_en.txt、LICENSE.txt が入ります。
配布用READMEの原本は [日本語](windows/dist/README_ja.txt)・[英語](windows/dist/README_en.txt) をご覧ください。
ゲームデータ、個人用パス、開発用ファイルは収録しません。
通常の実行ファイル1本で日本語・英語を選択できます。

## 7. 対象端末

ConsoleHost専用の処理は追加していません。実行時の主要対象はWindows Terminalです。
端末の設定・フォントによって表示が異なる場合があります。

## 8. 【運命の洞窟】への案内書

ゲームの遊び方、画面の見方、コマンド、戦闘、アイテム、オプションなどは、
公開サイトのRogue Clone II用「【運命の洞窟】への案内書」をご覧ください。

<https://leopard-gecko.github.io/jrogue/guide.html?version=clone2>
