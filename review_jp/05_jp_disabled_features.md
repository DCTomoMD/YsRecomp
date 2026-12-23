# 日本版で無効な機能と働き（E7）

- 作成日：2026-12-06（Phase 3B-8）。対象：`YsIandII_JP`（profile は `runtime/profile/profile_jp.c`）。
- 名前の注意：`review_jp/05_phase3a_plan.md`（Phase 3A の計画と結果）とは別の文書。番号が同じなので、参照するときはファイル名で書く。
- 表記：[C] 確認済み、[A] 推測、[U] 不明。**日本版の値は本書に書かない**（`03_disc_analysis.md` を参照する）。
- 目的：作業規則 v2 の 10（「日本版で無効になった機能は、ログと文書に必ず残す」）の文書の側。ログの側は `ys_profile_report()`
  （起動時）と `--features`。両者が一致することは試験で確かめる（4 章）。

---

## 1. しくみ（3B-3、3B-4、3B-6、3B-8）

- `runtime/app/ys_features.c` の表が「機能 → 読む profile の部分」を持つ。部分が 1 つでも NULL なら、その機能は無効。
  コードは版を尋ねない（`tools/check_layers.py` の規則 7）。
- 無効な機能は、二重に止まる。
  1. `main.c` の `app_features_clamp` が設定を 0 にする（ini・引数・メニューのどれで 1 にしても）。
  2. 各モジュールの入口が、自分の部分が NULL なら何もしないで返す（`04_phase3b_plan.md` の 12.2）。守りが抜けると、
     `app_boot_ysjp` が落ちる（12.3 で確かめた）。
- オプションメニューでは、無効な項目は灰色の `Off` で、矢印が飛ばす（`app_menu_unavailable`、試験 `app_menu_disabled`）。
- 設定の項目のない働き（`YsBehaviour`）も、同じ形で部分を持つ。ログの行は `behaviour`。12 の機能の件数には数えない。
- ini（3B-8、B5-3）：無効な機能の項目は、ini に**書き足さない**（4.2）。

---

## 2. 12 の機能（日本版の状態、[C]：今の profile と `ys_features.c` の表から）

