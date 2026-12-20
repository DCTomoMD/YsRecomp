# Phase 3C の計画：日本版のディスクの地図、生成 C、profile の部分を入れて機能を有効にする

作成：2026-12-06（Opus 5.5、macOS arm64）。状態：3C-1（7 章、2026-12-06）と 3C-2（8 章、2026-12-18。プレイの記録の照合は記録が来てから）を実施。3C-3（9 章、2026-12-20）は
道具だけ：`dialog` は起動の台本で遅い文字が出ないので無効のまま、記録 S1 を待つ。3C-4（10 章）も道具だけ（`music`、記録 S6 を待つ）。
3C-5（11 章、2026-12-20）で `fade` を有効にした（smooth fades が使える）。
前提の資料：`03_disc_analysis.md`（Phase 2 の値。以下「03」）、`04_phase3b_plan.md` の 17 章（3B のまとめ）、
`05_jp_disabled_features.md`（無効な機能と働きの表）、`02_build_layout.md` の 4.3・6 章。

記号：[C] 確認済み、[A] 推測、[U] 不明、[W] Windows の実機で確認待ち。

## 1. 決めたこと（2026-12-06、ユーザーの回答。すべて推奨案）

| # | 問い | 決定 |
|---|---|---|
| Q1 | 03 で [A] にとどめた RAM 番地を [C] にする方法 | **実行して確かめる**。BIOS 付きの日本版を Ys 側のトレース拡張で動かし、どの命令（PC）がその番地を読み書きするかを記録する。[C] のフックの命令（03 の 5 章のシグネチャ）と一致したものだけを [C] にする。一致しないものは UNKNOWN のまま、その部分は入れない |
| Q2 | 日本版のセッション記録 | **起動の台本（`tests/input/ys_jp_boot.txt`）で始め、後で記録**。プレイの記録は、要る場面を書いた手順（3C-2）をユーザーに渡して、`YsIandII_JP` で録ってもらう |
| Q3 | 試験名・ライブラリ名 | **北米版はそのまま**（`recomp_*_ys`、`ys_recomp`、`equip_frames`）。日本版は `_ysjp` の試験と `ys_jp_recomp` を足す。北米版の試験の本数・名前・定義は変えない |
| Q4 | 3C の範囲 | **地図＋主な機能**：`disc.toml`・生成 C・ロックステップの後、`dialog`・`music`・`fade`・`screen`・`windows`・`scroll`・`engine`・`common`・`panel`・`reward` を 1 つずつ。`equip`（装備の絵）・`intro`/`intro_skip`・`launcher_sfx`・`menu_font` は 3D |

## 2. 始める前の状態

- 3B は macOS で終わった（04 の 17.7）。Windows の実機の確認は 04 の 17.8 と 05_phase3a_plan の 14.4 で待ち [W]。
- **B8-1（`app_prep_ys`）は開いたまま**。2026-12-06 にこの計画を作る前に負荷を見たところ、1 分の平均 14.4（5 分 17.4、
  8 コア）で、2 を大きく上回っていた（重かったもの：Jump Desktop、Python のプロセス数本）。規則どおり測っていない（04 の 17.10 に追記）。
  3C の各段では北米版の試験の結果を比べるので、`app_prep_ys` の失敗は「負荷のある環境での既知の失敗（B8-1）」として扱い、
  ほかの試験の失敗と分けて報告する（期待値は緩めない）。
- 日本版の実行ファイル `YsIandII_JP` はインタプリタだけ。profile の部分は `bios`・`disc`・`identity` だけが入っている。

## 3. 段階

各段の終わりに：試験（macOS）、北米版の試験の本数・名前・結果が前と同じこと、`05_jp_disabled_features.md` とログの一致
（`app_features_ysjp`）、Windows の手順（4 章へ足す）、コミットのコマンド、で止まる。

### 3C-1 ディスクの地図と生成 C

1. `games/ys_jp/disc.toml` を作る。数値は 03 の 4 章の [C] の値だけ（`base_sector` 3596、`[table]` 3660 / **0x19A** / 92 / 32 / 2、
   `far_call` **0x4B60 / 0x4B66 / 0x4B6C**、`boot`・`resident`・`program`・`area` の各値）。北米版のファイルを写して値を替えるのでは
   なく、03 の表の行ごとに書き、コメントに 03 の根拠（日本版の番地）を書く。
2. 推定の規則（`script`・`loose_pointers`・`routine_records`）[A] は、`recomp.py disc ... --check games/ys_jp/coverage` で確かめる。
   働かなければ使わない（その規則を外して、何が落ちるかを記録する）。
3. プログラム $01・$52 の far call（$4A1A/$4A20/$4A26、[C]）を載せるか（03 の R2-6）は、`--check` と `--interp-log` の結果で決める。
4. カバレッジ `games/ys_jp/coverage/`：起動の台本で `pce_trace --frame --coverage ... --bios <syscard3.pce>` を録る（Git に入れるのは
   北米版と同じく番地の一覧だけ。ROM のバイトは入れない。北米版の `games/ys/coverage` の扱いに合わせる）。
5. CMake：`ys_edition(jp ...)` にディスクの地図を渡す引数を足し、`ys_jp_recomp`（生成 C、LTCG なし、同時 4 本）を作って
   `YsIandII_JP` と日本版のトレースにリンクする。北米版の分は名前も定義も変えない。生成 C は `games/ys_jp/generated/`（Git 管理外。
   `.gitignore` を確かめる）。
6. 試験：`recomp_disc_ysjp`（カバレッジの確認）、`recomp_lockstep_ysjp`（`--bios` 付き、起動の台本でインタプリタと一致）。
   ROM がなければ 77。ラベルは `jp`。
7. 止まる条件：PCERecomp の再コンパイラ（`tools/recomp`）や BIOS の扱いに変更が要るとわかったら、**変更せずに止めて報告する**
   （作業規則 v2）。生成に約 5 分かかるのでバックグラウンドで動かす。

### 3C-2 RAM の確かめ（Q1）とプレイの記録（Q2）

1. Ys 側のトレース拡張（`tools/trace/ys_trace_ext.c`。PCERecomp は変えない）に、番地の一覧を受け取って、その番地を読み書きした
   命令の PC・バンク・回数を出すオプションを足す（名前は実装のときに決め、`--help` に書く）。PCERecomp の `TraceExt` で足りなければ止める。
2. 照合のスクリプト（`tools/trace/`）：03 の 6.2 の [A] の番地ごとに、「北米版でその番地を使う命令」に対応する日本版の命令
   （03 の 5 章の [C] のシグネチャの中、または同じシグネチャで探した命令）がその番地を使ったかを表にする。一致すれば [C]、
   しなければ [U]。結果は 3C の文書（本書の後ろの章）と `local_analysis/`（生の出力）に置く。
3. 帯の境界（03 の 6.1、R2-2）：$2ABE 付近から $36xx までの「−1」の帯の始まりと終わりは、同じ記録で、帯の両端の番地を使う命令から決める。
   決まらなければ [U] のまま、その帯の番地を使う部分は入れない。
4. プレイの記録の手順をユーザーに渡す（実際に録るのはユーザー）：Ys I の始め（町・ダンジョン・戦闘・会話・アイテムのウィンドウ・
   GOLD と EXP の増える場面）、Ys II の始め、ロード画面。録った記録は `games/ys_jp/sessions/`（北米版と同じく Git の扱いを確かめる）。
   この記録で 3C-1 のカバレッジとロックステップも広げる。
5. 起動の台本だけでは届かない番地（例：Ys II の分）は、記録が来るまで [U] のままにして、その部分を後回しにする。

### 3C-3 以降：部分を 1 つずつ（Q4）

順番は、値が [C] にそろっている部分から：

| 段 | 部分 | 有効になるもの | 値の状態（03） | 注意 |
|---|---|---|---|---|
| 3C-3 | `dialog` | instant dialog | シグネチャ・`SPEED` $27F6・PC 3 つが [C]（5.6） | ゲームを変える唯一の機能。セッションの `# dialog` を日本版でも確かめる |
| 3C-4 | `music` | CD track switch fix（3C-3 までの名前は menu music。誤り：10 章） | `MUSIC_PC` $425D、`MUSIC_FADE_PC` $4260 [C]（5.4） | 道具だけ、無効のまま（10 章）。記録 S6 を待つ |
| 3C-5 | `fade` | smooth fades | 命令列は [C]。`RAM_COLORS` $3C00、$221F、$2220、$2223 は [A] → 3C-2 で [C] にしてから | **済み（11 章）**：8.6 の対では [U] のまま。実行のデータの流れで [C] にして有効 |
| 3C-6 | `screen` | （crop の一部、働き「オープニングの間は設定画面を開かない」は `intro_skip` も要るので 3D） | `BOOT_PC`・`LOADER_PC`（JSR 先 $417E）[C]。プログラム $01・$04 の役割は [A]、画面の幾何は [U] | **道具だけ、無効のまま（12 章）**：$01・$04 は実行で [C]。`screen` だけで枠とパネルのフェードが働き、その範囲（幾何）が [U] なので 3C-8 で入れる。**3C-8a で入れた（14 章）**：$08・$01 の幾何は [C]、Ys II の $30 は UNKNOWN |
| 3C-7 | `windows`、`scroll` | 働き「torn window fix」「late scroll split fix」「item window …」 | フックは [C]（5.2、5.3）。RAM $203E-$2043、$33C5-$33C6、$2C30 などは [A] → 3C-2 | **済み（13 章）**：RAM は実行のデータの流れで [C]、2 つの部分を入れて 3 つの働きを有効。「分割へ戻す」は日本版の行に自分のシグネチャ（JSR `20 AE 53`、R2-5） |
| 3C-8 | `engine`、`common`、`panel` | smooth motion、enemy bars、働き「late frame fix」 | フックと flags/pose/X 下位/作成のリストは [C]（5.1、6.2）。状態・X 上位・Y・パネル・歩く者は [A] → 3C-2。`YS_WALKERS`・`RING` は [U] | `RING` が [U] の間は smooth motion を有効にしない |
| 3C-9 | `reward` | reward popups | PC とシグネチャ、GOLD $2C40-$2C41、EXP $2ABB-$2ABD は [C]（5.7） | 撃破の行は JSR の上位バイトも違う：日本版の行に自分の 12 バイトのシグネチャを持たせる（skip を広げない） |

各段でやること：
- `profile_jp.c` にその部分を入れる（[C] の値だけ。コメントに 03 の節と、3C-2 で確かめたものはその記録を書く）。
- `CMakeLists.txt` の `FEATURES_OFF`・`BEHAVIOURS_OFF` から有効になった行を消し、`05_jp_disabled_features.md` の 2・3 章を替える
  （B8-3 の 4 つの画像の直しは、日本版でも同じ欠陥が出るかを確かめてから）。
- 機能の試験は日本版の実行で得た値で作る（北米版の期待値を使わない）。試験の名前は `_ysjp`。
- 機能が要る部分のどれかが [U] なら、その機能は無効のまま、理由をログ（今の仕組み）と 05 の表に残す。

### 3D へ回すもの

`equip`（装備の絵。`tools/equip` が日本版を拒む今の状態を変える）、`intro`・`intro_skip`（$4C59 の画面の意味 [U]、BIOS 必須なので
もともと優先度が低い）、`launcher_sfx`、`menu_font`（日本版のフォントの扱い。System Card 由来のものをソースに入れない）、
Geargrafx との比較、日本版のセッション試験。

## 4. Windows の実機での確認（3C の分。段ごとに足す）

3C-1 から段ごとに、04 の 17.8 と同じ形で手順と期待する結果を書き足す。実行は後日の実機でまとめて [W]。

