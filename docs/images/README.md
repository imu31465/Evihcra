# 画像について

このフォルダーには、Evihcraのアプリアイコンと、必要に応じて再生成する画面スクリーンショットを配置します。

日本語化前の画面や、中国語版Windowsのファイル表示を含む古いスクリーンショットは、現在のアプリ表示と誤認されないよう現行ブランチから整理しました。過去の画像が必要な場合はGitの履歴から確認できます。

日本語化後の画面を撮影するには、Windows向けにアプリを再ビルドし、リポジトリのルートで次を実行してください。

```powershell
py -3.11 tools/capture_screenshots.py --exe build/windows-x64-release/Evihcra.exe --images docs/images --evidence evidence/about-readme
```

このスクリプトは実際のアプリを起動し、日本語と英語の画面を撮影します。ZIPの生成と、独立した展開ソフトでの内容検証も行います。

現在のリポジトリにある `icon.png` は言語に依存しないアプリアイコンです。
