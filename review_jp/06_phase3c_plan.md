# Phase 3C の計画：日本版のディスクの地図、生成 C、profile の部分を入れて機能を有効にする

作成：2026-12-06（Opus 5.5、macOS arm64）。状態：3C-1（7 章、2026-12-06）と 3C-2（8 章、2026-12-18。プレイの記録の照合は記録が来てから）を実施。3C-3（9 章、2026-12-20）は
道具だけ（`dialog` は 3C-12、20 章で有効にした）。3C-4（10 章）も道具だけ（`music`、記録 S6 を待つ）。
3C-5（11 章、2026-12-20）で `fade` を有効にした（smooth fades が使える）。3C-14（22 章、2026-12-22）で `equip` を有効にした。最新：3D-1（23 章、2026-12-23）で
`menu_font` を有効にした。3D-2（24 章、2026-12-23）で Geargrafx との比較とセッション試験を足した。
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
| 3C-3 | `dialog` | instant dialog | シグネチャ・`SPEED` $27F6・PC 3 つが [C]（5.6） | **済み（20 章、3C-12）**：手元の記録に遅い文字があり、有効にした（初期値はオフ）。ゲームを変える唯一の機能。セッションの `# dialog` を日本版でも確かめる |
| 3C-4 | `music` | CD track switch fix（3C-3 までの名前は menu music。誤り：10 章） | `MUSIC_PC` $425D、`MUSIC_FADE_PC` $4260 [C]（5.4） | 道具だけ、無効のまま（10 章）。記録 S6 を待つ |
| 3C-5 | `fade` | smooth fades | 命令列は [C]。`RAM_COLORS` $3C00、$221F、$2220、$2223 は [A] → 3C-2 で [C] にしてから | **済み（11 章）**：8.6 の対では [U] のまま。実行のデータの流れで [C] にして有効 |
| 3C-6 | `screen` | （crop の一部、働き「オープニングの間は設定画面を開かない」は `intro_skip` も要るので 3D） | `BOOT_PC`・`LOADER_PC`（JSR 先 $417E）[C]。プログラム $01・$04 の役割は [A]、画面の幾何は [U] | **道具だけ、無効のまま（12 章）**：$01・$04 は実行で [C]。`screen` だけで枠とパネルのフェードが働き、その範囲（幾何）が [U] なので 3C-8 で入れる。**3C-8a で入れた（14 章）**：$08・$01 の幾何は [C]、Ys II の $30 は UNKNOWN |
| 3C-7 | `windows`、`scroll` | 働き「torn window fix」「late scroll split fix」「item window …」 | フックは [C]（5.2、5.3）。RAM $203E-$2043、$33C5-$33C6、$2C30 などは [A] → 3C-2 | **済み（13 章）**：RAM は実行のデータの流れで [C]、2 つの部分を入れて 3 つの働きを有効。「分割へ戻す」は日本版の行に自分のシグネチャ（JSR `20 AE 53`、R2-5） |
| 3C-8 | `engine`、`common`、`panel` | smooth motion、enemy bars、働き「late frame fix」 | フックと flags/pose/X 下位/作成のリストは [C]（5.1、6.2）。状態・X 上位・Y・パネル・歩く者は [A] → 3C-2。`YS_WALKERS`・`RING` は [U] | `RING` が [U] の間は smooth motion を有効にしない。**3C-8b で engine・common を入れた（15 章）**：歩く者・手前のセル・`YS_WALKERS`・`RING` は実行のデータの流れで [C]。**3C-8c で panel を入れた（16 章）**：crop と enemy bars が使える。`tile_m`（M.P）だけ UNKNOWN |
| 3C-9 | `reward` | reward popups | PC とシグネチャ、GOLD $2C40-$2C41、EXP $2ABB-$2ABD は [C]（5.7） | 撃破の行は JSR の上位バイトも違う：日本版の行に自分の 12 バイトのシグネチャを持たせる（skip を広げない）。**済み（17 章）**：撃たれた歩く者 $2022 は撃破のコードの `LDX $22` と実行で [C] |
| 3C-10 | （部分なし） | RESUME で真っ黒になる件の調査（13.8 の 2） | — | 2026-12-20 に番号を決めた（17.2。それまでの「3C-9（提案）」）。**済み（18 章）**：メニューの間のチップ音楽が北米版の BIOS の番地 $E6E8 に飛んでいた。BIOS の入口 $E0E1 から読むように直した |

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
→ 2026-12-26：Windows の実機の確認を行わずに Phase 4 を締めた（`08_phase4_plan.md` の 8 章）。行うときは、この手順ではなく、全部をまとめた `09_phase4_windows.md` を使う。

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
| W3C-8b-1 | 3C-8b | `ctest --test-dir build -C Release -R "^engine_flow_ysjp$\|^screen_log_load_ysjp$\|^profile_ysjp$\|^app_features_ysjp$" --output-on-failure` | 4 本とも合格。`engine_flow_ysjp`：日米とも `engine_flow: OK`（日本版 mask $2B9E、ほかは北米版と同じ番地）、日本版 `38917 frames with a list, sprite table equal 38917; steps 158023, as predicted 158023, held still 3433; HP 99612, at most the max 99612; hero character 0`、北米版 `33593 … 33593; steps 117716 … 117716, held still 72; HP 110570 … 110570`。`screen_log_load_ysjp`：`programs: 04@382 01@2083 28@2831`、`load: 748 frames, 605 with the shape, 139 black, 4 without it`。`profile_ysjp` に `common present`・`engine present`。`app_features_ysjp`：働きの行は `options menu closed during the opening`・`Ys II framed screen` の 2 つ、`9 of 12` |
| W3C-8b-2 | 3C-8b | `.\build\Release\YsIandII_JP.exe --features` | `smooth motion` の行がない。`enemy bars` は `panel UNKNOWN`。`9 of 12` |
| W3C-8b-3 | 3C-8b | `ctest --test-dir build -C Release -R "^app_rhythm_ysjp$" --output-on-failure`（ほかの試験と同時に動かさない） | 合格。`Adol rhythm (frames 7416-8999): 250 walking, 250 at the rhythm of 1.6, 0 stops midway` |
| W3C-8c-1 | 3C-8c | `ctest --test-dir build -C Release -R "^panel_flow_ysjp$\|^profile_ysjp$\|^app_features_ysjp$" --output-on-failure` | 3 本とも合格。`panel_flow_ysjp`：日米とも `panel flow:` の値が profile と同じ（日本版 `next_level_addr 2C49`・`hp_max_addr 2C47`、北米版 `2C4A`・`2C48`、タイルは両方 256・257・265・257・260・262・449・460・460・282・506・507）、日本版 `HUD in 38919 frames (template's zeros 766); next level as shown 38918 of 38918 (not shown 1); player bar as long as the max H.P 38918 of 38918`。`profile_ysjp` に `panel present`。`app_features_ysjp`：`7 of 12`、`crop` と `enemy bars` の行がない |
| W3C-8c-2 | 3C-8c | `ctest --test-dir build -C Release -R "^app_crop_ysjp$" --output-on-failure`（ほかの試験と同時に動かさない） | 合格。frame と fill_short の `Console state` が同じ、`frame image 878x726 against the USA one: … different pixels in the map, 0 outside`、全体の fill で `Enemy HP bars: N frames with a bar`（N ≥ 1000）。Windows の窓の大きさが違って絵の大きさが変わると `image sizes` で失敗しうる（そのときは数を報告） |
| W3C-8c-3 | 3C-8c | `.\build\Release\YsIandII_JP.exe` で crop=fill（Esc → Image）、記録の戦闘まで遊ぶ | 枠が切られ、HUD が下に出る（NEXT の数字は代わりのフォント）。敵の上に HP バーが出る。画面の下に枠の上の部分が出ない |
| W3C-9a | 3C-9 | `ctest --test-dir build -C Release -R "^reward_check_ysjp$\|^profile_ysjp$\|^app_features_ysjp$" --output-on-failure` | 3 本とも合格。`reward_check_ysjp`：USA `5 kills, 5 paid … died in the frame 5 of 5 (the only one in 5 …) GOLD stored as read 5 of 5, EXP 5 of 5`、JP `47 kills, 47 paid, 2 event sums … 47 of 47 (the only one in 47 …) … 47 of 47, EXP 47 of 47`、JP wrong（$2023）`died in the frame 0 of 8 … 1st other: 27082`。`reward present`。`--features` は `6 of 12` |
| W3C-9b | 3C-9 | `ctest --test-dir build -C Release -R "^app_crop_ysjp$" --output-on-failure`（ほかの試験と同時に動かさない） | 合格。最後の fill の回に `Reward popups: 47 of 47 kill rewards shown.`（`Enemy HP bars` は 7138 前後。W3C-8c-2 と同じ） |
| W3C-9c | 3C-9 | `.\build\Release\YsIandII_JP.exe` で Esc → Gameplay → Reward popups を Large（または Small）にし、敵を倒す | 項目は灰色でない。倒した敵のところに `+N EXP` `+N GOLD` が出る |
| W3C-10a | 3C-10 | `ctest --test-dir build -C Release -R "^app_menu_chip_ys(jp)?$" --output-on-failure` | 2 本とも合格。`app_menu_chip_ysjp`：`Recording: 7 menu lines (frames 2699, 3794, 16735, 16823, 16927, 16981, 17017)`、`Console, frame 16800: image the same with and without the menu lines`、`Player, frame 16790: N lit pixels with the menu lines, N without`（同じ数。macOS は 189312） |
| W3C-10b | 3C-10 | `.\build\Release\YsIandII_JP.exe` で戦闘の場面まで遊び、Esc → Resume を何度か繰り返す | 閉じるたびに画面（背景・HUD）が戻り、操作できる。メニューの間も BGM（チップ音楽の曲なら）が鳴り続ける |
| W3C-11a | 3C-11 | `ctest --test-dir build -C Release -R "^intro_log_ysjp$\|^app_intro_ysjp$\|^app_intro_ys$\|^app_menu_intro_ys$\|^profile_ysjp$\|^app_features_ysjp$" --output-on-failure`（`app_intro_ys`・`app_menu_intro_ys` はほかの試験と同時に動かさない） | 6 本とも合格。`intro_log_ysjp`：usa `screen fades 4: $4C4A(02)@245 $4C6D(01)@474 $4CB0(04)@811 $4D3D(FF)@1619`、jp `screen fades 1: $4C59(FF)@657`、`menu 2923`。`app_intro_ysjp`：RUN 4-6・361-362・491-492、`stopped on frame 918` |
| W3C-11b | 3C-11 | `.\build\Release\YsIandII_JP.exe` で Esc → Gameplay（オープニングの後で）→ Skip intro を On にし、終了してもう一度起動 | System Card の画面が一瞬で過ぎ、2 秒ほどでタイトルのメニュー（新しく始めるか続きからか）が出る。Skip intro を Off に戻すと、System Card の画面で自分が RUN を押し、Enter で著作権の画面まで飛ばせる |
| W3C-12a | 3C-12 | `ctest --test-dir build -C Release -R "^dialog_ys(jp)?$\|^profile_ysjp$\|^app_features_ysjp$\|^app_start_ys(jp)?$" --output-on-failure` | 6 本とも合格。`dialog_ysjp`：`session as recorded: (3, 452, 389, 0, 'off')`、`with '# dialog 0 1': (2, 95, 0, 7, 'on')`、`dialog_ysjp: OK` |
| W3C-12b | 3C-12 | `.\build\Release\YsIandII_JP.exe --features` | `instant dialog` の行がない。`4 of 12` |
| W3C-12c | 3C-12 | `.\build\Release\YsIandII_JP.exe` で Esc → Gameplay → Instant dialog を On にし、新しいゲームを始める | 項目は灰色でなく、最初は Off。On にすると船の場面のサラの文字が 1 文字ずつでなく一度に出る |
| W3C-13a | 3C-13 | `ctest --test-dir build -C Release -R "^sfx_numbers_ysjp$\|^app_launcher_ys(jp)?$\|^profile_ysjp$\|^app_features_ysjp$" --output-on-failure` | 5 本とも合格。`sfx_numbers_ysjp`：7 行とも `ok`。`app_launcher_ysjp`：`recorded by the hidden console: 3 of 3 (2659 frames)`、`launcher_sfx.bin: $13 …, $12 …, $17 …` |
| W3C-13b | 3C-13 | `.\build\Release\YsIandII_JP.exe` でランチャーを 10 秒ほど開いておき、左右キー、Ys III で Enter、オプションメニュー | カーソル・決定・「未発売」の 3 つの音が鳴る。ini の隣に `launcher_sfx.bin` ができ、次の起動ではすぐ鳴る。ゲーム中のオプションメニューでも鳴る |
| W3C-14a | 3C-14 | `ctest --test-dir build -C Release -R "^equip_c_ys(jp)?$\|^equip_ysjp$\|^profile_ysjp$\|^app_features_ys(jp)?$" --output-on-failure` | 6 本とも合格。`equip_ysjp`：`right: hero in 11521 frames, one of the 36 in 11516, the slots' set in 11353; poses 12, 12, 12`、`equip_jp_test: OK` |
| W3C-14b | 3C-14 | `.\build\Release\YsIandII_JP.exe` で剣・盾・鎧を装備して歩く。Esc → Visual equipment を Off / On | 項目は灰色でない。On では装備ごとの剣・盾・鎧の色で描かれ、Off ではゲームの元の絵 |
| W3D-1a | 3D-1 | `ctest --test-dir build -C Release -R "^menu_font_ysjp$\|^app_launcher_ys(jp)?$\|^app_package_ys(jp)?$\|^profile_ysjp$\|^app_features_ys(jp)?$" --output-on-failure` | 8 本とも合格。`menu_font_ysjp`：JP `font in VRAM from frame 1891, 17184 frames with it, 0 without it after`、JP wrong `0 frames with it`、`font_check_test: OK`。`--features` は `1 of 12` |
| W3D-1b | 3D-1 | `.\build\Release\YsIandII_JP.exe` でランチャーを 10 秒ほど開き、ゲームを始めて Esc。crop=fill で HUD を見る | オプションメニューの文字がゲームの太い英字になる。ini の隣に `menu_font.bin` ができる。HUD の NEXT の数字が GOLD の数字と同じ形 |
| W3D-2 | 3D-2 | 先に Geargrafx のツールを作り（`external\PCERecomp\tools\reference_trace\build.ps1`）、`ctest --test-dir build -C Release -R "^(trace\|session\|recomp_lockstep)_.*_ysjp$" --output-on-failure` | 9 本とも合格（`gg_trace` がないと trace・session の 6 本は skip で、合格ではない）。`EQUAL: 3000000`・`8000000 instructions`、`EQUAL:` 6000・43200・18200・19074 フレーム、`LOCKSTEP OK:` 1186349796・508580991・525883022 命令（macOS と同じ数） |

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
| S6 | GAME OVER（3C-4） | 敵に倒されて GAME OVER の画面まで（曲が流れている所で倒される）。その後タイトルへ戻る | 曲を流すルーチン $80:425D（`--music-log`：CD のフェードの途中の曲替え。10 章）。**訂正（3C-14、22.3）：普通の場所の GAME OVER では起きない。ボス戦の始まりと、ボスに倒されて RUN を押した後まで録る** |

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

