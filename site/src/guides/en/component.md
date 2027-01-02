## Add it to your project

Name the component in `dependencies.json`, then tell 4D where it is in `environment4d.json`:

```json
{"dependencies": {"VideoPlayer": {}}}
```

```json
{"dependencies": {"VideoPlayer": "../../Component"}}
```

`Samples/VideoSample` does exactly this. The component calls the plug-in, so `Video.bundle` must be installed too.
