#!/usr/bin/env python3
"""Builds the Linux packages in dist/:

    scripts/build-linux.py              all of them
    scripts/build-linux.py deb          binark-project-manager_<version>_amd64.deb, for Debian and Ubuntu
    scripts/build-linux.py appimage     Binark-Project-Manager-<version>-x86_64.AppImage, for any distribution
    scripts/build-linux.py tar          binark-project-manager-<version>-linux-x86_64.tar.gz, runs from any folder

Every package brings its own Qt, so it works where the system's Qt is older than 6.9.
Needs Qt 6.9 or newer from qt.io (QT_HOST, default ~/Qt/6.11.2/gcc_64), CMake, Ninja and dpkg-dev.
The AppImage also needs appimagetool; it is downloaded to .toolchain/ the first time.
"""
import json, os, re, shutil, subprocess, sys, tarfile, urllib.request
from pathlib import Path

APP, NAME = "binark-project-manager", "Binark - Project Manager"
root = Path(__file__).resolve().parent.parent
qt = Path(os.environ.get("QT_HOST", Path.home() / "Qt/6.11.2/gcc_64"))
build = Path(os.environ.get("BINARK_BUILD", root / "build-linux"))
dist = Path(os.environ.get("BINARK_DIST", root / "dist"))
version = re.search(r"project\(Binark VERSION ([\d.]+)", (root / "CMakeLists.txt").read_text())[1]
wanted = sys.argv[1:] or ["deb", "appimage", "tar"]
if any(w not in ("deb", "appimage", "tar") for w in wanted):
    sys.exit(__doc__)

DESCRIPTION = """Plan projects, track work and keep notes
 Binark keeps projects, tasks, bugs, notes, meetings, a canvas for
 sketches and saved Claude Code sessions in one place. Everything stays
 on this computer, and is also kept as a folder of Markdown files that
 AI agents can read and edit."""

# Found on every desktop system, and tied to its drivers or its C library: never bundled.
SYSTEM = re.compile(r"^(ld-linux|libc|libm|libdl|librt|libpthread|libresolv|libutil|libstdc\+\+|libgcc_s|"
                    r"libGL|libEGL|libGLX|libOpenGL|libGLdispatch|libdrm|libgbm|libX11|libxcb\.so|libX11-xcb|"
                    r"libfontconfig|libfreetype|libexpat|libz\.|libuuid|libdbus-1|libudev|libwayland-|libharfbuzz|"
                    r"libgthread|libglib|libgobject|libgio|libgmodule|libsystemd|libselinux|libmount|libblkid|libffi|libpcre2-8|"
                    r"libgssapi_krb5|libkrb5|libk5crypto|libkeyutils|libcom_err)")


def run(*command, **options):
    return subprocess.run([str(c) for c in command], check=True, text=True, **options)


def needed(f):
    return re.findall(r"\(NEEDED\).*\[(.+)\]", run("readelf", "-d", f, capture_output=True).stdout)


def compile_app():
    run("cmake", "-S", root, "-B", build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release", f"-DCMAKE_PREFIX_PATH={qt}",
        stdout=subprocess.DEVNULL)
    run("cmake", "--build", build, "--target", "binark", "-j", os.environ.get("JOBS", str(max(1, (os.cpu_count() or 2) - 1))))