| # | 段 | 実行するもの | 期待する結果 |
|---|---|---|---|
| W3C-1a | 3C-1 | `.\build.ps1`（日本版のディスクと BIOS を `roms\jp\`・`roms\bios\` に置いて構成） | 構成で `-- Edition jp: YsIandII_JP with the generated C (ys_jp_recomp)`。`games\ys_jp\generated\c` に `rc_table.c` と `rc_part00.c`〜`rc_part23.c`。警告なし |
| W3C-1b | 3C-1 | `ctest --test-dir build -C Release -L jp --output-on-failure` | 16 本すべて合格（`recomp_disc_ysjp`・`recomp_lockstep_ysjp` を含む） |
| W3C-1c | 3C-1 | `ctest --test-dir build -C Release -N -L usa` | 82 本（3C-1 の前と同じ） |
| W3C-1d | 3C-1 | `.\build\Release\ys_trace_jp.exe --frame --interp-log x.txt --input tests\input\ys_jp_boot.txt --bios roms\bios\syscard3.pce "roms\jp\Ys I & II (Japan).cue" 6000 x.ppm` | `recompiled code: 1714423 function entries`（macOS と同じ数）。`x.txt` にバンク `$80` 以上がない（`F8:0286-028D` の 1 行だけは北米版と同じくある） |
| W3C-2a | 3C-2 | `ctest --test-dir build -C Release -R "^ram_" --output-on-failure` | 2 本とも合格。`build\ram_match\ram_match.md` の 8.6・8.7 の表が macOS と同じ（対 4174 組、[C] 35 バイト、帯 5 行） |
| W3C-2b | 3C-2 | `.\build\Release\ys_trace_jp.exe --help` | 最後に `--ram-access FILE` の説明 |
| W3C-3a | 3C-3 | `.\build\Release\ys_trace_jp.exe --help` | `--instant-dialog`・`--dialog-log`・`--ram-access FILE` の説明 |
| W3C-3b | 3C-3 | `.\build\Release\ys_trace_jp.exe --frame --dialog-log --input tests\input\ys_jp_boot.txt --bios roms\bios\syscard3.pce "roms\jp\Ys I & II (Japan).cue" 6000 x.ppm` | `dialog: 0 slow stretches, 0 frames; per-letter waits: 0; zeroed speeds: 0 (option off)`（profile に `dialog` がないので、何も認めない） |
| W3C-3c | 3C-3 | `ctest --test-dir build -C Release -R "^dialog_ys$" --output-on-failure` | 合格（北米版の `--dialog-log` の出力は、共通のファイルへ移した後も同じ） |
| W3C-4a | 3C-4 | `.\build\Release\ys_trace_jp.exe --frame --music-log --input tests\input\ys_jp_boot.txt --bios roms\bios\syscard3.pce "roms\jp\Ys I & II (Japan).cue" 6000 x.ppm` | `music: 0 song plays, 0 with a CD fade on and a track playing` と `music: old CD track silenced: 0:`（profile に `music` がないので、何も認めない） |
| W3C-4b | 3C-4 | `ctest --test-dir build -C Release -R "^app_cd_menu_music" --output-on-failure` | 2 本（北米版と `_ysjp`）とも合格。`CD music with the menu (looping): same as played without stopping` |
| W3C-4c | 3C-4 | `.\build\Release\YsIandII_JP.exe --features` | `profile jp: feature 'CD track switch fix' disabled (music UNKNOWN)` の行（`menu music` の行はない）。`11 of 12`（3C-5 の後は W3C-5c） |
| W3C-5a | 3C-5 | `ctest --test-dir build -C Release -R "^fade_log_ysjp$" --output-on-failure` | 合格。`caller writes: 17776 in $3C00-$3FFE, 0 odd`、`bg $3C00 x16 (145), spr $3E00 x16 (145)`、`VCE equal to RAM: 74240 of 74240 (8642 not black)`、`fade steps: [63, 665, 4457]` |
| W3C-5b | 3C-5 | `.\build\Release\ys_trace.exe --frame --fade-log --input tests\input\ys_game.txt --bios "roms\[BIOS] TurboGrafx CD System Card (USA) (v2.0).pce" "roms\Ys Book I & II (USA).cue" 6000 x.ppm` | 北米版も同じ形：`caller writes 20592 in $3C00-$3FFE, 20592 inside $3C00-$3FFF, 0 odd`、`bg $3C00 x16 blocks (217)`、`111104 of 111104 colors (12581 not black)`、`frames with a fade step 112 (first 554, last 4459)` |
| W3C-5c | 3C-5 | `.\build\Release\YsIandII_JP.exe --features` | `smooth fades` の行がない。`10 of 12` |
| W3C-7a | 3C-7 | `ctest --test-dir build -C Release -R "^(scroll\|windows)_log_ysjp$" --output-on-failure` | 2 本とも合格。`map: 1770 calls, BXR as predicted 1770, BYR as predicted 1770`、`wrap: 1572 calls …`、`CR: 3574 changes, 3574 equal to RAM`、`windows: 3 opened, 2 closed, 289 frames checked, 0 not matching`、`drawn: 3, inside 3`、`layout switch: single scroll Ys I 1, back to the split Ys I 1` |
| W3C-7b | 3C-7 | `.\build\Release\ys_trace.exe --frame --scroll-flow --windows-flow --input tests\input\ys_game.txt "roms\Ys Book I & II (USA).cue" 6000 x.ppm` | 北米版も同じ形：map 1770・wrap 1570（予測どおり）・flag 231・CR 3642 すべて一致、窓 3 開き 2 閉じ 287 フレーム不一致 0、描いた 3 枚すべて窓の中、切り替え 1・1 |
| W3C-7c | 3C-7 | `ctest --test-dir build -C Release -R "^profile_ysjp$\|^app_features_ysjp$" --output-on-failure` | 合格。`scroll present`・`windows present`。働きの行は `options menu closed during the opening`・`late frame fix`・`border and panel follow the map fade` の 3 つだけ、`10 of 12` |
| W3C-8a | 3C-8a | `ctest --test-dir build -C Release -R "^screen_log_ysjp$\|^profile_ysjp$\|^app_features_ysjp$" --output-on-failure` | 3 本とも合格。`programs: 04@362 28@3056 08@4003`、`game: 1998 frames, 1781 with the shape, 217 black, 0 without it`、`screen present`。働きの行は `options menu closed during the opening`（intro_skip）・`late frame fix`（engine）・`Ys II framed screen`（screen.game2_program）の 3 つ、`crop` は `panel UNKNOWN`、`10 of 12` |
| W3C-8b | 3C-8a | `.\build\Release\ys_trace.exe --frame --screen-log --input games\ys\sessions\session_20261017_161018.txt --bios "roms\[BIOS] TurboGrafx CD System Card (USA) (v2.0).pce" "roms\Ys Book I & II (USA).cue" 9564 x.ppm` | 北米版：`game program: 4573 frames, 4354 with that border shape …, 219 black, 0 without it`、`load program: 1461 frames, 1316 …, 141 black, 4 without it (1st: 4165, last: 4168)`、`no border: 3530 frames, 896 black, 0 with a border shape`（`windows_ys1` の期待と同じ数） |

## 5. 危険と扱い

| 危険 | 扱い |
|---|---|
| 再コンパイラが System Card 3.0 の起動（`boot` の $2B26 の呼び出し）や日本版の far call の形で困る | PCERecomp を変えずに止めて報告 |
| 推定の規則が日本版で誤ったコードを生む | ロックステップで見つかる。規則を外して記録する |
| 3C-2 の照合で一致しない番地が多い | その番地を使う部分を 3C で入れず、[U] として 3D 以降へ |
| 負荷による `app_prep_ys` の失敗（B8-1） | 既知の失敗として分けて報告。期待値は緩めない |
| 生成 C の容量と時間（同時 4 本、最大 2.7 GB） | バックグラウンドで。北米版と日本版を同時に生成しない |

## 6. 未解決（3C の前から）

| ID | 内容 | 段 |
|---|---|---|
| B8-1 | `app_prep_ys`（04 の 17.9・17.10）。2026-12-20 も負荷 5.72（9.1）、6.36（10.1）で測っていない | 負荷が 2 を下回るとき、または Windows の実機 |
| R2-2 | RAM の帯の境界と例外。**始まりは [C]（北米版 $2ABF から −1）、$3008-$300D は例外ではない [C]、終わり（$367A-$3BFF のどこか）は [U]**（8.7） | 3C-2（記録が来たら終わりを） |
| R2-4 | 画面の幾何、`fix_window`、プログラムの順序など | 3C-6〜3C-8、3D |
| R2-5 | 撃破と「分割へ戻す」の日本版の行のシグネチャ | 3C-7、3C-9 |
| R2-6 | $01・$52 の far call | 3C-1 |
| U：`YS_WALKERS`、`RING`、画面の幾何、$4C59 の意味 | 実行して確かめる | 3C-8、3D |

## 7. 3C-1 の結果（2026-12-06、macOS arm64）

### 7.1 変更

| ファイル | 内容 |
|---|---|
| `games/ys_jp/disc.toml`（新） | 03 の 4 章の [C] の値だけで書いた日本版の地図。行ごとに日本版の根拠（番地・命令）をコメントに書いた |
| `games/ys_jp/coverage/boot_ys_jp.txt`（新） | 起動の台本 6000 フレームのカバレッジ（`pce_trace --coverage`、System Card 3.0）。北米版の `games/ys/coverage` と同じ形（番地の一覧と、BIOS の CRC32 `6D9A73EF`）。ROM のバイトは入らない |
| `cmake/ys_edition.cmake` | `ys_edition_recomp_other`（北米版以外で地図がある版：生成 C `ys_<id>_recomp`、`TRACE` を汎用 `pce_trace_main.c` ＋生成 C で、`recomp_disc<suffix>`・`recomp_lockstep<suffix>`）。プレイヤーのマクロは生成 C があれば `PCE_RECOMP` でリンクする。北米版の分は変えていない |
| `CMakeLists.txt` | 2 本を `recomp` のラベルへ。日本版の呼び出しのコメント |
| `tools/app/run_app_start_test.py`、`run_app_boot_test.py`、`run_bios_flow_test.py`、`tools/package/run_package_test.py`、`run_package_test_macos.py` | 日本版で期待する行を `Interpreter only` から `Running the recompiled code` へ（ディスクがあれば生成 C で作るようになったため。ディスクがない構成ではこれらの試験は 77）。北米版の期待は同じ |
| `tools/app/run_session_edition_test.py`、`run_disc_test.py` | 「ゲームが動かなかった」の判定に `Running the recompiled code` の行も加えた（判定を強めた） |
| `CLAUDE.md` | 日本版の生成 C と試験の説明 |

PCERecomp は変えていない（`pce_trace_executable` と `pce_trace_main.c` を使うだけ）。

### 7.2 地図の確かめ（[C]：コマンドの結果）

| 項目 | 日本版 | 北米版（同じ機械で） |
|---|---|---|
| 読み込み | 46（boot 1、resident 1、program 10、area 34） | 46（同じ内訳） |
| 入口 | 29968 | 41078 |
| 見つけた命令 | 193061 | 220294 |
| `--check`（カバレッジ） | 1 セッション、10282 命令。解析の外 0、地図の外 0、`RESULT: OK` | 55 セッション、56631 命令。解析の外 10、地図の外 2（既知の上限） |
| 書き換えられるコード | 見た 4、見つけた 246、見つからない 0 | 見た 160、見つけた 291、見つからない 98 |

- 推定の規則（`script`・`loose_pointers`・`routine_records`）は、起動の台本の範囲では働いた（解析の外 0）[C]。ゲームの範囲で
  働くかは、3C-2 のプレイの記録で確かめる。
- R2-6（$01・$52 の far call $4A1A 系）：起動の台本では解析の外 0 なので、**まだ載せない**。プレイの記録で解析の外が出たら決める。
- 命令の数の差（約 27000）：多いのはプログラム $08 のバンク 83（北米版 7208、日本版 550）と 84（北米版 8190、日本版なし）、
  エリア $18・$3E・$56。北米版の 55 セッションのカバレッジでは、実バンク $83 の実行はウィンドウ 5 だけ、$84 は 0 回 [C]。
  なので、この差は北米版で実行されない場所の推定の違いと見ている [A]。日本版の地図の誤りの印ではないが、3C-2 の記録で
  `--interp-log` にゲームのバンクが出ないことを確かめる。

### 7.3 生成 C が働いていること（[C]）

`ys_trace_jp --frame --interp-log ... --input tests/input/ys_jp_boot.txt --bios syscard3.pce <JP cue> 6000`：
関数の入口 1714423、インタプリタ 118043580 命令。インタプリタに落ちたのはバンク `00`〜`03`（System Card の待ちのループ）と
`F8:0286-028D`（584 命令）だけで、ゲームのバンク（`$80` 以上）はない。北米版（`ys_trace`、`ys_game.txt` 6000 フレーム）も同じ形
（バンク `00`〜`03` と `F8:0286-028D`、関数の入口 1828775、インタプリタ 116758167）。

### 7.4 試験の定義（17.5 と同じ方法、[C]）

HEAD（`9c76c62`）と作業ツリーを別のフォルダに置いて構成だけし、`ctest --show-only=json-v1` のコマンドと属性を、フォルダの
パスを揃えて名前ごとに比べた。

| 構成 | 前 → 後 | 消えた | 定義の変わった試験 | 北米版（`usa`） |
|---|---|---|---|---|
| 両方あり | 117 → 119（`recomp_disc_ysjp`・`recomp_lockstep_ysjp`） | 0 | 0 | 82、変化 0、順番も同じ |
| 両方なし | 49 → 50（`recomp_disc_ysjp`、77 で skip） | 0 | 0 | 14、変化 0 |

ラベル（両方あり）：`quick` 33、`console` 21、`recomp` 51、`history` 10、`package` 4、`usa` 82、`jp` 16。

### 7.5 試験の結果（macOS）

- `-L jp`：16 本すべて合格（`recomp_disc_ysjp` 約 60〜80 秒、`recomp_lockstep_ysjp` 約 30〜45 秒）。
- quick：33 本すべて合格。`check_layers.py`：OK。
- `--test-all`：下の 7.6。

### 7.6 全体の試験（`scripts/build.sh --test-all`、負荷 12〜15 の中で）

109 本のうち合格 107、skip 1（`perf_ys`、前と同じ）、失敗 1（`app_prep_ys`、2 回とも）。`app_prep_ys` の失敗は B8-1 と同じ形
[C]：窓で準備されたフレームが少なく（3669〜3732。自分のスレッドは 3839〜3842）、差の出たフレームは「片方でしか準備されなかった
フレーム」のすぐ後にある（例：3172〜3175 の後の 3179、1427 の後の 1428〜1432）。3C-1 は北米版のランタイムも試験の定義も
変えていない（7.4）ので、3C-1 が原因ではない [C]。B8-1 は開いたまま（負荷が 2 を下回るとき、または Windows の実機で）。

### 7.7 3C-1 の終わり

- 終了の条件：日本版の地図・生成 C・ロックステップが macOS で動く [C]。北米版の試験の本数・名前・定義は同じ [C]。
- Windows：4 章の W3C-1a〜d [W]。
- 次は 3C-2（RAM の確かめと、プレイの記録の手順）。

## 8. 3C-2 の結果（2026-12-18、macOS arm64）

### 8.1 決めたこと（2026-12-18、ユーザーの回答。すべて推奨案）

| # | 問い | 決定 |
|---|---|---|
| Q5 | 番地の取り方 | **命令を解読する**。各命令の前（`pce->on_instruction`。インタプリタでも生成 C でも呼ばれる）に、命令の種類とレジスタから読み書きする番地を計算する。命令の表は PCERecomp の `opcodes.py` から生成し（`tools/trace/gen_ram_opcodes.py` → `ys_ram_opcodes.h`）、Git に置く。PCERecomp は読むだけで変えない |
| Q6 | 置き場所 | **profile を読まない新しいファイル** `tools/trace/ys_ram_watch.c` を、北米版の `pce_trace`・`ys_trace` と日本版の `ys_trace_jp` の両方に入れる。`ys_trace_jp` は汎用の `pce_trace_main.c` の代わりに Ys 側の `tools/trace/ys_trace_jp.c`（このオプションだけ）を使う。試験の定義（コマンド）は変えない |
| Q7 | [C] にする条件 | **全部が対応する**。北米版でその番地を命令の中に書いている命令がすべて日本版の命令と対になり、その相手がすべて候補の番地を書いていて、逆向き（日本版で候補を書く命令がすべて、北米版でその番地を書く命令と対）も成り立つときだけ [C]。1 つでも欠ければ [U] |
| Q8 | プレイの記録 | **Git で管理する**。`games/ys_jp/sessions/`（北米版の `games/ys/sessions` と同じ扱い。ボタンの操作とセーブだけで、ROM のバイトは入らない） |

### 8.2 作ったもの

| ファイル | 内容 |
|---|---|
| `tools/trace/ys_ram_watch.c`・`.h`（新） | `--ram-access FILE`：作業 RAM（物理バンク $F8-$FB。PCERecomp の `pce_bus_read`/`pce_bus_write` で 1 つの 8 KB）を読み書きした命令ごとに、コードのバイト（32 バイト）と、RAM の 1 バイトごとの読み・書きの回数を書く。数えるもの：命令の operand が指すデータ（すべての番地の形）、(zp)・(zp,X)・(zp),Y と JMP (abs)・JMP (abs,X) のポインタの 2 バイト、SET（T フラグ）の後の ORA/AND/EOR/ADC が使うゼロページの X 番地、ブロック転送の全バイト。数えないもの：スタック（PHA、JSR、RTS、割り込み）、C の BIOS（疑似命令は解読しない）。同じ bank:pc でもバイトが変わったら（ディスクから読み込まれたコード）別の命令として数える（`pce->ram_gen` で変化を見る） |
| `tools/trace/gen_ram_opcodes.py`・`ys_ram_opcodes.h`（新） | 命令の表（番地の形、読み・書き、長さ、T フラグで変わるか）。`--check` で `opcodes.py` との一致を確かめる |
| `tools/trace/ys_trace_jp.c`（新） | 日本版のトレースの main（`--ram-access` だけ） |
| `tools/trace/ys_trace_ext.c` | 北米版のトレースに `--ram-access` を足した（ほかのオプションは変えていない。オプションを指定しなければ何もしない） |
| `tools/trace/ram_match.py`（新） | 照合のスクリプト（8.3）。`--out` で Markdown の表 |
| `tools/trace/run_ram_match_test.py`（新） | 試験 `ram_match_ysjp` の実行（両方の版を動かして照合） |
| `games/ys_jp/ram_check.txt`（新） | 確かめる番地の一覧（03 の 6.2、5.5、5.8）と、03 の 5 章のフックの対（方法の確かめに使う） |
| `CMakeLists.txt`、`cmake/ys_edition.cmake` | 上のファイルをトレースに入れた。試験 `ram_opcodes_table`（quick、ROM 不要）と `ram_match_ysjp`（console、ラベル `jp`。北米版と日本版のディスクと BIOS がなければ 77） |

### 8.3 照合の方法（`ram_match.py`）

1. **命令の対**：記録した命令ごとに、コードのバイトから命令を最大 8 個解読し、「骨組み」を作る（命令の種類・即値・ゼロページ・分岐の
   距離はそのまま、16 ビットの operand（番地、JSR/JMP の先、ブロック転送）は伏せる。JMP・BRA・RTS・RTI・BRK の後ろは別のコードなので止める）。
   - 1 段目：同じ物理バンクで、骨組みが両方の版にちょうど 1 つずつあれば対。
   - 2 段目：残りを、即値も伏せて同じように（即値が RAM の番地のこともある：`LDA #$BF / STA $10 / LDA #$2A / STA $11`）。
   - 3 段目：まだ残る短いコードを、近くの対（前後 128 バイト以内）を目印に、同じ距離の所で探す。範囲内の目印がすべて同じ場所を
     指し、そこにまだ対のない、同じ骨組み（2 段目）の命令が 1 つだけあるときだけ対。
   - 同じコードが 2 か所以上ある場合は対にしない。**番地の順に対にする案は誤りだった** [C]：バンク $80 で `STZ $2EE9…` と
     `STZ $2F12…` の 4 つの写しの並びが日米で違い、北米版の $2F12 が日本版の $2EE8 と組になった（差 −42）。このため、
     「1 つの北米版の番地に 2 つの差が出る」ことを方法の失敗として数える守りを足した。
