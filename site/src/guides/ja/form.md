![4D 21 R5 のサンプルプレーヤー。動画、スライダー、操作ボタン、タグ、チャプター](shot:player)

*4D 21 R5 で動作する `Samples/VideoSample` (ラベルを日本語にしたもの)。コントロールはすべて、エリアの横に置いた通常の 4D オブジェクトです。*

## ボタン

```4d
// 再生または一時停止
If (VID Get state(Form.video)=VID state playing)
	$error:=VID PAUSE(Form.video)
Else 
	$error:=VID PLAY(Form.video)
End if 
```

```4d
// 1 フレーム戻る、1 フレーム進む
$error:=VID STEP FRAME(Form.video; -1)
$error:=VID STEP FRAME(Form.video; 1)
```

## スライダー

ドラッグ中は速い大まかな移動を、離した時に正確な移動を 1 回行います。

```4d
$error:=VID SEEK(Form.video; Form.position; 0.5)  // ドラッグ中
$error:=VID SEEK(Form.video; Form.position)  // 離した時
```

## 一部を繰り返す

```4d
$error:=VID SET RANGE(Form.video; 10; 15)
$error:=VID SET LOOP(Form.video; True)
$error:=VID PLAY(Form.video)
```

## 複数のエリア

トークン、時計、音量、イベントはエリアごとに独立しています。隠れたページのエリアは何も表示しませんが、再生は続きます。ユーザーがページを離れる時は一時停止してください。

![1 つのフォームで再生中の 4 つのエリア](shot:wall)
