#!/usr/bin/env python3
"""
Cross-Platform Toolchain Setup Script (Native Desktop + WebAssembly + Android APK)
Automatically detects Windows, Linux, or macOS and installs the required build tools:
  - Native  : MSVC Build Tools / Clang, CMake, Ninja, Git, SDL2/OpenGL dev libs
  - WASM    : Emscripten SDK (emsdk)
  - Android : OpenJDK 17, Android SDK Command-Line Tools, NDK, CMake, Build-Tools,
              and generates android/local.properties automatically.

Usage:
  python setup.py              # Interactive menu
  python setup.py --check      # Inspect installed toolchains
  python setup.py --native     # Install native desktop C++20 tools
  python setup.py --wasm       # Install Emscripten SDK for WebAssembly
  python setup.py --android    # Install JDK 17 + Android SDK/NDK for APK builds
  python setup.py --all        # Install Native + WASM + Android
"""

import argparse
import os
import platform
import shutil
import subprocess
import sys
import urllib.request
import zipfile
from pathlib import Path

ROOT_DIR = Path(__file__).resolve().parent
TOOLS_DIR = ROOT_DIR / "tools"
EMSDK_DIR = TOOLS_DIR / "emsdk"
ANDROID_SDK_DIR = TOOLS_DIR / "android-sdk"

CMDLINE_TOOLS_URLS = {
    "Windows": "https://dl.google.com/android/repository/commandlinetools-win-11076708_latest.zip",
    "Linux":   "https://dl.google.com/android/repository/commandlinetools-linux-11076708_latest.zip",
    "Darwin":  "https://dl.google.com/android/repository/commandlinetools-mac-11076708_latest.zip",
}


def run(cmd, cwd=None, check=True, shell=False, input_text=None):
    print(f"  > {cmd if isinstance(cmd, str) else ' '.join(map(str, cmd))}")
    return subprocess.run(
        cmd,
        cwd=str(cwd) if cwd else None,
        check=check,
        shell=shell,
        input=input_text,
        text=True if input_text is not None else False,
    )


def find_android_sdk():
    for env_var in ("ANDROID_HOME", "ANDROID_SDK_ROOT"):
        val = os.environ.get(env_var)
        if val and Path(val).exists():
            return Path(val)
    if ANDROID_SDK_DIR.exists():
        return ANDROID_SDK_DIR
    if platform.system() == "Windows":
        default_win = Path(os.environ.get("LOCALAPPDATA", "")) / "Android" / "Sdk"
        if default_win.exists():
            return default_win
    else:
        default_unix = Path.home() / "Android" / "Sdk"
        if default_unix.exists():
            return default_unix
    return None


def check_status():
    os_name = platform.system()
    print("=================================================================")
    print(f"  Recomp Toolchain Status  (Host OS: {os_name} {platform.machine()})")
    print("=================================================================")
    tools = {
        "git":     shutil.which("git"),
        "cmake":   shutil.which("cmake"),
        "ninja":   shutil.which("ninja"),
        "clang++": shutil.which("clang++"),
        "cl.exe":  shutil.which("cl") if os_name == "Windows" else None,
        "emcc":    shutil.which("emcc") or (str(EMSDK_DIR / "upstream" / "emscripten" / ("emcc.bat" if os_name == "Windows" else "emcc")) if (EMSDK_DIR / "upstream" / "emscripten").exists() else None),
        "java":    shutil.which("java"),
    }
    for name, path in tools.items():
        if name == "cl.exe" and os_name != "Windows":
            continue
        state = f"OK ({path})" if path else "MISSING"
        print(f"  {name:10s}: {state}")

    sdk = find_android_sdk()
    print(f"  {'android':10s}: {'OK (' + str(sdk) + ')' if sdk else 'MISSING'}")
    print("=================================================================")