| 機能（ログの名前） | 設定の項目（ini） | メニュー | 読む部分（この順で調べる） | 日本版で最初に足りない部分 | 日本版 |
|---|---|---|---|---|---|
| `smooth motion` | `smooth_motion` | 使える | engine, common, windows, scroll, screen | — | **使える**（2026-12-20、Phase 3C-8b。engine の歩く者と手前のセルの RAM は実行のデータの流れで [C]、組んだスプライトの一覧が VDC の表と全フレームで一致：`06_phase3c_plan.md` の 15 章、試験 `engine_flow_ysjp`。プレイヤーで Adol がふつうに歩く場面は 1.6 の速さどおり、止まり 0：試験 `app_rhythm_ysjp`） |
| `crop` | `crop`, `hud_background` | 使える | screen, panel, windows | — | **使える**（2026-12-20、Phase 3C-8c。パネルの最大 HP・次のレベルの RAM とタイルは、ゲームがパネルに書くものから [C]：`06_phase3c_plan.md` の 16 章、試験 `panel_flow_ysjp`。frame の絵は北米版と地図の外が画素まで同じ：`app_crop_ysjp`。HUD の NEXT の数字は、`menu_font` を入れた 3D-1（2026-12-23）からゲームのフォント（北米版と同じ）。日本版の Ys II（$30）の画面は働き `Ys II framed screen` として無効：3 章。M.P のタイル `tile_m` は UNKNOWN（Ys II だけ）） |
| `smooth fades` | `smooth_fades` | 使える | fade | — | **使える**（2026-12-20、Phase 3C-5。色の RAM $3C00 は実行のデータの流れで [C]：`06_phase3c_plan.md` の 11 章、試験 `fade_log_ysjp`）。枠とパネルをフェードに合わせて暗くする部分（働き `border and panel follow the map fade`、3 章）も、3C-8a から Ys I とロード画面で働く |
| `visual equipment` | `visual_equipment` | 使える | equip | — | **使える**（2026-12-22、Phase 3C-14。スロットと絵は実行の突き合わせで [C]、絵 36 枚とアイコンの並びは北米版と同じ [C]：`06_phase3c_plan.md` の 22 章、試験 `equip_c_ysjp`・`equip_ysjp`）。氷の床の上では元の絵（働き `equipment on the ice`、3 章）。Ys II の画面では描かれない（`Ys II framed screen`） |
| `instant dialog` | `instant_dialog` | 使える | dialog | — | **使える**（2026-12-22、Phase 3C-12。初期値はオフ（北米版はオン）：profile の `dialog.on_by_default`、ユーザーの決定。値はディスクの上で [C]、Ys I（$08）の遅い文字は記録で確かめた：`06_phase3c_plan.md` の 20 章、試験 `dialog_ysjp`。Ys II（$30）と $01・$52 の場所はディスクのバイトだけで、実行ではまだ見ていない） |
| `reward popups` | `reward_popups` | 使える | reward, common, engine, panel, windows | — | **使える**（2026-12-20、Phase 3C-9。フックの PC・バンク・コードのバイトは `03_disc_analysis.md` の 5.7 の [C]、撃たれた歩く者の RAM は撃破のコードの `LDX $22` と実行（撃破のフレームに HP が 0 になったただ 1 体）で [C]：`06_phase3c_plan.md` の 17 章、試験 `reward_check_ysjp`。プレイヤーで記録の 47 回の撃破すべてにポップアップが出る：`app_crop_ysjp`。Ys I の画面だけ：Ys II は `Ys II framed screen` が無効なので出ない。Ys II のフックの行はディスクのバイトだけで、実行ではまだ見ていない） |
| `enemy bars` | `enemy_hp_bars` | 使える | engine, common, panel, windows | — | **使える**（2026-12-20、Phase 3C-8c。HP と最大 HP は 3C-8b で [C]、パネルは 3C-8c で [C]。プレイヤーで記録の戦闘にバーが出る：試験 `app_crop_ysjp`。Ys I の画面だけ：Ys II は `Ys II framed screen` が無効なので出ない） |
| `intro skip` | `intro_to_menu` | 使える | intro, intro_skip, screen | — | **使える**（2026-12-22、Phase 3C-11。台本のループ・メニューのルーチン・マスクは `03_disc_analysis.md` の 5.5 の [C]、lock・flags・hurry は実行（`--ram-access`、ボタンのルーチン $48A1）で [C]。日本版の台本の画面のフェードは著作権の画面の 1 つだけ（NEC とロゴの画面はない）。実 BIOS の System Card の画面で RUN を待つループも profile に入れ、Skip intro はそこでも RUN を押す：`06_phase3c_plan.md` の 19 章、試験 `intro_log_ysjp`・`app_intro_ysjp`。画面ごとの送り（Enter）は、System Card の画面では働かず（RUN はプレイヤーが押す）、ディスクが動き出してから働く。日本版の送りの止まる画面は著作権の画面だけ） |
| `CD track switch fix` | なし | — | music | music | 無効（ゲームが CD のフェードの途中で曲を替えるとき、前の曲を命令まで消さない。北米版の GAME OVER の雑音（`cd_pop_ys`）が日本版では残りうる [A]。値はディスクと起動で確かめた [C] が、フェード中の曲替えのある記録がなく試験が作れない：`06_phase3c_plan.md` の 10 章） |
| `launcher sound effects` | なし | — | launcher_sfx | — | **使える**（2026-12-22、Phase 3C-13。番号 $13・$12 は、記録でメニューの操作の 1 フレーム後に鳴ることから [C]。見えないコンソールをユーザーの BIOS ファイルで動かし、`launcher_sfx.bin` を作る：`06_phase3c_plan.md` の 21 章、試験 `sfx_numbers_ysjp`・`app_launcher_ysjp`） |
| `game font in the menu` | なし | — | menu_font | — | **使える**（2026-12-23、Phase 3D-1。タイル 449〜487 と 504 は、ゲームが記録の中でこの番号を使ってメニューや装備の名前を書くことから [C]。`menu_font.bin` を作る：`06_phase3c_plan.md` の 23 章、試験 `menu_font_ysjp`・`app_launcher_ysjp`） |
| `disc check` | なし | — | disc | — | **使える**（数値の指紋。`title` は NULL：画面に出すゲームの名前は identity から） |