**済み（2026-12-22、3C-12、20 章）**：S1 の代わりに、すでにある記録 `session_20261218_161957` で確かめて有効にした。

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

### 10.6 記録 S6 が来たら（3C-4 の残り。必要な場面の訂正：22.3）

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
- **3C-8c**（panel）：`next_level` $2C49 は [C]（**訂正 3C-8c：誤り。8.6 の [C] は日本版 $2C48＝北米版 $2C49 で、next_level ではない。$2C49 は 16 章で [C]**）。[U]：`hp_max`（候補 $2C47）、タイルの番号 11 個（VRAM の中）。確かめ方：パネルに書かれる
  数字のタイルを、[C] の GOLD・EXP と突き合わせる（BAT への書き込み）。`hp_max` は H.P の表示と突き合わせる。入れば crop が使え、13.8 の 1 が
  北米版と同じに見える。
- **記録**：ユーザーが `session_20261218_161957`（`.txt`・`.brm`）を `games/ys_jp/sessions/` に写したら（Q31）、ロード画面 $01 を
  `screen_log_ysjp` に足す（記録の 2083 で $01、ロードの形あり 605）か、別の試験にする。S1・S5・S6 が来たら、9.6・10.6、Ys II の幾何（Q32）、
  8.6 の [U]・帯の終わり・カバレッジとロックステップ。
- **3C-10**（17.2 までの名前は「3C-9（提案）」）：RESUME で真っ黒になる件（13.8 の 2）。調べるだけの小さな段。`# menu` の行が残る新しい記録で再現し、北米版でも
  起きるかを先に確かめる。
- **ステートセーブ・ロード（提案）**：3C の後（3D か、その後の新しい機能の段）。エミュレートされたコンソールの状態を書き換える
  （規則の例外）ので、設計の文書（保存先、セッションの記録との関係、北米版でも使うか）を先に作る。

## 15. 3C-8b の結果（2026-12-20、macOS arm64）：`common`・`engine` を入れた（smooth motion と late frame fix が働く）

### 15.1 始める前

- 3C-8a は、この段を始める前にユーザーがコミットした（`06570b5`、Q33）。
- B8-1：1 分の負荷の平均 6.34（5 分 6.22、15 分 6.62）。2 を下回っていないので `app_prep_ys` を測っていない（04 の 17.10 に追記）。
  B8-1 は開いたまま。
- 記録：`~/Library/Application Support/YsIandII_JP/sessions/session_20261218_161957`（`.txt`・`.brm`）を `games/ys_jp/sessions/` に写した
  （Q34。元は変えていない）。写しのヘッダーの `# game:`・`# bios:`・`# save:` は、ホームフォルダのパスを Git に入れないため、北米版の記録と
  同じ形の相対パス（`roms/jp/…`、`roms/bios/syscard3.pce`、`games/ys_jp/sessions/…brm`）に書き直した。ボタンの行は変えていない。

### 15.2 決めたこと（2026-12-20、ユーザーの回答。すべて推奨案）

| # | 問い | 決定 |
|---|---|---|
| Q33 | 3C-8a がコミットされていない | **先にコミット**（ユーザー、`06570b5`） |
| Q34 | 記録を `games/ys_jp/sessions/` に写すのは誰か | **Claude が写す**（Q31 の「ユーザーが写す」を変えた） |
| Q35 | 歩く者の HP だけが [U] に残ったら | **値ごとに調べる**（3C-8a の `Ys II framed screen` と同じ形で、smooth motion は有効、enemy bars は無効）。結果：HP も [C] になったので使わなかった |
| Q36 | ロード画面 $01 の試験 | **別の短い試験** `screen_log_load_ysjp`（記録の最初の 2900 フレーム、`--bram`） |

### 15.3 方法

1. **命令の対（`ram_match.py`、3C-2 の方法）**を、戦闘のある記録で日米とも動かした（北米版 `session_20261017_153505` 43953 フレーム、
   日本版の記録 43200 フレーム）。[C]：`unit` $2092、`front_base` $205F-$2060、`front_count` の上 $205E、`front_attr` の上 $2053
   （どれも北米版と同じ番地）。[U]（対がない。別の番地と対になったものはない）：`walker_vel`・`walker_hp`・`walker_hpmax`・
   `walker_mask`、`front_count` の下 $205D、`front_attr` の下 $2052。
2. **実行のデータの流れ（新しい `--data-flow`、`tools/trace/ys_data_flow.c`）**：profile を読まない。命令ごとに、A・X・Y の値を作った
   命令の列（LDA から ADC・SBC…、TAX・SAY などの移し、PHA/PLA の積み）、キャリーを作った命令、(zp) の読みのバンクを TAM したときの A、
   abs,X が SBC で 0 になった書き込み、`--data-flow-watch` の番地の変化、VDC の MWR を数える。`tools/trace/engine_flow.py` が、
   その版の [C] の番地（`walker_acc`・`walker_next`・`walker_actor`・EXP・`front_attr_bank`）から、ほかの値をゲームのすることで導く。
3. **対照**：同じ道具を北米版の記録で動かし、北米版の profile の値がすべて出ることを確かめた（方法の確かめ。試験にも入れた）。
4. **入れた値で読めるか（新しい `--engine-check`、`tools/trace/ys_engine_check.c`）**：プレイヤーと同じ `app/ys_engine.c` が profile で
   一覧を組み、毎フレーム、組んだスプライトの表が VDC の表と同じか、歩く者の歩みが「accumulator + speed を unit で」のとおりか、
   HP ≤ 最大か、主人公が作られたかを数える。

### 15.4 結果（値）[C]

| 値 | 北米版 | 日本版 | 日本版での根拠（記録 43200 フレーム） |
|---|---|---|---|
| `walker_vel` | $2A66 | **$2A66** | `STA $2ADE,X <- LDA $2A66,X \| ADC $2ADE,X`（81:72AC など、14 万回） |
| `unit` | $2092 | **$2092** | `STA $2ADE,X <- LDA $2ADE,X \| SBC $2092`（81:72B7 など）。命令の対でも [C] |
| `walker_mask` | $2B9F | **$2B9E** | `STA $2B9E,X <- LDA $2BCE,X`（81:72D8・81:7604。歩みの終わりに次のマスクが今のマスクになる） |
| `walker_hp` | $2A36 | **$2A36** | 81:789A の `STA $2A36,X <- LDA $2A36,X \| SBC $30E5`（与えたダメージ）が 0 にした 5 回すべてで、同じフレームに EXP（$2ABB）と GOLD（$2C40）が増えた。それ以外に 0 にした回はない（北米版は 28 回すべて） |
| `walker_hpmax` | $28E6 | **$28E6** | `STA $2A36,X <- LDA $28E6,X`（81:71CC、HP を最大から入れる）と、敵のバーへの組の写し `STA $366B <- LDA $2A36,X`・`STA $366C <- LDA $28E6,X`（82:737C・7382）。プレイヤーのバーも同じ形（`$366B <- $2C42`、`$366C <- $2C47`。`panel.hp_max` の候補 $2C47 の根拠、3C-8c で使う） |
| `front_base` | $205F | **$205F** | マスクを作るルーチンの `SBC $205F`・`SBC $2060`（タイル − base、16 ビット）。命令の対でも [C] |
| `front_count` | $205D | **$205D** | その差の下を `CPY $205D`、上を `CMP $205E`（81:7AAD・81:7AA9） |
| `front_attr` | $2052 | **$2052** | `LDA ($52),Y`（80:5952）の読む先のバンクを、`LDA $2C51`（`front_attr_bank` [C]）の TAM #$10 が決めた（21 万回）。(zp),Y は $52・$53 を 1 つのポインタとして読む |
| `YS_WALKERS` | 48 | **48** | 空いた歩く者を探すループ `LDX #$02 / INX … / CPX #$30`（80:4325）が、見つけた番号で $30 バイトおきの 8 つの表（$2616,X〜$2766,X。`walker_actor` $2736 を含む）を初期化する。番号は $30 未満 |
| `RING` | 256（X 512） | **256（X 512）** | 3C-7 の `--scroll-flow` で、記録の地図の切り替え 38745 回すべてで BYR は 8 ビットの RAM −1（0〜255 の行）、折り返し 25790 回すべてで $1FF（次の行が 0）。VDC の仮想画面は 64×64 タイル（MWR $5A・$50、Geargrafx の `huc6270.h` の表で 512×512）で、256 行の輪はゲームの使い方。日米で MWR の値は同じ |

- 既に [C] だった値（03 の 5.1 のシグネチャ、8.6）：フック 4 つ（$4D55・$4DA9・$4E5D・$4DA7）、鉱山の明かり（$86:7133、`copy_light` $769C）、
  主人公の生成（$7514・$7516）、アクターの位置・flags・pose・状態、カメラ（$2C32・$2C34）、`walker_acc` $2ADE・`walker_left` $2B3E・
  `walker_next` $2BCE、`front_attr_bank` $2C51・`front_bits` $2C54・`front_bits_bank` $2C56（`front_bits` は `ADC $2C54 / ADC $2C55` で
  ポインタを作り、`LDA ($12),Y` のバンクを `LDA $2C56` の TAM が決める：データの流れでも同じ）。common：`walker_actor` $2736・EXP $2ABB・
  GOLD $2C40（8.6）。
- UNKNOWN は残らなかった。engine と common を profile に入れた（Q30 の「NULL のまま」は使わなかった）。

### 15.5 入れた値で読めるか（`--engine-check`）[C]

| 実行 | 一覧のあるフレーム | スプライトの表が VDC と同じ | 歩みの予測どおり（止まっていた） | HP ≤ 最大 | 主人公 | unit |
|---|---|---|---|---|---|---|
| 日本版、記録 43200 | 38917 | 38917 | 158023 / 158023（3433） | 99612 / 99612 | キャラクター 0 | 16（SLOW）と、ほかの場面の値 |
| 北米版、`session_20261017_153505` 43953 | 33593 | 33593 | 117716 / 117716（72） | 110570 / 110570 | キャラクター 0 | 12（FAST）・16 ほか |

- 「止まっていた」：ゲームがそのフレームで動かさなかった歩く者（accumulator も残りのドットも同じ。会話中の人物など）。日米とも同じ形で、
  最初に見たのは同じキャラクター 5（北米版フレーム 13998、日本版 7786）。予測の外れではないので、別に数える。
- 調べたが検査にしなかったもの：マスクの番号が「ビット $22 のアクター」か。日米とも 2 割ほどしか当てはまらない（北米版 172049 / 801491）。
  今のマスクは、ゲームが隠す歩く者でしか意味がない（`app/ys_masks.c` の `is_mask` が先に選ぶ）ので、検査として誤り。マスクの番地は 15.4 の
  データの流れで [C]。カメラが X < 512・Y < 256 にあるかも、地図以外の場面を数えてしまうので外した（`RING` は 15.4 の BYR で確かめた）。
- わざと変えると失敗する [C]：日本版の `walker_vel` を $2A67 にすると、歩みの予測どおりが 152885 件中 71736 件になり、試験が失敗する。

### 15.6 作ったもの

| ファイル | 内容 |
|---|---|
| `runtime/profile/profile_jp.c` | `common`・`engine`（15.4 の値と、既に [C] の値。根拠を注に） |
| `tools/trace/ys_data_flow.c`・`.h`（新） | `--data-flow FILE`・`--data-flow-watch A,…`（profile を読まない。北米版の `ys_trace`・`pce_trace` と `ys_trace_jp` の両方） |
| `tools/trace/ys_engine_check.c`・`.h`（新） | `--engine-check`（engine・common を読む。`ys_trace_jp` は自分でエンジンのフックを付け、北米版のトレースは自分のフックの一覧を渡す）。遅れたフレームの差し替えの数。`--engine-dump FROM TO`（主人公の歩く者の値をフレームごとに） |
| `tools/app/run_walk_rhythm_test.py` | 10 番目の引数 BIOS（日本版の開発の起動に要る）。試験 `app_rhythm_ysjp` |
| `tools/trace/engine_flow.py`（新） | `--data-flow` の出力から値を導き、`--expect` と比べる |
| `tools/trace/run_engine_flow_test.py`（新） | 試験 `engine_flow_ysjp`：日米を同時に動かし、1. 各版の値が導けて profile と同じ、2. 一覧・歩み・HP がすべて合う、3. 日本版の数（38917・158023・99612） |
| `tools/trace/run_screen_log_test.py` | `--bram`、`--load-without N FIRST LAST`（ロード画面を消す途中のフレームの数と範囲を正確に。次のプログラムの 2 フレーム以内で終わること） |
| `tools/trace/ys_trace_jp.c`、`ys_trace_ext.c` | 2 つのオプションをつないだ |
| `CMakeLists.txt`、`cmake/ys_edition.cmake` | 試験 `screen_log_load_ysjp`・`engine_flow_ysjp`（`console`、`jp`）。`profile_ysjp` の期待に common・engine。`FEATURES_OFF` から `smooth motion` を消し、`enemy bars=engine` → `=panel`。`BEHAVIOURS_OFF` から `late frame fix` を消した |
| `games/ys_jp/sessions/session_20261218_161957.txt`・`.brm`（新） | ユーザーの記録の写し（15.1） |
| `review_jp/05_jp_disabled_features.md` | 2・3 章 |

- 北米版の profile（`profile_usa.c`）と北米版の試験の定義は変えていない。T1（`tools/profile_values.py 06570b5`）：差 64 件はすべて日本版の
  common・engine に新しく入れた値で、コードから出た値はない（3B-2、3C-8a と同じ扱い）。

### 15.7 ロード画面 $01（Q36）[C]

- `screen_log_load_ysjp`：記録の最初の 2900 フレーム（`--bram`）。プログラム `04@382 01@2083 28@2831`、ロード 748 フレームのうち形あり 605、
  黒 139、形なし 4（2826〜2829。次のプログラム $28 の 2 フレーム前まで：ロード画面を消している途中。北米版の `windows_ys1` の 4165〜4168 と
  同じ）。この 4 フレームの数と範囲を試験で固定した（範囲が違えば失敗。`--load-without` なしでは失敗することも確かめた）。

