# Phase 3B 計画：日本版の骨格（`YsIandII_JP`、実 BIOS 必須の流れ、機能はすべて無効）

- 作成日：2026-11-20。対象ブランチ：`feature/japanese-disc-support`（`910d89c`、PCERecomp はフォークの `2e86f2c`）
- **本書は計画である。** コード・CMake・試験は変更していない。実装は、5 章の質問への回答とユーザーの承認を得てから行う。
- 元にした文書：`01_profile_design.md`（profile 層、決定 P1〜P13）、`02_build_layout.md`（6 章の段階表、4.3 の試験）、
  `03_disc_analysis.md`（日本版の値、12 章の R2-1〜R2-7）、`review_portability/05_host_layer_design.md`（3 章の app_id、5 章の `.rc`）、
  `review_portability/09_m2_rom_paths_editions.md`（M2-3、M2-4）、`review_portability/06_m1_host_skeleton.md`（M1-5）。
- 表記：[C] 確認済み、[A] 推測、[U] 不明。**日本版の値は本書に書かない**（`03` の章を参照する）。

---

## 1. 目的と終了条件

`02` の 6 章の定義：**`profile_jp.c`（identity・BIOS の方針のみ、機能はすべて NULL）、`YsIandII_JP`、BIOS 必須の流れ、
無効な機能のログとメニュー、ROM 不要の試験**。

終了条件（すべて満たしたら止まる）：

| # | 条件 |
|---|---|
| E1 | 日本版の実行ファイル `YsIandII_JP` が macOS と Windows の両方でビルドできる（ROM がない構成では定義されない） |
| E2 | `YsIandII_JP` は起動時に、版が `jp` であることと、無効な機能を 1 行ずつログに出す。オプションメニューでは、それらの項目が灰色になる |
| E3 | 日本版の起動には実 BIOS が要る：ini の `bios_file`。なければファイル選択。BIOS がないときは、はっきりした文で止まる |
| E4 | 日本版のディスクの扱いは、5 章 Q1 の決定どおり（受け付ける／明示の文で拒否する）。北米版の流れは何も変わらない |
| E5 | 北米版の試験：本数、名前、合格と skip の件数が 3B の前と同じ（macOS と Windows） |
| E6 | 日本版の ROM 不要の試験（4 章 3B-7）が合格する。ROM がある環境では、起動の煙試験（3B-0）が合格する |
| E7 | 無効な機能の表（`review_jp/05_jp_disabled_features.md`、新設）が、ログの出力と一致する |
| E8 | PCERecomp に Ys のものが入っていない（上流の規則）。版の分岐が `runtime/app`・`main.c` に散らばっていない（作業規則 v2 の 8） |

**3B でしないこと**（3C・3D の範囲）：
- `games/ys_jp/disc.toml` と生成 C（再コンパイル）
- フック・RAM・装備の値を入れて機能を有効にすること
- 日本版のセッション、カバレッジ、Geargrafx との比較

---

## 2. 前提と今の状態

| 項目 | 状態 | 3B への影響 |
|---|---|---|
| M2（北米版だけの `ys_edition()`） | macOS で確認済み。Windows の確認（M2-1、M2-2、W1〜W8）は**待ち** | 3B の CMake は M2 の形の上に足す。先に Windows の確認を終えたい |
| M3（macOS で北米版のゲーム本体をビルド・試験） | **未着手** | フェーズ順（CLAUDE.md）では、M3 → 3A → 3B。`YsIandII_JP` を macOS で動かす（E1）には、M3 で `main.c` と SDL の macOS ビルドが通っている必要がある |
| Phase 3A（profile の骨格と北米版の値の移行） | **未着手**（`runtime/profile/` はまだない [C]） | 3B は 3A の `ys_profile.h`・`profile_usa.c`・`profile_report.c` の上に `profile_jp.c` を足す。**3A なしでは 3B の主要部は作れない** |
| `pce_trace` の macOS ビルド | できる [C]（M2） | R2-1（System Card 3.0 の起動）は M3 を待たずに確かめられる（3B-0） |
| `roms/jp`、`roms/bios/syscard3.pce` | 置いてある [C]（`03` の 3.1・8.1） | 日本版の ROM がある試験を macOS で動かせる |
| `main.c` の `host_paths_init("YsRecomp")` | 「版の app id は profile から（Phase 3B）」のコメントあり [C]（`runtime/main.c:2547`） | 3B-4 で profile の値に替える |

→ **順序の案**：
- 3B-0（R2-1 の確認）と 3B-1（CMake・ツールの版の受け皿）は、M3 と 3A の前にも進められる。
- 3B-2 以降は、3A の後に行う。

順序は 5 章 Q7 で決めていただきます。

---

## 3. 作るもの（設計は `01`・`02` のとおり。ここでは場所だけ）

| 区分 | ファイル・ターゲット | 内容 |
|---|---|---|
| profile | `runtime/profile/profile_jp.c`（新規） | `identity`（`edition_id "jp"`、`app_id`・ini 名 `YsIandII_JP`、タイトル `Ys I & II (Japan)`、英語の文言）。`bios`：`required = 1`。`disc`：Q1 による。ほかのサブ構造体はすべて NULL |
| CMake | `cmake/ys_edition.cmake` | `ys_rom_file(YS_JP_CUE …)`、`ys_rom_file(YS_JP_BIOS …)`（既定のファイル名は Q3）。`ys_edition(ID jp …)` の呼び出し。`disc.toml` がない版は生成 C を作らない（`02` の 2.2 の `EXISTS GAME_DIR/disc.toml`）。試験名の接尾辞（Q2）。`PROFILE`・`EQUIP none`・`EXE`・`TRACE`・`PTRACE` の引数（M2-3） |
| 実行ファイル | `YsIandII_JP` | `runtime/main.c` ＋ `pce_app` ＋ `ys_profile_jp` ＋ `equip_none.c`。生成 C がないので、ゲームのコードは**インタプリタで動く**（Q6） |
| 資源 | `runtime/host/win/app.rc.in`（`ysrecomp.rc` から）、`Info.plist.in`（macOS、M3 で作る形に合わせる） | 製品名と実行ファイル名を `configure_file` で版ごとに入れる（M1-5）。アイコンは Q4 |
| BIOS の流れ | `runtime/main.c` | `--bios` と「プレイヤーの流れ」の結び付きを切り離す（`01` の 6.2）。ini の `bios_file`、`SDL_ShowOpenFileDialog`。照合する値は Q5。北米版の動作（BIOS なしが既定）は変えない |
| ログとメニュー | `profile_report.c`（3A で作る）、`runtime/app/menu.c` | 無効な機能を 1 行ずつ。メニューの該当項目を灰色にして選べなくする（`menu.c:530` に灰色の行の描き方がある [C]） |
| セッション | `runtime/main.c:487-488` | ヘッダーに `# edition: <id>`。再生で版が違えば拒否（ツール側の `editions.session_edition` は M2 で済み [C]） |
| ツール | `tools/editions.py` に `jp` を足す。`build.ps1`・`scripts/build.sh` の `PLANNED` から `jp` を外す。M2-4 の 6 本（`equip_preview.py`、`equip_ice_preview.py`、`run_app_start_test.py`、`run_launcher_test.py`、`run_package_test.py`、`make_icon.py`）に版の引数 | 既定は `usa` のまま（今のコマンドがそのまま動く） |
| パッケージ | `make_package.py --edition jp`、`package/README_jp.txt` | `dist/YsIandII_JP/`、`.zip`。README に「System Card が必要」（P1） |
| 文書 | `review_jp/05_jp_disabled_features.md`（新規）、CLAUDE.md の版の節 | 無効な機能の表（E7） |

---

## 4. 段階（各段の終わりに試験と Windows の確認手順を付けて止まる）

| 段 | 内容 | 試験（macOS） | Windows | 前提 |
|---|---|---|---|---|
| **3B-0** | **R2-1：PCERecomp で System Card 3.0 と日本版のディスクが起動するか**。`pce_trace --frame --bios syscard3.pce <JP cue> N` で数か所の画像と、`FAILED` の行や未実装の CD の行が出ないことを見る。BIOS のタイトル画面からゲームのタイトルまで。U11（`region_japan` は 0 のまま）も同時に見る。PCERecomp の変更が要るとわかったら、**変えずに止めて報告** | 煙試験 `jp_boot_ysjp`（案）：決めたフレームで止まらずに走り、BIOS の画面とゲームの画面が出る（画像の要約値ではなく、`FAILED` の有無と VDC の表示状態で判定。期待値の決め方は 3B-0 の結果を見て提案する） | 同じ試験 | `pce_trace` のみ（M3 不要） |
| 3B-1 | CMake とツールの受け皿：`YS_JP_CUE`・`YS_JP_BIOS`、`ys_edition(ID jp …)`（disc.toml がないので生成 C と多くの試験は定義されない）、ラベル `jp`、`editions.py` の `jp`、`build.*` の `jp` を使えるようにする | 北米版の試験の定義が前と同じ（M2 と同じ比べ方）。`-L jp` の試験は 3B-0 の煙試験だけ | `-TestAll` の本数と結果が前と同じ | M2 の Windows の確認 |
| 3B-2 | `profile_jp.c`（identity・BIOS・NULL）と `ys_profile_jp`。依存の規則の試験（`01` の 9 章の grep）を `host_layers` と同じ形で quick に足す | 規則の試験。profile が 2 つ混ざるとリンクが失敗すること（意図した失敗）を一度だけ手で確かめる | 同じ | 3A |
| 3B-3 | `YsIandII_JP` のターゲット（インタプリタのみ）、`.rc` のテンプレート、`host_paths_init` に profile の `app_id` | `YsIandII_JP --version`（案）が `edition jp` を出す試験 | `.rc` の確認（`tools/ci/check_rc.py`）とアイコンの埋め込み | 3B-2、M3（macOS で `main.c` がビルドできること） |
| 3B-4 | 起動ログ（`ys_profile_report`）とメニューの灰色 | 無効な機能の一覧がログに出る試験（ROM 不要）。メニューは `app_tests` の形で、項目が選べないことを確かめる | 同じ | 3B-3 |
| 3B-5 | BIOS 必須の流れ（ini の `bios_file`、ファイル選択、BIOS がないときの文） | 合成の小さな CUE（ROM 由来のデータなし）と、BIOS なしの ini で、決めた文で止まる試験 | 同じ。ダイアログは手で 1 回 | 3B-3 |
| 3B-6 | ディスクの扱い（Q1）とセッションの版（`# edition:`、違う版の拒否） | 合成 CUE で拒否の文。版の違うセッションで拒否 | 同じ | 3B-5 |
| 3B-7 | M2-4 のツールの引数、パッケージ（`--edition jp`、README_jp）、`build.* --edition jp` | `--help` と引数の試験。パッケージは Windows のみ（macOS の `.app` は M3 の形に合わせる） | `-Package -Edition jp`、`app_package_ysjp`（案） | 3B-3 |
| 3B-8 | まとめ：E1〜E8 の確認、`05_jp_disabled_features.md`、CLAUDE.md の更新、Windows の確認手順（before／after） | 全試験 | 全試験と `-Edition` の 3 通り | すべて |

- 日本版の試験の名前は Q2 の接尾辞で作る。北米版の試験の名前と期待値は変えない（作業規則 v2 の 6）。
- 試験の期待値は、日本版を実際に動かして得た値だけを使う。何を確かめている値かも一緒に記録する。北米版の値は流用しない。

---

## 5. 始める前に決めていただくこと

**2026-11-20：ユーザーの回答は「全部推奨で」。Q1〜Q8 はすべて「案（推奨）」の列のとおりに決定。**

| ID | 質問 | 案（推奨） |
|---|---|---|
| Q1 | 日本版のディスクの識別値（`03` の 3.2 で確認済み）を **3B で `profile_jp.c` の `disc` に入れる**か、3C まで NULL（明示の文で拒否）にするか | **3B で入れる**。値は [C] で、3B-5 の BIOS の流れを本物のディスクで端から端まで確かめられる。入れないと `YsIandII_JP` はディスクを受け付けず、E3 を合成のデータでしか確かめられない |
| Q2 | 日本版の試験名の接尾辞（`02` の B2） | `_ysjp`（例 `jp_boot_ysjp`） |
| Q3 | `YS_JP_CUE`・`YS_JP_BIOS` の既定のファイル名 | `roms/jp/Ys I & II (Japan).cue`、`roms/bios/syscard3.pce`（今の置き場所 [C]。上流の場所はないので `roms/<版>/` だけを見る） |
| Q4 | 版ごとにアイコンの絵柄を分けるか（`05` の H4） | 3B では北米版と同じアイコン。分けるなら絵はユーザーが用意する |
| Q5 | 日本版の BIOS を照合するか（`YsBiosPolicy` の識別値） | 3.0 の CRC（`03` の 8.1）が違うときは**警告を出して続ける**（拒否はしない。ほかの吸い出しや版の 3.0 で動く可能性を残す）。照合しなかったことはログに出す |
| Q6 | 3B の `YsIandII_JP` を、生成 C なし（インタプリタのみ）でビルドしてよいか | **はい**。3C で disc.toml と生成 C ができたら、北米版と同じ形（再コンパイル）に替える。インタプリタで動くことは、3C のロックステップの基準にもなる [A] |
| Q7 | 順序：3B-0・3B-1 を M3・3A の前に行うか、フェーズ順どおり M3 → 3A → 3B にするか | **3B-0 だけを先に行う**（R2-1 は日本版の計画全体の前提で、PCERecomp の変更が要るかどうかを早く知りたい）。3B-1 以降はフェーズ順どおり |
| Q8 | `pce_runtime`（汎用の実行ファイル）にどの profile をリンクするか（`02` の B5） | 3A で決める（3B には影響しない）。3A の計画で提案する |

---

## 6. 危険と、起きたときの扱い

| ID | 危険 | 扱い |
|---|---|---|
| K1 | System Card 3.0 が PCERecomp で起動しない（追加 RAM、未実装の CD コマンド）[U] | 3B-0 で最初に確かめる。PCERecomp の変更が要るなら、変更せずに止めて報告する（変える場合はフォーク `DCTomoMD/PCERecomp` にブランチを作る） |
| K2 | インタプリタのみの `YsIandII_JP` が遅く、実時間で動かない [A] | 3B の試験は実時間に頼らない形にする（`--frame` の画像、ログ）。実時間で遊べるのは 3C 以降 |
| K3 | `main.c` の BIOS の流れの変更が北米版を変える | 北米版の `-TestAll`（Windows）と macOS の全試験で、前後の本数と結果が同じことを各段で確かめる（E5） |
| K4 | 版の分岐が `if (japanese)` の形で入り込む | 3B-2 の依存の規則の試験（grep）で止める |
| K5 | ROM・BIOS 由来のデータが試験や Git に入る（漢字フォントは BIOS 由来） | 合成 CUE は自分で作る。画像の期待値はハッシュではなく、状態で判定する。`games/ys_jp/` には 3B では何も入れない |
| K6 | ランチャーの効果音の取り出しと、ゲームのフォントによるメニューが、実 BIOS では動かない（`01` の 6.3） | 3B では無効のまま。ログと表に残す |

---

## 7. Windows で確かめること（各段の手順は段ごとに 09 と同じ形で書く）