2. **番地**：Q7 の条件。「命令に書いてある番地」で比べる（abs、abs,X、abs,Y、TST、ゼロページは $20xx、JMP のポインタ）。
   インデックスやポインタで決まる実際の番地では比べない（03 の 6.2 の番地は命令に書いてある先頭の番地のため）。
3. **方法の確かめ**（失敗なら終了コード 1）：両方で動いた 03 の 5 章のフックの対が、ほかの命令と対になっていない。03 で [C] の番地が、
   別の番地を使う命令と対になっていない。1 つの番地に 2 つの差がない。「対がない」「動いていない」は、確かめられなかったとして扱い、
   失敗にはしない。
4. **わざと壊すと失敗する**ことを確かめた [C]：GOLD の候補を北米版と同じ $2C41 にすると「別の番地を使う命令と対」で 2 件の失敗。
   `ys_ram_opcodes.h` の STA を読みに変えると `ram_opcodes_table` が失敗。

### 8.4 記録した実行

| 版 | 実行 | 結果 |
|---|---|---|
| 北米版 | `ys_trace --frame --input tests/input/ys_game.txt --ram-access … --bios <System Card 2.0> <USA cue> 9000`（港まで） | RAM を使った命令 5928、（命令, バイト, 読み書き）67074 組、1 億 1381 万回。約 16 秒 |
| 日本版 | `ys_trace_jp --frame --input tests/input/ys_jp_boot.txt --ram-access … --bios syscard3.pce <JP cue> 6000`（船の場面まで） | 命令 6025、67416 組、7456 万回。約 12 秒 |

生の出力と表は `local_analysis/p3c2/`（Git 管理外）。試験は同じものを `build/ram_match/` に作る。対は 4174 組。

### 8.5 03 の 5 章のフックの対

| バンク | 北米版 | 日本版 | フック | 結果 |
|---|---|---|---|---|
| $80 | $4DAC | $4DA9 | `ys_engine` キャラクター（`LDA $2F38,X`） | 対 [C] |
| $80 | $4AA3 | $4AA0 | `ys_engine` VBlank（`BBR1 $80`） | 対 [C] |
| $80 | $4B1B | $4B18 | `ys_engine` フレーム待ちの終わり（`LDA $2241`） | 対なし（1 つに決まらない。確かめられず） |
| $82 | $7097 ほか 4 つ | $70B1 ほか | `ys_reward` GOLD・EXP（Ys I、Ys II） | 起動の台本では動かない |

ほかの命令と対になったフックはない。

### 8.6 番地の結果（03 の 6.2、5.5、5.8）

**[C] になったもの（35 バイト。試験 `ram_match_ysjp` の `--expect-c` で固定）**：

| 北米版 | 日本版 | 03 | 用途 |
|---|---|---|---|
| $2F78 | $2F77 | C | アクターの X 下位 |
| $2C41-$2C42 | $2C40-$2C41 | C | GOLD |
| $2EBF | $2EBE | C | イントロの有効なボタン |
| $2E4A | $2E49 | C | 作成の数 |
| $2E74 | $2E73 | C | 作成のリスト |
| $2EB6 | $2EB5 | A→**C** | アクターの状態 |
| $2FB8 | $2FB7 | A→**C** | アクターの X 上位 |
| $2FF8 | $2FF7 | A→**C** | アクターの Y 下位 |
| $3038 | $3037 | A→**C** | アクターの Y 上位 |
| $2C2F、$2C30 | $2C2E、$2C2F | A→**C** | スクロールとカメラ |
| $2C33-$2C36 | $2C32-$2C35 | A→**C** | スクロールとカメラ |
| $2C3B、$2C3C | $2C3A、$2C3B | A→**C** | スクロールとカメラ |
| $2C49 | $2C48 | A→**C** | パネル |
| $2C52 | $2C51 | A→**C** | スプライトの表 |
| $2C55-$2C57 | $2C54-$2C56 | A→**C** | スプライトの表 |
| $2C71-$2C73 | $2C70-$2C72 | A→**C** | 装備スロット |
| $203F、$2043 | $203F、$2043 | A→**C** | ウィンドウ |
| $33C6-$33C7 | $33C5-$33C6 | A→**C** | ウィンドウの文字 |
| $2736 | $2736 | A→**C** | 歩く者→アクター |
| $2ADF | $2ADE | A→**C** | 歩く者の表 |
| $2B3F | $2B3E | A→**C** | 歩く者の表 |
| $2BCF | $2BCE | A→**C** | 歩く者の表 |
| $203A | $203A | A→**C** | イントロのロック |

**[U] のまま（起動の台本では決まらない）**：理由はすべて「対がない」（同じ形の短いコードが何か所もあり 1 つに決まらない）か
「動いていない」。**別の番地と対になったもの（候補が誤りの印）は 1 つもない** [C]。

| 北米版 | 日本版の候補 | 03 | 用途 | 理由 |
|---|---|---|---|---|
| $2F38 | $2F37 | C | アクターの flags | `80:532B`/`80:5328` が対なし（5 章のシグネチャでは [C] のまま） |
| $2EF8 | $2EF7 | C | アクターの pose | 対なし 4 つ（同上） |
| $2ABB-$2ABD | 同じ | C | EXP | `82:70CC` ほかが対なし（同上） |
| $27F6 | 同じ | C | 文字送りの速度 | 対なし多数（同上） |
| $2826 | 同じ | C | タスクの値 | 対なし多数（同上） |
| $2215、$2216 | 同じ | C | 作成するリストの番号 | 対なし（同上） |
| $2C31 | $2C30 | A | スクロール | `80:4AF5`（インデックスで 500 バイト以上を読む命令）が対なし |
| $2C37-$2C3A | $2C36-$2C39 | A | スクロールとカメラ | 対なし |
| $2C48、$2C4A-$2C4C | $2C47、$2C49-$2C4B | A | パネル | 対なし |
| $203E、$2040-$2042 | 同じ | A | ウィンドウ | 対なし |
| $2B9F | $2B9E | A | 歩く者の表 | 対なし |
| $3C00 | 同じ | A | 表示中の色 | 対なし |
| $2024 | 同じ | A | イントロのフラグ | 対なし |
| $221F、$2220、$2223 | 同じ | A | フェード | 対なし |

- 03 で [C] だった番地（シグネチャによる）は、[U] と出ても [C] のまま扱う（Q7 の方法で「確かめられなかった」だけで、反する結果はない）。

### 8.7 帯（03 の 6.1、R2-2）

対になった命令の「日本版の番地 − 北米版の番地」（命令に書いてある番地）：

