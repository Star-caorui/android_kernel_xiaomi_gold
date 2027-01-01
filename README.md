# Kernel for the Redmi Note 13 5G (gold), 6.12

This branch holds the 6.12 kernel of the Redmi Note 13 5G (`gold`, MediaTek MT6833) for LineageOS.

The kernel itself is not built here. We use Google's certified GKI kernel (`android16-6.12`) exactly as Google ships
it. What this branch builds is everything around it: the vendor kernel modules (about 340 of them), the device tree
blob and the device tree overlay.

6.12 boots on the phone and is being tested. LineageOS releases still use the 6.6 kernel from `lineage-24.0`.

## Branches

| Branch or tag | What it is |
| --- | --- |
| `6.12-android16` | This branch: the sources |
| `release-6.12` | The prebuilt package, made from this branch by CI. One commit per build |
| `kernel-6.12-<date><number>` | A tag on each of those builds. The ROM pins one of these |
| `lineage-24.0`, `release`, `kernel-<date><number>` | The same three things for the 6.6 kernel |

## What is in this branch

| Path | What it is |
| --- | --- |
| `kernel_device_modules-6.12/` | MediaTek's driver tree: most drivers, gold's own drivers, the device tree sources and the kernel config |
| `vendor/mediatek/kernel_modules/` | MediaTek's separately kept modules: Wi-Fi, Bluetooth, GPS, the GPU driver and the performance modules |
| `kleaf/` | The build: the list of sources and tools, the build script, the checks and the packaging |
| `.github/workflows/release.yml` | The CI job that builds and publishes the package |

### Where the sources come from

Xiaomi has not published 6.12 sources for gold. The two MediaTek directories start from the sources Xiaomi published
for the Redmi Note 14 (`tanzanite-w-oss` on MiCode), imported unchanged in one commit each:

