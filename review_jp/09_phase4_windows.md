# Phase 4-3：Windows の実機での確認の手順

- 作成：2026-12-26。計画と合格の条件は `08_phase4_plan.md` の 4-3。結果は 08 の 8 章に書く。
- 状態：**未実施** [W]。Phase 4 は macOS の分だけで締めた（2026-12-26、`08` の 8 章）。Windows を使うとき、または人に渡す前に、この手順を行う。この手順のコマンドは、Windows ではまだ動かしていない（M3・3B の手順で通った形をもとにした）。
- 確かめるもの（候補版）：**`9ac9321`**、PCERecomp **`dc219ff`**。これより後のコミットは文書だけ [C]。
- 3A〜3E の確認待ちを、この 1 回にまとめる（Q74）。古い手順（`05_phase3a_plan.md` の 14.4、`04_phase3b_plan.md` の 17.8、`06_phase3c_plan.md` の W3C・W3D、
  `07` の W3E）は、失敗したときに段を探すためだけに使う。
- 時間 [A]：ビルド 1 回と試験で 2 時間前後（試験だけで約 40 分）。手での確認は別に 20〜30 分。日を分けてもよい。

**途中で失敗しても、直さない。** 失敗したところのファイルを残し、9 の「貼るもの」を送る。続けられる手順はそのまま続けてよい。
コードを直すと候補版が替わり、試験をやり直すことになるため、先に原因を調べる。

---

## 0. Mac から持っていくもの

