# HORIアーケードスティックの対象機種

## 実機を接続して確認した機種

| USB VID:PID | 機種 | Windows標準ドライバでの確認 |
| --- | --- | --- |
| 24C6:5501 | Real Arcade Pro VX-SA | 旧DLLでDirectInput 7とEFZ実機確認。8方向と中立を記録 |
| 1BAD:F502 | Real Arcade Pro.VX SA | 現行DLLでDirectInput 7のMOD無効・有効を比較。X・Yの範囲設定は無効時に両方失敗、有効時に両方成功。EFZで8方向・中立・全10ボタンを記録 |

## DirectInputの条件が合う場合に変換する機種

次のUSB IDはLinuxのxpad実装にあるHORIのXbox 360向けアーケードスティックです。これらの個体は未接続です。

| USB VID:PID | 機種 |
| --- | --- |
| 0F0D:000A | DOA4 FightStick |
| 0F0D:000D | Fighting Stick EX2 |
| 0F0D:0016、1BAD:F504 | Real Arcade Pro.EX |
| 0F0D:001B | Real Arcade Pro VX |
| 1BAD:F503、24C6:5502 | Fighting Stick VX |
| 1BAD:F505 | Fighting Stick EX2B |
| 1BAD:F506 | Real Arcade Pro.EX Premium VLX |
| 24C6:5503 | Fighting Edge |
| 24C6:5506 | Soulcalibur V Stick |
| 24C6:550E | Real Arcade Pro V Kai 360 |

対象USB IDに加え、DirectInputで軸0・POV 1・ボタン1～32と認識され、EFZのDIJOYSTATEが設定され、X・Yの範囲設定が両方とも「オブジェクトが存在しない」を返した場合にPOVをXYへ変換します。ボタンはドライバの値を使用します。DirectInput 7で列挙されない機種や、別の不足がある機種は、機種別の実測と追加方式の判断が必要です。ファイティングスティックαのようにメーカーがPCではXInput専用と案内するモデルもあります。

- [Linux xpadの機種表](https://github.com/torvalds/linux/blob/bfe8eb3b85c571f7e94e1039f59b462505b8e0fc/drivers/input/joystick/xpad.c)
- [HORI ファイティングスティックαのPC仕様](https://hori.jp/products/p5/fs_alpha/)