| 北米版 | 差 | 見た番地の数 | コードのバンク |
|---|---|---|---|
| $2000-$2ABD | +0 | 379 | $00-$03（System Card）、$80-$83・$86（ゲーム）、$F8 |
| $2ABF-$2FF8 | **−1** | 139 | $80-$83、$86 |
| $3008-$300D | +0 | 6 | **$F8 だけ**（作業 RAM の $2C54 付近で動くコード） |
| $3038-$3679 | **−1** | 81 | $80-$83、$86 |
| $3C00-$3F83 | +0 | 4 | $81 |

- **帯の始まりは [C]**：北米版の $2ABD は +0（`83:A114`）、$2ABF は −1（`83:A315`、日本版 $2ABE）を、どちらも見ている。北米版の
  $2ABE にあたるバイトが日本版にない（03 の「日本版はこの帯の前のほうで 1 バイト少ない」と同じ）。
- **帯の終わりは [U]**：最後に見た −1 は北米版 $3679（→$3678）、次に見た +0 は $3C00。その間（$367A-$3BFF）は起動の台本では
  使われない。
- **$3008-$300D の +0 は例外ではない** [C]：使うのは作業 RAM の $2C54-$2C78 で動くコード（`LDA $3008 / CLC / ADC $FFF5 / TAM #$04`
  など。日米で同じバイト）で、起動の途中で一時的に RAM に置かれるもの。ゲームのコード（$80-$87）が使う番地ではすべて −1。
  ゲームのコードでの $2FF9-$3037 は、$2FF8 と $3038 の配列の中なので −1 と見てよいが、その中の番地を書いた命令は見ていない [A]。
- 帯の中の、見ていない番地は [A] のまま（−1 の帯の中にあるというだけでは [C] にしない。Q7）。

### 8.8 プレイの記録の手順（ユーザーが `YsIandII_JP` で録る）

起動の台本（船の場面まで）では、8.6 の [U] の多くと、Ys II・ロード画面のコードが動かない。次の場面の記録が要る。

**準備（1 回だけ）**

1. `scripts/build.sh --package --edition jp` を動かし、`dist/YsIandII_JP/YsIandII_JP.app` を開く（初回は BIOS とディスクの
   フォルダを聞かれる）。
2. 一度閉じて、`~/Library/Application Support/YsIandII_JP/YsIandII_JP.ini` の `record_sessions=0` を `record_sessions=1` にする。
   以後、遊ぶたびに `~/Library/Application Support/YsIandII_JP/sessions/` に記録（`.txt`。セーブから始めたら `.brm` も）ができる。
3. `dialog`（文字の一括表示）など日本版で無効な機能は、灰色で選べない。そのままでよい。

**録る場面（1 つの記録は 5〜15 分。場面ごとに分ける。大事な瞬間に F12 を押すと、その場面の印が記録に残る）**

- 記録は `record_sessions=1` なら遊ぶだけで自動にできる（F12 は録画の開始ではない）。F12 の印はなくてもよい（照合には使わない。
  場面を探す手がかりだけ）。
- macOS の Mac のキーボードでは、F12 はふつう音量のキーで、ゲームに届かない。**fn を押しながら F12**（2026-12-20、ユーザーの報告：
  F12 で印が付かなかった。2026-12-18 の記録 `session_20261218_161957.txt` は 18000 フレーム録れていて、`# marks (F12):` が空）。

| # | 場面 | すること | 確かめる番地（8.6 の [U]） |
|---|---|---|---|
| S1 | Ys I の始め：町 | 新しいゲームで始め、町を歩き、人と何人か話す（文字送り）。店でアイテムのウィンドウを開く。セーブする | 文字（$27F6、$2826）、ウィンドウ（$203E-$2042）、パネル |
| S2 | Ys I：最初の戦闘 | 町の外で敵を何匹か倒す（GOLD と EXP が増える場面で F12）。レベルが上がるまで | GOLD・EXP（$2ABB-$2ABD）、撃破、アクター（$2F38、$2EF8）、スクロール |
| S3 | Ys I：ダンジョン | 最初のダンジョン（神殿か鉱山）に入り、中を歩いて戦う。鉱山なら暗い所の明かり | スクロールとカメラ（$2C31、$2C37-$2C3A）、色（$3C00）、フェード |
| S4 | ロード画面 | タイトルから「つづきから」でセーブを読み込む | プログラム $01（ロードメニュー） |
| S5 | Ys II の始め | Ys II の始め（Ys I のクリア後。手元にその近くのセーブがあれば、それから）で、歩き、話し、戦う | Ys II のコード（プログラム $30）、Ys II の GOLD・EXP |
| S6 | GAME OVER（3C-4） | 敵に倒されて GAME OVER の画面まで（曲が流れている所で倒される）。その後タイトルへ戻る | 曲を流すルーチン $80:425D（`--music-log`：CD のフェードの途中の曲替え。10 章） |

録った記録は、**ファイル名を変えずに** `games/ys_jp/sessions/` へ写す（`.brm` があれば一緒に）。Git に入れるのはユーザー
（コミットのとき）。北米版との照合には、同じ場面の北米版の記録（`games/ys/sessions` の 55 本）を使う。

### 8.9 3C-2 の終わり

- 終了の条件：`--ram-access` と照合が macOS で動く [C]。起動の台本で 35 バイトが [C]、帯の始まりが [C]、反する結果 0 [C]。
  プレイの記録の手順を渡した（8.8）。
- 試験：`ram_opcodes_table`（quick）、`ram_match_ysjp`（console、`jp`）を足した。
- 試験の定義（7.4 と同じ方法。HEAD `d8e083a` を別のフォルダで構成し、`CTestTestfile.cmake` の `add_test` と属性を、パスと CMake の
  行番号（`_BACKTRACE_TRIPLES`）を揃えて比べた）[C]：足したのは上の 2 本だけ。消えた試験 0、コマンドか属性の変わった試験 0
  （北米版の試験を含む）。
- 試験の結果（macOS、負荷 3〜5）：`-L quick|jp` 43 本、`-L console` 22 本、`--test-all` 111 本、すべて合格。`--package` 4 本合格。
  `app_prep_ys` も今回は合格したが、負荷が 2 を下回る状態での 5 回ではないので、B8-1 は開いたまま。
- 次（3C-2 の続き、記録が来たら）：`ram_match.py` に複数の記録をまとめて読む機能を足し（今は 1 本ずつ）、北米版の同じ場面の
  記録と照合する。3C-1 のカバレッジとロックステップも、その記録で広げる。8.6 の [U] が残る番地の部分は入れない。
- 3C-3（最初の部分）は、記録を待たずに [C] の番地だけで入れられる部分から始めてよい（ユーザーの判断）。

## 9. 3C-3 の結果（2026-12-20、macOS arm64）：`dialog` は道具だけ、無効のまま

### 9.1 始める前

- B8-1：1 分の負荷の平均 5.72（5 分 6.28、15 分 7.38。8 コア。重かったもの：Jump Desktop、WindowServer）。2 を下回って
  いないので `app_prep_ys` を測っていない。B8-1 は開いたまま（04 の 17.10 に追記）。
- `games/ys_jp/sessions/` はまだない（8.8 の記録は来ていない）。8.6 の [U] の確かめ、帯の終わり、カバレッジとロックステップを
  広げる作業は、記録が来るまで進められない。

### 9.2 決めたこと（2026-12-20、ユーザーの回答。すべて推奨案）

| # | 問い | 決定 |
|---|---|---|
| Q9 | 3C-3 の範囲 | **`dialog` だけ**（`music` は 3C-4） |
| Q10 | 自動の確かめ方 | **`ys_trace_jp` に `--instant-dialog`・`--dialog-log` を足す**（北米版と同じ出力）。試験 `dialog_ysjp` は北米版の `run_dialog_test.py` で、記録のまま → 1 文字ずつ待つ、`# dialog 0 1` → 待ちなし・ロックステップ一致、`YsIandII_JP` がセッションに `# dialog` を書く |
| Q11 | 起動の台本で遅い文字が出ないとき | **無効のまま待つ**。道具と試験の形は作るが、`profile_jp.c` に `dialog` を入れず、`FEATURES_OFF` に残す。記録 S1（町で話す）が来たら、その記録で `dialog_ysjp` を作って有効にする |

### 9.3 値（03 の 5.6）とディスクの上での確かめ

- 03 の 5.6 の値：シグネチャ 26 バイトは北米版と同じバイト、`SPEED` $27F6（シグネチャの中）、速度の試験の PC $5894（$01・$52）、
  $5BCD（$08）、$5BD2（$30）、待ち $58A1、$5BDA、$5BDF、ウィンドウ 2 のバンク $80（03 の 4 章：プログラムは `2:80:0800`）。
- ディスクの上での確かめ [C]（2026-12-20、`local_analysis/` に残さない一度きりの読み取り）：データのトラック（Track 02、MODE1/2352）
  で 26 バイトを探すと 8 か所。セクタの中の位置は $08A（4 か所）、$3C3（2 か所）、$3C8（2 か所）。プログラムは $4800 から
  読み込まれる（セクタ 0 = $4800）ので、`sig_test` の 10 を足した試験の PC は、セクタ 2 の $094 → **$5894**、$3CD → **$5BCD**、
  $3D2 → **$5BD2**。03 の 3 つの PC と一致する。
- 起動の台本では動かない [C]：上の値を一時的に `profile_jp.c` に入れて `ys_trace_jp --frame --dialog-log --input
  tests/input/ys_jp_boot.txt --bios syscard3.pce <JP cue> 6000` を動かすと、`dialog: 0 slow stretches, 0 frames; per-letter
  waits: 0; zeroed speeds: 0 (option off)`。船の場面までに、速度が 0 でない文字の表示はない。このため Q11 のとおり値は
  `profile_jp.c` から外した（コミットには入れない。値はこの節と 03 の 5.6 にある）。

### 9.4 作ったもの

| ファイル | 内容 |
|---|---|
| `tools/trace/ys_dialog_log.c`・`.h`（新） | `--instant-dialog`・`--dialog-log` を `ys_trace_ext.c` から移した（出力は同じ）。`g_ys_profile.dialog` が NULL なら何も認めない。`engine` の部分がない profile では、比べるバイト（`limit $92=`）を行に書かない |
| `tools/trace/ys_trace_ext.c` | 上へ移した分を消し、共通のファイルを呼ぶ（北米版のオプション・ヘルプ・出力は同じ） |
| `tools/trace/ys_trace_jp.c` | `--instant-dialog`・`--dialog-log` を足した（`TraceExt.input` でセッションの `# dialog` を読む） |
| `CMakeLists.txt`、`cmake/ys_edition.cmake` | 北米版の `pce_trace`・`ys_trace` と日本版の `ys_trace_jp` に `ys_dialog_log.c` を足した。`ys_trace_jp` には `runtime/app/ys_dialog.c` と版の profile（`ys_profile_jp`）もリンクする。試験の定義は変えていない |
| `tools/trace/run_dialog_test.py` | 省略できる `--name NAME`（最後の行の名前。既定 `dialog_ys`）と `--bram FILE`（記録がセーブから始まるとき）を足した。北米版の試験のコマンドは同じ |

### 9.5 試験の定義と結果（macOS）

- 試験の定義：`add_test` の行を変えていない（`git diff` に `add_test` なし）。本数は全体 121（`history` を除いて 111）、`usa` 82、
  `jp` 17 で、3C-2 と同じ [C]。
- 結果：`scripts/build.sh --test`（quick）34 本合格、警告なし。`scripts/build.sh --test-all`（負荷 6〜10 の中で）111 本、失敗 0、
  skip 1（`perf_ys`：基準 `build/perf_ref/hle` がない。前と同じ）。`dialog_ys` 合格（移した後も北米版の出力は同じ）。
  `app_prep_ys` も今回は合格したが、負荷が 2 を下回る状態での 5 回ではないので、B8-1 は開いたまま。

### 9.6 記録 S1 が来たら（3C-3 の残り）

1. `games/ys_jp/sessions/` の S1（町で話す。`# edition: jp`）で `ys_trace_jp --frame --dialog-log` を動かし、遅い文字の区間と
   1 文字ずつの待ちが出ることを確かめる（そのときに `profile_jp.c` に 9.3 の値を入れる）。
2. 試験 `dialog_ysjp`（`jp`、`TESTS_RECOMP`、ディスクと BIOS がなければ 77）：`run_dialog_test.py ys_trace_jp YsIandII_JP <JP cue>
   syscard3.pce <S1> <フレーム> <フォルダ> --name dialog_ysjp [--bram <S1 の .brm>]`。フレーム数は S1 で遅い文字が終わる所。
3. `FEATURES_OFF` から `"instant dialog=dialog"` を消し、`05_jp_disabled_features.md` の 2 章の行を「使える」にする
   （`app_features_ysjp` が一致を確かめる）。

## 10. 3C-4 の結果（2026-12-20、macOS arm64）：`music` は道具だけ、無効のまま

### 10.1 始める前

- B8-1：1 分の負荷の平均 6.36（5 分 7.04、15 分 7.65。8 コア）。2 を下回っていないので `app_prep_ys` を測っていない（04 の 17.10 に
  追記）。B8-1 は開いたまま。
