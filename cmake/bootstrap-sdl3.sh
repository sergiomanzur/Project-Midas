#!/bin/sh
# Fetch the pinned SDL3 3.4.18 source tarball used by the Android build.
#
#   sh cmake/bootstrap-sdl3.sh          # unpack SDL3-3.4.18 into third_party/SDL3
#   sh cmake/bootstrap-sdl3.sh --force  # replace an existing checkout
#
# third_party/ is git-ignored: this script is reproducible, the dependency is
# not committed. The Android shell's Gradle file adds the Java sources from
# third_party/SDL3/android-project/app/src/main/java.
set -eu

VERSION="3.4.18"
SHA1="847b04b4db4c1f8e4c8f55df90728a62f701adeb"
URL="https://github.com/libsdl-org/SDL/releases/download/release-${VERSION}/SDL3-${VERSION}.tar.gz"
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
DEST="$ROOT/third_party/SDL3"
TMP="$ROOT/third_party/.SDL3-bootstrap-$$"
TARBALL="$ROOT/third_party/.SDL3-${VERSION}-$$.tar.gz"

force=0
if [ "${1:-}" = "--force" ]; then
    force=1
elif [ "$#" -gt 0 ]; then
    echo "usage: $0 [--force]" >&2
    exit 2
fi

if [ -f "$DEST/include/SDL3/SDL_version.h" ]; then
    major=$(sed -n 's/^#define SDL_MAJOR_VERSION[[:space:]]*//p' "$DEST/include/SDL3/SDL_version.h" | head -n 1)
    minor=$(sed -n 's/^#define SDL_MINOR_VERSION[[:space:]]*//p' "$DEST/include/SDL3/SDL_version.h" | head -n 1)
    micro=$(sed -n 's/^#define SDL_MICRO_VERSION[[:space:]]*//p' "$DEST/include/SDL3/SDL_version.h" | head -n 1)
    if [ "$major.$minor.$micro" = "$VERSION" ] && [ "$force" -eq 0 ] &&
       [ -f "$DEST/android-project/app/src/main/java/org/libsdl/app/SDLActivity.java" ]; then
        echo "SDL3 $VERSION already present at $DEST"
        exit 0
    fi
fi

if [ -e "$DEST" ] && [ "$force" -eq 0 ]; then
    echo "$DEST is not a complete pinned SDL3 $VERSION tree; pass --force to replace it" >&2
    exit 1
fi

mkdir -p "$ROOT/third_party" "$TMP"
trap 'rm -rf "$TMP" "$TARBALL"' EXIT

echo "Downloading SDL3 $VERSION ..."
if command -v curl >/dev/null 2>&1; then
    curl -fsSL -o "$TARBALL" "$URL"
elif command -v wget >/dev/null 2>&1; then
    wget -q -O "$TARBALL" "$URL"
else
    echo "curl or wget is required" >&2
    exit 1
fi

if command -v sha1sum >/dev/null 2>&1; then
    echo "$SHA1  $TARBALL" | sha1sum -c -
elif command -v shasum >/dev/null 2>&1; then
    echo "$SHA1  $TARBALL" | shasum -a 1 -c -
fi

tar -xzf "$TARBALL" --strip-components=1 -C "$TMP"

if [ -e "$DEST" ]; then
    BACKUP="$ROOT/third_party/SDL3-backup-$$"
    mv "$DEST" "$BACKUP"
    echo "Existing SDL3 directory preserved at $BACKUP"
fi
printf '%s\n' "release-$VERSION" > "$TMP/.midas-sdl3-version"
mv "$TMP" "$DEST"
echo "SDL3 $VERSION -> $DEST"
echo "Java sources: $DEST/android-project/app/src/main/java"
