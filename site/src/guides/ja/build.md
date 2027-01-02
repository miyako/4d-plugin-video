CMake、コンパイラー、SDK のサブモジュールが必要です。macOS では Xcode 26.3 と 27.3、Windows では Visual Studio 2022 と ClangCL を使いました。

```bash
git submodule update --init 4D-Plugin-SDK
```

Windows では、プラグインは `Plugins/Video` フォルダーに作成されます。
