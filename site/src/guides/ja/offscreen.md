## ライブラリを作る

各ファイルを一度だけ開き、必要な情報を読み取って閉じます。

```4d
#DECLARE($paths : Collection) -> $items : Collection
var $path : Text
var $a; $error : Integer
var $tags; $info : Object
var $poster : Picture
$items:=New collection
For each ($path; $paths)
	$a:=VID New offscreen area
	$error:=VID SET SOURCE($a; $path; New object("timeout"; 10))
	If ($error=0)
		$tags:=VID Get tags($a)
		$info:=VID Get media info($a)
		$poster:=VID Get picture($a; $info.duration*0.6; 280; 150)
		$items.push(New object("title"; $tags.title; "duration"; $info.duration; "poster"; $poster))
	End if 
	$error:=VID DELETE OFFSCREEN AREA($a)
End for each 
```

![フレーム、タイトル、長さ、画面サイズ、コーデックを並べたメディアの一覧](shot:library)

*この方法で作成したリストボックス。*

## ワーカーで使う

ワーカーにはパスを渡し、フォームのトークンは渡さないでください。呼び出しは結果を待つため、大きなファイルやネットワークのソースはワーカーで処理してください。

## 1 つのファイルから 1 つの値

`VID Probe file`、`VID Get file tags`、`VID Get file picture` にはトークンが不要です。呼び出すたびにファイルを開いて閉じるため、複数の値を読む時は上記のセッションのほうが速くなります。

## 位置を動かす

オフスクリーンセッションには位置がありますが、時計はありません。`VID SEEK` と `VID STEP FRAME` で移動し、`VID Get picture` に `VID current time` を渡してその位置のフレームを読み取ります。再生、音量、表示、イベントのコマンドは 11 を返します。
