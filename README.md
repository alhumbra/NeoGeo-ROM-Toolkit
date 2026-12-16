# NeoGeo ROM Toolkit (NRT) 0.7.3 Alpha

**Source alpha · ソース版**  
[Windows 導入手順](START-JA.txt) · [Build](#build) · [変更履歴](CHANGELOG.md) · [共同作業](AGENTS.md) · [ライセンスと出典](NOTICE.txt)

NRT is an independent Qt 6 desktop utility for identifying, converting and comparing user-supplied Neo Geo ROM data. This repository contains no game ROMs or BIOS files. Keep originals backed up. Windows x64 has been tested locally. Linux x64 and ARM64 remain validation targets.

開発中のため仕様や出力形式は変更されることがあります。Windows版を手元で作る場合は、必要なパッケージを準備し、この階層で `build-windows.cmd` を実行します。生成先は `local-portable/NRT.exe` です。


NeoGeo ROM Toolkit is based on **Neo-CMC v3.3**, originally developed by **ScrapA (scrap_a)**. [Original article](http://blog.livedoor.jp/scrap_a/archives/37910430.html) · [GitHub](https://github.com/scrap-a)

NRT GUI and additional tools by [alhumbra](https://milkchoco.info/). The unmodified Neo-CMC README is available in About and in engine/README.txt (README.txt in the portable folder).

## 0.7.3 Alpha

- Automatic conversion skips unsupported chip types. Regenerate SMA program outputs created with 0.7.2.
- Run `NRT --verify-roundtrip INPUT.zip NEW_REPORT.txt` on a complete encrypted selection. Check exit code 0 and every line ending in OK/0. A split clone ZIP may contain only P chips and SMA.
- 0.7.2で作成したSMA搭載タイトルのP出力は元データから再作成してください。差分ZIP単体の検証は収録チップのみが対象です。

## 0.7.2 Alpha
The ZIP tab defaults to FBNeo / MAME. Select WinKawaks 1.65 for its PCB filenames and sp-s2.sp1 (size and CRC32). Only the BIOS list and names change, not the game data. Use your own ROMs. No compatibility guarantee. The public source package does not contain DLLs. The build script stages a personal local copy.
## 0.7.0
BSwap presets from alhumbra's [mameconv](https://milkchoco.info/archives/14455#toc_id_1) are embedded with ROM_LOAD64_BYTE. BSwap by ScrapA. Choose Split or Join. Use the table order for ROMs, or reverse file order for reversed lanes. The small files in settings are reference copies. Custom mode expects the selected TXT last. Each BSwap result is inverse-checked before saving.
 
バイナリツール内の「BSwap」で分割・結合を選択し、列と方式を選びます。プリセットは1バイト単位です。oddeven は16 BYTE、16 SWAP は16 WORD_SWAPと同じです。旧16 WORD_SWAPの逆順レーンは16 BYTEで「ファイル順を反転」を選択します。16 WORDと32 DWORDはそのままコピーします。外部TXTは一覧の最後に選択し、処理単位を指定します。
 
「配列」のニブル分離は上位と下位の各4ビットを1バイトずつ格納します。結合は上位、下位の順に選び、各バイトは00～0Fの範囲に限ります。交換は同一バイト内の上位・下位を入れ替えます。

## 0.6.0
The cartridge artwork is embedded in the Windows icon and Qt resources. The active ROM, ZIP and binary tabs use blue, teal and purple respectively.
The table distinguishes size + CRC32 + SHA-1 matches from CRC-only records and filename guesses. Double-click to view the title, CMC family, matching set names, database flags and hashes. Filename guesses do not authorize automatic conversion.
 
暗号化時は「暗号化」を選ぶと出力形式が表示されます。通常は種類別の単一ファイルです。MAME / FBNeo、WinKawaks は同梱DBに対象セットの分割情報がある場合に使用できます。分割できない場合は警告付きで単一出力します。CRC・SHA-1相違はログで確認してください。分割出力は個別ファイルで、ZIP変換のレシピは従来通りです。
 
English: Select Encrypt to choose a single file per region or individual database-named chips. Unsupported layouts fall back to a single file with a warning. Check the log for chip mismatches. ZIP conversion is unchanged.

## 0.5.0
Ctrl+O opens files. Double-click a file for details. Right-click to copy hashes or remove entries from the list. Delete never deletes files on disk. Ctrl+A selects all rows. Drag selected rows in manual mode or Binary tools. In automatic mode the region checkboxes determine what is processed. Use Settings for themes or to reset preferences. Log export creates a new UTF-8 file.

一覧のダブルクリックで詳細、右クリックでハッシュのコピーと一覧からの除外ができます。Deleteは元ファイルに影響しません。自動変換の対象はチェックボックスで指定します。手動設定とバイナリツールでは選択行をドラッグして並べ替えられます。

For a locally built Windows package, run NRT.exe in the complete local-portable folder. Keep recipes.json beside the executable. Language, output path and window geometry are saved in NRT.ini when writable. No ROM or BIOS files included.

## 0.4.2
Use the included recipes.json. The romTools entries define allowed titles and sizes. Select a single decrypted, merged C for extraction. Select both C and S for insertion. The tool checks the stored S before saving. M1 checks compare keys, not emulator output. Unknown files cannot always be identified by content.
 
## 日本語
「バイナリツール」→「ROM」で、復号・結合済みCを1本選択します。S格納時は Ctrl でCとSの2本を選択します。順番は自動判別します。容量はタイトルに連動します。タイトルが未選択の場合は一覧から指定してください。自動識別できないデータでは、復号済みかどうかを容量だけで区別できません。
 
FBNeo M1互換性診断は復号済みM1のキーを照合します。アケアカネオジオの修正対象は251・254・255のみです。修正後の再診断に合格した場合だけ別ファイルに保存します。実際の画面表示や起動を保証する機能ではありません。

右上で日本語を選択。ファイル一覧は3タブで共通です。別のゲームを開く前にクリアしてください。フォルダ追加は直下のみです。

- ROM変換　登録済みのROMを種類ごとに自動でまとめて処理。対象はチェックで切り替えます。未識別ファイルは自動処理から除外します。手動設定ではタイトル、種類、方向を選び、一覧から同一種類の行を選択します。複数行はCtrlまたはShiftで選択。並び順は表の上から下です。
- ZIP変換　mslug5 / ms5pcb または svc / svcpcb / svcpcba の1セットを読み込み、出力先のセット名を選択します。基板向けのBIOSは追加可能です。不足時は警告後に続行できます。svcpcbの互換Pは実基板とSHA-1が異なります。MVS出力にはBIOSを含みません。
- バイナリツール　基本・ROM・配列から処理を選択。容量と開始位置は16進数。S格納は平文Cの後にS、BSwapは最後に設定TXTを選択。BIOS生成はROM内です。
- 既存の同名ZIPは上書きせず別フォルダに保存。出力先を開くボタンで結果を確認できます。

## Quick start
Drop one game at a time. Clear before switching games. All tabs share the input list.
- ROM conversion: identified regions only. Use Manual settings to select rows of one type in table order. Unknown files are excluded from automatic jobs.
- ZIP conversion: select an available target. Metal Slug 5 and SVC board conversions are ZIP-only. Add BIOS if needed. A compatible svcpcb P has a different SHA-1. MVS sets require neogeo.zip separately.
- Binary tools: choose a category and select rows. Sizes and offsets are hexadecimal. Put S after plain C for insertion, and TXT last for BSwap. BIOS generation is under ROM.
- Validation: --test, --smoke, --verify-ms5, --verify-ms5-mvs, --verify-svc or --verify-rom. Verification commands take an input ZIP and existing output directory.
 
## Build

Qt6 Core, Widgets, Concurrent, minizip (classic API), zlib, CMake 3.18+, GCC. On Ubuntu install qt6-base-dev libminizip-dev zlib1g-dev. Run from the source root. Windows MSYS2 MinGW64 can add -G "MinGW Makefiles" to the configure line.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j 4
    ctest --test-dir build --output-on-failure
    python portable.py build dist

The last command stages a local build. Do not assume that dependency notices or source delivery are complete. See START-JA.txt.

## Authors and references

- scrap_a, Neo-CMC v3.3, based on MAME 0.200. See engine/README.txt. Original CLI excluded from the release. engine/api.cpp adapts dispatch to checked in-memory buffers. Original BSwap.c excluded from the release.
- しげる氏 (Shigeshigeru), M1 embedding port and MVS/JAMMA layout reference, used with permission reported by the user. IQ_132 and FBNeo for the M1 XOR method.
  - https://github.com/Shigeshigeru/Neo_cmc_xordata.py
  - https://github.com/Shigeshigeru/MAKE-CROM-MVS-to-JAMMA
  - https://note.com/shigeshigeru/n/n6fa35443b5df
  - https://note.com/shigeshigeru/n/ne3dc6926a236
- MAME neogeo.cpp / neopcb.cpp. PCB permutations adapted from BSD-3-Clause code, copyright Bryan McPhail, Ernesto Corvi, Andrew Prime, Zsolt Vasvari. See BSD.txt.
  - https://github.com/mamedev/mame/tree/master/src/mame/snk
  - https://github.com/finalburnneo/FBNeo/tree/master/src/burn/drv/neogeo
  - https://winkawaks.org/roms/neogeo/index.htm
  - https://milkchoco.info/



## 0.7.0 • Binary tools
BSwap examples use synthetic offsets 00–0F. Colors track bytes across the built-in mappings. EVEN starts at offset 0, ODD at 1. Reverse changes file order. Custom TXT has no diagram.
Inspect compares two selected rows in table order at equal offsets, including any unmatched tail. A dash denotes an absent byte. Hex samples show up to eight bytes per range. Find padding scans one selected file for uninterrupted 00 or FF runs (default minimum 256 decimal bytes). A match is a candidate, not proof of unused space. Neither operation edits files. End offsets are inclusive. Totals cover all ranges; display and clipboard include the first 4096.