### 15.8 プレイヤーでの滑らかな動きと late frame fix [C]

- 日本版のプレイヤー（`YsIandII_JP`、`smooth_motion=1`、実時間、`PCE_HIDDEN_WINDOW=1`・`SDL_AUDIO_DRIVER=dummy`・`PCE_USER_DIR` は一時フォルダ）を
  記録で 9000 フレーム動かした：`Smooth motion: 9123 images … 8998 of 9000 frames redrawn identical`、GPU で組み立て。
- Adol の歩み（`--walk-rhythm`）：
  | 実行 | 区間 | 歩いた | 1.6 の速さどおり | 途中の止まり |
  |---|---|---|---|---|
  | 日本版の記録 | 7416〜8999（ふつうに歩く、unit 16・速さ 32） | 250 | 250 | 0 |
  | 日本版の記録 | 4300〜8999（下の自動の場面を含む） | 538 | 250 | 192（最初 5783） |
  | 北米版 `session_20261017_153505`（トレースの `--smooth-frames`） | 14792〜15903（ふつうに歩く） | 800 | 800 | 0 |
  | 北米版 同 | 11861〜13534（自動の場面） | 288 | 224（1.0） | 192 |
  | 北米版 `session_20261017_181314`（プレイヤー） | 4300〜8999 | 2715 | 2712 | 3 |
- 止まり 192 は、ゲームが Adol を自動で動かす場面（日本版 5778〜7231、北米版 11861〜13534。unit 64・速さ 32 で 1 歩 16 フレーム。その前に
  unit が 48〜128 と変わる）のもので、日米で同じ数。滑らかな動きの処理（`motion.c`）は、この速さの歩みを滑らかにしない（北米版の今の
  動き。日本版の問題ではない）。`--engine-dump FROM TO`（`ys_engine_check.c`、主人公の歩く者の値をフレームごとに出す）で見つけた。
- 試験 `app_rhythm_ysjp`（`jp`、`recomp`、実時間で単独）：北米版の `app_rhythm_sewer_ys` と同じランナー（`run_walk_rhythm_test.py` に
  10 番目の引数 BIOS を足した）で、7416〜8999 の 250 フレームすべてが 1.6、止まり 0。
- late frame fix：日本版の記録で、遅れたフレームに一覧を差し替えたのが 111 回（北米版の `session_20261017_153505` は 210 回）。
  日本版でも遅れたフレームは起き、直しが働く。

### 15.9 試験の定義と結果（macOS）

- 足した試験：`engine_flow_ysjp`・`screen_log_load_ysjp`（`console`、`jp`）、`app_rhythm_ysjp`（`recomp`、`jp`、実時間）。変えた試験：
  `profile_ysjp`（期待に common・engine）、`app_features_ysjp`（`FEATURES_OFF`・`BEHAVIOURS_OFF`）。北米版の `add_test` は変えていない
  （`run_walk_rhythm_test.py` は引数を足しただけで、北米版の呼び方は同じ。`app_rhythm_sewer_ys` は合格）。
- 本数：全体 129（`history` を除いて 119）、`usa` 82、`jp` 25（3C-8a より 3 本多い）。
- 結果：`ctest -L jp` 24 本合格（`app_rhythm_ysjp` を足す前）、`app_rhythm_ysjp` 合格（152 秒）。`scripts/build.sh --test-all`（`app_rhythm_ysjp`
  を足す前、負荷 3〜6）：118 本、失敗 0、skip 1（`perf_ys`：基準 `build/perf_ref/hle` がない。前と同じ）。その後に変えた道具について、
  `app_rhythm_sewer_ys`・`engine_flow_ysjp`・`actors_ys`・`actors_ys1`・`rhythm_cave_ys`・`quick` 35 本を流し直して合格。B8-1 は開いたまま。

### 15.10 次

- **3C-8c**（panel）：`next_level` $2C48 は [C]（8.6）（**訂正 3C-8c：誤り。8.6 の $2C48 は北米版 $2C49 と対の別の値で、日本版の next_level は $2C49。16.1**）。`hp_max` の候補 $2C47 は、15.4 のプレイヤーのバーの写し（`STA $366C <- LDA $2C47`、
  HP の `$2C42` と組）でデータの流れの根拠がある。タイルの番号 11 個（VRAM の中）は [U]。確かめ方：`--data-flow` で、パネルの数字を
  BAT に書く値の出どころ（GOLD・EXP・HP からタイルへ）を追う。入れば crop と enemy bars が使え、13.8 の 1 が北米版と同じに見える。
- **記録**：S1（遅い文字、9.6）・S5（Ys II、Q32）・S6（GAME OVER、10.6）。8.6 の [U]・帯の終わり・カバレッジとロックステップ（日本版の
  記録ではインタプリタに落ちる命令が多い：`instructions that fell back to the interpreter: 111389175`、9000 フレーム。正しさには関わらない）。
- **自動の場面の歩み**（15.8）：日米で同じ、滑らかな動きの今の範囲の外。直すなら北米版も含めた別の段（ユーザーが決める）。
- **3C-10**（RESUME、17.2 までの「3C-9（提案）」）・**ステートセーブ・ロード（提案）**：14.8 のとおり。

## 16. 3C-8c の結果（2026-12-20、macOS arm64）：`panel` を入れた（crop と enemy bars が使える）

### 16.1 始める前

- 3C-8b はまだコミットされていない（作業ツリーにある。コミットは 3C-8c と一緒にする：16.9）。
- B8-1：1 分の負荷の平均 3.86（5 分 4.63、15 分 4.73）。2 を下回っていないので `app_prep_ys` を測っていない（04 の 17.10 に追記）。
  B8-1 は開いたまま。
- **訂正**：14.x と 15.10 の「`next_level` は [C]」は誤り。8.6 の [C] の対は北米版 $2C49 ↔ 日本版 $2C48 で、北米版の next_level（$2C4A-$2C4C）
  ではない。記録の 8000 フレーム目のパネルは `H.P 020/020 EXP 00000/00050 GOLD 01000` で、$2C49 = 50、$2C48 = 0。日本版の next_level の
  候補は $2C49-$2C4B（8.6 の [U] の表の候補）で、16.3 で確かめた。

### 16.2 決めたこと（2026-12-20、ユーザーの回答。すべて推奨案）

| # | 問い | 決定 |
|---|---|---|
| Q37 | next_level の食い違い（16.1） | **$2C49 を確かめ直す**（hp_max と同じく実行で [C] にし、14.x・15.10 を訂正） |
| Q38 | 確かめ方 | **新しい `--panel-flow`**（profile を読まない）と `--data-flow`、北米版の記録を対照に、試験 `panel_flow_ysjp` |
| Q39 | M.P のタイル（Ys II だけ）が記録に出ない | **`tile_m` は UNKNOWN で panel を入れる**（新しい定数 `YS_TILE_UNKNOWN`。Ys II は `Ys II framed screen` が無効なので crop が働かず、影響しない。記録 S5 の段で確かめる） |
| Q40 | 見た目の確かめ | **自動の試験＋ユーザーが見る**（`app_crop_ysjp`） |

### 16.3 方法

1. **パネルに書くもの（新しい `--panel-flow FILE`、`tools/trace/ys_panel_flow.c`）**：profile を読まない。パネルのセル（`app/ys_panel.c` と同じ探し方：
   System Card の $220E/$2212、MWR、`YS_IMG_PANEL_Y`）への VRAM の書き込みを、書いた命令と下のバイトを $0002 に書いた命令ごとに数え、
   セルか `--panel-flow-ram` の RAM が変わったフレームでセル（行 0・2・4）と RAM を書く。
2. **導く（新しい `tools/trace/panel_flow.py`）**：その版の [C] の手がかり（GOLD・EXP・H.P）だけから：
   - 数字のタイル D：GOLD の 10 進の 5 桁が D + 桁になる 5 つのセル（全フレームで同じ D、GOLD は 50 通り）。
   - 数字の列：行 0 の数字の並び（全フレームで同じ列）ごとに、全フレームでその 10 進の値になる RAM の番地（hp_max は 1 バイト、
     next_level は 3 バイト）。ほかの候補から写した番地（`STA X <- LDA Y`）は写しとして除く。「/」の右の列が最大 HP（H.P の右）と
     次のレベル（EXP の右）。
   - ラベル・空白・「/」・バーの横のセル、バーの中の黄（残り 8 点）と赤（失った 8 点）のタイル（その時の H.P と最大 HP から）。
   - 数字が全部 0 のフレームは、パネルを描き直している途中の下書き（ラベルを書くルーチン `83:A21C` が数字の欄に 0 を書く。そのとき RAM の
     EXP はまだ入っていないことがある：ロード画面はセーブを順に RAM に通す、`app/ys_panel.h`）として別に数える。
3. **対照**：同じ道具を北米版の記録 `session_20261017_153505` で動かし、北米版の profile の値がすべて出ることを確かめた。
4. **入れた値で読めるか（新しい `--panel-check`、`tools/trace/ys_panel_check.c`）**：プレイヤーと同じ `app/ys_panel.c`・`app/crop.c` を
   profile で動かし、毎フレーム、profile で RAM から読んだ次のレベルがパネルの EXP の「/」の右に書かれた数と同じか（と、HUD の NEXT ＝
   次のレベル − EXP）、ゲームが描いたプレイヤーのバーの長さが profile で読んだ最大 HP と同じかを数える。

### 16.4 結果（値）[C]

| 値 | 北米版 | 日本版 | 日本版での根拠（記録 43200 フレーム、パネルのあるフレームの変化 13124 回） |
|---|---|---|---|
| `next_level` | $2C4A | **$2C49** | EXP の「/」の右の 5 桁（列 23-27）が全フレームで $2C49-$2C4B の値（3 通り）。ほかの候補なし |
| `hp_max` | $2C48 | **$2C47** | H.P の「/」の右の 3 桁（列 8-10）が全フレームで $2C47 の値（3 通り）。ゲームはバーへ写す（`STA $366C <- LDA $2C47`、15.4） |
| `tile_digit_first` | 449 | **449** | GOLD の 5 桁（列 35-39）。数字は文字のルーチン `81:6600`（`STA $0002 <- LDA $660E,X \| ADC $307B`：ASCII − $20 を表で引く）が書く |
| `tile_slash`・`tile_digit_last` | 460 | **460** | 2 つの列の間のセル（列 7・22）。範囲の終わりは北米版と同じく「/」 |
| `tile_blank` | 256 | **256** | 各列の左のセル |
| `tile_h`・`tile_e`・`tile_g` | 257・260・262 | **257・260・262** | H.P・EXP・GOLD の列の左のラベル（`257 258 259`、`260 261 259`、`262 263 264 265`）。ラベルは `83:A214`・`83:A1F6` が書く |
| `tile_label_first`・`_last` | 257・266 | **257・265** | 記録に出たラベルの最小と最大（Ys I。北米版の記録も 265 で、266 は Ys II の M.P の M） |
| `tile_m` | 266 | **UNKNOWN**（`YS_TILE_UNKNOWN`） | Ys II だけ。今のコードで読むのは試験だけ（`app_tests.c`）。Q39 |
| `tile_bar_side` | 282 | **282** | バーの最初の内側のセル（列 8）の左。バーのルーチンの即値 `LDA #$1A \| ADC $307B` |
| `tile_bar_yellow` | 506 | **506** | 残りの点の 8 点ごと（33800 セル）。即値 `LDA #$FA \| ADC $307B`（`82:74A1`） |
| `tile_bar_red` | 507 | **507** | 失った点の 8 点ごと（439 セル）。即値 `LDA #$FB \| ADC $307B` |

- 北米版の記録（14748 回の変化）からも北米版の profile の値がすべて出た（`tile_label_last` は 265。266 は記録にない）。
- 下書きの 0：日本版 5 回（フレーム 2196・2200（ロード画面）、4278・4279・4282（ゲームの始め））、北米版 2 回（10352・10353）。ほかの画面（日本版 7 回、
  北米版 1 回）には数字のタイルがない。
- 全部の値が [C] になり、UNKNOWN は `tile_m` だけ（Q39）。panel を profile に入れた。

### 16.5 入れた値で読めるか（`--panel-check`）[C]

| 実行 | HUD のあるフレーム（下書き） | 次のレベルが表示どおり（表示なし） | プレイヤーのバー＝最大 HP |
|---|---|---|---|
| 日本版、記録 43200 | 38919（766） | 38918 / 38918（1：ロード画面） | 38918 / 38918 |
| 北米版、`session_20261017_153505` 43953 | 33669（7） | 33595 / 33595（74：ラベル 5 つの別の画面） | 33595 / 33595 |

- わざと変えると失敗する [C]：日本版の `next_level` を 8.6 の $2C48 にすると次のレベルが 0 / 38918、`hp_max` を $2C48 にするとバーが 0 / 38918。
  最初の形の検査（NEXT を RAM の値どうしで比べる）は誤った値でも通ったので、パネルに表示された数と比べる形に直した。

### 16.6 プレイヤーでの crop・enemy bars・13.8 の 1 [C]

- `app_crop_ysjp`（`tools/app/run_crop_jp_test.py`、--turbo）：
  - crop=frame と crop=fill（滑らかな動き）で 8010 フレーム：ゲームの状態は同じ（`Console state: ABBC4FEC`）、どちらも枠を見て絵を切った。
  - crop=frame の 8000 フレーム目の絵（878×726）を、北米版のプレイヤーの 15000 フレーム目（`session_20261017_153505`、パネルの数が同じ
    `020/020 00000/00050 01000`）と比べた：違う画素はすべて地図の中（行 73-479・列 43-834、地図の 288×128 を引き伸ばした範囲）で、外は 0。
    枠とパネルは北米版と画素まで同じで、**画面の下に枠の上の部分は出ない（13.8 の 1 は crop で北米版と同じに見える）**。
  - crop=fill（滑らかな動き）で記録の全体：敵の HP バーを描いたフレーム 7138（試験は 1000 以上）。
- 敵の HP バーの数を見るため、プレイヤーの終わりの要約に `Enemy HP bars: N frames with a bar.` を足した（`main.c`、`g_prep.bar_frames`。
  PC 側のログだけで、ゲームは変えない）。
- 1 枚ずつ見た絵：日本版の crop=frame は北米版と同じ並び。crop=fill の戦闘（41425）で、HUD（H.P のバー、`030/030`、NEXT `00075`、
  GOLD `01860`）と敵の上の HP バーが出る。