def stage():
    """The app with the parts of Qt it uses, laid out like Qt itself: bin, lib, plugins, qml."""
    home = build / "stage"
    shutil.rmtree(home, ignore_errors=True)
    for d in ("bin", "lib", "plugins", "qml"):
        (home / d).mkdir(parents=True)
    run("cmake", "--install", build, "--prefix", build / "installed", "--component", "client", stdout=subprocess.DEVNULL)
    shutil.copy2(build / "installed/bin" / APP, home / "bin" / APP)  # unlike the one in the build folder, looks for Qt in ../lib
    (home / "bin/qt.conf").write_text("[Paths]\nPrefix=..\n")

    for plugin in ["platforms/libqxcb.so", "platforms/libqwayland.so", "platformthemes/libqxdgdesktopportal.so",
                   "sqldrivers/libqsqlite.so", "imageformats/libqsvg.so", "imageformats/libqico.so",
                   "iconengines/libqsvgicon.so", "xcbglintegrations/*",
                   "wayland-shell-integration/libxdg-shell.so", "wayland-decoration-client/*",
                   "wayland-graphics-integration-client/libqt-plugin-wayland-egl.so",
                   "wayland-graphics-integration-client/libdmabuf-server.so", "platforminputcontexts/*"]:
        found = list((qt / "plugins").glob(plugin))
        if not found:
            sys.exit(f"Qt plugin not found: {plugin}")
        for f in found:
            (home / "plugins" / f.parent.name).mkdir(exist_ok=True)
            shutil.copy2(f, home / "plugins" / f.parent.name)

    scan = run(qt / "libexec/qmlimportscanner", "-rootPath", root / "app/ui", "-importPath", qt / "qml", capture_output=True)
    for module in json.loads(scan.stdout):
        path, rel = module.get("path"), module.get("relativePath")
        # Binark uses the Basic style only.
        if not path or not rel or re.search(r"Controls/(Fusion|Imagine|Material|Universal|FluentWinUI3|Windows|macOS|iOS)", rel):
            continue
        (home / "qml" / rel).mkdir(parents=True, exist_ok=True)
        for f in Path(path).iterdir():
            if f.is_file() and (f.name == "qmldir" or f.suffix in (".so", ".qml", ".js", ".mjs")):
                shutil.copy2(f, home / "qml" / rel)

    todo = [home / "bin" / APP, *home.rglob("*.so")]
    while todo:
        for lib in needed(todo.pop()):
            if (qt / "lib" / lib).exists() and not (home / "lib" / lib).exists():
                shutil.copy2(qt / "lib" / lib, home / "lib" / lib)
                todo.append(home / "lib" / lib)
    run("strip", "--strip-unneeded", *binaries(home))
    shutil.copy2(root / "LICENSE", home / "LICENSE")
    (home / "THIRD-PARTY.txt").write_text(
        "Binark - Project Manager includes Qt (https://www.qt.io), used under the GNU LGPL version 3,\n"
        "and the Noto Sans fonts, used under the SIL Open Font License 1.1.\n")
    return home


def binaries(home):
    return [home / "bin" / APP, *(f for f in home.rglob("*.so*") if f.is_file() and not f.is_symlink())]


def permissions(tree, executables):
    for f in [tree, *tree.rglob("*")]:
        if not f.is_symlink():
            f.chmod(0o755 if f.is_dir() or f in executables else 0o644)


def desktop_entry():
    return (root / f"app/{APP}.desktop").read_text()


def deb(home):
    tree = build / "deb"
    shutil.rmtree(tree, ignore_errors=True)
    opt = tree / "opt" / APP
    shutil.copytree(home, opt, symlinks=True)
    (tree / "usr/bin").mkdir(parents=True)
    (tree / "usr/bin" / APP).symlink_to(f"/opt/{APP}/bin/{APP}")
    applications, icons, doc = tree / "usr/share/applications", tree / "usr/share/icons/hicolor/256x256/apps", tree / "usr/share/doc" / APP
    for d in (applications, icons, doc):
        d.mkdir(parents=True)
    (applications / f"{APP}.desktop").write_text(desktop_entry())
    shutil.copy2(root / "app/theme/images/icon.png", icons / f"{APP}.png")
    (doc / "copyright").write_text(f"{NAME}\nhttps://github.com/train2128/Binark-Project-Manager\n\n" + (root / "LICENSE").read_text() +
                                   "\nIncludes Qt (https://www.qt.io), used under the GNU LGPL version 3:\n"
                                   "/usr/share/common-licenses/LGPL-3\nIncludes the Noto Sans fonts, under the SIL Open Font License 1.1.\n")

    # Let Debian work out which of its packages the remaining libraries come from.
    (tree / "debian").mkdir()
    (tree / "debian/control").write_text(f"Source: {APP}\n\nPackage: {APP}\nArchitecture: amd64\n")
    depends = run("dpkg-shlibdeps", "-O", "--ignore-missing-info", f"-l{opt / 'lib'}", *(f"-e{b}" for b in binaries(opt)),
                  cwd=tree, capture_output=True).stdout.split("shlibs:Depends=")[1].strip()
    shutil.rmtree(tree / "debian")
    # The system's Qt is not used. Depending on its exact version would block system updates.
    depends = ", ".join(d for d in depends.split(", ") if not re.match(r"(libqt6|qt6-|qml6-)", d))

    permissions(tree, {opt / "bin" / APP})
    size = sum(f.stat().st_size for f in tree.rglob("*") if f.is_file() and not f.is_symlink()) // 1024
    (tree / "DEBIAN").mkdir()
    (tree / "DEBIAN/control").write_text(f"""Package: {APP}
Version: {version}
Architecture: amd64
Maintainer: train2128 <132714863+train2128@users.noreply.github.com>
Installed-Size: {size}
Depends: {depends}
Recommends: xdg-utils, xdg-desktop-portal
Section: misc
Priority: optional
Homepage: https://github.com/train2128/Binark-Project-Manager
Description: {DESCRIPTION}
""")
    out = dist / f"{APP}_{version}_amd64.deb"
    run("dpkg-deb", "--root-owner-group", "--build", tree, out, stdout=subprocess.DEVNULL)
    return out