- 日本版の起動時のログ（と `--features`）は、上の「無効」の 1 行。件数の行は `--features` だけが出す
  （`profile jp: 1 of 12 features disabled`。3C-5 で `smooth fades` が使えるようになるまでは 11、3C-8b で `smooth motion` が
  使えるようになるまでは 10、3C-8c で `crop`・`enemy bars` が使えるようになるまでは 9、3C-9 で `reward popups` が使えるように
  なるまでは 7、3C-11 で `intro skip` が使えるようになるまでは 6、3C-12 で `instant dialog` が使えるようになるまでは 5、
  3C-13 で `launcher sound effects` が使えるようになるまでは 4、3C-14 で `visual equipment` が使えるようになるまでは 3、
  3D-1 で `game font in the menu` が使えるようになるまでは 2）。
- 北米版はすべての部分があるので、起動時には何も出ず、`--features` は `profile usa: 0 of 12 features disabled` だけ [C]。
- 訂正（2026-12-20、Phase 3C-4）：3B-4 から 3C-3 までは、この機能を `menu music`（オプションメニューを開いている間に CD の音楽を
  鳴らし続ける）と書いていたが、誤りだった [C]。`app/ys_music.c` がしているのは、上の表の「前の曲を消す」こと。メニューの間の
  CD の音楽（`main.c` の `menu_music_feed`）は profile を読まないので、日本版でも働く（試験 `app_cd_menu_music_ysjp`：日本版の
  ディスクの音楽のトラックで北米版の `app_cd_menu_music` と同じ確かめ）。名前（ログ、`FEATURES_OFF`、`YS_FEATURE_CD_SWITCH_FIX`）
  を変えた。件数（12）は同じ。

---

## 3. 設定の項目のない働き（`YsBehaviour`、8 つ。日本版で無効は 2 つ）

| 働き（ログの名前） | 読む部分 | 日本版で最初に足りない部分 | 北米版でしていること | 日本版で起きること | 入れた段 |
|---|---|---|---|---|---|
| `options menu closed during the opening` | screen, intro_skip | —（3C-11 まで intro_skip、3C-8a まで screen） | オープニングの間は Esc で設定画面を開かない（`ys_screen_in_opening`） | **働く**（2026-12-22、Phase 3C-11。System Card の画面とオープニングの間は開かない：試験 `app_intro_ysjp`。System Card の画面に 1600 フレーム（`intro_skip.max_frames`）より長くいると、その画面では開く） | 3B-6 |
| `torn window fix` | windows | — | ゲームのウィンドウの中で、フレームの途中で書き換わった画像を、フレームの終わりの姿に直す（`fix_torn_window`） | **働く**（2026-12-20、Phase 3C-7。windows の RAM は実行のデータの流れで [C]、直しあり・なしの絵の比べで同じ欠陥が出て直ることを確かめた：`06_phase3c_plan.md` の 13.4、13.7） | 3B-8 |
| `late scroll split fix` | scroll | — | ゲームが遅れて切り替えたスクロールを、ゲームが望んだ値で描き直す（`fix_scroll`） | **働く**（3C-7。scroll の RAM は [C]。遅れた切り替えは日本版の記録でも 2 回起きた [C] が、そのフレームで絵は変わらなかった：13.7） | 3B-8 |
| `late frame fix` | engine, common | — | 遅れたフレームで、繰り返しのスプライトの一覧の代わりに、コンソールが出さなかった一覧で描く（`motion_fix_late`。滑らかな動きがオフでも） | **働く**（2026-12-20、Phase 3C-8b。engine と common を入れた。日本版の記録でも遅れたフレームが起き、一覧を差し替えた（111 回）：`06_phase3c_plan.md` の 15.8） | 3B-8 |
| `item window in front of the portrait` | windows | — | 会話の肖像の前にアイテムのウィンドウを描く（`fix_window`） | **働く**（3C-7。窓の上のスプライトが前に出なくなる：13.7） | 3B-8 |
| `border and panel follow the map fade` | screen | screen | ゲームの画面（プログラム $08・$30）で、マップのフェードの段階に合わせて枠とパネルも暗くし、閃光で白くする（`crop_frame` の `darken`・`whiten`、`main.c` の用意。crop の設定によらない） | **働く**（2026-12-20、Phase 3C-8a。Ys I（$08）とロード画面（$01）だけ。幾何 `YS_IMG_*` が日本版の絵に合うことを全フレームで確かめた [C]、マップの中は変わらない：`06_phase3c_plan.md` の 14 章）。Ys II は次の行 | 3C-6 |
| `Ys II framed screen` | screen, screen.game2_program | screen.game2_program | Ys II のゲームの画面（$30）を、枠のある画面として扱う（`ys_screen_layout`。crop、枠とパネルのフェード、画面の種類を見る装備・バー） | Ys II の画面は枠のない画面として扱われる：crop が使えるようになっても Ys II では切らず、枠とパネルはゲームのとおり明るいまま [C]（コード）。$30 が Ys II のプログラムなのは [C]（03 の 5.4）だが、その画面の幾何を記録で見ていないため（記録 S5 を待つ。`06_phase3c_plan.md` の 14 章） | 3C-8a |
| `equipment on the ice` | equip, equip.ice_pal | equip.ice_pal | 氷の床の上でも、アドルと映り込みに装備を描く（`equip_ice`） | 氷の上のアドルはゲームの元の絵のまま。氷の床を日本版でまだ見ていない（`YS_PALETTE_UNKNOWN`） | 3C-14 |

