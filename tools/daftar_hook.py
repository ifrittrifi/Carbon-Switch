#!/usr/bin/env python3
"""Alamat hook yang berlaku di Switch, satu per baris. Hook di dalam #ifndef __SWITCH__ (khusus simulasi) tidak ikut:
tanpa penyaringan ini linker mencari pembungkus yang tidak pernah dikompilasi."""
import os, re
def daftar():
    aktif, r = [], set()
    D = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "runtime")
    for l in [l for n in ("curang.inc", "cepat.inc", "hooks.inc") for l in open(os.path.join(D, n))]:
        s = l.strip()
        if re.match(r"#\s*if", s): aktif.append(not re.match(r"#\s*ifndef\s+__SWITCH__", s)); continue
        if re.match(r"#\s*else", s): aktif[-1] = not aktif[-1]; continue
        if re.match(r"#\s*endif", s): aktif.pop(); continue
        if all(aktif): r |= set(re.findall(r"(?:^(?:TRACE|SKIP)\(|__wrap_func_)([0-9A-F]{8})", l))
    return r
if __name__ == "__main__": print("\n".join(sorted(daftar())))