def appimagetool():
    tool = root / ".toolchain/appimagetool-x86_64.AppImage"
    if not tool.exists():
        tool.parent.mkdir(exist_ok=True)
        print("Downloading appimagetool")
        urllib.request.urlretrieve("https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage", tool)
        tool.chmod(0o755)
    return tool


def appimage(home):
    appdir = build / "AppDir"
    shutil.rmtree(appdir, ignore_errors=True)
    usr = appdir / "usr"
    shutil.copytree(home, usr, symlinks=True)
    # Unlike a .deb, an AppImage cannot ask for libraries, so it brings the ones a system may lack.
    ldconfig = shutil.which("ldconfig") or "/sbin/ldconfig"
    known = run(ldconfig, "-p", capture_output=True).stdout
    todo, seen = binaries(usr), set()
    while todo:
        for lib in needed(todo.pop()):
            if lib in seen or (usr / "lib" / lib).exists() or SYSTEM.match(lib):
                continue
            seen.add(lib)
            found = re.search(rf"^\s*{re.escape(lib)} \(libc6,x86-64.*=> (\S+)", known, re.M)
            if found:
                shutil.copy2(found[1], usr / "lib" / lib)
                todo.append(usr / "lib" / lib)
    (appdir / f"{APP}.desktop").write_text(desktop_entry())
    shutil.copy2(root / "app/theme/images/icon.png", appdir / f"{APP}.png")
    (appdir / ".DirIcon").symlink_to(f"{APP}.png")
    (appdir / "AppRun").write_text(f'#!/bin/sh\nhere="$(dirname "$(readlink -f "$0")")"\nexec "$here/usr/bin/{APP}" "$@"\n')
    permissions(appdir, {usr / "bin" / APP, appdir / "AppRun"})
    out = dist / f"Binark-Project-Manager-{version}-x86_64.AppImage"
    env = dict(os.environ, ARCH="x86_64", APPIMAGE_EXTRACT_AND_RUN="1")
    with open(build / "appimagetool.log", "w") as log:
        run(appimagetool(), "--no-appstream", appdir, out, env=env, stdout=log, stderr=subprocess.STDOUT)
    return out


def tar(home):
    out = dist / f"{APP}-{version}-linux-x86_64.tar.gz"
    top = f"{APP}-{version}"
    extra = build / "tar-extra"
    shutil.rmtree(extra, ignore_errors=True)
    extra.mkdir()
    (extra / f"{APP}.desktop").write_text(desktop_entry())
    shutil.copy2(root / "app/theme/images/icon.png", extra / f"{APP}.png")
    (extra / "README.txt").write_text(f"""{NAME} {version}

Start it with:   ./bin/{APP}

To add it to your applications menu, run ./install.sh. It links this folder, so keep it where it is.
""")
    (extra / "install.sh").write_text(f"""#!/bin/sh
# Adds {NAME} to this user's applications menu. Remove it again with: ./install.sh --remove
set -e
here="$(cd "$(dirname "$0")" && pwd)"
apps="${{XDG_DATA_HOME:-$HOME/.local/share}}/applications"
icons="${{XDG_DATA_HOME:-$HOME/.local/share}}/icons/hicolor/256x256/apps"
if [ "$1" = "--remove" ]; then
    rm -f "$apps/{APP}.desktop" "$icons/{APP}.png" "$HOME/.local/bin/{APP}"
    echo "Removed from the menu. Your data is still in ~/.local/share/{APP} and ~/Binark."
    exit 0
fi
mkdir -p "$apps" "$icons" "$HOME/.local/bin"
cp "$here/{APP}.png" "$icons/"
ln -sf "$here/bin/{APP}" "$HOME/.local/bin/{APP}"
sed "s|^Exec={APP}|Exec=$here/bin/{APP}|" "$here/{APP}.desktop" > "$apps/{APP}.desktop"
echo "{NAME} is in your applications menu."
""")
    (extra / "install.sh").chmod(0o755)

    def tidy(info):
        info.uid = info.gid = 0
        info.uname = info.gname = "root"
        return info

    with tarfile.open(out, "w:gz") as t:
        t.add(home, top, filter=tidy)
        for f in sorted(extra.iterdir()):
            t.add(f, f"{top}/{f.name}", filter=tidy)
    return out


compile_app()
home = stage()
dist.mkdir(exist_ok=True)
for kind in wanted:
    out = {"deb": deb, "appimage": appimage, "tar": tar}[kind](home)
    print(f"{out}  {out.stat().st_size / 1e6:.0f} MB")
