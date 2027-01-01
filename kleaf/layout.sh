#!/bin/bash
#
# SPDX-License-Identifier: Apache-2.0
#
# layout.sh <out dir> [manifest.xml]: lay out what build_mgk_64_k612.sh built as the package a device tree takes as
# prebuilt, in <out dir>, which must not exist yet: flat, as LineageOS's build_kernel copies it into TARGET_KERNEL_DIR,
# with the repository's README.md and, if given, the manifest of the build. The Release workflow commits
# that directory as it is.
#
# The modules MediaTek's build made lose their debug sections, as Android's build strips them when it installs them,
# which installs the same either way. Google's files are checked against the GKI build they came from, and every module
# is checked once more after the strip (check-modules.py).
#
# The module lists (modules/ here) go with them; the build has put them next to the modules.
set -euo pipefail
M=$(cd "$(dirname "$(readlink -f "$0")")" && pwd); ROOT=$(cd "$M/../.." && pwd)
out=$1
manifest=${2:-}
DIST=$ROOT/out/mgk_64_k612/dist
G=$ROOT/out/gki/$(sed -n 's/^GKI_BUILD=\([0-9]*\)$/\1/p' "$M/build_mgk_64_k612.sh")
fail() { echo "layout.sh: $*" >&2; exit 1; }

for f in Image.gz boot.img mt6833.dtb dtbo.img kernel-uapi-headers.tar.gz system_dlkm.modules.load \
    vendor_boot.modules.load vendor_boot.modules.load.recovery vendor_dlkm.modules.list vendor_dlkm.modules.load; do
    [ -s "$DIST/$f" ] || fail "the build has no $f"
done
other=$(ls "$DIST" | grep -vxE '.*\.ko|Image\.gz|boot\.img|mt6833\.dtb|dtbo\.img|kernel-uapi-headers\.tar\.gz' |
    grep -vxE 'system_dlkm\.modules\.load|vendor_boot\.modules\.load(\.recovery)?|vendor_dlkm\.modules\.(list|load)' || true)
[ -z "$other" ] || fail "the build has files the package does not take: $other"

mkdir "$out"
cp "$DIST"/* "$out/"

# the llvm-strip of the clang that Kleaf built with
clang=$(sed -n 's/^CLANG_VERSION=//p' "$ROOT/kernel-6.12/build.config.constants")
strip=$ROOT/prebuilts/clang/host/linux-x86/clang-$clang/bin/llvm-strip
for m in "$out"/*.ko; do
    grep -qxF "$(basename "$m")" "$DIST/system_dlkm.modules.load" || "$strip" --strip-debug "$m"
done

# Google's files, unchanged
cmp "$G/kernel" "$out/Image.gz"
cmp "$G/system_dlkm/lib/modules/modules.load" "$out/system_dlkm.modules.load"
while read -r m; do cmp "$G/system_dlkm/lib/modules/$m" "$out/$m"; done < "$out/system_dlkm.modules.load"

python3 -I "$M/check-modules.py" "$out" "$G/kernel_aarch64_Module.symvers"

cp "$M/../README.md" "$out/"
[ -z "$manifest" ] || cp "$manifest" "$out/manifest.xml"
chmod 644 "$out"/*
echo "laid out in $out: $(ls "$out" | wc -l) files"