- ユーザーの確認（2026-12-20、`dist/YsIandII_JP`、crop=fill）：枠が切られ HUD が下に出る、画面の下に枠の上が出ない、H.P のバーの黄と赤、
  NEXT・GOLD の増え方。敵の HP バーは、最初は出なかった：ユーザーの ini に `enemy_hp_bars=0` があった（使えなかった間にメニューで保存した
  ため。3B-8 の「メニューで変えたときは 0 を書く」の形で、不具合ではない）。メニューで On にすると出た [C]。機能が使えるようになっても
  ini の 0 は残るので、使えなかった間に保存した人は自分で On にする必要がある（直すかどうかはユーザーが決める）。
- 北米版と違う点：HUD の NEXT の数字は、日本版では `menu_font` が無効なので代わりのフォント（`menu_font.c` の `fallback`）で描く。
  NEXT の文字（E と X はパネルのラベル、N と T は手書き）は同じ。`menu_font` は 3D。

### 16.7 作ったもの

| ファイル | 内容 |
|---|---|
| `runtime/profile/profile_jp.c` | `panel`（16.4 の値と根拠の注） |
| `runtime/profile/ys_profile.h` | `YS_TILE_UNKNOWN`、`tile_m` の注 |
| `tools/trace/ys_panel_flow.c`・`.h`（新） | `--panel-flow FILE`・`--panel-flow-ram A-B,…`（profile を読まない。3 つのトレース） |
| `tools/trace/ys_panel_check.c`・`.h`（新） | `--panel-check`（panel・common を読む。3 つのトレース） |
| `tools/trace/panel_flow.py`（新） | `--panel-flow` と `--data-flow` から値を導き、`--expect` と比べる |
| `tools/trace/run_panel_flow_test.py`（新） | 試験 `panel_flow_ysjp`：日米を同時に動かし、1. 各版の値が導けて profile と同じ、2. 次のレベルとバーがすべて合う、3. 日本版の数（38918・38918・766） |
| `tools/app/run_crop_jp_test.py`（新） | 試験 `app_crop_ysjp`（16.6） |
| `runtime/main.c` | 要約の `Enemy HP bars` の行 |
| `tools/trace/ys_trace_jp.c`、`ys_trace_ext.c`、`CMakeLists.txt`、`cmake/ys_edition.cmake` | 2 つのオプションをつないだ。試験 2 本。`profile_ysjp` の期待に panel。`FEATURES_OFF` から `crop=panel`・`enemy bars=panel` を消した |
| `review_jp/05_jp_disabled_features.md` | 2・3 章 |

- 北米版の profile（`profile_usa.c`）と北米版の試験の定義は変えていない。T1（`tools/profile_values.py 06570b5`）：差 77 件はすべて日本版の
  common・engine（3C-8b の 64 件）と panel（13 件）に新しく入れた値で、コードから出た値はない。

### 16.8 試験の定義と結果（macOS）

- 足した試験：`panel_flow_ysjp`（`console`、`jp`）、`app_crop_ysjp`（`recomp`、`jp`、実時間で単独）。変えた試験：`profile_ysjp`（期待に panel）、
  `app_features_ysjp`（`FEATURES_OFF`）。北米版の `add_test` は変えていない。
- 結果：`panel_flow_ysjp` 合格（118 秒）、`app_crop_ysjp` 合格（221 秒）、`profile_ysjp`・`app_features_ysjp` 合格。
  `scripts/build.sh --test-all`（負荷 10〜17 の中で）：121 本、失敗 0、skip 1（`perf_ys`：基準 `build/perf_ref/hle` がない。前と同じ）。
  本数：`jp` 27 本（3C-8b より 2 本多い）。B8-1 は開いたまま（16.1）。

### 16.9 次

- **コミット**：3C-8b と 3C-8c を 1 つにまとめる（ファイルが重なる）。
- **記録**：S1（遅い文字、9.6）・S5（Ys II：`game2_program`、Ys II の幾何、`tile_m`、Q32・Q39）・S6（GAME OVER、10.6）。
- **3C-10**（17.2 までの「3C-9（提案）」）：RESUME で真っ黒になる件（13.8 の 2）。**ステートセーブ・ロード（提案）**：14.8 のとおり。
- **reward**（reward popups）：3C の表の 3C-9 の行（`reward`）。**済み（17 章）**。番号は 17.2 で決めた（reward が 3C-9、RESUME が 3C-10）。
- **自動の場面の歩み**（15.8）：日米で同じ、別の段（ユーザーが決める）。

## 17. 3C-9 の結果（2026-12-20、macOS arm64）：`reward` を入れた（reward popups が使える）

### 17.1 始める前

- B8-1：負荷 21.92（1 分）、2 を上回るので測らない。開いたまま。
- reward で日本版に欠けていたのは `reward` の部分だけ（機能が読む common・engine・panel・windows は 3C-7〜3C-8c で入っている）。
  フックの PC・バンク・コードのバイト、GOLD $2C40-$2C41・EXP $2ABB-$2ABD は 03 の 5.7 で [C]。[U] は撃たれた歩く者の番号の RAM
  （北米版 `walker` $2022）だけだった。

### 17.2 決めたこと（2026-12-20、ユーザーの回答。すべて推奨案）

| # | 問い | 答え |
|---|---|---|
| Q40 | 次の段 | reward を先に。RESUME の件はその後 |
| Q41 | 番号 | reward が 3C-9（段の表のまま）、RESUME で真っ黒になる件が **3C-10**（それまでの「3C-9（提案）」。13.10・14.8・16.9 を直した） |
| Q42 | `walker` の確かめ方 | 実行のデータの流れ（手元の日本版の記録、北米版の記録を対照に）。確かめられなければ reward は NULL のまま |
| Q43 | 3C-10 の再現 | 私が自動で試みる（`--menu-press` で日米のプレイヤー）。できなければユーザーに記録を頼む |

### 17.3 方法

- **静的** [C]：日本版の撃破の行（03 の 5.7）は `A9 17 20 F4 5D A6 22 A9 02 9D 26 28`。この中の `A6 22`（`LDX $22`）で、ゲーム自身が
  ゼロページ $22（CPU の番地 $2022）を歩く者の番号として X に読み、すぐ `STA $2826,X` に使う。フックはこの命令列の先頭で $2022 を読む。
- **実行** [C]：`--reward-check`（新、`tools/trace/ys_reward_check.c`。reward・common・engine を読み、プレイヤーと同じ `app/ys_reward.c` を
  自分の `YsReward` で動かす。コンソールは変えない）。撃破のフックの時点で、`reward.walker` の指す歩く者が「HP（engine の `walker_hp`、
  3C-8b で [C]）が今 0 で、フレームの初めには 0 でなかった」もので、そういう歩く者がただ 1 体か。GOLD・EXP のフックが A・X・Y から読んだ
  新しい値が、書き込みの後の RAM と同じか（次のフックとフレームの終わりで比べる）。フックの種類は自分でも判定する（増えが 0 のときも
  数えるため）。
- **対照**：北米版の記録 `session_20261024_084643`（`battle_ys2` と同じ、Ys II の洞窟、8300 フレーム）で同じ方法が北米版の $2022 を
  正しいと言うこと。**わざと違う値**：`--reward-check-walker 2023` で、日本版のどの撃破でも合わないこと。

### 17.4 結果 [C]

| 記録 | 撃破 | 払い | 歩く者が死んだもの | ただ 1 体 | GOLD／EXP の書き込み | ほか |
|---|---|---|---|---|---|---|
| 北米版 8300 フレーム | 5 | 5 | 5 / 5 | 5 | 5/5、5/5 | フレーム 4161・8236 などで +45 EXP +45 GOLD（`battle_ys2` と同じ） |
| 日本版 43200 フレーム（全体） | 47 | 47 | 47 / 47 | 47 | 47/47、47/47 | 撃破でない加算（イベント）2 回（20432）、失い 0。最初の撃破 27082（+1 EXP +10 GOLD） |
| 日本版 30000 フレーム、$2023 | 8 | 8 | **0 / 8** | 0 | 8/8、8/8 | 最初の違い 27082 |

- よって日本版の `walker` は **$2022**（北米版と同じ番地だが、流用ではなく日本版の撃破のコードと実行から）。
- 撃たれた敵の HP はフレームの初めに 1〜2（日本版の序盤）、北米版の記録は 27。
- Ys II の行（撃破 $81:7907、GOLD $82:716A、EXP $82:714F）はディスクのバイト（03 の 5.7）で [C] だが、実行ではまだ見ていない
  （Ys II の記録 S5 待ち）。フックは PC・バンク・バイトがそろわないと働かないので、違っていれば黙って出ないだけ。ただし今は
  Ys II の画面が `Ys II framed screen` で無効なので、ポップアップは Ys II では出ない（敵のバーと同じ）。

### 17.5 プレイヤーでの reward popups [C]

- 要約に `Reward popups: N of M kill rewards shown.` の行を足した（`main.c`。M はゲームが払った撃破の報酬、N は作ったポップアップ。
  reward popups が on のときだけ）。
- `app_crop_ysjp` の 2 回目（記録の全体、fill、滑らかな動き、敵のバー）で reward popups も on にした：`Reward popups: 47 of 47`
  （`--reward-check` の 47 回と同じ）。試験の時間は変わらない（162 秒）。

### 17.6 作ったもの

| ファイル | 内容 |
|---|---|
| `runtime/profile/profile_jp.c` | `reward`（6 行のフック、`walker` $2022、根拠の注）。`COUNT` |
| `tools/trace/ys_reward_check.c`・`.h`（新） | `--reward-check`・`--reward-check-walker HEX`（2 つのトレース） |
| `tools/trace/run_reward_check_test.py`（新） | 試験 `reward_check_ysjp`：北米版の対照、日本版の全体、日本版の $2023 を同時に |
| `tools/app/run_crop_jp_test.py` | 2 回目で reward popups も数える（`--popups N`） |
| `runtime/main.c` | 要約の `Reward popups` の行（`g_prep.rewards`・`popups`） |
| `tools/trace/ys_trace_jp.c`、`ys_trace_ext.c`、`CMakeLists.txt`、`cmake/ys_edition.cmake` | オプションをつないだ（日本版のトレースに `app/ys_reward.c`）。試験 1 本。`profile_ysjp` の期待に reward。`FEATURES_OFF` から `reward popups=reward` を消した。`app_crop_ysjp` に `--popups 47` |
| `review_jp/05_jp_disabled_features.md` | 2・3 章（`6 of 12`） |
| `CLAUDE.md` | profile 層の節と macOS の節に 3C-9 |

- 北米版の profile と北米版の試験の定義は変えていない。T1（`tools/profile_values.py 54ccb37`）：差 36 件はすべて日本版の reward に
  新しく入れた値（入った数 84、コードから出た値 0）。

### 17.7 試験の定義と結果（macOS）

- 足した試験：`reward_check_ysjp`（`console`、`jp`）。変えた試験：`profile_ysjp`（期待に reward）、`app_features_ysjp`（`FEATURES_OFF`）、
  `app_crop_ysjp`（`--popups 47`）。北米版の `add_test` は変えていない。
- 結果：`ctest -L jp`（負荷 20 前後の中で）28 本すべて合格。`reward_check_ysjp` 63 秒、`app_crop_ysjp` 162 秒。
  `scripts/build.sh --test-all`（負荷 20 から 4 へ下がる中で）：122 本、失敗 0、skip 1（`perf_ys`：基準 `build/perf_ref/hle` がない。前と同じ）。
  本数：`jp` 28 本（3C-8c より 1 本多い）。B8-1 は開いたまま（終わりの負荷も 4.31）

### 17.8 次

- **3C-10**：RESUME で真っ黒になる件（13.8 の 2）。まず `--menu-press` で日米のプレイヤーに Esc → Resume を押させて、画面が戻るかを
  数で比べる（Q43）。再現できなければ、`record_sessions=1` で再現した記録（`# menu` の行が残るもの）をユーザーに頼む。
- **記録**：S1（遅い文字、9.6）・S5（Ys II：`game2_program`、Ys II の幾何、`tile_m`、reward の Ys II の行）・S6（GAME OVER、10.6）。
- **ステートセーブ・ロード（提案）**：14.8 のとおり。**自動の場面の歩み**（15.8）：別の段（ユーザーが決める）。
- B8-1：負荷が 2 を下回ったときに `app_prep_ys` を 5 回。

## 18. 3C-10 の結果（2026-12-21、macOS arm64）：RESUME で真っ黒になる件は、メニューの間のチップ音楽の BIOS の番地

### 18.1 始める前

- B8-1：負荷 7.65（1 分）、2 を上回るので測らない。開いたまま。
- 3C-9（17 章）はまだコミットされていない（作業ツリーに残ったまま）。この段の変更はその上に重ねた。

### 18.2 再現（Q43）

- `--menu-press`（本物の Esc で開いて Esc で閉じる。Resume と同じ `MENU_CLOSED` の道、`menu.c`）と `--menu-test`（台本で最後に
  Resume を決定）を、日米のプレイヤーで 4 通り（`--turbo`／実時間、既定の ini／利用者の ini）。**再現しなかった**：日米とも閉じた後に
  画が戻った（日本版 28000 で 206,100 → 205,600 画素、北米版 4000 で 91,000 → 89,000 前後）。
- 利用者の手元に、12-20 の日本版の記録が 2 本あった（`~/Library/Application Support/YsIandII_JP/sessions/`。`record_sessions=1`）。
  `session_20261220_180750` には `# menu` が 7 回（2699・3794・16735・16823・16927・16981・17017）。16735 の後の 300 フレームで
  4 回開き直し、UP を 2 回押しただけで、18200 で終わっている（報告の「戻れない」と合う [A]）。
- この記録をプレイヤーで再生すると、**メニューを押さなくても** 16736 から背景と HUD が消え、スプライトだけが黒い画面に残る
  （512x480 で 205,546 → 37,255 画素、最後まで一定）。ini によらない（既定、crop なし、敵のバーなし、CRT なし）。
  記録から `# menu 16735` の 1 行を消すと消えない。コンソールだけの `ys_trace_jp` は 16800 で普通の画（このときの `ys_trace_jp` は
  `# menu` を再生しなかった）。

### 18.3 原因 [C]

- `# menu <フレーム> <塊> <サンプル>` は、メニューの間に鳴らしたチップ音楽（`runtime/app/menu_chip.c`）の記録。メニューの間は
  コンソールの写しで BIOS の音のドライバの一歩だけを走らせ、閉じるときに写しが変えた RAM（スタックの外）と PSG をコンソールへ移す。
  再生は同じことをする。
