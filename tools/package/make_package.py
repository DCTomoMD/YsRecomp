"""Builds the player package: FOLDER/YsRecomp/ with YsRecomp.exe + README.txt, and FOLDER/YsRecomp.zip.
If the user's launcher images are in docs/ (outside Git), they go into YsRecomp/launcher/.

Nothing from the disc, the BIOS, the configuration or the saves goes into the package (YsRecomp.ini and saves/
are created next to the .exe the first time the player runs it). Before building, checks that the .exe:
  - does not need the "Visual C++ Redistributable" (does not import VCRUNTIME140.dll or api-ms-win-crt-*);
  - has the icon (runtime/host/win/ysrecomp.ico) embedded.

macOS (M3-6): FOLDER/YsRecomp/ with YsRecomp.app + README.txt (from package/README-macOS.txt), and FOLDER/YsRecomp.zip
made with ditto (keeps the executable bit and the app's signature). The executable given is the one inside the app
(YsRecomp.app/Contents/MacOS/YsRecomp, CMake's $<TARGET_FILE>). Before building, checks that the app's signature is
valid (codesign) and that it has its icon and launcher images. The player's settings and saves live in
~/Library/Application Support/YsRecomp/, never in the package folder, so the folder is made anew each time; the files
the program makes from the disc (menu_font.bin, launcher_sfx.bin) are not shipped (the program makes them on the
first start).

Editions (Phase 3B-7): --edition jp packages YsIandII_JP the same way (FOLDER/YsIandII_JP/ with YsIandII_JP.exe or
.app + README.txt from package/README_jp.txt or README_jp-macOS.txt, and FOLDER/YsIandII_JP.zip). It makes
menu_font.bin and launcher_sfx.bin on the first start too (not shipped; on Windows, kept when the folder is made anew).
The icon and the launcher images are the USA edition's (review_jp/04_phase3b_plan.md, Q4 and Q7-1).

Usage: make_package.py [--edition usa|jp] YsRecomp.exe OUTPUT_FOLDER
       make_package.py [--edition usa|jp] YsRecomp.app/Contents/MacOS/YsRecomp OUTPUT_FOLDER   (macOS)
       (the folder, .exe, .zip and .ini names come from the edition's executable name, tools/editions.py)
"""
import argparse
import os
import shutil
import subprocess
import sys
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import editions  # noqa: E402

MACOS = sys.platform == "darwin"
ICON = os.path.join(ROOT, "runtime", "host", "win", "ysrecomp.ico")


class Package:
    """What one edition's package holds (names from tools/editions.py)."""

    # README of each edition (Windows, macOS) and the files its program makes from the disc on the first run
    README = {"usa": ("README.txt", "README-macOS.txt"), "jp": ("README_jp.txt", "README_jp-macOS.txt")}
    GAME_DATA = {"usa": ("menu_font.bin", "launcher_sfx.bin"),
                 "jp": ("menu_font.bin", "launcher_sfx.bin")}

    # What else the player makes there: the save states (only in the editions whose profile has them)
    PLAYER_DATA = {"usa": (), "jp": ("states",)}

    def __init__(self, edition=editions.DEFAULT):
        self.edition = edition
        self.exe = editions.get(edition).exe
        if edition not in self.README:
            raise SystemExit(f"make_package: no package for edition {edition} yet")
        self.readme = os.path.join(ROOT, "package", self.README[edition][0])
        self.readme_macos = os.path.join(ROOT, "package", self.README[edition][1])
        self.files = (f"{self.exe}.exe", "README.txt")
        self.game_data = self.GAME_DATA[edition]
        self.keep = (f"{self.exe}.ini", "saves", "sessions") + self.PLAYER_DATA[edition] + self.game_data


# The USA edition's names (the tests of app_package_ys use them)
_USA = Package()
README, README_MACOS = _USA.readme, _USA.readme_macos
EXE = _USA.exe  # YsRecomp
FILES = _USA.files
KEEP = _USA.keep
GAME_DATA = _USA.game_data
# Start menu images: pixel-art CD cases and the logo, made by the user (nothing from the disc)
LAUNCHER_IMAGES = ("Ys Logo.jpg", "YS I II.jpg", "Ys III.jpg", "Ys IV.jpg")


def launcher_images():
    """The launcher images that exist in docs/."""
    return [n for n in LAUNCHER_IMAGES if os.path.isfile(os.path.join(ROOT, "docs", n))]


def check_exe(exe):
    """List of problems with the .exe (empty = ready for the package)."""
    problems = []
    with open(exe, "rb") as f:
        data = f.read()
    low = data.lower()
    for dll in (b"vcruntime140", b"api-ms-win-crt-"):
        if dll in low:
            problems.append(f"the .exe depends on {dll.decode()}* (compile with /MT)")
    with open(ICON, "rb") as f:
        ico = f.read()
    png = ico.find(b"\x89PNG")  # the 256 px image, stored whole in the .exe resource
    if png < 0 or ico[png:] not in data:
        problems.append("the .exe does not have the icon embedded")
    return problems


