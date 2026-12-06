# Phase 3C の計画：日本版のディスクの地図、生成 C、profile の部分を入れて機能を有効にする

作成：2026-12-06（Opus 5.5、macOS arm64）。状態：**計画のみ。まだ実装していない。**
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
| 3C-4 | `music` | menu music | `MUSIC_PC` $425D、`MUSIC_FADE_PC` $4260 [C]（5.4） | — |
| 3C-5 | `fade` | smooth fades | 命令列は [C]。`RAM_COLORS` $3C00、$221F、$2220、$2223 は [A] → 3C-2 で [C] にしてから | — |
| 3C-6 | `screen` | （crop の一部、働き「オープニングの間は設定画面を開かない」は `intro_skip` も要るので 3D） | `BOOT_PC`・`LOADER_PC`（JSR 先 $417E）[C]。プログラム $01・$04 の役割は [A]、画面の幾何は [U] | 幾何が [U] の間は crop を有効にしない |
| 3C-7 | `windows`、`scroll` | 働き「torn window fix」「late scroll split fix」「item window …」 | フックは [C]（5.2、5.3）。RAM $203E-$2043、$33C5-$33C6、$2C30 などは [A] → 3C-2 | 「分割へ戻す」は日本版の行に自分のシグネチャ（JSR `20 AE 53`、R2-5） |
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
| B8-1 | `app_prep_ys`（04 の 17.9・17.10） | 負荷が 2 を下回るとき、または Windows の実機 |
| R2-2 | RAM の帯の境界と例外 | 3C-2 |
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
