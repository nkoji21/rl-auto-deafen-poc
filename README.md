# RL Auto Deafen PoC

Rocket League の試合検知と Discord のスピーカーミュート操作を独立して検証する C++20 PoC。製品版の言語選定とは独立した検証です。

## Requirements

Windows, Visual Studio 2022 (Desktop development with C++), CMake, Git, vcpkg.

PowerShell で実行:

```powershell
git clone https://github.com/nkoji21/rl-auto-deafen-poc.git
cd rl-auto-deafen-poc
git clone https://github.com/microsoft/vcpkg.git "$HOME/vcpkg"
& "$HOME/vcpkg/bootstrap-vcpkg.bat"
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DCMAKE_TOOLCHAIN_FILE=$HOME/vcpkg/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
```

既存の vcpkg がある場合は clone を省略し、パスを調整する。

## PoC 1: Rocket League

公式 Stats API の設定を確認し、WebSocket ポートを有効にしてゲームを起動する。
参考: https://www.rocketleague.com/developer/stats-api

```powershell
.\build\Release\rocketleague-poc.exe 49124
```

ポートは設定に合わせる。生のイベントを標準出力へ表示する。接続失敗時は終了する。自動再接続・イベント解析は未実装。

## PoC 2: Discord

Discord の設定 > キーバインドで Toggle Deafen に Ctrl+Shift+F10 を割り当てる。
通話に参加してから次を実行し、5秒以内にゲームへ切り替える。

```powershell
.\build\Release\discord-poc.exe --toggle
```

マイク・受信音声・相手から見えるアイコンを確認する。再実行で状態を反転する。既にミュート中なら解除されるため注意。入力送信成功は Discord 側の動作成功を保証しない。

## Status

Windows 実機でのビルド・動作は未検証。GUI、結合処理、状態取得、明示的な ON/OFF は対象外。
検証項目: [docs/verification.md](docs/verification.md)
