<!-- Generated from commands.json by tools/gen_bindings.py. Do not edit. -->
# コマンドリファレンス

> セレクターは Gate 0 が macOS と Windows の両方で合格するまで**暫定**です。

時間はすべて実数の秒です。省略した数値引数は 0 と同じです。ブール結果は整数の 0 または 1 です。

## Source

### `VID New offscreen area`

```4d
VID New offscreen area -> Integer
```

無音のオフスクリーンセッションを作成し、トークンを返します。失敗時は 0。

エリア不要。 失敗時: `0`。

### `VID DELETE OFFSCREEN AREA`

```4d
VID DELETE OFFSCREEN AREA(area : Integer) -> Integer
```

処理を取り消し、オフスクリーントークンを無効にします。2 回目の呼び出しは 1 を返します。

オフスクリーントークン専用。

### `VID SET SOURCE`

```4d
VID SET SOURCE(area : Integer; source : Text{; options : Object}) -> Integer
```

ローカルパスまたは HTTP(S) URL を検証し、置き換えて開きます。フォームでは 0 は受理を意味し、オフスクリーンは既定で完了を待ちます。

フォームエリアとオフスクリーントークン。 オフスクリーンでは既定で待ちます。

### `VID CLEAR`

```4d
VID CLEAR(area : Integer) -> Integer
```

メディアを取り消して解放します。設定とイベント登録は保持されます。

フォームエリアとオフスクリーントークン。

### `VID Get source`

```4d
VID Get source(area : Integer) -> Text
```

受理した入力をそのまま返します。クリア後は空です。機密情報として扱ってください。

フォームエリアとオフスクリーントークン。 失敗時: `""`。

### `VID Probe file`

```4d
VID Probe file(source : Text{; options : Object}) -> Object
```

エリアを使わずに MediaInfo を同期取得します。解析できても再生できるとは限りません。

エリア不要。 タイムアウトまで結果を待ちます。 失敗時: `{}`。

### `VID Get media info`

```4d
VID Get media info(area : Integer) -> Object
```

現在のトラックの MediaInfo スナップショット。

フォームエリアとオフスクリーントークン。 失敗時: `{}`。

### `VID Get capabilities`

```4d
VID Get capabilities -> Object
```

実行中のプラットフォームとバックエンドの情報。コーデックの保証ではありません。

エリア不要。 失敗時: `{}`。

### `VID Get version`

```4d
VID Get version -> Text
```

プラグインのバージョン。

エリア不要。 失敗時: `""`。

## Transport

### `VID PLAY`

```4d
VID PLAY(area : Integer{; rate : Real}) -> Integer
```

再生を開始または再開します。速度を省略 (または 0) すると記憶した速度を使います。

フォームエリア専用 (オフスクリーンはエラー 11)。

### `VID PAUSE`

```4d
VID PAUSE(area : Integer) -> Integer
```

現在位置で停止し、速度を記憶します。

フォームエリア専用 (オフスクリーンはエラー 11)。

### `VID STOP`

```4d
VID STOP(area : Integer) -> Integer
```

一時停止し、範囲の先頭または 0 に戻ります。

フォームエリア専用 (オフスクリーンはエラー 11)。

### `VID SEEK`

```4d
VID SEEK(area : Integer; seconds : Real{; tolerance : Real}) -> Integer
```

絶対時刻へ移動します。許容誤差 0 (または省略) は正確な位置、大きい値ほど高速です。

フォームエリアとオフスクリーントークン。

### `VID Get time`

```4d
VID Get time(area : Integer) -> Real
```

最後に確定したメディア時刻 (秒)。

フォームエリアとオフスクリーントークン。 失敗時: `0`。

### `VID Get duration`

```4d
VID Get duration(area : Integer) -> Real
```

全体の長さ (秒)。不明またはライブの場合は -1。

フォームエリアとオフスクリーントークン。 失敗時: `-1`。

### `VID STEP FRAME`

```4d
VID STEP FRAME(area : Integer; frames : Integer) -> Integer
```

一時停止し、符号付き (0 以外) の表示サンプル数だけ移動します。

フォームエリアとオフスクリーントークン。 タイムアウトまで結果を待ちます。

### `VID SET RATE`

```4d
VID SET RATE(area : Integer; rate : Real) -> Integer
```

0 は一時停止。その他の値は速度として記憶され、再生中はすぐに適用されます。

フォームエリア専用 (オフスクリーンはエラー 11)。

### `VID Get rate`

```4d
VID Get rate(area : Integer) -> Real
```

クロックが実際に進んでいる速度。進んでいなければ 0。

フォームエリア専用 (オフスクリーンはエラー 11)。 失敗時: `0`。

### `VID SET LOOP`

```4d
VID SET LOOP(area : Integer; loop : Boolean) -> Integer
```

範囲または全体を繰り返します。

フォームエリア専用 (オフスクリーンはエラー 11)。

### `VID Get loop`

```4d
VID Get loop(area : Integer) -> Integer
```

