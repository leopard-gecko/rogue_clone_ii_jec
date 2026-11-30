Rogue Clone II JEC 001 — Windows版
=================================

Tim Stoehr氏によるRogue 5.3のクローン（Version II）をもとにした
日本語・英語対応の移植版です。原典のゲームルールを基本的に維持しています。

対象：Windows 10/11（64ビット）、Windows Terminal。
Windowsの既定の端末アプリケーションをWindows Terminalに設定してください。

1. 起動
-------
ZIPを展開し、「Rogue Clone II」内の rogueclone2.exe を実行します。
直接起動時は80列×24行へのリサイズを要求します。端末が拒否した場合は
手動で調整してください。シェルからの起動ではサイズを変更しません。

2. 主な操作
-----------
h j k l y u b n : 移動（大文字で連続移動）
f / F           : 連続戦闘
i               : 持ちものを見る
E               : 言語選択（j＝日本語、e＝英語、Esc＝取消）
S               : セーブして終了
Q               : ゲームを中止
X               : 画面をファイルへ保存
v               : バージョン情報

オプション画面（oコマンド）はありません。
死亡時の骸骨画面とスコア画面はスペースで進みます。

3. PowerShellでの起動例
-----------------------
    .\rogueclone2.exe
    .\rogueclone2.exe rogueclone2.save
    .\rogueclone2.exe -s

起動時の言語はWindowsのUI言語に基づいて自動選択します。

4. Windowsでの環境変数の設定
------------------------------
環境変数 ROGUEOPTS で起動時の設定を指定できます。
複数の設定項目はカンマで区切ります。

PowerShellで一時的に設定する場合：
    $env:ROGUEOPTS = 'language=ja,name=勇者,fruit=りんご'
    .\rogueclone2.exe

コマンドプロンプトで一時的に設定する場合：
    set "ROGUEOPTS=language=ja,name=Hero,fruit=apple"
    rogueclone2.exe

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
    language=ja       日本語表示
    language=en       英語表示
    language=auto     OSの言語に応じて自動選択
    name=名前         プレイヤー名（最大29 UTF-8バイト）
    fruit=果物        好きな果物（最大30 UTF-8バイト）
    file=ファイル名   セーブ時の既定ファイル名（最大253 UTF-8バイト）
    nojump            連続移動の途中経過を表示
    noaskquit         終了シグナル時の確認を省略
    noskull / notomb  骸骨を表示しない（どちらも同じ設定）

file= はセーブ時の既定名の指定であり、起動時の自動再開指定ではありません。
既定の果物名は表示言語に連動します。独自の果物名は維持されます。
ゲーム中の言語変更には E コマンドを使用してください。

5. 保存ファイル
---------------
既定では作業ディレクトリに以下のファイルを作成します。
    rogueclone2.save    セーブ
    rogueclone2.scores  スコア
    rogueclone2.esave   緊急セーブ
    rogueclone2.screen  画面ダンプ

通常の再開に成功するとセーブファイルは削除されます。
異なるOS間のセーブ互換性は保証しません。更新前にバックアップしてください。
スコアは同じファイルで日英表示できます。
日本語・単独の絵文字に対応しますが、国旗や複合絵文字は対象外です。

6. 【運命の洞窟】への案内書
------------------------------
ゲームの遊び方、画面の見方、コマンド、戦闘、アイテム、オプションなどは、
公開サイトのRogue Clone II用「【運命の洞窟】への案内書」をご覧ください。

https://leopard-gecko.github.io/jrogue/guide.html?version=clone2

原典：Tim Stoehr氏 / Rogue Clone II
配布条件は LICENSE.txt をご覧ください。
