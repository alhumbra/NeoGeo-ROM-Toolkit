◇ソフト名：neo-cmc.exe
◇ソフトの説明：NEOGEO NEO-CMCによるCROM,VROM,MROM,SROM,PROMのencrypt/decryptを行う。
◇使用環境：windows / コマンドプロンプトで動作を確認
◇ビルド環境：Visual Studio 2019
◇ベースソース：mame 0.200よりソースを拝借し、該当部分を複製・改変しています。
https://github.com/mamedev/mame

◇ライセンス：ベースソースのライセンス（GPLv2）に従います。

◇使い方
  neo-cmc.exe in.bin size[Byte] out.bin encflag titleID functionflag
    in.bin:     入力ファイル
    size:       入出力ファイルのサイズ[Byte] (0の場合は入力ファイルのサイズが設定される)
    out.bin:    出力ファイル
    encflag:    0:デコードする   1:エンコードする
    titleID:    ゲームごとに設定されるID（ROMファイル名からわかる。KOF2000のM-ROMならば257-m1.m1なのでIDは257）
    functionflag:  'C':C-ROM / 'V':V-ROM / 'M':M-ROM / 'S':S-ROM / 'P':P-ROM

◇備考
  サブセットで暗号化・復号方法が変わる場合には、サブセットの対応文字列を末尾に追加します。
  
  garouhの場合例）
    neo-cmc.exe p-rom.dec 1 p-rom.enc 1 253 P h
  
  対応セット：garouh/mslug3a/kof2003h

◇注意事項
  ・ネオジオミニ(国内版、インターナショナル版)、ネオジオアーケードスティックプロに含まれないものはあまり動作確認していません。
  ・sizeは基本的に0で良いですが、P-ROMなどで暗号化後と復号後でサイズが違う場合などに両者で大きい方のサイズを指定してください。
  ・市販の暗号化されたROMの復号に使用すると技術的保護手段の回避にあたり、著作権法に違法となる可能性があります。
    復号ではなく暗号化に使うか、自身で暗号化したROMの復号への使用にとどめてください。

◇連絡先
scrap_a
http://blog.livedoor.jp/scrap_a/


◇更新履歴
V3.3 : 2024/09/15
  ・M-ROMの暗号化・復号で、サイズが128KB、256KBの時に失敗していた問題を修正
  ・P-ROM/V-ROMの暗号化・復号で、非対応タイトルを入力したときのエラー表示を分かりやすく変更

V3.2 : 2024/09/08
  ・コードが非効率だったので微修正(動作結果には変更なし)

V3.1 : 2024/09/07
  ・samsho5(ID=270)のP-ROM暗号化にバグがあったのを修正（Thanks しげるさん）
  ・kof98(ID=242)のP-ROM暗号化・復号が漏れていたため対応
  ・コマンドの例が適切でなかったので修正
  ・軽微なバグ（メモリの解放漏れ）を修正
  ・バージョン表記を追加

V3.0 : 2024/09/02
  ・M-ROM/P-ROMの暗号化・復号に対応。
  ・NEOGEO Arcade Stick PRO収録タイトル限定から、任意タイトルで動作する様に変更
  ・上記と合わせて実行方法（引数）を変更
  ・以上により、mame 0.200のソースに記載されている正規ROMには全て対応したつもり（動作は未確認）

v2.0 : 2021/05/08
  ・S-ROMの暗号化・復号に対応

v1.0 : 2020/05/02
  ・初版。NEOGEO Arcade Stick PROのC-ROM/V-ROMのみに対応
