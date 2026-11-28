# 技術検証の背景と判断記録

2026-11-28 — PoC 完了時点。製品版の技術選定は未確定。

## 目的とスコープ

Rocket League の通常ランク 1v1 / 2v2 / 3v3 の開始・終了に合わせて Discord の Deafen（マイクと受信音声の両方を遮断する Discord 自身の状態）を制御する。OS の音量操作だけでは代替できない。C++20 は独立した技術検証のための選択であり、製品版の採用言語を意味しない。

## 1. SendInput を検証した理由

Windows の入力注入で既存の Discord キーバインドを操作できれば、専用 API なしで実現できると考えた。

- スキャンコードは物理キーの位置に対応する識別子、仮想キーコードは Windows が扱う論理的なキーの識別子。
- 仮想キーコードによる送信は成功件数が返っても Discord が反応しなかった。時間差を設けた送信でも同様。
- スキャンコードと時間差を用いた送信では Rocket League が最前面でも Toggle Deafen が動作した。
- デフォルト Ctrl+Shift+D は検証環境でグローバルに反応せず、Windows Terminal の別操作にも衝突した。Discord に Ctrl+Shift+F10 をカスタム登録すると動作した。

課題は初期設定の負担と Toggle の危険性。既に意図的に Deafen しているユーザーを試合開始時に解除してしまう可能性がある。重複イベントや手動操作でも状態が不整合になる。入力送信の成功だけでは状態変更を保証できない。

## 2. UI Automation を検証した理由

現在状態を取得し、必要な場合だけ変更できれば Toggle の問題を解消できる。さらに UI を直接操作すればキーバインド登録も不要になると考えた。

Windows UI Automation で Discord.exe の Deafen ボタンを検索し、TogglePattern から状態取得・変更に成功。明示的な ON/OFF と同一状態への操作省略も確認した。

しかし TogglePattern による変更時に Discord が最前面になり、ゲームのフォーカスを奪うことが判明した。ゲーム中の UX として許容しづらい。一方、状態取得だけではフォーカスを奪わず、Discord 最小化中も取得できた（検証者の記録）。

代替案は UI Automation で操作前後の状態を確認し、必要な場合だけ SendInput のスキャンコードで変更する方式。個々の機能は検証済みだが、この組み合わせの自動制御は未実装・未検証。英語の Deafen ラベル、UI 構造、カスタムキーバインドに依存する。

## 3. Discord RPC を検証した理由

キーバインド不要、表示言語に依存しない状態取得、明示的な ON/OFF、ゲームフォーカス維持を期待して RPC を検討した。

ローカル IPC、OAuth AUTHORIZE、トークン交換、AUTHENTICATE、GET_VOICE_SETTINGS、SET_VOICE_SETTINGS に成功。開発者の Discord で状態取得と明示的な Deafen / Undeafen を確認した。RPC は第一候補だが、フォーカス維持は実機未確認。

一般ユーザーへの公開に必要な承認・利用条件は未確認であり、Discord Developer Support に確認する必要がある。Client Secret を配布バイナリに埋め込まない認証設計も必要。PoC は毎回認証する構成で、トークン永続化や常駐接続は未検証。

## 方式比較

| 方式 | 状態取得 | 明示 ON/OFF | キーバインド | フォーカス | 制約 |
|---|---|---|---|---|---|
| SendInput (scan) | 不可 | 不可（Toggle） | 必要 | ゲーム最前面で動作確認 | 状態不整合 |
| UI Automation | 可 | 可（状態比較） | 不要 | 変更時に奪う | UI・言語依存 |
| UIA + SendInput | 可（構成案） | 状態比較で実現する案 | 必要 | 結合未検証 | UI・キー設定依存 |
| Discord RPC | 可 | 可 | 不要 | 未検証 | 公開承認・認証設計 |

## 4. Rocket League の設計判断

公式 Stats API の WebSocket を利用することで、ゲーム画面の画像認識やメモリ読み取りなしにイベントを受信できた。Data は JSON 文字列なので外側と内側を解析する必要がある。

フリープレイでも MatchInitialized や RoundStarted が発生するため、イベント名だけで対象を判定しない。通常ランクの PlaylistId 10 / 11 / 13 を許可する方針。10 は実測、11 / 13 は既存の ID 定義に基づく候補で実機未確認。

開始候補は MatchInitialized。終了は MatchEnded または同じ MatchGuid の MatchDestroyed。途中退出では MatchEnded が発生しないケースを確認した。ゴール後の RoundStarted、リプレイ、延長戦では状態を維持する。

## 5. 製品版への引き継ぎ

- アプリ自身が変更した Deafen のみ復元する。手動 Deafen を勝手に解除しない。
- 同一試合の重複イベント、終了イベントの二重処理、手動操作を考慮する。
- 異常切断、ゲーム終了、途中起動、再接続時の状態判定を設計する。
- RPC の公開条件を確認してから方式を決定する。UIA + SendInput は代替候補。
- GUI、統合処理、リプレイ中の一時解除などは今回の PoC の対象外。

実測の詳細は [verification.md](verification.md) を参照。生ログにはプレイヤー名・ID が含まれるため公開リポジトリには保存しない。
