# YsRecomp — Ys Book I & II recompiled for PC (built on PCERecomp)

## Two projects

- **This folder (`D:\Projetos\YsRecomp`)**: the PC version of Ys (runtime/app, `main.c`, disc map, sessions, game tests,
  package). Paths in this file are relative to it unless they start with `PCERecomp/`.
- **`D:\Projetos\PCERecomp`**: the emulated console (`runtime/{cpu,pce,cd,bios,util}`), the recompiler (`tools/recomp`),
  the generic trace tools (`tools/trace`, `tools/cd`, `tools/reference_trace`), `docs/hardware` and `reference/`.
  The CMake here includes it (`PCERECOMP_DIR`: submodule `external/PCERecomp` or the sibling folder); Python scripts find
  it through `tools/pcerecomp_dir.py`. It builds and tests on its own: `..\PCERecomp\build.ps1 -Test`.
- The old repository (`D:\Projetos\pce_recomp`) is archived (it keeps the full Portuguese history, `docs/historico.md`).
  Both new ones go to the user's personal GitHub. **The AI never commits nor runs `git init` in them**: at the end of each
  step, give the user the commands to commit in both folders.

## Goal

Read the binary code of PC Engine / TurboGrafx-16 games and generate C code that, compiled with a runtime, runs the game
natively on PC (Windows). The generated C mimics the CPU instruction by instruction: it need not be readable, it must be
**correct**.

- Final target: an **enhanced PC version of *Ys Book I & II*** (CD-ROM²). The player only points at the bin/cue folder,
  **no BIOS file** (System Card routines rewritten in C). Enhancements: options menu, XInput, >60 FPS (smooth motion),
  border crop (Fill/Wide/HUD), smooth fades, CRT, equipment visible on Adol, instant dialog, launcher.
- During development the real BIOS also runs (`--bios`), as a reference checked against Geargrafx.

## About the user (important)

- Web developer; **does not write this project's code** (the AI writes everything). Does not know assembly, graphics or
  console hardware. **Speaks Portuguese: always talk to the user in Portuguese**, in plain language. Code, comments,
  docs and commit messages are in English.
- Role: set goals, run the game, describe what was seen, approve milestones.
- When a task is done, tell **exactly what to run and what should be seen**.

## Work rules

1. **Nothing moves forward without automatic verification.** Every milestone ends with a test that proves it works.
2. **Do not invent hardware details.** Check `PCERecomp/docs/hardware/INDEX.md` and `PCERecomp/reference/Geargrafx/src/`;
   if it is not there, tell the user and get the documentation first. Geargrafx is GPL-3: reference only, never copy.
3. **Small milestones.** One `docs/ROADMAP.md` step at a time; update its status at the end.
4. **Never version ROMs, ISOs, BIOS or code generated from them.**
5. One commit per milestone that passes the tests (made by the user, with the commands the AI gives).
6. Correctness before performance.
6b. **Complete solutions, no guessing or hacks** (user directive): every game quirk is solved by reading from the game
   itself what it does (hooks, disassembly, RAM), not by recognizing it in the image or patching case by case.