- `games/ys_jp/sessions/` はまだない。ユーザーの日本版の記録は 1 本、プレイヤーの書き込み先にある
  （`~/Library/Application Support/YsIandII_JP/sessions/session_20261218_161957.txt`、`# edition: jp`、18000 フレーム、セーブ付き）。
  `games/ys_jp/sessions/` に写されていないので、試験には使わず、下の 10.4 の読み取りだけに使った。

### 10.2 見つけたこと：機能の名前が誤っていた [C]

- 3B-4 から、profile の `music` を読む機能を `menu music`（オプションメニューを開いている間、ゲームの音楽を鳴らし続ける）と
  書いていた。実際の `app/ys_music.c` は、ゲームが CD のフェードの途中で曲を替えるとき（ルーチン `PHX; PHA; CLA; JSR $E02D`
  の JSR、`cd_fade(0)`）、前の曲を次の音楽の命令まで消す（`CdAudio.pc_mute`。北米版の GAME OVER の雑音の直し、試験 `cd_pop_ys`）。
- メニューの間の CD の音楽（`main.c` の `menu_music_feed`）は profile を読まない。日本版でも働く。
- 決定（Q12〜Q14、2026-12-20、ユーザーの回答。すべて推奨案）：

| # | 問い | 決定 |
|---|---|---|
| Q12 | 名前と扱い | **名前を働きに合わせて変える**：`CD track switch fix`（`YS_FEATURE_CD_SWITCH_FIX`）。12 の機能のまま（`launcher sound effects` などと同じ、設定の項目のない機能）。05 を訂正 |
| Q13 | メニューの音楽を日本版で確かめるか | **確かめる**：`app_cd_menu_music_ysjp`（quick、`jp`）＝北米版の `app_cd_menu_music` を日本版のディスクで |
| Q14 | 起動の台本でフェード中の曲替えがないとき | **無効のまま待つ**（Q11 と同じ）。道具は作る。記録 S6（GAME OVER、8.8）を足す |

### 10.3 作ったもの

| ファイル | 内容 |
|---|---|
| `tools/trace/ys_music_log.c`・`.h`（新） | `--music-log`：曲を流すルーチン（profile の `pc`・`fade_pc`・`sig`、`mpr[2]` が `bank`）の回数、そのうち CD のフェードが働き曲が流れていた回数、前の曲を消したフレーム（`pc_mutes` の増えたフレーム、64 まで）。`music` が NULL なら何も認めない。`--lockstep` とは使えない。命令のフックを鎖でつなぎ、`ys_music_hook` を自分で呼ぶ（北米版で `engine_hooks` が付いているときは呼ばない：二重に数えない） |
| `tools/trace/ys_trace_jp.c` | `--music-log` を足した（`TraceExt.frame` を使う） |
| `tools/trace/ys_trace_ext.c` | `--music-log` を足した。ほかの出力（`--game-fixes` の `old CD track silenced:` の行など）は同じ |
| `runtime/app/ys_features.c`・`.h`、`CMakeLists.txt` | 機能の名前 `menu music` → `CD track switch fix`（`FEATURES_OFF` の行も）。日本版の試験 `app_cd_menu_music_ysjp` を足した |
| `cmake/ys_edition.cmake`、`CMakeLists.txt` | 3 つのトレースに `ys_music_log.c` を、`ys_trace_jp` に `runtime/app/ys_music.c` も足した |

### 10.4 値（03 の 5.4）と実行での確かめ

- 値：`bank` $80、`pc` $425D、`fade_pc` $4260、シグネチャ `DA 48 62 20 2D E0`（北米版と同じ 6 バイト、別の番地）。
- 起動のカバレッジ（`games/ys_jp/coverage/boot_ys_jp.txt`）に `2 80 025D`〜`0263` と `$80:005A` からの JSR がある [C]。
- 値を一時的に `profile_jp.c` に入れて（コミットには入れない）`ys_trace_jp --frame --music-log` を動かした [C]：

| 実行 | フレーム | 結果 |
|---|---|---|
| 起動の台本 `tests/input/ys_jp_boot.txt` | 6000 | `music: 2 song plays, 0 with a CD fade on and a track playing`、`old CD track silenced: 0:` |
| ユーザーの記録 `session_20261218_161957`（`--bram` 付き、読み取りだけ） | 18000 | 同じ（2 回、フェード中 0、消した 0） |

- シグネチャは実行の中で合っている（2 回認めた）[C]。フェードの途中の曲替えは、どちらの記録にもない [C]。直しが日本版で
  働くこと（と、日本版にも北米版と同じ雑音があること）は確かめられない [U] → Q14 のとおり `music` を `profile_jp.c` に入れない。
- 北米版で道具を確かめた [C]：`ys_trace --frame --game-fixes --music-log --volumes 100,100,100,100,100 --input
  games/ys/sessions/session_20261021_214858.txt --bram ….brm <USA cue> 62200` → `music: 9 song plays, 2 with a CD fade on and a
  track playing`、`music: old CD track silenced: 2: 59944 62076`（`cd_pop_ys` の期待値と同じフレーム）。既存の行
  `old CD track silenced: 2: 59944 62076` も出る。

### 10.5 試験の定義と結果（macOS）

- 足した試験：`app_cd_menu_music_ysjp`（quick、`jp`。ディスクがなければ 77）。ほかの `add_test` は変えていない。
- 本数：全体 122（`history` を除いて 112）、`usa` 82（変わらず）、`jp` 18 [C]。
- 結果：`scripts/build.sh --test`（quick）35 本合格、警告なし。`ctest -L jp` 18 本合格（`app_features_ysjp` の行は
  `profile jp: feature 'CD track switch fix' disabled (music UNKNOWN)`、`11 of 12`）。`scripts/build.sh --test-all`（負荷 5〜16 の中で）
  112 本、失敗 0、skip 1（`perf_ys`：基準 `build/perf_ref/hle` がない。前と同じ）。`app_prep_ys` も今回は合格したが、負荷が 2 を
  下回る状態での 5 回ではないので、B8-1 は開いたまま。

### 10.6 記録 S6 が来たら（3C-4 の残り）

1. `games/ys_jp/sessions/` の S6（GAME OVER、`# edition: jp`）で、値を入れた `ys_trace_jp --frame --music-log` を動かし、
   `with a CD fade on` が 1 以上、`old CD track silenced:` にフレームが出ることを確かめる。そのときに `profile_jp.c` に 10.4 の値を入れる。
2. 試験 `cd_pop_ysjp`（`jp`、`history` か `recomp`、ディスクと BIOS がなければ 77）：`ys_trace_jp --frame --music-log --input <S6>
   [--bram <S6 の .brm>] --bios <syscard3.pce> <JP cue> <フレーム> x.ppm` の `music: old CD track silenced: N: <フレーム>` を期待値に。
3. `FEATURES_OFF` から `"CD track switch fix=music"` を消し、05 の 2 章の行を「使える」にする（`app_features_ysjp` が一致を確かめる）。

## 11. 3C-5 の結果（2026-12-20、macOS arm64）：`fade` を有効にした（smooth fades が使える）

### 11.1 始める前

- B8-1：1 分の負荷の平均 4.64（5 分 5.38、15 分 5.66。8 コア）。2 を下回っていないので `app_prep_ys` を測っていない（04 の 17.10 に
  追記）。B8-1 は開いたまま。
- `games/ys_jp/sessions/` はまだない。S1・S6 を待つ作業（9.6、10.6）と、8.6 の [U]・帯の終わり・カバレッジとロックステップを
  広げる作業は進めていない。
- 3C-4 の変更はコミットされていなかった。3C-5 と 1 つのコミットにまとめる（Q17）。

### 11.2 決めたこと（2026-12-20、ユーザーの回答。すべて推奨案）

| # | 問い | 決定 |
|---|---|---|
| Q15 | 色の RAM $3C00 は 8.6（命令の対）で [U]。どう確かめるか | **実行のデータの流れで確かめる**：起動の台本で、(1) フェードのルーチン（命令列 [C]）の呼び手が書く番地、(2) 色の要求 $221F が終わったときに $2220/$2223 が指す番地、(3) そのときの VCE の色と RAM の一致。3 つが $3C00-$3FFF で合えば [C]、違えば UNKNOWN で止める |
| Q16 | 起動の台本にゲームのフェードがないとき | 道具だけ作り無効のまま（3C-3、3C-4 と同じ）。→ 実際にはフェードがあった（11.4） |
| Q17 | 3C-4 の変更のコミット | 3C-5 とまとめる |

### 11.3 作ったもの

| ファイル | 内容 |
|---|---|
| `tools/trace/ys_fade_log.c`・`.h`（新） | `--fade-log`：(1) ルーチンの入口で、スタックの戻り先から呼び手の `DEY; STA (zp),Y` を探し、その `STA` が実行されたときの番地（`(zp)+Y`）を数える（範囲、$3C00-$3FFF の中の数、奇数の数）。(2) $221F が 0 でない値から 0 になったとき、$2220/$2221・$2223/$2224 の番地と $2222/$2225 のブロック数を種類ごとに数える。(3) そのとき、指す先の RAM の語と VCE の色（背景 0-255、スプライト 256-511）を比べる。さらに `app/ys_fade.c` を動かし、マップのフェードの段階をフレームごとに出す（北米版の `--fades` と同じ形の行、`fade-log: frame …`）。profile の `colors` は比べる相手として最後の行に出すだけで、(1)〜(3) には使わない。`fade` が NULL なら何も認めない。`--lockstep` とは使えない |
| `tools/trace/ys_trace_jp.c`、`tools/trace/ys_trace_ext.c` | `--fade-log` を足した（北米版の `--fades` などの出力は同じ） |
| `cmake/ys_edition.cmake`、`CMakeLists.txt` | 3 つのトレースに `ys_fade_log.c` を、`ys_trace_jp` に `runtime/app/ys_fade.c` も足した。`FEATURES_OFF` から `"smooth fades=fade"` を消した。`profile_ysjp` の期待する部分に `fade` を足した。試験 `fade_log_ysjp` を足した |
| `tools/trace/run_fade_log_test.py`（新） | 試験 `fade_log_ysjp`：(1) 書き込みがすべて profile の `colors`〜`colors+$3FF` の中、最小が `colors`、奇数なし。(2) 背景の転送が `colors`、スプライトが `colors+$200` から 16 ブロック。(3) VCE と RAM がすべて一致（黒でない色もある）。(4) フェードの段階のあるフレームの数・最初・最後（`--steps`）と最低の段階 0 |
| `runtime/profile/profile_jp.c` | `k_fade` を足した（11.5） |

### 11.4 データの流れでの確かめ [C]

値を入れた `ys_trace_jp --frame --fade-log --input tests/input/ys_jp_boot.txt --bios syscard3.pce <JP cue> 6000`：

| 項目 | 日本版（起動の台本 6000 フレーム） | 北米版（`ys_trace`、`tests/input/ys_game.txt`、6000 フレーム） |
|---|---|---|
| ルーチンの入口（ほかの呼び方） | 18006（230） | 21054（462） |
| 呼び手の書き込み | 17776、すべて $3C00-$3FFE、奇数 0 | 20592、すべて $3C00-$3FFE、奇数 0 |
| 転送（$221F が 0 に） | 146（読み出し 0）：背景 $3C00・スプライト $3E00 を 16 ブロックずつ 145 回、背景・スプライトとも $C800 を 4 ブロック 1 回 | 218：$3C00・$3E00 が 217 回、$C800（3 ブロック）が 1 回 |
| 転送の直後の VCE と RAM | 74240 色のうち 74240 が一致（黒でない 8642） | 111104 のうち 111104（黒でない 12581） |
| マップのフェードの段階 | 63 フレーム（最初 665、最後 4457）、最低 0。1449〜1515 に段階 1→7（11 フレームごと） | 112 フレーム（最初 554、最後 4459） |

- 結論 [C]：日本版のゲームも、表示する色を **$3C00-$3DFF（背景）と $3E00-$3FFF（スプライト）** に作り、System Card 3.0 が $221F の
  要求で $2220/$2223 の指す先から VCE へ写す。北米版の記録（`docs/ys_notes.md`、"Game fades"）と同じ流れ。8.6 の $3C00（[U]）は、
  この方法で [C]。作業域の $221F・$2220-$2225 も、3.0 で同じ意味に使われている [C]（05 の 14.2 の「3.0 で同じ意味か」のうち、この
  番地の分）。$C800 の 1 回は作業 RAM の外（$C000-$DFFF の窓）を指す転送で、比べていない（北米版にもある）。
- ほかの呼び方（日本版 230、北米版 462）は、`app/ys_fade.c` が `unknown_dest` として数えるだけで使わない（北米版ではイントロの
  `$80:53F5`。日本版のどこから呼ばれたかは調べていない）。
- わざと変えたとき [C]：`colors` を `0x3C01` にすると、`fade_log_ysjp` が 3 つの理由（書き込みが範囲の外、背景・スプライトの転送元が
  違う）で失敗した。`0x3C00` に戻して合格（ファイルは元と同じ）。
