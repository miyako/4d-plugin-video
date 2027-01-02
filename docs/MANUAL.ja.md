# 4D 用 Video プラグイン

[English](MANUAL.md) | 日本語 | [コマンドリファレンス](COMMANDS.ja.md)

フォームエリアで動画と音声を再生し、フォームなしでもフレーム、タグ、トラックを読み取ります。macOS では AVFoundation、Windows では Media Foundation を使い、コーデックは同梱しません。

> **現状** macOS: Apple シリコン上の 4D 21.3 と 4D 21 R5 (Liquid Glass) でテスト済み。Windows: 仮想マシン 1 台の 4D 21.2 でテスト済み。[バージョン 1.0.0](https://github.com/miyako/4d-plugin-video/releases/tag/v1.0.0) は両プラットフォームとも署名済みです。

## インストール

`Video.bundle` を、プロジェクトの `Project` フォルダーと同じ階層の `Plugins` フォルダーにコピーし、4D を再起動します。ビルド方法は[下記](#ビルド)を参照してください。

## フォームで再生する

種類が **Video** のプラグインエリアを追加し、`video` と名付けます。フォームメソッド:

```4d
Case of 
	: (Form event code=On Load)
		Form.video:=OBJECT Get value("video")
		$error:=VID SET EVENT METHOD(Form.video; "VideoEvent"; 0.25)
		$error:=VID SET SOURCE(Form.video; $path; New object("autoplay"; True))
End case 
```

エリアの値が**トークン**です。`OBJECT Get value` で取得してください。`Form.video` のような式に 4D が自動で代入することはありません。

フォームでは `VID SET SOURCE` はすぐに戻ります。`0` は受け付けたという意味で、開いたという意味ではありません。`ready` または `error` イベントを待ってください。

```4d
// プロジェクトメソッド VideoEvent
#DECLARE($area : Integer; $event : Text; $info : Object)
Case of 
	: ($event="ready")
		Form.duration:=$info.duration
	: ($event="time")
		Form.position:=$info.time
	: ($event="error")
		Form.status:=$info.message
End case 
```

## フォームなしで読み取る

```4d
$a:=VID New offscreen area
$error:=VID SET SOURCE($a; $path; New object("timeout"; 10))
If ($error=0)
	$tags:=VID Get tags($a)
	$poster:=VID Get picture($a; 1.5; 320; 180)
End if 
$error:=VID DELETE OFFSCREEN AREA($a)
```

プリエンプティブなワーカーでも動作します。エラーの後も必ずトークンを削除してください。

## 基本的な規則

- 時間は実数の**秒**、音量は 0 から 1 です。
- 省略した数値は **0** と同じです。`VID Get picture($a)` は最初のフレームを返します。表示中のフレームには `VID current time` を渡してください。
- 許容誤差を省略した `VID SEEK` は正確に移動します。スライダーのドラッグ中は 0.5 などの許容誤差を指定してください。
- ブール値は 0 または 1 で返ります: `VID Get muted($a)=1`
- コマンドはエラーコードを返します。詳細は `VID Get last error($a)`、プロセスの最後の呼び出しについては `VID Get last error(0)` で取得します。
- ソースには絶対パスまたは `http(s)` アドレスを指定します。
- トークンはフォームのプロセスに属します。ワーカーではオフスクリーントークンを使ってください。

## イベント

| イベント | 発生する時 | 追加の属性 |
|---|---|---|
| `ready` | メディアが開いた | |
| `play`, `pause` | 時計が動き出した、止まった | |
| `time` | 再生中、指定した間隔で発生。0 なら発生しない | |
| `seeked` | 移動またはコマ送りが完了した | `requestedTime` |
| `buffering` | データ待ち、または高負荷のシステムでの再生開始待ちの開始と終了 | `active`, `bufferedEnd` |
| `stalled` | データが届かなくなった | |
| `ended` | 終わりに達した (ループなし) | |
| `trackChange` | 使用するトラックが変わった | `type`, `trackId` |
| `fullscreenChange` | 全画面表示の開始と終了 | `fullscreen` |
| `dropFile` | ファイルがドロップされた。読み込むかどうかは開発者が決める | `path` |
| `error` | 失敗した。`fatal` はメディアが使えなくなったかどうかを示す | エラーの内容 |

すべてのイベントに `generation`, `sequence`, `state`, `time`, `duration` があります。メソッドの中で移動、別のファイルの読み込み、フォームを閉じることができます。

## デザインプロパティ

フォーム JSON のエリアに `customProperties` として設定します。

```json
"customProperties": {"volume": 0.6, "keyboardControl": true, "acceptFileDrop": true}
```

| プロパティ | デフォルト |
|---|---|
| `autoplay`, `loop`, `muted` | false |
| `volume` | 1 |
| `displayMode` | 0 全体表示、1 塗りつぶし、2 引き伸ばし、3 実寸 |
| `backgroundColor` | 0 (黒)、`0x00RRGGBB` |
| `keyboardControl` | false。スペースで再生と一時停止、矢印で 5 秒移動、Shift+矢印で 1 フレーム移動、F で全画面、M で消音 |
| `acceptFileDrop` | false |

全画面表示は常に Esc で終了できます。

## VideoPlayer クラス

`Component` は `cs.Video.VideoPlayer` クラスを持つ 4D コンポーネントで、1 つのトークンを扱います。

```4d
$v:=cs.Video.VideoPlayer.new(OBJECT Get value("video"))  // フォームエリアを借用
$v:=cs.Video.VideoPlayer.new()                            // オフスクリーンセッションを所有
$error:=$v.load($path)
$picture:=$v.capture()                                    // 現在のフレーム
$error:=$v.dispose()
```

関数: `load`, `play`, `pause`, `toggle`, `stop`, `seek`, `stepFrame`, `capture`, `dispose`。プロパティ: `time`, `duration`, `rate`, `volume`, `muted`, `state`, `loop`, `lastError`。
コマンドと違い、引数のない `capture()` は**現在の**フレームを返します。

4D の規則により、コンパイル済みプロジェクトはコンパイル済みコンポーネントだけを読み込みます。コンパイルモードで実行する前に `Component` もコンパイルしてください。

`Samples/VideoSample` は完成したプレーヤーです。先に `Video.bundle` を `Plugins` フォルダーにコピーしてください。

## 制限

- 動画は、エリアに重なる 4D オブジェクトの上に表示されます。コントロールは横に配置してください。
- `FORM SCREENSHOT` と印刷に動画は含まれません。`VID Get picture` のピクチャーを印刷してください。
- DRM、録画、プレイリスト、外部字幕、継ぎ目のないループには対応しません。ループ時に約 0.1 から 0.2 秒止まります。
- Windows: チャプター、字幕、HLS、HDR 動画の静止画には対応しません。反転指定のある動画は元の向きで表示されます。
- サウンドデバイスのない Windows (サーバーや一部のリモートデスクトップ): すべて無音で再生されます。後からデバイスを接続した場合は、ソースを読み込み直すと音が出ます。
- macOS は MKV と WebM を開けません。[フォーマット表](FORMAT-MATRIX.md) (英語) を参照してください。
- ライブ配信では移動、コマ送り、ループができません。
- URL を開くとシステムがリダイレクトに従います。サーバーでは承認済みのローカルファイルだけを受け付けてください。

## 失敗した時

| コード | 意味 | 対処 |
|---|---|---|
| 3 | ファイルがない | パスを確認する |
| 4, 5 | 形式またはコーデックに非対応 | H.264 と AAC の MP4 に変換する |
| 6 | Windows のコーデックがない | Microsoft Store の拡張機能、Windows N では Media Feature Pack をインストールする |
| 7 | 準備ができていない | `ready` を待つ |
| 8 | 範囲外 | 長さより小さい値にする |
| 11 | ここでは実行できない | 上記の制限を確認する |
| 12, 13 | タイムアウト、アクセスまたは通信の失敗 | 接続と権限を確認し、読み込み直す |
| 14 | 大きすぎる、または多すぎる | 小さいピクチャーを要求する |

状態が 7 (エラー) になったら、ソースを読み込み直すか `VID CLEAR` を呼び出してください。

## ビルド

```bash
cmake -S Video -B Video/build && cmake --build Video/build --parallel 4
```
```bash
ctest --test-dir Video/build --output-on-failure
```

Windows では Visual Studio 2022 と付属の Clang ツールを使います:

```powershell
cmake -S Video -B Video/build -G "Visual Studio 17 2022" -A x64 -T ClangCL; cmake --build Video/build --config Release
```
```powershell
ctest --test-dir Video/build -C Release --output-on-failure
```

プラグインは `Video/Video-test/Plugins` に作成されます。macOS では `Video.bundle`、Windows では `Video` フォルダーです。コマンドの変更は `commands.json` だけで行い、`python3 tools/gen_bindings.py` を実行してください。
リリースには正規のパイプラインを使います: [plugin-pipeline.md](plugin-pipeline.md)。

検証記録 (英語): [ホスト](GATE0-HOSTING.md)、[フォーマット](FORMAT-MATRIX.md)、[イベント](GATE2-EVENTS.md)、[キャプチャー](GATE3-CAPTURE.md)、[第三者](THIRD-PARTY.md)