- 北米版の 99 本：本数、名前、合格と skip が前と同じ（before は 3B を始める直前のコミット）
- `YsIandII_JP.exe` のビルド。`.rc` のテンプレートから作った製品名とアイコンの埋め込み
- `-Edition jp`・`-Edition usa`・`-Edition all` で選ばれる試験
- `-Package -Edition jp`：`dist\YsIandII_JP\`、`dist\YsIandII_JP.zip`
- BIOS のファイル選択のダイアログ（手で 1 回）

---

## 8. 3B で閉じる未解決の項目

| ID | 内容 | 3B の段 |
|---|---|---|
| R2-1 | System Card 3.0 の起動 | 3B-0 |
| U11 | `region_japan` の要否（起動試験で 0 のまま動くか） | 3B-0 |
| M2-3 | 日本版の変数、試験名・ターゲット名の引数化、`profile`・`EQUIP` の引数、`.rc`・パッケージの版ごとの名前 | 3B-1、3B-3、3B-7 |
| M2-4 | ツール 6 本の版の引数 | 3B-7 |
| M1-5 | `.rc` を版ごとのテンプレートにする | 3B-3 |
| B2 | 日本版の試験名の接尾辞 | Q2 |
| H4 | 版ごとのアイコン | Q4 |

3C 以降に残るもの：R2-2〜R2-7、U6・U7・U12・U13 の残り、`disc.toml` と生成 C、機能の有効化、日本版のセッション。

---

## 9. 3B-0 の結果（2026-11-20、macOS arm64、`pce_trace` のみ）

実行したこと（出力の画像と状態のファイルは作業用フォルダに置き、Git には入れていない）：

```
build/Release/pce_trace --frame --bios roms/bios/syscard3.pce "roms/jp/Ys I & II (Japan).cue" 3600 ... --every 120 ... --hashes ...
build/Release/pce_trace --frame --input tests/input/ys_game.txt --bios roms/bios/syscard3.pce "roms/jp/Ys I & II (Japan).cue" 9000 ... --every 300 ... --hashes ...
build/Release/pce_trace --frame --input tests/input/ys_game.txt --bios roms/bios/syscard3.pce "roms/jp/Ys I & II (Japan).cue" 6000 ... --dump-state ...
```

| 見たこと | 結果 | 状態 |
|---|---|---|
| ボタンなし 3600 フレーム | 終了コード 0。System Card 3.0 のタイトル画面（`VER. 3.00`）が出て、RUN を待つ点滅を 32 フレームごとに繰り返す | [C] |
| RUN を押す（北米版の試験と同じボタンの台本 `tests/input/ys_game.txt`）9000 フレーム | 終了コード 0、`FAILED` の行なし、CD の音楽 35.4 秒・ADPCM 3.9 秒。著作権の画面 → タイトル画面（Beginning / Continue）→ 新しいゲーム → 船の上の場面に進み、仮名と漢字の会話の窓が出る（BIOS のフォントで描かれる） | [C] |
| 6000 フレームの RAM | 日本版の GOLD の番地（`03` の 6.2 の [C]）に 1000、EXP の番地に 0。画面の `GOLD 01000`、`EXP 00000` と合う | [C]（番地の意味を実行で確かめた） |
| R2-1：PCERecomp で System Card 3.0 が起動するか | **起動する。PCERecomp の変更は不要**（少なくともゲームの最初の場面まで） | [C] |
| U11：`region_japan` | 0 のまま（どこからも設定されない）でゲームまで進む | [C]（この範囲で） |

**煙試験の案（`jp_boot_ysjp`。3B-1 で CMake の `YS_JP_CUE`・`YS_JP_BIOS` と一緒に作る。承認を得てから）**：
- 実行：`pce_trace --frame --input <ボタンの台本> --bios ${YS_JP_BIOS} ${YS_JP_CUE} 6000 <画像> --dump-state <状態>`
- 合格の条件（小さな Python スクリプトで判定。画像の要約値は使わない、6 章 K5）：
  1. 終了コード 0、`FAILED` の行がない
  2. `disc music played` が 0 秒より長い
  3. 状態の RAM で、日本版の GOLD の番地が 1000（新しいゲームの所持金。画面の表示と合うことを上で確かめた）
- ボタンの台本：`tests/input/ys_game.txt` はボタンだけの北米版のファイルなので、日本版用に同じ中身の
  `tests/input/ys_jp_boot.txt`（案）を作り、日本版で確かめたことをコメントに書く
- ROM がないときは 77（skip）。ラベル `jp`、`console`

---

## 10. 3B-1 の結果（2026-11-28、macOS arm64）：CMake とツールの受け皿

before（基準）は `8a1033d`。PCERecomp（`external/PCERecomp`、`76ab827`）は変更していない。roms/ は読み取りのみ。
表記：[C] macOS で実行して確かめた、[W] Windows の実機での確認待ち、[A] 推測。

### 10.1 変更の内容

| ファイル | 変更 |
|---|---|
| `CMakeLists.txt` | `ys_rom_file(YS_JP_CUE "Ys I & II (Japan).cue" jp … SUBFOLDER_ONLY)`、`ys_rom_file(YS_JP_BIOS "syscard3.pce" bios … SUBFOLDER_ONLY)`（Q3）。`ys_edition(ID jp … GAME_DIR games/ys_jp SUFFIX _ysjp BOOT_INPUT tests/input/ys_jp_boot.txt BOOT_FRAMES 6000 BOOT_RAM16 0x2C40=1000)`。`TESTS_CONSOLE` に `jp_boot_ysjp` |
| `cmake/ys_edition.cmake` | `ys_rom_file` に任意の引数 `SUBFOLDER_ONLY`（`roms/<フォルダ>/` だけを見る。北米版の呼び出しと表示は同じ）。`ys_edition` に `SUFFIX`・`BOOT_INPUT`・`BOOT_FRAMES`・`BOOT_RAM16`。`BOOT_INPUT` があれば煙試験 `<ID>_boot<SUFFIX>` を定義する。`GAME_DIR/disc.toml` がない版は、そこでラベルを付けて終わる（生成 C、実行ファイル、ほかの試験は定義されない）。ラベルを付ける部分は小さな関数 `ys_edition_label` にした（2 か所から呼ぶため）。`usa` 以外で `disc.toml` があると構成エラー（その下のターゲット名・試験名がまだ北米版のものなので。名前の引数化は 3B-3 以降）。北米版の本体（旧 48 行目より下）は 1 行も変えていない |
| `tools/trace/run_boot_test.py`（新規） | 煙試験。`pce_trace --frame --input <台本> --bios <BIOS> <cue> <フレーム> <画像> --dump-state <状態>` を動かし、(1) 終了コード 0 で `FAILED` の行がない、(2) `disc music played` が 0 秒より長い、(3) `--ram16 番地=値` ごとに、最後の状態の作業 RAM の 16 ビットの値が合う、を確かめる。ディスクか BIOS がなければ 77。画像は書くが判定に使わない（K5）。版を知らない（番地と値は呼び出す側が渡す） |
| `tests/input/ys_jp_boot.txt`（新規） | ボタンだけの台本（`ys_game.txt` と同じ押し方。`diff` で同じことを確かめた）。日本版で確かめたことをコメントに書いた（9 章） |
| `tools/editions.py` | `jp` を足した：`YsIandII_JP`・`ys_trace_jp`・`pce_trace_jp`・`games/ys_jp`（`02` の 2.2 の名前）、`YS_JP_CUE`・`YS_JP_BIOS`。`upstream_place=False`（CMake の `SUBFOLDER_ONLY` と同じ規則）。`PLANNED` は空にした |
| `build.ps1`、`scripts/build.sh` | `jp` を選べる（`available` に `jp`）。パッケージを作れる版は別の一覧（`packaged` = `usa`）：`-Package -Edition jp` は `Edition 'jp' has no player package yet (Phase 3B)` で止まり、`all` は北米版だけを作る |
| `CLAUDE.md` | 「roms/ の配置」と macOS の節の版の説明 |

決めたこと（質問せずに、文書の案のとおりにしたもの）：

- 煙試験の合格の条件は 9 章の案の 3 つ。GOLD の番地 `$2C40`（`03` の 6.2、[C]）と値 1000（9 章、[C]）は CMake の
  `ys_edition(ID jp …)` の引数に置いた。`profile_jp.c` はまだなく（3B-2）、3B では `reward` が NULL なので、試験の値の置き場は
  ここだけ。北米版の番地（`$2C41`）は使っていない。
- 煙試験は北米版と同じ `pce_trace` を使う（`ys_profile_usa` がリンクされている）。Ys のオプションを付けないので、拡張は
  エンジンのフックを入れない（`ys_trace_ext.c` の `ys_setup`：`on_instruction` を入れるのはオプションがあるときだけ [C]）。
  北米版の profile の値は読まれない。`pce_trace_jp` は profile ができてから（3B-2 以降）。
- ツール（`run_bios_check`・`check_all_sessions`・`run_perf_check`・`check_session`・`make_package`）は `--edition jp` を
  受け付けるが、日本版のセッション・実行ファイルがまだないので、ないものを言って終わる（10.3）。

### 10.2 北米版の試験の定義が前と同じこと（macOS、[C]）

M2（`review_portability/09` の 3 章）と同じく、CMake が書き出した `CTestTestfile.cmake` を比べた。今回は同じフォルダで
構成し直したので、そろえたのは CMake の行番号（`_BACKTRACE_TRIPLES`）だけ（別のフォルダで構成した場合は、ビルドのフォルダも）。

| 構成 | before（`8a1033d`） | after | 差 |
|---|---|---|---|
| 北米版あり・日本版あり（開発機の `build/`） | 100 本 | 101 本 | 増えたのは `jp_boot_ysjp` だけ。before にだけある行 0。after にだけある 12 行は、すべて `jp_boot_ysjp` の `add_test`・`set_tests_properties` と、それを囲む `if`〜`endif` |
| 北米版あり・日本版なし（`-DYS_JP_CUE=/nonexistent/…`） | 100 本 | 101 本 | 同じ（`jp_boot_ysjp` は定義され、実行すると 77） |
| 北米版なし・日本版あり（`-DYS_USA_CUE=/nonexistent/…`） | 33 本 | 34 本 | 同じ |
| 両方なし | 33 本 | 34 本 | 同じ |

- **北米版と共通の 100 本は、名前・順番・コマンド・属性（SKIP_RETURN_CODE、PASS/FAIL_REGULAR_EXPRESSION、TIMEOUT、
  RUN_SERIAL、ENVIRONMENT、ラベル）が 1 行も変わっていない。**
- ラベルの本数：`usa` 81、`jp` 1、`quick` 22、`console` 17 → 18、`recomp` 49、`history` 10、`package` 2。
- 構成の表示：`YS_JP_CUE: …/roms/jp/Ys I & II (Japan).cue (SHA-1 bdb25f76…)`、`YS_JP_BIOS: …/roms/bios/syscard3.pce
  (SHA-1 79f5ff55…)`（`03` の 8.1 の値と同じ）、`Edition jp: no disc map (…/games/ys_jp/disc.toml); only its boot test is defined`。

### 10.3 macOS で確かめたこと

| 確かめたこと | 結果 |
|---|---|
| ビルド（`scripts/build.sh`） | 警告 0、`Built.` [C] |
| `tools/check_layers.py --pcerecomp external/PCERecomp` | **OK** [C] |
| `jp_boot_ysjp` | 合格（7.4 秒）。`CD: disc music played 35.4 s; ADPCM played 3.9 s`、`RAM $2C40 (16 bits): 1000, expected 1000: ok` [C] |
| 煙試験がわざと違う値で落ちること | `--ram16 0x2C40=999` → `DIFFERENT`、失敗。北米版の番地 `0x2C41=1000` → 5123 で失敗。ボタンなしの 1200 フレーム → `the CD music did not play` で失敗。cue なし → 77 [C] |
| `ctest -LE history -j 4 --repeat until-pass:2` | **91 本のうち 90 本合格、skip 1 本（`perf_ys`）、失敗 0**（1107 秒）[C]。内訳：北米版と共通の 90 本は 89 本合格・`perf_ys` の skip（3B-1 の前と同じ）、日本版の `jp_boot_ysjp` が合格。やり直しになった試験はない。`app_prep_ys` は 1 回目で合格（142 秒） |
| `--edition` の 3 通り（`build.sh` が ctest に渡す引数と、`ctest -N` の本数） | 下の表 [C] |
| `scripts/build.sh --edition xx`／`--package --edition jp` | `Unknown edition`（2）／`Edition 'jp' has no player package yet (Phase 3B)`（2）[C] |
| ツールの `--edition jp` | `run_bios_check.py`：`no session found`（2）。`check_all_sessions.py`：`…/ys_trace_jp not found: build first`（1）。`make_package.py`：`no package for edition jp yet`（1）。`editions.get('xx')`：`unknown edition 'xx'; available: usa, jp`（2）[C] |
| `build.ps1` | pwsh がこの Mac にないので動かしていない [W] |

| `--edition` | `--test`（quick） | `--test-all` | `--test-hist` | `--package` の試験 |
|---|---|---|---|---|
| `all`（既定） | `-L quick`：22 本 | `-LE ^(history)$`：91 本（`jp_boot_ysjp` を含む） | `-L history`：10 本 | `-L package`：2 本 |
| `usa` | `-L quick -LE ^(jp)$`：22 本 | `-LE ^(history\|jp)$`：90 本（3B-1 の前と同じ） | `-L history -LE ^(jp)$`：10 本 | 2 本 |
| `jp` | `-L quick -LE ^(usa)$`：18 本（共通だけ） | `-LE ^(history\|usa)$`：20 本（共通 19 本と `jp_boot_ysjp`） | 0 本 | 0 本（その前に「まだない」で止まる） |

- 気づいたこと（3B-1 の範囲外、記録だけ）：日本版のディスクは、北米版の System Card 2.0 でも同じところまで進む
  （`run_boot_test.py` に 2.0 を渡すと合格する [C]）。煙試験は BIOS の版を確かめていない。BIOS の照合は 3B-5（Q5）。

### 10.4 Windows の実機での確認手順（保留：後日まとめて行う。`09` の 6 章と同じ形）

ROM と BIOS：北米版は今までどおり（`roms\` 直下に上流の名前）。日本版は `roms\jp\Ys I & II (Japan).cue`（と bin 43 本）、
`roms\bios\syscard3.pce` に置く（置かない場合、`jp_boot_ysjp` は 77 の skip になる。skip は合格ではない）。
before は `8a1033d`、after はブランチの先頭（3B-1 のコミットを含む）。サブモジュールはどちらも `76ab827`。
runtime の C は変えていないので、before のビルドを after に使い回してもよい（`Remove-Item build` は before の前だけ）。

```powershell
cd C:\work\YsRecomp
$env:Path = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;" + $env:Path
# before
git fetch; git checkout 8a1033d; git submodule update
Remove-Item -Recurse -Force build
.\build.ps1 *> b1_before_build.txt
ctest --test-dir build -C Release -N | Select-String "Total Tests"     # -> 100
ctest --test-dir build -C Release -N | Select-String "Test +#" | ForEach-Object { ($_ -split '\s+')[3] } | Set-Content b1_before_names.txt
Copy-Item build\CTestTestfile.cmake b1_before_ctest.cmake
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 *> b1_before_testall.txt
# after
git checkout feature/japanese-disc-support; git pull; git submodule update
.\build.ps1 *> b1_after_build.txt
cmake -S . -B build | Select-String "YS_|Edition" *> b1_after_config.txt
ctest --test-dir build -C Release -N | Select-String "Total Tests"     # -> 101
ctest --test-dir build -C Release -N -L jp | Select-String "Test +#|Total Tests"   # -> jp_boot_ysjp, 1
ctest --test-dir build -C Release -N | Select-String "Test +#" | ForEach-Object { ($_ -split '\s+')[3] } | Set-Content b1_after_names.txt
Compare-Object (Get-Content b1_before_names.txt) (Get-Content b1_after_names.txt)
Compare-Object ((Get-Content b1_before_ctest.cmake) -replace ' _BACKTRACE_TRIPLES "[^"]*"','') ((Get-Content build\CTestTestfile.cmake) -replace ' _BACKTRACE_TRIPLES "[^"]*"','') | Out-File b1_ctest_diff.txt
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 *> b1_after_testall.txt
ctest --test-dir build -C Release -R jp_boot_ysjp -V | Select-String "CD:|RAM|OK:|FAILED|skipped" *> b1_after_jp.txt
.\build.ps1 -TestAll -Edition usa *> b1_after_ed_usa.txt
.\build.ps1 -TestAll -Edition jp *> b1_after_ed_jp.txt
.\build.ps1 -Test *> b1_after_ed_all_quick.txt
.\build.ps1 -Package -Edition jp *> b1_after_pkg_jp.txt
.\build.ps1 -Package *> b1_after_pkg_all.txt
python tools\trace\run_bios_check.py --edition jp *> b1_after_tools.txt
git status --short
Select-String -Path b1_*.txt -Pattern "warning|tests passed|\*\*\*Failed|Not Run|Skipped|Total Tests|YS_|Edition|Package|Zip|Built|RAM|OK:|no session" |
  ForEach-Object { "$($_.Filename): $($_.Line.Trim())" } | Set-Content -Encoding utf8 b1_results.txt