- 8.6 の表と `ram_match_ysjp` の `--expect-c` は変えていない（命令の対の結果はそのまま。$3C00 の [C] はこの節の方法による）。

### 11.5 profile に入れた値

- `transform`（16 バイト、ワイルドカード付き）・`flash`（20 バイト）：03 の 5.8 で日本版のディスクに同じバイト・同じ数・同じファイルで
  ある [C]。その中の位置（`level_at` 11、`table_at` 14、`flash_zp_at` 1）は命令列のバイトから決まる。
- `family_at` 16・`scenes_op` $65（ルーチンの後ろの 1 バイトで種類を分ける）、`caller_skip_op` $A5・`caller_op` $88 $91（呼び手）：
  呼び手の形は、11.4 の実行で 17776 回この形で、書き込みの番地がすべて色の RAM に入った [C]。`family_at`・`scenes_op`（「場面の
  種類」で明るくする値を足すか）は命令列の後ろのバイトで、起動の台本でどちらの種類が何回使われたかは数えていない [A]。
  違っていても、`app/ys_fade.c` は計算が表示の色と合わない色を「フェードの色でない」として外す（`color_ok`）ので、絵を誤って
  変えることはない（滑らかにならないだけ）。
- `colors` $3C00：11.4 [C]。

### 11.6 プレイヤーでの確かめ [C]

`YsIandII_JP --config <smooth_fades=0|1> --prep-hashes <ファイル> --bios syscard3.pce --input tests/input/ys_jp_boot.txt --turbo
--frames 1700 <JP cue>`（`PCE_HIDDEN_WINDOW=1`、`SDL_AUDIO_DRIVER=dummy`、`PCE_USER_DIR` は一時フォルダ）の 2 回で、用意した絵の
ハッシュが違うのは 77 フレームだけ：671-673、677-681、…、1209-1211、…、1449-1451、1460-1462、…、1515-1517。どれもゲームの
フェードの段階の直後で、ほかのフレームは同じ。滑らかなフェードが日本版で働き、フェードのない場面を変えない。

- 気づいたこと [C]：1449〜1515 のフェードは 11 フレームごとの段階で、滑らかにするのは各段階の後の 3 フレームだけ。`fade.c` の
  `FADE_MAX_PERIOD`（8）より長い間隔の扱いで、北米版と同じ規則（コードは変えていない）。日本版に固有の欠陥かは、北米版の同じ場面
  と画像で比べていないので [U]。目で見て気になるかはユーザーの確認を待つ。

### 11.7 試験の定義と結果（macOS）

- 足した試験：`fade_log_ysjp`（console、`jp`。ディスクか BIOS がなければ 77）。変えた試験：`profile_ysjp`（期待する部分に `fade`）、
  `app_features_ysjp`（`FEATURES_OFF` から `smooth fades`。`10 of 12`）。北米版の `add_test` は変えていない。
- 本数：全体 123（`history` を除いて 113）、`usa` 82（変わらず）、`jp` 19 [C]。
- 結果：`scripts/build.sh --test`（quick）35 本合格、警告なし。`ctest -L jp` 19 本合格。全体：11.8。

### 11.8 全体の試験

`scripts/build.sh --test-all`（負荷 6〜8 の中で）：113 本、失敗 0、skip 1（`perf_ys`：基準 `build/perf_ref/hle` がない。前と同じ）。
`app_prep_ys` も今回は合格したが、負荷が 2 を下回る状態での 5 回ではないので、B8-1 は開いたまま。

### 11.9 次

- 3C-6（`screen`）：画面の幾何が [U] の間は crop を有効にしない（3 章の表）。`BOOT_PC`・`LOADER_PC` は [C]、プログラム $01・$04 の
  役割は [A]。
- 記録 S1・S6 が `games/ys_jp/sessions/` に来たら、9.6・10.6 と、8.6 の [U]・帯の終わり・カバレッジとロックステップを広げる作業。


## 12. 3C-6 の結果（2026-12-20、macOS arm64）：`screen` は道具だけ、無効のまま

### 12.1 始める前

- B8-1：1 分の負荷の平均 7.45（5 分 6.30、15 分 6.19。8 コア）。2 を下回っていないので `app_prep_ys` を測っていない（04 の 17.10 に
  追記）。B8-1 は開いたまま。
- `games/ys_jp/sessions/` はまだない。9.6・10.6 と、8.6 の [U]・帯の終わり・カバレッジとロックステップを広げる作業は進めていない。

### 12.2 決めたこと（2026-12-20、ユーザーの回答。すべて推奨案）

| # | 問い | 決定 |
|---|---|---|
| Q18 | `screen` だけでは有効になる機能がない（crop は panel・windows も、「オープニングの間は設定画面を開かない」は intro_skip も要る） | **今 `screen` を入れる**（[C] の値と、実行で確かめたプログラム番号だけ）。道具 `--screen-log` を作る |
| Q19 | プログラム $01（ロード画面）の確かめ方 | **ユーザーの記録を読み取りだけに使う**（10.4 と同じ。`games/ys_jp/sessions/` には写さず、試験に使わない）。$01 が出なければ記録 S4 を待つ |
| Q20 | 画面の幾何（`YS_IMG_*`、`CROP_MAP_*`）を測るか | **3C-8 で測る**（crop は panel も要る） |
| Q21 | `screen` を入れても絵が変わらないことの確かめ方 | **1 回比べて記録**（11.6 と同じ `--prep-hashes`。試験にはしない） |
| Q22 | 比べると絵が変わった（12.5）。どうするか | **道具だけ、無効のまま**（3C-3、3C-4 と同じ）。`profile_jp.c` に `screen` を入れない。値は 12.4 に残し、3C-8 で幾何を確かめたときに入れる |
| Q23 | 枠とパネルをフェードに合わせて暗くする働きが、今の日本版で黙って無効（作業規則 v2 の 10） | **働きの表に足す**：`YS_BEHAVIOUR_BORDER_FADE`「border and panel follow the map fade」（screen）。ログ・`--features`・`BEHAVIOURS_OFF`・05 の 3 章 |

### 12.3 作ったもの

| ファイル | 内容 |
|---|---|
| `tools/trace/ys_screen_log.c`・`.h`（新） | `--screen-log`：自分の `YsScreen` で `ys_screen_hook` を動かし、最初のプログラムの直接の呼び出し（`boot_pc`）と、ローダーが始めた各プログラム（フレーム、A の番号、profile が与える画面の種類、ローダーの呼び手）を出し、最後に順序を出す。`screen` が NULL なら何も認めない。`--lockstep` とは使えない |
| `tools/trace/ys_trace_jp.c`、`tools/trace/ys_trace_ext.c` | `--screen-log` を足した（北米版のほかの出力は同じ） |
| `cmake/ys_edition.cmake`、`CMakeLists.txt` | 3 つのトレースに `ys_screen_log.c` を、`ys_trace_jp` に `runtime/app/ys_screen.c` も足した。`BEHAVIOURS_OFF` に `"border and panel follow the map fade=screen"` を足した（試験 `app_features_ysjp` の期待） |
| `runtime/app/ys_features.h`・`.c` | 働き `YS_BEHAVIOUR_BORDER_FADE`（読む部分 screen）。入口の守りは前からある：`ys_screen_layout` は `screen` が NULL なら `CROP_SCREEN_NONE` を返し、`crop_frame` は枠を暗くも白くもしない |
| `tools/trace/README.md` | `--screen-log` |

`runtime/profile/profile_jp.c` は変えていない（Q22）。

### 12.4 値（03 の 5.4）と実行での確かめ

値を一時的に `profile_jp.c` に入れて（コミットには入れない）`--screen-log` を動かした [C]：

- 値：`bank` $80、`loader_pc` $40E7・`loader_sig` `DA 20 7E 41`（PHX; JSR $417E）、`boot_pc` $40DC・`boot_sig` `20 00 48`（JSR $4800）、
  `intro_program` $04、`game1_program` $08、`game2_program` $30、`load_program` $01。

| 実行 | 結果（`screen:` の行） |
|---|---|
| 日本版、起動の台本 `tests/input/ys_jp_boot.txt` 6000 フレーム | 359 で最初のプログラム（直接）、362 で $04、3056 で $28、4003 で $08（GAME） |
| 北米版、`tests/input/ys_game.txt` 6000 フレーム（北米版の profile） | 同じフレームで同じ順（$04、$28、$08） |
| 日本版、ユーザーの記録 `session_20261218_161957`（`--bram` 付き、25200 フレームの記録の初めの部分。読み取りだけ） | 379 で直接、382 で $04、**2083 で $01（LOAD）**、2831 で $28、4067 で $08 |

- ローダーの呼び手は、どの番号でも常駐部の $40E2（プログラムが返した A でローダーを呼ぶ所）で、役割の手がかりにならない。
- 次の番号を選ぶコード [C]：両方の版で `--ram-access` を取り、ゼロページ $3B（メニューのカーソル）を読む命令を比べた。どちらも
  `$80:488D` に同じ 32 バイト `A6 3B F0 02 D7 2E BD 9C 48 6F 2E 02 A9 52 60 28 01 …`：`LDX $3B` … `LDA $489C,X`、表 `$489C` = `28 01`。
  北米版の記録（`docs/ys_notes.md`、"The intro program"：`$28` Beginning、`$01` Continue）と同じ。日本版でも **$01 はタイトルの
  メニューの 2 つ目の項目で選ばれるプログラム**、**$04 はそのメニューを動かすプログラム** [C]。$08・$30 は 03 の 5.4 で [C]。
- まだ確かめていないこと：$01 の画面が北米版と同じ形（枠が 234 行まで）か、ゲームの $08・$30 の枠・マップ・パネルの位置 [U]（Q20、3C-8）。
- 記録の `$01 → $28` は、ユーザーが「つづきから」の後で始めからを選んだか、ロード画面から戻ったものと思われる [A]（場面は見ていない）。

### 12.5 プレイヤーでの比べ：絵が変わった [C]

`YsIandII_JP --config <crop=1, hud_background=1, smooth_fades=1> --prep-hashes <ファイル> --bios syscard3.pce --turbo`（`PCE_HIDDEN_WINDOW=1`、
`SDL_AUDIO_DRIVER=dummy`、`PCE_USER_DIR` は一時フォルダ。crop は `app_features_clamp` で 0 になる）を、`screen` を入れたビルドと入れない
ビルドで動かし、フレームの番号ごとに比べた：

| 実行 | 違うフレーム |
|---|---|
| 起動の台本 6000 フレーム | 31（4429〜4459。マップのフェードの最後の段階 4457 の前後。ほかに、入れないビルドだけにフレーム 2877 の行があった：用意の飛ばしで、`screen` と関係ない [A]） |
| ユーザーの記録（セーブの写しを `--save` で）8000 フレーム | 453（4284〜7446。すべてプログラム $08 の間） |

- 原因 [C]（コードを読んで）：`ys_screen_layout` が GAME を返すと、`crop_frame`（`app/crop.c`）の `s->active` が GAME になり、crop の
  設定が 0 でも、`darken`（ゲームのマップのフェードの段階）と `whiten`（閃光）が働く。`main.c` の用意（`prep_run`、
  `if (crop->darken_q)` の所）は、マップの外（`CROP_MAP_X`・`CROP_MAP_Y` の外：枠とパネル）をその段階で暗くする。北米版の
  「ゲームは枠とパネルを明るいまま残すので、窓の側で同じ段階だけ暗くする」直し。
- その範囲は crop の幾何で、日本版では [U]。このため `screen` を入れると、[U] の幾何を使う働きが有効になる → Q22 のとおり入れない。
- 今の日本版で、この働きは黙って無効だった（`smooth fades` の表には fade しか書いていなかった）→ Q23 の働きを足した。

### 12.6 試験の定義と結果（macOS）

- 足した試験はない。変えた試験：`app_features_ysjp`（`BEHAVIOURS_OFF` に 1 行）。北米版の `add_test` は変えていない
  （`app_features_ys` は北米版で何も出ないことを確かめる：働きの行も出ない）。
- 本数：全体 123（`history` を除いて 113）、`usa` 82、`jp` 19（3C-5 と同じ）。
- 結果：`scripts/build.sh --test`（quick）35 本合格、警告なし。`ctest -L jp` 19 本合格（`app_features_ysjp` の行に
  `profile jp: behaviour 'border and panel follow the map fade' disabled (screen UNKNOWN)`、`10 of 12`）。全体：12.7。

### 12.7 全体の試験

`scripts/build.sh --test-all`（負荷 10〜24 の中で）：113 本、失敗 0、skip 1（`perf_ys`：基準 `build/perf_ref/hle` がない。前と同じ）。
`app_prep_ys` も今回は合格したが、負荷が 2 を下回る状態での 5 回ではないので、B8-1 は開いたまま。

### 12.8 `screen` を入れるとき（3C-8）

