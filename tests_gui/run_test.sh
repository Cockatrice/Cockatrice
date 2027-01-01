#!/bin/bash
# Run QtTesting XML test files against the Cockatrice build.
#
# Usage:
#   ./tests_gui/run_test.sh [--visual] [--all | <test-file.xml> ...]
#
# Options:
#   --visual    Run with native display (shows the GUI window).
#               Default is headless (QT_QPA_PLATFORM=offscreen).
#   --all       Run every *.xml file in tests_gui/.
#
# Environment:
#   COCKATRICE_BIN   Path to the client binary (default: build/debug/cockatrice/cockatrice,
#                    or the .app bundle binary on macOS).
#   COCKATRICE_SCREENSHOT_DIR
#                    Directory the tests write screenshots and widget dumps to
#                    (default: build/screenshots). Tests address it as
#                    $COCKATRICE_SCREENSHOT_DIR/name.png.
#   TEST_TIMEOUT     Seconds a single test may run before it is killed (default: 180).
#                    Uses timeout, or gtimeout from coreutils on macOS.

set -euo pipefail
shopt -s nullglob

REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd -P)"
if [ -n "${COCKATRICE_BIN:-}" ]; then
    COCKATRICE="$COCKATRICE_BIN"
elif [ "$(uname -s)" = "Darwin" ]; then
    # A macOS build produces an app bundle, not a bare executable.
    COCKATRICE="$REPO_ROOT/build/debug/cockatrice/cockatrice.app/Contents/MacOS/cockatrice"
else
    COCKATRICE="$REPO_ROOT/build/debug/cockatrice/cockatrice"
fi
TEST_DIR="$REPO_ROOT/tests_gui"
TEST_TIMEOUT="${TEST_TIMEOUT:-180}"

# Tests that capture the UI address this as $COCKATRICE_SCREENSHOT_DIR/name.png.
# It lives under the ignored build/ tree, so a run does not leave untracked files.
SCREENSHOT_DIR="${COCKATRICE_SCREENSHOT_DIR:-$REPO_ROOT/build/screenshots}"
mkdir -p "$SCREENSHOT_DIR"
export COCKATRICE_SCREENSHOT_DIR="$SCREENSHOT_DIR"

# Stock macOS has no `timeout`; coreutils provides `gtimeout`. Without either the
# runner still works, but a hung test is not killed.
TIMEOUT=()
if command -v timeout >/dev/null 2>&1; then
    TIMEOUT=(timeout --foreground "$TEST_TIMEOUT")
elif command -v gtimeout >/dev/null 2>&1; then
    TIMEOUT=(gtimeout --foreground "$TEST_TIMEOUT")
else
    echo "Warning: neither timeout nor gtimeout found; tests are not time-limited." >&2
fi

if [ ! -f "$COCKATRICE" ]; then
    echo "Error: $COCKATRICE not found. Build first:" >&2
    echo "  cmake --build build/debug" >&2
    exit 1
fi

VISUAL=0
if [ "${1:-}" = "--visual" ]; then
    VISUAL=1
    shift
fi

if [ "${1:-}" = "--all" ]; then
    shift
    TEST_FILES=("$TEST_DIR"/*.xml)
    if [ ${#TEST_FILES[@]} -eq 0 ]; then
        echo "No *.xml files found in $TEST_DIR" >&2
        exit 1
    fi
elif [ $# -ge 1 ]; then
    TEST_FILES=("$@")
else
    echo "Usage: $0 [--visual] [--all | <test-file.xml> ...]" >&2
    echo "  Run a single test:  $0 tests_gui/smoke_test.xml" >&2
    echo "  Run all tests:      $0 --all" >&2
    echo "  Run visually:       $0 --visual tests_gui/smoke_test.xml" >&2
    echo "  Run all visually:   $0 --visual --all" >&2
    exit 1
fi

PASS=0
FAIL=0
SKIP=0
FAILED_TESTS=()

run_one() {
    local file="$1"
    local name
    name="$(basename "$file")"

    # A test that needs a prepared install ships Testing/fixtures/<test-stem>/,
    # laid out like a data home. Copy it to a temp dir so playback neither reads
    # nor writes the developer's settings or card database.
    local -a fixture_env=()
    local fixture="$TEST_DIR/fixtures/${name%.xml}"
    if [ -d "$fixture" ]; then
        # The redirect works through XDG_* on Linux. macOS QStandardPaths resolves
        # the real user home through CoreFoundation and ignores both, so skip the
        # test there instead of touching the developer's install.
        if [ "$(uname -s)" = "Darwin" ]; then
            return 2
        fi
        local root
        root="$(mktemp -d "${TMPDIR:-/tmp}/cockatrice-test-${name%.xml}.XXXXXX")"
        mkdir -p "$root/data"
        cp -R "$fixture/." "$root/data/"
        mkdir -p "$root/home" "$root/config" "$root/cache" "$root/runtime"
        chmod 700 "$root/runtime"
        # A distinct USER keeps the single-instance socket away from a client the
        # developer already has open; otherwise the test's argv would be handed to it.
        fixture_env=(HOME="$root/home" XDG_DATA_HOME="$root/data" XDG_CONFIG_HOME="$root/config"
            XDG_CACHE_HOME="$root/cache" XDG_RUNTIME_DIR="$root/runtime" USER=cockatrice-test
            USERNAME=cockatrice-test)

        # Optional fixture.env adds environment variables for this test only.
        # Each non-comment line is KEY=VALUE; @TEST_ROOT@ expands to the fresh
        # temp root. It is metadata, not part of the data home.
        local env_file="$fixture/fixture.env"
        rm -f "$root/data/fixture.env"
        if [ -f "$env_file" ]; then
            while IFS= read -r line || [ -n "$line" ]; do
                case "$line" in
                    '' | '#'*) continue ;;
                esac
                local key="${line%%=*}"
                local value="${line#*=}"
                if [ -z "$key" ] || [ "$key" = "$line" ]; then
                    continue
                fi
                value="${value//@TEST_ROOT@/$root}"
                fixture_env+=("$key=$value")
            done < "$env_file"
        fi
    fi

    local -a cmd=()
    if [ "${#TIMEOUT[@]}" -gt 0 ]; then
        cmd=("${TIMEOUT[@]}")
    fi
    cmd+=("$COCKATRICE" --no-connect --test "$file")

    # The + form keeps an empty array safe under `set -u` on bash 3.2 (macOS).
    if [ "$VISUAL" -eq 1 ]; then
        env ${fixture_env[@]+"${fixture_env[@]}"} "${cmd[@]}"
    else
        env QT_QPA_PLATFORM=offscreen ${fixture_env[@]+"${fixture_env[@]}"} "${cmd[@]}"
    fi
}

for f in "${TEST_FILES[@]}"; do
    name="$(basename "$f")"
    printf "%-40s " "$name"
    if run_one "$f"; then
        echo "PASS"
        PASS=$((PASS + 1))
    else
        status=$?
        if [ "$status" -eq 2 ]; then
            echo "SKIP (prepared installs are Linux-only)"
            SKIP=$((SKIP + 1))
        else
            echo "FAIL"
            FAIL=$((FAIL + 1))
            FAILED_TESTS+=("$name")
        fi
    fi
done

TOTAL=$((PASS + FAIL))
echo ""
echo "Results: $PASS/$TOTAL passed, $FAIL failed, $SKIP skipped"
if [ "$FAIL" -gt 0 ]; then
    echo "Failed:"
    for t in "${FAILED_TESTS[@]}"; do
        echo "  $t"
    done
    exit 1
fi