def install_native():
    os_name = platform.system()
    print(f"\n[Native] Installing C++20 / CMake / Ninja tools for {os_name}...")

    if os_name == "Windows":
        if not shutil.which("winget"):
            print("[ERROR] winget not found. Please install Visual Studio Build Tools, CMake, and Ninja manually.")
            return
        packages = [
            ("Kitware.CMake", "CMake"),
            ("Ninja-build.Ninja", "Ninja"),
            ("Git.Git", "Git"),
        ]
        for pkg_id, label in packages:
            print(f"  Installing {label} ({pkg_id})...")
            run(["winget", "install", "--id", pkg_id, "-e", "--accept-package-agreements", "--accept-source-agreements"], check=False)

        print("  Installing Visual Studio 2022 Build Tools (C++ Desktop workload)...")
        run([
            "winget", "install", "--id", "Microsoft.VisualStudio.2022.BuildTools", "-e",
            "--accept-package-agreements", "--accept-source-agreements",
            "--override", "--quiet --wait --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
        ], check=False)

    elif os_name == "Linux":
        if shutil.which("apt-get"):
            run(["sudo", "apt-get", "update"])
            run(["sudo", "apt-get", "install", "-y", "build-essential", "clang", "cmake", "ninja-build", "git", "libsdl2-dev", "libgl1-mesa-dev"])
        elif shutil.which("dnf"):
            run(["sudo", "dnf", "install", "-y", "gcc-c++", "clang", "cmake", "ninja-build", "git", "SDL2-devel", "mesa-libGL-devel"])
        elif shutil.which("pacman"):
            run(["sudo", "pacman", "-S", "--needed", "--noconfirm", "base-devel", "clang", "cmake", "ninja", "git", "sdl2", "mesa"])
        else:
            print("[WARN] Unsupported Linux package manager. Install clang, cmake, ninja, SDL2, and OpenGL dev packages manually.")

    elif os_name == "Darwin":
        run(["xcode-select", "--install"], check=False)
        if shutil.which("brew"):
            run(["brew", "install", "cmake", "ninja", "sdl2"])
        else:
            print("[WARN] Homebrew not found. Install cmake, ninja, and sdl2 via Homebrew.")

    print("[Native] Done!")


def install_wasm():
    os_name = platform.system()
    print("\n[WASM] Installing Emscripten SDK (emsdk)...")
    TOOLS_DIR.mkdir(parents=True, exist_ok=True)

    if not EMSDK_DIR.exists():
        run(["git", "clone", "--depth", "1", "https://github.com/emscripten-core/emsdk.git", str(EMSDK_DIR)])

    emsdk_bin = EMSDK_DIR / ("emsdk.bat" if os_name == "Windows" else "emsdk")
    run([str(emsdk_bin), "install", "latest"], cwd=EMSDK_DIR)
    run([str(emsdk_bin), "activate", "latest"], cwd=EMSDK_DIR)

    print("[WASM] Emscripten installed!")
    if os_name == "Windows":
        print(f"  Activate before building WASM:  {EMSDK_DIR / 'emsdk_env.bat'}")
    else:
        print(f"  Activate before building WASM:  source {EMSDK_DIR / 'emsdk_env.sh'}")


