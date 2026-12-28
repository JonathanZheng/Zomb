#!/bin/sh
# UE_ROOT is the installation folder containing Engine, not the Engine folder itself.
set -eu
cd "$(dirname "$0")/.."
project="$PWD/Zomb.uproject"
missing=0
if [ -z "${UE_ROOT:-}" ] || [ ! -x "$UE_ROOT/Engine/Build/BatchFiles/Mac/Build.sh" ]; then
    echo "Missing Unreal Engine 5.9 Mac build tools. Set UE_ROOT to the installation containing Engine/Build/BatchFiles/Mac/Build.sh." >&2
    missing=1
fi
if [ -z "${UE_ROOT:-}" ] || [ ! -x "$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ]; then
    echo "Missing UnrealEditor.app under UE_ROOT/Engine/Binaries/Mac." >&2
    missing=1
fi
if ! xcodebuild -version || ! xcrun --sdk macosx --show-sdk-version || ! xcrun clang++ --version; then
    echo "Select a complete Xcode installation with the macOS SDK and C++ compiler." >&2
    missing=1
fi
if ! xcrun metal --version; then
    echo "Xcode cannot run the Metal compiler. The Metal Toolchain is required." >&2
    missing=1
fi
[ "$missing" = 0 ] || exit 1

build="$UE_ROOT/Engine/Build/BatchFiles/Mac/Build.sh"
editor="$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
case "${1:-check}" in
    check) ;;
    build)
        "$build" ZombEditor Mac Development -Project="$project" -WaitMutex
        "$build" Zomb Mac Development -Project="$project" -WaitMutex
        ;;
    test)
        # The Mac editor exits 0 even when a test fails, so trust its final verdict
        # line instead. A crash leaves no verdict and counts as a failure. Uncapped
        # NullRHI frames outrun the engine's 2000 fps floor and speed up the drill.
        log=$(mktemp "${TMPDIR:-/tmp}/zomb-automation.XXXXXXXX")
        trap 'rm -f "$log"' EXIT
        "$editor" "$project" -game -unattended -nosound -nullrhi -stdout -FullStdOutLogOutput \
            -ExecCmds="t.MaxFPS 60,Automation RunTests Zomb.Greybox; Quit" | tee "$log"
        if ! grep -q 'TEST COMPLETE\. EXIT CODE: 0 ' "$log"; then
            echo "Zomb.Greybox failed or did not finish." >&2
            exit 1
        fi
        ;;
    package)
        app="$HOME/Applications/Zomb.app"
        staged=Saved/StagedBuilds/Mac/Zomb.app
        if pgrep -f "$app/" >/dev/null; then
            echo "Quit Zomb before replacing it." >&2
            exit 1
        fi
        # Cooking adds a private token to this file, so always put the original back.
        out=$(mktemp -d "${TMPDIR:-/tmp}/zomb-package.XXXXXXXX")
        cp Config/DefaultEngine.ini "$out/"
        trap 'cp "$out/DefaultEngine.ini" Config/; rm -rf "$out" Saved/Cooked Saved/StagedBuilds' EXIT
        "$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$project" -platform=Mac \
            -clientconfig=Development -build -cook -stage -pak \
            -nodebuginfo -nop4 -unattended -utf8output -ubtargs=-MaxParallelActions=1
        # Take the staged app. The copy that -archive makes has no game content.
        if [ ! -f "$staged/Contents/UE/Zomb/Content/Paks/Zomb-Mac.pak" ]; then
            echo "The staged app has no game content." >&2
            exit 1
        fi
        mkdir -p "$HOME/Applications"
        rm -rf "$app"
        mv "$staged" "$app"
        echo "Packaged $app"
        ;;
    play)
        # Full resolution is too slow on an M3 for now. The HUD stays sharp at any scale.
        shift
        "$editor" "$project" -game -log -dpcvars="r.ScreenPercentage=${ZOMB_SCALE:-50}" "$@"
        ;;
    profile)
        # Power settings can affect GPU clocks during a profile.
        if pmset -g | grep -Eq '^[[:space:]]*lowpowermode[[:space:]]+1[[:space:]]*$'; then
            echo "Low Power Mode is on. Frame times will not show what this Mac can do." >&2
        fi
        "$editor" "$project" -game -nosound -log -ZombProfile
        ;;
    editor) "$editor" "$project" ;;
    *) echo "Usage: [ZOMB_SCALE=percent] $0 check|build|test|package|play [-ZombWave=1..5] [-ZombSeed=n]|profile|editor" >&2; exit 2 ;;
esac