| Mac の場所 | Windows の場所 | 中身 |
|---|---|---|
| `roms/jp/` の中身すべて | `C:\work\YsRecomp\roms\jp\` | 日本版の .cue 1 つと .bin 43 本 |
| `roms/bios/syscard3.pce` | `C:\work\YsRecomp\roms\bios\syscard3.pce` | System Card 3.0 |
| `local_analysis/p4_state/`（フォルダごと） | `C:\work\p4_state\` | ステートの比較用（V5） |

- 北米版のディスクと BIOS は、M3 のときに置いたものをそのまま使う。
- USB メモリーなどで手で渡す。どれもディスクか BIOS のデータを含むので、**Git にも、ネット上の置き場にも入れない**。

## 1. 準備と版の記録（V0）

PowerShell を 1 つ開き、最後まで同じ窓を使う（閉じたら、この節の最初の 2 行をもう一度実行する）。
電源の設定で、作業の間はスリープしないようにしておく。

```powershell
cd C:\work\YsRecomp
$env:Path = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;" + $env:Path
git status --short
git fetch
git checkout 9ac9321
git submodule sync
git submodule update
```

- 最初の `git status --short` で `??` 以外の行が出たら、先へ進まずに知らせる。
- `git checkout` で `detached HEAD` と出るのは正常。

```powershell
& {
  git log --oneline -1
  git -C external/PCERecomp log --oneline -1
  (Get-CimInstance Win32_OperatingSystem | Select-Object Caption, Version | Out-String).Trim()
  "cores: $([Environment]::ProcessorCount)"
  python --version
  cmake --version | Select-Object -First 1
  Get-ChildItem "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC" | ForEach-Object { "MSVC $($_.Name)" }
  git -C external/PCERecomp/reference/Geargrafx rev-parse HEAD
  git -C external/PCERecomp/reference/huc6280-tests rev-parse HEAD
  "jp bins: $((Get-ChildItem roms\jp -Filter *.bin).Count)"
  (Get-FileHash -Algorithm SHA1 "roms\jp\Ys I & II (Japan).cue").Hash
  (Get-FileHash -Algorithm SHA1 roms\bios\syscard3.pce).Hash
} *> p4_versions.txt
Get-Content p4_versions.txt
```

見えるはずのもの：

- `9ac9321` と `dc219ff`
- Geargrafx `3d6345c4…`、HuC6280 の試験 `4ce378e0…`（M3 で入れたもの。なければ `review_portability/11_m3_summary.md` の 5.1）
- `jp bins: 43`、.cue の SHA-1 `BDB25F76…`、BIOS の SHA-1 `79F5FF55…`

比較用のツールを作り直す。前のものが残っていても必ず実行する（読み方を直したため。`07` の 12.7）。

```powershell
.\external\PCERecomp\tools\reference_trace\build.ps1 *> p4_gg_build.txt
Get-Item external\PCERecomp\tools\reference_trace\build\Release\gg_*.exe | Select-Object Name, LastWriteTime
```

`gg_trace.exe` と `gg_cdinfo.exe` の 2 つが出て、`gg_trace.exe` の日時が今なら OK。

## 2. 始めからのビルド（V1）

次の 1 行目で `True` が出たら、`build` の中で遊んだセーブがある。残したいなら、先に `saves` を別の場所へ写す。

```powershell
Test-Path build\Release\saves
Remove-Item -Recurse -Force build
.\build.ps1 *> p4_build.txt
Get-Content p4_build.txt
ctest --test-dir build -C Release -N *> p4_names.txt
Select-String -Path p4_names.txt -Pattern "Total Tests"
Select-String -Path build\CMakeCache.txt -Pattern "^YS_(USA|JP)_(CUE|BIOS)"
build\Release\YsIandII_JP.exe --version
build\Release\YsIandII_JP.exe --features
build\Release\YsRecomp.exe --features
```

- `p4_build.txt` の最後が `Built.`。警告は `main.c(2484…)` の `C4457` だけ（2 つの版が同じファイルをコンパイルするので、同じ行が 2 回出てもよい）。
- `Total Tests: 167`（macOS と同じはず [A]）。違ったら、そのまま続けて `p4_names.txt` を送る。
- `--version` は `YsIandII_JP edition jp`。`--features` の最後は、日本版が `1 of 12`、北米版が `0 of 12`。

## 3. 全試験（V2）

試験の間はパソコンをほかのことに使わない。窓は出ず、音も鳴らない。

```powershell
ctest --test-dir build -C Release -LE history -j 2 --repeat until-pass:2 --output-on-failure *> p4_testall.txt
Copy-Item build\Testing\Temporary\LastTest.log p4_testall_last.txt
ctest --test-dir build -C Release -L history -j 2 --repeat until-pass:2 --output-on-failure *> p4_hist.txt
Copy-Item build\Testing\Temporary\LastTest.log p4_hist_last.txt
Select-String -Path p4_testall.txt, p4_hist.txt -Pattern "tests passed|\*\*\*|Total Test time"
```

- history 以外が 157 本、history が 10 本。どちらも `100% tests passed`。
- `***Skipped` は `perf_ys` の 1 本だけ（基準のビルドがないため。M3 と同じ）。**ほかに skip があれば、合格ではない**：ディスク、BIOS、`gg_trace` のどれかが
  見つかっていない。
- `***Failed` は、2 回目で合格していても 1 件として記録する（1 回目に失敗したことが分かるように）。

## 4. `app_prep_ys` を 5 回（V4、B8-1）

ほかのアプリを閉じ、終わるまで（10 分ほど [A]）何もしない。

```powershell
(Get-CimInstance Win32_Processor | Measure-Object -Property LoadPercentage -Average).Average
ctest --test-dir build -C Release -R "^app_prep_ys$" --repeat until-fail:5 --output-on-failure *> p4_prep.txt
Select-String -Path p4_prep.txt -Pattern "Passed|\*\*\*|tests passed|missing in the"
```

- 1 行目は今の負荷（%）。10 より大きければ、少し待ってから始める。
- 5 回とも合格なら OK。until-fail は 1 回でも失敗したところで止まる。

## 5. パッケージ（V3）

```powershell
.\build.ps1 -Package *> p4_package.txt
Get-Content p4_package.txt
python -c "import zipfile;[print(z,i.filename,i.file_size) for z in ('dist/YsRecomp.zip','dist/YsIandII_JP.zip') for i in zipfile.ZipFile(z).infolist()]" *> p4_zip.txt
Get-Content p4_zip.txt
```

- `100% tests passed`（4 本）と、2 つの版の `Package:`・`Zip:` の行。
- zip の中は、`.exe`、`README.txt`、`launcher\` の絵。北米版の zip には、前に `dist\YsRecomp` で遊んでいれば `menu_font.bin`・`launcher_sfx.bin` も入る。
  `saves`・`sessions`・`states`・`.ini`・ROM・BIOS は入らない。
- `menu_font.bin is not in …` という `Note:` は、まだ遊んでいないときに出る正常な知らせ。

## 6. Mac のステートを Windows で使う（V5 の前半、E-2）

数字での比較。Mac で保存したステートから 4764 フレーム動かし、絵・音・本体の状態を Mac の結果と比べる。

```powershell
$p4 = "C:\work\p4_state"
$disc = "roms\jp\Ys I & II (Japan).cue"
build\Release\ys_trace_jp.exe --frame --hashes $p4\mac_frames_on_win.txt --state-hashes $p4\mac_state_on_win.txt --state-hashes-in 4700 4764 --input $p4\mac_slot.txt --bios roms\bios\syscard3.pce $disc 4764 $p4\x.ppm *> p4_state_run.txt
Get-Content p4_state_run.txt
"frames: $((Get-Content $p4\mac_frames_on_win.txt).Count) lines, different: $(@(Compare-Object (Get-Content $p4\mac_frames.txt) (Get-Content $p4\mac_frames_on_win.txt)).Count)" | Tee-Object p4_state.txt
"state: $((Get-Content $p4\mac_state_on_win.txt).Count) lines, different: $(@(Compare-Object (Get-Content $p4\mac_state.txt) (Get-Content $p4\mac_state_on_win.txt)).Count)" | Tee-Object -Append p4_state.txt
```

- `The session starts from a save state: loaded` が出る。
- `frames: 4764 lines, different: 0` と `state: 65 lines, different: 0` なら、Windows でも Mac と完全に同じように続く。
- ロードを断られたら、その文を記録する（それも E-2 の答えになる）。

## 7. 手での確認（V6 と、V5 の残り）

### 7.1 日本版（zip から、初めて使う人として）

```powershell
Test-Path C:\work\p4_jp
Expand-Archive dist\YsIandII_JP.zip C:\work\p4_jp
C:\work\p4_jp\YsIandII_JP\YsIandII_JP.exe
```

1 行目が `True`（前のものがある）なら、2・3 行目の `p4_jp` を別の名前にする。

| # | すること | 見えるはずのもの |
|---|---|---|
| J1 | 起動する | BIOS を選ぶ窓 → `syscard3.pce` を選ぶ → フォルダを選ぶ窓 → `roms\jp` を選ぶ → ランチャー |
| J2 | ランチャーを 10 秒ほど開いておき、左右キー、Ys III で Enter | カーソルの音と「未発売」の音が鳴る |
| J3 | Ys I & II で Enter。System Card の画面で RUN（Enter）、続けて Enter | 著作権の画面まで飛び、ゲームが始められる |
| J4 | 新しいゲームを始め、動けるようになったら F5。少し歩いて F7 | F5 の場面に戻る。音も続く |
| J5 | Esc でメニューを開く | ゲームと同じ太い英字。`Save state`・`Load state` がある |
| J6 | Resume を 3 回ほど繰り返す | 閉じるたびに背景と HUD が元どおり |
| J7 | HUD を見る（`Crop border` は最初から Fill）。そのあと `Crop border` を Wide にする | Fill では枠が切られ、HUD が下に出て、NEXT の数字が GOLD と同じ形。Wide にすると絵の出方が変わる |
| J8 | 終了し、もう一度起動する | 窓が出ずにランチャーが開く。`Crop border` が Wide のまま |
| J9 | 終了し、下の「Mac のスロット」を実行してから起動。ゲームに入り、Esc → Load state → スロット 4 | `C:\work\p4_state\mac_scene.png` と同じ場面（H.P 035/035、GOLD 02840）から続けられる |
| J10 | J9 の場面の近くで敵と戦って倒す（`Enemy HP bars`・`Reward popups` は最初からオン） | 敵の上に HP バー。倒すと `+N EXP`・`+N GOLD` が出る |
| J11 | エクスプローラーで `.exe` を見る。`README.txt` をメモ帳で開く | アイコンがある。日本語が化けない |

Mac のスロット（J9 の前に、ゲームを終了してから）：

```powershell
Copy-Item C:\work\p4_state\mac_slot.state C:\work\p4_jp\YsIandII_JP\states\slot4.state
```

### 7.2 北米版

```powershell
dist\YsRecomp\YsRecomp.exe
```

| # | すること | 見えるはずのもの |
|---|---|---|
| U1 | 起動し、続きから 5 分ほど遊ぶ | M3 のときと同じように動く |
| U2 | Esc のメニューを見る | `Save state`・`Load state` が**ない** |
| U3 | ゲームの中でセーブして終了し、もう一度起動する | セーブと設定が残っている。`Crop border` が日本版で選んだ Wide に変わっていない（北米版で前から Wide にしていた場合は、前のまま） |

### 7.3 Windows のステートを Mac へ（V5 の後半）

J4 で F5 を押したときのスロット 1 を使う。

```powershell
Copy-Item C:\work\p4_jp\YsIandII_JP\states\slot1.state $p4\win_slot.state
build\Release\ys_trace_jp.exe --frame --hashes $p4\win_frames.txt --state-hashes $p4\win_state.txt --state-hashes-in 4700 4764 --input $p4\win_slot.txt --bios roms\bios\syscard3.pce $disc 4764 $p4\y.ppm *> p4_state_win.txt
Get-Content p4_state_win.txt
```

`C:\work\p4_state\` をフォルダごと Mac の `local_analysis/p4_state_win/` に写す。Mac での比較は AI が行う。

## 8. まとめ（V7）

```powershell
git status --short *> p4_status.txt
Get-Content p4_status.txt
Select-String -Path p4_build.txt, p4_testall.txt, p4_hist.txt, p4_prep.txt, p4_package.txt, p4_state_run.txt, p4_state_win.txt, p4_state.txt -Pattern "warning|error|Built|tests passed|\*\*\*|Total Test time|missing in the|Package:|Zip:|Note:|save state|different:" |
  ForEach-Object { "$($_.Filename): $($_.Line.Trim())" } | Set-Content -Encoding utf8 p4_results.txt