- その一歩の番地が `MENU_CHIP_TICK 0xE6E8` に固定だった。BIOS のバイトで確かめた（`roms/bios/` の 2 つ、bank 0）：

| | 入口 psg_driver（$E0E1） | VBlank の処理 |
|---|---|---|
| TG 2.0（北米版） | `4C E8 E6`（JMP $E6E8） | `$E8BB: 20 22 E5 EE 49 22 A5 E7 C9 01 D0 03 20 E8 E6` |
| System Card 3.0（日本版） | `4C CF E6`（JMP $E6CF） | `$E8A2: 20 09 E5 EE 49 22 A5 E7 C9 01 D0 03 20 CF E6` |

  PCERecomp の `docs/hardware/systemcard/bios_offsets_stum.md` の psg_driver の行（3.0 $E6CF、TG2.0 $E6E8）と同じ。VBlank の処理は
  同じ並び（`LDA $E7; CMP #1; BNE; JSR ドライバ`）なので、`$E7`（0 = タイマー、1 = VBlank）の意味は両方で同じ [C]。
- 日本版では写しが 3.0 のドライバの途中（$E6CF + $19）から走り、その RAM の変化を閉じるときにコンソールへ移していた。
  それで背景と HUD が消えた。2699・3794 で消えなかったのは、そのときの状態で走ったコードが画に関わる RAM を変えなかったため [A]。

### 18.4 決めたこと（2026-12-21、ユーザーの回答。すべて推奨案）

| # | 問い | 答え |
|---|---|---|
| Q44 | 直し方 | BIOS のジャンプ表から読む（$E0E1 の JMP の先）。profile も版の分岐も使わない |
| Q45 | 試験 | 記録 `session_20261220_180750` を `games/ys_jp/sessions/` に写し（ヘッダーは相対パス）、試験 `app_menu_chip_ysjp`。直す前のコードで失敗することも確かめる。`ys_trace_jp` も `# menu` を再生する |
| Q46 | 直す前に録った日本版の記録（`# menu` あり） | 文書に書くだけ（記録には手を加えない） |

### 18.5 直したもの

- `runtime/app/menu_chip.c`：`chip_driver()` が写しの bank 0 の $E0E1 を読む。`JMP abs`（$4C）ならその先（$E000 以上）。
  C の BIOS の合成 BIOS は表が「自分へ飛ぶ JMP」（PCERecomp `runtime/bios/synth.c`）なので、そのとき（`hle` あり）は C の BIOS の一歩
  $E6E8（`bios/hle_psg.c`）。どれでもなければ 0 で、写しは時間だけ進めてドライバを走らせない。番地は写しを作るときに 1 回決める
  （`MenuChip.tick`）。北米版は実 BIOS でも C の BIOS でも今までと同じ $E6E8。
- `tools/trace/ys_trace_jp.c`：`# menu` を北米版の `ys_trace_ext.c` と同じく再生する（`menu_chip.c` をリンク。profile は読まない）。
- PCERecomp は変えていない（`hle_irq.c` の `PSG_TICK 0xE6E8` は C の BIOS 自身の一歩で、正しい）。

### 18.6 確かめたこと [C]

- 記録 `session_20261220_180750` を `ys_trace_jp` で 18200 フレーム、`# menu` の行ありとなしで `--hashes`：画の違いは 1 フレーム（9457、
  81〜86 行目の 215 画素の帯）だけ。音はメニューの後から違う（メニューの間に曲が進むので当然）。9457 の帯は、移された音のドライバの
  状態でラスターの分割が 1 フレームずれたものと思われる [A]。
- 対照（北米版、C の BIOS）：`session_20261031_195127`（`# menu` 3 回）を `ys_trace` で 30000 フレーム、行ありとなし：画の違い 0、
  音は 27473 から違う。
- プレイヤーで同じ記録を再生（`--turbo`）：16790 の画は行ありもなしも 189,312 画素（直す前は行ありで 34,359）。
- 試験 `app_menu_chip_ysjp`（`tools/app/run_menu_chip_jp_test.py`）：直す前の `menu_chip.c` で失敗する
  （`Console, frame 16800: image DIFFERENT`、`Player, frame 16790: 34359 lit pixels with the menu lines, 189312 without`）。
  直した後は合格。
- 直す前に録った日本版の記録で `# menu` があるもの（調べたら手元の 12-20 の 2 本のうち `# menu` があるのは `session_20261220_180750` だけ。`session_20261220_182213` にはない。Q46 の問いの「2 本」は誤り）は、再生すると
  **遊んだときと違う**（メニューの後の状態が、誤ったコードの変えた RAM を含まない）。試験はそれを前提に、行なしの再生と比べる。

### 18.7 試験の定義と結果（macOS）

- 足した試験：`app_menu_chip_ysjp`（`console`、`jp`。`--turbo`、窓の描いた数は数えないので単独にしない）。北米版の `add_test` は変えていない。
- 結果：`scripts/build.sh --test-all`（負荷 7 から 2.4 へ下がる中で）：123 本、失敗 0、走らない 1（`perf_ys`：基準 `build/perf_ref/hle` が
  ない。前と同じ）。北米版の `app_menu_chip_ys`・`session_ys_*`・`recomp_lockstep_ys*` も合格（北米版のドライバの番地は今までと同じ）。
  本数：`jp` 29 本（3C-9 より 1 本多い）、`usa` 82 本。B8-1 は開いたまま（終わりの負荷 2.44）。

### 18.8 次

- ユーザーの確かめ（W3C-10b を macOS で）：`YsIandII_JP.app` で戦闘の場面まで遊び、Esc → Resume を何度か繰り返す。
- **記録**：S1（遅い文字、9.6）・S5（Ys II：`game2_program`、Ys II の幾何、`tile_m`、reward の Ys II の行）・S6（GAME OVER、10.6）。
- **ステートセーブ・ロード（提案）**：14.8 のとおり。**自動の場面の歩み**（15.8）：別の段（ユーザーが決める）。
- 3C の残り（部分のない機能）：`intro`・`intro_skip`・`dialog`（S1 待ち）・`music`（S6 待ち）・`equip`・`menu_font`・`launcher_sfx`。
  どれを先にするかはユーザーが決める（3D の `menu_font` は 3D）。
- B8-1：負荷が 2 を下回ったときに `app_prep_ys` を 5 回。

## 19. 3C-11 の結果（2026-12-22、macOS arm64）：`intro`・`intro_skip` を入れた（intro skip が使え、オープニングの間は設定画面が開かない）

### 19.1 始める前

- 3C-9／3C-10 はユーザーがコミットした（`ac31996`）。
- B8-1：1 分の負荷の平均 22.82（5 分 16.24、15 分 10.18）。2 を下回っていないので `app_prep_ys` を測っていない（04 の 17.10 に追記）。
  B8-1 は開いたまま。
- 18.8 の残りのうち、ユーザーが選んだのは `intro`・`intro_skip`（推奨案）。

### 19.2 決めたこと（2026-12-21、ユーザーの回答）

| # | 問い | 答え |
|---|---|---|
| Q47 | 画面の表（NEC・ロゴ・著作権の 3 つが固定）に、日本版にない画面をどう書くか | 番地 0 を「このディスクにはない」とし、フックは飛ばす（推奨案）。`$4C59` は実行で著作権の画面だと [C] になってから入れる |
| Q48 | `intro_skip.max_frames` | 測って北米版と同じ余裕の割合（4000／約 2400）を掛け、丸める（推奨案） |
| Q49 | 試験 | 道具 `--intro-log` と `intro_log_ysjp`（北米版の対照つき）、プレイヤーの試験 `app_intro_ysjp`（推奨案） |
| Q50 | 働き `options menu closed during the opening` | 北米版と同じにする（推奨案）。試験は `--menu-press` |
| Q51 | 実 BIOS の System Card の画面（今までは `--bios` があるとオープニングの早送りは最初から無効：`main.c`） | **Skip intro のとき、BIOS の画面の RUN も自動で押す**（推奨案ではなかった案。System Card 3.0 が RUN を受け付ける時点を実行で確かめる） |

### 19.3 確かめた値 [C]

- 台本のループ `$59B5`（`B2 62 C9 FF`）、メインメニューのルーチン `$494C`（`A9 08 8D BE 2E`）、マスク `$2EBE`：`03_disc_analysis.md` の 5.5。
- 実行（`ys_trace_jp --ram-access`、起動の台本 4000 フレーム。profile を読まない）：
  - 台本のループは bank $80（窓 2）の `$59B5` で `LDA ($62)` を読み、ポインタ $2062/$2063 は `$59AE`・`$59B3`・`$59BC` が書く。→ `bank`・`script`。
  - ボタンのルーチン `$48A1`：`LDA $3A; BEQ; CMP #$FF; BEQ; DEC $3A; …; LDA $2228; STA $39; AND $2EBE; BEQ; SMB0 $24; RTS`（北米版の
    `$48A1` と同じ形、マスクだけ $2EBE）。→ `lock` $203A、`flags` $2024、`hurry` bit 0（03 の [A] が [C] になった）。
  - マスクを書くのは `$48CA`・`$4915`（$0F）と `$494E`（$08、メニュー）：北米版と同じ並び。
- `--intro-log`（19.5）：日本版の台本の画面のフェードは `$4C59`（`18 06 00 00 05 00 00 FF 00`）の 1 つだけ（起動の台本で 657）。北米版の
  著作権 `$4D3D` と同じバイトで、マスクを置く 160 フレーム後（北米版 1459 → 1619、日本版 495 → 657）。その後の画像（680・900）は
  「Copyright © 1987,1988 Falcom / © 1989 HUDSON SOFT」の画面。それより前（450・600）は真っ黒。→ `screens[COPYRIGHT]` = `$4C59`。
  NEC とロゴは 0（日本版にない）。
- System Card 3.0 の画面（BIOS を走らせ、RUN を押す前の 290 フレームの `--ram-access`）：bank $01（窓 6）の `$C8C4` で
  `LDA $222D; CMP #$08; BEQ; CMP #$04; BNE`（290 フレームで 42460 回）。$222D は BIOS の VSync のパッドの読み（`$E4D8`）が書く
  「新しく押されたボタン」。→ `intro_skip.bios_wait_*`。
- `max_frames`：YsIandII_JP の Skip intro は RUN を 4・361・491 で押し（BIOS の画面、著作権、女神の前）、918 でメニューに止まる。
  918 × 4000/2400 = 1530 を百の位で切り上げて **1600**（余裕の割合は設計の値）。
- 北米版の値は 1 つも写していない（同じ番地 $494C・$2062・$203A・$2024 は、日本版のディスクと実行で別に確かめた）。

### 19.4 作ったもの

- `runtime/profile/profile_jp.c`：`k_intro`、`k_intro_skip`。`ys_profile.h`：`YsIntroOp.addr` の 0 の意味、`YsIntroSkipProfile` に
  `bios_wait_bank`・`bios_wait_pc`・`bios_wait_sig`（北米版の profile は変えていない：0＝知らない）。
- `runtime/app/ys_intro.c`：番地 0 の画面を飛ばす。BIOS の待ちループのフック（ディスクの最初のプログラムの前だけ）と
  `ys_intro_bios_known`・`ys_intro_bios_wait`。
- `runtime/app/intro_skip.c`：`intro_init(…, bios)`、`intro_auto_pad(…, bios_wait)`（読み込み中の画面で BIOS が待っていれば RUN）、
  `intro_frame(…, disc_started)`。画面ごとの送り（Skip intro が Off）で実 BIOS のときは、System Card の画面はプレイヤーのもの
  （Enter・I は BIOS に届き、送りの頼みは受けない）で、ディスクの最初のプログラムから働く。
- `runtime/main.c`：早送りの条件を `!bios_path` から `!bios_path || ys_intro_bios_known()` に。北米版の profile は BIOS を知らないので、
  北米版を `--bios` で動かしたときは今までどおり早送りなし。BIOS なしの北米版は同じ動き（`bios` 0、`bios_wait` 0、`disc_started` 1 と同じ）。
- `tools/trace/ys_intro_log.c`（`--intro-log`、両方の版で共通。`pce_trace`・`ys_trace`・`ys_trace_jp`）。
- 試験：`tools/trace/run_intro_log_test.py`（`intro_log_ysjp`）、`tools/app/run_intro_bios_test.py`（`app_intro_ysjp`）、
  `app_tests` の intro（BIOS の 2 つの場合を足した）、`profile_ysjp` の部分の一覧、`FEATURES_OFF`・`BEHAVIOURS_OFF`。

### 19.5 試験の定義と結果（macOS）

- `intro_log_ysjp`（`console`、`jp`）：北米版（BIOS なし、2400 フレーム）の 4 つのフェードと画面（NEC 245、ロゴ 474、著作権 1619、
  RUN の受け付け 1459）、日本版（起動の台本、3000 フレーム）の `$4C59(FF)@657`、著作権 657、メニュー 2923、RUN 495、最初のプログラム 362。
  わざと日本版の著作権の番地を北米版の `$4D3D` にすると `jp: FAILED: copyright = -1, expected 657` で失敗する [C]。
- `app_intro_ysjp`（`console`、`jp`、`--turbo`）：Skip intro（ini の `intro_to_menu=1`）で RUN 4-6・361-362・491-492、918 で停止、同じ RUN の
  記録と同じ状態。画面ごとの送りで BIOS の画面（100）の頼みは受けず、状態は頼みなしと同じ。Esc は 100（プログラム -1）と
  1000（$04）で閉じたまま、5000（$08）で開く。
- `app_tests menu` の intro（`app_menu`、quick）：北米版の確かめはそのまま、BIOS の 2 つの場合を足した。
- T1（`tools/profile_values.py ac31996`）：差 27 件はすべて日本版の intro・intro_skip に新しく入った数。`profile_usa.c` は変えていない。
- 北米版の試験の定義（`app_intro_ys`・`app_menu_intro_ys` など）は変えていない。
- 結果：`scripts/build.sh --test-all`（負荷 8 から 2.9 へ下がる中で）：125 本、失敗 0、走らない 1（`perf_ys`：基準 `build/perf_ref/hle` が
  ない。前と同じ）。北米版の `app_intro_ys`・`app_menu_intro_ys`・`session_ys_*`・`recomp_lockstep_ys*` も合格。本数：`jp` 31 本
  （3C-10 より 2 本多い）、`usa` 82 本。B8-1 は開いたまま（終わりの負荷 2.90）。

### 19.6 未解決・注意

- System Card の画面で RUN を待つループは System Card 3.0（CRC 6D9A73EF）で確かめた。違う BIOS ではコードのバイトが合わず、
  Skip intro は RUN を押さずに上限（1600）で諦めて画面を見せる [A]（試していない）。
