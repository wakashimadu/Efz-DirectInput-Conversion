# EFZ DirectInput Conversion

**EFZ向けDirectInput入力形式変換MOD**

A user-mode DirectInput conversion mod for Eternal Fighter Zero (EFZ), initially targeting the HORI Real Arcade Pro.VX (RAP VX).

> **開発状況：ローカル導入済み・対戦互換性は検証中**
> x86 Release DLLをビルド済みです。RAP VX-SAの2種類のUSB IDに加え、公開資料で識別できるHORI Xbox 360向け機種を条件付きで対象にしています。機種別の確認状況は [HORI機種一覧](docs/HORI-COMPATIBILITY.md) を参照してください。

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
  -> EFZDirectInputConversion
  -> EFZ既存入力処理
  -> EfzRevival既存同期処理
```

対象機種でEFZの軸範囲設定が失敗する条件を補い、DirectInputの既存呼び出し内でPOVをXY軸へ変換します。導入・削除・ビルドは [利用手順](docs/USAGE.md) を参照してください。

## 開発状況

- [x] RAP VXとEFZの入力経路調査
- [ ] EfzModManager・EfzRevivalとの互換性調査
- [x] 入力変換MODの実装とReleaseビルド
- [ ] 実機入力・遅延検証
- [ ] 片側導入を含むネット対戦・リプレイ互換性検証
- [x] 配布パッケージと導入手順の整備

実機結果と未検証の項目は [検証結果](docs/VALIDATION.md) を参照してください。

詳細な開発要件は [docs/REQUIREMENTS.md](docs/REQUIREMENTS.md) を参照してください。

## 関連プロジェクト

- [EfzModManager](https://github.com/fishshapedfish/EfzModManager) — MODロード機構の調査対象
- [EfzExtendedPractice](https://github.com/Aquat1c/EfzExtendedPractice) — 既存MODと共存する実装の参考
- EfzRevival — ネット対戦互換性の検証対象

本プロジェクトはEternal Fighter Zeroおよび各関連ツールの非公式な独立プロジェクトです。

## ライセンス

未決定です。第三者のコードやゲーム本体は、各権利者のライセンスに従います。
