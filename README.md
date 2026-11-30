# Efz DirectInput Conversion

**EFZ向けDirectInput入力形式変換MOD**

A user-mode DirectInput conversion mod for Eternal Fighter Zero (EFZ), initially targeting the HORI Real Arcade Pro.VX (RAP VX).

> **開発状況：開発準備段階**
> 現時点では実装・ビルド・実機検証を行っていません。以下は開発目標であり、動作保証ではありません。

## 概要

旧式の入力処理を使用するEFZで、RAP VXをWindows標準ドライバのまま利用できるようにすることを目的とした非公式MODです。

非公式カーネルドライバへの依存をなくし、ゲーム側で物理入力の形式差を吸収することで、Windowsのドライバ署名やセキュリティ設定を変更せずに使用できる構成を目指します。

## 開発目標

| 項目 | 目標 |
| --- | --- |
| 初期対応デバイス | HORI Real Arcade Pro.VX |
| 入力変換 | DirectInputを優先し、実機調査に基づいて決定 |
| MODロード | EfzModManagerとの共存 |
| ネット対戦 | EfzRevivalの既存仕様を維持し、対戦相手への導入を不要とする |
| 入力遅延 | 追加フレーム待機なし・既存入力取得周期を維持 |
| ドライバ | Windows標準ドライバのみ |
| セキュリティ | Secure Boot・HVCI・ドライバ署名設定を変更しない |
| 実行方式 | EFZプロセス内のユーザーモードMOD |

## 想定する入力経路

```text
RAP VX
  -> Windows標準ドライバ
  -> DirectInput
  -> EfzDirectInputConversion
  -> EFZ既存入力処理
  -> EfzRevival既存同期処理
```

POVからXY軸への変換は第一候補です。実際の入力API、デバイス出力、MODロード順序を確認した上で実装方式を決定します。

## 開発状況

- [ ] RAP VXとEFZの入力経路調査
- [ ] EfzModManager・EfzRevivalとの互換性調査
- [ ] 入力変換MODの実装とReleaseビルド
- [ ] 実機入力・遅延検証
- [ ] 片側導入を含むネット対戦・リプレイ互換性検証
- [ ] 配布パッケージと導入手順の整備

詳細な開発要件は [docs/REQUIREMENTS.md](docs/REQUIREMENTS.md) を参照してください。

## 関連プロジェクト

- [EfzModManager](https://github.com/fishshapedfish/EfzModManager) — MODロード機構の調査対象
- [EfzExtendedPractice](https://github.com/Aquat1c/EfzExtendedPractice) — 既存MODと共存する実装の参考
- EfzRevival — ネット対戦互換性の検証対象

本プロジェクトはEternal Fighter Zeroおよび各関連ツールの非公式な独立プロジェクトです。

## ライセンス

未決定です。第三者のコードやゲーム本体は、各権利者のライセンスに従います。