Select-String -Path p4_testall.txt, p4_hist.txt, p4_prep.txt -Pattern "Test +#\d+:" |
  ForEach-Object { "$($_.Filename): $($_.Line.Trim())" } | Set-Content -Encoding utf8 p4_tests.txt
```

`p4_status.txt` は、`??` のログ（`p4_*.txt` や前のログ）だけなら OK。

終わったら、ブランチに戻しておく。

```powershell
git checkout feature/japanese-disc-support
```

## 9. 貼るもの

1. `p4_versions.txt`、`p4_results.txt`、`p4_tests.txt`、`p4_zip.txt`、`p4_status.txt` の中身。長ければ、ファイルを `local_analysis/p4_windows/` に写すだけでもよい。
2. 手での確認の結果を番号で（例：`J1〜J11 OK、U1〜U3 OK`）。違うものは、どの画面で何が見えたか。
3. 失敗した試験があれば、`p4_testall_last.txt` か `p4_hist_last.txt` も。

ログにはパソコンのユーザー名の入ったパスが出ることがある。このリポジトリには入れない。

## 10. 合格の条件との対応

| 計画（08） | ここ | 合格 |
|---|---|---|
| V0 | 1 | 候補版とサブモジュールの番号が同じ。`gg_trace` を作り直した |
| V1 | 2 | ビルドが成功し、警告は C4457 の 1 か所だけ |
| V2 | 3 | 167 本、失敗 0、skip は `perf_ys` だけ |
| V3 | 5 | `package` の 4 本が合格し、zip の中身が上のとおり |
| V4 | 4 | 5 回とも合格（B8-1 を閉じる） |
| V5 | 6、J9、7.3 | 両方の向きで同じ結果。または、断る文を記録した（E-2 を閉じる） |
| V6 | 7.1、7.2 | J1〜J11、U1〜U3 が OK |
| V7 | 8 | `??` のログだけ |
