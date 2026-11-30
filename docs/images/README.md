# 画像について

このフォルダーには、アプリのアイコン、生成結果の検証画像、過去の画面スクリーンショットが含まれています。

画面スクリーンショット（`main-dark.png`、`main-light.png`、`main-en.png`、`encryption*.png`、`about*.png`、`support*.png`）は日本語化前のビルドで撮影されたものです。画像内の表示言語は現在のアプリの既定言語を示すものではありません。

日本語化後の画面を撮影するには、Windows向けにアプリを再ビルドし、リポジトリのルートで次を実行してください。

\`\`\`powershell
py -3.11 tools/capture_screenshots.py --exe build/windows-x64-release/Evihcra.exe --images docs/images --evidence evidence/about-readme
\`\`\`

このスクリプトは実際のアプリを起動して画面を撮影し、ZIP生成と独立した展開の検証も行います。