```

| ID | 確かめること | 合格の条件 |
|---|---|---|
| W1 | 構成の表示 | `YS_USA_*` は前と同じ（`roms\` 直下）。`YS_JP_CUE: …/roms/jp/Ys I & II (Japan).cue (SHA-1 bdb25f76…)`、`YS_JP_BIOS: …/roms/bios/syscard3.pce (SHA-1 79f5ff55…)`、`Edition jp: no disc map …`（cue の SHA-1 は改行の違いで変わってもよい） |
| W2 | 試験の本数と名前 | before 100、after 101。名前の `Compare-Object` は `jp_boot_ysjp`（`=>`）の 1 行だけ |
| W3 | 試験の定義 | `b1_ctest_diff.txt` の行はすべて `=>` で、`jp_boot_ysjp` の行と `if(CTEST_CONFIGURATION_TYPE…`・`elseif`・`else()`・`endif()` だけ（`<=` の行がない） |
| W4 | 全試験（history 以外） | before 90 本、after 91 本。`jp_boot_ysjp` 以外の合格・skip・失敗が前後で同じ（skip は `perf_ys`）。after の `b1_after_build.txt` に `warning` の行がない |
| W5 | 煙試験 | `b1_after_jp.txt` に `RAM $2C40 (16 bits): 1000, expected 1000: ok` と `OK: the disc booted with the BIOS and reached the game`（macOS と同じ。日本版を置いていなければ `skipped`） |
| W6 | `-Edition` の 3 通り | `-TestAll -Edition usa`：90 本（`jp_boot_ysjp` が出ない）。`-TestAll -Edition jp`：20 本（`jp_boot_ysjp` を含み、`_ys` で終わる北米版の試験が出ない）。`-Test`（既定 `all`）：22 本 |
| W7 | パッケージ | `-Package -Edition jp` は `Edition 'jp' has no player package yet (Phase 3B)` で止まる。`-Package`（`all`）は今までどおり `dist\YsRecomp\` と `dist\YsRecomp.zip` を作る（日本版の分で失敗しない） |
| W8 | ツール | `run_bios_check.py --edition jp` は `no session found`（Python の例外が出ない） |
| W9 | 作業ツリー | `git status --short` に `??` のログ以外が出ない |

貼っていただくもの：`b1_results.txt`、2 つの `Compare-Object` の出力（`b1_ctest_diff.txt`）、`git status --short`。

#### CI の結果（2026-11-28、GitHub Actions `windows-ci`、Windows x64、ROM なし）

コミット `147b39b` の実行 46085272556 は成功（全ステップ）。実機の確認の代わりにはならない（下の「分からないこと」）。

| | 1 つ前（`8a1033d`、実行 46065566228） | 3B-1（`147b39b`） |
|---|---|---|
| 試験の数 | 33 | 34 |
| 合格（実際に動いた） | 15 | 15 |
| skip（77。合格ではない） | 17 | 18 |
| 失敗 | 1 | 1 |

- 増えた 1 本は `jp_boot_ysjp` で、skip（`missing disc or BIOS (…/roms/jp/Ys I & II (Japan).cue / …/roms/bios/syscard3.pce)`）。
  macOS の ROM なしの構成（33 → 34 本、10.2）と同じ本数 [C]。
- 失敗の 1 本は `cpu_huc6280`（`reference/huc6280-tests` が Git の外にあるため。基準 `06b62c6` でも 1 つ前でも同じ既知の失敗）。
- 比較の判定：`OK: no new failures, no lost tests, no pass turned into a skip`（`tools/ci/ctest_report.py`）。
- 分かったこと [C]：Windows x64（MSVC）で `build.ps1` の構成とビルドが通る。ROM の要らない試験の結果が 1 つ前と同じ。
  ROM がないとき、日本版の版の定義が構成を止めず、煙試験が 77 で skip になる。
- 分からないこと（実機の確認待ちのまま）：W1〜W9 のすべて。CI は ROM を使う試験を動かさず、`-Edition usa|jp|all`・
  `-Package -Edition jp`・`run_bios_check.py --edition jp` も呼ばない。CI のビルドの警告の行数はここでは数えていない。

### 10.5 未解決・次の段へ

| ID | 内容 | 段 |
|---|---|---|
| B1-1 | Windows での 3B-1 の確認（10.4。`build.ps1 -Edition` は macOS で動かせない） | 後日の実機 [W] |
| B1-2 | `ys_edition()` の中のターゲット名・試験名の引数化（`EXE`・`TRACE`・`PTRACE`・`PROFILE`・`EQUIP`。M2-3 の残り） | 3B-2、3B-3 |
| B1-3 | `pce_trace_jp`（日本版の profile をリンクしたもの）。それまで煙試験は `pce_trace` を Ys のオプションなしで使う | 3B-2 以降 |
| B1-4 | ツールの `--edition jp` は受け付けるだけ（セッション・実行ファイルがない）。M2-4 の 6 本の版の引数 | 3B-7 |
| B1-5 | `05` の 14.6（Windows での 3A の確認の結果）はまだ書かれていない（14.4 は保留のまま） | 後日の実機 [W] |

---

## 11. 3B-2 の結果（2026-11-28、macOS arm64）：`profile_jp.c` と `ys_profile_jp`、依存の規則

before（基準）は `ea25858`。PCERecomp（`external/PCERecomp`）は変更していない。roms/ は読み取りのみ（ディスクの指紋と BIOS の
CRC32 を確かめ直しただけ）。表記：[C] macOS で実行して確かめた、[W] Windows の実機での確認待ち、[A] 推測、[U] 不明。

### 11.1 決めたこと（2026-11-28、ユーザーの回答。すべて推奨案）

| ID | 質問 | 決定 |
|---|---|---|
| Q2-1 | 日本版の `disc.title`（データトラックの英語の文字列。ディスク由来の文章） | **NULL**。日本版はトラック数と 2 つの CRC だけで識別する。`disc_id.c` は今は `title` が NULL だと動かない（`strlen(d->title)`）ので、日本版をリンクする段（3B-5／3B-6）で NULL を扱えるようにする |
| Q2-2 | 日本版の表示名（ROM 由来ではなく、こちらで決める英語の文言） | `disc_name` `"Ys I & II (Japan)"`、`game_name` `"Ys I & II"`、`version_name` `"Ys I & II, Japan"` |
| Q2-3 | 依存の規則の試験 | `check_layers.py` に規則 8 を足し（`host_layers` が確かめる）、ROM の要らない試験 `profile_ysjp` を作る |
| Q2-4 | `ys_edition()` の `PROFILE`・`EXE` などの引数化（B1-2） | 3B-3 に回す。3B-2 では `ys_profile_jp` をどの実行ファイルにもリンクしない（試験のプログラムを除く） |

### 11.2 変更の内容

| ファイル | 変更 |
|---|---|
| `runtime/profile/ys_profile.h` | `YsIdentity` に `edition_id`（ログとセッションのヘッダーだけに使う。コードで比べない＝規則 7）。新しい型 `YsBiosPolicy`（`required`、`check_crc`、`crc`）と、`YsProfile` の `bios`（`disc` の次）。`YsProfile` の前に「identity と bios は NULL にならない、disc が NULL ならディスクを受け付けない、ほかは NULL ならその機能が無効」の注記。`title` の注記に「NULL：数値だけで識別」 |
| `runtime/profile/profile_usa.c` | 行を足しただけ（消した行・変えた行は 0）：`.edition_id = "usa"`、`k_bios`（`required = 0`、`check_crc = 0`。今までどおり C の BIOS が既定で、`--bios` の実 BIOS は照合しない）、`.bios = &k_bios` |
| `runtime/profile/profile_jp.c`（新規） | `identity`（`jp`、`YsIandII_JP`、`YsIandII_JP.ini`、`Ys I & II (Japan)`）、`disc`（トラック数 43、TOC の CRC・データの CRC は `03` の 3.2 の [C]、`title` NULL）、`bios`（`required = 1`、`check_crc = 1`、CRC32 は `03` の 8.1 の [C]。違えば警告して続ける＝Q5）。ほかの 16 個はすべて NULL。北米版の値は 1 つも写していない |
| `tests/profile/profile_check.c`（新規） | profile を 1 つだけリンクする小さなプログラム（`runtime/app` も SDL も使わない）。`profile_check 版 BIOS必須 あるべき部分の一覧` で、一覧の部分だけが NULL でなく、ほかはすべて NULL であること、`edition_id`・`bios->required` が期待どおりで、identity の文言が空でないこと、disc のトラック数と名前があることを確かめる。`_Static_assert` で、`YsProfile` の全 19 個のポインタを表に挙げていることを確かめる（部分を足して表を直し忘れると、コンパイルが失敗する） |
| `CMakeLists.txt` | `ys_profile_usa` を **STATIC から OBJECT に替えた**（11.4）。`ys_profile_jp`（OBJECT、ROM の有無によらず常に作る）。`profile_check_jp`（`ys_profile_jp` だけをリンク）と試験 `profile_ysjp`（`profile_check_jp jp 1 identity,disc,bios`、`PASS_REGULAR_EXPRESSION "profile_check: OK"`、`FAIL_REGULAR_EXPRESSION "FAILED"`、ラベル `jp`）。`TESTS_QUICK` に `profile_ysjp` |
| `tools/check_layers.py` | 規則 8：`g_ys_profile` を定義してよいのは `runtime/profile/profile_<版>.c` だけで、それぞれちょうど 1 回。`runtime/`・`tools/`・`tests/` のほかの場所に定義があれば違反。`profile_<版>.c` が 1 つもないのも違反 |
| `CLAUDE.md` | profile 層の節（OBJECT にしたこと、`profile_jp.c` の中身、規則 8） |
| `review_jp/02_build_layout.md` | 2.3 の「2 つリンクすると失敗する」に、OBJECT のときだけ成り立つことを追記した |

- 01 の 9 章の grep 4 つは、3A の時点で `host_layers` が確かめている（規則 1・2・5・6・7）。3B-2 で足したのは規則 8 だけ。
- `profile_ysjp` の期待値（版 `jp`、BIOS 必須 1、あるべき部分 `identity,disc,bios`）は、ユーザーの決定（P1・P9・Q1）で決まるもので、
  ROM から得た値ではない。ディスクの CRC などの値は試験の期待値に入れていない（`profile_jp.c` にだけある）。

### 11.3 日本版の値の出どころ（すべて [C]）

| 値 | 出どころ | 3B-2 で確かめ直したこと |
|---|---|---|
| トラック数 43、TOC の CRC、データの CRC | `03` の 3.2 | `build/Release/app_tests --fingerprint "roms/jp/Ys I & II (Japan).cue"` → `tracks 43`、`toc_crc D09EEBFB`、`data_crc D47ABAE2`（同じ） |
| System Card 3.0 の CRC32 | `03` の 8.1 | `roms/bios/syscard3.pce` を Python の `zlib.crc32` で読む → 262144 バイト、`6D9A73EF`（同じ） |
| 名前と文言 | P9・P10・Q2-2（ユーザーの決定） | ― |

UNKNOWN のまま（NULL にしたもの）：`music`・`screen`・`scroll`・`reward`・`windows`・`intro`・`dialog`・`fade`・`common`・`engine`・
`panel`・`equip`・`menu_font`・`launcher_sfx`・`intro_skip`・`trace`。`03` で [C] になっている値もあるが、機能を有効にするのは 3C（1 章）。

### 11.4 分かったこと：STATIC のライブラリでは、profile が 2 つあってもリンクが通る [C]

計画（4 章 3B-2）では「profile が 2 つ混ざるとリンクが失敗すること（意図した失敗）を一度だけ手で確かめる」としていた。
02 の 2.3 も同じことを前提にしていた。ところが、確かめると次のようになった。

| リンクのしかた（`profile_check.c` と 2 つの profile） | 結果 |
|---|---|
| `libys_profile_usa.a libys_profile_jp.a`（STATIC、北米版が先） | **リンクが通る**（終了コード 0、警告なし）。実行すると `edition usa` |
| `libys_profile_jp.a libys_profile_usa.a`（STATIC、日本版が先） | **リンクが通る**。実行すると `edition jp` |
| `profile_usa.c profile_jp.c`（オブジェクトとして） | `duplicate symbol '_g_ys_profile'`、リンクが失敗する |
| profile なし | `Undefined symbols`、リンクが失敗する |

- 理由：リンカは、静的ライブラリからは足りない記号を埋めるオブジェクトだけを取り出す。1 つ目で `g_ys_profile` が埋まるので、
  2 つ目は読まれない（macOS の ld で確かめた。MSVC の `link.exe` も `.lib` を同じように扱うと考えている [A]、[W]）。
- 扱い：`ys_profile_usa`・`ys_profile_jp` を **OBJECT ライブラリ**にした。`target_link_libraries(... ys_profile_usa)` の形は同じで、
  オブジェクトが各実行ファイル（`pce_runtime`、`pce_trace`、`app_tests`、`equip_check`、`ys_trace`、`YsRecomp`）に直接入る。
  北米版の実行ファイルに入る中身は前と同じ（`profile_usa.c` の 1 つのオブジェクト）。
- OBJECT にしたあと、手で 1 回だけ確かめた [C]：`CMakeLists.txt` の `profile_check_jp` の行を一時的に
  `target_link_libraries(profile_check_jp PRIVATE ys_profile_jp ys_profile_usa)` にして `cmake --build build --config Release
  --target profile_check_jp` → `duplicate symbol '_g_ys_profile'`、`ld: 1 duplicate symbols` で失敗した。元に戻して作り直し、
  `profile_ysjp` が合格することを確かめた。
- 古い `build/Release/libys_profile_*.a` はビルドのフォルダに残るが、もう何もリンクしない（消していない）。

### 11.5 北米版の試験の定義が前と同じこと（macOS、[C]）

基準 `ea25858` を `git archive` で作業用フォルダに出し、今の作業ツリーのファイルを同じように写して、同じ引数
（`PCERECOMP_DIR`、`FETCHCONTENT_SOURCE_DIR_SDL3`、`PYTHON_EXE`、`YS_*` の 4 つ）で 4 通りに構成した。`CTestTestfile.cmake` は、
CMake の行番号（`_BACKTRACE_TRIPLES`）と作業用フォルダの場所をそろえて比べた。

| 構成 | before（`ea25858`） | after | 差 |
|---|---|---|---|
| 北米版あり・日本版あり | 101 本 | 102 本 | before にだけある行 0。after にだけある 12 行は、すべて `profile_ysjp` の `add_test`・`set_tests_properties` と、それを囲む `if`〜`endif` |
| 北米版あり・日本版なし | 101 本 | 102 本 | 同じ |
| 北米版なし・日本版あり | 34 本 | 35 本 | 同じ |
| 両方なし | 34 本 | 35 本 | 同じ（`profile_ysjp` は ROM が要らないので、どの構成でも定義される） |

- ラベルの本数（両方ありの構成）：`usa` 81 → 81、`jp` 1 → 2、`quick` 22 → 23、`console` 18 → 18、`recomp` 49 → 49、`history` 10 → 10、
  `package` 2 → 2。`profile_ysjp` のラベルは `jp;quick`。
- `--edition` ごとの quick：`all` 23 本、`usa`（`-L quick -LE ^(jp)$`）22 本（3B-2 の前と同じ）、`jp`（`-L quick -LE ^(usa)$`）19 本。

### 11.6 macOS で確かめたこと

| 確かめたこと | 結果 |
|---|---|
| ビルド（`scripts/build.sh`） | 警告 0、`Built.` [C] |
| `profile_ysjp`（`profile_check_jp jp 1 identity,disc,bios`） | 合格。identity・disc・bios が present、ほかの 16 個が `NULL (off)`、`edition jp`、`bios required 1, crc checked`、`disc 43 tracks, title none` [C] |
| `profile_check` がわざと違う期待で落ちること | `usa 0 identity,disc,bios,music` → `music is NULL`、`edition jp, expected usa`、`bios required 1, expected 0` の 3 つで失敗。`jp 1 identity,bios` → `disc is present, expected NULL` で失敗。引数なし → 2 [C] |
| 同じプログラムを北米版の profile と手でリンクした場合（試験にはしない） | `usa 0 <19 個すべて>` で合格（`title given`、`crc not checked`）[C] |
| `check_layers.py --pcerecomp external/PCERecomp` | **OK** [C] |
| 規則 8 がわざとの違反で落ちること | 一時的なファイルを 2 つ置いた（`tests/profile/zz_tmp_def.c` に定義 1 つ、`runtime/profile/profile_zz.c` に定義 2 つ）→ `g_ys_profile defined outside runtime/profile/profile_<edition>.c` と `defined 2 time(s), expected 1` の 2 件で失敗（終了コード 1）。消したあとは OK [C] |
| T1（`tools/profile_values.py ea25858`） | 13 件の差。すべて 3B-2 で新しく足した値（`"usa"`・`"jp"`、北米版の `required`・`check_crc` の 0 が 2 つ、日本版の 43・2 つの CRC・BIOS の CRC・`required`/`check_crc` の 1 が 2 つ・`title`/`title_sector` の 0 が 2 つ、日本版の文言 5 つ）で、コードから出た値はない。T1 は値の移し替えを確かめる道具なので、移し替えのない 3B-2 ではこの差が出るのが正しい。`profile_usa.c` の `git diff` は足した行だけ [C] |
| `ctest -LE history -j 4 --repeat until-pass:2` | **92 本のうち 91 本が合格、skip 1 本（`perf_ys`）、失敗 0**（1101 秒）[C]。内訳：3B-2 の前からある 91 本は 90 本が合格し、`perf_ys` が skip（3B-1 の後と同じ）。新しい `profile_ysjp` は合格。やり直しになった試験はない（`run 2/2` が 0 件）。`app_prep_ys` は 1 回目で合格（141 秒）、`jp_boot_ysjp` も合格（8.1 秒） |
| `build.ps1` | pwsh がこの Mac にないので動かしていない [W] |

### 11.7 Windows の実機での確認手順（保留：後日まとめて行う。10.4 と同じ形）

before は `ea25858`、after はブランチの先頭（3B-2 のコミットを含む）。サブモジュールは変えていない。
ROM と BIOS の置き方は 10.4 と同じ。CMake を変えたので、after でも構成し直す（`build.ps1` が行う）。

```powershell
cd C:\work\YsRecomp
$env:Path = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;" + $env:Path
# before
git fetch; git checkout ea25858; git submodule update
Remove-Item -Recurse -Force build
.\build.ps1 *> b2_before_build.txt
ctest --test-dir build -C Release -N | Select-String "Total Tests"     # -> 101
ctest --test-dir build -C Release -N | Select-String "Test +#" | ForEach-Object { ($_ -split '\s+')[3] } | Set-Content b2_before_names.txt
Copy-Item build\CTestTestfile.cmake b2_before_ctest.cmake
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 *> b2_before_testall.txt
# after
git checkout feature/japanese-disc-support; git pull; git submodule update
.\build.ps1 *> b2_after_build.txt
ctest --test-dir build -C Release -N | Select-String "Total Tests"     # -> 102
ctest --test-dir build -C Release -N -L jp | Select-String "Test +#|Total Tests"   # -> profile_ysjp, jp_boot_ysjp, 2
ctest --test-dir build -C Release -N | Select-String "Test +#" | ForEach-Object { ($_ -split '\s+')[3] } | Set-Content b2_after_names.txt
Compare-Object (Get-Content b2_before_names.txt) (Get-Content b2_after_names.txt)
Compare-Object ((Get-Content b2_before_ctest.cmake) -replace ' _BACKTRACE_TRIPLES "[^"]*"','') ((Get-Content build\CTestTestfile.cmake) -replace ' _BACKTRACE_TRIPLES "[^"]*"','') | Out-File b2_ctest_diff.txt
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 *> b2_after_testall.txt
ctest --test-dir build -C Release -R "profile_ysjp|host_layers" -V | Select-String "profile_check:|check_layers:" *> b2_after_profile.txt
.\build.ps1 -Test -Edition usa *> b2_after_ed_usa_quick.txt
.\build.ps1 -Test -Edition jp *> b2_after_ed_jp_quick.txt
git status --short
Select-String -Path b2_*.txt -Pattern "warning|tests passed|\*\*\*Failed|Not Run|Skipped|Total Tests|Built|profile_check: (OK|FAILED|edition|bios)|check_layers:" |
  ForEach-Object { "$($_.Filename): $($_.Line.Trim())" } | Set-Content -Encoding utf8 b2_results.txt
```

profile が 2 つ混ざるとリンクが失敗すること（MSVC、手で 1 回）：

```powershell
# CMakeLists.txt の 1 行を一時的に替える（Git Bash の sed。PowerShell 5.1 の Set-Content は UTF-8 を壊すので使わない。
# あとで git checkout で戻す）
& "C:\Program Files\Git\usr\bin\sed.exe" -i 's/profile_check_jp PRIVATE ys_profile_jp)/profile_check_jp PRIVATE ys_profile_jp ys_profile_usa)/' CMakeLists.txt
Select-String -Path CMakeLists.txt -Pattern "profile_check_jp PRIVATE"   # -> ... ys_profile_jp ys_profile_usa)
cmake --build build --config Release --target profile_check_jp 2>&1 | Select-String "LNK2005|LNK1169|error" *> b2_mix.txt
git checkout -- CMakeLists.txt
.\build.ps1 *> b2_after_rebuild.txt
git status --short
```

| ID | 確かめること | 合格の条件 |
|---|---|---|
| W1 | ビルド | `b2_after_build.txt` に `warning` の行がない（`profile_jp.c`・`profile_check.c` の `_Static_assert` と指示付きの初期化子が MSVC の C11 で通る） |
| W2 | 試験の本数と名前 | before 101、after 102。名前の `Compare-Object` は `profile_ysjp`（`=>`）の 1 行だけ |
| W3 | 試験の定義 | `b2_ctest_diff.txt` の行はすべて `=>` で、`profile_ysjp` の行と `if(CTEST_CONFIGURATION_TYPE…`・`elseif`・`else()`・`endif()` だけ |
| W4 | 全試験（history 以外） | before 91 本、after 92 本。`profile_ysjp` 以外の合格・skip・失敗が前後で同じ（skip は `perf_ys`。日本版がなければ `jp_boot_ysjp` も） |
| W5 | 新しい試験 | `b2_after_profile.txt` に `profile_check: edition jp, …`、`profile_check: bios required 1, crc checked`、`profile_check: OK`、`check_layers: OK` |
| W6 | `-Edition` | `-Test -Edition usa`：22 本（`profile_ysjp` が出ない）。`-Test -Edition jp`：19 本（`profile_ysjp` を含む） |
| W7 | 混ざったときのリンク | `b2_mix.txt` に `LNK2005`（`g_ys_profile` already defined）か `LNK1169` があり、ビルドが失敗する。戻したあとの `b2_after_rebuild.txt` は `Built` で、`git status --short` に `CMakeLists.txt` が出ない |
| W8 | 作業ツリー | `git status --short` に `??` のログ以外が出ない |

貼っていただくもの：`b2_results.txt`、`b2_ctest_diff.txt`、`b2_mix.txt`、`git status --short`。
push 後の CI（ROM なし）では、試験が 34 → 35 本、実際に動いて合格するものが 15 → 16 本（`profile_ysjp`）になるはず [A]。

### 11.8 未解決・次の段へ

| ID | 内容 | 段 |
|---|---|---|
| B2-1 | Windows での 3B-2 の確認（11.7。特に W7：MSVC で OBJECT のときに重複定義で失敗すること、STATIC だと通ってしまうか） | 後日の実機 [W] |
| B2-2 | `disc_id.c` が `title` NULL を扱えない（`strlen(d->title)`）。日本版をリンクする前に、NULL なら文字列の確認を飛ばして数値だけで識別するように直す。北米版の動作は変えない | 3B-5／3B-6（日本版がディスクを読む段） |
| B2-3 | `runtime/app`・`main.c`・`tools/trace` は今、profile の部分が NULL でないことを前提に読む（NULL の判定がない）。`YsIandII_JP` をリンクする前に、NULL なら機能を止める判定と、その機能が無効だというログが要る（作業規則 v2 の 10、`01` の 4 章） | 3B-3（リンク）・3B-4（ログとメニュー） |
| B2-4 | `bios`・`edition_id` はまだ誰も読まない（読むのは 3B-5 の BIOS の流れ、3B-6 のセッションのヘッダー） | 3B-5、3B-6 |
| B1-1、B1-5 | 10.5 のとおり | 後日の実機 [W] |
| B1-2 | `ys_edition()` の引数化（Q2-4 で 3B-3 に） | 3B-3 |
| B1-3 | `pce_trace_jp`：`pce_trace` が使う profile の部分が NULL でも動くようになってから（B2-3） | 3B-3 以降 |
| B1-4 | 10.5 のとおり | 3B-7 |

---

## 12. 3B-3 の結果（2026-11-28、macOS arm64）：`YsIandII_JP`（インタプリタのみ）、`ys_edition()` の引数、`.rc` のテンプレート、NULL の判定

before（基準）は `5391e7f`。PCERecomp（`external/PCERecomp`）は変更していない。roms/ は読み取りのみ。
表記：[C] macOS で実行して確かめた、[W] Windows の実機（または CI）での確認待ち、[A] 推測、[U] 不明。

### 12.1 決めたこと（2026-11-28、ユーザーの回答。すべて推奨案）

| ID | 質問 | 決定 |
|---|---|---|
| Q3-1 | profile の部分が NULL のときの判定の置き場 | **まとめた表＋各入口**。`runtime/app/ys_features.c` に「機能 → 読む部分」の表（`01` の 4.3 にコードを読んで足したもの）。`main.c` はこれを見て、使えない機能の設定を切る。各モジュールの入口も、自分の部分が NULL なら何もしないで返す（二重の守り）。3B-4 のログとメニューもこの表を使う |
| Q3-2 | `YsIandII_JP` を引数なしで起動したとき | **決めた文で止める**。`bios->required` が 1 で `--bios` がなければ、`Ys I & II (Japan) needs the System Card (BIOS) file. For now, run: YsIandII_JP --bios <System Card file> <.cue file>` を出して終了コード 1。3B-3 で動かす経路は `--bios <BIOS> <cue>`（開発用）だけ。`disc_id.c` は変えていない（B2-2 は 3B-5／3B-6 のまま） |
| Q3-3 | 試験 | **`--version`＋ROM での起動**（`app_version_ysjp`、`app_boot_ysjp`）。ほかに、Q3-2 の止まり方を確かめる ROM 不要の `app_bios_required_ysjp` を足した（質問の選択肢にはなかったもの。決めた動作をそのまま確かめるだけ） |
| Q3-4 | 日本版の利用者に見える名前 | FileDescription `YsIandII_JP - Ys I & II (Japan) for PC`、ProductName・InternalName `YsIandII_JP`、OriginalFilename `YsIandII_JP.exe`、版 1.0.0、bundle ID `local.ysrecomp.YsIandII_JP`。北米版は今のまま |

質問せずに文書の案のとおりにしたこと：

- `ys_edition()` で引数にしたのはターゲットの名前（`PROFILE`・`EXE`・`DESCRIPTION`・`TRACE`・`PTRACE`・`EQUIP`）だけ。ディスクの地図がある版の本体の試験名（`recomp_*_ys` など）と、ライブラリの名前（`ys_recomp`・`equip_frames`・`equip_check`）は北米版のまま。名前を版ごとにするのは、日本版に `disc.toml` ができる 3C。
- `pce_trace_jp`（B1-3）は作っていない（`ys_trace_ext.c` 側の NULL の判定が要る）。`jp_boot_ysjp` は今までどおり Ys のオプションなしの `pce_trace` を使う。日本版の `TRACE`・`PTRACE` の引数（`ys_trace_jp`・`pce_trace_jp`）は名前だけで、まだ作られない。
- `YsIandII_JP` は ROM がなくても毎回ビルドする（CI で `.rc` もビルドで確かめられる）。装備は `equip_none.c`、アイコンは北米版と同じ（Q4）。
- `--version` は北米版の実行ファイルにも入る（`YsRecomp edition usa`）。北米版の試験は足していない（本数を前と同じに保つため）。
- 3B-3 は「止めて落ちない」まで。無効な機能の一覧のログとメニューの灰色は 3B-4。
- 4 章の表の「`host_paths_init` に profile の `app_id`」は 3A で済んでいた（`main.c` の `host_paths_init(g_ys_profile.identity->app_id)` [C]）。

### 12.2 変更の内容

| ファイル | 変更 |
|---|---|
| `runtime/app/ys_features.h`・`.c`（新規） | `YsFeature`（滑らかな動き、クロップ、滑らかなフェード、装備、文字の一括表示、撃破のポップアップ、敵の HP バー、イントロの短縮、メニューの音楽、ランチャーの効果音、メニューのゲームのフォント、ディスクの確認の 12 個）と、それぞれが読む profile の部分。`ys_feature_available`・`ys_feature_name`・`ys_feature_missing`（最初に足りない部分の名前。3B-4 のログ用）。版を尋ねない（規則 7） |
| `runtime/app/` の 15 ファイル | 入口の NULL の守り。`ys_engine_hook`（engine・common）、`ys_windows_hook`・`ys_windows_frame`（windows）、`ys_scroll_hook`（scroll）、`ys_screen_hook`・`ys_screen_in_opening`・`ys_screen_layout`（screen、intro_skip）、`ys_music_hook`（music）、`ys_dialog` の `sig_ok`・`ys_dialog_wait_at`・`ys_dialog_set`（dialog）、`ys_intro_hook`・`ys_intro_run_accepted`（intro・screen）、`ys_reward_hook`（reward・common）、`ys_fade_hook`（fade。VDC の表示の記録はその前のまま）、`ys_panel_read`（panel。`valid` が 0 のままなので、クロップの HUD と HP バーの読み取り（`crop.c` の `hud_items`・`each_bar`、もとから `valid` を見ている）も止まる）、`fade_palette`・`equip_read`・`equip_colors`・`equip_sprite`・`equip_ice_pose`（equip）、`menu_font` の `take`・`menu_font_capture`（menu_font）、`launcher_capture_start`・`launcher_sfx_save`・`launcher_sfx_load`（launcher_sfx）、`intro_init`（intro_skip）。どれも、部分がある北米版では今までと同じ道を通る |
| `runtime/main.c` | (1) `--version`：引数のどこにあっても、ほかのことを始める前に `<app_id> edition <edition_id>` を出して 0 で終わる。(2) `bios->required` で `--bios` がなければ、12.1 の Q3-2 の文で止まる（`host_paths_init` の直後、プレイヤーの流れの前）。(3) `app_features_clamp`：使えない機能の設定（`smooth_motion`・`crop`・`smooth_fades`・`equipment`・`instant_dialog`・`reward_popups`・`enemy_bars`・`intro_to_menu`）を 0 にする。呼ぶのは、既定値と引数の後、ini を読んだ後、ランチャーとゲームのオプションメニューで設定が変わった後。(4) ランチャーの効果音の取り出しは、機能が使えるときだけ。(5) 生成 C のないビルド（`PCE_APP_YS` で `PCE_RECOMP` なし）は `Interpreter only (no recompiled code in this build).` を出す |
| `cmake/ys_edition.cmake` | `ys_edition()` に `PROFILE`・`EXE`・`DESCRIPTION`・`TRACE`・`PTRACE`・`EQUIP`（`generated`／`none`）。北米版の本体の中のターゲット名（`YsRecomp`・`ys_trace`・`pce_trace`・`ys_profile_usa`）を引数に置き換えた（試験の名前と中身は同じ。12.4）。ディスクの地図がない版は、新しいマクロ `ys_edition_player_interpreter` が `EXE` をインタプリタだけで作り（`main.c` に `PCE_APP_YS`、`PCE_RECOMP` なし、`equip_none.c`、`PROFILE`）、試験 `app_version<接尾辞>`・`app_bios_required<接尾辞>`（ROM 不要）と `app_boot<接尾辞>`（ROM が要る。なければ 77）を定義する。ROM 不要の 2 本は `cmake -E env PCE_USER_DIR=build/app_output/user_<版>` を通して動かす（本物の利用者フォルダに触れない） |
| `CMakeLists.txt` | 2 つの `ys_edition()` の呼び出しに新しい引数（北米版：`ys_profile_usa`・`YsRecomp`・`YsRecomp - Ys Book I & II for PC`・`ys_trace`・`pce_trace`・`generated`。日本版：`ys_profile_jp`・`YsIandII_JP`・12.1 の文言・`ys_trace_jp`・`pce_trace_jp`・`none`）。`pce_app` に `ys_features.c`。`TESTS_QUICK` に `app_version_ysjp`・`app_bios_required_ysjp`、`TESTS_CONSOLE` に `app_boot_ysjp` |
| `runtime/host/win/app.rc.in`（新規）、`runtime/host/win/ysrecomp.rc`（削除） | `.rc` のテンプレート（M1-5）。`@YS_RC_TARGET@`（InternalName・ProductName・OriginalFilename）、`@YS_RC_DESCRIPTION@`、`@YS_RC_ICON@`（`.ico` の絶対パス。作った `.rc` は `.ico` の隣にないため）。ほかの行は `ysrecomp.rc` と同じ |
| `cmake/platform_windows.cmake` | `platform_app_executable(target DESCRIPTION …)`：構成のときに `build/rc/<target>.rc` を書き、それをソースに足す（`platform_app_resources`） |
| `cmake/platform_macos.cmake` | `platform_app_executable(target DESCRIPTION …)`（`DESCRIPTION` は macOS では使わない）。bundle ID はキャッシュ変数 `YS_MACOS_BUNDLE_PREFIX`（既定 `local.ysrecomp`）＋ `.` ＋ターゲット名。北米版は今までと同じ `local.ysrecomp.YsRecomp`。前のキャッシュ変数 `YS_MACOS_BUNDLE_ID` は使わなくなった（既存の `build/` のキャッシュには残るが、読まれない） |
| `tools/app/run_app_boot_test.py`（新規） | `app_boot_ysjp`：プレイヤーを `--bios <BIOS> --input <台本> --turbo --frames N --save <出力>/boot.brm <cue>` で動かし（窓なし・音なし・`PCE_USER_DIR` は出力のフォルダ）、終了コード 0、`FAILED` の行がない、`Interpreter only` の行がある、`Console state:` の行がある（N フレームまで進んだ）を確かめる。画像と音は比べない（K5） |
| `.github/workflows/windows-ci.yml` | `.rc` の手順：after は `head\build\rc\YsRecomp.rc`（テンプレートから作ったもの）を `rc.exe` で作り、基準の `.res` と `check_rc.py --compare` で比べる（中身が前と同じこと）。`head\build\rc\YsIandII_JP.rc` も作り、`.ico` が入っていることを確かめる |

### 12.3 NULL の守りが効いていることの確かめ方 [C]

- `app_boot_ysjp`：日本版の profile（`identity`・`disc`・`bios` 以外はすべて NULL）で、本物のディスクと System Card 3.0 を 6000 フレーム動かす。機能の設定は既定値（`smooth_motion` などは既定で 1）から `app_features_clamp` で切られ、フックはすべて呼ばれる（`app_instruction_hook`）。
- 守りを 1 つ（`ys_engine_hook` の `!g_ys_profile.engine || !g_ys_profile.common`）一時的に外して `YsIandII_JP` だけを作り直すと、`app_boot_ysjp` は `the player ended with code -11`（SIGSEGV）で失敗した。戻したあとは合格（12.5）。この試験は、NULL の部分を読みに行くと落ちることを確かめている。

### 12.4 北米版の試験の定義が前と同じこと（macOS、[C]）

11.5 と同じ方法：基準 `5391e7f` を `git archive` で作業用フォルダに出し、今の作業ツリー（追跡しているファイルと新しいファイル。
roms/ と生成物を除く）を別のフォルダに写して、同じ引数（`PCERECOMP_DIR`、`FETCHCONTENT_SOURCE_DIR_SDL3`、`PYTHON_EXE`、
`YS_*` の 4 つ）で 4 通りに構成した。`CTestTestfile.cmake`（最上位と `pcerecomp/`）を、CMake の行番号（`_BACKTRACE_TRIPLES`）と
作業用フォルダの場所をそろえて比べた。

| 構成 | before（`5391e7f`） | after | 差 |
|---|---|---|---|
| 北米版あり・日本版あり | 102 本 | 105 本 | before にだけある行 0。after にだけある 42 行は、すべて `app_version_ysjp`・`app_bios_required_ysjp`・`app_boot_ysjp` の `add_test`・`set_tests_properties` と、それを囲む `if`〜`endif`。共通の 102 本は、名前・順番・コマンド・属性が 1 行も変わっていない |
| 北米版あり・日本版なし | 102 本 | 105 本 | 同じ（`app_boot_ysjp` は定義され、実行すると 77） |
| 北米版なし・日本版あり | 35 本 | 38 本 | 同じ |
| 両方なし | 35 本 | 38 本 | 同じ（ROM 不要の 2 本と `app_boot_ysjp` はどの構成でも定義される） |

- `pcerecomp/CTestTestfile.cmake`（PCERecomp の試験）は 4 通りとも同じ。
- 北米版の本体の中のターゲット名を引数にしたが、`$<TARGET_FILE:${ARG_EXE}>` などは同じパスに解決されるので、`CTestTestfile.cmake`
  の行は変わらない。
- ラベルの本数（両方ありの構成）：`usa` 81 → 81、`jp` 2 → 5、`quick` 23 → 25、`console` 18 → 19、`recomp` 49 → 49、
  `history` 10 → 10、`package` 2 → 2。
- `--edition` ごとの quick：`all` 25 本、`usa`（`-L quick -LE ^(jp)$`）22 本（3B-2 と同じ）、`jp`（`-L quick -LE ^(usa)$`）21 本。
- T1（`tools/profile_values.py 5391e7f`）：`profile_values: OK`。コードから profile に移った値・profile から出た値は 0。
  新しくコードに入った数は、`0`・`1`（NULL の判定、設定の値）と `3`〜`6`（`ys_features.c` の表の部分の数と `PARTS_MAX`）だけで、
  ディスク由来の値はない。新しい文字列は `ys_features.c` の機能と部分の名前。

### 12.5 macOS で確かめたこと

| 確かめたこと | 結果 |
|---|---|
| ビルド（`scripts/build.sh`） | 警告 0、`Built.`。生成 C は作り直されなかった [C] |
| `YsIandII_JP.app` | `build/Release/YsIandII_JP.app`。`Info.plist`：`CFBundleIdentifier` `local.ysrecomp.YsIandII_JP`、`CFBundleName`・`CFBundleExecutable` `YsIandII_JP`。北米版の `YsRecomp.app` は `local.ysrecomp.YsRecomp` のまま [C] |
| `--version` | `YsIandII_JP edition jp`、`YsRecomp edition usa`（0 で終わる）[C] |
| 引数なしの `YsIandII_JP` | `Ys I & II (Japan) needs the System Card (BIOS) file. For now, run: YsIandII_JP --bios <System Card file> <.cue file>`、終了コード 1 [C] |
| `app_boot_ysjp` | 合格（12〜14 秒）。`Interpreter only (no recompiled code in this build).`、`Window closed after 6000 frames.`、`Console state: FE751938`。`New-frame preparation: 5999 on its own thread`（準備のスレッドも NULL の部分を読まずに動いた）[C] |
| 守りを 1 つ外したとき | 12.3 のとおり、`app_boot_ysjp` が `code -11` で失敗 [C] |
| `host_layers`（規則 1〜8）・`profile_ysjp` | 合格（`ys_features.c` は版を尋ねない）[C] |
| `ctest -LE history -j 4 --repeat until-pass:2` | **95 本のうち 94 本が合格、skip 1 本（`perf_ys`）、失敗 0**（1175 秒）[C]。3B-3 の前からある 92 本は 91 本が合格し `perf_ys` が skip（3B-2 の後と同じ）。新しい 3 本は合格。やり直しになった試験はない（`run 2/2` が 0 件）。`app_prep_ys` は 1 回目で合格（142 秒） |
| `scripts/build.sh --package` | `package` の 2 本が合格、`dist/YsRecomp/`（`YsRecomp.app`・`README.txt`）と `dist/YsRecomp.zip`。日本版のパッケージはまだない（3B-7）[C] |
| `build.ps1`、MSVC、`rc.exe` | この Mac では動かせない [W]（12.6） |

### 12.6 Windows の実機での確認手順（保留：後日まとめて行う。11.7 と同じ形）

before は `5391e7f`、after はブランチの先頭（3B-3 のコミットを含む）。サブモジュールは変えていない。
ROM と BIOS の置き方は 10.4 と同じ。CMake を変えたので、after でも構成し直す（`build.ps1` が行う）。

```powershell
cd C:\work\YsRecomp
$env:Path = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;" + $env:Path
# before
git fetch; git checkout 5391e7f; git submodule update
Remove-Item -Recurse -Force build
.\build.ps1 *> b3_before_build.txt
ctest --test-dir build -C Release -N | Select-String "Total Tests"     # -> 102
ctest --test-dir build -C Release -N | Select-String "Test +#" | ForEach-Object { ($_ -split '\s+')[3] } | Set-Content b3_before_names.txt
Copy-Item build\CTestTestfile.cmake b3_before_ctest.cmake
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 *> b3_before_testall.txt
& rc.exe /nologo /fo b3_before.res runtime\host\win\ysrecomp.rc       # 「Developer PowerShell for VS 2022」で
# after
git checkout feature/japanese-disc-support; git pull; git submodule update
.\build.ps1 *> b3_after_build.txt
ctest --test-dir build -C Release -N | Select-String "Total Tests"     # -> 105
ctest --test-dir build -C Release -N -L jp | Select-String "Test +#|Total Tests"   # -> 5 本
ctest --test-dir build -C Release -N | Select-String "Test +#" | ForEach-Object { ($_ -split '\s+')[3] } | Set-Content b3_after_names.txt
Compare-Object (Get-Content b3_before_names.txt) (Get-Content b3_after_names.txt)
Compare-Object ((Get-Content b3_before_ctest.cmake) -replace ' _BACKTRACE_TRIPLES "[^"]*"','') ((Get-Content build\CTestTestfile.cmake) -replace ' _BACKTRACE_TRIPLES "[^"]*"','') | Out-File b3_ctest_diff.txt
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 *> b3_after_testall.txt
ctest --test-dir build -C Release -R "app_version_ysjp|app_bios_required_ysjp|app_boot_ysjp" -V *> b3_after_jp.txt
build\Release\YsRecomp.exe --version *> b3_after_version.txt
build\Release\YsIandII_JP.exe --version *>> b3_after_version.txt
& rc.exe /nologo /fo b3_after.res build\rc\YsRecomp.rc
& rc.exe /nologo /fo b3_after_jp.res build\rc\YsIandII_JP.rc
python tools\ci\check_rc.py --res b3_after.res --ico runtime\host\win\ysrecomp.ico --compare b3_before.res *> b3_rc.txt
python tools\ci\check_rc.py --res b3_after_jp.res --ico runtime\host\win\ysrecomp.ico *>> b3_rc.txt
(Get-Item build\Release\YsIandII_JP.exe).VersionInfo | Format-List FileDescription,ProductName,OriginalFilename *> b3_after_versioninfo.txt
(Get-Item build\Release\YsRecomp.exe).VersionInfo | Format-List FileDescription,ProductName,OriginalFilename *>> b3_after_versioninfo.txt
.\build.ps1 -Test -Edition usa *> b3_after_ed_usa_quick.txt
.\build.ps1 -Test -Edition jp *> b3_after_ed_jp_quick.txt
git status --short
Select-String -Path b3_*.txt -Pattern "warning|tests passed|\*\*\*Failed|Not Run|Skipped|Total Tests|Built|edition|check_rc|OK:|FAILED|FileDescription|ProductName|OriginalFilename" |
  ForEach-Object { "$($_.Filename): $($_.Line.Trim())" } | Set-Content -Encoding utf8 b3_results.txt
```

| ID | 確かめること | 合格の条件 |
|---|---|---|
| W1 | ビルド | `b3_after_build.txt` に `warning` の行がない（`main.c` を `PCE_APP_YS` で `PCE_RECOMP` なしにした `YsIandII_JP` が MSVC の `/W4` で通る。macOS では一度も Windows で作っていない組み合わせ） |
| W2 | 試験の本数と名前 | before 102、after 105。名前の `Compare-Object` は `app_version_ysjp`・`app_bios_required_ysjp`・`app_boot_ysjp`（`=>`）の 3 行だけ |
| W3 | 試験の定義 | `b3_ctest_diff.txt` の行はすべて `=>` で、その 3 本の行と `if(CTEST_CONFIGURATION_TYPE…`・`elseif`・`else()`・`endif()` だけ |
| W4 | 全試験（history 以外） | before 92 本、after 95 本。新しい 3 本以外の合格・skip・失敗が前後で同じ（skip は `perf_ys`。日本版がなければ `jp_boot_ysjp`・`app_boot_ysjp` も） |
| W5 | 新しい試験 | `b3_after_jp.txt` で 3 本とも合格。`app_boot_ysjp` に `Interpreter only`、`Console state:`、`OK: the player booted …` |
| W6 | `--version` | `b3_after_version.txt` が `YsRecomp edition usa` と `YsIandII_JP edition jp`（`app_version_ysjp` の正規表現 `\r?\n` が Windows の改行でも合う） |
| W7 | `.rc` | `b3_rc.txt` が `check_rc: OK` を 2 回（北米版は before と同じ中身。`.ico` を絶対パス（`/` 区切り）で書いた `.rc` を `rc.exe` が読める）。`b3_after_versioninfo.txt` が 12.1 の Q3-4 の文言と、北米版の今までの文言 |
| W8 | `-Edition` | `-Test -Edition usa`：22 本（日本版の試験が出ない）。`-Test -Edition jp`：21 本 |
| W9 | 作業ツリー | `git status --short` に `??` のログと `.res` 以外が出ない |

貼っていただくもの：`b3_results.txt`、`b3_ctest_diff.txt`、`b3_rc.txt`、`git status --short`。
push 後の CI（ROM なし）では、試験が 35 → 38 本、実際に動いて合格するものが 16 → 18 本（`app_version_ysjp`・
`app_bios_required_ysjp`。`app_boot_ysjp` は 77）になるはず [A]。CI の `.rc` の手順は、テンプレートから作った `.rc` を使うように
直した（12.2）。

### 12.7 未解決・次の段へ

| ID | 内容 | 段 |
|---|---|---|
| B3-1 | Windows での 3B-3 の確認（12.6。特に W1：`YsIandII_JP` の MSVC でのビルド、W7：`.ico` を絶対パスで書いた `.rc`） | 後日の実機 [W]（CI でも W1・W7 は分かる） |
| B3-2 | 無効な機能の一覧のログ（`ys_feature_missing` を使う）と、オプションメニューの灰色。今はメニューで選べても、`app_features_clamp` が 0 に戻す（ini にも 0 が書かれる。`YsIandII_JP.ini` は北米版の ini と別のファイル） | 3B-4 |
| B3-3 | `--bios` がないときは文を出して終わるだけ（窓は出さない。`.app` をダブルクリックすると何も見えずに終わる）。ini の `bios_file`、ファイルの選択、CRC の照合（Q5） | 3B-5 |
| B2-2 | `disc_id.c` が `title` NULL を扱えない（3B-3 ではプレイヤーの流れの前で止まるので通らない） | 3B-5／3B-6 |
| B1-2 | 残り：ディスクの地図がある版の本体の試験名・ライブラリ名（`recomp_*_ys`、`ys_recomp`、`equip_frames`、`equip_check`）の引数化 | 3C |
| B1-3 | `pce_trace_jp`（`ys_trace_ext.c` の NULL の判定が要る。`tools/trace/` は `g_ys_profile` の部分を判定なしで読む） | 3C 以前の必要な段 |
| B3-4 | `ys_features.c` の対応表は、コードを読んで作った [C] が、機能ごとに「どの部分が欠けると落ちるか」を 1 つずつ試したわけではない（試したのは engine の 1 つだけ。12.3）。日本版で部分を 1 つずつ入れるとき（3C）に、その機能の試験で確かめる | 3C |
| B3-5 | ユーザーが `YsIandII_JP --bios` で見た画面（2026-11-28）：タイトルからゲームまで進み、文字も絵も正常。ただし画面の下の端に、上の枠の飾りがもう一度見える。原因：ゲーム機の出す絵そのもの [C]。`pce_trace`（PC 側の機能なし）の絵は、日本版（`jp_boot_ysjp` の 6000 フレーム目）も北米版（`ys_game.txt` の 9000 フレーム目）も 341x242 で、明るい行が同じ（11-170、179-186、194-203、210-219、**235-241**）。235-241 行が下の端の枠で、北米版では既定のクロップ（`CROP_FILL`）が隠している。日本版は `screen`・`panel`・`windows` が NULL なのでクロップを切っており（`CROP_OFF`）、そのまま見える。エミュレーションの誤りではない。日本版でこれらの値を確かめてクロップを有効にする段（3C）で直る | 3C |
| B1-1、B1-5、B2-1 | 10.5、11.8 のとおり | 後日の実機 [W] |
| B1-4 | 10.5 のとおり | 3B-7 |

---

## 13. 3B-4 の結果（2026-11-28、macOS arm64）：起動ログ `ys_profile_report`、`--features`、メニューの灰色

B3-2 を閉じる段。北米版の動作と試験の定義は変えていない（13.4）。

### 13.1 決めたこと（2026-11-28、ユーザーの回答。すべて推奨案）

| ID | 問い | 決定 |
|---|---|---|
| Q4-1 | 無効な項目をどう選べなくするか | **矢印が飛ばす**。上下キーで止まらない。ページを開いたときの最初の行が無効なら、次の有効な行から始める（日本版の Gameplay は Pause in background から） |
| Q4-2 | 無効な項目の値の表示 | **`Off` を灰色で**。名前も値も灰色（"Apply" の灰色と同じ色）。設定に何が入っていても `Off` と出す（機能は `app_features_clamp` で切ってある） |
| Q4-3 | ROM なしの試験でのログの出し方 | **`--features` を足す**。普段の起動でも無効な機能を 1 行ずつ出す（北米版は何も出さない）。`--features` は一覧と件数の行を出して終了コード 0（ディスクも BIOS も読まない） |
| Q4-4 | 足す試験 | **3 本**：`app_features_ysjp`、`app_features_ys`、`app_menu_disabled`（すべて quick） |

### 13.2 変更の内容

| ファイル | 内容 |
|---|---|
| `runtime/app/ys_features.{h,c}` | `ys_profile_report()`：無効な機能を `YsFeature` の順に、`profile <edition_id>: feature '<名前>' disabled (<最初に欠けている部分> UNKNOWN)` の形で stdout に 1 行ずつ出し、件数を返す。名前と部分は 3B-3 の表のまま（`ys_feature_name`・`ys_feature_missing`） |
| `runtime/main.c` | `--features`（`--version` と同じく最初に見る。`PCE_APP_YS` のときだけ）：一覧のあと `profile <id>: <n> of 12 features disabled`。普段の起動では `host_paths_init` の直後（BIOS の確認の前）に `ys_profile_report()`。`app_menu_unavailable()`：`ys_feature_available` から `MENU_OFF_*` を作り、2 か所の `menu_open` のすぐあと（ランチャーとゲーム中）に `menu_set_unavailable` で渡す |
| `runtime/app/menu.{h,c}` | `Menu.unavailable` と `MENU_OFF_*`（8 ビット）、`menu_set_unavailable()`。`menu.c` は `ys_features` を読まない（窓が渡す。試験で自由な組み合わせを与えられる）。`item_off`（ページと項目 → ビット）、`item_move`（上下で無効な項目を飛ばす。Back は無効にならない）、`page_enter` で最初の行を飛ばす、`submenu_key` で無効な項目は Back 以外のキーを無視（二重の守り）、`gray_if_off` で描画 |
| `cmake/ys_edition.cmake` | `ys_edition_features_test()`：`--features` の出力全体を `^…$` の正規表現で照らす試験。`ys_edition()` に `FEATURES_OFF "名前=部分" …`。インタプリタだけの版は `app_features<suffix>`、生成 C のある版（北米版）は `app_features_ys` |
| `CMakeLists.txt` | `app_menu_disabled`（`app_tests menuoff`）。日本版の `ys_edition()` に `FEATURES_OFF`（11 件）。quick に 3 本 |
| `tests/app/app_tests.c` | `menuoff`：`test_menu_unavailable` |

メニューの項目と機能の対応（`app_menu_unavailable`）：

| メニュー | 項目 | 機能（`YsFeature`） |
|---|---|---|
| Video | Smooth motion | `SMOOTH_MOTION` |
| Video | Smooth fades | `SMOOTH_FADES` |
| Image | Crop border、HUD background | `CROP`（同じビット `MENU_OFF_CROP`） |
| Image | Equipment | `EQUIPMENT` |
| Gameplay | Skip intro | `INTRO_SKIP` |
| Gameplay | Enemy HP bars | `ENEMY_BARS` |
| Gameplay | Reward popups | `REWARD_POPUPS` |
| Gameplay | Instant dialog | `INSTANT_DIALOG` |

- メニューに項目のない機能（`menu music`・`launcher sound effects`・`game font in the menu`・`disc check`）は、ログにだけ出る。
- `crop_hud_names` は ini だけの設定でメニューにない（`app_features_clamp` が 3B-3 から `crop` ごと切っている）。

### 13.3 日本版の一覧（`YsIandII_JP --features`、[C]：今の profile と 3B-3 の表から出たもの）

```
profile jp: feature 'smooth motion' disabled (engine UNKNOWN)
profile jp: feature 'crop' disabled (screen UNKNOWN)
profile jp: feature 'smooth fades' disabled (fade UNKNOWN)
profile jp: feature 'visual equipment' disabled (equip UNKNOWN)
profile jp: feature 'instant dialog' disabled (dialog UNKNOWN)
profile jp: feature 'reward popups' disabled (reward UNKNOWN)
profile jp: feature 'enemy bars' disabled (engine UNKNOWN)
profile jp: feature 'intro skip' disabled (intro UNKNOWN)
profile jp: feature 'menu music' disabled (music UNKNOWN)
profile jp: feature 'launcher sound effects' disabled (launcher_sfx UNKNOWN)
profile jp: feature 'game font in the menu' disabled (menu_font UNKNOWN)
profile jp: 11 of 12 features disabled
```

- 12 のうち `disc check` だけは「使える」と出る。日本版の profile に `disc`（数値の指紋）があるため [C]。ただし `disc_id.c` は `title`
  が NULL のときを扱えない（B2-2）。今はプレイヤーの流れ（ディスクの確認）の前で止まるので通らない。B2-2 を直す段（3B-5／3B-6）で、
  表のこの行が本当に使えるかを確かめる（B4-1）。
- 北米版（`YsRecomp --features`）：`profile usa: 0 of 12 features disabled` の 1 行だけ。普段の起動では何も出ない。
- 期待値の文字列は、コードの中の英語の名前と部分の名前だけで、ROM・BIOS に由来する文字列はない。

### 13.4 北米版の試験の定義が前と同じこと（macOS、[C]）

12.4 と同じく、基準 `7fb8420`（HEAD）を `git archive` で、作業ツリーを別のフォルダに写し、同じ引数で 4 通りに構成した。今回は
`CTestTestfile.cmake` の行ではなく `ctest --show-only=json-v1`（試験ごとのコマンドと属性）を、作業用フォルダの場所をそろえて
試験の名前ごとに比べた（行で比べると、新しい試験の正規表現が複数行になり、区切りを誤るため）。

| 構成 | before | after | 差 |
|---|---|---|---|
| 北米版あり・日本版あり | 105 本 | 108 本 | 増えたのは `app_menu_disabled`・`app_features_ys`・`app_features_ysjp` だけ。消えた試験 0、コマンド・属性の変わった試験 0、順番も同じ |
| 北米版あり・日本版なし | 105 本 | 108 本 | 同じ |
| 北米版なし・日本版あり | 38 本 | 40 本 | 増えたのは `app_menu_disabled`・`app_features_ysjp`（`app_features_ys` は北米版の本体と一緒にしか定義されない） |
| 両方なし | 38 本 | 40 本 | 同じ |

- `pcerecomp/CTestTestfile.cmake` は 4 通りとも同じ。
- ラベル（両方ありの構成）：`quick` 25 → 28、`usa` 81 → 82、`jp` 5 → 6、`console` 19、`recomp` 49、`history` 10、`package` 2 は同じ。
  `app_menu_disabled` は版のラベルを持たない（どの版の profile も読まない）。
- `--edition` ごとの quick：`all` 28 本、`usa`（`-L quick -LE ^(jp)$`）24 本（22 → 24）、`jp`（`-L quick -LE ^(usa)$`）23 本（21 → 23）。
- T1（`tools/profile_values.py HEAD`）：`profile_values: OK`。profile に出入りした値は 0。新しい数は `0`・`1` と `MENU_OFF_*` の
  ビット（2、4、8、16、32、64、128）だけで、ディスク由来の値はない。新しい文字列は `--features`、`Off`、ログの 2 つの書式。

### 13.5 macOS で確かめたこと

| 確かめたこと | 結果 |
|---|---|
| ビルド（`scripts/build.sh`） | 警告なし |
| quick（`scripts/build.sh --test`） | 28 本すべて合格 |
| `-L jp` | 6 本すべて合格（`jp_boot_ysjp`、`app_boot_ysjp` を含む） |
| 北米版でメニューを開く試験 | `app_menu_ys`・`app_menu_chip_ys`・`app_menu_image_ys`・`app_menu_intro_ys`・`app_launcher_ys`・`app_start_ys` がすべて合格（無効な項目がないとき、メニューの絵と動きが前と同じ） |
| わざと壊すと失敗すること | `item_off` を常に 0 にすると `app_menu_disabled` が失敗（20 の確認が FAIL）。`FEATURES_OFF` から 1 件消すと `app_features_ysjp` が失敗。元に戻すと両方合格 |
| `app_menu_disabled` の中身 | 全部のビットを立てて、Gameplay・Video・Image の各ページで：最初の行が無効なら飛ばす、上下とも無効な行を飛ばして折り返す、無効な行にカーソルを置いても左右・決定で値が変わらない、Esc で戻れる、灰色の画素がある、金色の値がない、設定が On でも Off でも同じ絵（値はいつも `Off`）。ビットなしでは金色と白に戻る。開いているページで後からビットが立つと、カーソルが次の行へ動く |
| 未確認 | `YsIandII_JP` の本物の窓で、灰色のメニューを人の目では見ていない（`main.c` の 2 か所の `menu_set_unavailable` は試験で通っていない。動きは `app_tests` で確かめたもの） |

### 13.6 Windows の実機での確認手順（保留：後日まとめて行う。12.6 と同じ形）

before は `7fb8420`、after はブランチの先頭（3B-4 のコミットを含む）。サブモジュールは変えていない。

```powershell
cd C:\work\YsRecomp
$env:Path = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;" + $env:Path
# before
git fetch; git checkout 7fb8420; git submodule update
Remove-Item -Recurse -Force build
.\build.ps1 *> b4_before_build.txt
ctest --test-dir build -C Release -N | Select-String "Test +#" | ForEach-Object { ($_ -split '\s+')[3] } | Set-Content b4_before_names.txt
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 *> b4_before_testall.txt
# after
git checkout feature/japanese-disc-support; git pull; git submodule update
.\build.ps1 *> b4_after_build.txt
ctest --test-dir build -C Release -N | Select-String "Total Tests"     # -> 108
ctest --test-dir build -C Release -N | Select-String "Test +#" | ForEach-Object { ($_ -split '\s+')[3] } | Set-Content b4_after_names.txt
Compare-Object (Get-Content b4_before_names.txt) (Get-Content b4_after_names.txt)
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 *> b4_after_testall.txt
ctest --test-dir build -C Release -R "app_menu_disabled|app_features_ys|app_features_ysjp" -V *> b4_after_new.txt
build\Release\YsIandII_JP.exe --features *> b4_after_features.txt
build\Release\YsRecomp.exe --features *>> b4_after_features.txt
.\build.ps1 -Test -Edition usa *> b4_after_ed_usa_quick.txt
.\build.ps1 -Test -Edition jp *> b4_after_ed_jp_quick.txt
git status --short
Select-String -Path b4_*.txt -Pattern "warning|tests passed|\*\*\*Failed|Not Run|Skipped|Total Tests|Built|profile |FAILED" |
  ForEach-Object { "$($_.Filename): $($_.Line.Trim())" } | Set-Content -Encoding utf8 b4_results.txt
```

| ID | 確かめること | 合格の条件 |
|---|---|---|
| W1 | ビルド | `b4_after_build.txt` に `warning` の行がない |
| W2 | 試験の本数と名前 | before 105、after 108。名前の `Compare-Object` は `app_menu_disabled`・`app_features_ys`・`app_features_ysjp`（`=>`）の 3 行だけ |
| W3 | 全試験（history 以外） | before 95 本、after 98 本。新しい 3 本以外の合格・skip・失敗が前後で同じ |
| W4 | 新しい試験 | `b4_after_new.txt` で 3 本とも合格（正規表現の `\r?\n` が Windows の改行でも合う） |
| W5 | `--features` | `b4_after_features.txt` が 13.3 の 12 行と `profile usa: 0 of 12 features disabled` |
| W6 | `-Edition` | `-Test -Edition usa`：24 本。`-Test -Edition jp`：23 本 |
| W7 | メニュー（手で 1 回） | `build\Release\YsIandII_JP.exe --bios <syscard3.pce> <日本版の .cue>` でゲームを動かし Esc。Video の Smooth motion・Smooth fades、Image の Crop border・HUD background・Equipment、Gameplay の Skip intro・Enemy HP bars・Reward popups・Instant dialog が灰色で `Off`、矢印が止まらない。北米版（`YsRecomp.exe`）では今までどおり |
| W8 | 作業ツリー | `git status --short` に `??` のログ以外が出ない |

貼っていただくもの：`b4_results.txt`、`git status --short`、W7 で見たこと。
push 後の CI（ROM なし）では、試験が 38 → 40 本、実際に動いて合格するものが 2 本増える（`app_menu_disabled`・`app_features_ysjp`）
はず [A]。

### 13.7 未解決・次の段へ

| ID | 内容 | 段 |
|---|---|---|
| B4-1 | `disc check` は表の上では「使える」（`disc` がある）が、`disc_id.c` は `title` NULL を扱えない（B2-2）。B2-2 を直すときに、`--features` の出力と実際の動きが合うことを確かめる | 3B-5／3B-6 |
| B4-2 | macOS では解決（2026-11-28、ユーザーが `--bios` で `YsIandII_JP.app` を動かし、Image のページで Crop border・HUD background・Visual equipment が灰色の `OFF`、ほかの項目は今までどおりなのを目で確認。スクリーンショットはリポジトリに入れない）。Windows は 13.6 の W7 | Windows は後日の確認 |
| B4-3 | Windows での 3B-4 の確認（13.6） | 後日の実機 [W]（CI でも W1・W4 の一部は分かる） |
| B3-3、B2-2 | 12.7 のとおり | 3B-5／3B-6 |
| B1-2、B1-3、B3-4、B3-5 | 12.7 のとおり | 3C |
| B3-1、B1-1、B1-5、B2-1 | 12.7 のとおり | 後日の実機 [W] |
| B1-4 | 10.5 のとおり | 3B-7 |

---

## 14. 3B-5 の結果（2026-11-28、macOS arm64）：BIOS 必須の流れ（ini の `bios_file`、ファイルの選択、CRC の照合）

B3-3・B2-2・B4-1 を閉じる段。北米版の動作と試験の定義は変えていない（14.5）。

### 14.1 始める前に確かめたこと：`--bios` で動かしたときのセーブの場所 [C]

ユーザーの報告（2026-11-28）：`YsIandII_JP --bios …` のログに `Save loaded from saves/Ys I & II (Japan).brm` と出たが、
`~/Library/Application Support/YsRecomp/saves/` に日本版の `.brm` がない。

- 原因：開発の流れ（`.cue` を引数で渡す）は ini を読まず、セーブの既定は**相対パス** `saves/<cue の名前>.brm`
  （`runtime/main.c` の「The game's save (CD save memory)」の箇所。`main.c` の頭の説明の `--save FILE` のとおり）。
  相対パスなので、**動かしたときの作業フォルダ**の下に書かれる。
- 実際の場所：`/Users/KNT/Dev/YsRecomp/YsRecomp-JP/saves/Ys I & II (Japan).brm`（2048 バイト、11-28 12:49）。同じフォルダに
  北米版の `Ys Book I & II (USA).brm`（11-23）もある。`saves/` は `.gitignore` の 43 行目で除外されていて、Git には入らない。
- これは上流の仕様で、北米版も同じ。プレイヤーの流れ（引数なし）だけが ini と同じフォルダ（`host_user_dir()`）に書く。
  日本版のそのフォルダは `~/Library/Application Support/YsIandII_JP/`（`app_id` ごと。北米版の `YsRecomp/` とは別）。
- 扱い（ユーザーの決定、Q5-4）：**変えずに文書に残す**（3B-5 の範囲外。変えると北米版の開発の流れも変わる）。CLAUDE.md にも書いた。

### 14.2 決めたこと（2026-11-28、ユーザーの回答。すべて推奨案）

| ID | 問い | 決定 |
|---|---|---|
| Q5-1 | プレイヤーの流れで、BIOS とゲームのフォルダのどちらを先に確かめるか | **BIOS が先**。ini の `bios_file` → なければダイアログ → ゲームのフォルダ（今までどおり）。BIOS の試験が ROM なしでできる |
| Q5-2 | CRC32 が profile と違うときの見せ方（Q5：警告して続ける） | **ログは毎回 1 行、メッセージの窓はダイアログでそのファイルを選んだときだけ**（起動のたびには出さない） |
| Q5-3 | 開発の流れ（`.cue` を引数、`--bios` なし） | **今のまま文で止める**（終了コード 1、ini は読まない）。文だけ「`--bios` を付けるか、引数なしで起動して選ぶ」に替えた |
| Q5-4 | 開発の流れのセーブが作業フォルダの `saves/` に書かれる件 | **変えずに文書に残す**（14.1） |

### 14.3 変更の内容

| ファイル | 内容 |
|---|---|
| `runtime/app/bios_file.{h,c}`（新規） | `bios_check_file(path, policy, &crc, msg)`：ファイル全体を `u8_fopen` で読み、CRC32 を計算して `YsBiosPolicy` と比べる。結果は `BIOS_OK`・`BIOS_CRC_DIFF`（警告の文）・`BIOS_UNREADABLE`・`BIOS_BAD_SIZE`（空か、`pce_load_rom_memory` が受け付ける最大（0x80 バンク＋見出し 512 バイト）より大きい）。BIOS の中身は何も持たない。比べるのは大きさと CRC32 だけ |
| `runtime/app/disc_id.{h,c}` | B2-2：`title` が NULL なら文字の検索をせず、`is_ys` を「TOC の CRC かデータの CRC が profile と同じ」で決める。`disc` が NULL なら `disc_check_cue` は何も読まずに「This edition does not accept any disc yet.」で返す（二重の守り）。`title` がない版の「Ys ではない」の文は、別の版や壊れた吸い出しと区別できないことを書いた文にした。`disc_crc32()` を公開（BIOS の CRC に使う。計算は今までと同じ） |
| `runtime/main.c` | `choose_bios_file()`（SDL3 の `SDL_FILEDIALOG_OPENFILE`、フィルタは `.pce` と全ファイル。フォルダ選択と同じ形）、`app_find_bios()`（`app_find_game()` と同じ形：ini の `bios_file` → 使えなければ理由を出してダイアログ → 選んだら ini に保存。試験（`PCE_HIDDEN_WINDOW=1`）ではダイアログを出さずに -1）。プレイヤーの流れで `bios->required` のとき、`app_find_game()` の前に呼び、選ばなければ `No System Card chosen: quitting.`（終了コード 0。フォルダを選ばないときと同じ）。開発の流れで `--bios` があるときも同じ照合をログにだけ出す（`required` の版だけ。北米版は今までどおり何も出さない） |
| `cmake/ys_edition.cmake` | `app_bios_required<suffix>`：引数に（存在しない）`.cue` を渡す形に替え、正規表現を新しい文に（`For now, run:` → `Run:`）。日本版の試験で、北米版の試験ではない。`app_bios_flow<suffix>`（ROM 不要）と `app_bios_player<suffix>`（ディスクと BIOS、なければ 77）を足した |
| `tools/app/run_bios_flow_test.py`（新規） | 14.4 の試験 |
| `CMakeLists.txt` | `bios_file.c` を `pce_app` に。`app_bios_flow_ysjp` を quick に、`app_bios_player_ysjp` を console に |
| `CLAUDE.md` | 日本版の流れ（BIOS 必須の流れ、開発の流れ、セーブの場所、試験）の段落を書き替えた |

決めた文（コードの英語の文。ログに出る形）：

| 場合 | 文 |
|---|---|
| ini に `bios_file` がない | `No System Card (BIOS) file is set in the settings (bios_file).` |
| ファイルがない・読めない | `System Card <パス>: This System Card file is missing or could not be read:` と次の行に `<パス>` |
| 空・大きすぎる | `System Card <パス>: <名前> is not a System Card file (it is empty).`（または `it is larger than any System Card`） |
| 選ばずに終わる | `No System Card chosen: quitting.` |
| CRC32 が違う | `Warning: <名前> is not the System Card file this edition was tested with` と `(CRC32 <値>; expected <profile の値>). The game will start with it anyway.` |
| CRC32 が同じ | `System Card <名前>: CRC32 <値>, as expected.` |
| 照合しない profile（`check_crc = 0`。今は該当なし） | `System Card <名前>: CRC32 <値>, not checked.` |
| 開発の流れで `--bios` なし | `<disc_name> needs the System Card (BIOS) file. Run: <app_id> --bios <System Card file> <.cue file>, or run <app_id> with no arguments to choose the file.` |
| 窓（ダイアログの前） | 上の理由に続けて `<disc_name> needs the System Card (BIOS) file. Please choose it (a .pce file).`。ini の値が使えなくなったときは頭に `The System Card file saved in the settings can no longer be used.` |

- 試験の期待値に BIOS とディスクに由来する値は入れていない。CRC32 の期待値は、試験が自分で作ったファイル（またはユーザーの
  ファイル）から Python で計算する。profile の値（`6D9A73EF`）は `[0-9A-F]{8}` で受ける。

### 14.4 試験

`tools/app/run_bios_flow_test.py`。窓なし・音なし（`PCE_HIDDEN_WINDOW=1`、`SDL_AUDIO_DRIVER=dummy`）、利用者のデータは出力フォルダ
（`PCE_USER_DIR`）。使うファイルは試験が作る：データのトラック 1 本（0 のセクタ 16 個）の `.cue` と、決まったバイトの並びの
8192 バイトの「System Card」。ディスクや BIOS に由来するものはない。

| 試験 | 場合 | 確かめること |
|---|---|---|
| `app_bios_flow_ysjp`（quick、ROM 不要） | no-bios | ini に `game_folder`（合成の CUE）だけ。BIOS の文で止まり、**フォルダを見ない**（BIOS が先）。終了コード 0 |
| | missing | `bios_file` が存在しないファイル。パスを含む文で止まる |
| | empty | `bios_file` が空のファイル。`is not a System Card file (it is empty).` で止まる |
| | other-crc | `bios_file` が合成のファイル。CRC32（試験が計算）と期待値の警告のあと、合成の CUE が「Ys I & II ではない」の文で拒否され（B2-2：`title` が NULL の profile）、`No folder chosen: quitting.` |
| | dev | 合成の CUE を引数で渡し `--bios` なし。開発の文で終了コード 1 |
| | （全部） | ini が書き替わらない。`saves/` が作られない |
| `app_bios_player_ysjp`（console、ディスクと BIOS、なければ 77） | real | ini に本物の `bios_file` と `game_folder`。`CRC32 …, as expected.`、警告なし、ディスクが見つかり、インタプリタで 600 フレーム（`--turbo`）を最後まで、セーブは ini の隣の `saves/`、`game_folder` と `bios_file` は変わらない |
| `app_bios_required_ysjp`（quick、ROM 不要。定義を替えた） | | 存在しない `.cue` を引数で渡して `--bios` なし：新しい開発の文 |

わざと壊すと失敗すること [C]：`disc_id.c` の `title` NULL の判定を外すと、`app_bios_flow_ysjp` の other-crc が**落ちる**
（終了コード -11、`strlen(NULL)`。B2-2 が本当にあったことの確認でもある）。元に戻すと合格。

### 14.5 北米版の試験の定義が前と同じこと（macOS、[C]）

13.4 と同じ方法（基準 `dfc868c`（HEAD）を `git archive` で、作業ツリーを別のフォルダに写し、同じビルドフォルダの場所で 4 通りに
構成して、`ctest --show-only=json-v1` を試験の名前ごとに比べた）。

| 構成 | before | after | 差 |
|---|---|---|---|
| 北米版あり・日本版あり | 108 本 | 110 本 | 増えたのは `app_bios_flow_ysjp`・`app_bios_player_ysjp`。定義が変わったのは `app_bios_required_ysjp`（引数に `.cue`、正規表現）だけ。消えた試験 0、順番も同じ |
| 北米版あり・日本版なし | 108 本 | 110 本 | 同じ |
| 北米版なし・日本版あり | 40 本 | 42 本 | 同じ |
| 両方なし | 40 本 | 42 本 | 同じ |

- ラベル（両方あり）：`quick` 28 → 29、`console` 19 → 20、`jp` 6 → 8。`usa` 82、`recomp` 49、`history` 10、`package` 2 は同じ。
- T1（`tools/profile_values.py HEAD`）：数は 0 件が出て 0 件が入った（profile は変えていない）。新しい数はバッファの大きさ
  （1024、2600、256）、HuCard の上限（0x80、512、8192）、0・1・2・10 だけで、ディスク由来の値はない。**差が 1 件**：
  開発の文 `… For now, run: …` がコードから消えた（14.3 で文を替えたため。わざとの変更で、profile へ移した値ではない。
  文字列には `--allow` がないので、差のまま記録する）。

### 14.6 macOS で確かめたこと

| 確かめたこと | 結果 |
|---|---|
| ビルド（`scripts/build.sh`） | 警告なし |
| quick（`scripts/build.sh --test`） | 29 本すべて合格（北米版の `app_disc_id`・`app_start_ys`・`app_launcher` を含む） |
| `-L jp` | 8 本すべて合格（`jp_boot_ysjp`、`app_boot_ysjp`、`app_bios_player_ysjp` を含む） |
| 手で：`YsIandII_JP` を引数なし、窓なしで | 無効な機能の 11 行のあと `No System Card (BIOS) file is set in the settings (bios_file).`、`No System Card chosen: quitting.`、終了コード 0 |
| 未確認 | **ダイアログを人の手で 1 回**（窓あり。14.8 の M1）。`-TestAll` は動かしていない（コンソールと再コンパイラには触れていない。`main.c` の変更は `bios->required` の版だけを通る） |

### 14.7 Windows の実機での確認手順（保留：後日まとめて行う。13.6 と同じ形）

before は `dfc868c`、after はブランチの先頭（3B-5 のコミットを含む）。サブモジュールは変えていない。

```powershell
cd C:\work\YsRecomp
$env:Path = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;" + $env:Path
# before
git fetch; git checkout dfc868c; git submodule update
Remove-Item -Recurse -Force build
.\build.ps1 *> b5_before_build.txt
ctest --test-dir build -C Release -N | Select-String "Test +#" | ForEach-Object { ($_ -split '\s+')[3] } | Set-Content b5_before_names.txt
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 *> b5_before_testall.txt
# after
git checkout feature/japanese-disc-support; git pull; git submodule update
.\build.ps1 *> b5_after_build.txt
ctest --test-dir build -C Release -N | Select-String "Total Tests"     # -> 110
ctest --test-dir build -C Release -N | Select-String "Test +#" | ForEach-Object { ($_ -split '\s+')[3] } | Set-Content b5_after_names.txt
Compare-Object (Get-Content b5_before_names.txt) (Get-Content b5_after_names.txt)
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 *> b5_after_testall.txt
ctest --test-dir build -C Release -R "app_bios_" -V *> b5_after_new.txt
.\build.ps1 -Test -Edition usa *> b5_after_ed_usa_quick.txt
.\build.ps1 -Test -Edition jp *> b5_after_ed_jp_quick.txt
git status --short
Select-String -Path b5_*.txt -Pattern "warning|tests passed|\*\*\*Failed|Not Run|Skipped|Total Tests|Built|FAILED|ok \[" |
  ForEach-Object { "$($_.Filename): $($_.Line.Trim())" } | Set-Content -Encoding utf8 b5_results.txt
```

| ID | 確かめること | 合格の条件 |
|---|---|---|
| W1 | ビルド | `b5_after_build.txt` に `warning` の行がない（新しい `bios_file.c` と `main.c` の `SDL_DialogFileFilter`） |
| W2 | 試験の本数と名前 | before 108、after 110。`Compare-Object` は `app_bios_flow_ysjp`・`app_bios_player_ysjp`（`=>`）の 2 行だけ |
| W3 | 全試験（history 以外） | before 98 本、after 100 本。新しい 2 本以外の合格・skip・失敗が前後で同じ |
| W4 | 新しい試験と替えた試験 | `b5_after_new.txt` で `app_bios_required_ysjp`・`app_bios_flow_ysjp`（`ok [no-bios]`〜`ok [dev]` の 5 行）・`app_bios_player_ysjp`（`ok [real]`）が合格。Windows のパス（`\`、空白、`&`）でも正規表現が合う |
| W5 | `-Edition` | `-Test -Edition usa`：24 本（前と同じ）。`-Test -Edition jp`：24 本（23 → 24） |
| W6 | ダイアログ（手で 1 回） | `build\Release\YsIandII_JP.exe`（引数なし）：無効な機能の行のあと「System Card のファイルが設定にない」の窓 → OK → ファイルを選ぶダイアログ（`.pce` のフィルタ）。`syscard3.pce` を選ぶと窓は出ずに、次にゲームのフォルダのダイアログ。日本版のフォルダを選ぶとランチャー → ゲーム。`build\Release\YsIandII_JP.ini` に `bios_file=` が書かれる。もう一度動かすとダイアログは出ない |
| W7 | 作業ツリー | `git status --short` に `??` のログ以外が出ない |

貼っていただくもの：`b5_results.txt`、`git status --short`、W6 で見たこと。
push 後の CI（ROM なし）では、試験が 40 → 42 本、実際に動いて合格するものが 1 本増え（`app_bios_flow_ysjp`）、77 の skip が
1 本増える（`app_bios_player_ysjp`）はず [A]。

### 14.8 macOS で手で確かめていただくこと

| ID | 手順 | 見えるはずのもの |
|---|---|---|
| M1 | `scripts/build.sh` のあと、Finder で `build/Release/YsIandII_JP.app` を開く（または `open build/Release/YsIandII_JP.app`） | 「No System Card (BIOS) file is set in the settings (bios_file).」と「… needs the System Card (BIOS) file. Please choose it (a .pce file).」の窓 → OK → ファイルを選ぶダイアログ。`roms/bios/syscard3.pce` を選ぶと、窓は出ずにゲームのフォルダのダイアログ。`roms/jp` を選ぶとランチャー → 「Ys I & II」を選んで System Card の画面 → ゲーム（日本版でランチャーを通るのは今回が初めてで、ここは [A]。窓なしの試験は `--frames` でランチャーを飛ばしている） |
| M2 | もう一度 `.app` を開く | ダイアログは出ずにランチャー。`~/Library/Application Support/YsIandII_JP/YsIandII_JP.ini` に `bios_file=` と `game_folder=`。終わると同じフォルダの `saves/Ys I & II (Japan).brm` |
| M3 | （任意）M1 で `syscard3.pce` ではなく、別の `.pce`（北米版の System Card など）を選ぶ | CRC32 の警告の窓（`… is not the System Card file this edition was tested with …`）が 1 回出て、そのまま続く。2 回目の起動では窓は出ない（ログにだけ出る）。試したら ini の `bios_file` を直すか ini を消す |

### 14.9 未解決・次の段へ

| ID | 内容 | 段 |
|---|---|---|
| B5-1 | macOS では解決（2026-12-02、ユーザーが 14.8 の M1・M2 を確認：BIOS がない窓 → ファイルを選ぶダイアログ → フォルダのダイアログ → ランチャー → System Card の画面 → ゲームと止まらずに進み、2 回目はダイアログなし。ini に `bios_file=`・`game_folder=`、`saves/Ys I & II (Japan).brm`（2048 バイト）が ini の隣に書かれたことをファイルでも確認 [C]）。Windows は 14.7 の W6 | Windows は後日の確認 |
| B5-6 | 見つけたこと（2026-12-02、ユーザーの報告）：日本版では、オープニングの間に Esc で設定画面を開けてしまい、ゲームに戻るとオープニングの絵が音楽より遅れる。原因 [C]：北米版はオープニングの間は設定画面を開かない（上流 8.87）。その判定 `ys_screen_in_opening()`（`runtime/app/ys_screen.c`）は profile の `screen`・`intro_skip` が NULL だと 0 を返すので、日本版では開けてしまう。**この働きは `ys_features.c` の 12 の機能の一覧に入っておらず、無効であることがログにも `--features` にも出ない**（作業規則 v2 の 10 の漏れ）。一覧に足すと北米版の `app_features_ys` の期待値（`0 of 12`）が変わるので、足し方（件数の数え方を変えずに足せるか）を 3B-6 か 3B-8 の始めに決める。絵と音がずれる仕組み（一時停止の間の CD の音の扱い）は [U]。直すのは `screen`・`intro_skip` を日本版で確かめる 3C。**記録は 3B-6 で済んだ**（15.1 の Q6-4、15.2：別の表 `YsBehaviour` の行としてログと `--features` に出る） | 3C（直す） |
| B5-2 | Windows での 3B-5 の確認（14.7） | 後日の実機 [W]（CI でも W1・W4 の一部は分かる） |
| B5-3 | 見つけたこと [C]：`app_bios_player_ysjp` で 600 フレーム動かしたあとの日本版の ini に、既定値の `crop=fill`・`smooth_motion=1`・`smooth_fades=1`・`visual_equipment=1`・`instant_dialog=1` が書かれている（`app_load_settings` が既定値を書き足す。機能そのものは `app_features_clamp` が切っている）。B3-2 の「ini にも 0 が書かれる」はメニューで変えたときの話で、メニューを開かないと既定値のまま残る。動きに害はないが、日本版の ini の値が実際と違って見える。直すかどうかは 3C（部分を入れる段）か 3B-8 で決める | 3B-8／3C |
| B5-4 | 開発の流れのセーブは作業フォルダの `saves/`（14.1、上流の仕様。北米版も同じ）。変えないと決めた（Q5-4） | 記録のみ |
| B5-5 | ランチャー（Ys I & II・III・IV の表紙）は日本版でもそのまま出る（`launcher_sfx` が NULL なので効果音はない）。表紙と文言を版ごとに分けるか（`01` の 7 章、P4）は 3B-7 で | 3B-7 |
| B3-3、B2-2、B4-1 | **閉じた**（14.3、14.4）。B4-1：`--features` が「disc check は使える」と出すのと実際の動きが、`title` NULL でも合う（other-crc の場合で `disc_check_cue` が落ちずに拒否の文を出す） | — |
| B1-2、B1-3、B3-4、B3-5 | 12.7 のとおり | 3C |
| B4-2（Windows）、B4-3、B3-1、B1-1、B1-5、B2-1 | 13.7、12.7 のとおり | 後日の実機 [W] |
| B1-4 | 10.5 のとおり | 3B-7 |

---

## 15. 3B-6 の結果（2026-12-02、macOS arm64）：ディスクの拒否の試験（Q1）、セッションの版（`# edition:`）、B5-6 の記録

E4（ディスクの扱い）の試験と、`01` の 8 章（セッションと版）の実装。北米版の試験の定義は変えていない（15.4）。

### 15.1 決めたこと（2026-12-02、ユーザーの回答。すべて推奨案）

| ID | 問い | 決定 |
|---|---|---|
| Q6-1 | ディスク（Q1）で 3B-6 に足すもの | **拒否の専用の試験**：合成のフォルダで拒否の文 4 通り（ROM 不要）＋北米版のディスクのフォルダを日本版が拒否（ROM がなければ 77）。文は今のまま（相手の版の名前は出さない。出すには実行ファイルがほかの版の指紋を持つ必要があり、設計の変更になる） |
| Q6-2 | `# edition:` を書く範囲と、行のないセッション | **全版の録画に書く（北米版も `# edition: usa`）。行がなければどこでも `usa`**。既存のセッションは書き換えない。`check_session.py --edition` は「期待する版」の意味に替える。日本版の台本 `tests/input/ys_jp_boot.txt` に `# edition: jp` を足す |
| Q6-3 | 拒否する場所 | **本体の `--input`（終了コード 1）と Python のツール（終了コード 2）**。北米版の `YsRecomp` 側の試験は足さない（北米版の試験の本数を変えないため）。macOS で手で 1 回確かめる（15.5） |
| Q6-4 | B5-6 の記録の仕方 | **12 の機能とは別の表でログに出す**。件数の行（`N of 12`）は変えない。北米版は何も出さないので `app_features_ys` の期待値は同じ |

### 15.2 変更の内容

| ファイル | 内容 |
|---|---|
| `runtime/app/session_edition.{h,c}`（新規） | `session_edition_read()`：セッションの最初の `# edition:` の行の版（ない場合は `SESSION_EDITION_NONE` = `usa`）。`session_edition_check()`：リンクした profile の `edition_id` と比べ、違えば理由の文を返す。ファイルは `u8_fopen` |
| `runtime/main.c` | 録画のヘッダーの 2 行目に `# edition: <edition_id>`（`PCE_APP_YS` のときだけ。`pce_runtime` は今までどおり）。`--input` の読み込みの前に `session_edition_check()`、違えば文を出して終了コード 1（`PCE_APP_YS` のときだけ） |
| `runtime/app/ys_features.{h,c}` | B5-6：`YsBehaviour`（設定の項目がない PC 側の働き）の表。今は `YS_BEHAVIOUR_OPENING_MENU_LOCK`（「options menu closed during the opening」、読む部分は `screen`・`intro_skip` で、`ys_screen_in_opening` の守りと同じ）。`ys_profile_report()` が機能の行のあとに `profile <版>: behaviour '<名前>' disabled (<部分> UNKNOWN)` を出す。戻り値（機能の数）は変えない |
| `runtime/app/ys_screen.c` | 守りに、表の働きと同じ部分であることのコメント（動きは同じ） |
| `tools/check_layers.py` | 規則 7（版の比較の禁止）に、名前で 1 つだけ例外：`runtime/app/session_edition.c`（ファイルに書かれた版を、リンクした profile と比べて受け付ける／拒むだけで、動きを選ばない）。ほかのファイルで同じ比較を書くと、今までどおり失敗する（15.3） |
| `tools/editions.py` | `SESSION_EDITION_NONE`、`session_edition_id()`（行がなければ `usa`）。`session_edition()` は行がないものも `usa` として `--edition` と比べ、違えば終了コード 2（以前は、行がなければ `--edition` の版として通していた） |
| `tools/trace/check_session.py`、`check_all_sessions.py` | `--edition` の説明（期待する版）。`check_all_sessions.py` は行のないセッションを `usa` として数える（違う版は今までどおり名前を出して飛ばす）。`run_bios_check.py` は前から `session_edition` を使っていて、変えていない |
| `tests/input/ys_jp_boot.txt` | `# edition: jp` と、その説明のコメント（ボタンの行は同じ） |
| `cmake/ys_edition.cmake` | `ys_edition_features_test` に `BEHAVIOURS`（機能の行と件数の行の間の行）。`ys_edition()` に `BEHAVIOURS_OFF`・`OTHER_CUE`。インタプリタだけの版の試験に `app_disc<suffix>`・`app_disc_other<suffix>`・`app_session<suffix>` |
| `CMakeLists.txt` | `session_edition.c` を `pce_app` に。日本版に `BEHAVIOURS_OFF "options menu closed during the opening=screen"`、`OTHER_CUE "${YS_USA_CUE}"`。`app_disc_ysjp`・`app_session_ysjp` を quick に、`app_disc_other_ysjp` を console に |
| `tools/app/run_disc_test.py`、`tools/app/run_session_edition_test.py`（新規） | 15.3 の試験 |
| `tools/trace/README.md`、`CLAUDE.md`、`01` の 8 章 | セッションの版、試験、`YsBehaviour` |

決めた文（ログに出る形）：

| 場合 | 文 |
|---|---|
| 版の違うセッション（`--input`） | `The session <名前> is of edition '<録画の版>', but <app_id> is edition '<自分の版>':` と次の行に `it cannot be replayed here. Replay it with the program of edition '<録画の版>'.` |
| 行のないセッション | 上の 1 行目の版のあとに ` (it has no "# edition:" line: sessions from before the line are of edition 'usa')` |
| Python のツール | `the session is of edition '<版>', not '<--edition>'`（行がなければ版のあとに ` (no '# edition:' line)`）、終了コード 2 |
| 働きの行（日本版） | `profile jp: behaviour 'options menu closed during the opening' disabled (screen UNKNOWN)` |

ディスクの拒否の文は変えていない（`disc_id.c` の今の文。14.3 の表と同じ流れの `Folder <フォルダ>: <理由>` → `No folder chosen: quitting.`）。

### 15.3 試験

使うファイルはすべて試験が作る（データのトラック 1 本、0 のセクタ 16 個の `.cue` と、決まったバイトの並びの 8192 バイトの
「System Card」）。期待値にディスクや BIOS に由来する値はない。北米版のディスクの場合も、照合するのはファイル名と文だけ。

| 試験 | 場合 | 確かめること |
|---|---|---|
| `app_disc_ysjp`（quick、ROM 不要） | no-cue | 空のフォルダ：`Folder <f>: There is no .cue file in this folder:` と `<f>` |
| | missing-bin | `.bin` のない `.cue`：`This file is missing or could not be read:` と `game.bin` |
| | bad-cue | FILE の前に TRACK の `.cue`：`The file game.cue is not a valid .cue sheet` と `(TRACK before FILE).` |
| | not-game | 0 のセクタだけの正しいイメージ：`game.cue is not <ゲーム名>, or it is a copy with other tracks and other data than the supported one` |
| | （全部） | ini の `bios_file`（合成）の CRC の警告が先に出て、`No folder chosen: quitting.`、終了コード 0、ゲームは始まらない、ini は書き替わらない、`saves/` はない |
| `app_disc_other_ysjp`（console、北米版のディスク、なければ 77） | other-edition | 北米版の `.cue` のフォルダを日本版が not-game と同じ文で拒否する（日本版はディスクを数値だけで見分ける） |
| `app_session_ysjp`（quick、ROM 不要） | record | `--record` で書いたセッションのヘッダーに `# edition: jp` がちょうど 1 行 |
| | replay-own | そのセッションを `--input` で最後まで再生できる |
| | none／usa／zz | 行なし（＝usa）、`# edition: usa`、作った版 `zz`：拒否の 2 行、終了コード 1、ゲームは動かない |
| | tool-other／tool-none／tool-own | `check_session.py`：`jp` のセッションを `--edition zz` で → 2 と理由。行なしを `--edition jp` で → 2 と `(no '# edition:' line)`。`jp` を `--edition jp` で → 版の確かめは通り、そのあとのヘッダーの不足（`game`・`frames` がない）で止まる |
| `app_features_ysjp`（定義を替えた） | | 11 の機能の行のあとに働きの 1 行、`11 of 12 features disabled` |

わざと壊すと失敗すること [C]：
- `session_edition_check()` がいつも 1 を返すようにすると、`app_session_ysjp` の none・usa・zz が失敗する（拒否されずにゲームが動く）。
- 働きの表の部分を `screen`・`intro_skip` から `disc` に替える（日本版では「使える」になる）と、`app_features_ysjp` が失敗する。
- `runtime/app/` のほかのファイルに `strcmp(x, g_ys_profile.identity->edition_id)` を書くと、`check_layers.py` が
  `7 edition branch` で失敗する（例外は `session_edition.c` だけ）。
- 元に戻すとすべて合格。

### 15.4 北米版の試験の定義が前と同じこと（macOS、[C]）

14.5 と同じ方法（基準 `87a01b5`（HEAD）を `git archive` で、作業ツリーを別のフォルダに写し、同じ場所で 4 通りに構成して、
`ctest --show-only=json-v1` を試験の名前ごとに比べた）。

| 構成 | before | after | 差 |
|---|---|---|---|
| 北米版あり・日本版あり | 110 本 | 113 本 | 増えたのは `app_disc_ysjp`・`app_disc_other_ysjp`・`app_session_ysjp`。定義が変わったのは `app_features_ysjp`（働きの 1 行）だけ。消えた試験 0、順番も同じ |
| 北米版あり・日本版なし | 110 本 | 113 本 | 同じ |
| 北米版なし・日本版あり | 42 本 | 45 本 | 同じ |
| 両方なし | 42 本 | 45 本 | 同じ |

- ラベル（両方あり）：`quick` 29 → 31、`console` 20 → 21、`jp` 8 → 11。`usa` 82、`recomp` 49、`history` 10、`package` 2 は同じ。
- T1（`tools/profile_values.py HEAD`）：数は 0 件が出て 0 件が入った（profile は変えていない）。新しい数はバッファの大きさ
  （64、96、256、1600）と 2 だけで、ディスク由来の値はない。**差が 1 件**：録画のヘッダーの書式の文字列が、`%s`（版の行）を
  足した形に替わった（わざとの変更で、profile へ移した値ではない。文字列には `--allow` がないので、差のまま記録する）。

### 15.5 macOS で確かめたこと

| 確かめたこと | 結果 |
|---|---|
| ビルド（`scripts/build.sh`） | 警告なし |
| 新しい試験と替えた試験 | `app_disc_ysjp`（4 通り）、`app_disc_other_ysjp`、`app_session_ysjp`（9 通り）、`app_features_ysjp`、`app_features_ys`、`host_layers`、`jp_boot_ysjp`、`app_boot_ysjp`（`# edition: jp` を足した台本で）すべて合格 |
| `--test-all`（history 以外、`scripts/build.sh --test-all`） | 103 本：合格 102、skip 1（`perf_ys`：基準 `build/perf_ref/hle` がない。前と同じ）、失敗 0。北米版の `--input` の試験はすべて、行のないセッションを `usa` として再生して合格 |
| 手で：北米版 `YsRecomp`（窓なし）に `# edition: jp` の合成のセッション | `The session jp_session.txt is of edition 'jp', but YsRecomp is edition 'usa':` と `it cannot be replayed here. Replay it with the program of edition 'jp'.`、終了コード 1。行のない合成のセッションは 3 フレームを最後まで再生（`Console state:`、終了コード 0） |

### 15.6 Windows の実機での確認手順（保留：後日まとめて行う。14.7 と同じ形）

before は `87a01b5`、after はブランチの先頭（3B-6 のコミットを含む）。サブモジュールは変えていない。

```powershell
cd C:\work\YsRecomp
$env:Path = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;" + $env:Path
# before
git fetch; git checkout 87a01b5; git submodule update
Remove-Item -Recurse -Force build
.\build.ps1 *> b6_before_build.txt
ctest --test-dir build -C Release -N | Select-String "Test +#" | ForEach-Object { ($_ -split '\s+')[3] } | Set-Content b6_before_names.txt
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 *> b6_before_testall.txt
# after
git checkout feature/japanese-disc-support; git pull; git submodule update
.\build.ps1 *> b6_after_build.txt
ctest --test-dir build -C Release -N | Select-String "Total Tests"     # -> 113
ctest --test-dir build -C Release -N | Select-String "Test +#" | ForEach-Object { ($_ -split '\s+')[3] } | Set-Content b6_after_names.txt
Compare-Object (Get-Content b6_before_names.txt) (Get-Content b6_after_names.txt)
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 *> b6_after_testall.txt
ctest --test-dir build -C Release -R "app_disc|app_session_|app_features_" -V *> b6_after_new.txt
.\build.ps1 -Test -Edition usa *> b6_after_ed_usa_quick.txt
.\build.ps1 -Test -Edition jp *> b6_after_ed_jp_quick.txt
git status --short
Select-String -Path b6_*.txt -Pattern "warning|tests passed|\*\*\*Failed|Not Run|Skipped|Total Tests|Built|FAILED|ok \[" |
  ForEach-Object { "$($_.Filename): $($_.Line.Trim())" } | Set-Content -Encoding utf8 b6_results.txt
```

| ID | 確かめること | 合格の条件 |
|---|---|---|
| W1 | ビルド | `b6_after_build.txt` に `warning` の行がない（新しい `session_edition.c`） |
| W2 | 試験の本数と名前 | before 110、after 113。`Compare-Object` は `app_disc_ysjp`・`app_disc_other_ysjp`・`app_session_ysjp`（`=>`）の 3 行だけ |
| W3 | 全試験（history 以外） | before 100 本、after 103 本。新しい 3 本以外の合格・skip・失敗が前後で同じ（北米版の `--input` の試験はすべて、行のないセッションを `usa` として再生する） |
| W4 | 新しい試験と替えた試験 | `b6_after_new.txt` で `ok [no-cue]`〜`ok [not-game]` の 4 行、`ok [other-edition]`、`ok [record]`〜`ok [tool-own]` の 9 行、`app_features_ysjp`・`app_features_ys` が合格。Windows のパス（`\`、空白、`&`）でも正規表現が合う |
| W5 | `-Edition` | `-Test -Edition usa`：24 本（前と同じ）。`-Test -Edition jp`：26 本（24 → 26） |
| W6 | 作業ツリー | `git status --short` に `??` のログ以外が出ない |

貼っていただくもの：`b6_results.txt`、`git status --short`。
push 後の CI（ROM なし）では、試験が 42 → 45 本、実際に動いて合格するものが 2 本増え（`app_disc_ysjp`・`app_session_ysjp`）、
77 の skip が 1 本増える（`app_disc_other_ysjp`）はず [A]。

### 15.7 macOS で手で確かめていただくこと（任意）

| ID | 手順 | 見えるはずのもの |
|---|---|---|
| M1 | `YsIandII_JP.app` で遊び、設定に `record_sessions=1` を書いて（`~/Library/Application Support/YsIandII_JP/YsIandII_JP.ini`）もう一度遊ぶ | 同じフォルダの `sessions/session_*.txt` の 2 行目が `# edition: jp` |
| M2 | 北米版 `YsRecomp.app` で同じく録画 | 2 行目が `# edition: usa`（北米版の録画に増えるのはこの 1 行だけ） |

### 15.8 未解決・次の段へ

| ID | 内容 | 段 |
|---|---|---|
| B6-1 | C のトレースツール（`pce_trace`・`ys_trace` の `--input`）は版を見ない（Q6-3）。Python のツールが先に止めるので、いまの使い方（`check_session.py`・`check_all_sessions.py`・`run_bios_check.py` から呼ぶ）では版の違うセッションは届かない。日本版のトレースツール（`ys_trace_jp`・`pce_trace_jp`、B1-3）を作るときに、拡張（`ys_trace_ext.c`）で見るかを決める | 3C |
| B6-2 | ほかの版のディスクを渡したときの文は「<ゲーム名> ではない」のまま（Q6-1）。「北米版のディスクです。YsRecomp で動かしてください」と案内するには、実行ファイルがほかの版の指紋を持つ必要がある（設計の変更） | 必要なら 3B-8／Phase 4 で相談 |
| B6-3 | `YsBehaviour` は今 1 つ（B5-6）。ほかにも、設定の項目がないのに profile を読んで、NULL で黙って止まる働きがないかの洗い出し（`g_ys_profile.<部分>` を読むコードと、機能・働きの表の突き合わせ）は、無効な機能の表（E7、`05_jp_disabled_features.md`）を作る 3B-8 で行う | 3B-8 |
| B6-4 | Windows での 3B-6 の確認（15.6） | 後日の実機 [W] |
| B5-6 | 記録は済んだ（15.2）。直すのは 3C | 3C |
| B5-1（Windows）、B5-2、B5-3、B5-4、B5-5 | 14.9 のとおり | 14.9 のとおり |

---

## 16. 3B-7 の結果（2026-12-06、macOS arm64）：ツールの版の引数（M2-4）、日本版のパッケージ、ランチャーの文言（B5-5）

B1-4（M2-4）と B5-5 を閉じた。北米版の試験の定義（名前・コマンド・期待値）は変えていない（16.4）。

### 16.1 決めたこと（2026-12-06、ユーザーの回答。すべて推奨案）

| ID | 問い | 決定 |
|---|---|---|
| Q7-1 | ランチャー（B5-5） | **最初の表紙の名前と年だけを版ごとにし、profile の `identity` に置く**（`launcher_name`・`launcher_date`。ASCII だけ：日本版にはゲームの文字がなく、ランチャーは手描きの代わりのフォントで書く。漢字は System Card 由来なので使えない）。北米版は今と同じ文字列、日本版は `Ys I & II`・`JP 1989`。表紙の絵はアイコン（Q4）と同じく共通のまま |
| Q7-2 | 日本版のパッケージ | **macOS と Windows の両方**。`dist/YsIandII_JP/`（`YsIandII_JP.exe` か `.app` と `README.txt`）と `dist/YsIandII_JP.zip`。`menu_font.bin`・`launcher_sfx.bin` は作られないので、入れも残しもしない。`--edition all` は両方を作る |
| Q7-3 | README_jp | **日本語で OS ごとに 2 本**（`package/README_jp.txt`、`package/README_jp-macOS.txt`）。System Card 3.0 が要ること、BIOS → フォルダの選び方、使えない機能、北米版のディスクとセッションは使えないこと。ROM・BIOS に由来する文はない |
| Q7-4 | `app_package_ysjp` | 北米版と同じ形。中身は ROM なしでも確かめ、本物の BIOS とディスクがあれば空のフォルダから ini 経由で 600 フレーム（なければ 77） |
| Q7-5 | M2-4 のツール | `--edition`（既定 `usa`）。今の位置引数の呼び方はそのまま。装備のプレビュー 2 本は日本版を終了コード 1 で拒む。`app_start_ysjp`・`app_launcher_ysjp` を足す。`make_icon.py` は引数を足さない（Q4 で絵が共通のため不要）。`--help` と引数の試験を足す |

- 計画表（4 章）の 3B-7 にある「パッケージは Windows のみ」は、M3-6 で macOS のパッケージができたので、両方で作る形にした。

### 16.2 変更の内容

| ファイル | 内容 |
|---|---|
| `runtime/profile/ys_profile.h`、`profile_usa.c`、`profile_jp.c` | `YsIdentity` に `launcher_name`・`launcher_date`。北米版は `launcher.c` にあった文字列をそのまま移した（`Ys Book I & II`、`JP 1989  US 1990`）。日本版は新しく決めた名前（`Ys I & II`、`JP 1989`。年は `launcher.c` の確認済みの日付 1989-12-21 の注記から） |
| `runtime/app/launcher.{h,c}`、`runtime/main.c` | 配列 `launcher_games[]` を関数 `launcher_game(i)` に替えた。0 番は profile の名前と年、1・2 番（Ys III、Ys IV）は今までどおり |
| `tests/profile/profile_check.c` | 2 つの文が空でないことと、印字できる ASCII だけであること（ランチャーは 8x8 のフォントで書くため） |
| `tools/package/make_package.py` | 版ごとの中身を `Package(edition)` にまとめた（実行ファイル名、README、残すもの、入れるゲームのデータ）。北米版の `EXE`・`FILES`・`KEEP`・`GAME_DATA` は前と同じ値で残る。渡された実行ファイルがその版のものでなければ止まる |
| `package/README_jp.txt`、`package/README_jp-macOS.txt`（新規） | 日本語の README（Q7-3） |
| `tools/package/run_package_test.py`（Windows）、`run_package_test_macos.py` | `--edition`・`--bios`。日本版は ini に `bios_file`、`Interpreter only` の行を見る。引数なしの動きは前と同じ |
| `tools/app/run_app_start_test.py`、`run_launcher_test.py` | 同じく `--edition`・`--bios`。ランチャーは、日本版では効果音とメニューの文字を記録も読み込みもしないこと（`hidden console`・`Ys effects` の行がなく、`launcher_sfx.bin`・`menu_font.bin` がない）と、`Launcher: Ys I & II chosen` を確かめる |
| `tools/equip/equip_preview.py`、`equip_ice_preview.py` | `--edition`。値を持つのは `usa` だけ（`EQUIP_EDITIONS`）。ほかの版は理由の文と終了コード 1。既定の出力先は版の `game_dir` の下 |
| `tools/app/run_tools_edition_test.py`（新規） | 試験 `tools_edition_args`（16.3） |
| `scripts/build.sh`、`build.ps1` | パッケージを作る版に `jp`。実行ファイルの名前を `tools/editions.py` から取る |
| `cmake/ys_edition.cmake`、`CMakeLists.txt` | インタプリタだけの版の試験に `app_start<suffix>`・`app_launcher<suffix>`・`app_package<suffix>`。共通の `tools_edition_args`。ラベル：`tools_edition_args`・`app_start_ysjp` は quick、`app_launcher_ysjp`・`app_package_ysjp` は package |
| `CLAUDE.md` | 「`--package --edition jp` はまだない」の文を今の形に替えた（それ以外の更新は 3B-8） |

### 16.3 試験

| 試験 | ROM | 確かめること |
|---|---|---|
| `tools_edition_args`（quick、共通） | 不要 | 7 本（装備のプレビュー 2、`run_app_start_test`、`run_launcher_test`、`make_package`、パッケージの試験 2）の `--help` が `--edition` を出す。`--edition xx` で終了コード 2 と `unknown edition 'xx'`（ほかの引数を読む前）。装備のプレビュー 2 本は `--edition jp` で終了コード 1 と `edition jp has no equipment values` |
| `app_start_ysjp`（quick） | 日本版と BIOS（なければ 77） | ini（`game_folder`・`bios_file`）だけで起動し、`Interpreter only`、600 フレーム、`saves/` に 2048 バイト、ini に `bios_file` と画面の既定値が残る（約 2 秒） |
| `app_launcher_ysjp`（package） | 同上 | ランチャーをキーで動かし、画面 4 枚が違う、オプションメニューの開閉、`Launcher: Ys I & II chosen`、効果音とメニューの文字がないこと（2 回） |
| `app_package_ysjp`（package） | 中身は不要。走らせる部分は日本版と BIOS（なければ 77） | フォルダと zip の中身（macOS：`YsIandII_JP.app` と `README.txt`、署名が有効、作り直すと新しくなる。Windows：`YsIandII_JP.exe` と `README.txt`（と `launcher/`）、アイコン、`/MT`、作り直しで ini・`saves/`・`sessions/` だけが残る）。展開した zip から ini 経由で 600 フレーム、セーブと録画がユーザーのフォルダへ |

- 期待値の文字列は、コードの中の英語の文と、profile に決めた名前（`Ys I & II`）だけ。ROM・BIOS に由来する値はない。

わざと壊すと失敗すること [C]：
- 日本版の `launcher_name` に ASCII でない文字（`Ⅰ`）を入れると、`profile_ysjp`（`not printable ASCII`）と `app_launcher_ysjp` が失敗する。
- `equip_preview.py` の `EQUIP_EDITIONS` に `jp` を足すと、`tools_edition_args` が失敗する（日本版を拒まず、ディスクがないとして 77 で終わるため）。
- 元に戻すとすべて合格。

### 16.4 北米版の試験の定義が前と同じこと（macOS、[C]）

15.4 と同じ方法（基準 `6f9c9b9`（HEAD）を `git archive` で、作業ツリーを別のフォルダに写し、同じ場所で 4 通りに構成して、
`ctest --show-only=json-v1` を試験の名前ごとに比べた）。

| 構成 | before | after | 差 |
|---|---|---|---|
| 北米版あり・日本版あり | 113 本 | 117 本 | 増えたのは `tools_edition_args`・`app_start_ysjp`・`app_launcher_ysjp`・`app_package_ysjp`。定義が変わった試験 0、消えた試験 0、順番も同じ |
| 北米版あり・日本版なし | 113 本 | 117 本 | 同じ |
| 北米版なし・日本版あり | 45 本 | 49 本 | 同じ |
| 両方なし | 45 本 | 49 本 | 同じ |

- ラベル（両方あり）：`quick` 31 → 33、`jp` 11 → 14、`package` 2 → 4。`usa` 82、`console` 21、`recomp` 49、`history` 10 は同じ。
- 定義は同じでも、北米版の 5 本（`app_start_ys`・`app_launcher_ys`・`app_package_ys`・`equip_preview_ys`・`equip_ice_preview_ys`）は
  中身を替えたスクリプトを呼ぶ。5 本とも合格（16.5）。
- T1（`tools/profile_values.py HEAD`）：数は 0 件が出て 0 件が入った。文字列は 2 件が出て 4 件が入った。出た 2 件（`Ys Book I & II`、
  `JP 1989  US 1990`）は北米版の profile に入ったものと同じ。**差が 2 件**：日本版の `Ys I & II` と `JP 1989` は新しく決めた名前で、
  コードから移した値ではない（3B-2 の `window_title` などと同じ扱い。文字列には `--allow` がないので、差のまま記録する）。
  新しい数は 0・1 だけ。

### 16.5 macOS で確かめたこと

| 確かめたこと | 結果 |
|---|---|
| ビルド（`scripts/build.sh`） | 警告なし |
| 新しい試験と、スクリプトを替えた北米版の試験 | `tools_edition_args`、`app_start_ysjp`、`app_launcher_ysjp`、`app_package_ysjp`、`app_start_ys`、`app_launcher_ys`、`app_package_ys`、`equip_preview_ys`、`equip_ice_preview_ys`、`profile_ysjp`、`host_layers`、`app_features_ys`、`app_features_ysjp`、`app_launcher` の 14 本すべて合格 |
| `--test-all`（history 以外） | 107 本：合格 106、skip 1（`perf_ys`：基準 `build/perf_ref/hle` がない。前と同じ）、失敗 0（19 分 30 秒） |
| `--package`（`--edition all`） | `package` の 4 本が合格。`dist/YsRecomp/`・`dist/YsRecomp.zip`（19757 KB）と `dist/YsIandII_JP/`・`dist/YsIandII_JP.zip`（6419 KB） |
| 手で：日本版のランチャーの画面（`--launcher-test` の 40 フレーム目を 1 枚だけ見た） | 表紙 3 枚と、代わりのフォントの英字の文（`PC-ENGINE RECOMP PROJECT`、選んだ表紙の名前と年）。日本版に効果音はない |

### 16.6 Windows の実機での確認手順（保留：後日まとめて行う。15.6 と同じ形）

before は `6f9c9b9`、after はブランチの先頭（3B-7 のコミットを含む）。サブモジュールは変えていない。

```powershell
cd C:\work\YsRecomp
$env:Path = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;" + $env:Path
# before
git fetch; git checkout 6f9c9b9; git submodule update
Remove-Item -Recurse -Force build
.\build.ps1 *> b7_before_build.txt
ctest --test-dir build -C Release -N | Select-String "Test +#" | ForEach-Object { ($_ -split '\s+')[3] } | Set-Content b7_before_names.txt
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 *> b7_before_testall.txt
# after
git checkout feature/japanese-disc-support; git pull; git submodule update
.\build.ps1 *> b7_after_build.txt
ctest --test-dir build -C Release -N | Select-String "Total Tests"     # -> 117
ctest --test-dir build -C Release -N | Select-String "Test +#" | ForEach-Object { ($_ -split '\s+')[3] } | Set-Content b7_after_names.txt
Compare-Object (Get-Content b7_before_names.txt) (Get-Content b7_after_names.txt)
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 *> b7_after_testall.txt
ctest --test-dir build -C Release -R "tools_edition_args|app_start_ys|app_launcher_ys|app_package_ys|profile_ysjp" -V *> b7_after_new.txt
.\build.ps1 -Test -Edition usa *> b7_after_ed_usa_quick.txt
.\build.ps1 -Test -Edition jp *> b7_after_ed_jp_quick.txt
.\build.ps1 -Package -Edition jp *> b7_after_pkg_jp.txt
.\build.ps1 -Package *> b7_after_pkg_all.txt
Get-ChildItem dist | Select-Object Name, Length | Out-String | Set-Content b7_after_dist.txt
git status --short
Select-String -Path b7_*.txt -Pattern "warning|tests passed|\*\*\*Failed|Not Run|Skipped|Total Tests|Built|FAILED|OK:|Package:|Zip:|YsIandII_JP|YsRecomp" |
  ForEach-Object { "$($_.Filename): $($_.Line.Trim())" } | Set-Content -Encoding utf8 b7_results.txt
```

| ID | 確かめること | 合格の条件 |
|---|---|---|
| W1 | ビルド | `b7_after_build.txt` に `warning` の行がない（`launcher.c`、`profile_*.c`） |
| W2 | 試験の本数と名前 | before 113、after 117。`Compare-Object` は `tools_edition_args`・`app_start_ysjp`・`app_launcher_ysjp`・`app_package_ysjp`（`=>`）の 4 行だけ |
| W3 | 全試験（history 以外） | before 103 本、after 107 本。新しい 4 本以外の合格・skip・失敗が前後で同じ |
| W4 | 新しい試験と替えた試験 | `b7_after_new.txt` で `tools_edition_args: OK`、`app_start_ysjp`・`app_launcher_ysjp`・`app_package_ysjp`（`OK: package with ['README.txt', 'YsIandII_JP.exe'` と `launcher` を含む行、`OK: the package ran in a clean folder`）、北米版の `app_start_ys`・`app_launcher_ys`・`app_package_ys` が合格 |
| W5 | `-Edition` | `-Test -Edition usa`：25 本（24 → 25：`tools_edition_args`）。`-Test -Edition jp`：28 本（26 → 28：`tools_edition_args`・`app_start_ysjp`） |
| W6 | パッケージ | `-Package -Edition jp`：`dist\YsIandII_JP\`（`YsIandII_JP.exe`、`README.txt`、`launcher\`）と `dist\YsIandII_JP.zip`。`README.txt` をメモ帳で開くと日本語が化けずに読める（UTF-8、改行 CRLF）。`-Package`（all）：`dist\YsRecomp\` と `dist\YsIandII_JP\` の両方。`dist\YsRecomp\` の ini・`saves\`・`sessions\` は残る |
| W7 | 手で 1 回 | `dist\YsIandII_JP\YsIandII_JP.exe` をダブルクリック → BIOS の選択 → フォルダの選択 → ランチャーの最初の表紙の文が `YS I & II` / `RELEASED JP 1989` → ゲーム。エクスプローラーで `.exe` にアイコンがある |
| W8 | 作業ツリー | `git status --short` に `??` のログ以外が出ない |

貼っていただくもの：`b7_results.txt`、`b7_after_dist.txt`、`git status --short`。
push 後の CI（ROM なし）では、試験が 45 → 49 本、実際に動いて合格するものが 1 本増え（`tools_edition_args`）、77 の skip が 3 本増える
（`app_start_ysjp`・`app_launcher_ysjp`・`app_package_ysjp`。最後はパッケージの中身を確かめてから 77）はず [A]。

### 16.7 macOS で手で確かめていただくこと（任意）

| ID | 手順 | 見えるはずのもの |
|---|---|---|
| M1 | `scripts/build.sh --package` のあと、`dist/YsIandII_JP.zip` を Finder で展開し、`YsIandII_JP.app` を右クリック→「開く」 | 1 回目だけ「開く」の確認。BIOS とフォルダはすでに ini にあれば窓なし（`~/Library/Application Support/YsIandII_JP/`）。ランチャーの最初の表紙の文が `YS I & II` / `RELEASED JP 1989` |
| M2 | `dist/YsIandII_JP/README.txt` をテキストエディットで開く | 日本語の README（Mac 版） |
| M3 | `dist/YsRecomp/YsRecomp.app` で同じく | ランチャーの最初の表紙の文は前と同じ（`Ys Book I & II`、`JP 1989  US 1990`。字の形はメニューの文字による） |

### 16.8 未解決・次の段へ

| ID | 内容 | 段 |
|---|---|---|
| B7-1 | Windows での 3B-7 の確認（16.6）。とくに W6（メモ帳での日本語の README）と W7（`.exe` のアイコン） | 後日の実機 [W] |
| B7-2 | 日本版の表紙の絵（`YS I II.jpg` は共通のまま）。分けるなら絵はユーザーが用意し、表紙の名前の表（`main.c` の `k_launcher_images`）を profile に移す | 必要なら Phase 4 |
| B7-3 | ランチャーの文は ASCII だけ（代わりのフォント）。日本語で出すには、ROM・BIOS に由来しないフォントが要る（今は持たない） | 記録のみ |
| B7-4 | `app_package_ysjp`・`app_launcher_ysjp` は `package` のラベル。`--test-all` には入るが、`-Test` には入らない（北米版と同じ扱い） | 記録のみ |
| B1-4、B5-5 | **閉じた**（16.1、16.2） | — |
| B6-1〜B6-4、B5-1（Windows）、B5-2、B5-3、B5-4、B5-6 | 15.8、14.9 のとおり | 15.8、14.9 のとおり |

### 16.9 CI の結果と、3B-3 からの見落としの直し（2026-12-06）

- push した `e038fb1`（3B-3〜3B-7 を初めて CI に通した）の Windows CI（run 47551660505）：**試験の比べは合格**
  （`ctest_report: OK`。head 49 本のうち合格 24、skip 24（77）、失敗 1 は既知の `cpu_huc6280`。新しい失敗・消えた試験・
  合格から skip に変わったものはない。基準 `06b62c6` は 31 本）。`tools_edition_args` は合格、`app_start_ysjp`・
  `app_launcher_ysjp`・`app_package_ysjp` は日本版のディスクがないので 77 [C]。
- **失敗した段**：「Compile the player's resources (.rc and .ico) with rc.exe」が
  `RC1110: could not open ...\head\build\rc\YsRecomp.rc` で止まった [C]。原因：3B-3 で CI は `build\rc\YsRecomp.rc` を
  コンパイルするようにしたが、北米版の `.rc` を書く `platform_app_executable` は、ディスクと BIOS があるときの枝
  （`ys_edition()` の再コンパイルの節）でしか呼ばれない。CI にはディスクがないので、ファイルができなかった
  （3B-3〜3B-6 は CI を通していなかったので、今まで出なかった）。3B-7 の変更が原因ではない。
- **直し**：`cmake/ys_edition.cmake` で、ディスクか BIOS がないときも、`platform_app_resources` があれば（Windows だけ）
  `build/rc/<実行ファイル>.rc` を書く。実行ファイルは作らない。macOS は何も変わらない。
- 確かめたこと（macOS）：Windows の `platform_app_resources` だけを `CMAKE_PROJECT_INCLUDE` で差し込み、ディスクなしで構成
  すると `rc/YsRecomp.rc` ができ、FileDescription・OriginalFilename・ICON が北米版の値 [C]。試験の定義の 4 通りの比べ
  （16.4 と同じ方法、before = `e038fb1`）：117→117、117→117、49→49、49→49、変わった定義 0、順番も同じ [C]。
  `scripts/build.sh --test`：33 本合格 [C]。
- Windows：次の push の CI で rc.exe の段が通ることを確かめる（**確認待ち**。通れば `YsIandII_JP.rc` の段も初めて動く）。
- 直しを push した `521906a` の CI（run 47554646316）：試験の比べは前と同じく合格（49 本、合格 24、skip 24、失敗 1 は
  `cpu_huc6280`）。rc.exe は 3 つの `.rc` をすべてコンパイルでき、北米版の 2 つの確認（`.ico` と、基準の `.res` との比べ）
  は合格 [C]。**`YsIandII_JP.rc` の確認が失敗**：`check_rc: version information without the product name`。
  `tools/ci/check_rc.py` が製品名を `YsRecomp` に固定していたため（日本版の ProductName は 3B-3 から `YsIandII_JP`）。
  北米版の `.rc` で先に止まっていたので、この段が動いたのは初めて。
- 2 つ目の直し：`check_rc.py` に `--product NAME`（既定 `YsRecomp`。北米版の 2 つの呼び出しは前と同じ）を足し、workflow の
  日本版の呼び出しに `--product YsIandII_JP` を渡す。確かめ方はゆるめていない（版の名前で同じ確認をする）。
  確かめたこと（macOS、合成の `.res` と `.ico`）：ProductName が `YsIandII_JP` の `.res` は `--product YsIandII_JP` で
  `check_rc: OK`（終了 0）、既定のままでは `version information without the product name YsRecomp`（終了 1）[C]。
- Windows：次の push の CI で rc.exe の段の全体が通ることを確かめる（**確認待ち**）。→ `b5d35e9` の CI で通った（17.6）。

---

## 17. 3B-8 の結果（2026-12-06、macOS arm64）：まとめ（E1〜E8）、無効な機能の表、B5-3、B6-3

Phase 3B の最後の段。無効な機能と働きの表（`05_jp_disabled_features.md`）を作り、B6-3 の洗い出しで見つかった働きを
ログに出すようにした。B5-3（ini の既定値）を直した。北米版の試験の定義（名前・コマンド・期待値）は変えていない（17.4）。

### 17.1 決めたこと（2026-12-06、ユーザーの回答。すべて推奨案）

| ID | 問い | 決定 |
|---|---|---|
| Q8-1 | B5-3：日本版の ini に、使えない機能の既定値（`smooth_motion=1` など）が書き足される | **書き足さない**。使えない機能の項目は、ini になければ足さない。すでにある値は消さない。3C で部分が入れば、次の起動で既定値が入る。北米版は何も変わらない。メニューで変えたときに 0 を書くのは今のまま |
| Q8-2 | B6-3：設定の項目がないのに、profile が NULL だと黙って止まる働きが見つかったら | **`YsBehaviour` に足す**（ログと `--features` に出し、`BEHAVIOURS_OFF` に足す）。働きのコードは変えない。12 の機能の件数と、北米版の期待値は変えない |
| Q8-3 | B6-2：ほかの版のディスクを渡したときの文 | **今のまま、記録だけ**（版を案内するには、ほかの版の指紋を持つ設計の変更が要る。必要なら Phase 4 で相談） |
| Q8-4 | Windows の確認手順の before | **3B 全体を 1 回で**（before は `8a1033d`）。3A の 14.4 を同じ日に先に行う。段ごとの手順は詳しい版として残す |

### 17.2 変更の内容

| ファイル | 内容 |
|---|---|
| `runtime/app/config.{h,c}` | `config_remove`（キーを消す。ほかの順番は変えない） |
| `runtime/main.c` | `k_feature_keys`（設定の項目を持つ 8 つの機能 → ini のキー 9 個。`crop` は `crop` と `hud_background`）。`app_load_settings` は、読み込む前になかったキーのうち、使えない機能のものを書き足さない（B5-3） |
| `runtime/app/ys_features.{h,c}` | `YsBehaviour` に 4 つ：`torn window fix`（windows）、`late scroll split fix`（scroll）、`late frame fix`（engine、common）、`item window in front of the portrait`（windows）。B6-3 の洗い出し（17.3） |
| `CMakeLists.txt` | 日本版の `BEHAVIOURS_OFF` に上の 4 行（`app_features_ysjp` の期待値。日本版の試験だけ） |
| `tools/app/run_app_start_test.py` | 起動時のログに出た無効な機能の設定のキーが、ini にないことを確かめる。北米版は無効な機能がないので、確かめることがない（期待値は前と同じ） |
| `review_jp/05_jp_disabled_features.md`（新規） | 無効な機能 12 と働き 5 の表、ログとの一致の確かめ方、B6-3 の洗い出し、部分を足すときの手順（E7） |
| `CLAUDE.md` | profile 層の節（働き 5 つ、無効な機能の表、ini）、確認待ちの一覧（17.7）、`review_jp/` の `05_` が 2 つあること |

### 17.3 B6-3 の洗い出し（[C]：コードを読んだ）

- `g_ys_profile.<部分>` を読むコード（`runtime/`、`tools/trace/`、`tests/`）をすべて拾い、呼ばれ方を 1 つずつ見た（表は `05_jp_disabled_features.md` の 5 章）。
- 設定の項目なしに働いて、部分が NULL だと黙って止まるものは、B5-6 のほかに 4 つ。どれも `prep_run`（`main.c`）の画像の直しで、
  フックが記録した値（ウィンドウ・スクロール・エンジンの一覧）を入力にする。日本版ではフックが何も記録しないので、最初の判定で
  0 を返す（直さない）。北米版と同じ欠陥が日本版の画像に出るかどうかは [U]（部分を入れる 3C で確かめる）。
- オープニングの早送りのキー（`intro_skip.c`）も設定の項目を持たない。ただし `intro skip` の機能と同じ部分で止まり、その行で
  分かるので、働きには足さなかった（05 の 2 章に書いた）。
- トレースツール（`ys_trace_ext.c`、`ys_actors.c`）はプレイヤーではない。日本版のトレースツールはまだないので、範囲外（B1-3、B6-1）。

### 17.4 試験

| 試験 | 変わったこと |
|---|---|
| `app_features_ysjp`（quick、日本版） | 期待値に働き 4 行（定義が変わったのはこの試験だけ） |
| `app_start_ysjp`（quick、日本版） | 同じ定義。スクリプトに B5-3 の確かめ：`OK: no settings key for the 11 disabled features` |
| `app_start_ys`（quick、北米版） | 同じ定義・同じ期待値。スクリプトは替えたが、北米版では新しい確かめは何もしない |

わざと壊すと失敗すること [C]：
- `main.c` の `config_remove` を外すと、`app_start_ysjp` が `FAILED: the configuration has smooth_motion, but the feature 'smooth motion' is disabled` などで失敗する。
- `CMakeLists.txt` の `BEHAVIOURS_OFF` から `late frame fix=engine` を消すと、`app_features_ysjp` が失敗する（一覧は完全一致）。
- 元に戻すとすべて合格。

### 17.5 試験の定義（macOS、[C]）

16.4 と同じ方法（before を `git archive` で、作業ツリーを同じフォルダに写し、4 通りに構成して、
`ctest --show-only=json-v1` のコマンドと属性を、試験の名前ごとに比べた）。

| 構成 | 3B-7（`b5d35e9`）→ 今 | 3B の前（`8a1033d`）→ 今 |
|---|---|---|
| 北米版あり・日本版あり | 117 → 117。変わった定義は `app_features_ysjp` だけ。増減 0、順番も同じ | 100 → 117。増えた 17 本は 17.8 の W2 の名前。**消えた試験 0、北米版の 100 本で定義が変わったもの 0**、順番も同じ |
| 北米版あり・日本版なし | 117 → 117、同じ | 100 → 117、同じ |
| 北米版なし・日本版あり | 49 → 49、同じ | 33 → 49（16 本。`app_features_ys` は北米版のディスクが要る） |
| 両方なし | 49 → 49、同じ | 33 → 49、同じ |

- ラベル（両方あり）：`quick` 33、`console` 21、`recomp` 49、`history` 10、`package` 4、`usa` 82、`jp` 14（3B-7 と同じ）。
- 定義は同じでも、3B の間に中身を替えたスクリプトを呼ぶ北米版の試験がある（16.4 の 5 本と、17.4 の `app_start_ys`）。どれも合格（17.6）。

### 17.6 macOS で確かめたこと

| 確かめたこと | 結果 |
|---|---|
| ビルド（`scripts/build.sh`） | 警告なし |
| `--test`（quick） | 33 本合格 |
| `--test-all`（history 以外） | 107 本：合格 105、skip 1（`perf_ys`：基準 `build/perf_ref/hle` がない。前と同じ）、**失敗 1（`app_prep_ys`）** |
| `app_prep_ys` の失敗の切り分け | 1 本だけで 3 回動かしても失敗。**ランタイムを 3B-7（HEAD）のものに戻したビルドでも同じく失敗**したので、3B-8 の変更が原因ではない [C]。記録は「フレームに 50 ms」「準備が間に合わない」が続く。同じ時間に、この作業とは関係のないユーザーの Python のプロセス（`tools/eval_read.py`、CPU 約 120%）とリモートデスクトップが動いていた。時間の乱れが原因と考えている [A]（M3-5-1 の「まれに失敗する」と同じ種類）。**機械が空いているときに、もう一度確かめる必要がある**（17.9 の B8-1） |
| `--package`（`--edition all`） | `package` の 4 本が合格。`dist/YsRecomp.zip`（19752 KB）と `dist/YsIandII_JP.zip`（6420 KB） |
| E8 | PCERecomp（`76ab827`、変更なし）に `\bYs\b|ys_|app/|Adol` はない（`always_inline` の誤検出だけ）。`host_layers`（規則 1〜8）は合格。`runtime/app` と `main.c` で版の名前を比べるのは `session_edition.c` だけ（規則 7 の例外） |
| Windows CI（`b5d35e9`、run 47556376127） | 成功。試験の比べ `ctest_report: OK`（49 本：合格 24、skip 24（77）、失敗 1 は既知の `cpu_huc6280`）。rc.exe の段は 3 つの `check_rc: OK`（16.9 の確認待ちが閉じた） |

### 17.7 終了条件（E1〜E8）

| # | 条件 | macOS | Windows |
|---|---|---|---|
| E1 | `YsIandII_JP` がビルドできる（ROM がない構成でも） | [C]（17.6）。ROM なしの構成でも定義される（17.5 の「両方なし」） | CI で `YsIandII_JP` を含むビルドと `.rc` は成功 [C]。実機の確認は 17.8 の W1 で待ち |
| E2 | 起動時に版と無効な機能を 1 行ずつ出す。メニューで灰色 | [C]（`app_features_ysjp`、`app_menu_disabled`、手で 3B-4） | 待ち（W4、W9） |
| E3 | 実 BIOS が要る（ini → ファイル選択 → 文） | [C]（3B-5 の試験と、ユーザーの手での確認 B5-1） | 待ち（W4、W9） |
| E4 | ディスクの扱い（Q1：受け付けて、ほかは文で拒否） | [C]（`app_disc_ysjp`、`app_disc_other_ysjp`） | 待ち（W4） |
| E5 | 北米版の試験の本数・名前・結果が 3B の前と同じ | 本数・名前・定義は [C]（17.5）。結果は 107 本のうち合格 105・skip 1（`perf_ys`、前と同じ）で、`app_prep_ys` が負荷のある環境で失敗（3B-7 のビルドでも同じ）。**空いた機械での再確認が要る** | 待ち（W2、W3、W5、W6） |
| E6 | 日本版の ROM 不要の試験が合格。ROM があれば起動の煙試験も | [C]（`jp` の 14 本すべて合格） | CI で ROM 不要の分は [C]。実機は待ち（W4） |
| E7 | 無効な機能の表がログと一致する | [C]（`05_jp_disabled_features.md` の 2・3 章 = `FEATURES_OFF`・`BEHAVIOURS_OFF` = `app_features_ysjp` の完全一致） | 待ち（W8） |
| E8 | PCERecomp に Ys のものがない。版の分岐が散らばっていない | [C]（17.6） | 同じソース |

→ **3B は macOS で終わった。ただし E5 の `app_prep_ys` は、空いた機械での再確認が残っている。Windows の実機での確認はすべて待ち。**

### 17.8 Windows の実機での確認手順（3B 全体を 1 回で。保留：後日まとめて行う）

→ 2026-12-26：Windows の実機の確認を行わずに Phase 4 を締めた（`08_phase4_plan.md` の 8 章）。行うときは、この手順ではなく、全部をまとめた `09_phase4_windows.md` を使う。

- 決めたこと（Q8-4）：before は `8a1033d`（3B-1 の直前。3B-0 は試験を足していない）、after はブランチの先頭（3B-8 のコミットを
  含む）。サブモジュールはどちらも `76ab827`。
- **先に 3A の確認（`05_phase3a_plan.md` の 14.4）を同じ日に行う。** 3A で差が出たら、3B の確認は 3A を直してから行う。
- 3B で差が出たときは、段ごとの手順（10.4、11.7、12.6、13.6、14.7、15.6、16.6）でどの段かを探す。

```powershell
cd C:\work\YsRecomp
$env:Path = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;" + $env:Path
# before (3B-1 の直前)
git fetch; git checkout 8a1033d; git submodule update
Remove-Item -Recurse -Force build
.\build.ps1 *> b8_before_build.txt
ctest --test-dir build -C Release -N | Select-String "Test +#" | ForEach-Object { ($_ -split '\s+')[3] } | Set-Content b8_before_names.txt
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 *> b8_before_testall.txt
# after
git checkout feature/japanese-disc-support; git pull; git submodule update
.\build.ps1 *> b8_after_build.txt
ctest --test-dir build -C Release -N | Select-String "Total Tests"     # -> 117
ctest --test-dir build -C Release -N | Select-String "Test +#" | ForEach-Object { ($_ -split '\s+')[3] } | Set-Content b8_after_names.txt
Compare-Object (Get-Content b8_before_names.txt) (Get-Content b8_after_names.txt) | Out-String | Set-Content b8_names_diff.txt
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 *> b8_after_testall.txt
ctest --test-dir build -C Release -L jp -V *> b8_after_jp.txt
ctest --test-dir build -C Release -R "^(app_features_ys|app_start_ys|tools_edition_args|host_layers)$" -V *> b8_after_usa_checks.txt
.\build.ps1 -Test -Edition usa *> b8_after_ed_usa_quick.txt
.\build.ps1 -Test -Edition jp *> b8_after_ed_jp_quick.txt
.\build.ps1 -TestAll -Edition usa *> b8_after_ed_usa_all.txt
.\build.ps1 -TestAll -Edition jp *> b8_after_ed_jp_all.txt
.\build.ps1 -Package *> b8_after_pkg_all.txt
Get-ChildItem dist | Select-Object Name, Length | Out-String | Set-Content b8_after_dist.txt
build\Release\YsIandII_JP.exe --version *> b8_after_version.txt
build\Release\YsIandII_JP.exe --features *>> b8_after_version.txt
build\Release\YsRecomp.exe --features *>> b8_after_version.txt
git status --short
Select-String -Path b8_*.txt -Pattern "warning|tests passed|\*\*\*Failed|Not Run|Skipped|Total Tests|Built|FAILED|OK:|OK |Package:|Zip:|edition|disabled|YsIandII_JP|YsRecomp" |
  ForEach-Object { "$($_.Filename): $($_.Line.Trim())" } | Set-Content -Encoding utf8 b8_results.txt
```

| ID | 確かめること（E） | 合格の条件 |
|---|---|---|
| W1 | ビルド（E1） | `b8_after_build.txt` に `warning` の行がない。`build\Release\YsIandII_JP.exe` ができる。構成の表示に `YS_JP_CUE: …/roms/jp/Ys I & II (Japan).cue (SHA-1 bdb25f76…)` と `YS_JP_BIOS: …/roms/bios/syscard3.pce (SHA-1 79f5ff55…)` |
| W2 | 試験の本数と名前（E5） | before 100、after 117。`b8_names_diff.txt` は 17 行で、すべて `=>`（after にだけある）：`jp_boot_ysjp`、`profile_ysjp`、`app_version_ysjp`、`app_bios_required_ysjp`、`app_boot_ysjp`、`app_features_ys`、`app_features_ysjp`、`app_menu_disabled`、`app_bios_flow_ysjp`、`app_bios_player_ysjp`、`app_disc_ysjp`、`app_disc_other_ysjp`、`app_session_ysjp`、`tools_edition_args`、`app_start_ysjp`、`app_launcher_ysjp`、`app_package_ysjp`。`<=` の行がない（北米版の試験は消えていない） |
| W3 | 全試験（history 以外。E5、E6） | before 90 本、after 107 本。before にもある 90 本の合格・skip・失敗が前後で同じ（skip は `perf_ys`）。新しい 17 本は合格（日本版のディスクか BIOS がなければ、ROM の要るものは 77 で skip。skip は合格ではないので、日本版を置いて行う） |
| W4 | 日本版の試験（E2、E3、E4、E6、E7） | `b8_after_jp.txt`：14 本合格。とくに `app_features_ysjp`（無効な機能 11 行と働き 5 行）、`app_bios_flow_ysjp`（BIOS の文と警告）、`app_disc_ysjp`（拒否の文 4 通り）、`app_start_ysjp` の `OK: no settings key for the 11 disabled features` |
| W5 | 北米版の確かめ（E5） | `b8_after_usa_checks.txt`：`app_features_ys` が `profile usa: 0 of 12 features disabled` だけ、`app_start_ys`・`tools_edition_args`・`host_layers` が合格 |
| W6 | `-Edition`（E5） | `-Test -Edition usa`：25 本、`-Test -Edition jp`：28 本、`-Test`（既定 all）：33 本。`-TestAll -Edition usa`：93 本、`-TestAll -Edition jp`：35 本。どれも失敗 0 |
| W7 | パッケージ | `dist\YsRecomp\`・`dist\YsRecomp.zip` と `dist\YsIandII_JP\`（`YsIandII_JP.exe`、`README.txt`、`launcher\`）・`dist\YsIandII_JP.zip`。`dist\YsRecomp\` の ini・`saves\`・`sessions\` は残る |
| W8 | 版と一覧 | `b8_after_version.txt`：`YsIandII_JP edition jp`、日本版の 16 行と `profile jp: 11 of 12 features disabled`、北米版の `profile usa: 0 of 12 features disabled` |
| W9 | 手で 1 回（E2、E3） | `dist\YsIandII_JP\YsIandII_JP.exe` をダブルクリック（ini がなければ）→ BIOS がない窓 → ファイルの選択で `syscard3.pce` → フォルダの選択で日本版のフォルダ → ランチャー（最初の表紙の文が `YS I & II` / `RELEASED JP 1989`、効果音なし）→ System Card の画面 → ゲーム。Esc の設定画面で、無効な 8 項目が灰色の `Off`。エクスプローラーで `.exe` にアイコンがある。`dist\YsIandII_JP\README.txt` がメモ帳で化けずに読める |
| W10 | ini（B5-3） | W9 のあと、`dist\YsIandII_JP\YsIandII_JP.ini` に `smooth_motion`・`crop`・`hud_background`・`smooth_fades`・`visual_equipment`・`instant_dialog`・`reward_popups`・`enemy_hp_bars`・`intro_to_menu` の行がない（設定画面で何か変えて閉じた場合は、それらが 0 で書かれる） |
| W11 | 作業ツリー | `git status --short` に `??` のログ以外が出ない |

貼っていただくもの：`b8_results.txt`、`b8_names_diff.txt`、`b8_after_dist.txt`、`git status --short`。

### 17.9 未解決・次の段へ

| ID | 内容 | 段 |
|---|---|---|
| B8-1 | `app_prep_ys` が、この作業の間ずっと失敗した（17.6）。3B-7 のランタイムでも同じなので、3B-8 の変更が原因ではない [C]。機械の負荷が原因と考えている [A]。重いプロセスのないときに `ctest --test-dir build -C Release -R "^app_prep_ys$"` を 2〜3 回動かして、合格に戻るかを確かめる。戻らなければ、3B のどこかの段の変更を疑い、段ごとに切り分ける。**コミットの後に測り直した（17.10）：負荷が 2 を下回る時間がなく、合格と失敗が混じる。まだ閉じない** | 負荷のない機械で（Windows の実機の 17.8 でもよい） |
| B8-2 | Windows の実機での 3B 全体の確認（17.8）と、3A の 14.4 | 後日の実機 [W] |
| B8-3 | 4 つの画像の直しが日本版で要るか（北米版と同じ欠陥が日本版にも出るか）は [U]。部分（windows、scroll、engine、common）を入れたら、`BEHAVIOURS_OFF` から消し、05 の 3 章を替える | 3C |
| B6-2 | 記録だけ（Q8-3） | 必要なら Phase 4 |
| B5-3、B6-3 | **閉じた**（17.1、17.3） | — |
| B6-1、B1-2、B1-3、B3-4、B3-5、B5-6 | 15.8、12.7、14.9 のとおり | 3C |
| B7-2、B7-3、B7-4、B5-4 | 16.8、14.9 のとおり | 記録のみ／Phase 4 |
| Windows の確認（B5-1、B5-2、B6-4、B7-1、B4-2、B3-1、B1-1、B1-5、B2-1） | 17.8 にまとめた | 後日の実機 [W] |

### 17.10 B8-1 の測り直し（09a4949 のコミットの後、2026-12-06）

同じビルド（09a4949）で `ctest --test-dir build -C Release -R "^app_prep_ys$" --output-on-failure` を、3 つの時間帯に動かした。
3 回目は、1 分間の負荷の平均が 2.0 を 30 秒おきに 5 回続けて下回るまで待つスクリプトで動かしたが、2 時間（上限）待っても
一度も下回らなかった（4〜6）。ので、そのまま 5 回動かした。

| 時間帯 | 同時に重かったもの | 結果 |
|---|---|---|
| 1 | リモートデスクトップ（Jump Desktop、CPU 約 110%） | 3 回中 2 回合格、1 回失敗（差 2 フレーム） |
| 2 | ユーザーの Python（`tools/ocr_train.py`、50〜97%） | 5 回とも失敗（差 1〜21 フレーム） |
| 3 | 再起動の後の macOS の処理（`mobileassetd`、`replayd`、`modelcatalog`）と `tools/ocr_train.py`（最大 109%） | 5 回中 2 回合格、3 回失敗（下の表） |

時間帯 3 の 5 回（1 回 約 144 秒）：

| 回 | 直前の負荷（1 分 / 5 分） | 結果 | 差の出たフレーム | 片方でしか準備されなかったフレーム |
|---|---|---|---|---|
| 1 | 4.04 / 4.47 | 合格 | — | — |
| 2 | 5.10 / 5.05 | 失敗 | 3767, 3769 | 3766, 3768 |
| 3 | 3.04 / 4.19 | 合格 | — | — |
| 4 | 3.72 / 3.97 | 失敗 | 1841, 3316, 3751, 3752, 3753 | 3315, 3750 |
| 5 | 4.33 / 4.34 | 失敗 | 3416, 3418 | 3414, 3415, 3417 |

- 失敗した回では、差の出たフレームのほとんどが「片方でしか準備されなかったフレーム」のすぐ後にある [C]。準備の計算そのものが
  違うのではなく、フレームの受け渡しの時間がずれたときに出る差に見える [A]（M3-5-1 と同じ形）。
- 準備されたフレームの数は、自分のスレッドで 3845〜3846、窓で 3841〜3843。600 から後で両方にあるのは 3243〜3244。
- 結論：3B-8 の変更が原因ではない（17.6 で、3B-7 のランタイムでも失敗）[C]。負荷が原因という見立て [A] は変わらないが、
  負荷のない状態での合格はまだ確かめていない。B8-1 は開いたまま。重い作業を止めて負荷が 2 を下回る状態で 5 回動かすか、
  Windows の実機の確認（17.8）の中で確かめる。

追記（2026-12-06、Phase 3C の計画の前）：負荷を見たところ 1 分の平均 14.4 / 5 分 17.4（8 コア。重かったもの：Jump Desktop、
Python のプロセス数本）で 2 を下回っていなかったので、測っていない。B8-1 は開いたまま（`06_phase3c_plan.md` の 2 章）。

追記（2026-12-18、Phase 3C-2 の前）：1 分の平均 13.46 / 5 分 6.78（8 コア。重かったもの：QuickLook、Jump Desktop、siriactionsd）で
2 を下回っていなかったので、測っていない。B8-1 は開いたまま（`06_phase3c_plan.md` の 8.9）。

追記（2026-12-20、Phase 3C-3 の前）：1 分の平均 5.72 / 5 分 6.28（8 コア。重かったもの：Jump Desktop、WindowServer）で
2 を下回っていなかったので、測っていない。B8-1 は開いたまま（`06_phase3c_plan.md` の 9.1）。

追記（2026-12-20、Phase 3C-4 の前）：1 分の平均 6.36 / 5 分 7.04 / 15 分 7.65（8 コア）で 2 を下回っていなかったので、
測っていない。B8-1 は開いたまま（`06_phase3c_plan.md` の 10.1）。

追記（2026-12-20、Phase 3C-5 の前）：1 分の平均 4.64 / 5 分 5.38 / 15 分 5.66（8 コア）で 2 を下回っていなかったので、
測っていない。B8-1 は開いたまま（`06_phase3c_plan.md` の 11.1）。

追記（2026-12-20、Phase 3C-6 の前）：1 分の平均 7.45 / 5 分 6.30 / 15 分 6.19（8 コア）で 2 を下回っていなかったので、
測っていない。B8-1 は開いたまま（`06_phase3c_plan.md` の 12.1）。

追記（2026-12-20、Phase 3C-8a の前）：1 分の平均 6.61 / 5 分 6.12 / 15 分 6.25（8 コア）で 2 を下回っていなかったので、
測っていない。B8-1 は開いたまま（`06_phase3c_plan.md` の 14.1）。

追記（2026-12-20、Phase 3C-8b の前）：1 分の平均 6.34 / 5 分 6.22 / 15 分 6.62（8 コア）で 2 を下回っていなかったので、
測っていない。B8-1 は開いたまま（`06_phase3c_plan.md` の 15.1）。

追記（2026-12-20、Phase 3C-8c の前）：1 分の平均 3.86 / 5 分 4.63 / 15 分 4.73（8 コア）で 2 を下回っていなかったので、
測っていない。B8-1 は開いたまま（`06_phase3c_plan.md` の 16.1）。

追記（2026-12-20、Phase 3C-9 の前）：1 分の平均 21.92 / 5 分 15.63 / 15 分 11.68（8 コア）で 2 を下回っていなかったので、
測っていない。B8-1 は開いたまま（`06_phase3c_plan.md` の 17.1）。

追記（2026-12-21、Phase 3C-11 の前）：1 分の平均 22.82 / 5 分 16.24 / 15 分 10.18 で 2 を下回っていなかったので、
測っていない。B8-1 は開いたまま（`06_phase3c_plan.md` の 19.1）。

追記（2026-12-22、Phase 3C-12 の前）：1 分の平均 9.47 / 5 分 5.13 / 15 分 3.68（8 コア）で 2 を下回っていなかったので、
測っていない。B8-1 は開いたまま（`06_phase3c_plan.md` の 20.1）。

追記（2026-12-22、Phase 3C-13 の前）：1 分の平均 5.77 / 5 分 5.57 / 15 分 5.75（8 コア。画面共有の JumpConnect が 1 コア分を使っていた）で
2 を下回っていなかったので、測っていない。B8-1 は開いたまま（`06_phase3c_plan.md` の 21.1）。

追記（2026-12-22、Phase 3C-14 の前）：1 分の平均 7.39 / 5 分 6.92 / 15 分 6.85（8 コア。画面共有の JumpConnect と、ユーザーの node・postgres が
動いていた）で 2 を下回っていなかったので、測っていない。B8-1 は開いたまま（`06_phase3c_plan.md` の 22.1）。

追記（2026-12-23、Phase 3C-14 の後）：1 分の平均 3.97 / 5 分 5.06 / 15 分 7.21（8 コア）、少し後で 9.02（ユーザーの node・postgres が
動いていた）で 2 を下回っていなかったので、測っていない。B8-1 は開いたまま（`06_phase3c_plan.md` の 22.9）。

追記（2026-12-23、Phase 3D-2 の前）：1 分の平均 7.16 / 5 分 4.37 / 15 分 4.79（8 コア）で 2 を下回っていなかったので、測っていない。
B8-1 は開いたまま（`06_phase3c_plan.md` の 24.1）。

追記（2026-12-23、Phase 3E-1 の前）：1 分の平均 6.23 / 5 分 5.99 / 15 分 6.01（8 コア）で 2 を下回っていなかったので、測っていない。
B8-1 は開いたまま（`06_phase3c_plan.md` の 24.7）。

追記（2026-12-23、Phase 3E-2 の前）：1 分の平均 5.35 / 5 分 4.81 / 15 分 5.18（8 コア）で 2 を下回っていなかったので、測っていない。
B8-1 は開いたまま（`07_savestate_design.md` の 10 章）。