ループ中は 1、それ以外は 0。

フォームエリア専用 (オフスクリーンはエラー 11)。 失敗時: `0`。

### `VID SET RANGE`

```4d
VID SET RANGE(area : Integer; start : Real; end : Real) -> Integer
```

再生を [start, end) に制限します。範囲外なら start へ移動します。

フォームエリア専用 (オフスクリーンはエラー 11)。

### `VID CLEAR RANGE`

```4d
VID CLEAR RANGE(area : Integer) -> Integer
```

位置を変えずに範囲を解除します。

フォームエリア専用 (オフスクリーンはエラー 11)。

### `VID Get state`

```4d
VID Get state(area : Integer) -> Integer
```

VID state 定数。無効なトークンは -1。

フォームエリアとオフスクリーントークン。 失敗時: `-1`。

### `VID Get buffered end`

```4d
VID Get buffered end(area : Integer) -> Real
```

現在時刻を含む読み込み済み区間の終わり。不明なら -1。

フォームエリアとオフスクリーントークン。 失敗時: `-1`。

## Audio and display

### `VID SET VOLUME`

```4d
VID SET VOLUME(area : Integer; volume : Real) -> Integer
```

プレーヤーの音量 (0～1、線形)。システム音量は変更しません。

フォームエリア専用 (オフスクリーンはエラー 11)。

### `VID Get volume`

```4d
VID Get volume(area : Integer) -> Real
```

保存されている音量 (ミュート中も同じ)。

フォームエリア専用 (オフスクリーンはエラー 11)。 失敗時: `0`。

### `VID SET MUTED`

```4d
VID SET MUTED(area : Integer; muted : Boolean) -> Integer
```

音量とは独立してミュートします。

フォームエリア専用 (オフスクリーンはエラー 11)。

### `VID Get muted`

```4d
VID Get muted(area : Integer) -> Integer
```

ミュート中は 1、それ以外は 0。

フォームエリア専用 (オフスクリーンはエラー 11)。 失敗時: `0`。

### `VID SET DISPLAY MODE`

```4d
VID SET DISPLAY MODE(area : Integer; mode : Integer) -> Integer
```

再読み込みせずに VID display 定数を適用します。

フォームエリア専用 (オフスクリーンはエラー 11)。

### `VID Get display mode`

```4d
VID Get display mode(area : Integer) -> Integer
```

現在の表示モード。

フォームエリア専用 (オフスクリーンはエラー 11)。 失敗時: `0`。

### `VID SET BACKGROUND COLOR`

```4d
VID SET BACKGROUND COLOR(area : Integer; color : Integer) -> Integer
```

0x00RRGGBB (アルファなし)。

フォームエリア専用 (オフスクリーンはエラー 11)。

### `VID SET FULLSCREEN`

```4d
VID SET FULLSCREEN(area : Integer; fullscreen : Boolean) -> Integer
```

切り替えを要求します。確定は fullscreenChange で通知されます。

フォームエリア専用 (オフスクリーンはエラー 11)。

### `VID Get fullscreen`

```4d
VID Get fullscreen(area : Integer) -> Integer
```

フルスクリーンが確定していれば 1、それ以外は 0。

フォームエリア専用 (オフスクリーンはエラー 11)。 失敗時: `0`。

## Tracks

### `VID Get tracks`

```4d
VID Get tracks(area : Integer) -> Collection
```

ネイティブ順のトラックオブジェクト。

フォームエリアとオフスクリーントークン。 失敗時: `[]`。

### `VID SELECT TRACK`

```4d
VID SELECT TRACK(area : Integer; type : Integer; trackId : Integer) -> Integer
```

指定した種類の既存トラックを選択します。-1 は字幕の無効化のみ。

フォームエリアとオフスクリーントークン。

### `VID Get selected track`

```4d
VID Get selected track(area : Integer; type : Integer) -> Integer
```

選択中のトラック ID。なければ -1。

フォームエリアとオフスクリーントークン。 失敗時: `-1`。

### `VID SET SUBTITLES VISIBLE`

```4d
VID SET SUBTITLES VISIBLE(area : Integer; visible : Boolean) -> Integer
```

選択を保持したまま字幕の表示を切り替えます。

フォームエリア専用 (オフスクリーンはエラー 11)。

### `VID Get subtitles visible`

```4d
VID Get subtitles visible(area : Integer) -> Integer
```

字幕が有効なら 1、それ以外は 0。

フォームエリア専用 (オフスクリーンはエラー 11)。 失敗時: `0`。

### `VID Get chapters`

```4d
VID Get chapters(area : Integer) -> Collection
```

時系列のチャプター。なければ空。

フォームエリアとオフスクリーントークン。 失敗時: `[]`。

### `VID SEEK TO CHAPTER`

```4d
VID SEEK TO CHAPTER(area : Integer; index : Integer) -> Integer
```

チャプター (1 から始まる番号) の先頭へ移動します。

フォームエリアとオフスクリーントークン。

## Metadata and images

