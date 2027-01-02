## プロジェクトに追加する

`dependencies.json` にコンポーネントの名前を書き、`environment4d.json` でその場所を指定します。

```json
{"dependencies": {"VideoPlayer": {}}}
```

```json
{"dependencies": {"VideoPlayer": "../../Component"}}
```

`Samples/VideoSample` がこの方法を使っています。コンポーネントはプラグインを呼び出すため、`Video.bundle` も必要です。