| Directory | Imported from |
| --- | --- |
| `kernel_device_modules-6.12/` | [MiCode/MTK_kernel_device_modules](https://github.com/MiCode/MTK_kernel_device_modules) `tanzanite-w-oss` (`aca9354`) |
| `vendor/mediatek/kernel_modules/` | [MiCode/MTK_kernel_modules](https://github.com/MiCode/MTK_kernel_modules) `tanzanite-w-oss` (`9fe8054`) |

Everything gold needs is added on top: its device tree, panels, touch, charging and battery drivers, and the fixes
that make Xiaomi's 6.12 code work on gold's hardware and with the firmware in gold's ROM.

The rule for changes is: keep Xiaomi's 6.12 code and layout wherever they work on gold, and change only what does
not.

### Where gold's own parts are

| What | Where |
| --- | --- |
| Kernel config | `kernel_device_modules-6.12/kernel/configs/gold.config`, applied after `mgk_64_k612_defconfig` and `mt6833_overlay.config` |
| Device tree | `kernel_device_modules-6.12/arch/arm64/boot/dts/mediatek/mt6833.dts`, the overlay `gold.dtso` and `gold/cust.dtsi` |
| Build settings | `kleaf/build.config.gold`, and `kernel_device_modules-6.12/kernel/kleaf/gold_modules.bzl`, which names the modules to build |
| Display driver | `drivers/gpu/drm/mediatek/mediatek_v2/v1`, MediaTek's driver for older chips, built as `mediatek-drm.ko` |

On the 6.6 branch, the drivers from gold's manufacturer (Huaqin) have a directory of their own,
`vendor/huaqin/kernel_modules/gold`. Xiaomi's 6.12 tree keeps such drivers inside `kernel_device_modules-6.12`, so
here they are there too:

| Driver | Here, under `kernel_device_modules-6.12/` | On 6.6, under `vendor/huaqin/kernel_modules/gold/` |
| --- | --- | --- |
| Speaker amplifier | `sound/soc/codecs/sipa` | `audio/sia81xx` |
| Touch | `drivers/input/touchscreen/{xiaomi,FT3683G_gold,GT9916R}` | `touchscreen/{xiaomi,FT3683G,GT9916R}` |
| Panels | `drivers/gpu/drm/panel/panel-n17-*` | `lcm` |
| Battery authentication | `drivers/power/supply/battery_secrete` | `battery_secrete` |

### Two drivers that must not be swapped

Xiaomi's tree has its own copies of two of these drivers next to gold's. They are not built, and they must stay
that way:

- `drivers/power/supply/hq_chg/battery_secrete`: every time it authenticates the battery, it lowers a counter in the
  battery's chip that can only go down. gold stores the battery's charge cycle count in that counter, so using this
  driver would damage it for good.
- `sound/soc/codecs/awinic`: it keeps a table with room for 7 I2C buses. gold's amplifier is on bus 7, which is one
  past the end of that table.

## Using the prebuilt package

If you build the ROM, you do not need to build the kernel. Point your manifest at a tag:

```xml
<project path="device/xiaomi/gold-kernel" name="Star-caorui/android_kernel_xiaomi_gold" remote="github"
         revision="refs/tags/kernel-6.12-<date><number>" clone-depth="1" />
```

The tag the ROM uses is the one named in [lineageos-gold](https://github.com/Star-caorui/lineageos-gold)'s
`gold.xml`. The device tree reads the files from that directory as they are.

### What the package contains

All files are in one flat directory.

| File | What it is |
| --- | --- |
| `Image.gz` | The kernel. Google's build, unchanged |
| `boot.img` | Google's certified boot image with the same kernel, unchanged. The ROM build adds the device's own AVB footer |
| `mt6833.dtb` | gold's device tree blob. Goes into `vendor_boot` |
| `dtbo.img` | The device tree overlay. This is the `dtbo` partition |
| `*.ko` | The kernel modules. Google's own modules are signed and unchanged; the rest are built here |
| `system_dlkm.modules.load` | Which of Google's modules `system_dlkm` loads, in order |
| `vendor_boot.modules.load` | Which modules load first, from the `vendor_boot` ramdisk, in order |
| `vendor_boot.modules.load.recovery` | The same list for recovery |
| `vendor_dlkm.modules.list` | Which modules go into the `vendor_dlkm` partition |
| `vendor_dlkm.modules.load` | Which of those load at boot, in order. Services load the others later |
| `kernel-uapi-headers.tar.gz` | Kernel headers for userspace code that needs them |
| `manifest.xml` | Every source and tool the build used, each at its exact commit |
| `README.md` | This file |

Two things to know:

- The modules built here have their debug information removed. Android's build removes it anyway when it installs
  them, so the installed result is the same.
- A few modules are in none of the lists. No partition needs them.

Each build's commit message and tag say which commit of `6.12-android16` and which Google kernel build it came from.

## Building it yourself

You need `repo` and about 25 GB of free disk. Most of that is Google's compilers and build tools, which the build
requires so that the modules are built with the same compiler as Google's kernel.

```sh
repo init --standalone-manifest -u https://raw.githubusercontent.com/Star-caorui/android_kernel_xiaomi_gold/6.12-android16/kleaf/default.xml --depth=1 --no-use-superproject
repo sync -c --no-tags
./build_mgk_64_k612.sh
```

The result is in `out/mgk_64_k612/dist`. To turn it into the same package CI publishes, run
`gold/kleaf/layout.sh <new directory> [manifest.xml]`.

To build a different commit, put its hash in the URL instead of `6.12-android16`, and check that commit out in
`gold/` after the sync.

### What the build checks

The build stops with an error if any of these is wrong:

- A file downloaded from Google does not match its checksum in `kleaf/gki.sha256`.
- A module needs a kernel symbol that Google's kernel does not export, or the symbol's version does not match.
- A module named in a list is missing, or a module is in no list and not marked as left out on purpose.
- A module would load before another module it depends on is available.

### Which Google kernel build

| | |
| --- | --- |
| Google's build number (`GKI_BUILD` in `kleaf/build_mgk_64_k612.sh`) | 17344257 |
| Kernel source (`kernel-6.12` in `kleaf/default.xml`) | `android16-6.12-2026-12_r10` |

Google's compilers and tools in `kleaf/default.xml` are pinned to the same commits Google used for that build.

To move to a newer build: run `kleaf/fetch-gki.sh <build number> /tmp/x`. It prints the checksum lines for
`kleaf/gki.sha256`. Add them, then change `GKI_BUILD` and the pinned commits in `kleaf/default.xml` to match the new
build's manifest (`manifest_<build number>.xml` on ci.android.com).

### Building inside a LineageOS tree

The device tree normally takes the prebuilt package. To build the kernel from source as part of the ROM build
instead, sync it into `out-kernel/xiaomi_gold` with its own `.repo`, so that `repo init` does not pick up the Android
tree's:

```sh
mkdir -p out-kernel/xiaomi_gold/.repo && touch out-kernel/xiaomi_gold/.out-dir
cp -R .repo/repo out-kernel/xiaomi_gold/.repo/repo
(cd out-kernel/xiaomi_gold && repo init --standalone-manifest -u https://raw.githubusercontent.com/Star-caorui/android_kernel_xiaomi_gold/6.12-android16/kleaf/default.xml --depth=1 --no-use-superproject && repo sync -c --no-tags)
export SKIP_KERNEL_SYNC=1
```

Then set these in the device tree's `BoardConfig.mk`:

```make
TARGET_KERNEL_DEVICE := mgk_64_k612
TARGET_KERNEL_PLATFORM_SOURCE := xiaomi_gold
TARGET_KERNEL_DIR := $(DEVICE_PATH)-kernels
```

`breakfast` then runs the build and copies the result into `TARGET_KERNEL_DIR`.

## How a release is made

The [Release workflow](.github/workflows/release.yml) is started by hand on this branch. It syncs the sources, builds
with the `kleaf/` of that commit, packages the result and commits it to `release-6.12` with the next
`kernel-6.12-<date><number>` tag. The package it publishes is the same one a local build produces, file for file.

## Files in `kleaf/`

| File | What it does |
| --- | --- |
| `default.xml` | Lists the sources and tools to sync: Google's kernel source and build tools, MediaTek's build rules, and this repository |
| `build_mgk_64_k612.sh` | Runs the build. Also says which Google kernel build to use |
| `build_kernel_device_modules.sh`, `build.config.gold` | The part of the build that runs MediaTek's own build script for the vendor modules, and its settings for gold |
| `fetch-gki.sh`, `gki.sha256` | Download Google's kernel build, and the checksums the download must match |
| `prebuilt-gki/` | A patch to MediaTek's build rules so they use Google's prebuilt kernel instead of compiling one. Applied for the build and removed afterwards |
| `modules/` | The module lists that go into the package, and `unlisted`: modules that are built but left out of every partition |
| `check-modules.py` | The checks described above |
| `layout.sh` | Turns the build output into the package |
