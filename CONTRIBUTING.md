# 開発と検証

実行ファイルのバージョンはVERSIONで一元管理します。CMakeがバージョンヘッダー、Windowsマニフェスト、バージョンリソースを生成します。バージョンの変更にはプロジェクトの許可が必要です。

アイコンの元画像はsrc/windows/assets/icon.pngです。画像を差し替えた場合は、次のコマンドで複数サイズのICO、README用アイコン、ハッシュ一覧を更新します。

\`\`\`powershell
py -3.11 tools/generate_icon.py
\`\`\`

Pillowはアイコンの再生成にのみ使用します。通常のCMakeビルドでは既存のICOをそのまま使用するため、Pythonはビルド時・実行時の依存関係になりません。GUIとCLIの両方にアイコンリソースが組み込まれます。

## ビルド

### Windows

Visual Studio C++ツールとWindows SDKをインストールしてください。ビルドスクリプトはvswhereでツールチェーンを特定し、現在のプロセスに環境を読み込みます。システムのPATHは変更しません。

\`\`\`powershell
./tools/build.ps1 -Arch x64
./tools/build.ps1 -Arch x86
./tools/build.ps1 -Arch arm64
\`\`\`

生成されるファイルは、build/windows-<arch>-release/Evihcra.exe と evihcra-cli.exe です。ARM64はクロスビルドであり、x64ホスト上でARM64のテストプログラムを実行することはありません。コンパイラーの変更、コンソール文字コードの変更、破損したCMakeキャッシュの再生成が必要な場合は、-Freshを追加してください。

開発者用ターミナルを使用する場合は、cmake --preset windows-release と cmake --build build/windows-x64-release でもビルドできます。x86 / ARM64のプリセットを使用する前に、対象アーキテクチャの環境を読み込んでください。

### Linux

\`\`\`sh
cmake --preset native-release
cmake --build build/native-release --parallel 4
ctest --test-dir build/native-release --output-on-failure
./build/native-release/evihcra-cli --help
\`\`\`

コア部分の依存関係はC++17標準ライブラリと内蔵の暗号化ソースのみです。安全な乱数の生成にはシステムAPIを使用します。LinuxネイティブGUI、macOS / Android / HarmonyOS向けネイティブ画面は未実装です。

## テスト

コアの検査にはCTestを使用します。形式間の互換性を検証するスクリプトは、Python標準ライブラリと独立した7-Zip展開ツールを使用して、実際のCLIを検査します。スクリプトは新しく作成した一時ディレクトリ内だけでテストデータを生成・展開します。

\`\`\`powershell
py -3.11 tests/interop.py --exe build/windows-x64-release/evihcra-cli.exe --sevenzip "C:/Program Files/7-Zip/7z.exe" --report evidence/interop-x64.json
py -3.11 tests/gui_smoke.py --exe build/windows-x64-release/Evihcra.exe --evidence evidence/ui-compact
py -3.11 tests/streaming_limits.py --exe build/windows-x64-release/evihcra-cli.exe --sevenzip "C:/Program Files/7-Zip/7z.exe" --large --report evidence/streaming/large-x64.json
\`\`\`

GUIの自動テストには、追加でpywin32、Pillow、独立した7-Zipが必要です。GUIで生成したAES ZIPも検証します。テストは今回起動したプロセスだけを操作し、実行前の言語、テーマ、アクセントカラーの設定を復元します。ファイル一覧、条件付きコントロール、見積もり後の暗号化生成、設定メニュー構造、フォーカス移動、キャンセル後の復帰、小さいウィンドウでのレイアウトを検証します。メニューの実際のマウス操作、支援技術、複数モニターのDPI、画面の見た目は、引き続き手動で確認する必要があります。

ストリームテストはWindowsではpsutilでプロセスのメモリを測定し、Linuxでは/procから直接読み取ります。通常は300 MiBの実データ入力、1 GiBを超える生成物、16 GiBのスパースファイルの計画、実際のキャンセルを検証します。--largeを指定すると、4 GiBを超える入力のZIP64を独立展開するテストと、65,536項目のテストを追加します。このテストには8 GiB以上の空き容量が必要です。Linuxではプロセスのファイルサイズ制限を使って実際の書き込み失敗を発生させ、ファイルが出力先に配置されず、一時ファイルが削除されることを確認します。テストデータは今回作成した一時ディレクトリに置き、終了後に削除します。

「このアプリについて」とドキュメント用のスクリーンショットはtools/capture_screenshots.pyで生成します（pefileも必要です）。中立的なサンプルファイルを使用し、今回起動したプログラムのウィンドウだけを撮影します。実際にZIPを生成して独立展開し、EXEを一時ディレクトリへ単独コピーして、内蔵ライセンス表示と応援画像を検証します。スクリーンショットとEXEのハッシュも記録します。リポジトリの作成や画像のアップロードは行いません。

\`\`\`powershell
py -3.11 tools/capture_screenshots.py --exe build/windows-x64-release/Evihcra.exe --images docs/images --evidence evidence/about-readme
\`\`\`

アプリ内の「このアプリについて」は1画面で、名前、バージョン、作者、アーキテクチャ、リポジトリ、ビルド日だけを表示します。情報のコピーと内蔵の応援機能を残します。著作権情報、ライセンス、サードパーティーのタブや本文は表示しません。製品の説明はREADME.md、README_補足.md、紹介記事.mdで管理します。これらのテキストは作者が直接編集できます。公開リポジトリはHenglie/Evihcraで、完全な配布ファイルは[GitHub Releases](https://github.com/Henglie/Evihcra/releases)にあります。

テストスクリプトは製品の実行時依存関係ではありません。独立した展開ツールもアプリには同梱しません。

## 公開ソース、内部ファイル、ユーザーパッケージ

公開対象のファイルはdistribution/manifest.jsonを唯一の機械可読な一覧として管理します。一覧に含まれないファイルは、既定ではローカルに残します。tools/distribution.pyが境界を確認し、ソースコードを出力し、一覧に基づいてローカル用の完全なパッケージとSHA-256を生成します。これらは自動的にコミットまたはアップロードされません。

| 分類 | 内容 | GitHubソース | ユーザーパッケージ |
|---|---|---|---|
| 公開可能な実装 | src/、include/、cmake/、CMakeプロジェクト、内蔵依存関係とライセンス | 含める | プログラムにコンパイル。ソースは含めない |
| 公開可能な開発ツール | 一覧で指定されたtools/、tests/、形式設定 | 含める | 含めない |
| 公開可能なドキュメント | 日本語README、補足README、紹介記事、CHANGELOG、CONTRIBUTING、アイコン、中立的なスクリーンショット | 含める | パッケージ一覧に従って文書と画像を同梱 |
| ユーザー向け実行ファイル | 対象プラットフォームのGUI / CLI | 含めない。成果物は別途配布 | 含める |
| 同梱実験データ | 紹介記事で使用した3つの元ファイルとdemo-300.zip | 正確な許可リストに登録して含める | 含める。展開して比較するためのデータ |
| 内部記録と元資料 | 協業ルール、進捗、許可、内部研究、元資料の作業コピー、証拠、キャッシュ、エージェント起動スクリプト | 含めない | 含めない |

\`\`\`powershell
# 分類済みの全ファイルを確認する。未分類項目がある場合は失敗する
py -3.11 tools/distribution.py --report evidence/distribution-review.json

# 確認済みの一覧に基づいてGitの除外ルールを更新する
py -3.11 tools/distribution.py --write-gitignore

# まだ存在しないディレクトリにソースを出力し、各ファイルのSHA-256を確認する
py -3.11 tools/distribution.py --source-output .cache/public-source-review --report evidence/source-export.json

# 各ターゲットをビルドした後、ローカル用の完全なパッケージを生成する
py -3.11 tools/distribution.py --package-output dist/0.1.0 --report evidence/package-export.json

# Evihcra自身を使って、各完全パッケージを約10 MiBに符号化する
py -3.11 tools/distribution.py --package-output dist/0.1.0-self --self-encoder build/windows-x64-release/evihcra-cli.exe --self-size-mib 10 --report evidence/self-package-export.json
\`\`\`

.gitignoreは一覧から生成し、既定ですべてを除外して個別に許可する方式です。ただし、追跡済みGit履歴の確認を代替するものではありません。公開ソースをアップロードする前に、許可リストから独立したソースツリーを出力してビルドし、内部ディレクトリに依存していないことを確認してください。内部の公開用リリース一覧.mdには許可と配布状態を記録し、公開ソースには含めません。完全パッケージは各プログラムのアーキテクチャに合わせます。Windows版はZIP、Linux CLI版は実行権限を保持したtar.xzです。生成後は各項目のパス、サイズ、SHA-256を確認し、独立した展開と起動検証を行います。ローカルでのパッケージ生成は、GitHubへのリリース公開を意味しません。

--self-encoderには、指定した現行CLIを使用します。Windowsでは直接ZIPを生成します。Linuxでは実行権限を保持したTARを生成してから、EvihcraでXZに符号化します。目標サイズは実際の符号化オーバーヘッドによって実現し、埋め草ファイルや無効なデータは追加しません。レポートには目標／実際のサイズ、エンコーダーのハッシュ、すべてのパッケージのSHA-256を記録します。

## ディレクトリ構成

- include/evihcra/core.hpp：共通モデル、計画、キャンセル、生成処理の入口。任意のタスク上限の既定値は0。
- src/core/：64 KiBデータバッファー、ストリーム形式のDEFLATE / LZMA2、増分チェックサム、コンテナ／ZIP64、暗号化、二言語の表示文言。
- src/cli/：非対話型JSON、パスワード入力、終了コード、キャンセル。
- src/windows/：Win32ネイティブの一覧／入力、コンパクトなレイアウト、バックグラウンドタスク。native_themeはGDI+でボタン、チェックボックス、ドロップダウン、一覧ヘッダー、グループ、メニューを描画。
- src/windows/about.cpp：1画面の「このアプリについて」、情報コピー、内蔵応援画像。assets/contribution.jpgはビルド時のリソースで、実行時はEXEから読み込みます。
- third_party/：内蔵依存関係、元のライセンス、ファイル検証一覧。
- 実験ファイル/：紹介記事で使ったnotes.txt、sample.bin、table.csv、demo-300.zipのみを収録。完全パッケージのルートにあるSHA256SUMS.txtには、これら4ファイルの検証値を記録します。完全な実験プロジェクトと検証用データセットは同梱しません。

新しい形式を追加するときは、まずデータブロックの制約と正確な長さのモデルを明確にし、その後、計画、書き込み、独立した展開検証を実装します。拡張子だけを変更したり、意味のないフィールドや空ブロックを挿入して目標サイズを実現したりしてはいけません。
