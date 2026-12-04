# 導入・削除と実機検証

## 動作を確認した組み合わせ

EFZ Memorial 4.02（32ビット）、EfzModManager 1.1.0、EfzRevival 1.02h!!! 付属の DDRAW.dll、Microsoft 標準ドライバで接続した RAP VX-SA（24C6:5501、1BAD:F502）。実機結果は[検証結果](VALIDATION.md)を参照してください。

## 導入

1. EFZを終了し、まずゲームフォルダーの複製を用意する。複製の EfzModManager.ini を別名でバックアップする。
2. 配布ZIPを別の場所に展開し、その中の mods/EFZDirectInputConversion フォルダーを、複製したEFZの mods の下へコピーする。配置先は mods/EFZDirectInputConversion/EFZDirectInputConversion.dll。
3. 既存の EfzModManager.ini の [Mods] セクションの直下に、次の1行を追加する。同じキーがあれば1行にまとめ、ファイルの文字コードと既存項目の順序を保つ。

   ```ini
   EFZDirectInputConversion=1
   ```

4. RAP VXを接続し、普段の方法でEFZを起動する。今回ゲーム内で確認した起動経路は、InGameNetplayが有効な状態での EFZ.EXE の起動。ゲームのウィンドウを選択し、タイトルの上下と練習画面の入力を確認する。

設定は既存ModManagerの有効フラグのみ。既存の dinput.dll、Dinput8.dll、DDRAW.dll、EfzRevival.dll はそのまま使う。開発者向けの診断プログラムはプレイに不要。

## 無効化・削除

ゲームを終了し、上記の値を 0 にして再起動すると無効になる。削除時はゲームを終了し、この1行と追加した mods/EFZDirectInputConversion フォルダーを削除する。バックアップ以後にほかの設定を変更した場合はこの1行だけを戻す。

## ソースからのビルド

MSVCのC++デスクトップ開発環境（x86）、Windows SDK、CMakeを用意する。実測環境は VS 2026 Build Tools、MSVC 19.51、Windows SDK 10.0.26100、CMake 4.4.3。初回構成時にCMakeがMicrosoft Detours 4.0.1のソースを取得し、固定SHA-256を検査する。ライセンスを docs/Microsoft-Detours-LICENSE.md に収録した。

PowerShellでソースフォルダーを開いて実行する。

```powershell
.\build.ps1
```

成功すると build/Release/EFZDirectInputConversion.dll ができ、方向変換テストが完了する。CMakeでVisual Studioの世代を明示する場合はスクリプトの -Generator 引数を使う。Release DLLの通常インポートは KERNEL32.dll。C++ランタイムとDetoursは静的リンク。

## A/Bと対戦互換性の確認

| 試験 | 手順と記録する内容 |
| --- | --- |
| A/Bの準備 | 同じEFZ・Revival・既存MOD・キー設定を複製し、候補MODの 0 / 1 だけを変えて毎回再起動する。ゲームが前面にあることを確認する。 |
| 入力 | 練習画面で8方向→中立、左右の切り返し、同時押し、普段使うコマンドを試す。攻撃の割り当てと実ボタン名を記録する。タイトルまたはキャラ選択でUSBを抜き差しして再度試す。 |
| 回帰 | 2Pキーボードと別のコントローラーで、候補無効時と同じ操作を行う。2台接続時は列挙順・プレイヤー割当も確認する。既存の練習メニューとリプレイメニューを操作する。 |
| 遅延 | 軸変換CPU時間、ゲーム内の取得回数・時刻、物理操作から表示までを別々に評価する。ゲーム内比較は同じ場面・同じフレーム数で実施し、ロールバックの有無を記録する。物理→表示は同じディスプレイ、撮影条件、ドライバで繰り返す。 |
| ネット対戦 | 同一バージョン同士で双方無効の基準を取り、ホストのみ、クライアントのみ、双方有効を順に試す。ゲームプレイを変えるほかのMODとディレイ設定は全試行で揃える。 |
| ロールバック | 通常回線と、合意したテスト回線で遅延・揺らぎが起きる条件を比較する。ロールバック中に方向を切り返し、同じラウンドの両画面・勝敗・入力表示を照合する。異常時は該当ラウンドと両端の条件を記録する。 |
| リプレイ・観戦 | 各構成で同じ対戦のリプレイを両端で保存する。MOD有効・無効の両環境で最後まで再生し、ラウンド結果と入力を比較する。別の観戦者が途中参加し、追いついた後の状態も比較する。 |
| 長時間 | ロビー復帰、再戦、観戦者の入退室を含む連戦を行い、試合数、継続時間、入力欠落、同期ずれ、フリーズ・終了の有無を両端で記録する。 |

## 練習中に攻撃とショートカットが同時に反応するとき

EfzExtendedPracticeのゲームパッド用ショートカットは、EFZの攻撃ボタンとは別の設定です。今回の環境ではRAPのBとYが、EFZの弱・強攻撃と、マクロのスロット切り替え・再生に重複していました。LTとBACKにはステート読み込み・保存、LBにはマクロ録画が割り当てられていました。

練習中にこれらをキーボードで使う場合は、ゲームを閉じて複製側の mods/efz_training_mode/efz_training_config.ini をバックアップし、[Hotkeys] の既存5項目を次の値に変更して起動し直してください。

```ini
gpMacroRecordButton=-1
gpMacroPlayButton=-1
gpMacroSlotButton=-1
gpSavestateSaveButton=-1
gpSavestateLoadButton=-1
```

今回の設定では、ステート保存・読み込みはG・B、マクロ録画・再生・スロット切り替えはI・O・Kです。RAPのSTARTで練習メニューを開けます。
