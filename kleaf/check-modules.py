#!/usr/bin/env python3
#
# SPDX-License-Identifier: Apache-2.0
#
# check-modules.py <dist> <the GKI build's Module.symvers>: stop the build if a module of ours in <dist> could not load
# on the certified GKI kernel. Every symbol it takes has to be exported by that kernel, by a GKI module system_dlkm
# loads, or by another module of ours, with the version (CRC) the module was built against and its namespace imported;
# it must not export a name GKI exports (unsigned modules may not); and its struct module and vermagic have to be the
# kernel's. Kleaf's own check of the KMI symbol list does not look at DDK modules.
#
# The module lists in <dist> have to fit its modules too: each listed module is there (two are Google's), each module of
# ours is in a list (or in modules/unlisted here), and what a module takes is in the images mounted when it loads.
import collections
import os
import struct
import sys

dist, symvers = sys.argv[1:]


def cstr(b, o):
    return b[o:b.index(b"\0", o)].decode("latin1")


class Module:
    def __init__(self, path):
        d = open(path, "rb").read()
        shoff, = struct.unpack_from("<Q", d, 40)
        size, count, strndx = struct.unpack_from("<HHH", d, 58)
        sh = [struct.unpack_from("<IIQQQQIIQQ", d, shoff + i * size) for i in range(count)]
        data = lambda s: b"" if s[1] == 8 else d[s[4]:s[4] + s[5]]
        names = [cstr(data(sh[strndx]), s[0]) for s in sh]
        sec = lambda n: b"".join(data(s) for s, x in zip(sh, names) if x == n)
        self.undefined, self.weak, self.exports = set(), set(), {}
        symtab = next(s for s in sh if s[1] == 2)
        strtab = data(sh[symtab[6]])
        for name, info, _, shndx, value, _ in struct.iter_unpack("<IBBHQQ", data(symtab)):
            n = cstr(strtab, name)
            if n and shndx == 0:
                (self.weak if info >> 4 == 2 else self.undefined).add(n)
            elif n.startswith("__crc_") and shndx < 0xff00:
                self.exports[n[6:]], = struct.unpack_from("<I", d, sh[shndx][4] + value)
            elif n.startswith("__ksymtab_") and shndx < 0xff00:
                self.exports.setdefault(n[10:], None)
        self.crcs = {cstr(v, 8): struct.unpack_from("<Q", v)[0] & 0xffffffff
                     for v in (sec("__versions")[i:i + 64] for i in range(0, len(sec("__versions")), 64))}
        ext = zip(sec("__version_ext_names").split(b"\0"), struct.iter_unpack("<I", sec("__version_ext_crcs")))
        self.crcs.update({n.decode(): c[0] for n, c in ext if n.decode() not in self.crcs})
        info = [x.decode("latin1").partition("=")[::2] for x in sec(".modinfo").split(b"\0") if b"=" in x]
        self.namespaces = {v for k, v in info if k == "import_ns"}
        self.vermagic = dict(info).get("vermagic", "").partition(" ")[2]  # the kernel leaves out the release too
        self.size = next(s[5] for s, x in zip(sh, names) if x == ".gnu.linkonce.this_module")


gki = {}
for line in open(symvers):
    crc, name, module, _, namespace = (line.rstrip("\n").split("\t") + [""])[:5]
    gki[name] = int(crc, 16), module, namespace
google = [m.strip() for m in open(os.path.join(dist, "system_dlkm.modules.load"))]
like = Module(os.path.join(dist, google[0]))
ours = {m: Module(os.path.join(dist, m)) for m in sorted(os.listdir(dist)) if m.endswith(".ko") and m not in google}
exporters = collections.defaultdict(list)
for m, x in ours.items():
    for s in x.exports:
        exporters[s].append(m)

bad = []
for m, x in ours.items():
    if x.size != like.size:
        bad.append(f"{m}: struct module has {x.size} bytes, the kernel's {like.size}")
    if x.vermagic != like.vermagic:
        bad.append(f"{m}: vermagic {x.vermagic}, the kernel's {like.vermagic}")
    bad += [f"{m}: exports {s}, which GKI's {gki[s][1]} exports" for s in x.exports if s in gki]
    for s in sorted(x.undefined | x.weak):
        if s in gki:
            crc, module, namespace = gki[s]
            crcs = {crc}
            if module != "vmlinux" and os.path.basename(module) + ".ko" not in google:
                bad.append(f"{m}: {s} is in {module}, which system_dlkm does not load")
            if namespace and namespace not in x.namespaces:
                bad.append(f"{m}: {s} is in the namespace {namespace}, which it does not import")
        elif s in exporters:
            crcs = {ours[e].exports[s] for e in exporters[s]}
        elif s in x.weak:
            continue
        else:
            bad.append(f"{m}: nothing exports {s}")
            continue
        if x.crcs.get(s) not in crcs:
            bad.append(f"{m}: {s} has another version")

# vendor_boot has the modules of both its lists; vendor_dlkm loads after it and after system_dlkm
def lines(path):
    return [m.strip() for m in open(path) if m.strip()]


lists = {n: lines(os.path.join(dist, n)) for n in ("vendor_boot.modules.load", "vendor_boot.modules.load.recovery",
                                                   "vendor_dlkm.modules.load", "vendor_dlkm.modules.list")}
unlisted = lines(os.path.join(os.path.dirname(os.path.abspath(__file__)), "modules", "unlisted"))
for n, mods in {**lists, "modules/unlisted": unlisted}.items():
    bad += [f"{n}: {m} is not there" for m in mods if m not in ours and m not in google]
vendor_boot = set(lists["vendor_boot.modules.load"] + lists["vendor_boot.modules.load.recovery"])
vendor_dlkm = set(lists["vendor_dlkm.modules.list"])
bad += [f"{m}: in no module list" for m in ours if m not in vendor_boot | vendor_dlkm | set(unlisted)]
bad += [f"{m}: in modules/unlisted and in a module list" for m in unlisted if m in vendor_boot | vendor_dlkm]
bad += [f"vendor_dlkm.modules.load: {m} is not in vendor_dlkm.modules.list" for m in lists["vendor_dlkm.modules.load"]
        if m not in vendor_dlkm]
for image, mods, there in (("vendor_boot", vendor_boot, vendor_boot),
                           ("vendor_dlkm", vendor_dlkm, vendor_boot | vendor_dlkm | set(google))):
    for m in sorted(mods & set(ours)):
        for s in sorted(ours[m].undefined):
            by = exporters.get(s, [])
            if s in gki and gki[s][1] != "vmlinux":
                by = [os.path.basename(gki[s][1]) + ".ko"]
            if by and not there & set(by):
                bad.append(f"{image}: {m} takes {s} from {by[0]}, which is not mounted then")
if bad:
    sys.exit("modules that would not load on the GKI kernel, or lists that do not fit them:\n  " + "\n  ".join(bad))
print(f"{len(ours)} modules can load on the GKI kernel: every symbol they take is there, at the same version;"
      " the module lists fit them")