- 「日本版で起きること」の [A]：3B-8 では、コードを読んで「直しが何もしない」ことを確かめただけ（入力の記録が空のとき、
  4 つの直しは最初の判定で 0 を返す [C]）。日本版のゲームに、北米版と同じ画像の欠陥が出るかどうかは確かめていない [U]。
  確かめるのは、部分を入れる 3C。
- 3C-7（2026-12-20）：`torn window fix`・`late scroll split fix`・`item window in front of the portrait` を有効にした（上の表）。
  残る無効な働きは 3 つ（ログの `behaviour` の行と `BEHAVIOURS_OFF` が一致：`app_features_ysjp`）。
- 4 つの直しのコードは変えていない（ログに出すだけ）。
- 3C-8a（2026-12-20）：`border and panel follow the map fade` を有効にし（Ys I とロード画面）、`Ys II framed screen` を足した。
  `options menu closed during the opening` の最初に足りない部分が intro_skip になった。無効な働きは 3 つのまま。
  `screen.game2_program` は profile の部分ではなく、screen の中の 1 つの値（`YS_PROGRAM_UNKNOWN`）で、`ys_features.c` が部分と同じ形で調べる。
- 3C-8b（2026-12-20）：engine と common を入れ、`late frame fix` を有効にした。無効な働きは 2 つ（`options menu closed during the
  opening`、`Ys II framed screen`）。
- 3C-8c（2026-12-20）：panel を入れた。働きの行は変わらない（2 つ）。`Ys II framed screen` が無効な間は、Ys II の画面で crop・
  enemy bars・枠のフェードが働かない（同じ行に含まれる）。
- 3C-9（2026-12-20）：reward を入れた（`reward popups` が使える）。働きの行は変わらない（2 つ）。Ys II の画面ではポップアップも
  出ない（`Ys II framed screen` の行に含まれる）。
- 3C-11（2026-12-22）：intro と intro_skip を入れた（`intro skip` が使える）。`options menu closed during the opening` が働き、
  無効な働きは 1 つ（`Ys II framed screen`）。無効な機能は 5 つ（visual equipment、instant dialog、CD track switch fix、
  launcher sound effects、game font in the menu）。
- 3C-12（2026-12-22）：dialog を入れた（`instant dialog` が使える）。働きの行は変わらない（1 つ）。無効な機能は 4 つ（visual equipment、
  CD track switch fix、launcher sound effects、game font in the menu）。
