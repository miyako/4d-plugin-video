[リリースページ](https://github.com/miyako/4d-plugin-video/releases/tag/v1.0.0)からダウンロードしてください。Mac ではディスクイメージまたは ZIP ファイル、Windows では ZIP ファイルを使います。中身はどちらも同じ `Video.bundle` で、両方のシステムで使えます。チェックサムは同じページの `SHA256SUMS` にあります。

## 読み込みを確認する

```4d
ALERT("Video "+VID Get version)
```

エクスプローラーに **Video** のテーマが、フォームエディターのプラグインエリアの一覧に **Video** が表示されます。

## 必要な環境

- 4D 21。[テスト済みの環境](../../../status/)を参照してください。
- ビルド対象は macOS 11 以降です。テストは macOS 15 と 27、Windows 11 で行いました。
- 補助プログラムは不要です。Windows では、HEVC、AV1、VP9 に Microsoft Store の拡張機能が必要です。再生できる形式はシステムによって異なります。[フォーマット](../../reference/formats/)を参照してください。