7. **Token economy:**
   - One conversation per milestone: when a milestone is done (commit commands given), say it is time for a new
     conversation and **always** give the ready-to-paste prompt (in Portuguese). Default: "Leia o CLAUDE.md e o
     docs/ROADMAP.md. Próximo passo: o primeiro marco ainda não concluído. Antes de programar, faça de uma vez as
     perguntas de decisão que precisar. Siga as regras de economia de tokens do CLAUDE.md. Ao terminar: rode os testes do
     grupo certo, atualize o roadmap e o docs/devlog.md, me dê os comandos do commit, me diga exatamente o que rodar e o
     que devo ver/ouvir, e me dê o prompt para a próxima conversa." Everything the next one needs must be in CLAUDE.md,
     ROADMAP.md or `docs/`.
   - Before investigating, look in `docs/` and ROADMAP.md for what was already found. Finished milestones: one or two
     lines each in `docs/devlog.md` (grep it, don't read it whole).
   - Prefer Grep and reading excerpts (offset/limit) over whole files; never re-read a file just edited.
   - Images: look as little as possible; use contact sheets (`PCERecomp/tools/trace/contact_sheet.py`) and numbers
     (`lit_pixels.py`, CRCs, `--hashes`) before opening PNGs.
   - Command output always filtered (tail/grep/Select-String), never the whole log.
   - Ask decision questions BEFORE programming.
   - Text with backslashes: only via Edit/Write (or a Python script written with Write), never via shell heredoc/sed.
   - Never rewrite files with PowerShell 5.1 `Get-Content`/`Set-Content`: it breaks UTF-8. Use Edit/Write or Git Bash `sed`.
   - `LNK1104`/.exe locked in `build\Release` may be the antivirus (Kaspersky) holding the file: find out who holds it,
     don't touch the antivirus.

## Where things are

| What | Where |
|---|---|
| Recompiler (Python) | `PCERecomp/tools/recomp/` |
| Console runtime (CPU, video, sound, CD, BIOS in C) | `PCERecomp/runtime/` |
| PC version (settings, disc, volumes, menu, intro, window) | `runtime/app/`, `runtime/main.c` |
| Game config, generated C (not versioned), recorded sessions | `games/ys/` (`disc.toml`, `sessions/`, `coverage/`) |
| Roadmap and status | `docs/ROADMAP.md`; finished milestones: `docs/devlog.md` |
| Ys research (memory, windows, scroll, fades, masks, sound, intro, disc) | `docs/ys_notes.md`; BIOS routines: `docs/ys_bios.md` |
| Hooks that read the game (engine, windows, scroll, fades, masks) | `runtime/app/ys_*.c`; what is read vs. still guessed: `docs/technical_notes.md` |
| Trace/image tools | generic: `PCERecomp/tools/trace/README.md` (`pce_trace` has an extension hook, `pce_trace.h`); Ys ones: `tools/trace/README.md` (`ys_trace_ext.c` = the Ys options of `pce_trace`/`ys_trace`, `check_session.py`, `check_all_sessions.py`, `run_bios_check.py`, `run_perf_check.py`, `run_fade_test.py`). All answer `--help` |
| Equipment on Adol (Python rules, HTML preview, frame generator; in game: `runtime/app/equip.c`) | `tools/equip/` |
| External sources (Geargrafx, HuC6280 tests, Mednafen) | `PCERecomp/reference/` (outside Git; restore: `PCERecomp/docs/hardware/INDEX.md`) |
| User's ROMs, disc and BIOS | `roms/` (never versioned) |

## Build and test

- Windows 11, PowerShell (Bash also available), Python 3.14, VS 2022 Build Tools (MSVC); the Build Tools CMake is not in
  PATH, `build.ps1` calls it. SDL3 3.2.30 is downloaded by CMake on the first build.
- `.\build.ps1` builds (Release, in `build\`). Quiet: only warnings/errors and the test summary; `-Verbose` shows all.
- `build.bat`（2026-11-22 追加）：ダブルクリックで `build.ps1 -Package` を実行し、最後に窓を止める。引数があれば
  そのまま `build.ps1` に渡す。改行は CRLF（`.gitattributes` の `*.bat text eol=crlf`）。
- **The user plays, records sessions and debugs with `dist\YsRecomp\`**: after any runtime change, run
  `.\build.ps1 -Package` and tell the user to run `dist\YsRecomp\YsRecomp.exe` (their sessions: `dist\YsRecomp\sessions\`).
- `.\build.ps1 -Package` tests (label `package`) and builds the player package in `dist\` (`YsRecomp\` + `.zip`; readme
  in `package/README.txt`, icon from `tools/package/make_icon.py`). Everything builds with `/MT`.
- `.\build.ps1 -Test` = label `quick` (~20 s, every change). `.\build.ps1 -TestAll` = everything but `history`, in
  parallel (~11 min, 88 tests; ~6 min are the real-time ones, one at a time): before committing milestones that touch the
  simulated console or the recompiler. `.\build.ps1 -TestHist` = label `history` (~6 min, 10 tests: old bugs of smooth
  motion, crop and sound in long sessions). During work: `ctest --test-dir build -C Release -L console|-L recomp|-R name`.
  A new test goes in a label (LABELS at the end of `CMakeLists.txt`); tests that measure real time or count what the
  window drew go in `TESTS_TEMPO_REAL` (run alone). No test shows a window or plays sound: ctest sets
  `PCE_HIDDEN_WINDOW=1` and `SDL_AUDIO_DRIVER=dummy`; set both when running an .exe by hand to check. `build.ps1` reruns
  once what fails.
- Geargrafx tests reuse its output while game, BIOS, script and `gg_trace` don't change (`PCERecomp/tools/trace/gg_cache.py`;
  `PCE_GG_CACHE=0` forces a rerun). A session's image and sound are checked in all frames at once (`run_session_test.py`,
  tests `session_ys_*`). The recompiled code is checked in lockstep against the interpreter (and the interpreter against
  Geargrafx): don't repeat traces/images of the recompiled code against Geargrafx. Window tests that don't measure time use
  `--turbo`.
- Changing `PCERecomp/tools/recomp/` or the disc map (`games/ys/disc.toml`) regenerates and recompiles the Ys C (~12 min):
  run it in the background. Runtime-only changes rebuild in ~12 s: the generated C (`ys_recomp`) is kept out of LTCG on
  purpose (with it, each link took ~10 min). Don't turn it back on.

## Running

- Player: `build\Release\YsRecomp.exe` with no arguments reads `YsRecomp.ini` next to the .exe (`game_folder`, volumes,
  `chip_filter`, `intro_to_menu`; display: `fullscreen`, `resolution`, `refresh_rate`, `vsync`, `window_scale`; image:
  `integer_scale`, `filter`, `crt`, `crt_brightness`, `aspect`, `crop`, `hud_background`, `crop_hud_names`; smooth motion:
  `smooth_motion` (1 = on, default: `runtime/app/motion.c`, assembled on the GPU by `runtime/app/gpu_draw.c`, frame redraw
  in `runtime/app/redraw.c`; fixes of game defects in `runtime/app/game_fixes.c`; F6 / `--motion-cpu`: GPU <-> CPU);
  `smooth_fades` (`runtime/app/fade.c`); `visual_equipment` (`runtime/app/equip.c`); `instant_dialog` (the only option
  that changes the game: `runtime/app/ys_dialog.c`, `Pce.game_patch`; the session notes `# dialog`); `pause_in_background`;
  `record_sessions=1` records every session in `sessions\` next to the .ini; its `# sound:` line notes sound failures),
  checks the disc, asks for the folder if needed, and opens the **launcher** (covers of the three Ys CD games: I & II, III, IV; Ys sound effects cached in
  `launcher_sfx.bin` next to the .ini; images in `launcher\` next to the .exe or `docs/`; `--launcher` forces it,
  `--launcher-test FOLDER` presses keys by itself, `--launcher-wav FOLDER` writes the effects and music to WAV; Esc/SELECT
  opens the options menu). Saves in `saves\` next to the .ini. `-Package` keeps the .ini, `saves\` and `sessions\` of
  `dist\YsRecomp\`. Esc = menu (Video; Image; Audio; Controls), blocked during the game's intro (`--menu-press` tests it).
  Alt+Enter = fullscreen. `--config FILE` uses another .ini (window tests: set `fullscreen=0`).
- Development: `YsRecomp.exe "roms\Ys Book I & II (USA).cue"` (no BIOS) or with
  `--bios "roms\[BIOS] TurboGrafx CD System Card (USA) (v2.0).pce"` (real BIOS; also for `pce_runtime`, `pce_trace`,
  `gg_trace`). `--gg-mix` = sound mixed as in Geargrafx. `--vrr` = V-Sync off (G-Sync/FreeSync). `--frame-timing` measures
  how long each frame stayed on screen (the user's monitor: 2560x1440, 180 Hz, locked at 120 Hz in Windows/driver, G-Sync;
  the window reads the real Windows rate, `runtime/host/win/display_timing_dwm.c`; pacing: single clock, `runtime/app/pacing.c`;
  `PCE_PACE_LOG=1`). `--screen-dump FROM COUNT FOLDER` saves what the window showed (BMP; with the options menu open,
  `m<frame>_<n>.bmp`); `--window-size W H` opens the window at that size. `--audio-wav FILE` records the sound sent to the
  device (not with `--turbo`, which is silent). `--audio-hiccup MS` stops the sound device MS ms every 5 s.
- Sessions: `--record games\ys\sessions` records the buttons (rewritten every minute; F12 marks the frame on screen in the
  `# marks (F12):` line); `--input <session>` replays; check all new ones at once: `python tools\trace\check_all_sessions.py`
  (lockstep; with BIOS, also Geargrafx); one against Geargrafx: `python tools\trace\check_session.py <session.txt>`.
  A session that started from a save carries its `.brm` (`# save:` line, `--bram` in the tools). Game save:
  `saves\<cue name>.brm` (`--save FILE`).
- Check the C BIOS routines against the real one: `python tools\trace\run_bios_check.py` (`--routines E009,E012|all`).
- Ys C = **all the code on the disc** through the map (`games/ys/disc.toml`; `docs/ys_notes.md`, "Disc files and loader"),
  independent of the sessions. Coverage (`games/ys/coverage`) only checks: `python ..\PCERecomp\tools\recomp\recomp.py disc
  <bios> --cd <cue> --map games\ys\disc.toml --check games\ys\coverage [-v]` (test `recomp_disc_ys`). Record coverage of a
  new session (only if `--interp-log` shows missing code): `pce_trace --frame --coverage FILE.txt --input <session>
  [--bram <save>] [--bios ...] <cue> <frames> x.ppm`. What falls to the interpreter: `ys_trace ... --interp-log FILE`.
- Variables: `PCE_CD_LOG=1` (SCSI commands, ADPCM fade and rate), `PCE_AUDIO_LOG=1` (sound queue failures),
  `PCE_RING_LOG=FILE` (sprites that vanish around shrunk windows; the windows come from the game, `app/ys_windows.c`).

## Code conventions

- File paths are UTF-8: open with `u8_fopen` (`runtime/util/u8file.h`), not `fopen`.
- **Nothing about Ys in PCERecomp** (no code, no mention in its comments and docs; Ys only in its README, as the project
  that uses it). Game-specific things stay here and plug in through generic hooks: `pce_trace` extension (`TraceExt`),
  session events (`input_script_record_event`/`input_script_event`: `# menu`, `# dialog`), disc-map rules configurable in
  `disc.toml` (`script`, `routine_records`), `Pce.game_patch`, `Vdc.line_log`/`write_hook`. Check with Grep
  (`\bYs\b|ys_|app/|Adol`) in PCERecomp.
- Nothing that is "PC-side" touches the simulated console (exceptions noted in the session: menu music, `# menu`; instant
  dialog, `# dialog`). Sound mix: `Pce.mix` zeroed = Geargrafx sum (traces and tests); the window uses the Mednafen
  balance times the volumes (`PCERecomp/runtime/pce/mix.h`).
- New frame prepared on its own thread (`runtime/main.c`, "New-frame preparation"): fixes, crop, fades, bands, equipment,
  smooth motion and texture images go to a slot (`PrepSlot`); the window only uploads textures and draws reading the slot
  on screen (`ds`). State carried between frames (`g_prep`) only under `g_prep.lock` (order: `g_prep.lock`, `frame_lock`,
  `slot_lock`); no SDL on the prep thread. `--prep-inline` = the window prepares; `--prep-hashes FILE` writes one hash per
  prepared frame (test `app_prep_ys`: both ways equal). With F6 (motion on the CPU) the window prepares.
- Menu (`runtime/app/menu.c`) drawn over the image, game paused (`g_emu.paused`), with the game's 8x8 font copied from VRAM
  (`runtime/app/menu_font.h`, `menu_font.bin` next to the .ini).
- User directive: **the HUD and the menus (including the options menu) always get the image filters** (sharp/smooth,
  CRT) and the options menu has the game menu's scale (with the crop: `present_overlay`/`present_layer`).


---

> 以下は feature/japanese-disc-support ブランチの作業規則。上記の上流の記述と矛盾する場合は、以下を優先する。

# YsRecomp 日本版対応・クロスプラットフォーム化プロジェクト（作業規則 v2）

## 目的
- 北米版 Ys Book I & II（TurboGrafx-CD）専用の YsRecomp に、
  日本版 PC Engine CD-ROM²「イースI・II」への対応を追加する。
- 単一の共通ソースから macOS（Apple Silicon）と Windows x64 の両方を構築できるようにする。
- 北米版の既存動作を壊さない。
- 上記の上流 CLAUDE.md の規則（特に「PCERecomp に Ys 固有のものを入れない」
  「PC 側はエミュレートされたコンソールの状態を変えない」「ファイルは u8_fopen で開く」
  「ロックの順序」）は引き続き守る。開発環境に関する記述（Windows 11 / PowerShell）だけは本規則で置き換える。

## 開発環境（macOS 先行）
- 主開発機：macOS / Apple Silicon（arm64）、APFS ボリューム、パスに空白なし。
- 上流 YsRecomp は Windows / MSVC / PowerShell 前提。M3 完了まで macOS ではゲーム本体をビルドできない。
  ビルドできない状態で「動作確認済み」と報告してはならない。
- Windows の実機の確認は、行わずに Phase 4 を締めた（2026-12-26、ユーザーの決定。macOS だけで使うため）。**Windows は 3A 以降ずっと未確認**。
  Windows を使うとき、または人に渡す前に、`review_jp/09_phase4_windows.md` の手順を 1 回行う（下の一覧の全部をまとめたもの）。
- それまでの方針：Windows での検証は、ユーザーが後日 Windows の実機でまとめて行う（2026-11-28 の方針。それまでは macOS の実機で
  開発を先に進める）。各段では Windows で実行するコマンドと期待結果を文書に残し、「Windows で確認待ち」の一覧に足して、
  止まらずに次の承認を待つ。Windows で確かめていないことを「Windows で確認済み」と書かない。
  確認待ちの一覧：`review_jp/05_phase3a_plan.md` の 14.4（3A 全体）と、`review_jp/04_phase3b_plan.md` の 17 章
  （3B 全体を 1 回で。段ごとの手順 10.4〜16.6 は、差が出たときに原因の段を探す詳しい版）。push すれば CI（Windows x64、ROM の
  要らない試験だけ）が動くので、その結果があれば報告に書く。
  実機での確認は区切り（3B の終わりなど）でまとめて行うのを勧める。遅らせるほど、壊れた段を探す手間が増える。
- Python は `.venv/bin/python` を使う（tomllib のため 3.11 以上が必要。上流は 3.14 を前提）。
  `brew install` と `pip install` は実行前に必ず確認を求める。
- シェルコマンドは macOS（BSD）互換で書く。
  - `sed -i ''` を使う（GNU の `sed -i` は不可）。
  - `find` の括弧は `\(` `\)` とエスケープする。
  - GNU 専用オプション（`grep -P`、`readlink -f` など）を使わない。
- ファイル名の Unicode：macOS は NFD で保存することがある。
  CUE 内の FILE 名とディスク上のファイル名は NFC に正規化して比較する
  （現状のコードには正規化処理がない。review_jp/00 の 3.1 節と 17 章を参照）。
- `._*` と `.DS_Store` は、ソース列挙・生成物・パッケージから必ず除外する。

## ダウンロードとネットワーク
- 調査だけを行う Phase（Phase 0、Phase 1、Phase 2、M0）では、ダウンロードとビルドを行わない。
- ビルドを行う Phase では、CMake の FetchContent による SDL3（バージョン固定）の取得だけを許可する。
  それ以外の依存の追加・更新は、事前にユーザーの承認を得る。

## サブモジュール external/PCERecomp
- PCERecomp の変更が必要になった場合は、変更せずに停止して報告する。
  運用方法（上流へ提案する／自分のフォークに切り替える／パッチとして管理する）はユーザーが決める。
- 承認された後も、PCERecomp に Ys 固有のコードを入れない（上流の規則）。
- 運用：ユーザーのフォーク `DCTomoMD/PCERecomp` を使う（`.gitmodules` の `url`）。上流 `Fabiano-Gelain/PCERecomp` は
  サブモジュールの remote `upstream`。最初の変更は、`pce_trace` が画像を書けないときに `could not write the image <パス>`
  を出すもの（ブランチ `trace-image-write-message`。M1-6 の調査で、終了コード 1 だけで理由が出ないことが分かったため）。

## roms/ の配置
- ユーザーの配置：roms/usa（北米版）、roms/jp（日本版）、roms/bios（System Card）。読み取り専用、Git 管理外。
- M2 で、ディスクと BIOS をキャッシュ変数 `YS_USA_CUE`・`YS_USA_BIOS` で指定できるようにした（`cmake/ys_edition.cmake` の
  `ys_rom_file`）。空のとき（既定）は、上流の場所（`roms/Ys Book I & II (USA).cue`、
  `roms/[BIOS] TurboGrafx CD System Card (USA) (v2.0).pce`）にあればそれを使い、なければ `roms/usa/` と `roms/bios/` の
  同じ名前のファイルを使う。どれを使ったかは構成時に `-- YS_USA_CUE: ...`（BIOS は SHA-1 付き）と出る。
  Python のツールも同じ規則で選ぶ（`tools/editions.py`）。日本版（3B-1）は `YS_JP_CUE`・`YS_JP_BIOS`。
  空のときは `roms/jp/Ys I & II (Japan).cue` と `roms/bios/syscard3.pce` だけを見る（上流の場所はない）。
- roms/ の中身は移動・リンク・改名しない（読み取り専用）。

## フェーズ順序（macOS 先行）
1. 調査：Phase 0（完了）と M0（移植性）。どちらも読み取りのみ。
2. 設計・解析：Phase 1（Plan mode）、Phase 2（日米ディスク解析）。
3. Mac 版を動かす：M1 → M2 → M3。北米版を macOS で動かし、これを新しい基準にする。
4. 日本版の実装：Phase 3A〜3D。続けて Phase 3E（ステートセーブ・ロード、日本版だけ）を Phase 4 の前に行う。設計・段階（3E-1〜3E-4）・試験
   （S1〜S11）・結果は `review_jp/07_savestate_design.md`。3E-1 は 2026-12-23 に macOS で完了（PCERecomp の `runtime/pce/state.c`・`.h`、
   試験 `pce_state`・`pce_state_fields`）。3E-2 も同じ日に macOS で完了（07 の 10 章）：`pce_trace` の `--state-save`・`--state-load`・`--state-rewind`・
   `--state-hashes`、試験 `state_{fight,menu,equip,lockstep}_ysjp`・`state_{save,voice,lockstep}_ys`（`tools/trace/run_state_test.py`）。
   3E-3 も同じ日に macOS で完了（07 の 11 章）：`YsIandII_JP` のメニューの `Save state`・`Load state` と F5・F7（スロット 1）。`runtime/app/savestate.c`、
   profile の `save_states`（日本版 1、北米版 0）、ファイルは ini の隣の `states/slotN.state`。記録中のロードは 3E-4 から記録を分ける。試験用の `--state-test`、
   試験 `app_state_{fight,fade,menu,equip,bram}_ysjp`（`tools/app/run_state_app_test.py`）・`app_savestate`・`app_menu_states`。
   3E-4 は 2026-12-24 に macOS で完了（07 の 12 章）。これで 3E は終わり、次は Phase 4：記録中にロードすると、記録をそこで閉じ、見出しに
   `# state: <名前>.state` のある新しい記録を始める（フレームは 0 から。`.state` はロード直後のコンソール）。プレイヤーの `--input` と
   `pce_trace`・`ys_trace`・`ys_trace_jp` はその状態から再生し、ファイルがなければ断る（`runtime/app/session_state.c`、
   `tools/trace/ys_session_state.c`）。`check_session.py` は終了コード 3（`NOT COMPARED`、合格ではない）、`check_all_sessions.py` は
   `LOCKSTEP ONLY`。`# state:` のある記録は Git に入れない。試験 `app_state_split_ysjp`・`app_session_state_ysjp`（後者は quick、ROM 不要）。
   **ステートのロードは「PC 側はコンソールの状態を変えない」の例外**（`# menu`・`# dialog` と同じく、記録に残して再生できるようにしてある）。
   `YsWindows`・`YsFade`・`YsScreen`・`YsIntro` に項目を足したら `savestate.c` にも足して `SAVESTATE_FORMAT` を上げる。コンソールの構造体に項目を足したら、`state.c` に足して
   `PCE_STATE_FORMAT` を上げるか、`tests/pce/state_tests.c` の「保存しない」の一覧に足す。`*.state` は Git に入れない。
5. 統合試験：Phase 4。2026-12-26 に macOS の分だけで締めた（候補版 `9ac9321`、167 本：合格 166・skip 1（`perf_ys`）、手での確認 H1〜H6 は OK。
   `review_jp/08_phase4_plan.md` の 8 章）。Windows の実機は未確認（手順は 09）。残り：B8-1、E-2、P4-1（`check_session.py` の誤判定）。
6. 監査：Fable 5.2（別の worktree で実施）。依頼文は `review_jp/10_fable_audit_request.md`（2026-12-26 に作成、監査は未開始）。

## 役割
- Opus 5.5：調査、設計、実装、試験、監査指摘の再検証、修正。
- Fable 5.2：独立監査のみ。この規則の方針を前提にしない。
- ユーザー：各 Phase の承認者。コミットはユーザーが行う。

## 絶対規則
1. 指示された Phase だけを実施し、終了条件を満たしたら停止する。次の Phase へは承認なしに進まない。
2. git commit / tag / push / reset --hard / clean を実行しない。
3. roms/ と local_analysis/、および BIN/CUE/ISO/BIOS・音声・画像・文章データを Git に追加しない。
   ROM と BIOS に由来する文章・フォント・画像をソースコードに埋め込まない
   （日本版の漢字フォントは System Card に由来するため、特に注意する）。roms/ は読み取り専用として扱う。
4. sector / offset / load address / RAM address / hook target を推測で決めない。
   北米版の値を日本版に流用しない。未確認の値は UNKNOWN として記録し、実装を止める。
5. 確認済みの事実（CONFIRMED）、推測（ASSUMPTION）、不明（UNKNOWN）を必ず区別して書く。
6. テストを通すために期待値を緩めたり、skip を追加したり、例外を握りつぶしたりしない。
7. 変更箇所以外を一括でフォーマットしない。ついでのリファクタリングもしない。
8. ゲーム版の差（USA / Japan）は profile に、OS の差（Windows / macOS）は host 層に置く。
   両者を同じ条件分岐に混ぜない。`if (japanese)` を各所に散在させない。
9. ゲームコアは Objective-C++ にしない。`.mm` は macOS host 層の必要な箇所に限る。
10. フックのシグネチャが合わないと機能は黙って無効になる。日本版で無効になった機能は、
    無効であることをログと文書に必ず残す。

## ディレクトリ
- roms/usa, roms/jp, roms/bios：ユーザー所有のディスク（読み取り専用、Git 管理外）
- local_analysis/：個人的な解析結果やハッシュ値（Git 管理外）
- review_jp/：日本版対応の文書（Phase 0〜4）。00_repository_inventory.md が基礎資料。`05_` で始まる文書が 2 つある
  （`05_phase3a_plan.md` と、日本版で無効な機能と働きの表 `05_jp_disabled_features.md`）。ファイル名で参照する
- review_portability/：移植・共通化の文書（M0 以降）
- review_fable/、review_fable_final/：Fable の監査報告（Opus は上書きしない）
- review_opus/：Fable の指摘の再検証と修正の記録

## profile 層（Phase 3A、2026-11-28 に macOS で完了。Windows の確認は後日の実機で、手順は review_jp/05 の 14.4）
- ディスクに由来する値と、版の名前・文言は `runtime/profile/` に置く：`ys_profile.h`（型と、コンパイル時の定数）と
  `profile_usa.c`（`const YsProfile g_ys_profile`。北米版の値）。各モジュールは `g_ys_profile.<module>` を読み、版を尋ねない。
  実行ファイルは profile をちょうど 1 つリンクする（`ys_profile_usa`）。profile のライブラリは OBJECT（3B-2）：STATIC だと
  2 つ並べてもリンクが通り、先に書いた方が黙って使われるため。日本版の `profile_jp.c`（3B-2）は identity・`bios`（必須、
  CRC を照合）・`disc`（数値だけ、`title` は NULL）と、3C で確かめた部分（3C-5 の `fade`、3C-7 の `scroll`・`windows`、3C-8a の `screen`、3C-8b の `common`・`engine`（smooth motion と late frame fix が働く）、3C-8c の `panel`（crop と enemy bars が働く。M.P のタイル `tile_m` は `YS_TILE_UNKNOWN`）、3C-9 の `reward`（reward popups が働く）、3C-11 の `intro`・`intro_skip`（intro skip とオープニングの間は設定画面を開かない働き。実 BIOS の System Card 3.0 の画面で RUN を待つループ $01:C8C4 も `intro_skip` に置き、Skip intro はそこでも RUN を押す。画面の表の番地 0 は「このディスクにない画面」）、3C-12 の `dialog`（instant dialog が使える。ini に項目がないときの初期値 `on_by_default` は北米版 1、日本版 0）、3C-13 の `launcher_sfx`（ランチャーとオプションメニューの効果音。見えないコンソールは、`bios->required` の版ではユーザーの BIOS ファイルで動く）。3C-14 の `equip`（visual equipment が使える。氷の床は見ていないので `ice_pal` は `YS_PALETTE_UNKNOWN`、働き `equipment on the ice` が無効）、3D-1 の `menu_font`（オプションメニュー・ランチャー・HUD の NEXT・報酬の表示がゲームのフォント。`menu_font.bin` を作る）。Ys II の番号 `game2_program` は `YS_PROGRAM_UNKNOWN`）を持ち、ほかはすべて NULL。リンクするのは試験 `profile_ysjp`
  （`profile_check_jp`）と `YsIandII_JP`（3B-3）。`g_ys_profile` を定義してよいのは `runtime/profile/profile_<版>.c` だけ
  （`check_layers.py` の規則 8）。
- 部分が NULL の機能（3B-3）：`runtime/app/ys_features.c` の表が「機能 → 読む部分」を持ち、`main.c` の `app_features_clamp`
  が使えない機能の設定を 0 にする。各モジュールの入口も自分の部分が NULL なら何もしないで返す（二重の守り）。新しく profile
  を読むコードを足すときは、表と入口の守りの両方を足す（`app_boot_ysjp` が、守りが抜けると落ちることを確かめる）。
  見えるようにする（3B-4）：起動時に `ys_profile_report()` が無効な機能を 1 行ずつ出し（北米版は何も出さない）、`--features` は
  その一覧と件数を出して終わる（試験 `app_features_ysjp`・`app_features_ys`。期待する一覧は `ys_edition()` の `FEATURES_OFF`）。
  設定の項目のない PC 側の働きで profile を読むもの（3B-6、B5-6）は、12 の機能とは別の表 `YsBehaviour`（同じ `ys_features.c`）
  に置き、`profile jp: behaviour '<名前>' disabled (<部分> UNKNOWN)` の行で出す（件数の「N of 12」には数えない。期待する一覧は
  `BEHAVIOURS_OFF`）。今は 8 つ（3C-14 で `equipment on the ice` を足した。3C-8a で「Ys II framed screen」を足した：screen の `game2_program` が UNKNOWN のとき、`ys_features.c` の `P_SCREEN_GAME2`）：「オープニングの間は設定画面を開かない」（`ys_screen_in_opening`）と、設定なしで働く画像の
  直し 4 つ（3B-8、B6-3 の洗い出し：`fix_torn_window`・`fix_scroll`・`motion_fix_late`・`fix_window`）と、「枠とパネルをマップの
  フェードに合わせて暗くする」（3C-6、`border and panel follow the map fade`：screen。crop の設定によらず `crop_frame` の
  `darken`・`whiten` が働く。範囲は crop の幾何）。
  無効な機能と働きの表（作業規則 v2 の 10 の文書の側）：`review_jp/05_jp_disabled_features.md`。ログと一致することは
  `app_features_ysjp`（完全一致）が確かめる。ini（3B-8、B5-3）：使えない機能の項目は、ini になければ書き足さない（`main.c` の
  `k_feature_keys`。すでにある値は消さない。メニューで変えたときは 0 を書く）。`app_start_ysjp` が確かめる。
  オプションメニューでは無効な項目が灰色の `Off` で、矢印が飛ばす（`main.c` の `app_menu_unavailable` → `menu_set_unavailable`、
  試験 `app_menu_disabled`）。profile に部分を足したら、`FEATURES_OFF` からその機能を消す。
- Phase 3B（日本版の骨格：`YsIandII_JP`、実 BIOS 必須、機能はすべて無効）は 2026-12-06 に macOS で終わった
  （`review_jp/04_phase3b_plan.md` の 17 章。E1〜E8 の表は 17.7）。残り：`app_prep_ys` の空いた機械での再確認（B8-1）と
  Windows の実機の確認（17.8）。次は Phase 3C（`games/ys_jp/disc.toml`、生成 C、部分を入れて機能を有効にする）。
- サブ構造体：`identity`・`disc`・`music`・`screen`・`scroll`・`reward`・`windows`・`intro`・`dialog`・`fade`・`common`
  （2 つ以上のモジュールが読む RAM）・`engine`・`panel`・`equip`・`menu_font`・`launcher_sfx`・`intro_skip`・`trace`
  （`tools/trace/` だけが読む値）。RAM は CPU から見た番地（`0x2C41` の形）。2 バイト目以降は「先頭 + n」で読む。
- 画面の幾何と配列の大きさは、`ys_profile.h` の末尾の定数（`YS_IMG_*` など）。両方の版で同じと仮定している [A]。
- コードに残した値（System Card の作業域 `$2200-$22FF`、エンジンの特性、ハードウェアなど）と、日本版での確かめ方は
  review_jp/05 の 14.2。
- 値を移したら、T1 で同じことを確かめる：`.venv/bin/python tools/profile_values.py <直前のコミット> [--allow V:N] [--new V:N]
  [--ram OFF:N] [--dim V:N] [--as OLD:NEW:N]`。引数ごとの理由を文書に書く（書き方は review_jp/05 の 10.2〜13.2）。
  値をわざと変えると差として出ることも確かめる。

## ビルドと試験
出典：review_jp/00_repository_inventory.md の 2 章、11 章、18 章（上流の README と build.ps1 から書き出したもの。未検証）。

### Windows（実機、上流の手順）
前提：Windows 10/11 x64、VS 2022 Build Tools、Python 3.14、Git。初回の構成時に SDL3 を取得するためネットワークが必要。
roms/ 直下に北米版の cue と bin 43 本、System Card (USA) v2.0 を上流の固定名で置く。

    git submodule update --init --recursive
    .\build.ps1            # Release ビルド。初回は C 生成に約 12 分
    .\build.ps1 -Test      # quick ラベル（約 20 秒）
    .\build.ps1 -TestAll   # history 以外の全試験（約 11 分）
    .\build.ps1 -TestHist  # history ラベル
    .\build.ps1 -Package   # dist\YsRecomp\ と dist\YsRecomp.zip
    ctest --test-dir build -C Release -R <name> --output-on-failure

- ROM や BIOS がない試験は終了コード 77 で skip になる。skip は合格ではない。
- 試験の期待値（PASS_REGULAR_EXPRESSION、セッション、カバレッジ）は北米版専用。日本版には使えない。

### macOS
- 状態（M3 完了、2026-11-22）：北米版のゲーム本体（生成 C、`ys_trace`、`YsRecomp.app`、パッケージ）は macOS arm64 で
  警告なしにビルドでき、試験 100 本のうち 99 本が合格、skip 1 本（`perf_ys`：最適化の前の基準 `build/perf_ref/hle` が
  ない。Windows でも同じ）、失敗 0。これが macOS の基準 M-US。`app_prep_ys` はまれに失敗する（M3-5-1、原因は未特定。
  失敗すると前後の記録を出す）。まとめ：review_portability/11_m3_summary.md（経過は 10_m3_plan.md）。
- 前提：Apple Silicon、macOS 13 以上（`.app` の最低の版。開発機は macOS 27）、Xcode Command Line Tools（Apple Clang）、
  Homebrew の `cmake` と `ninja`、`.venv` の Python 3.11 以上（開発機は 3.14）。SDL3 3.2.30 は初回の構成で CMake が取る。
  ディスクと BIOS は `roms/usa/`・`roms/bios/`（「roms/ の配置」の節）。
- 手順：`scripts/build.sh`（build.ps1 と同じ手順とオプション）。生成器は Ninja Multi-Config で、実行ファイルは Windows と
  同じ `build/Release/` に出る（拡張子なし。ツールは `tools/build_paths.py` で名前を決める）。開発機での時間の目安：
    scripts/build.sh              # ビルド。初回は生成 C の生成とコンパイルで約 5 分（同時 4 本、最大 2.7 GB）
    scripts/build.sh --test       # quick ラベル
    scripts/build.sh --test-all   # history 以外の全試験（約 19 分、-j 4）
    scripts/build.sh --test-hist  # history ラベル（約 12 分）
    scripts/build.sh --package    # dist/YsRecomp/（YsRecomp.app と README.txt）と dist/YsRecomp.zip
    scripts/build.sh --target app_tests   # そのターゲットだけ（--verbose：すべて表示、--edition usa|jp|all）
- プレイヤー：`build/Release/YsRecomp.app`（`$<TARGET_FILE>` は `Contents/MacOS/YsRecomp`。試験はそれを動かす）。
  設定・セーブ・セッション・`menu_font.bin`・`launcher_sfx.bin` は `~/Library/Application Support/YsRecomp/`
  （`host_paths`。Windows は実行ファイルの隣のまま）。試験は環境変数 `PCE_USER_DIR` で一時フォルダに向ける（本物に触れない）。
  ランチャーの画像とアイコンは `.app` の `Contents/Resources/`。全画面は Cmd+Ctrl+F（Alt+Enter も使える。設定は窓に合わせて
  変わる）。ad-hoc 署名だけなので、配った zip の `.app` は初回に右クリック→「開く」か、システム設定の
  「プライバシーとセキュリティ」で「このまま開く」が要る（`package/README-macOS.txt`）。
- Geargrafx との比較：`external/PCERecomp/reference/` に Geargrafx のタグ `1.8.6`（`3d6345c`。`1.8.7` 以降は PCERecomp の
  ソースの一覧に `load_detector.cpp` がなくリンクできない）、HuC6280 の試験 `4ce378e`、Mednafen 1.32.1 の 3 ファイルを置く
  （取り方：PCERecomp の `docs/hardware/INDEX.md`。Geargrafx は `--branch 1.8.6`）。`gg_trace`・`gg_cdinfo` は
  `external/PCERecomp/tools/reference_trace/build.sh` で 1 回作る（Windows は `build.ps1`。MSVC 以外は `-ffp-contract=off` が
  必須で、CMake が付ける。ないと音の比較が失敗する）。
- macOS の設定は `cmake/platform_macos.cmake`：arm64 だけ、`-ffp-contract=off`（Windows と同じ浮動小数点の結果）、生成 C の
  同時のコンパイルを 4 本まで（job pool）、SDL3 の非推奨 API の警告は SDL3 だけで抑える、`.app` の組み立て（`Info.plist` は
  `runtime/host/mac/Info.plist.in`、`.icns` は `make_icon.py --iconset` と `iconutil`、`codesign --sign -`。bundle ID は
  `YS_MACOS_BUNDLE_PREFIX`（既定 `local.ysrecomp`）＋ターゲット名）。Windows の `.rc` は `runtime/host/win/app.rc.in` から
  構成のときに `build/rc/<ターゲット>.rc` を作る（3B-3、`platform_app_executable(target DESCRIPTION …)`）。
- host 層の macOS の実装は `runtime/host/mac/paths_mac.c`（書き込み先）だけ。vblank の時刻・GPU 時間・優先度は null のまま
  （R11、R12、M1-3。M3 の範囲外）。
- OS の差は `cmake/platform_{windows,macos}.cmake` と `runtime/host/{win,mac,null,common}` に置く。
  層の規則は試験 `host_layers`（`tools/check_layers.py`、quick）が確かめる。
- 版の差は `cmake/ys_edition.cmake` の `ys_edition()` と `tools/editions.py` に置く。版の試験にはラベル（`usa`）が付く。
  `build.ps1 -Edition usa|jp|all` / `scripts/build.sh --edition ...`（既定 `all`）は、ほかの版の試験を `-LE` で除く
  （`-L` を 2 つ並べると AND になり、版のない共通の試験が外れるため）。`ys_edition()` の引数（3B-3）：`PROFILE`・`EXE`・
  `DESCRIPTION`（Windows の FileDescription）・`TRACE`・`PTRACE`・`EQUIP generated|none`。`jp` は、ディスクの地図
  `games/ys_jp/disc.toml`（3C-1。値は 03 の 4 章の [C] だけ）から、ディスクと BIOS があれば生成 C `ys_jp_recomp`
  （`games/ys_jp/generated/c`）を作り、`YsIandII_JP` と `ys_trace_jp`（PCERecomp の汎用 `pce_trace_main.c`、Ys の拡張なし）に
  リンクする（`cmake/ys_edition.cmake` の `ys_edition_recomp_other`）。試験 `recomp_disc_ysjp`（カバレッジ `games/ys_jp/coverage`、
  `--limit` なし）・`recomp_lockstep_ysjp`（起動の台本 6000 フレーム、`--bios`）。ディスクか BIOS がなければ、今までどおり
  インタプリタだけ（`PCE_RECOMP` なし）で、装備は `equip_none.c`。
  RAM 番地の確かめ（3C-2、06 の 8 章）：`ys_trace_jp` は Ys 側の `tools/trace/ys_trace_jp.c`（profile を読まないオプション
  `--ram-access`。`tools/trace/ys_ram_watch.c`、北米版の `pce_trace`・`ys_trace` にもある。3C-3 から dialog の部分を読む
  `--instant-dialog`・`--dialog-log` も：`tools/trace/ys_dialog_log.c`、両方の版で共通。日本版の `dialog` は
  3C-12 で有効（06 の 20 章。試験 `dialog_ysjp`、`recomp`、`jp`：1 本目の記録の船の場面の遅い文字。Ys II の場所は実行でまだ見ていない）。3C-4 から music の部分を読む `--music-log`：`tools/trace/ys_music_log.c`、両方の版で共通。機能の名前は
  `CD track switch fix`（3C-3 までの `menu music` は誤り。メニューの間の CD の音楽は profile を読まず日本版でも働く、試験
  `app_cd_menu_music_ysjp`）。日本版の `music` はボス戦の記録（06 の 22.3）を待って無効のまま、06 の 10 章。3C-5 から fade の部分を読む `--fade-log`：
  `tools/trace/ys_fade_log.c`、両方の版で共通。日本版の `fade` は有効（`smooth fades` が使える）：色の RAM $3C00 は 8.6 の対では [U] だが、
  実行のデータの流れ（呼び手の書き込み先・$2220/$2223 の指す先・VCE と RAM の一致）で [C]、06 の 11 章。試験 `fade_log_ysjp`
  （console、`jp`）。3C-6 から screen の部分を読む `--screen-log`：`tools/trace/ys_screen_log.c`、両方の版で共通。日本版の `screen` は
  無効のまま：値とプログラム番号（$04・$01 も）は実行で [C] だが、入れると枠とパネルのフェードが [U] の幾何で働くので、幾何を
  確かめる 3C-8 で入れる、06 の 12 章）。3C-7 から scroll・windows の部分を読む `--scroll-flow`・`--windows-flow`（`tools/trace/ys_scroll_flow.c`・
  `ys_windows_flow.c`、両方の版で共通）。日本版の `scroll`・`windows` は有効（RAM は実行のデータの流れで [C]：VDC の BXR・BYR・CR、
  窓の数とスタック、窓を描くマップのセル。`camera_x` はユーザーの記録で確かめた。06 の 13 章）。3 つの画像の直し（torn window fix・
  late scroll split fix・item window …）が働く。試験 `scroll_flow_ysjp`・`windows_flow_ysjp`（console、`jp`）。3C-8b から、profile を読まない `--data-flow`（`tools/trace/ys_data_flow.c`：A・X・Y とキャリーがどの命令から
  来たか、(zp) の読みのバンクを決めた TAM、減って 0 になった abs,X、`--data-flow-watch` の番地の変化、VDC の MWR）と、engine・common を読む
  `--engine-check`（`ys_engine_check.c`：組んだスプライトの一覧＝VDC の表、歩く者の歩み、HP ≤ 最大）。`tools/trace/engine_flow.py` が
  `--data-flow` の出力から歩く者の速さ・unit・マスク・HP・最大 HP・手前のセル・歩く者の数を導く。試験 `engine_flow_ysjp`（console、`jp`。
  北米版の記録で方法を確かめる対照つき）・`screen_log_load_ysjp`（ロード画面 $01、ユーザーの記録）・`app_rhythm_ysjp`（プレイヤーの
  滑らかな動き、実時間。`--engine-dump FROM TO` は主人公の歩く者の値をフレームごとに出す）。3C-8c から、profile を読まない
  `--panel-flow FILE`（`tools/trace/ys_panel_flow.c`：パネルのセルを書いた命令と、セルが変わったときのセルと `--panel-flow-ram` の RAM）と、
  panel・common を読む `--panel-check`（`ys_panel_check.c`：RAM の次のレベル＝パネルの表示、バーの長さ＝最大 HP）。`tools/trace/panel_flow.py` が
  GOLD・EXP・H.P を手がかりに最大 HP・次のレベルの番地とタイルを導く。試験 `panel_flow_ysjp`（console、`jp`。北米版の対照つき）・
  `app_crop_ysjp`（プレイヤーの crop と敵の HP バー、北米版の絵と地図の外が同じ。実時間で単独。プレイヤーの要約に `Enemy HP bars:` の行）。
  3C-9 から、reward・common・engine を読む `--reward-check`（`tools/trace/ys_reward_check.c`：撃破のフックの時点で `reward.walker` の指す
  歩く者が、そのフレームに HP が 0 になったただ 1 体か、GOLD・EXP がフックの読んだ値どおりに書かれたか。`--reward-check-walker HEX` は
  わざと違う番地で失敗を見る）。試験 `reward_check_ysjp`（console、`jp`。北米版の対照つき）。`app_crop_ysjp` が reward popups も数える
  （要約の `Reward popups: N of M kill rewards shown.` の行）。番号：reward が 3C-9、RESUME で真っ黒になる件が 3C-10、intro が 3C-11。3C-11 から intro・screen を読む `--intro-log`
  （`tools/trace/ys_intro_log.c`、両方の版で共通：台本の画面のフェード、画面、マスク、RUN の受け付け）。試験 `intro_log_ysjp`（console、`jp`。
  北米版の対照つき）・`app_intro_ysjp`（console、`jp`、`--turbo`。Skip intro、BIOS の画面、Esc。06 の 19 章）。
  3D-1（06 の 23 章）：両方の版で共通の `--font-check`（`tools/trace/ys_font_check.c`：ゲームのフォントが VRAM にそろうフレームと、
  ゲームがそのタイルで背景マップに書いた語。`--font-check-shift N` はわざとずらして失敗を見る）。試験 `menu_font_ysjp`（console、`jp`。
  北米版の対照つき）。日本版で無効な機能は `CD track switch fix` だけ。
  3D-2（06 の 24 章）：Geargrafx との比較 `trace_boot_ysjp`・`trace_run_ysjp`・`session_{boot,fight,menu,equip}_ysjp`（console）と、記録の全部の
  lockstep `recomp_lockstep_{fight,menu,equip}_ysjp`（recomp）。`# menu` の行は PC 側の音楽なので、Geargrafx との比較では外す
  （`check_session.without_menu`）。`check_session.py`・`check_all_sessions.py --edition jp` が使える。
  3C-14（06 の 22 章）：日本版の装備の絵は `games/ys_jp/generated/equip/`（`equip_frames.py --edition jp`、記録 `session_20261222_220805`）、
  ライブラリ `equip_frames_jp`。試験 `equip_c_ysjp`（quick）・`equip_ysjp`（console、`jp`。`ys_trace_jp --equip-check`）。`music` は「フェード中に別の
  CD の曲へ替わる」場面＝ボス戦の記録を待つ（普通の GAME OVER では起きない [C]、06 の 22.3）。
  3C-13（06 の 21 章）：試験 `sfx_numbers_ysjp`（console、`jp`。記録のメニューの操作が $13・$12 を鳴らす）と `app_launcher_ysjp`
  （`launcher_sfx.bin` の番号と音）。
  3C-10（06 の 18 章）：メニューの間のチップ音楽（`runtime/app/menu_chip.c`）は BIOS の音のドライバの一歩を、BIOS 自身の入口 psg_driver
  （$E0E1 の JMP の先。TG 2.0 は $E6E8、System Card 3.0 は $E6CF。C の BIOS の合成 BIOS は自分へ飛ぶので C の BIOS の $E6E8）で走らせる。
  それまでは $E6E8 に固定で、日本版では閉じた後に背景と HUD が消えた。`ys_trace_jp` も `# menu` を再生する。試験 `app_menu_chip_ysjp`
  （console、`jp`。2 本目の記録 `session_20261220_180750`、`# menu` 7 回）。直す前に録った日本版の記録の `# menu` は、再生すると遊んだときと違う。
  `tools/trace/ram_match.py` が
  両方の版の記録を命令の対で照合し、`games/ys_jp/ram_check.txt` の番地を [C]／[U] にする。試験 `ram_opcodes_table`（quick）・
  `ram_match_ysjp`（console、`jp`。[C] の 35 バイトを固定）。profile に入れてよい日本版の RAM 番地は、06 の 8.6 の [C] と
  03 のシグネチャの [C]、実行のデータの流れで [C] にしたもの（06 の 11〜16 章）だけ。日本版のプレイの記録は `games/ys_jp/sessions/`（Git 管理、手順は 06 の 8.8。最初の 1 本 `session_20261218_161957` を 3C-8b で
  写した。2 本目 `session_20261220_180750` は 3C-10。ヘッダーの game・bios・save は北米版の記録と同じく相対パスに書き直した）。BIOS 必須の流れ（3B-5、`runtime/app/bios_file.c`）：引数なしで
  動かすと、ini（`~/Library/Application Support/YsIandII_JP/YsIandII_JP.ini`）の `bios_file` → なければファイル選択 →
  ゲームのフォルダの順に確かめる（BIOS が先）。CRC32 が profile と違えば警告して続ける（ログは毎回、窓はそのとき選んだ
  ときだけ）。開発（`.cue` を引数で渡す）は `--bios <syscard3.pce> <cue>` だけで、`--bios` がないと文を出して終了コード 1
  （ini は読まない）。開発のセーブは上流と同じ相対パス `saves/`（作業フォルダの下）。試験は `jp_boot_ysjp`（`console`。
  `tools/trace/run_boot_test.py`：Ys のオプションなしの `pce_trace` で、System Card 3.0 で日本版が起動して新しいゲームまで
  進む）、`app_version_ysjp`・`app_bios_required_ysjp`・`app_bios_flow_ysjp`（quick、ROM 不要。最後は
  `tools/app/run_bios_flow_test.py`：合成の CUE と BIOS で、BIOS の文・警告・ディスクの拒否の文）、`app_boot_ysjp`・
  `app_bios_player_ysjp`（`console`。`tools/app/run_app_boot_test.py`：`YsIandII_JP` が本物のディスクで 6000 フレームを
  落ちずに走る。後者はプレイヤーの流れで本物の BIOS とディスクを ini から読む）、`profile_ysjp`。
  ディスクとセッションの版（3B-6）：`app_disc_ysjp`（quick、ROM 不要。`tools/app/run_disc_test.py`：合成のフォルダで
  ディスクの確認の拒否の文 4 通り）、`app_disc_other_ysjp`（console。北米版のディスクのフォルダを拒否。なければ 77）、
  `app_session_ysjp`（quick、ROM 不要。`tools/app/run_session_edition_test.py`）。録画のヘッダーに `# edition: <版>` を書き
  （北米版も）、行のないセッションは `usa`。`--input` は版の違うセッションを拒否する（終了コード 1、
  `runtime/app/session_edition.c`。`check_layers.py` の規則 7 の唯一の例外）。Python のツールは `editions.session_edition`
  （`check_session.py --edition` は「期待する版」。違えば終了コード 2）。日本版の台本には `# edition: jp` が要る
  （`tests/input/ys_jp_boot.txt`）。
  `--version` はどの実行ファイルでも `<app_id> edition <edition_id>`。`--package --edition jp`（3B-7）は
  `dist/YsIandII_JP/`（実行ファイルと、`package/README_jp.txt` か `README_jp-macOS.txt` から作る `README.txt`）と `.zip` を作る
  （`all` は両方。`make_package.py` の `Package`）。日本版の試験 `app_start_ysjp`（quick）・`app_launcher_ysjp`・
  `app_package_ysjp`（package）は ini に `bios_file` を書く。ランチャーの最初の表紙の名前と年は profile の
  `identity.launcher_name`・`launcher_date`（ASCII だけ）。ツールの `--edition` は `tools_edition_args`（quick）が確かめ、
  装備のプレビューは日本版を終了コード 1 で拒む（`make_icon.py` は版の引数なし。絵は共通）。北米版の本体の試験名・ライブラリ名（`recomp_*_ys`、`ys_recomp`、
  `equip_frames`）は変えない（3C の Q3）。日本版は `_ysjp` と `ys_jp_recomp`。

### CI（GitHub Actions、Windows x64）
- `.github/workflows/windows-ci.yml`：試験対象のコミットと基準（`06b62c6`）を同じ runner でビルドし、ROM 不要の試験を
  比べる（`tools/ci/ctest_report.py`。77 の skip は別に数える）。`.rc` は `rc.exe` で単独に確かめる（`tools/ci/check_rc.py`）。
  build.ps1 の `-VsPath` は CI 用（省略時は今と同じ）。詳細：review_portability/08_plan_b_github_actions.md。

### 基準
- 基準コミット：local_analysis/BASELINE_COMMIT.txt（7452c1b）
- PCERecomp：local_analysis/BASELINE_SUBMODULES.txt（1b9d25a）

## 報告
- 文書と報告は日本語で書く。コード中のコメントと識別子は英語で書く。
- 各 Phase の終了時に、変更ファイル一覧、git diff --stat、実行したコマンド、試験結果、
  未実施の項目（特に Windows の実機での確認待ち）、未解決事項を報告する。

## セッション再開時
最初に git status、git log --oneline -15、review_* 配下を確認し、
現在の Phase と次の作業だけを報告する。確認が終わるまでファイルを変更しない。
