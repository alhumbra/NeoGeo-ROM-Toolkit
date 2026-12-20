# NRT の内部構成

起点は v0.7.4-alpha の b7cd0c22ecf972711c11f625035202858c8d0436。今回は構造整理のみ。レシピ、出力名、バイト列、引数、画面、版番号の変更は別の差分にする。

## 処理を追う順序

1. main.cpp は検証引数を事前確認する。--test は QCoreApplication だけで実行する。通常は QApplication、アイコン、Recipes、Workbench の順に生成する。レシピは実行ファイル横の recipes.json から読み込む。
2. gui/Workbench.h が画面の状態と部品をまとめる。Layout.cpp と Appearance.cpp は配置と外観、Events.cpp はシグナル接続、Inputs.cpp は入力、State.cpp は再表示と選択候補を担当する。部品の宣言順を変えるときは親子関係と破棄順を確認する。呼出元のアプリとレシピは画面より長く生存する。
3. gui/Execute.cpp で画面の選択を処理用の値に移す。core/Conversion.cpp の planBatch と convertBatch で計画と実行を分ける。ツールは core/Tools.h の ToolRequest と runTool を起点にする。BSwap の処理は core/Swap.h を参照する。
4. gui/Background.h は QtConcurrent の完了を待つ。作業中にイベント処理が進むため、ワーカーから QWidget を読み書きしない。参照をキャプチャした値は完了まで生存させる。非同期で即座に戻る方式に変える場合は所有権から見直す。
5. cli/Options.h は検証引数の形式、cli/Commands.cpp は実行分岐を扱う。画面プレビューと検証経路は Workbench を使う。CLI 全体を GUI なしで動かす設計ではない。

## 変更箇所と守る条件

- nrt_core は Qt Core を使用し、Widgets に依存しない。core/Recipes.cpp は定義の検証と選択条件、core/Conversion.cpp は SMA 照合と往復検証も扱う。既存の engine/ と個別形式のヘッダーは維持している。
- core/FileIO.h の writeNewFile は新規作成限定。書込と flush の失敗時に今回作った不完全なファイルを片付ける。既存ファイルを消して再試行しない。複数出力全体の原子性は保証しない。ZIP のシークは seekArchive を共用し、ZIP とダミー生成の逐次書込は専用処理を保つ。
- core/Errors.h で need、tryOperation、ExitCode を共有する。終了値は 2 がレシピ欠落、3 が不正な定義、4 が検証などの失敗、6 がアイコン欠落。例外を失敗にまとめる境界では詳細が失われるので、原因調査では最初の失敗箇所を追う。
- i18n/Messages.h に英語、日本語、簡体字、繁体字の順で文言を追加し、msg::all にも登録する。words.h の tr4 で選択する。置換番号、改行、HTML を維持する。既存の言語状態と一部の表示用関数は共有ヘッダーに残る。
- 操作追加時は処理本体と入力制約、表示候補、引数、正常系と拒否系の順に確認する。表示上の制限だけに頼らない。エンジン変更と UI 変更を分ける。

## Windows での確認

Qt 6、MinGW、CMake、zlib、minizip を用意し、新しいビルド先で実行する。

~~~powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
ctest --test-dir build --output-on-failure
~~~

- tests/CoreChecks.cpp は独立した nrt_core_checks。ctest --test-dir build -R core_checks で辞書、引数、設定、書込保護、分割境界などを検査する。
- tests/RoundTrip.cpp と tests/Smoke.cpp は既存の --test と --smoke を維持するため NRT にリンクする。tests/Tests.h が入口。画面変更時はプレビューと通常操作も確認する。
- 他の担当者へ渡す際は基準コミット、変更範囲、試験結果、未検証事項を明記する。実データ、非公開試験記録、個人パスは配布物に入れない。配布設定、依存固定、公開処理は別途管理する。