- 3C-13（2026-12-22）：launcher_sfx を入れた（`launcher sound effects` が使える）。働きの行は変わらない（1 つ）。無効な機能は 3 つ
  （visual equipment、CD track switch fix、game font in the menu）。
- 3C-14（2026-12-22）：equip を入れた（`visual equipment` が使える）。働き `equipment on the ice` を足し、日本版では無効。無効な機能は
  2 つ（CD track switch fix、game font in the menu）、無効な働きは 2 つ（Ys II framed screen、equipment on the ice）。
- 3D-1（2026-12-23）：menu_font を入れた（`game font in the menu` が使える）。働きの行は変わらない（2 つ）。無効な機能は 1 つ
  （CD track switch fix）。

---

## 4. ログと文書が一致することの確かめ方（E7）

### 4.1 試験

| 試験 | ROM | 確かめること |
|---|---|---|
| `app_features_ysjp`（quick） | 不要 | `YsIandII_JP --features` の行が、`CMakeLists.txt` の `FEATURES_OFF`（2 行）と `BEHAVIOURS_OFF`（2 行）にちょうど一致する（多くても少なくても失敗）。この 2 つの一覧は、本書の 2 章と 3 章の「無効」の行と同じ |
| `app_features_ys`（quick） | 不要 | 北米版は 0 件。期待値は 3B の前と同じ |
| `app_menu_disabled`（quick） | 不要 | 灰色の項目を矢印が飛ばす |
| `app_start_ysjp`（quick） | 日本版と BIOS | 起動時のログに出た無効な機能の設定の項目が、ini にない（3B-8、4.2） |
| `app_boot_ysjp`（console） | 日本版と BIOS | NULL の部分を読みに行かない（守りが抜けると落ちる） |

### 4.2 ini（B5-3、3B-8）

- 前：`app_load_settings` が足りない項目をすべて既定値で書き足していた。日本版の ini には `smooth_motion=1` などが残り、
  実際の動き（`app_features_clamp` で 0）と違って見えた。
- 今：使えない機能の項目（2 章の「設定の項目」の列）は、ini に**もとからなければ**書き足さない（`main.c` の
  `k_feature_keys`、`config_remove`）。すでに書いてある値は消さない。3C で部分が入って機能が使えるようになれば、次の起動で
  既定値が書き足される。
- オプションメニューで設定を変えたときは、今までどおりすべての項目を書く（無効な機能は 0）。この 0 は、3C で機能が使える
  ようになったあとも残る（使う人がメニューで 1 にする）。
- 北米版はすべての機能が使えるので、何も変わらない（`app_start_ys` などの北米版の試験の期待値は同じ）。

---

## 5. 洗い出し（B6-3、2026-12-06）

方法：`g_ys_profile.<部分>` を読むコード（`runtime/`、`tools/trace/`、`tests/`）をすべて拾い、そのコードを呼ぶところが、機能の
設定で止まるか、`YsBehaviour` にあるかを 1 つずつ見た [C]。