- 画面ごとの送りで System Card の画面に 1600 フレームより長くいると、その画面では設定画面が開く（`ys_screen_in_opening` はプログラム -1
  を上限まで「オープニング」とみる）。ディスクが動けばまた閉じる。
- Skip intro の自動の RUN はセッションの記録に残る（北米版と同じ）。
- 日本版の画面ごとの送りで止まるのは著作権の画面だけ（日本版には NEC とロゴの画面がない）。

### 19.7 次

- （On と W3C-10b は**済み**、2026-12-22、20.8。Off で Enter の送りはまだ）ユーザーの確かめ（W3C-11b を macOS で）：`YsIandII_JP.app` で Skip intro を On にして起動し直し、メニューまで飛ぶこと。Off で、
  System Card の画面で RUN を押した後、Enter で著作権の画面まで飛ぶこと。W3C-10b（Resume）もまだ。
- 18.8 の残り：`dialog`（S1 待ち）・`music`（S6 待ち）・`equip`・`launcher_sfx`（オープニングの流れは 19.3 で [C] になったので、
  RUN を押すフレームを確かめやすくなった）、記録 S1・S5・S6、ステートセーブ・ロードの提案。`menu_font` は 3D。
- B8-1：負荷が 2 を下回ったときに `app_prep_ys` を 5 回。

## 20. 3C-12 の結果（2026-12-22、macOS arm64）：`dialog` を入れた（instant dialog が使える。初期値はオフ）

### 20.1 始める前

- 3C-11 はユーザーがコミットした（`bd163d1`）。
- B8-1：1 分の負荷の平均 9.47（5 分 5.13、15 分 3.68）。2 を下回っていないので `app_prep_ys` を測っていない（04 の 17.10 に追記）。
  B8-1 は開いたまま。
- 手元の日本版の記録 4 本（Git の 2 本と、プレイヤーの書き込み先にだけある `session_20261220_182213`・`session_20261221_234146`）を、
  profile を読まない `--ram-access`・`--data-flow` で調べた（読み取りだけ）[C]：
  - 遅い文字：3 本（`20261218_161957`・`20261220_180750`・`20261220_182213`）で、$08 の速度の試験の後の `LDA $2826,X`（$80:5BD2）が
    動く。速度が 0 でないときだけ通る所。→ S1 を待たずに `dialog` を確かめられる。
  - CD のフェードの途中の曲替え：4 本ともない。`$0D` のフェードの後に来るのは読み込み（$0FCC）で、曲の命令はフェードを戻した（$00）
    後。`20261220_180750` の 221.4 秒の `$0D` は、町へ入る場面のもの（絵で見た）。→ `music` は S6 を待つまま。

### 20.2 決めたこと（2026-12-22、ユーザーの回答）

| # | 問い | 答え |
|---|---|---|
| Q52 | 19.7 の残りのどれを先にするか | `dialog`（推奨案） |
| Q53 | この会話の範囲 | `dialog` だけ（推奨案） |
| Q54 | 日本版の `instant_dialog` の初期値（ini に項目がないとき） | **オフ**（推奨案ではなかった案）。北米版はオンのまま。値は profile の `dialog.on_by_default` に置く（コードは版を尋ねない） |
| Q55 | 試験の記録 | 今ある記録（推奨案） |

### 20.3 確かめた値 [C]

- 値は 9.3（03 の 5.6）のもの。`--dialog-log`（`20261218_161957`、18000 フレーム）：遅い区間 5、待ち 1451 回。

| 記録 | フレーム | タスク（X） | 速度 | 場面 |
|---|---|---|---|---|
| `20261218_161957` | 6506-6891、7109-7114 | $09 | $03-$0C | 始まりの船（「私は占い師のサラ。」） |
| 同 | 7526-7720 | $09 | $03 | 絵は見ていない |
| 同 | 12429-12985、13179-13815 | $0C | $03 | 12600 の絵はサラの店の会話。13179 からは見ていない |
| `20261220_180750` | 9368-9735、10199-10363 | $09 | $03-$0C、$03 | 絵は見ていない |

- すべて試験の PC は $5BCD（$08、Ys I）。$5894（$01・$52）と $5BD2（$30、Ys II）は、ディスクのバイトだけで [C]、遅い文字では見ていない。
  フックは PC・バンク・26 バイトがそろわないと働かないので、違っていれば黙って 1 文字ずつのままになるだけ。
- 比べる値は $2092（`limit $92`）：engine の `unit` と同じ番地。
- オンの絵（同じフレーム 6545）：オフは「私は占」まで、オンは「私は占い師のサラ。」の全文。

### 20.4 作ったもの

- `runtime/profile/profile_jp.c`：`k_dialog`。`ys_profile.h`：`YsDialogProfile.on_by_default`。`profile_usa.c`：`on_by_default = 1`
  （今までコードにあった初期値を移しただけ）。
- `runtime/app/ys_dialog.c`・`.h`：`ys_dialog_default()`。`runtime/app/video.c`：初期値の 1 の代わりにこれを読む（2 か所）。
- `CMakeLists.txt`：試験 `dialog_ysjp`、`profile_ysjp` の部分の一覧、`FEATURES_OFF` から `instant dialog` を消した。
- `tools/trace/run_dialog_test.py`：ディスクか BIOS がなければ 77。`tools/app/run_app_start_test.py`：書き足された `instant_dialog` が版の
  初期値か（北米版 1、日本版 0）も見る。
- `package/README_jp.txt`・`README_jp-macOS.txt`：「使えない機能」の一覧が 3B のままだった（3C-5 からの機能も使えないと書いてあった）
  ので、今の状態に直した。

### 20.5 試験の定義と結果（macOS）

- `dialog_ysjp`（`recomp`、`jp`、約 40 秒）：`20261218_161957` の 7600 フレーム。記録のまま：区間 3、待ち 389、消した速度 0。`# dialog 0 1`：
  待ち 0、消した速度 7、ロックステップ一致。`YsIandII_JP` の記録は `instant_dialog=1` で `# dialog 0 1`、0 で行なし。
- わざと壊した値：$08 の PC を北米版の $5BD0 にすると `dialog_ysjp` が失敗（区間 0）。`on_by_default` を 1 にすると `app_start_ysjp` が失敗 [C]。
- T1（`tools/profile_values.py bd163d1`）：差 27 件は、日本版の dialog に新しく入った数と、`video.c` の初期値の 1（2 か所）が
  `profile_usa.c` の 1 つになった分。
- 北米版の試験の `add_test` は変えていない。本数：`jp` 32 本（3C-11 より 1 本多い）、`usa` 82 本。
- 結果：`scripts/build.sh --test-all --package`（負荷 9〜13 の中で、約 33 分）：126 本、失敗 0、走らない 1（`perf_ys`：基準
  `build/perf_ref/hle` がない。前と同じ）。やり直しで通った試験はない。`history` の 10 本は動かしていない。`app_prep_ys` も合格したが、
  負荷が 2 を下回る状態での 5 回ではないので、B8-1 は開いたまま。`dist/YsIandII_JP/`・`dist/YsRecomp/` を作り直した

### 20.6 未解決・注意

- ini にすでに `instant_dialog` があれば、その値が使われる（ユーザーの ini は `instant_dialog=0`）。
- オンにするとゲームの進みが変わる（文字が早く終わる）ので、オフで録った記録をオンで再生すると場面がずれる。記録には `# dialog` が
  残り、再生は録ったときと同じになる（北米版と同じ）。
- Ys II とロード画面（$01）・$52 の遅い文字は、記録 S5 などで見たら確かめる。

### 20.7 次

- ユーザーの確かめ（macOS、`dist/YsIandII_JP/YsIandII_JP.app`）：**済み**（20.8）。残り：Skip intro が Off のとき、
  System Card の画面で RUN を押した後、Enter で著作権の画面まで飛ぶこと（W3C-11b の後半。`app_intro_ysjp` が見るのは、System Card の画面で送りを受けないことまで）。
- 残り：`launcher_sfx`（**済み：3C-13、21 章**。カーソルと決定の効果音の番号 [U]。隠れたコンソールは BIOS なしで動く作り（`launcher_sound.c` の
  `pce_load_cd(p, NULL, …)`）なので、実 BIOS を渡す変更が要る）、`equip`（装備スロット $2C70-$2C72 と装備表 $82:6326 は [C]。
  Adol の絵を取る記録とパレットの確かめ、`tools/equip` の日本版対応が要る）、`music`（記録 S6 待ち）、記録 S5（Ys II）、
  ステートセーブ・ロードの提案。`menu_font` は 3D。
- B8-1：負荷が 2 を下回ったときに `app_prep_ys` を 5 回。

### 20.8 ユーザーの確かめ（2026-12-22、macOS、`dist/YsIandII_JP/YsIandII_JP.app`）

ユーザーが 3 つとも確認できたと報告した（Windows の実機ではまだ [W]）：

| 手順 | 見たもの | 結果 |
|---|---|---|
| W3C-12c（3C-12） | Instant dialog が選べて最初は Off。On で、船の場面のサラの文字が一度に出る | OK |
| W3C-11b のうち On（3C-11） | Skip intro を On にして起動し直すと、タイトルのメニューまで飛ぶ | OK |
| W3C-10b（3C-10） | 戦闘の場面で Esc → Resume を繰り返しても、背景と HUD が戻り、操作できる | OK |

### 20.9 Windows の CI（2026-12-22、`d0b2f23`）

GitHub Actions の `windows-ci`（実行 51050045602、Windows x64、ROM の要らない試験だけ）：**成功**。3C-9／3C-10（`ac31996`）、
3C-11（`bd163d1`）、3C-12（`d0b2f23`）をまとめて push した状態の結果（1 つ前の CI は `9a60526` で成功）。

- 54 本：合格 25、skip 28（合格ではない。ほとんどはディスクと BIOS がないため）、失敗 1（`cpu_huc6280`：参照のデータが Git にない既知の失敗 R21。
  基準 `06b62c6` と `9a60526` でも同じ）。
- 合格したもののうち 3C-12 に関わるもの：`profile_ysjp`（`dialog` がある）、`app_features_ysjp`（無効な機能の一覧）、`app_video`。
- CI では見ていないもの [W]：`dialog_ysjp`（ディスクと BIOS がないと登録されない）、`app_start_ysjp`（skip。初期値がオフか）。
  Windows の実機の W3C-12a〜c は確認待ちのまま。
- 警告 1 種類：`runtime/main.c` の 1872 行、C4457（`k` が関数の引数を隠す）。3C-8c（`9b435e7`）で入った行で、`9a60526` の CI にも出ている。
  直していない。次に `main.c` を触る段で名前を変える。

## 21. 3C-13 の結果（2026-12-22、macOS arm64）：`launcher_sfx` を入れた（ランチャーとオプションメニューの効果音が鳴る）

### 21.1 始める前

- 3C-12 はユーザーがコミットした（`d0b2f23`）。
- B8-1：1 分の負荷の平均 5.77（5 分 5.57、15 分 5.75）。2 を下回っていないので `app_prep_ys` を 5 回測っていない（04 の 17.10 に追記）。
  B8-1 は開いたまま。
- 新しいユーザーの記録 `session_20261222_204039`（プレイヤーの書き込み先だけ、29587 フレーム）を読み取りだけで調べた：フィールドの戦闘と
  セーブで、GAME OVER（S6）も Ys II（S5）もない（600 フレームごとの絵）。CD のフェード `$0D` が 26817 に 1 回あるが、その後に曲の命令
  （$80:425D）はない [C]。→ `music` は S6 を待つまま。

### 21.2 決めたこと（2026-12-22、ユーザーの回答。すべて推奨案）

| # | 問い | 答え |
|---|---|---|
| Q56 | 20.7 の残りのどれを先にするか | `launcher_sfx` |
| Q57 | 見えないコンソールで RUN を押す時点 | 測ったフレームを profile に置く（北米版と同じ仕組み。`ys_intro` のフックは使わない） |
| Q58 | 取り出しに失敗したとき | 無音で続ける（ログに `0 of 3`、ファイルは作らず、次の起動でまた試す） |
| Q59 | 試験 | `app_launcher_ysjp` を変え、番号の試験 `sfx_numbers_ysjp` を足す |

### 21.3 確かめた値 [C]

- 番号：`ys_trace_jp --watch-ram 22E1`（音源ドライバへの頼み）を `session_20261218_161957` で動かした。メニューの操作の 1 フレーム後に鳴る：

| 記録のフレーム | 操作 | 頼まれた番号 | 場面 |
|---|---|---|---|
| 2656、11402、11528、11551 | 上 | $13 | ロードのメニュー、店のメニュー |
| 2456、2590、11594 | I | $12 | 同じ |

  $17 は撃破の効果音（03 の 5.7 の [C]）。「未発売」の音に使うのは PC 版の選び方で、北米版と同じ。
- 音源ドライバ（System Card のバンク 2）は、System Card 3.0 と TurboGrafx 2.0 でバイト単位で同じ（差 0）。→ `$22D0/D1`（曲の表）、
  `$22E1/E2`（頼み）の意味は 3.0 でも同じ。`sfx_flags` $20E7・`sfx_play_mask` $7F は、演奏の機能 $C142 の `LDA $E7; AND #$7F; STA $E7`。
- RUN のフレーム（System Card 3.0、セーブなし、`--watch-ram 22D1`）：4・361・491（19 章の Skip intro が押すフレーム）、メニュー（918）の後の
  940 から 40 フレームごと。ゲームが曲の表をドライバに渡すのは 2332。RUN を 300・657・787・1000 からにしても 2572 で届いた
  （押す時点の少しのずれでは失敗しない）。
- `max_frames`：北米版の余裕の割合（7000／約 3705）を 2332 に掛けた 4406 を、百の位で切り上げて 4500（設計の値）。`settle` 150 と
  `pulse_every` 40・`pulse_len` 6 は PC 側の押し方の設計の値で、日本版の実行（2659 フレームで 3 つとも録れた）で足りることを確かめた。

### 21.4 作ったもの

- `runtime/profile/profile_jp.c`：`k_launcher_sfx`。`profile_usa.c` は変えていない。
- `runtime/app/launcher_sound.c`・`.h`：`launcher_capture_run`・`launcher_capture_start` に BIOS ファイルの引数。使うのは profile の
  `bios->required` が 1 の版だけ（北米版は `--bios` で動かしても、今までどおり C の BIOS で録る。フレームが C の BIOS で測ったものだから）。