1. 画面の幾何を日本版で確かめる：プログラム $08・$30 の枠・マップ・パネルの行と列、$01 のロード画面（`YS_IMG_*`、`CROP_MAP_*`）。
2. `profile_jp.c` に 12.4 の値を入れ、`--screen-log` の試験 `screen_log_ysjp`（`jp`、ディスクと BIOS がなければ 77）を作る：起動の台本で
   `$04 $28 $08` と各フレーム。$01 は記録 S4 で（`games/ys_jp/sessions/` に来たら）。
3. `BEHAVIOURS_OFF` から `"border and panel follow the map fade=screen"` を消し（有効になる）、`"options menu closed during the opening=screen"`
   を `=intro_skip` に、`FEATURES_OFF` の `"crop=screen"` を `"crop=panel"` にする（最初に足りない部分が変わる）。05 の 2・3 章。
4. 12.5 の比べをもう一度：違うフレームが、幾何を確かめた枠とパネルの暗さだけであること。

### 12.9 次

- 3C-7（`windows`、`scroll`）：済み（13 章）。
- 記録 S1・S4・S6 が `games/ys_jp/sessions/` に来たら、9.6・10.6・12.8 の 2 と、8.6 の [U]・帯の終わり・カバレッジとロックステップを
  広げる作業。

## 13. 3C-7 の結果（2026-12-20、macOS arm64）：`scroll`・`windows` を入れた（3 つの画像の直しが働く）

### 13.1 始める前

- B8-1：1 分の負荷の平均 10.80（5 分 13.62、15 分 18.86）。2 を下回っていないので `app_prep_ys` を測っていない。B8-1 は開いたまま。
- `games/ys_jp/sessions/` はまだない。9.6・10.6・12.8 の 2 と、8.6 の [U]・帯の終わり・カバレッジとロックステップを広げる作業は
  進めていない。

### 13.2 決めたこと（2026-12-20、ユーザーの回答。すべて推奨案）

| # | 問い | 決定 |
|---|---|---|
| Q24 | 8.6 で [U] の RAM（$2C30、$2040-$2042、カメラ、窓のスタック）を [C] にする方法 | **実行のデータの流れ**（3C-5 と同じ）。ディスクの上で命令を並べた比べ（13.3）は 03 の判断どおり [A] のまま、参考にだけ使う |
| Q25 | scroll だけ [C] で windows の一部が [U] のとき | **[C] の部分だけ入れる**（結果は両方 [C] だった） |
| Q26 | 起動の台本で動かないフック（分割へ戻す） | **03 の 5.2 のシグネチャ [C] で入れ、実行は記録を待つ**（結果：起動の台本でも Ys I の行は 1 回動いた） |
| Q27 | 3 つの画像の直しを有効にする条件 | **日本版で直しあり・なしの絵を比べ、違いがあれば有効、なければ記録まで無効** |

### 13.3 ディスクの上での比べ（参考、[A] のまま）

- バンク $81 の $6000-$61FF（窓の仕組み）で日米の違いは 33 バイト。すべて JSR の行き先（−3）と、−1 の帯の中の番地
  （$307C→$307B、$2DC5→$2DC4、$3559→$3558、$34C9→$34C8）。ゼロページ $3E-$43 を使う命令は同じバイト。
- バンク $80 のスクロールのコード（日本版は 3 バイト前）では、北米版の $2C2F・$2C31・$2C33-$2C35 が同じ場所で $2C2E・$2C30・
  $2C32-$2C34。`SMB6 $F3`（$20F3）と `BBS6 $82`（$2082、ビット 6）は同じ。
- 日本版のシグネチャはディスクのプログラムで確かめた [C]：バンク $81 の 6 つは $01・$08・$30・$52 のすべてで、`skip` の 2 バイトを
  除いて一致。バンク $80 の 3 つは $08・$30。バンク $82 の「1 枚のスクロールへ」$7B0D・「分割へ戻す」$7B43（`… 20 AE 53`）は $08（Ys I）、
  $7AAC・$7AE2 は $30（Ys II）。

### 13.4 データの流れでの確かめ [C]

道具（`--scroll-flow`・`--windows-flow`、13.6）を、値を入れた `ys_trace_jp` で動かした。

| 実行 | scroll | windows |
|---|---|---|
| 日本版、起動の台本 6000 フレーム | map 1770 回・wrap 1572 回（フラグで BXR 0 が 231 回）で BXR・BYR がすべて予測どおり。CR の変化 3574 回がすべて $20F3 と同じ | 3 開き 2 閉じ、289 フレームで数とスタックが一致（不一致 0）。描いた 3 枚の書き込みがすべて窓の中。切り替え Ys I 1・1 |
| 日本版、ユーザーの記録 `session_20261218_161957`（`--bram` 付き 43200 フレーム。写しを読み取りだけに使う：Q19 と同じ） | map 38745 回・wrap 25790 回すべて予測どおり。CR 79753 回すべて一致 | 44 開き 44 閉じ、10244 フレームで不一致 0。44 枚すべて窓の中。そのうちカメラでセルが動いた窓が X で 27 枚、Y で 42 枚（**`camera_x` は記録で [C]**。起動の台本の窓はカメラの X のセルが 0 で見分けられない） |
| 北米版、`tests/input/ys_game.txt` 6000 フレーム（北米版の profile） | map 1770・wrap 1570 すべて予測どおり、CR 3642 すべて一致 | 3 開き 2 閉じ、287 フレーム不一致 0、3 枚とも窓の中、切り替え 1・1 |

値をわざと変えると差として出る [C]（日本版の起動の台本と記録）：
- 北米版の番地（`map_x` $2C2F、`map_line` $2C31、`camera_x` $2C37、`camera_y` $2C39、`stack_len` $33C6、`stack` $33C7）：map の BYR が
  1770 回中 198 回しか合わず、窓は 289 フレーム中 156 で不一致、3 枚目の窓の書き込みが窓の外。記録では 10244 フレーム中 9375 で
  不一致、44 枚中 42 枚が窓の外。
- `cr` $20F4：CR 3574 回中 0 回一致。`wrap_flags` $2083：wrap の BXR が 2 回外れた（フラグが常に立って読めた）。

### 13.5 profile に入れた値（`runtime/profile/profile_jp.c`）

- `scroll`：`bank` $80、フック map $4ADE `20 58 4A`・wrap $4B02 `20 85 4A`・low $4AD5 `20 72 4A`（03 の 5.3）、`map_x` $2C2E、
  `map_line` $2C30、`cr` $20F3、`wrap_flags` $2082、`wrap_x_zero` $40（13.4）。
- `windows`：`bank` $81、6 つのフックは北米版と同じ PC とバイト（DRAWN・CLOSED のマスクの番地 $4F75 は `skip` のバイト、03 の 5.2）、
  `layout_bank` $82、`one_scroll_pc` $7B0D・$7AAC（シグネチャは北米版と同じ 12 バイト）、`split_pc` $7B43・$7AE2（日本版の
  シグネチャ、最後が `20 AE 53`：R2-5）、`count` $203E、`rect` $203F、`camera_x` $2C36、`camera_y` $2C38、`stack_len` $33C5、
  `stack` $33C6（13.4）。
- 北米版の profile（`profile_usa.c`）は変えていない。

### 13.6 作ったもの

| ファイル | 内容 |
|---|---|
| `tools/trace/ys_scroll_flow.c`・`.h`（新） | `--scroll-flow`：map・wrap のフックの JSR が返ったときの VDC の BXR・BYR を、profile の RAM からの予測と比べる。CR の変化ごとに下位バイトを `cr` と比べる。遅れたフック（変わるべき行より後に来た）も数える |
| `tools/trace/ys_windows_flow.c`・`.h`（新） | `--windows-flow`：自分の `YsWindows` で `app/ys_windows.c` を動かし（毎フレーム、フックで見た窓とゲームの数・スタックの照合）、窓を描く間に VRAM のマップへ書いたセルを、rect とカメラから求めたセルと比べる（初めの 64 枚を行で出す）。切り替えのフックも数える。`Vdc.write_hook` は前のものにつなぐ |
| `tools/trace/run_layout_flow_test.py`（新） | 試験 `scroll_flow_ysjp`・`windows_flow_ysjp` |
| `tools/trace/ys_trace_jp.c`、`tools/trace/ys_trace_ext.c` | 2 つのオプションを足した（北米版のほかの出力は同じ） |
| `cmake/ys_edition.cmake`、`CMakeLists.txt` | 3 つのトレースに 2 つのファイルを、`ys_trace_jp` に `app/ys_scroll.c`・`app/ys_windows.c` も足した。試験 2 本（`console`、`jp`）。`profile_ysjp` の期待に scroll・windows。`BEHAVIOURS_OFF` から 3 行を消した |
| `runtime/profile/profile_jp.c` | 13.5 |
| `tools/trace/README.md` | 2 つのオプション |

### 13.7 画像の直しの比べ（Q27）

`YsIandII_JP --config <fullscreen=0> --prep-hashes …`（`PCE_HIDDEN_WINDOW=1`、`SDL_AUDIO_DRIVER=dummy`、`PCE_USER_DIR` は一時フォルダ、
`--turbo`）を、2 つの部分を入れたビルドと入れないビルドで動かした。

- 起動の台本 6000 フレーム：違うのは 5876〜5878 の 3 フレームだけ。窓が開くフレームで、直しなしは窓の中に Adol のスプライトの
  かけらが出て、文字も 1 フレーム遅れる。直しありはどちらもない（`torn window fix`・`item window …` と同じ種類の欠陥）[C]。
- 記録 43200 フレーム：同じビルドを 2 回動かした揺れが 11〜23 フレーム（用意の飛ばし。12.5 と同じ）。2 回とも違ったのは 174 フレームで、
  すべて窓が開いている間（2464〜26710）[C]。1 回目の比べには、ビルドと同時に動かした揺れで、戦闘の場面にも差が出ていた。
- `late scroll split fix`：記録の中で、スクロールの切り替えが遅れたのは map のフックで 2 回（初めはフレーム 4204）。wrap と low では
  0 回 [C]。その 2 回のフレームで絵は変わらなかった。理由は [U]（`fix_scroll` は画面が暗いときは何もしない。その場面かは見ていない）。
  直しが働く条件（遅れた切り替え）は日本版でも起き、遅れのないフレームでは何も変えなかったので、**有効にした**。Q27 の「違いが
  なければ無効」は欠陥が確かめられない場合を想定していたが、欠陥（遅れ）自体は確かめられたため。違う判断が要れば戻す
  （`BEHAVIOURS_OFF` と、働きを止める仕組みが要る）。

### 13.8 ユーザーの報告（2026-12-20、`YsIandII_JP`、最初の戦闘の場面）

1. **画面の下に上の絵が少し出る**：直しあり・なしの両方の絵に出ていた。今回の直しとは関係ない。北米版（crop=0）と比べると、
   日本版の絵は上と左に黒い帯があり、下に枠の上の部分が出る。日本版の画面の位置（VDC の表示の範囲）が北米版と違うためと思われ [A]、
   直すのは crop と画面の幾何（3C-8）。
2. **Esc メニューで RESUME を選ぶと真っ黒になり戻れない**：この段では調べていない。記録 `session_20261218_161957.txt` には
   `# menu` の行がない（ファイルは 07:12 に書かれたまま）。別の段で調べる（13.10）。
3. **ステートセーブ・ロードがほしい**：今の機能にはない。別の段で計画する（13.10）。

### 13.9 試験の定義と結果（macOS）

- 足した試験：`scroll_flow_ysjp`・`windows_flow_ysjp`（`console`、`jp`。ディスクか BIOS がなければ 77）。変えた試験：`profile_ysjp`（期待する部分に
  scroll・windows）、`app_features_ysjp`（`BEHAVIOURS_OFF` から 3 行）。北米版の `add_test` は変えていない。
- 本数：全体 125（`history` を除いて 115）、`usa` 82、`jp` 21（3C-6 より 2 本多い）。
- 結果：`ctest -L jp` 21 本合格。`scripts/build.sh --test-all`（負荷 15〜20 の中で）：115 本、失敗 0、skip 1（`perf_ys`：基準
  `build/perf_ref/hle` がない。前と同じ）。`--package --edition jp` の 2 本も合格。
- 途中の失敗 [C]：最初の `--test-all` で北米版の `scroll_ys`・`scroll_back_ys` が落ちた。新しいオプションを最初 `--scroll-log` と名付け、
  `ys_trace` に前からある `--scroll-log FILE` を横取りしたため。新しい 2 つを `--scroll-flow`・`--windows-flow`（ファイル
  `ys_scroll_flow.c`・`ys_windows_flow.c`、試験 `scroll_flow_ysjp`・`windows_flow_ysjp`）に改めて、2 本とも合格に戻った。
  13 章の中の名前は改めた後のもの。

### 13.10 次

- 3C-8（`engine`、`common`、`panel`、`screen` と画面の幾何）：12.8 の手順。13.8 の 1 の帯もここで確かめる。
- RESUME で真っ黒になる件（13.8 の 2）：新しい記録で再現してから原因を探す（`games/ys_jp/sessions/` に来たら）。
- ステートセーブ・ロード（13.8 の 3）：上流にない機能。設計の問い（どこに保存するか、セッションの記録との関係、PC 側の規則
  「エミュレートされたコンソールの状態を変えない」の例外になること）を先に決める。