| 部分を読むファイル | 部分 | 呼ばれ方 | 分類 |
|---|---|---|---|
| `app/motion.c`（`ys_engine.c` の一覧を使う）、`app/ys_engine.c` | engine, common | フック。一覧は滑らかな動き・HP バー・ポップアップ・遅れたフレームの直しが使う | 機能（smooth motion ほか）＋働き（late frame fix） |
| `app/ys_windows.c` | windows | フック。ウィンドウはクロップ・滑らかな動き・2 つの直しが使う（`PCE_RING_LOG` の記録は開発用） | 機能（crop ほか）＋働き（torn window fix、item window in front of the portrait） |
| `app/ys_scroll.c` | scroll | フック。スクロールは滑らかな動きと遅れたスクロールの直しが使う | 機能（smooth motion）＋働き（late scroll split fix） |
| `app/ys_screen.c` | screen, intro_skip | 画面の種類はクロップ、オープニングの判定は設定画面の鍵 | 機能（crop）＋働き（options menu closed during the opening、border and panel follow the map fade、Ys II framed screen） |
| `app/ys_intro.c`、`app/intro_skip.c` | intro, screen, intro_skip | オープニングの早送りとメニューへの直行 | 機能（intro skip） |
| `app/ys_fade.c` | fade | ゲームのフェードの読み取り。滑らかなフェードとクロップが使う | 機能（smooth fades、crop） |
| `app/fade.c` | equip | 装備の色をフェードに合わせる | 機能（visual equipment。`equip` が NULL なら装備の色を扱わない） |
| `app/equip.c` | equip | 装備の絵 | 機能（visual equipment） |
| `app/ys_dialog.c` | dialog | 文字の一括表示 | 機能（instant dialog） |
| `app/ys_reward.c` | reward, common | 撃破のポップアップ | 機能（reward popups） |
| `app/ys_panel.c`、`ys_panel.h` | panel | HUD の読み取り。クロップと HP バー | 機能（crop、enemy bars） |
| `app/ys_music.c` | music | フェード中の曲替えで前の CD の曲を消す（`CdAudio.pc_mute`） | 機能（CD track switch fix） |
| `app/launcher_sound.c` | launcher_sfx | ランチャーの効果音 | 機能（launcher sound effects） |
| `app/menu_font.c` | menu_font | メニューのゲームのフォント | 機能（game font in the menu） |
| `app/disc_id.c` | disc | ディスクの確認 | 機能（disc check。日本版は使える） |
| `main.c`、`app/launcher.c`、`app/session_edition.c`、`app/ys_features.c` | identity | 名前・ini・ランチャーの文・セッションの版・ログ | 版の名前（日本版にある。無効にならない） |
| `main.c`、`app/bios_file.h` | bios | BIOS 必須の流れ | 版の方針（日本版にある） |
| `tools/trace/ys_trace_ext.c`、`ys_actors.c` | engine, common, dialog, equip, panel, windows, trace | トレースツールだけ（プレイヤーではない） | 対象外：北米版のトレースツール。日本版の `ys_trace_jp`（`tools/trace/ys_trace_jp.c`）は profile を読まない `--ram-access` と、dialog を読む `--instant-dialog`・`--dialog-log`（`ys_dialog_log.c`。dialog が NULL なら何も認めない）、music を読む `--music-log`（`ys_music_log.c`。music が NULL なら何も認めない）、fade・screen・scroll・windows を読む `--fade-log`・`--screen-log`・`--scroll-flow`・`--windows-flow`（3C-5〜3C-7）、profile を読まない `--data-flow`（`ys_data_flow.c`）と engine・common を読む `--engine-check`（`ys_engine_check.c`。engine が NULL なら終了コード 1、3C-8b）だけ（3C-2〜3C-8b） |
| `tests/profile/profile_check.c` | identity, bios, disc | profile の形の試験 | 対象外 |

- 結果：設定の項目のない働きで、部分が NULL だと黙って止まるものは、B5-6 のほかに 4 つ（3 章の 3B-8 の行）。どれも
  `YsBehaviour` に足した（2026-12-06 のユーザーの決定）。ほかはすべて 12 の機能のどれかで止まる。
- ほかに見つけたこと：オープニングの早送りのキー（`intro_skip.c`）は設定の項目を持たないが、`intro skip` の機能と同じ部分
  （intro_skip）で止まり、ログの `intro skip` の行で分かるので、働きの表には足さなかった（2 章の表に書いた）。
- profile に入っていない値（コードに残した値）は、本書の範囲外：`05_phase3a_plan.md` の 14.2。

---

## 6. 部分を足すとき（3C 以降）

1. `profile_jp.c` に部分を入れる（値は `03_disc_analysis.md` などで [C] のものだけ）。
2. その部分で使えるようになった機能を、`CMakeLists.txt` の `FEATURES_OFF`・`BEHAVIOURS_OFF` から消す（`app_features_ysjp`）。
3. 本書の 2 章・3 章の行を「使える」に替え、確かめた方法を書く。
4. 新しく profile を読むコードを足したら、`ys_features.c` の表（機能か働き）と、モジュールの入口の守りの両方を足す
   （CLAUDE.md の profile 層の節）。