- `runtime/main.c`：BIOS のパスを渡す。`--launcher-wav` は、`launcher_sfx` のない版では文を出して終了コード 1（今までは NULL を読んで落ちた）。
- `tools/trace/run_sfx_numbers_test.py`（新）、`tools/app/run_launcher_test.py`（日本版は効果音あり・フォントなし、番号と音の大きさ）、
  `CMakeLists.txt`（`sfx_numbers_ysjp`、`profile_ysjp` の部分の一覧、`FEATURES_OFF` から `launcher sound effects` を消した）。
- `package/README_jp.txt`・`README_jp-macOS.txt`：「使えない機能」から効果音を消した。

### 21.5 試験の定義と結果（macOS）

- `sfx_numbers_ysjp`（`console`、`jp`、約 15 秒）：上の表の 7 つの操作。期待する番号を入れ替えると失敗する [C]。
- `app_launcher_ysjp`（`package`、`jp`、約 20 秒）：1 回目は `3 of 3 (2659 frames)`、`launcher_sfx.bin` は $13 0.10 秒・$12 0.37 秒・$17 0.32 秒、
  2 回目はファイルから。`menu_font.bin` は作らない。わざと System Card の画面の RUN をなくし、押し始めを 4400 にすると
  `0 of 3 (4500 frames)` で失敗し、ランチャーは無音で続く（Q58）[C]。
- System Card の CRC が違うとき：TurboGrafx 2.0 のファイルでも、警告の後に 3 of 3 で録れた [C]。
- 北米版の `launcher_sfx.bin`（0.12・0.37・0.32 秒）と、長さがほぼ同じ [C]。音の聞こえ方はユーザーの確かめ待ち。
- T1（`tools/profile_values.py d0b2f23`）：差 16 件は、すべて日本版の `launcher_sfx` に新しく入った数。
- 北米版の試験の `add_test` は変えていない（`app_launcher_ys` の確かめも同じ）。
- 結果：全試験 127 本（`history` を除く）を、並行できる 112 本（同時 5 本、約 10 分）と、実時間で測る 15 本（単独、約 18 分）に分けて
  動かした。失敗 0、走らない 1（`perf_ys`：基準 `build/perf_ref/hle` がない。前と同じ）。本数：`jp` 33 本（3C-12 より 1 本多い）、`usa` 82 本。
  `history` の 10 本は動かしていない。`app_prep_ys` も合格したが、負荷が 2 を下回る状態での 5 回ではないので、B8-1 は開いたまま
  （終わりの負荷 4.05）。`dist/YsIandII_JP/`・`dist/YsRecomp/` を作り直した（package の 4 本も合格）。

### 21.6 未解決・注意

- 見えないコンソールは、ランチャーを開いている間だけ動く（この機械で数秒）。終わる前にゲームを始めると、次の起動で録り直す（北米版と同じ）。
- 効果音のファイルができれば、オプションメニューでも同じ音が鳴る（北米版と同じ）。
- ログの `Launcher: efeitos do Ys lidos de …` は上流に残っているポルトガル語の文。今回は変えていない。

### 21.7 次

- ユーザーの確かめ（macOS、W3C-13b）。残っている確かめ：Skip intro が Off のとき、System Card の画面で RUN を押した後、Enter で著作権の
  画面まで飛ぶこと（W3C-11b の後半）。
- 残り：`equip`（Adol の絵とパレットの確かめ、`tools/equip` の日本版対応）、`music`（記録 S6 待ち）、記録 S5（Ys II）、
  ステートセーブ・ロードの提案。`menu_font` は 3D。
- B8-1：負荷が 2 を下回ったときに `app_prep_ys` を 5 回。

## 22. 3C-14 の結果（2026-12-22、macOS arm64）：`equip` を入れた（visual equipment が使える。氷の床の上だけ元の絵）

### 22.1 始める前

- 3C-13 はユーザーがコミットした（`3e9799e`）。
- B8-1：1 分の負荷の平均 7.39（5 分 6.92、15 分 6.85）。2 を下回っていないので `app_prep_ys` を 5 回測っていない（04 の 17.10 に追記）。
  B8-1 は開いたまま。
- 手元の記録を読み取りだけで調べた：
  - `session_20261222_214612`（3267 フレーム）：タイトルとロード画面まで。GAME OVER も Ys II もない [C]。
  - **`session_20261218_161957` の完全版（プレイヤーの書き込み先、46941 フレーム）は GAME OVER で終わる** [C]。Git の写しは 43200
    フレーム（遊んでいる途中に写した）で、この場面がない。GAME OVER の画面で RUN を押す前に終わっている。
  - それまでの 5 本では、装備スロットはずっと `FF FF FF`（一度も装備していない）[C]。
- ユーザーが新しく録った `session_20261222_220805`（19074 フレーム）：町で剣と盾を買って装備し、フィールドでセーブし、倒され、
  GAME OVER で RUN を押して再開するまで。`games/ys_jp/sessions/` に写した（ヘッダーは相対パスに書き直した。ボタンとセーブは同じ）。

### 22.2 決めたこと（2026-12-22。推奨案を示し、ユーザーが推奨の手順どおりに録ったので、推奨案で進めた）

| # | 問い | 答え |
|---|---|---|
| Q60 | どれを先にするか | `music`。新しい記録でも曲替えが起きなければ無効のまま（→ 22.3 のとおり起きなかったので、`equip` に進んだ） |
| Q61 | 足りない場面の用意 | ユーザーが 1 本録る（`equip` の絵も入る） |
| Q62 | `music` の試験 | 記録が来たら `cd_pop_ysjp` を `history` に（まだ作っていない） |
| Q63 | 氷の床の絵 | 氷の上だけ元の絵のまま先に有効にし、UNKNOWN と記録する |

### 22.3 `music`：普通のフィールドの GAME OVER では条件が起きない [C]

- 倒れた瞬間に、日本版も CD のフェード `$0D` を始める（`$82:76FC` へ戻る呼び出し。記録の 46437 と、新しい記録の 15879）。
- GAME OVER の後は最後のセーブの場所に戻る。町に戻ると、データの読み込みで曲が止まる（フェードはかかったまま、再生中でない）。
  同じ曲のフィールドに戻ると、曲を流し直さず音量だけを戻す（新しい記録の 17586：`$80:5D73` の `CLA; JMP $E02D`。曲の番号が
  `$319A` と同じとき）。どちらも `$80:425D` を通らない。
- この分岐は北米版にもある（`$80:5CF6`、`$319B`）。北米版で直しが働く 2 か所は、59943（ボス戦の始まり：フェードの直後に別の曲 $11）と
  62075（ボスに倒されて、別の曲 $06 の場所へ戻る）。
- → **S6 の条件を直す**：「フェード中に**別の** CD の曲へ替わる」場面、つまり**ボス戦の始まり**か、**ボスに倒されて RUN を押した後**。
  8.8 の S6（どこかで倒される）では足りない。`music` は無効のまま。

### 22.4 確かめた値 [C]

- スロット $2C70（剣）・$2C71（盾）・$2C72（鎧）：8.6 の [C]。新しい記録で、1 本目の剣を装備した 7789 に $2C70 が $FF→0、1 つ目の
  盾を装備した 10870 に $2C71 が $FF→0。
- 装備表 $82:6326 と両方のゲームの値：03 の 7 章の [C]。
- 主人公の絵：町では VRAM のパターン $180〜$195（フィールドでは $D0〜$E5、再開後は $160〜$175）に 12 枚。剣なし（7000）・剣（8300）・剣と盾
  （11500）の 3 組とも、北米版のディスクから取った 36 枚と全ドット同じ。パレット 13 も同じ。
- 部品の番号の並び：装備の画面を開いたとき（7780）の Ys I のアイコン 15 個（VRAM のタイル $690 から）が、北米版（$670 から）と同じ順で
  全ドット同じ。→ `equip_art.py` の絵の決まりを Ys I でそのまま使える。
- 実行での突き合わせ（`--equip-check`、19074 フレーム）：主人公のスプライトが出る 11521 フレームのうち 11516 が 36 枚のどれか（ほかの 5 は
  場面の読み込み中）、12 の姿勢 × 3 組がすべて出る。スロットの言う組と違うのは 163 フレームで、装備を替えた直後、ゲームが VRAM の絵を
  替えるまでの間。スロットを 1 バイトずらすと、装備のある 4129 フレームのほとんど（4059）で組が違う。

UNKNOWN のまま：

- 氷の床（北米版はパレット 14 と映り込み）：日本版で見ていない [U]。`ice_pal` は新しい定数 `YS_PALETTE_UNKNOWN`、生成した表の氷のデータは 0。
  氷の上のアドルはゲームの元の絵のまま。
- Ys II の部品のアイコン [U]。Ys II の画面は `Ys II framed screen` が無効なので、装備は描かれない。

### 22.5 作ったもの

- `runtime/profile/`：`profile_jp.c` の `k_equip`、`ys_profile.h` の `YS_PALETTE_UNKNOWN`。`profile_usa.c` は変えていない。
- `runtime/app/equip.c`：氷のパレットが UNKNOWN なら読まない。`ys_features.c`・`.h`：働き `equipment on the ice`（`equip.ice_pal`）を足した。
- `tools/equip/equip_frames.py --edition jp`（記録とフレームの表 `OTHER`、氷なし）、`equip_preview.py` の `load_frames`（記録を引数に、
  3 つの実行を同時に）。北米版の `equip_frames.c` は 1 バイトも変わらない（MD5 で確認）。プレビューの HTML は日本版を拒むまま。
- `cmake/ys_edition.cmake`：日本版の `EQUIP generated`（`EQUIP_SESSION`）、ライブラリ `equip_frames_jp`、`equip_check_jp`。ディスクか BIOS が
  なければ今までどおり `equip_none.c`。
- `tools/trace/ys_equip_check.c`・`.h`（新、`ys_trace_jp` の `--equip-check`・`--equip-check-slots`）、`tools/app/run_equip_jp_test.py`（新）。
- `package/README_jp.txt`・`README_jp-macOS.txt`：「使えない機能」を直した。

### 22.6 試験の定義と結果（macOS）

- `equip_c_ysjp`（quick、`jp`、約 6 秒）：C の描き方が Python の決まりと、日本版の 36 枚 × 559 通りで同じ（`--no-ice`）。
- `equip_ysjp`（`console`、`jp`、約 50 秒）：22.4 の突き合わせ、ずらした番地が失敗すること、プレイヤーの絵が Visual equipment の On と Off で
  アドルの大きさの中だけ違うこと。
- T1（`tools/profile_values.py 3e9799e`）：差 12 件は、すべて日本版の `equip` に新しく入った数。
- 北米版の試験の `add_test` は変えていない。
- 結果：全試験 129 本（`history` を除く）を、並行できる 114 本（同時 5 本、9 分 42 秒）と、実時間で測る 15 本（単独、17 分 47 秒）に
  分けて動かした。失敗 0、走らない 1（`perf_ys`：基準 `build/perf_ref/hle` がない。前と同じ）。本数：`jp` 35 本（3C-13 より 2 本多い）、
  `usa` 82 本。`history` の 10 本は動かしていない。`app_prep_ys` も合格したが、負荷が 2 を下回る状態での 5 回ではないので、B8-1 は
  開いたまま（終わりの負荷 3.81）。`dist/YsIandII_JP/`・`dist/YsRecomp/` を作り直した（package の 4 本も合格）。Windows では未確認。

### 22.7 未解決・注意

- ユーザーの日本版の記録（Git の 1 本目）は 43200 フレームのまま。完全版（46941）に替えると、今の試験のフレーム数や数え方に影響するので、
  替えていない。
- この機械のディスクの空きは約 12 GB（使用 99%）。

### 22.8 次

- ユーザーの確かめ（2026-12-22、macOS、`dist/YsIandII_JP/YsIandII_JP.app`）：装備の絵、Visual equipment の Off / On の切り替え
  （W3C-14b）、カーソルと決定の効果音（W3C-13b）を確認した。残っている確かめ：W3C-13b の「未発売」の音（個別には聞いていない）、
  W3C-11b の後半。
- `music`：ボス戦の記録（22.3）。最初のボスとの戦いの始まりと、倒されて RUN を押した後の 10 秒まで。
- 記録 S5（Ys II：`game2_program`、幾何、`tile_m`、Ys II の部品のアイコン）、氷の床の記録（`ice_pal`）、ステートセーブ・ロードの提案。
  `menu_font` は 3D。
- B8-1：負荷が 2 を下回ったときに `app_prep_ys` を 5 回。

### 22.9 3C-14 のコミット後の確認（2026-12-23）

**B8-1**：1 分の負荷の平均 3.97（5 分 5.06、15 分 7.21。8 コア）、少し後で 9.02（ユーザーの node・postgres が動いていた）。2 を下回って
いないので `app_prep_ys` を測っていない（04 の 17.10 に追記）。B8-1 は開いたまま。

**Windows の CI**（`c62cc75`、GitHub Actions の `windows-ci`、実行 51102376369、Windows x64、ROM の要らない試験だけ）：**成功**。

- 54 本：合格 25、skip 28（合格ではない。ほとんどはディスクと BIOS がないため）、失敗 1（`cpu_huc6280`：既知の失敗 R21。基準でも同じ）。
- 合格したもののうち 3C-14 に関わるもの：`profile_ysjp`、`app_features_ysjp`（`equipment on the ice` の行を含む一覧）。
- CI では見ていないもの [W]：`equip_c_ysjp`・`equip_ysjp`（ディスクと BIOS がないと登録されない）。Windows の実機の確認待ち。
- 警告は 1 か所だけ（20.9 と同じ `runtime/main.c` の 1872 行、C4457）。

**新しい記録** `session_20261222_230145`（プレイヤーの書き込み先、20977 フレーム、2 回メニュー）を、写しを使って最後まで調べた [C]：

| 場面 | 結果 |
|---|---|
| ボス戦（フェード中に別の CD の曲へ替わる） | **ない**。`$80:425D` を通るのは 2 回（397、3362）で、どちらも曲が流れていない。フェード `$0D` は 10354（10697 に同じ曲のまま音量だけ戻る）と 13593（町へのデータの読み込みで曲が止まる）だけ |
| Ys II | **ない**。始まったプログラムは $04・$01・$08 だけ（`--screen-log`） |
| 氷の床 | **ない**。300 フレームごとの画像 61 枚は、タイトル、ロード画面、フィールド、町と店だけ |

中身：セーブからフィールドを歩き、敵を 28 体倒し、町で店に寄り、セーブの画面で終わる。`--reward-check`（28 体中 28 体）・
`--engine-check`・`--equip-check`（主人公の絵 15572 フレーム中 15568 が 36 枚のどれか）は 22.4 までの結論と合う。`games/ys_jp/sessions/` には
写していない。→ `music`・S5・`ice_pal` は記録待ちのまま。

