# RL Auto Deafen PoC

Rocket League の試合検知と Discord の Deafen 制御を独立して検証する Windows / C++20 PoC。2026-11-28 にコア機能の実現可能性検証を完了。製品版の技術選定とは独立した検証です。

## 検証結果

| 方式 | 結果 |
|---|---|
| Rocket League Stats API | 試合開始・終了・途中退出・延長戦・リプレイを検知可能 |
| Discord SendInput | スキャンコードとカスタムキーバインドで動作 |
| Discord UI Automation | 状態取得・変更可能。ただし変更時にフォーカスを奪う |
| Discord RPC | 開発者環境で状態取得・明示 ON/OFF・フォーカス維持に成功。公開条件は未解決 |

MVP の対象は通常ランク 1v1 / 2v2 / 3v3 のみ。統合アプリは未実装。

- [検証結果・未解決事項](docs/verification.md)
- [技術検証の背景・方式比較・設計判断](docs/technical-context.md)

## Requirements

Windows, Visual Studio 2022 (Desktop development with C++), CMake, Git, vcpkg.

PowerShell:

```powershell
git clone https://github.com/nkoji21/rl-auto-deafen-poc.git
cd rl-auto-deafen-poc
git clone https://github.com/microsoft/vcpkg.git "$HOME/vcpkg"
& "$HOME/vcpkg/bootstrap-vcpkg.bat"
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DCMAKE_TOOLCHAIN_FILE=$HOME/vcpkg/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
```

既存の vcpkg がある場合は clone を省略し、パスを調整する。

## Rocket League

[公式 Stats API](https://www.rocketleague.com/developer/stats-api) の設定を確認し、WebPort=49124、PacketSendRate=1 でゲームを起動する。

```powershell
.\build\Release\rocketleague-poc.exe 49124
```

生イベントを標準出力へ表示する。Ctrl+C で終了。自動再接続・イベント解析は未実装。

## Discord: SendInput

Discord の設定 > キーバインドで Toggle Deafen に Ctrl+Shift+F10 を割り当てる。通話に参加して実行し、5秒以内にゲームへ切り替える。

```powershell
.\build\Release\discord-poc.exe --toggle --scan
```

再実行で状態を反転する。既に Deafen 中なら解除されるため注意。入力送信成功は Discord の状態変更を保証しない。

## Discord: UI Automation

```powershell
.\build\Release\discord-uia-poc.exe --status
.\build\Release\discord-uia-poc.exe --deafen
.\build\Release\discord-uia-poc.exe --undeafen
```

英語の Deafen ボタンを対象とする。状態変更時はゲームのフォーカスを奪う可能性がある。

## Discord: RPC

検証用 Discord Developer Portal Application と Client Secret が必要。Secret はローカルの環境変数に設定し、共有・コミットしない。

```powershell
$env:DISCORD_CLIENT_SECRET = [System.Net.NetworkCredential]::new("", (Read-Host "Discord Client Secret" -AsSecureString)).Password.Trim()
.\build\Release\discord-rpc-poc.exe --status
.\build\Release\discord-rpc-poc.exe --deafen
.\build\Release\discord-rpc-poc.exe --undeafen
Remove-Item Env:DISCORD_CLIENT_SECRET
```

PoC は検証用 Application ID を使用し、実行ごとに OAuth 認証する。一般公開向けの認証・配布設計ではない。

## Scope

GUI、統合処理、常駐運用、製品版の配布は対象外。生ログにはプレイヤー名・ID が含まれるため公開しない。
