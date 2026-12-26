# NeoGeo ROM Toolkit (NRT)

Neo GeoのROMを識別・変換・比較するデスクトップツールです。

[Windows x64 版をダウンロード](https://github.com/alhumbra/NeoGeo-ROM-Toolkit/releases) · [ROM変換](#rom変換) · [ZIP変換](#zip変換) · [バイナリツール](#バイナリツール) · [English](#quick-start)

## Windowsで起動する

1. [Releases](https://github.com/alhumbra/NeoGeo-ROM-Toolkit/releases) の **Assets** から `NRT-win64-alpha.zip` をダウンロードします。
2. ZIPをフォルダーごと展開し、`NRT.exe` を起動します。`recipes.json`、DLL、サブフォルダーは移動せず、そのまま使用してください。
3. 画面右上で「日本語」を選びます。

ROM・BIOSは付属しません。使用する権利のあるデータを用意し、原本を保管してコピーで作業してください。

## ファイルを開く

1. 1タイトル分のファイルをドラッグ＆ドロップするか、`Ctrl+O` で開きます。フォルダーを追加した場合は直下のファイルだけを読み込みます。
2. 一覧の行をダブルクリックして、タイトル、容量、CRC32、SHA-1を確認します。ファイル名だけで推定されたデータは自動変換の対象外です。
3. 目的に合うタブを選び、出力先を指定して処理を実行します。完了後は出力先を開き、ログに警告やハッシュの不一致がないか確認します。

読み込み上限は1ファイル128 MiB、一覧全体で1,024ファイル・512 MiBです。ZIP内の項目は1回の読み込みで合計4,096件までです。

**ファイル一覧は3つのタブで共通です。** 別のタイトルを開く前に一覧をクリアしてください。

| 操作 | 方法 |
| --- | --- |
| 複数行を選択 | `Ctrl` または `Shift` を押しながらクリック |
| 全行を選択 | `Ctrl+A` |
| ハッシュをコピー | 行を右クリック |
| 一覧から除外 | `Delete`。ディスク上のファイルは残ります |
| 処理順を変更 | 手動設定またはバイナリツールで選択行をドラッグ |

## ROM変換

**自動変換**では、処理するROMの種類にチェックを入れます。識別済みで変換に対応する種類だけが処理されます。

**手動設定**では、タイトル、ROMの種類、変換方向を指定し、同じ種類の行を選択します。一覧の上から順に処理されるので、必要に応じて並べ替えてください。

SMA搭載タイトルのPを自動で復号するときは、同じ版のPと対応する256 KiBのSMAを1本だけ用意してください。別の版のPを混ぜると処理が止まります。

「暗号化」を選ぶと出力形式を指定できます。

- **単一ファイル**では、ROMの種類ごとに1ファイルを出力します。
- **MAME / FBNeo・WinKawaks**では、データベースの分割情報に従ってチップごとに個別ファイルを出力します。分割できない場合は警告を表示し、単一ファイルを出力します。

## ZIP変換

1. 次のいずれかのグループから、変換元のZIPを1セットだけ開きます。
   - メタルスラッグ5　`mslug5` / `ms5pcb`
   - SVC　`svc` / `svcpcb` / `svcpcba`
2. 出力先のセット名と形式を選びます。初期設定は **FBNeo / MAME** です。
3. 基板向けに必要なBIOSを追加し、出力先を指定して変換します。同名のZIPがある場合は別のフォルダーを指定してください。

| 出力形式 | 基板向けBIOS | 共通ファイル |
| --- | --- | --- |
| FBNeo / MAME | `sp-4x.sp1` | `sfix.sfix`、`000-lo.lo` |
| WinKawaks 1.65 | `sp-s2.sp1` | `sfix.sfix`、`000-lo.lo` |

BIOSが不足していても警告後に続行できますが、不足分は出力に含まれません。MVS出力では `neogeo.zip` を別途用意してください。`svcpcb` の互換Pは実基板のPとSHA-1が異なります。

## ROM監査

監査画面でFBNeo、MAME、WinKawaksのDAT欄を選び、「DAT読込」から手元のNeo Geo用DATを登録します。監査用の識別DBとDATは付属しません。ファイルを読み込み、対象セットを選ぶと、SHA-1一致とCRC32・容量一致を区別して確認できます。「リネーム → ZIP」は一致したファイルを別のZIPに出力します。

XML形式のDATはUTF-8（BOMあり・なし）またはUS-ASCIIに対応します。ClrMameProはUTF-8とBOMなしの従来のLatin-1、WinKawaks RomCenter 2.00は従来の区切りとUTF-8の区切りに対応します。同じRomCenterファイルで区切り方式を混在させないでください。

## バイナリツール

「基本」「ROM」「配列」から処理を選びます。容量と開始位置は16進数で指定します。

### Sの抽出・格納

「ROM」でタイトルを確認し、自動識別されない場合は手動で指定します。

- **抽出**するには、復号・結合済みのCを1本選びます。
- **格納**するには、`Ctrl` を押しながら復号・結合済みのCとSを選びます。順序は自動判別されます。

通常分割と交互分離では、出力ファイル数が4,096以下になるように分割サイズを指定してください。

### BSwapで分割・結合する

1. 「BSwap」で分割または結合を選び、列と方式を指定します。
2. 表の順にファイルを並べます。逆順レーンには「ファイル順を反転」を使います。
3. 外部設定を使う場合は、設定TXTを一覧の最後に置き、処理単位を指定します。

色付きの配列図は説明用の例です。実際の入力データは表示しません。

### ニブルを分離・結合する

「配列」で分離すると、上位・下位の各4ビットをそれぞれ1バイトに格納します。結合時は上位、下位の順に選び、各バイトが `00`～`0F` の範囲にあることを確認してください。「交換」は同じバイト内の上位と下位を入れ替えます。

### ファイルを比較する

比較する2行を選ぶと、同じ位置のバイトと長さの異なる末尾を比較できます。対応するバイトがない箇所は `-` で表示されます。空き領域を探すときは1行を選択し、`00` または `FF` の連続区間を検索します。検出した区間が未使用とは限りません。

## コマンドで往復変換を確認する

暗号化された入力ZIPと、まだ存在しない結果ファイル名を指定します。WindowsのPowerShellでは、展開先のフォルダーで次のように実行します。

```powershell
.\NRT.exe --verify-roundtrip INPUT.zip NEW_REPORT.txt
$LASTEXITCODE
```

終了コードが `0` で、結果ファイルの各行が `OK/0` で終わることを確認します。差分ZIP単体で確認できるのは、収録されたチップだけです。

## Quick start

1. Download `NRT-win64-alpha.zip` from [Releases](https://github.com/alhumbra/NeoGeo-ROM-Toolkit/releases), extract the entire archive and run `NRT.exe`. Keep `recipes.json` and the DLLs in place. Use copies of your own files. ROMs and BIOS files are not included.
2. Drop one game's files into the window or press `Ctrl+O`. Double-click a row to check its identity and hashes. Clear the shared list before switching games.
3. Choose **ROM conversion** for encryption or decryption, **ZIP conversion** for Metal Slug 5 or SVC board sets, or **Binary tools** for splitting, joining and comparing files.
4. Select an output folder, run the operation and check the log for warnings. In manual mode, drag rows into processing order before running.

Each file may contain up to 128 MiB. The input list accepts up to 1,024 files and 512 MiB in total. Each import can scan up to 4,096 ZIP entries. For automatic SMA program decryption, use matching P chips and exactly one 256 KiB SMA from the same revision.

<details>
<summary>ライセンスと出典 / Credits and licenses</summary>

[NOTICE.txt](NOTICE.txt) · [COPYING](COPYING) · [BSD.txt](BSD.txt) · [Neo-CMC README](engine/README.txt)

NeoGeo ROM Toolkit is based on **Neo-CMC v3.3**, originally developed by **ScrapA (scrap_a)**. [Original article](http://blog.livedoor.jp/scrap_a/archives/37910430.html) · [GitHub](https://github.com/scrap-a)

NRT GUI and additional tools by [alhumbra](https://milkchoco.info/). The unmodified Neo-CMC README is available in About and in engine/README.txt (README.txt in the portable folder).

BSwap presets from [mameconv](https://milkchoco.info/archives/14455#toc_id_1) by alhumbra.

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

</details>