- 記録 S1・S4・S6 が来たら：9.6・10.6・12.8 の 2、8.6 の [U]・帯の終わり・カバレッジとロックステップ。

## 14. 3C-8a の結果（2026-12-20、macOS arm64）：`screen` を入れた（Ys I とロード画面。Ys II は UNKNOWN）

### 14.1 始める前

- B8-1：1 分の負荷の平均 6.61（5 分 6.12、15 分 6.25）。2 を下回っていないので `app_prep_ys` を測っていない（04 の 17.10 に追記）。
  B8-1 は開いたまま。
- `games/ys_jp/sessions/` はまだない。ユーザーの記録 `session_20261218_161957` は `~/Library/Application Support/YsIandII_JP/sessions/`
  にだけあり、この段でも読み取りだけに使った（Q19 と同じ）。9.6・10.6、8.6 の [U]・帯の終わり・カバレッジとロックステップを広げる
  作業は進めていない。

### 14.2 決めたこと（2026-12-20、ユーザーの回答。すべて推奨案）

| # | 問い | 決定 |
|---|---|---|
| Q28 | 3C-8（engine・common・panel・screen と画面の幾何）の分け方 | **3 つに分ける**：3C-8a 画面の幾何と screen（13.8 の 1 も）、3C-8b common と engine（滑らかな動き）、3C-8c panel（crop、敵の HP バー）。1 つずつ別の会話で |
| Q29 | 日本版の幾何が北米版と違ったら | **profile に移す**（北米版の値は変えない）。結果：同じだった（14.3）ので、定数 `YS_IMG_*` のまま |
| Q30 | engine に、データの流れで確かめても UNKNOWN が残ったら | **engine は NULL のまま**（3C-8b） |
| Q31 | 記録 `session_20261218_161957` の扱い | **ユーザーが `games/ys_jp/sessions/` に写す**（`.txt` と `.brm`）。写した後は試験にも使う（3C-8b 以降） |
| Q32 | Ys II（$30）の画面の幾何が記録で見られない | **$30 は「不明」として外す**：profile の `game2_program` を `YS_PROGRAM_UNKNOWN` にでき、日本版の Ys II は枠のない画面として扱う。働き `Ys II framed screen` としてログに出す。記録 S5 が来たら確かめて入れる |

### 14.3 画面の幾何の確かめ [C]

- コンソールの絵（`ys_trace_jp --frame`）：起動の台本の 5800 フレーム（プログラム $08、港）の絵を、北米版の `tests/input/ys_game.txt` の
  5800 フレームと行ごとに比べた。341×242、枠の外の線（11・26・155・157・170 行、8・327 列）、マップ（27〜154 行）、171〜178 行の黒、
  パネル（179〜219 行）、画面の下の 235〜241 行（枠の上の部分がもう一度出る）まで、光った画素の数と範囲が 1 行も違わない。
- 全フレーム：`--screen-log` に、毎フレーム「プログラムが言う画面の種類」と「絵の形」（`crop_detect`。固定の `YS_IMG_*` で枠の形を
  見る、北米版の `--crop-log` と同じ判定）の照合を足した（14.5）。

| 実行 | ゲーム（$08） | ロード（$01） | 枠のない番号 |
|---|---|---|---|
| 日本版、起動の台本 6000 フレーム | 1998 フレーム：形あり 1781、黒 217、**形なし 0** | なし | 4002：黒 1155、枠の形 0 |
| 日本版、ユーザーの記録（`--bram`、43200 フレーム。読み取りだけ） | 39134：形あり 38917、黒 216、形なし 1（4205） | 748：形あり 605、黒 139、形なし 4（2826〜2829） | 3318：黒 822、枠の形 0 |
| 北米版、`ys_game.txt` 6000 フレーム | 1998：1779、黒 219、形なし 0 | なし | 4002：黒 893、0 |
| 北米版、`session_20261017_161018` 9564 フレーム | 4573：4354、219、0 | 1461：1316、141、4（4165〜4168） | 3530：896、0 |

- 北米版の 2 本目の数は、前からある試験 `windows_ys1`（`--crop-log`）の期待「5670 with the shape, 360 black, 4 without the shape
  (1st: 4165)」と同じ（4354+1316、219+141）[C]：新しい照合は北米版の判定と同じ結果を出す。
- 日本版のロードの形なし 4 フレームは、北米版と同じく、ロード画面を消している途中（$01 → $28 の直前）。
- 日本版のゲームの形なし 1 フレーム（4205）：ゲームに入る直前で、画面全体が黒く、63×16 ドットのスプライト（光った画素 305、
  x 106〜168、y 124〜139）だけが映る絵。枠がない絵なので、幾何の違いではない [C]。
- 結論：**プログラム $08 と $01 の幾何は、日本版でも `YS_IMG_*` のとおり** [C]。$30（Ys II）は、どの実行でも動いていない [U]。
  このため幾何は profile に移さず定数のまま（Q29）。`ys_profile.h` の注に 3C-8a の結果を書いた。

### 14.4 13.8 の 1「画面の下に枠の上が出る」の原因 [C]

- 北米版のコンソールの絵にも、235〜241 行に枠の上の部分が出ている（14.3）。日本版と北米版の絵は同じ。
- ユーザーの設定：北米版 `YsRecomp.ini` は `crop=fill`、日本版 `YsIandII_JP.ini` は `crop=off`（日本版は crop が使えないので
  `app_features_clamp` が 0 にする）。北米版は crop で枠の外を切っていたので見えず、日本版は crop なしでコンソールの絵を全部
  見せていた。「上と左の黒い帯」も同じ理由（コンソールの絵の、枠の外の黒い部分）。
- したがって日本版の不具合ではない。crop が使えるようになれば（3C-8c、panel が要る）、北米版と同じに見える。`screen` を入れただけでは
  変わらない（crop は panel も読む）。

### 14.5 作ったもの

| ファイル | 内容 |
|---|---|
| `runtime/profile/profile_jp.c` | `screen`：12.4 の値。`game2_program` は `YS_PROGRAM_UNKNOWN`（Q32） |
| `runtime/profile/ys_profile.h` | `YS_PROGRAM_UNKNOWN`（−1）。`game2_program` を `int16_t` に（北米版の値 $30 は同じ）。幾何の定数の注に 3C-8a の結果 |
| `runtime/app/ys_screen.c` | `ys_screen_layout`：`game2_program` が UNKNOWN なら Ys II の番号を認めない（−1 は「まだ番号がない」と重なるので比べない） |
| `runtime/app/ys_features.h`・`.c` | 働き `YS_BEHAVIOUR_YS2_SCREEN`「Ys II framed screen」（screen, `screen.game2_program`）。`P_SCREEN_GAME2`：部分ではなく screen の中の 1 つの値を、部分と同じ形で調べる |
| `tools/trace/ys_screen_log.c` | 毎フレームの幾何の照合（14.3）と、最後の 3 行 `screen: geometry, …`。北米版のトレースでも同じ |
| `tools/trace/run_screen_log_test.py`（新） | 試験 `screen_log_ysjp`：最初の呼び出しが 1 回、プログラムの順とフレーム、枠のある番号の全フレームで形があるか黒、ほかの番号で枠の形がないこと、フレームの数 |
| `cmake/ys_edition.cmake` | `ys_trace_jp` に `runtime/app/crop.c`（`crop_detect`） |
| `CMakeLists.txt` | 試験 `screen_log_ysjp`（`console`、`jp`）。`profile_ysjp` の期待に screen。`FEATURES_OFF` の `crop=screen` → `crop=panel`、`BEHAVIOURS_OFF` の `options menu closed during the opening=screen` → `=intro_skip`、`border and panel follow the map fade=screen` → `Ys II framed screen=screen.game2_program` |
| `review_jp/05_jp_disabled_features.md` | 2・3 章 |

- 北米版の profile（`profile_usa.c`）は変えていない。T1（`tools/profile_values.py 1b9d7ac`）：差 12 件はすべて日本版の `screen` に新しく
  入れた値（$80、$40E7、`DA 20 7E 41`、$40DC、`20 00 48`、$04、$08、−1、$01）で、コードから出た値はない（3B-2 と同じ扱い）。
- わざと変えると差として出る [C]：`game1_program` を $28 にすると `screen_log_ysjp` が失敗（ゲームの番号のフレーム 947 のうち形なし 639、
  枠のない番号で枠の形 1781）。

### 14.6 プレイヤーでの比べ（12.8 の 4）[C]

`YsIandII_JP --config <fullscreen=0, crop=fill, hud_background=1, smooth_fades=1> --turbo --prep-hashes …`（`PCE_HIDDEN_WINDOW=1`、
`SDL_AUDIO_DRIVER=dummy`、`PCE_USER_DIR` は一時フォルダ。crop は 0 になる）を、`screen` を入れたビルドと入れないビルドで動かした。

| 実行 | 違うフレーム |
|---|---|
| 起動の台本 6000 フレーム | 31（4429〜4459。マップのフェードの終わり）。ほかに 674〜687 の 10 フレームが違ったが、同じビルドを 2 回動かしても出る揺れ（用意の飛ばし）[C] |
| ユーザーの記録（セーブの写しを `--save` で）8000 フレーム | 453（4284〜4516、7227〜7446。12.5 と同じ数） |

- 窓の絵（`--screen-dump`、682×484）で、起動の台本の 4440〜4442 と記録の 7303・7306・7309 を比べた：違う画素はすべて枠・パネル・画面の下の
  帯で、**マップの中は 0**。違う画素は `screen` を入れた方が暗い。幾何を確かめた枠とパネルの暗さだけが変わった [C]。

### 14.7 試験の定義と結果（macOS）

- 足した試験：`screen_log_ysjp`（`console`、`jp`。ディスクか BIOS がなければ 77）。変えた試験：`profile_ysjp`（期待に screen）、
  `app_features_ysjp`（`FEATURES_OFF`・`BEHAVIOURS_OFF`）。北米版の `add_test` は変えていない。
- 本数：全体 126（`history` を除いて 116）、`usa` 82、`jp` 22（3C-7 より 1 本多い）。
- 結果：`ctest -L jp` 22 本合格（`app_features_ysjp`：働きの行 3 つ、`crop` は `panel UNKNOWN`、`10 of 12`）。`scripts/build.sh --test-all`（負荷 8〜27 の中で）：116 本、失敗 0、skip 1（`perf_ys`：基準 `build/perf_ref/hle` がない。前と同じ）。`app_prep_ys` も合格したが、負荷が 2 を下回る状態での 5 回ではないので、B8-1 は開いたまま

### 14.8 次

- **3C-8b**（common と engine）：common は 3 つとも [C]（8.6、03 の 5.7）。engine は、フック・鉱山の明かり・主人公の生成・キャラクターの
  位置と flags・pose・状態・カメラ（$2C32/$2C34）・歩く者の表 3 つ（$2ADE・$2B3E・$2BCE）・手前のセルのバンク 3 つ（$2C51・$2C54・$2C56）
  が [C]。[U]：`walker_vel`（北米版 $2A66）・`walker_mask`（$2B9F→候補 $2B9E）・`walker_hp`（$2A36）・`walker_hpmax`（$28E6）・`unit`（$2092）・
  `front_base`（$205F）・`front_count`（$205D）・`front_attr`（$2052）、`YS_WALKERS`、`RING`。確かめ方：`--engine-flow`（フックから組んだ
  スプライトの一覧と、VRAM のスプライトの表への書き込みを比べる。歩く者の値は記録の戦闘で HP の減りなど）。残れば engine は NULL（Q30）。
- **3C-8c**（panel）：`next_level` $2C49 は [C]。[U]：`hp_max`（候補 $2C47）、タイルの番号 11 個（VRAM の中）。確かめ方：パネルに書かれる
  数字のタイルを、[C] の GOLD・EXP と突き合わせる（BAT への書き込み）。`hp_max` は H.P の表示と突き合わせる。入れば crop が使え、13.8 の 1 が
  北米版と同じに見える。
- **記録**：ユーザーが `session_20261218_161957`（`.txt`・`.brm`）を `games/ys_jp/sessions/` に写したら（Q31）、ロード画面 $01 を
  `screen_log_ysjp` に足す（記録の 2083 で $01、ロードの形あり 605）か、別の試験にする。S1・S5・S6 が来たら、9.6・10.6、Ys II の幾何（Q32）、
  8.6 の [U]・帯の終わり・カバレッジとロックステップ。
- **3C-9（提案）**：RESUME で真っ黒になる件（13.8 の 2）。調べるだけの小さな段。`# menu` の行が残る新しい記録で再現し、北米版でも
  起きるかを先に確かめる。
- **ステートセーブ・ロード（提案）**：3C の後（3D か、その後の新しい機能の段）。エミュレートされたコンソールの状態を書き換える
  （規則の例外）ので、設計の文書（保存先、セッションの記録との関係、北米版でも使うか）を先に作る。
