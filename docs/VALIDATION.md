# 検証結果

## 実機と起動

EFZ Memorial 4.02 x86、EfzModManager 1.1.0、EfzRevival 1.02h!!!、Microsoft標準ドライバ環境で確認した。

| 対象 | 確認したこと |
| --- | --- |
| RAP VX-SA 24C6:5501 | 先行版でDirectInput 7のPOV出力を採取し、EFZで8方向と中立を確認 |
| RAP VX-SA 1BAD:F502 | 更新版でEFZが8方向・中立・全10ボタンを取得。分離したローダー試験で無効時に失敗したX・Yの範囲設定が有効時に成功 |
| 通常の入力エラー | 上記ローダー試験でデータサイズ不正・デバイス未取得時のエラー値が有効・無効で一致 |
| 既存MODとの起動 | 入力変換、InGameNetplay、DisplayManager、EfzExtendedPractice、ImprovedReplayMenu、Akiko623Infoの同時ロードを確認 |
| 2026-12-04のローカル導入 | 実機確認済みDLLを通常使うEFZへ導入し、ファイルのハッシュ、タイトルへの起動、上記MODのロードを確認。導入先でのRAP操作は当該作業では未計測 |

採取値は [DirectInput比較](evidence/new-rap-ab-0.txt)、[MOD有効時](evidence/new-rap-ab-1.txt)、[EFZの取得値](evidence/new-rap-efz.txt) を参照。

## 入力処理の境界

MODはEFZが使用する32ビットのDirectInput 7デバイスを識別する。対象デバイスのX・Y範囲設定で軸不在が確認された場合に限り、既存の GetDeviceState の成功結果に含まれるPOVをXYに変換する。軸以外のデータと取得結果コードは既存APIから受け取った値を返す。入力取得はEFZの呼び出し駆動で、既存入力の取得回数を増やす再取得や、独自のフレーム待機は設けていない。

方向変換テストは8方向・中立・形式外の値を確認し、XY以外の領域が保持されることを比較する。隔離したローダーでの旧機種の GetDeviceState 計測では、14バッチずつの中央値が無効47.41 ns、有効48.35 nsだった。ドライバ呼び出しも含む計測値で、実戦の取得タイミングや物理操作から表示までの遅延は未計測。

## 残る確認

- 対戦相手がMOD未導入の場合のホストおよびクライアント、双方導入、ロールバック同期、リプレイ、観戦。
- USB再接続、別機種との併用、実戦中の取得間隔と入力遅延。
- [機種一覧](HORI-COMPATIBILITY.md)に記載した残り12のUSB IDの実機動作。

チュートリアルを有効化したEfzExtendedPracticeはローカルの検証環境に同居していた別MOD。入力変換に必要なファイルと操作は[利用手順](USAGE.md)を参照。
