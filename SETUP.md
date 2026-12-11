# Danmaku 開発環境セットアップ

全員が同じ環境で作業するための手順です。

## 1. 必要環境

- **Unreal Engine 5.6.1**（`Danmaku.uproject` の `EngineAssociation` は `5.6`）
- **Visual Studio 2022**（C++ ワークロード）
- **Git / SourceTree**
- Windows 10/11

> エンジンバージョンは 5.6 系で固定です。別バージョンで開くとモジュールの再ビルドが必要になります。

## 2. 初回セットアップ

```powershell
git clone https://github.com/Rsyatiku/danmaku2.git
cd danmaku2
```

### プロジェクトファイル生成（.sln は共有しない）

```powershell
& "C:\Program Files\Epic Games\UE_5.6\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe" `
  -projectfiles -project="C:\path\to\danmaku2\Danmaku.uproject" -game -rocket -progress
```

### ビルド

```powershell
& "C:\Program Files\Epic Games\UE_5.6\Engine\Build\BatchFiles\Build.bat" `
  DanmakuEditor Win64 Development `
  "-Project=C:\path\to\danmaku2\Danmaku.uproject" -WaitMutex
```

### 起動

`Danmaku.uproject` を開きます。

## 3. MSVC バージョンの注意（重要）

UE 5.6 は **MSVC 14.38.33130** を推奨しており、**14.39.33519 は禁止**されています。

- 推奨: Visual Studio Installer で
  「MSVC v143 - VS 2022 C++ x64/x86 build tools (v14.38-17.8)」を追加
- 一時回避（自己責任・バックアップ必須）:
  `Engine/Config/Windows/Windows_SDK.json` の `BannedVisualCppVersions` を空にする
- **ビルド時は Unreal Editor を終了**してください（Live Coding が有効だと新規モジュールはビルドできません）

## 4. Git / SourceTree 設定

GitHub はパスワード認証できません。**PAT（Personal Access Token）** か **SSH** を使います。

- SourceTree → `Tools > Options > Authentication` で GitHub に PAT を設定
- Git Credential Manager を使う場合:

```powershell
git config --global credential.helper manager
```

- 長いパス対応（Unreal はパスが長くなりがち）:

```powershell
git config --global core.longpaths true
```

- 改行コードは `.gitattributes` で管理。このリポジトリでは:

```powershell
git config core.autocrlf false
```

## 5. ブランチ運用

- `main` が共有ブランチ
- 作業前に必ず **Fetch → Pull**
- 大きめの変更は機能ブランチ（例: `feature/boss-attack`）
- Push 前に Pull して競合を解消

## 6. バイナリ資産の競合（重要）

`.umap` / `.uasset` は Git でマージできません。

- 同じマップ/アセットを複数人で同時に編集しない
- 競合したら、どちらか一方を採用し、もう一方の変更をエディタで再適用
- マップは Sublevel / World Partition に分けると競合を減らせる

## 7. よくあるエラー

### 「The following modules are missing or built with a different engine version: Danmaku」

C++ モジュールが未ビルド、またはエンジンバージョン違いです。
`DanmakuEditor` をビルドしてから開いてください（エンジンは 5.6.1）。

### 「Danmaku could not be compiled」

- エディタを閉じる（Live Coding 停止）
- MSVC のバージョンを確認（上記）
- `Source/Danmaku/Danmaku.Build.cs` の include パスを確認

### Push で「Invalid username or token」

- PAT を再作成（scope: `repo`）
- Windows 資格情報マネージャーの `git:https://github.com` を更新
- または remote を SSH に変更

### `Main.umap` の競合

SourceTree が `Main_BASE_*` / `Main_LOCAL_*` / `Main_REMOTE_*` などを作成します。

1. 採用する方を `Content/Main.umap` にコピー
2. `git add Content/Main.umap`
3. マージを完了（`git commit`）
4. 採用しなかった側の変更をエディタで再適用

## 8. 現在の実装（参考）

- **Player**: WASD 移動 / Ctrl 低速 / Shift 高速 / Space ジャンプ、見下ろしカメラ
- **Boss**: 扇型・レーザー（5連射）・円形、重み付き抽選（30% / 40% / 30%）
- **HP**: プレイヤー HP と被弾後の無敵時間
- **主要アセット**:
  - `/Game/Danmaku/Blueprints/BP_FirstPersonCharacter`
  - `/Game/Danmaku/Blueprints/BP_DanmakuBoss`
  - `/Game/Danmaku/Blueprints/BP_DanmakuGameMode`
  - `/Game/Danmaku/Input/*`
- **マップ**: `/Game/Main`

## 9. 動作確認

1. エディタで `Main` を開く
2. Play（PIE）
3. ボスは `(800, 0, 150)` 付近
4. 攻撃が重み付きで切り替わることを確認
5. 移動・低速・高速・ジャンプ・カメラ追従を確認

## 10. 主要パス

| 種類 | パス |
|---|---|
| C++ | `Source/Danmaku/` |
| Content | `Content/Danmaku/` |
| 設定 | `Config/DefaultEngine.ini`, `Config/DefaultInput.ini`, `Config/DefaultRemoteControl.ini` |
| マップ | `Content/Main.umap` |