def install_android():
    os_name = platform.system()
    print(f"\n[Android] Setting up JDK 17 + Android SDK & NDK for {os_name}...")
    TOOLS_DIR.mkdir(parents=True, exist_ok=True)

    # 1. Ensure JDK 17
    if not shutil.which("java"):
        if os_name == "Windows" and shutil.which("winget"):
            run(["winget", "install", "--id", "EclipseAdoptium.Temurin.17.JDK", "-e",
                 "--accept-package-agreements", "--accept-source-agreements"], check=False)
        elif os_name == "Linux" and shutil.which("apt-get"):
            run(["sudo", "apt-get", "update"])
            run(["sudo", "apt-get", "install", "-y", "openjdk-17-jdk", "unzip"])
        elif os_name == "Darwin" and shutil.which("brew"):
            run(["brew", "install", "openjdk@17"])

    # 2. Ensure Android SDK & Command-Line Tools
    sdk_dir = find_android_sdk() or ANDROID_SDK_DIR
    cmdline_latest = sdk_dir / "cmdline-tools" / "latest"
    sdkmanager = cmdline_latest / "bin" / ("sdkmanager.bat" if os_name == "Windows" else "sdkmanager")

    if not sdkmanager.exists():
        url = CMDLINE_TOOLS_URLS.get(os_name)
        if not url:
            print(f"[ERROR] Unsupported OS for automatic Android cmdline-tools download: {os_name}")
            return
        zip_path = TOOLS_DIR / "cmdline-tools.zip"
        print(f"  Downloading Android Command-Line Tools from {url}...")
        urllib.request.urlretrieve(url, zip_path)

        extract_tmp = TOOLS_DIR / "cmdline-tmp"
        if extract_tmp.exists():
            shutil.rmtree(extract_tmp)
        with zipfile.ZipFile(zip_path, "r") as zf:
            zf.extractall(extract_tmp)
        zip_path.unlink(missing_ok=True)

        cmdline_latest.parent.mkdir(parents=True, exist_ok=True)
        if cmdline_latest.exists():
            shutil.rmtree(cmdline_latest)
        shutil.move(str(extract_tmp / "cmdline-tools"), str(cmdline_latest))
        shutil.rmtree(extract_tmp, ignore_errors=True)

        if os_name != "Windows":
            for script in (cmdline_latest / "bin").iterdir():
                script.chmod(script.stat().st_mode | 0o111)

    # 3. Accept licenses & install SDK/NDK/CMake packages
    env = os.environ.copy()
    env["ANDROID_HOME"] = str(sdk_dir)
    env["ANDROID_SDK_ROOT"] = str(sdk_dir)

    print("  Accepting Android SDK licenses...")
    subprocess.run(
        [str(sdkmanager), f"--sdk_root={sdk_dir}", "--licenses"],
        input="y\n" * 20,
        text=True,
        env=env,
        check=False,
    )

    print("  Installing Android platform-tools, API 34, build-tools, NDK 26, and CMake 3.22.1...")
    subprocess.run(
        [
            str(sdkmanager),
            f"--sdk_root={sdk_dir}",
            "platform-tools",
            "platforms;android-34",
            "build-tools;34.0.0",
            "ndk;26.3.11579264",
            "cmake;3.22.1",
        ],
        env=env,
        check=False,
    )

    # 4. Write android/local.properties
    android_dir = ROOT_DIR / "android"
    if android_dir.exists():
        escaped_sdk = str(sdk_dir).replace("\\", "\\\\").replace(":", "\\:")
        (android_dir / "local.properties").write_text(f"sdk.dir={escaped_sdk}\n", encoding="utf-8")
        print(f"  Wrote {android_dir / 'local.properties'}")

    print("[Android] Setup complete! Build APK from android/ with: gradle assembleRelease")


def main():
    parser = argparse.ArgumentParser(description="Cross-platform Recomp toolchain installer (Native, WASM, Android)")
    parser.add_argument("--check",   action="store_true", help="Check installed tools without installing")
    parser.add_argument("--native",  action="store_true", help="Install Native Desktop C++20 build tools")
    parser.add_argument("--wasm",    action="store_true", help="Install Emscripten SDK for WebAssembly")
    parser.add_argument("--android", action="store_true", help="Install JDK 17 + Android SDK/NDK for APK builds")
    parser.add_argument("--all",     action="store_true", help="Install Native + WASM + Android toolchains")
    args = parser.parse_args()

    if args.check:
        check_status()
        return

    if not any([args.native, args.wasm, args.android, args.all]):
        check_status()
        print("\nSelect what to install:")
        print("  1) Native Desktop (C++20 / CMake / Ninja)")
        print("  2) WebAssembly (Emscripten SDK)")
        print("  3) Android APK (JDK 17 + Android SDK & NDK)")
        print("  4) All of the above")
        print("  0) Exit")
        choice = input("\nChoice [0-4]: ").strip()
        if choice == "1":
            install_native()
        elif choice == "2":
            install_wasm()
        elif choice == "3":
            install_android()
        elif choice == "4":
            install_native()
            install_wasm()
            install_android()
        return

    if args.all or args.native:
        install_native()
    if args.all or args.wasm:
        install_wasm()
    if args.all or args.android:
        install_android()


if __name__ == "__main__":
    main()