def app_bundle(exe):
    """macOS: the .app that holds the executable (APP/Contents/MacOS/NAME), or None."""
    macos = os.path.dirname(os.path.abspath(exe))
    app = os.path.dirname(os.path.dirname(macos))
    if os.path.basename(macos) == "MacOS" and app.endswith(".app"):
        return app
    return None


def check_app(app, exe_name=EXE):
    """List of problems with the .app (empty = ready for the package)."""
    problems = []
    r = subprocess.run(["codesign", "--verify", "--strict", app], capture_output=True, text=True)
    if r.returncode != 0:
        problems.append(f"the app's signature is not valid: {r.stderr.strip()}")
    res = os.path.join(app, "Contents", "Resources")
    if not os.path.isfile(os.path.join(res, f"{exe_name}.icns")):
        problems.append(f"the app has no icon ({exe_name}.icns)")
    for name in launcher_images():
        if not os.path.isfile(os.path.join(res, "launcher", name)):
            problems.append(f"the app has no launcher image {name}")
    return problems


def make_macos(exe, out, p=_USA):
    """The macOS package (see the top of this file)."""
    app = app_bundle(exe)
    if not app:
        print(f"ERROR: {exe} is not inside a .app (expected NAME.app/Contents/MacOS/NAME)")
        return None
    if os.path.basename(app) != f"{p.exe}.app":
        print(f"ERROR: {app} is not the {p.edition} edition's app ({p.exe}.app)")
        return None
    problems = check_app(app, p.exe)
    if problems:
        for problem in problems:
            print(f"ERROR: {problem}")
        return None
    folder = os.path.join(out, p.exe)
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder)
    # ditto copies the bundle as it is (signature, executable bit, symbolic links)
    subprocess.run(["ditto", app, os.path.join(folder, f"{p.exe}.app")], check=True)
    shutil.copy2(p.readme_macos, os.path.join(folder, "README.txt"))
    zip_path = os.path.join(out, f"{p.exe}.zip")
    if os.path.exists(zip_path):
        os.remove(zip_path)
    # --norsrc --noextattr: no resource forks or extended attributes (download marks, Finder data) in the zip; the
    # signature is in the bundle's files (Contents/_CodeSignature), so it goes along
    subprocess.run(["ditto", "-c", "-k", "--norsrc", "--noextattr", "--keepParent", folder, zip_path], check=True)
    return folder, zip_path


def make(exe, out, edition=editions.DEFAULT):
    p = Package(edition)
    if MACOS:
        return make_macos(exe, out, p)
    if os.path.splitext(os.path.basename(exe))[0] != p.exe:
        print(f"ERROR: {exe} is not the {edition} edition's executable ({p.exe}.exe)")
        return None
    problems = check_exe(exe)
    if problems:
        for problem in problems:
            print(f"ERROR: {problem}")
        return None
    folder = os.path.join(out, p.exe)
    # What the player created by playing in this folder (configuration, saves, recorded sessions) stays
    os.makedirs(folder, exist_ok=True)
    for name in os.listdir(folder):
        if name in p.keep:
            continue
        path = os.path.join(folder, name)
        if os.path.isdir(path):
            shutil.rmtree(path)
        else:
            os.remove(path)
    shutil.copy2(exe, os.path.join(folder, f"{p.exe}.exe"))
    # README with Windows line endings (old Notepad)
    with open(p.readme, encoding="utf-8") as f:
        text = f.read()
    with open(os.path.join(folder, "README.txt"), "w", encoding="utf-8", newline="\r\n") as f:
        f.write(text)
    images = launcher_images()
    if images:
        os.makedirs(os.path.join(folder, "launcher"))
        for name in images:
            shutil.copy2(os.path.join(ROOT, "docs", name), os.path.join(folder, "launcher", name))
    zip_path = os.path.join(out, f"{p.exe}.zip")
    with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name in p.files:
            z.write(os.path.join(folder, name), f"{p.exe}/{name}")
        for name in images:
            z.write(os.path.join(folder, "launcher", name), f"{p.exe}/launcher/{name}")
        # The menu font and the launcher sound effects, made by the program from the disc on its first run here:
        # shipped so the player sees the menu font and hears the launcher right away (without them the program
        # makes them again from the player's disc).
        for name in p.game_data:
            if os.path.isfile(os.path.join(folder, name)):
                z.write(os.path.join(folder, name), f"{p.exe}/{name}")
            else:
                print(f"Note: {name} is not in {folder} (run the game once from there): not in the zip.")
    return folder, zip_path


def main():
    ap = argparse.ArgumentParser(description="Builds the player package (see the top of this file).")
    ap.add_argument("exe")
    ap.add_argument("out")
    editions.add_argument(ap)
    a = ap.parse_args()
    r = make(a.exe, a.out, a.edition)
    if not r:
        return 1
    folder, zip_path = r
    print(f"Package: {folder}")
    print(f"Zip:     {zip_path} ({os.path.getsize(zip_path) // 1024} KB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