**`menu_font` の下調べ**（読み取りだけ）[C]：この記録の 3600（フィールド）・14100（町のメニュー）・20700（町）の日本版の VRAM を
`--dump-state` で取り、北米版で保存された `menu_font.bin`（40 枚）と比べた。タイル 449〜487 と 504 の 40 枚が、3 つとも同じ番号で全ビット同じ。

## 23. 3D-1 の結果（2026-12-23、macOS arm64）：`menu_font` を入れた（メニュー・ランチャー・HUD の NEXT がゲームのフォント）

### 23.1 決めたこと（2026-12-23、ユーザーの回答）

始める前の確認（B8-1、CI、新しい記録）は 22.9。

| # | 問い | 答え |
|---|---|---|
| Q64 | どれを先にするか | `menu_font`（推奨案。記録を待たずに進められる） |
| Q65 | どこに使うか | 北米版と同じ全部：オプションメニュー、ランチャー、HUD の NEXT の数字、報酬の表示（推奨案。共通のコードを変えない） |
| Q66 | 試験 | 新しい `menu_font_ysjp` と、`app_launcher_ysjp` の更新（推奨案） |
| Q67 | ボス戦の記録（`music`） | **しばらく録れない**。`music` は無効のまま置き、次の段はほかの作業から選ぶ |

### 23.2 確かめた値 [C]（北米版の値を写したのではなく、日本版の実行から）

- タイル 449〜487（0〜9、`:`、`/`、A〜C、塗りつぶし、D〜Z の順）：ユーザーの記録 `session_20261222_220805`（19074 フレーム）で、
  **日本版のゲーム自身**が背景マップにこの番号を書いている。北米版の順で読むと `EQUIPMENT`・`INVENTORY`・`STATUS`・`LOAD`・`SAVE`・`SPEED`、
  店の `TALWARL`・`SHORT`・`LONG`・`SMALL`、`SHIELD:`、H.P の `030/030` など 39 語になる。
- 矢印 504：その記録で、選んでいる行（6 つのメニューの行すべて、店の品の行）の左のセルにある。
- CRC32 `AADA7A4C`：この 40 枚がフレーム 1891 で VRAM にそろい、記録の終わりまでの 17184 フレームで変わらない（そろった後、ないフレームは 0）。
  北米版と同じ値＝同じ絵（22.9 の `menu_font.bin` との比較とも合う）。
- フォントはディスクのゲームのデータから VRAM に出る（System Card のものではない）。ソースに入れたのは番号と CRC だけで、絵は入れていない。

### 23.3 作ったもの

- `runtime/profile/profile_jp.c`：`k_menu_font`。`profile_usa.c` と `runtime/app/` は変えていない。
- `tools/trace/ys_font_check.c`・`.h`（新、両方の版で共通）：`--font-check`（プレイヤーと同じ `menu_font_capture` でフォントのあるフレームを数え、
  ゲームがそのタイルで書いた語と、左の矢印を出す）、`--font-check-shift N`（N 枚ずらす。わざとの失敗用）。
- `tools/trace/run_font_check_test.py`（新）、`CMakeLists.txt`・`cmake/ys_edition.cmake`：試験 `menu_font_ysjp`、`FEATURES_OFF` から
  `game font in the menu` を消し、`profile_ysjp` の一覧に `menu_font` を足した。
- `tools/app/run_launcher_test.py`：日本版も `menu_font.bin` ができることを確かめる（「作らない」から変えた）。
- `tools/package/make_package.py`：日本版の `GAME_DATA` に `menu_font.bin` と `launcher_sfx.bin`。後の方は 3C-13 で足し忘れていた
  （Windows で `dist\YsIandII_JP\` を作り直すと消え、次の起動でまた作られるだけ。セーブや設定には影響しない）。
- `package/README_jp.txt`・`README_jp-macOS.txt`：「使えない機能」から消し、ファイルの一覧に 2 つを足した。

### 23.4 試験の定義と結果（macOS）

- `menu_font_ysjp`（`console`、`jp`、約 31 秒）：23.2 の 3 つ（語・矢印・CRC）を日本版の記録で、同じ道具を北米版の記録で（対照）、日本版で
  タイルを 1 枚ずらしたとき一度も見つからないこと。
- `app_launcher_ysjp`：`menu_font.bin` ができること。`app_features_ysjp`：無効な機能は `CD track switch fix` だけ（`1 of 12`）。
- T1（`tools/profile_values.py HEAD`、基準 `c62cc75`）：差 3 件は、すべて日本版の `menu_font` に新しく入った数（449、504、`$AADA7A4C`）。
- 北米版の試験の `add_test` は変えていない（北米版の `pce_trace`・`ys_trace` には `--font-check` のソースが増えた）。
- 目で見た：記録の 6500（crop=fill）で NEXT の数字が GOLD の数字と同じ形。ランチャーの文字もゲームの字形。
- 結果：全試験 130 本（`history` を除く）を、並行できる 115 本（同時 5 本、10 分 23 秒）と、実時間で測る 15 本（単独、17 分 22 秒）に分けて
  動かした。失敗 0、やり直し 0、走らない 1（`perf_ys`：前と同じ）。本数：`jp` 36 本（3C-14 より 1 本多い）、`usa` 72 本（`history` の 10 本を
  足すと 82、変わらず）。`history` の 10 本は動かしていない。`app_prep_ys` も合格したが、負荷 12〜18 の中の 1 回なので B8-1 は開いたまま。
  `dist/YsIandII_JP/`・`dist/YsRecomp/` を作り直した（package の 4 本も合格）。Windows では未確認（W3D-1a・b）。

### 23.5 未解決・注意

- 直した（ユーザーの指示）：`package/README_jp.txt`・`README_jp-macOS.txt` の始めの「今の版は…インタプリタで動きます」は 3C-1（生成 C）から
  古かった [C]。ゲームのコードは置き換え済みで、System Card の待ちの処理など一部だけがインタプリタ（7.3）、と書き直した。続く「追加機能の
  多くは、まだ使えません」も、無効が 12 のうち 1 つだけになったので直した。

### 23.6 次

- ユーザーの確かめ（macOS、W3D-1b）。残っている確かめ：W3C-13b の「未発売」の音、W3C-11b の後半。
- 記録を待つもの：`music`（ボス戦、22.3。しばらく録れない：Q67）、S5（Ys II）、氷の床。
- 記録なしで進められるもの：ステートセーブ・ロードの設計の文書（14.8）、3D の残り（Geargrafx との比較、日本版のセッション試験：3 章）。
- B8-1：負荷が 2 を下回ったときに `app_prep_ys` を 5 回。

## 24. 3D-2 の結果（2026-12-23、macOS arm64）：Geargrafx との比較と、日本版のセッション試験

### 24.1 始める前

- 3D-1 はユーザーがコミットした（`5a65f8f`）。Windows の CI（実行 51252494023、ROM の要らない試験だけ）は**成功**：54 本のうち合格 25、
  skip 28（合格ではない）、失敗 1（`cpu_huc6280`、既知の R21）。22.9 と同じ数。`menu_font_ysjp` は CI では見ていない [W]。
- B8-1：1 分の負荷の平均 7.16（5 分 4.37、15 分 4.79）。2 を下回っていないので測っていない（04 の 17.10 に追記）。
- ユーザーは「3D の残り（Geargrafx との比較と日本版のセッション試験）」で進めると答えた。細部（どの記録を使うか、`# menu` の扱い）は
  聞かずに 24.3 のように決めた。

### 24.2 結果 [C]

本物の CD-ROM² のエミュレータ（Geargrafx 1.8.6）と、System Card 3.0・日本版のディスクで比べた。違いは 0。

| 比べたもの | 範囲 | 結果 |
|---|---|---|
| CPU の命令ごと | 起動の 300 万命令、RUN の後のディスクの読み込み 800 万命令（フレーム 299 から） | 同じ |
| 全フレームの画像と全部の音 | 起動の台本 6000 フレーム | 同じ |
| 同じ | `session_20261218_161957`（43200 フレーム、Ys I の始まりと最初の戦闘） | 同じ |
| 同じ | `session_20261220_180750`（18200 フレーム、`# menu` の 7 行を外す） | 同じ |
| 同じ | `session_20261222_220805`（19074 フレーム、店、装備、GAME OVER） | 同じ |
| 生成 C とインタプリタ（lockstep） | 上の記録 3 本の全部（`# menu` も再生する） | 1186349796・508580991・525883022 命令、同じ |

- 画面の途中で横幅が変わるフレーム（1 回の実行に 1〜5 フレーム）は、今までの北米版と同じ決まりで画像を比べていない（音は比べる）。
- 2 つを合わせると、この範囲では生成 C も Geargrafx と同じと言える。ただし lockstep は `# menu` を再生し、Geargrafx との比較は外すので、
  2 本目のメニューより後は別々の確かめになる。
- 確かめたのは「コンソールとしての動き」だけ。PC 側の機能（crop、滑らかな動きなど）は 3C の試験が見る。Ys II・ボス戦・氷の床は、記録が
  ないので見ていない [U]。

### 24.3 `# menu` の扱い

- `# menu` はオプションメニューの間の音楽（PC 側の働き）で、Geargrafx にはない。外さずに比べると、2 本目は音が 3589、画像が 9457 フレームから
  違った。外すと 18200 フレームすべて同じ。→ 原因はこの行だけ [C]。比較が違いを見つけられることの確かめにもなった。
- `check_session.py` の `without_menu` が、作業フォルダの写しから `# menu` の行だけを外す（元の記録は変えない。ボタンは残す）。外した行数を
  必ず出す。北米版の記録にも働くが、北米版の `session_ys_*` の台本に `# menu` はないので、結果は変わらない。

### 24.4 作ったもの

- `CMakeLists.txt`：試験 9 本（すべてラベル `jp`）。`console`：`trace_boot_ysjp`・`trace_run_ysjp`・`session_boot_ysjp`・`session_fight_ysjp`・
  `session_menu_ysjp`・`session_equip_ysjp`。`recomp`：`recomp_lockstep_fight_ysjp`・`_menu_ysjp`・`_equip_ysjp`。
- `tools/trace/check_session.py`・`run_session_test.py`：`without_menu`。`check_session.py` は、どの版でも `pce_trace` を使う（Ys のオプションを
  使わないので profile を読まない）。それまでは日本版だと、まだない `pce_trace_jp` を探して止まった。これで
  `check_all_sessions.py --edition jp` も動く（5000 フレームに縮めた写し 2 本で確かめた）。
- `tools/trace/README.md`。`runtime/`・profile・PCERecomp は変えていないので、`dist/` は作り直していない。

### 24.5 試験の定義と結果（macOS）

- 試験の一覧を前後で比べた（`ctest --show-only=json-v1`）：140 本 → 149 本。足した 9 本のほかは、定義の違いも消えたものもない。
- 新しい 9 本：同時に動かして 2 分 56 秒、すべて合格。一番長いのは `session_fight_ysjp`（173 秒）。2 回目からは Geargrafx の出力を使い回す。
- 残りの 130 本（`history` を除く）：並行できる 115 本（同時 5 本、9 分 10 秒）と、実時間で測る 15 本（単独、16 分 27 秒）。合格 128、
  skip 1（`perf_ys`：前と同じ）、**失敗 1**（北米版の `app_rhythm_sewer_ys`）。`app_prep_ys` も合格したが、負荷 2 を超える中の 1 回なので B8-1 は
  開いたまま。`history` の 10 本は動かしていない。Windows では未確認（W3D-2）。
- **`app_rhythm_sewer_ys` の失敗**：単独でやり直すと合格した（915 歩、止まり 0）。失敗した回は、リズムが崩れたのではなく、プレイヤーが
  10098 フレームまで行かず 8334 フレーム（約 141 秒）で正常に閉じていた（終了コード 0。クラッシュの報告もない）[C]。測る範囲（9031〜）の前なので
  数が 0 になった。窓を閉じる合図（`SDL_EVENT_QUIT` など）が来たと見られるが [A]、何が送ったかは不明 [U]。この段はゲームのコードを変えて
  おらず、`YsRecomp` は 12-22 にビルドしたもののまま。また起きたら調べる。
- `build/ys_jp_output/` は 1.8 GB になる（北米版の試験と同じ仕組みの、トレースと音の出力。消してもまた作られる）。

### 24.6 次

- ユーザーの確かめ（前から残っているもの）：W3D-1b、W3C-13b の「未発売」の音、W3C-11b の後半。この段で新しく見るものはない。
- 記録を待つもの：`music`（ボス戦、22.3）、S5（Ys II）、氷の床。
- 記録なしで進められるもの：ステートセーブ・ロードの設計の文書（14.8）→ **書いた**：`review_jp/07_savestate_design.md`（2026-12-23、`8ebe55f`）。
  作業は Phase 3E（3E-1〜3E-4、07 の 5 章）とし、Phase 4（統合試験、Windows の実機を含む）の前に行う。結果も 07 に書く（3E-1 は 9 章）。
- B8-1：負荷が 2 を下回ったときに `app_prep_ys` を 5 回。

### 24.7 3D-2 のコミット後の確認（2026-12-23）

- 3D-2（`0a54bd3`）と設計の文書（`8ebe55f`）は、コミットも push も済んでいる：`git ls-remote fork` の `feature/japanese-disc-support` は
  `8ebe55f` で、手元の `HEAD` と同じ [C]。
- **Windows の CI**（`8ebe55f`。3D-2 と一緒に push したので、1 回の実行が両方を含む。実行 51314060937、Windows x64、ROM の要らない試験だけ）：
  **成功**。60 本：合格 25、skip 34（合格ではない。ディスク・BIOS・`gg_cdinfo` がないため）、失敗 1（`cpu_huc6280`：既知の失敗 R21。基準でも
  同じ）。新しい失敗、消えた試験、合格から skip に変わった試験はない。
- 警告は 1 か所だけ（22.9 と同じ `runtime/main.c` の 1872 行、C4457）。
- 24.1（54 本、skip 28）より 6 本多いのは、3D-2 の `trace_boot_ysjp`・`trace_run_ysjp`・`session_{boot,fight,menu,equip}_ysjp`。どれも CI では
  ディスクがなく skip なので、**Windows で Geargrafx と比べた結果はまだない** [W]。`recomp_lockstep_{fight,menu,equip}_ysjp` は、ディスクが
  ないと登録されない。Windows の実機の確認待ち（W3D-2）。
- B8-1：1 分の負荷の平均 6.23（5 分 5.99、15 分 6.01、8 コア）。2 を下回っていないので測っていない（04 の 17.10 に追記）。
