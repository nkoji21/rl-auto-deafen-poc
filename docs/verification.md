# PoC 検証結果

2026-11-28 — コア機能の実現可能性検証完了。統合アプリの動作保証ではない。

## Rocket League Stats API

Windows 実機で WebSocket (127.0.0.1:49124) に接続し、生イベントを取得した。設定は TAStatsAPI.ini の WebPort=49124、PacketSendRate=1。Data は JSON 文字列。

| 検証 | 結果 |
|---|---|
| WebSocket 接続・受信 | 成功 |
| フリープレイ | PlaylistId=9、空の MatchGuid |
| カジュアル 2v2 | PlaylistId=2、非空の MatchGuid |
| ランク 1v1 | PlaylistId=10、非空の MatchGuid |
| 試合開始 | MatchInitialized → CountdownBegin → RoundStarted |
| 正常終了 | MatchEnded、退出時に MatchDestroyed |
| 途中退出 | MatchEnded なし、MatchDestroyed あり |
| ゴールリプレイ | GoalReplayStart / GoalReplayEnd |
| 延長戦 | bOvertime=true、終了まで MatchEnded なし |

実測ログはフリープレイ・カジュアル完走、ランク 1v1 延長戦完走、カジュアル途中退出の3ケース。生ログはプレイヤー名・ID を含むため非公開。

### MVP の対象とイベント処理案

通常ランク 1v1 / 2v2 / 3v3 のみ（PlaylistId 10 / 11 / 13）。11 / 13 は実機未検証。Extra Modes、カジュアル、フリープレイは対象外。

- 対象試合の MatchInitialized で Deafen。
- MatchEnded または同一 MatchGuid の MatchDestroyed でアプリが変更した状態を復元。
- ゴールリプレイ、再キックオフ、延長戦は状態維持。
- MatchCreated を取り逃しても UpdateState から識別情報を取得できる構成を検討する。

上記は実測に基づく製品版の設計案であり、PoC は生イベントの受信のみ。

## Discord

| 検証 | 結果 |
|---|---|
| SendInput 仮想キーコード | Discord が反応しない |
| SendInput スキャンコード + 時間差 | カスタム Ctrl+Shift+F10 でゲーム最前面でも動作 |
| デフォルト Ctrl+Shift+D | ゲーム最前面では反応しない |
| UIA TogglePattern 状態取得 | 成功、フォーカス維持、最小化中も成功（検証者記録） |
| UIA 明示 ON/OFF・同一状態の操作省略 | 成功。ただし変更時に Discord が最前面になる |
| RPC OAuth・認証 | 開発者環境で成功 |
| RPC GET_VOICE_SETTINGS | 成功 |
| RPC SET_VOICE_SETTINGS | Deafen / Undeafen 成功、変更後の状態取得も成功 |
| RPC フォーカス維持 | ゲームのフォーカス維持を実機確認済み |
| UIA + SendInput フォーカス維持 | 状態取得とスキャンコード操作の双方で確認済み。統合処理は未実装 |

RPC の検証では rpc / rpc.voice.read / rpc.voice.write を要求し、ローカル IPC で認証・操作した。Client Secret はローカル環境変数から取得し、リポジトリに保存しない。

## 未検証・未解決

- ランク 2v2 / 3v3、降参による終了、ゲーム終了・異常切断、途中起動・再接続。
- Discord RPC の一般公開承認・利用条件、常駐接続、トークン管理、安全な認証設計。
- UIA + SendInput の統合動作、他言語 UI への対応。
- 手動操作・重複イベント・異常終了時の安全な復元。
- 通話相手側の表示や音声遮断の独立した確認結果は記録不足。
- Rocket League と Discord の統合、GUI、配布、製品版の技術選定。

検証の背景と方式比較: [technical-context.md](technical-context.md)