### `VID Get tags`

```4d
VID Get tags(area : Integer) -> Object
```

キャッシュされた Tags スナップショット。

フォームエリアとオフスクリーントークン。 失敗時: `{}`。

### `VID Get file tags`

```4d
VID Get file tags(source : Text) -> Object
```

プレーヤーなしで Tags を同期取得します。

エリア不要。 タイムアウトまで結果を待ちます。 失敗時: `{}`。

### `VID Get artwork`

```4d
VID Get artwork(area : Integer) -> Picture
```

表紙、なければ最初の埋め込み画像。ない場合は空のピクチャー。

フォームエリアとオフスクリーントークン。 失敗時: `空のピクチャー`。

### `VID Get picture`

```4d
VID Get picture(area : Integer{; time : Real}{; width : Integer}{; height : Integer}) -> Picture
```

指定時刻のフレーム。表示中またはオフスクリーンカーソル位置のフレームは VID current time (-1) を渡します。

フォームエリアとオフスクリーントークン。 タイムアウトまで結果を待ちます。 失敗時: `空のピクチャー`。

### `VID Get file picture`

```4d
VID Get file picture(source : Text; time : Real{; width : Integer}{; height : Integer}) -> Picture
```

既定のビデオトラックからフレームを 1 回だけ抽出します。

エリア不要。 タイムアウトまで結果を待ちます。 失敗時: `空のピクチャー`。

### `VID CAPTURE TO FILE`

```4d
VID CAPTURE TO FILE(area : Integer; path : Text; time : Real; format : Text) -> Integer
```

原寸の静止画を png または jpeg で書き出します。既存ファイルは置き換えません。

フォームエリアとオフスクリーントークン。 タイムアウトまで結果を待ちます。

## Notifications

### `VID SET EVENT METHOD`

```4d
VID SET EVENT METHOD(area : Integer; methodName : Text{; timeInterval : Real}) -> Integer
```

イベントメソッドを登録します。空の名前で解除。間隔 0 (または省略) は time イベントを送りません。

フォームエリア専用 (オフスクリーンはエラー 11)。

### `VID Get event method`

```4d
VID Get event method(area : Integer) -> Text
```

登録済みのメソッド名、または空。

フォームエリア専用 (オフスクリーンはエラー 11)。 失敗時: `""`。

### `VID Get last error`

```4d
VID Get last error(area : Integer) -> Object
```

エラーのスナップショット。0 は現在の 4D プロセスで最後の呼び出しを表します。

フォームエリアとオフスクリーントークン。 失敗時: `{}`。

### `VID Get error text`

```4d
VID Get error text(code : Integer) -> Text
```

エラーコードの説明。

エリア不要。 失敗時: `""`。

## 定数

| 定数 | 値 |
|---|---:|
| `VID state empty` | 0 |
| `VID state loading` | 1 |
| `VID state ready` | 2 |
| `VID state playing` | 3 |
| `VID state paused` | 4 |
| `VID state buffering` | 5 |
| `VID state ended` | 6 |
| `VID state error` | 7 |
| `VID display fit` | 0 |
| `VID display fill` | 1 |
| `VID display stretch` | 2 |
| `VID display actual size` | 3 |
| `VID track video` | 1 |
| `VID track audio` | 2 |
| `VID track subtitle` | 3 |
| `VID current time` | -1 |
| `VID err ok` | 0 |
| `VID err invalid area` | 1 |
| `VID err invalid parameter` | 2 |
| `VID err file not found` | 3 |
| `VID err unsupported container` | 4 |
| `VID err unsupported codec` | 5 |
| `VID err codec missing` | 6 |
| `VID err not ready` | 7 |
| `VID err out of range` | 8 |
| `VID err capture failed` | 9 |
| `VID err backend` | 10 |
| `VID err unsupported` | 11 |
| `VID err timeout` | 12 |
| `VID err io` | 13 |
| `VID err resource limit` | 14 |
| `VID err cancelled` | 15 |

## イベント

すべての `info` オブジェクトの共通フィールド: `generation`, `sequence`, `state`, `time`, `duration`。

| イベント | 追加フィールド |
|---|---|
| `ready` | – |
| `play` | – |
| `pause` | – |
| `ended` | – |
| `time` | – |
| `seeked` | `requestedTime` |
| `buffering` | `active`, `bufferedEnd` |
| `stalled` | – |
| `trackChange` | `type`, `trackId` |
| `fullscreenChange` | `fullscreen` |
| `dropFile` | `path` |
| `error` | `code`, `message`, `operation`, `nativeDomain`, `nativeCode`, `nativeMessage`, `fatal` |

## エリアのプロパティ

| プロパティ | 既定値 |
|---|---|
| `version` | `1` |
| `autoplay` | `false` |
| `loop` | `false` |
| `muted` | `false` |
| `volume` | `1` |
| `displayMode` | `0` |
| `backgroundColor` | `0` |
| `keyboardControl` | `false` |
| `acceptFileDrop` | `false` |
