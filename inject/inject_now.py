"""Injects the menu blob into GTA V via ps5debug-NG, with debug output."""
import struct, time, sys, os
import dbg as d

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)

RVA_RUN = 0x0305B8E0
ORIG = bytes.fromhex("488D8754010000488905023BD302")
STOLEN = 14

def dbg(msg): print(f"[DEBUG] {msg}")

def syms():
    out = {}
    for line in open(os.path.join(ROOT, "blob_syms.txt")):
        parts = line.split()
        if len(parts) == 2: out[parts[0]] = int(parts[1], 16)
    return out

def check(pid, run):
    st, cur = d.read(pid, run, STOLEN)
    ok = cur[:7] == ORIG[:7]
    dbg(f"prologue @ {run:#x}: {cur.hex(' ').upper()}")
    dbg(f"expected:            {ORIG.hex(' ').upper()}")
    dbg(f"prologue match: {'OK' if ok else 'MISMATCH'}")
    return ok, cur

def main():
    check_only = "--check" in sys.argv
    S = syms()
    blob = open(os.path.join(ROOT, "blob.bin"), "rb").read()
    dbg(f"blob: {len(blob)} bytes | hook_run@{S['hook_run']:#x} g_origRun@{S['g_origRun']:#x}")

    pid = d.gta_pid()
    if not pid:
        dbg("GTA V is not running"); print("RESULT: DEBUG FAILED"); return 1
    base, _ = d.exe_base(pid)
    if not base:
        dbg("could not find executable base"); print("RESULT: DEBUG FAILED"); return 1
    run = base + RVA_RUN
    dbg(f"pid={pid} base={base:#x} run={run:#x}")

    ok, cur = check(pid, run)
    if not ok:
        dbg("offset mismatch - your game build differs from 01.011.001")
        print("RESULT: DEBUG FAILED (offsets do not match this game build)")
        return 1
    if check_only:
        print("RESULT: DEBUG SUCCESS (offsets match, no patch applied)")
        return 0

    if cur[:2] == b"\xFF\x25":
        dbg("hook already installed -> restoring canonical prologue")
        if d.write(pid, run, ORIG) != d.SUCCESS:
            dbg("restore failed"); print("RESULT: DEBUG FAILED"); return 1
        ok, cur = check(pid, run)
        if not ok:
            print("RESULT: DEBUG FAILED"); return 1

    disp, = struct.unpack_from("<i", cur, 10)
    abs_dest = run + 14 + disp
    dbg(f"absolute dest of mov [rip+disp]: {abs_dest:#x}")

    addr, st = d.alloc(pid, 0x14000)
    if not addr or addr < 0x10000:
        dbg(f"ALLOC failed: {d.nm(st)} {addr}"); print("RESULT: DEBUG FAILED"); return 1
    dbg(f"memory: {addr:#x}")

    if d.write(pid, addr, blob) != d.SUCCESS:
        dbg("blob write failed"); print("RESULT: DEBUG FAILED"); return 1
    st, back = d.read(pid, addr, 256)
    if back[:256] != blob[:256]:
        dbg("blob verification failed"); print("RESULT: DEBUG FAILED"); return 1
    dbg("blob written and verified: OK")

    tramp = addr + ((len(blob) + 15) & ~15)
    code = bytearray()
    code += cur[:7]
    code += b"\x49\xBB" + struct.pack("<Q", abs_dest)
    code += b"\x49\x89\x03"
    code += b"\xFF\x25\x00\x00\x00\x00" + struct.pack("<Q", run + STOLEN)
    if d.write(pid, tramp, bytes(code)) != d.SUCCESS:
        dbg("trampoline write failed"); print("RESULT: DEBUG FAILED"); return 1
    if d.write(pid, addr + S["g_origRun"], struct.pack("<Q", tramp)) != d.SUCCESS:
        dbg("g_origRun write failed"); print("RESULT: DEBUG FAILED"); return 1
    dbg(f"trampoline {tramp:#x}, g_origRun written: OK")

    dbg(f"protect blob: {d.nm(d.protect(pid, addr, 0x14000, 7))}")
    dbg(f"protect text: {d.nm(d.protect(pid, run & ~0x3FFF, 0x8000, 7))}")

    patch = b"\xFF\x25\x00\x00\x00\x00" + struct.pack("<Q", addr + S["hook_run"])
    if d.write(pid, run, patch) != d.SUCCESS:
        dbg("hook apply failed"); print("RESULT: DEBUG FAILED"); return 1
    st, rb = d.read(pid, run, 14)
    dbg(f"hook bytes readback: {rb.hex(' ').upper()}")
    dbg(f"hook applied: {'OK' if rb[:2] == b'\\xFF\\x25' else 'FAIL'}")

    dbg("proof of life:")
    prev, alive = None, False
    for i in range(8):
        time.sleep(1.0)
        st, b = d.read(pid, addr + S["g_hits"], 8)
        if len(b) < 8: continue
        h, = struct.unpack("<Q", b)
        dbg(f"  t+{i+1}s g_hits={h}")
        if prev is not None and h > prev: alive = True; break
        prev = h

    if alive:
        open(os.path.join(HERE, "injected.txt"), "w").write(f"{pid} {base} {addr} {tramp}")
        print("RESULT: DEBUG SUCCESS - HOOK ALIVE. R1 + R2 opens the menu.")
        return 0

    dbg("no signal - reverting")
    d.write(pid, run, ORIG)
    print("RESULT: DEBUG FAILED (no hook signal, reverted)")
    return 2

if __name__ == "__main__":
    sys.exit(main())
