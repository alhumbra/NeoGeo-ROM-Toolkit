// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#pragma once
// Keep fields in UI order: English | Japanese | Simplified Chinese | Traditional Chinese.
namespace msg {
inline constexpr const char *kSplitNibbles =
    "Split nibbles|ニブル分離（上位・下位）|拆分半字节|分離半位元組";
inline constexpr const char *kJoinNibbles =
    "Join nibbles|ニブル結合（上位＋下位）|合并半字节|合併半位元組";
inline constexpr const char *kSwapNibbles =
    "Swap nibbles|ニブル交換（上位↔下位）|交换半字节|交換半位元組";
inline constexpr const char *kExtractSFromDecryptedC =
    "Extract S from Decrypted C|復号済CからS抽出|从已解密C提取S|從已解密C擷取S";
inline constexpr const char *kInsertSIntoDecryptedC =
    "Insert S into Decrypted C|復号済CにS格納・差し替え|写入或替换已解密C中的S|寫入或替換已解密C中的S";
inline constexpr const char *kFBNeoM1CompatibilityCheck =
    "FBNeo M1 Compatibility Check|FBNeo M1互換性診断|FBNeo M1兼容性检查|FBNeo M1相容性診斷";
inline constexpr const char *kACANEOGEOM1FixByShigeshigeru =
    "ACANEOGEO M1 Fix by Shigeshigeru|アケアカネオジオ M1修正・しげるさん|ACANEOGEO M1修复・しげる|ACANEOGEO M1修復・しげる";
inline constexpr const char *kJoinKOF2003PROMs =
    "Join KOF2003 P-ROMs|KOF2003 P-ROM結合|合并KOF2003 P-ROM|合併KOF2003 P-ROM";
inline constexpr const char *kSplitKOF2003PROM =
    "Split KOF2003 P-ROM|KOF2003 P-ROM分割|拆分KOF2003 P-ROM|分割KOF2003 P-ROM";
inline constexpr const char *kByteSwap16Bit =
    "Byte swap (16-bit)|バイトスワップ（16bit）|字节交换（16位）|位元組交換（16位元）";
inline constexpr const char *kJoinFiles =
    "Join files|ファイル結合|合并文件|合併檔案";
inline constexpr const char *kInterleave =
    "Interleave|インターリーブ（交互結合）|交错合并|交錯合併";
inline constexpr const char *kSeparate =
    "Separate|セパレート（交互分離）|交错拆分|交錯分離";
inline constexpr const char *kReplaceAtOffset =
    "Replace at offset|バイナリ差し替え（位置指定）|指定位置替换|指定位置替換";
inline constexpr const char *kGenerateBIOSSp4xSp1 =
    "Generate BIOS sp-4x.sp1|BIOS生成 sp-4x.sp1|生成BIOS sp-4x.sp1|產生BIOS sp-4x.sp1";
inline constexpr const char *kPadFile =
    "Pad file|ダミーフィル|填充文件|填充檔案";
inline constexpr const char *kCreateDummyFile =
    "Create dummy file|ダミーファイル生成|生成占位文件|建立虛擬檔案";
inline constexpr const char *kOneFileToHighAndLowFiles =
    "One file to high and low files, each the same size.|1本を上位・下位の2本に分離。各出力は元と同容量です。|拆分高低位，各与原文件等长。|拆分高低位，各與原檔等長。";
inline constexpr const char *kSelectHighThenLowEqualSize00 =
    "Select high then low, equal size, 00–0F only.|上位、下位の順に同容量の2本を選択。各バイトは00～0F。|先高后低，等长，仅00–0F。|先高後低，等長，僅00–0F。";
inline constexpr const char *kSwap4BitHalvesOfEachByte =
    "Swap 4-bit halves of each byte.|1本の各バイトで上下4ビットを交換します。|交换每字节高低4位。|交換每個位元組的高低4位。";
inline constexpr const char *kReadSFromTheEndOfOne =
    "Read S from the end of one decrypted C.|復号済Cの末尾から指定容量のSを抽出します。|从已解密C末尾提取指定大小的S。|從已解密C尾端擷取指定大小的S。";
inline constexpr const char *kSelectDecryptedCThenSReplacesThe =
    "Select decrypted C, then S. Replaces the tail.|復号済C、Sの順に並べて選択。Cの末尾を更新します。|依次选择已解密C和S，替换C末尾。|依序選擇已解密C和S，替換C尾端。";
inline constexpr const char *kCompareOneDecryptedM1WithTheTitle =
    "Compare one decrypted M1 with the title key.|復号済M1と選択タイトルのキーを比較します。|比较解密M1与游戏密钥。|比較解密M1與遊戲金鑰。";
inline constexpr const char *kFixOneDecryptedM1ForIDs251 =
    "Fix one decrypted M1 for IDs 251, 254 or 255.|復号済M1の互換性を修正します。対象は251・254・255。|修复解密M1，支持251、254、255。|修復解密M1，支援251、254、255。";
inline constexpr const char *kSelectP1P2AndP3InOrder =
    "Select P1, P2 and P3 in order.|P1、P2、P3の順に並べて結合します。|按P1、P2、P3顺序合并。|依P1、P2、P3順序合併。";
inline constexpr const char *kSplitOne9MiBFileIntoP1 =
    "Split one 9 MiB file into P1–P3.|9 MiBのファイルをP1～P3に分割します。|将9 MiB文件拆为P1至P3。|將9 MiB檔案分為P1至P3。";
inline constexpr const char *kReverseEachBytePair =
    "Reverse each byte pair.|2バイトごとに順序を入れ替えます。|每两个字节交换。|每兩個位元組交換。";
inline constexpr const char *kCopyTheGivenLengthFromTheOffset =
    "Copy the given length from the offset.|開始位置から指定バイト数を切り出します。|从偏移处截取指定长度。|從偏移處擷取指定長度。";
inline constexpr const char *kAppendSelectedFilesInTableOrder =
    "Append selected files in table order.|表の上から順にそのまま連結します。|按表格顺序直接合并。|依表格順序直接合併。";
inline constexpr const char *kSplitOneFileIntoEqualParts =
    "Split one file into equal parts.|指定容量で均等に分割します。割り切れる容量を指定してください。|按指定大小均分，必须整除。|按指定大小均分，必須整除。";
inline constexpr const char *kAlternateTwoFilesIn1ByteUnits =
    "Alternate two files in %1-byte units.|2ファイルを%1バイトずつ交互に結合します。|每%1字节交错合并两个文件。|每%1位元組交錯合併兩個檔案。";
inline constexpr const char *kSeparateAlternating1ByteUnitsSizePer =
    "Separate alternating %1-byte units. Size per output.|%1バイトずつ交互に分離。容量は出力1本分です。|每%1字节交错拆分，指定单个输出大小。|每%1位元組交錯拆分，指定單個輸出大小。";
inline constexpr const char *kReplaceBytesInFile1WithFile =
    "Replace bytes in file 1 with file 2 at the offset. Size stays fixed.|1本目の指定位置から2本目の内容に差し替えます。全体の容量は変わりません。|在指定位置用第二个文件覆盖第一个文件中的数据，大小不变。|在指定位置用第二個檔案覆蓋第一個檔案中的資料，大小不變。";
inline constexpr const char *kPlaceTheTXTLastUse0For =
    "Place the TXT last. Use 0 for bit units.|設定TXTを最後に配置。容量0でビット単位に切り替えます。|配置TXT放最后，0为位单位。|設定TXT放最後，0為位元單位。";
inline constexpr const char *kSelectOneFileExtendItsEndTo =
    "Select one file. Extend its end to the total size.|1本選択。指定した合計容量まで末尾を埋めます。|选择一个文件，填充末尾至指定总大小。|選擇一個檔案，填充末端至指定總大小。";
inline constexpr const char *kNoInputNeededUseASimpleName =
    "No input needed. Use a simple name like dummy.bin.|入力不要。英数字のファイル名と拡張子を指定します。|无需输入文件。请指定英文文件名和扩展名。|無需輸入檔案。請指定英文檔名與副檔名。";
inline constexpr const char *kNoLayoutSavedAsOneFile =
    "No layout, saved as one file|分割定義なし。単一ファイルで保存|无分割定义，已保存单文件|無分割定義，已儲存單檔";
inline constexpr const char *kRoundTripOK =
    "Round trip OK|往復照合一致|往返一致|往返一致";
inline constexpr const char *kOriginalEncryptionAndDecryptionEngine =
    "Original encryption and decryption engine|暗号化・復号エンジン原作者|加解密引擎原作者|加解密引擎原作者";
inline constexpr const char *kNRTInterfaceAndExtensions =
    "NRT interface and extensions|NRTのGUI・拡張機能|NRT 界面与扩展|NRT 介面與擴充";
inline constexpr const char *kAcknowledgements =
    "Acknowledgements|謝辞・参考資料|致谢与参考|致謝與參考";
inline constexpr const char *kACANEOGEOM1Fix =
    "ACANEOGEO M1 fix|アケアカネオジオ M1修正|ACANEOGEO M1修复|ACANEOGEO M1修復";
inline constexpr const char *kMVSJAMMALayout =
    "MVS / JAMMA layout|MVS・JAMMA変換資料|MVS / JAMMA 转换|MVS / JAMMA 轉換";
inline constexpr const char *kCredits =
    "Credits|クレジット|制作人员|製作人員";
inline constexpr const char *kAboutNRT =
    "About NRT|NRTについて|关于 NRT|關於 NRT";
inline constexpr const char *kFileDetails =
    "File details|ファイル詳細|文件详情|檔案詳細資料";
inline constexpr const char *kCopy =
    "Copy|コピー|复制|複製";
inline constexpr const char *kFile =
    "File|ファイル|文件|檔案";
inline constexpr const char *kTitle =
    "Title|タイトル|游戏|遊戲";
inline constexpr const char *kIdentification =
    "Identification|照合結果|识别|識別";
inline constexpr const char *kDatabase =
    "Database|登録情報|数据库|資料庫";
inline constexpr const char *kNeoCMCV33OriginalEngineBy =
    "Neo-CMC v3.3  ·  Original engine by ScrapA|Neo-CMC v3.3  ·  原作者 ScrapA|Neo-CMC v3.3  ·  原作者 ScrapA|Neo-CMC v3.3  ·  原作者 ScrapA";
inline constexpr const char *kSettings =
    "Settings|設定|设置|設定";
inline constexpr const char *kAbout =
    "About|NRTについて|关于|關於";
inline constexpr const char *kSaveLog =
    "Save log|ログ保存|保存日志|儲存紀錄";
inline constexpr const char *kAddInputFiles =
    "Add input files|入力ファイルを追加|添加输入文件|加入輸入檔案";
inline constexpr const char *kClearListOnlyFilesArePreserved =
    "Clear list only. Files are preserved.|一覧だけをクリアします。元ファイルは残ります。|仅清空列表，保留文件。|僅清空清單，保留檔案。";
inline constexpr const char *kShowOrHideHashColumns =
    "Show or hide hash columns|ハッシュ列の表示切り替え|显示或隐藏哈希列|顯示或隱藏雜湊欄";
inline constexpr const char *kCreditsOriginalREADMEAndLicenses =
    "Credits, original README and licenses|謝辞・原作者のREADME・ライセンス|致谢、原版说明及许可|致謝、原版說明及授權";
inline constexpr const char *kROMConversion =
    "ROM conversion|ROM変換|ROM 转换|ROM 轉換";
inline constexpr const char *kZIPConversion =
    "ZIP conversion|ZIP変換|ZIP 转换|ZIP 轉換";
inline constexpr const char *kBinaryTools =
    "Binary tools|バイナリツール|二进制工具|二進位工具";
inline constexpr const char *kBasic =
    "Basic|基本|基本|基本";
inline constexpr const char *kInspect =
    "Inspect|解析|分析|分析";
inline constexpr const char *kLayout =
    "Layout|配列|排列|排列";
inline constexpr const char *kFilesZIP =
    "＋ Files / ZIP|＋ ファイル / ZIP|＋ 文件 / ZIP|＋ 檔案 / ZIP";
inline constexpr const char *kFolder =
    "Folder|フォルダ|文件夹|資料夾";
inline constexpr const char *kClear =
    "Clear|クリア|清空|清空";
inline constexpr const char *kDropFilesOrAZIPHere =
    "Drop files or a ZIP here|ここにファイルやZIPをドロップ|拖放文件或 ZIP 到此处|將檔案或 ZIP 拖放至此";
inline constexpr const char *kFile2 =
    "File|ファイル名|文件名|檔名";
inline constexpr const char *kState =
    "State|状態|状态|狀態";
inline constexpr const char *kSize =
    "Size|容量|大小|大小";
inline constexpr const char *kMatch =
    "Match|照合|比对|比對";
inline constexpr const char *kEncryptedOutput =
    "Encrypted output|暗号化時の出力形式|加密输出|加密輸出";
inline constexpr const char *kSingleFilePerRegion =
    "Single file per region|種類ごとに1ファイル|每类单文件|每類單檔";
inline constexpr const char *kUnavailableLayoutsFallBackToASingle =
    "Unavailable layouts fall back to a single file.|分割定義がない場合は警告付きで単一出力します。|无定义时输出单文件并警告。|無定義時輸出單檔並警告。";
inline constexpr const char *kAuto =
    "Auto|自動|自动|自動";
inline constexpr const char *kManualSettings =
    "Manual settings|手動設定|手动设置|手動設定";
inline constexpr const char *kBIOSCommonROMs =
    "＋ BIOS / common ROMs|＋ BIOS・共通ROMを追加|＋ BIOS 和共用 ROM|＋ BIOS 和共用 ROM";
inline constexpr const char *kOutput =
    "Output|出力先|输出目录|輸出目錄";
inline constexpr const char *kChooseWhenRunning =
    "Choose when running|実行時に選択|运行时选择|執行時選擇";
inline constexpr const char *kOpenOutput =
    "Open output|出力先を開く|打开目录|開啟目錄";
inline constexpr const char *kLog =
    "Log|ログ|日志|紀錄";
inline constexpr const char *kBytes =
    "Bytes|容量|大小|大小";
inline constexpr const char *kOffset =
    "Offset|開始位置|偏移|偏移";
inline constexpr const char *kRandom =
    "Random|ランダム|随机|隨機";
inline constexpr const char *kSizePresets =
    "Size presets|容量プリセット|预设容量|預設容量";
inline constexpr const char *kFileName =
    "File name|ファイル名|文件名|檔名";
inline constexpr const char *kWorking =
    "Working…|処理中…|处理中…|處理中…";
inline constexpr const char *kDetails =
    "Details|詳細表示|详情|詳細資料";
inline constexpr const char *kCopy2 =
    "Copy |コピー  |复制 |複製 ";
inline constexpr const char *kSelectAll =
    "Select all|すべて選択|全选|全選";
inline constexpr const char *kRemoveFromList =
    "Remove from list|一覧から除外|从列表移除|從清單移除";
inline constexpr const char *kSystemTheme =
    "System theme|OSに合わせる|跟随系统|跟隨系統";
inline constexpr const char *kLight =
    "Light|ライト|浅色|淺色";
inline constexpr const char *kDark =
    "Dark|ダーク|深色|深色";
inline constexpr const char *kResetPreferences =
    "Reset preferences|設定を初期化|重置设置|重設設定";
inline constexpr const char *kResetLanguageThemeWindowSizeAndOutput =
    "Reset language, theme, window size and output path?|言語・テーマ・画面サイズ・出力先を初期化しますか？|重置语言、主题、窗口大小和输出路径？|重設語言、主題、視窗大小及輸出路徑？";
inline constexpr const char *kChooseANewWritableFilename =
    "Choose a new, writable filename.|書き込み可能な場所に新しい名前で保存してください。|请选择可写的新文件名。|請選擇可寫入的新檔名。";
inline constexpr const char *kAnalysisFailed =
    "Analysis failed|解析失敗|分析失败|分析失敗";
inline constexpr const char *kCompatiblePWithDifferentSHA1 =
    "Compatible P with different SHA-1|互換PのSHA-1は実基板と異なります|兼容 P 的 SHA-1 不同|相容 P 的 SHA-1 不同";
inline constexpr const char *kMissingBIOSForAudit =
    "Missing BIOS for audit|ROM監査に必要なBIOSが不足|缺少校验 BIOS|缺少驗證 BIOS";
inline constexpr const char *kContinue =
    "Continue?|続行しますか？|继续？|繼續？";
inline constexpr const char *kCheckDirectionOrHashContinue =
    "Check direction or hash. Continue?|方向またはハッシュを確認して続行しますか？|确认方向或哈希后继续？|確認方向或雜湊後繼續？";
inline constexpr const char *kApplyManualSettingsToSelectedRows =
    "Apply manual settings to selected rows?|選択行に手動設定を適用しますか？|使用手动设置？|使用手動設定？";
inline constexpr const char *kFixThisDecryptedACANEOGEOM1ANew =
    "Fix this decrypted ACANEOGEO M1? A new file will be created.|アケアカネオジオの復号済M1を修正して別ファイルに保存しますか？|修复已解密ACANEOGEO M1并另存？|修復已解密ACANEOGEO M1並另存？";
inline constexpr const char *kNibbleInputExceeds0FNoOutput =
    "Nibble input exceeds 0F. No output.|入力に0Fを超える値があります。保存を中止しました。|输入超出0F，未保存。|輸入超出0F，未儲存。";
inline constexpr const char *kSaved =
    "Saved  |保存完了  |已保存  |已儲存  ";
inline constexpr const char *kWarning =
    "Warning  |警告  |警告  |警告  ";
inline constexpr const char *kProcessingFailed =
    "Processing failed|処理に失敗しました|处理失败|處理失敗";
inline constexpr const char *kCheckTheInputTypeSizeOrderAnd =
    "Check the input type, size, order and output directory.|ファイル形式・容量・並び順と出力先を確認してください。|请检查格式、大小、顺序和目录。|請檢查格式、大小、順序與目錄。";
inline constexpr const char *kSelectGame =
    "Select game|タイトルを選択|选择游戏|選擇遊戲";
inline constexpr const char *kFiles =
    " files| ファイル| 个文件| 個檔案";
inline constexpr const char *kLoadOneMS5OrSVCZIP =
    "Load one MS5 or SVC ZIP|MS5 または SVC のZIPを1つ追加|载入一个 MS5 或 SVC ZIP|載入一個 MS5 或 SVC ZIP";
inline constexpr const char *kMissing =
    "Missing|不足|缺失|缺少";
inline constexpr const char *kCompatiblePSHA1Differs =
    "Compatible P • SHA-1 differs|互換Pを生成 • SHA-1相違|兼容 P • SHA-1 不同|相容 P • SHA-1 不同";
inline constexpr const char *kUseNeogeoZipSeparately =
    "Use neogeo.zip separately|neogeo.zip は別途使用|另需 neogeo.zip|另需 neogeo.zip";
inline constexpr const char *kUseZIPConversionForPCBSets =
    "Use ZIP conversion for PCB sets.|基板版はZIP変換を使用してください。|基板请使用 ZIP 转换。|基板請使用 ZIP 轉換。";
inline constexpr const char *kLoadOneGame =
    "Load one game.|タイトルを1つに絞ってください。|请载入一个游戏|請載入一個遊戲";
inline constexpr const char *kConvertible =
    " convertible| 件が変換対象| 项可转换| 項可轉換";
inline constexpr const char *kUnknownROMsRequireManualSettings =
    "Unknown ROMs require manual settings.|未識別ROMは手動設定で指定できます。|未知 ROM 请手动设置|未知 ROM 請手動設定";
inline constexpr const char *kByROMType =
    "By ROM type|種類別に自動判定|按类型自动判断|依類別自動判定";
inline constexpr const char *kSelectRowsInInputOrder =
    "Select rows in input order.|一覧で対象行を順番に選択|按顺序选择输入行|依序選取輸入列";
inline constexpr const char *kTotalOutputSize =
    "Total output size|出力後の合計容量|输出总大小|輸出總大小";
inline constexpr const char *kReplaceSInANewCopyOf =
    "Replace S in a new copy of C.|CのコピーにSを格納します。元のCは変更しません。|在C副本中替换S。|在C副本中替換S。";
inline constexpr const char *kSelectEqualSizes =
    "Select equal sizes.|同じ容量の2本を選択してください。|请选择等长文件。|請選擇等長檔案。";
inline constexpr const char *kMinimumRun =
    "Minimum run  |最小連続長  |最小长度  |最小長度  ";
inline constexpr const char *kSelectTwoFilesCompareOffsetsIncludingExtra =
    "Select two files. Compare offsets including extra bytes.|2本を選択。末尾の余りも含め、同じ位置のバイトを比較します。|选择两个文件，比较相同偏移和尾部。|選擇兩個檔案，比較相同偏移與尾端。";
inline constexpr const char *kSelectOneFileMinimumRunOf00 =
    "Select one file. Minimum run of 00 or FF (bytes). Candidates only.|1本を選択。00 または FF の最小連続長をバイトで指定します。検出結果は候補です。|选择一个文件，设置连续 00 或 FF 的最小长度，仅供参考。|選擇一個檔案，設定連續 00 或 FF 的最小長度，僅供參考。";
inline constexpr const char *kConversion =
    "Conversion|変換設定|转换设置|轉換設定";
inline constexpr const char *kOutputSet =
    "Output set|変換先|输出目标|輸出目標";
inline constexpr const char *kTools =
    "Tools|ツール|工具|工具";
inline constexpr const char *kCreateZIP =
    "Create ZIP|ZIPを作成|生成 ZIP|建立 ZIP";
inline constexpr const char *kRunTool =
    "Run tool|実行する|执行|執行";
inline constexpr const char *kConvertROMs =
    "Convert ROMs|変換開始|开始转换|開始轉換";
inline constexpr const char *kGenerate =
    "Generate|生成|生成|產生";
inline constexpr const char *kDragRowsToReorderDoubleClickFor =
    "Drag rows to reorder. Double-click for details.|ドラッグで並べ替え、ダブルクリックで詳細表示。|拖动排序，双击查看详情。|拖曳排序，雙擊查看詳情。";
inline constexpr const char *kDoubleClickForDetailsRowSelectionDoes =
    "Double-click for details. Row selection does not change automatic conversion.|ダブルクリックで詳細表示。選択行は自動変換に影響しません。|双击查看详情。行选择不影响自动转换。|雙擊查看詳情。選取列不影響自動轉換。";
inline constexpr const char *kUnknown =
    "Unknown|未登録|未注册|未登錄";
inline constexpr const char *kMatch2 =
    "Match|一致|一致|一致";
inline constexpr const char *kCRCOnly =
    "CRC only|CRCのみ|仅CRC|僅CRC";
inline constexpr const char *kEncrypted =
    "Encrypted|暗号化済|已加密|已加密";
inline constexpr const char *kPlain =
    "Plain|平文|明文|明文";
inline constexpr const char *kInferred =
    "Inferred|推定|推测|推測";
inline constexpr const char *kPlain2 =
    "Plain ?|復号済？|已解密？|已解密？";
inline constexpr const char *kEncrypted2 =
    "Encrypted ?|暗号化済？|已加密？|已加密？";
inline constexpr const char *kHashDiffers =
    "Hash differs|ハッシュ相違|哈希不符|雜湊不符";
inline constexpr const char *kSizeDiffers =
    "Size differs|容量相違|大小不符|大小不符";
inline constexpr const char *kBinaryComparison =
    "Binary comparison|バイナリ比較|二进制比较|二進位比較";
inline constexpr const char *kFindPadding =
    "Find padding|ダミー領域検出|填充区域检测|填充區域偵測";
inline constexpr const char *kCandidates1B =
    "Candidates ≥ %1 B|候補 ≥ %1 B|候选 ≥ %1 B|候選 ≥ %1 B";
inline constexpr const char *kDifferent =
    "Different|不一致|不同|不同";
inline constexpr const char *kIdentical =
    "Identical|完全一致|完全一致|完全一致";
inline constexpr const char *k1Ranges2B =
    "    %1 ranges   /   %2 B|    %1 区間   /   %2 B|    %1 段   /   %2 B|    %1 段   /   %2 B";
inline constexpr const char *kFirst4096RangesShown =
    "First 4096 ranges shown|先頭4096区間のみ表示|仅显示前4096段|僅顯示前4096段";
inline constexpr const char *kStart =
    "Start|開始|开始|開始";
inline constexpr const char *kLastByte =
    "Last byte|終了（含む）|末字节|末位元組";
inline constexpr const char *kLengthB =
    "Length (B)|長さ (B)|长度 (B)|長度 (B)";
inline constexpr const char *kClose =
    "Close|閉じる|关闭|關閉";
inline constexpr const char *kCopyTable =
    "Copy table|表をコピー|复制表格|複製表格";
inline constexpr const char *kInput =
    "Input|入力|输入|輸入";
inline constexpr const char *kOutput2 =
    "Output|出力|输出|輸出";
inline constexpr const char *kExampleHEX =
    "Example · HEX|配置例 · HEX|示例 · HEX|範例 · HEX";
inline constexpr const char *kAutoGenerated =
    "Auto-generated|自動生成済み|已自动生成|已自動產生";
inline constexpr const char *kVerified =
    "Verified|照合済み|已验证|已驗證";
inline constexpr const char *kMismatchExcluded =
    "Mismatch · excluded|不一致・除外|不匹配・排除|不符・排除";
inline constexpr const char *kOptionalForExportMissingFilesMayFail =
    "Optional for export. Missing files may fail audit.|不足していても出力できます。ROM監査ではエラーになる場合があります。|缺少时可导出，校验可能失败。|缺少時可匯出，校驗可能失敗。";
inline constexpr const char *kSOffset =
    "S offset|格納開始位置|起始偏移|起始位置";
inline constexpr const char *kSelectASupportedTitle =
    "Select a supported title.|対応タイトルを選択してください。|请选择支持的游戏。|請選擇支援的遊戲。";
inline constexpr const char *kSelectMergedDecryptedCAndSTogether =
    "Select merged decrypted C and S together (Ctrl).|結合済みの復号CとSをCtrlで同時選択してください。|按Ctrl选择合并解密C和S。|按Ctrl選取合併解密C及S。";
inline constexpr const char *kSelectOneMergedDecryptedCFile =
    "Select one merged decrypted C file.|結合済みの復号Cを1本選択してください。|选择一个合并解密C文件。|選取一個合併解密C檔案。";
inline constexpr const char *kSelectOneDecryptedM1 =
    "Select one decrypted M1.|復号済M1を1本選択してください。|选择一个已解密M1。|選取一個已解密M1。";
inline constexpr const char *kTitleMismatchCheckTheFileAndGame =
    "Title mismatch. Check the file and game.|タイトルが一致しません。選択ファイルとタイトルを確認してください。|游戏不匹配，请检查选择。|遊戲不符，請確認選取內容。";
inline constexpr const char *kCheckFileTypeExpected =
    "Check file type. Expected |ファイルの種類を確認してください。必要な種類  |请检查文件类型，需要 |請檢查檔案類型，需要 ";
inline constexpr const char *kWrongROMTypeExpected =
    "Wrong ROM type. Expected |ROMの種類が異なります。必要な種類  |需要的类型 |需要的類型 ";
inline constexpr const char *kEncryptedDecryptInROMConversionFirst =
    "Encrypted. Decrypt in ROM conversion first.|暗号化済みです。先にROM変換で復号してください。|请先在ROM转换中解密。|請先在ROM轉換中解密。";
inline constexpr const char *kRequired =
    " required | 必要容量 | 需要 | 需要 ";
inline constexpr const char *kSelected =
    " / selected | ／ 選択中 | / 已选 | / 已選 ";
inline constexpr const char *kKeyAlreadyMatchesNoFixNeeded =
    "Key already matches. No fix needed.|キーは一致しています。修正不要です。|密钥已匹配，无需修复。|金鑰已符合，無需修復。";
inline constexpr const char *kNoUsableM1PatchSpaceCheckThe =
    "No usable M1 patch space. Check the input.|修正領域が使用中です。元の復号済M1を確認してください。|修复区域已占用。|修復區域已使用。";
inline constexpr const char *kRecheckedAfterFix =
    "Rechecked after fix|修正後の再診断|修复后复查|修復後複查";
inline constexpr const char *kFBNeoM1Check =
    "FBNeo M1 check|FBNeo M1互換性診断|FBNeo M1检查|FBNeo M1診斷";
inline constexpr const char *kExpected =
    "Expected |期待キー  |预期密钥 |預期金鑰 ";
inline constexpr const char *kActual =
    "   Actual |   算出キー  |   实际密钥 |   實際金鑰 ";
inline constexpr const char *kKeyMatches =
    "Key matches.|正常。キーが一致しています。|密钥一致。|金鑰相符。";
inline constexpr const char *kMismatchFBNeoGraphicsMayBeCorrupted =
    "Mismatch. FBNeo graphics may be corrupted.|キー不一致。FBNeoで画面が化ける可能性があります。|密钥不符，FBNeo可能显示异常。|金鑰不符，FBNeo可能顯示異常。";
inline constexpr const char *kSplit =
    "Split|分割|拆分|分割";
inline constexpr const char *kJoin =
    "Join|結合|合并|合併";
inline constexpr const char *kExternalTXT =
    "External TXT|外部TXTを使用|外部TXT|外部TXT";
inline constexpr const char *kReverseFileOrder =
    "Reverse file order|ファイル順を反転|反转文件顺序|反轉檔案順序";
inline constexpr const char *kInput123OutputS =
    "Input %1 / %2   →   %3 output(s)|選択 %1 / 必要 %2 本   →   出力 %3 本|输入 %1 / %2 → 输出 %3|輸入 %1 / %2 → 輸出 %3";
inline constexpr const char *kUnchangedByteOrder =
    "Unchanged byte order|並び替えなし（等倍コピー）|原样复制|原樣複製";
inline constexpr const char *kSwapEachBytePair =
    "Swap each byte pair|2バイト単位で順序を交換|按双字节交换|按雙位元組交換";
inline constexpr const char *kInterleaveUnit1B =
    "Interleave unit %1 B|交互配置の単位 %1 バイト|交错单位 %1 B|交錯單位 %1 B";
inline constexpr const char *kEachOutput =
    "Each output |出力1本あたり |每个输出 |每個輸出 ";
inline constexpr const char *kCheckSizesAndAlignment =
    "Check sizes and alignment|同じ容量で処理単位の倍数にしてください。|请检查大小和对齐|請檢查大小和對齊";
inline constexpr const char *kEncrypt =
    "Encrypt|暗号化|加密|加密";
inline constexpr const char *kDecrypt =
    "Decrypt|復号|解密|解密";
inline constexpr const char *kExtractSFromPlainC =
    "Extract S from plain C|平文CからS抽出|从明文C提取S|從明文C提取S";
inline constexpr const char *kInsertSIntoPlainC =
    "Insert S into plain C|平文CにS格納・差し替え|替换明文C中的S|替換明文C中的S";
inline constexpr const char *kM1CheckPlain =
    "M1 check (plain)|M1診断（平文）|检查M1（明文）|檢查M1（明文）";
inline constexpr const char *kM1FixShigeshigeru =
    "M1 fix • Shigeshigeru|M1修正・しげる氏|修复M1・しげる|修復M1・しげる";
inline constexpr const char *kJoinP1P3 =
    "Join P1–P3|P1–P3 結合|合并P1–P3|合併P1–P3";
inline constexpr const char *kSplitP1P3 =
    "Split P1–P3|P1–P3 分割|拆分P1–P3|拆分P1–P3";
inline constexpr const char *kSwapBytes16Bit =
    "Swap bytes • 16 bit|16bitバイト交換|16位字节交换|16位元組交換";
inline constexpr const char *kCutRange =
    "Cut range|指定範囲の切り出し|截取范围|擷取範圍";
inline constexpr const char *kConcatenate =
    "Concatenate|順次結合|顺序合并|依序合併";
inline constexpr const char *kSplitBySize =
    "Split by size|指定サイズ分割|按大小拆分|按大小拆分";
inline constexpr const char *kCMVSSvcpcb =
    "C • MVS → svcpcb|C • MVS → svcpcb|C • MVS → svcpcb|C • MVS → svcpcb";
inline constexpr const char *kCMVSPCB4 =
    "C • MVS → PCB (4)|C • MVS → PCB (4)|C • MVS → PCB (4)|C • MVS → PCB (4)";
inline constexpr const char *kCPCBMVS =
    "C • PCB → MVS|C • PCB → MVS|C • PCB → MVS|C • PCB → MVS";
inline constexpr const char *kCSvcpcbSvcpcba =
    "C • svcpcb → svcpcba|C • svcpcb → svcpcba|C • svcpcb → svcpcba|C • svcpcb → svcpcba";
inline constexpr const char *kCSvcpcbaSvcpcb =
    "C • svcpcba → svcpcb|C • svcpcba → svcpcb|C • svcpcba → svcpcb|C • svcpcba → svcpcb";
inline constexpr const char *kInterleaveByte =
    "Interleave • byte|交互結合・1バイト|交错合并・1字节|交錯合併・1位元組";
inline constexpr const char *kInterleaveWord =
    "Interleave • word|交互結合・2バイト|交错合并・2字节|交錯合併・2位元組";
inline constexpr const char *kSeparateByte =
    "Separate • byte|交互分離・1バイト|交错拆分・1字节|交錯拆分・1位元組";
inline constexpr const char *kSeparateWord =
    "Separate • word|交互分離・2バイト|交错拆分・2字节|交錯拆分・2位元組";
inline constexpr const char *kReplaceAtOffset2 =
    "Replace at offset|指定位置に差し替え|按偏移替换|依偏移替換";
inline constexpr const char *kBSwapSplitTXT =
    "BSwap split + TXT|BSwap 分割＋設定TXT|BSwap 拆分＋配置TXT|BSwap 拆分＋設定TXT";
inline constexpr const char *kBSwapJoinTXT =
    "BSwap join + TXT|BSwap 結合＋設定TXT|BSwap 合并＋配置TXT|BSwap 合併＋設定TXT";
inline constexpr const char *all[] = {
    kSplitNibbles,
    kJoinNibbles,
    kSwapNibbles,
    kExtractSFromDecryptedC,
    kInsertSIntoDecryptedC,
    kFBNeoM1CompatibilityCheck,
    kACANEOGEOM1FixByShigeshigeru,
    kJoinKOF2003PROMs,
    kSplitKOF2003PROM,
    kByteSwap16Bit,
    kJoinFiles,
    kInterleave,
    kSeparate,
    kReplaceAtOffset,
    kGenerateBIOSSp4xSp1,
    kPadFile,
    kCreateDummyFile,
    kOneFileToHighAndLowFiles,
    kSelectHighThenLowEqualSize00,
    kSwap4BitHalvesOfEachByte,
    kReadSFromTheEndOfOne,
    kSelectDecryptedCThenSReplacesThe,
    kCompareOneDecryptedM1WithTheTitle,
    kFixOneDecryptedM1ForIDs251,
    kSelectP1P2AndP3InOrder,
    kSplitOne9MiBFileIntoP1,
    kReverseEachBytePair,
    kCopyTheGivenLengthFromTheOffset,
    kAppendSelectedFilesInTableOrder,
    kSplitOneFileIntoEqualParts,
    kAlternateTwoFilesIn1ByteUnits,
    kSeparateAlternating1ByteUnitsSizePer,
    kReplaceBytesInFile1WithFile,
    kPlaceTheTXTLastUse0For,
    kSelectOneFileExtendItsEndTo,
    kNoInputNeededUseASimpleName,
    kNoLayoutSavedAsOneFile,
    kRoundTripOK,
    kOriginalEncryptionAndDecryptionEngine,
    kNRTInterfaceAndExtensions,
    kAcknowledgements,
    kACANEOGEOM1Fix,
    kMVSJAMMALayout,
    kCredits,
    kAboutNRT,
    kFileDetails,
    kCopy,
    kFile,
    kTitle,
    kIdentification,
    kDatabase,
    kNeoCMCV33OriginalEngineBy,
    kSettings,
    kAbout,
    kSaveLog,
    kAddInputFiles,
    kClearListOnlyFilesArePreserved,
    kShowOrHideHashColumns,
    kCreditsOriginalREADMEAndLicenses,
    kROMConversion,
    kZIPConversion,
    kBinaryTools,
    kBasic,
    kInspect,
    kLayout,
    kFilesZIP,
    kFolder,
    kClear,
    kDropFilesOrAZIPHere,
    kFile2,
    kState,
    kSize,
    kMatch,
    kEncryptedOutput,
    kSingleFilePerRegion,
    kUnavailableLayoutsFallBackToASingle,
    kAuto,
    kManualSettings,
    kBIOSCommonROMs,
    kOutput,
    kChooseWhenRunning,
    kOpenOutput,
    kLog,
    kBytes,
    kOffset,
    kRandom,
    kSizePresets,
    kFileName,
    kWorking,
    kDetails,
    kCopy2,
    kSelectAll,
    kRemoveFromList,
    kSystemTheme,
    kLight,
    kDark,
    kResetPreferences,
    kResetLanguageThemeWindowSizeAndOutput,
    kChooseANewWritableFilename,
    kAnalysisFailed,
    kCompatiblePWithDifferentSHA1,
    kMissingBIOSForAudit,
    kContinue,
    kCheckDirectionOrHashContinue,
    kApplyManualSettingsToSelectedRows,
    kFixThisDecryptedACANEOGEOM1ANew,
    kNibbleInputExceeds0FNoOutput,
    kSaved,
    kWarning,
    kProcessingFailed,
    kCheckTheInputTypeSizeOrderAnd,
    kSelectGame,
    kFiles,
    kLoadOneMS5OrSVCZIP,
    kMissing,
    kCompatiblePSHA1Differs,
    kUseNeogeoZipSeparately,
    kUseZIPConversionForPCBSets,
    kLoadOneGame,
    kConvertible,
    kUnknownROMsRequireManualSettings,
    kByROMType,
    kSelectRowsInInputOrder,
    kTotalOutputSize,
    kReplaceSInANewCopyOf,
    kSelectEqualSizes,
    kMinimumRun,
    kSelectTwoFilesCompareOffsetsIncludingExtra,
    kSelectOneFileMinimumRunOf00,
    kConversion,
    kOutputSet,
    kTools,
    kCreateZIP,
    kRunTool,
    kConvertROMs,
    kGenerate,
    kDragRowsToReorderDoubleClickFor,
    kDoubleClickForDetailsRowSelectionDoes,
    kUnknown,
    kMatch2,
    kCRCOnly,
    kEncrypted,
    kPlain,
    kInferred,
    kPlain2,
    kEncrypted2,
    kHashDiffers,
    kSizeDiffers,
    kBinaryComparison,
    kFindPadding,
    kCandidates1B,
    kDifferent,
    kIdentical,
    k1Ranges2B,
    kFirst4096RangesShown,
    kStart,
    kLastByte,
    kLengthB,
    kClose,
    kCopyTable,
    kInput,
    kOutput2,
    kExampleHEX,
    kAutoGenerated,
    kVerified,
    kMismatchExcluded,
    kOptionalForExportMissingFilesMayFail,
    kSOffset,
    kSelectASupportedTitle,
    kSelectMergedDecryptedCAndSTogether,
    kSelectOneMergedDecryptedCFile,
    kSelectOneDecryptedM1,
    kTitleMismatchCheckTheFileAndGame,
    kCheckFileTypeExpected,
    kWrongROMTypeExpected,
    kEncryptedDecryptInROMConversionFirst,
    kRequired,
    kSelected,
    kKeyAlreadyMatchesNoFixNeeded,
    kNoUsableM1PatchSpaceCheckThe,
    kRecheckedAfterFix,
    kFBNeoM1Check,
    kExpected,
    kActual,
    kKeyMatches,
    kMismatchFBNeoGraphicsMayBeCorrupted,
    kSplit,
    kJoin,
    kExternalTXT,
    kReverseFileOrder,
    kInput123OutputS,
    kUnchangedByteOrder,
    kSwapEachBytePair,
    kInterleaveUnit1B,
    kEachOutput,
    kCheckSizesAndAlignment,
    kEncrypt,
    kDecrypt,
    kExtractSFromPlainC,
    kInsertSIntoPlainC,
    kM1CheckPlain,
    kM1FixShigeshigeru,
    kJoinP1P3,
    kSplitP1P3,
    kSwapBytes16Bit,
    kCutRange,
    kConcatenate,
    kSplitBySize,
    kCMVSSvcpcb,
    kCMVSPCB4,
    kCPCBMVS,
    kCSvcpcbSvcpcba,
    kCSvcpcbaSvcpcb,
    kInterleaveByte,
    kInterleaveWord,
    kSeparateByte,
    kSeparateWord,
    kReplaceAtOffset2,
    kBSwapSplitTXT,
    kBSwapJoinTXT,
};
} // namespace msg
