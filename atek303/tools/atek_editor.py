#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Javier (Animatek)
"""Talk to an ATEK303 over USB-MIDI with the web editor's SysEx (F0 7D 41 54 ...; atek303/EDITOR-PROPUESTA.md and
app/app.c "the web editor's SysEx"): read and set its parameters, follow its knobs, and read, write, load, save and
erase its presets. For trying the protocol before the web editor exists. Needs mido with python-rtmidi (the venv of
terceros/rescate/MvaveFM1Unbricker has both).

  atek_editor.py [--port NAME] COMMAND ...
    info                     version, protocol, counts
    desc [ID|all]            what a parameter is (all: the 32)
    dump                     every parameter, with its text
    get ID|NAME              one parameter (ID 0..31, or its label: CUTOFF, "ENV MOD", ...)
    set ID|NAME VALUE        set it (0..16383 for a continuous one; the number for a list or a count)
    watch [SECONDS]          print what changes on the FM-1 (knobs, presets) while it runs (default 30)
    list                     the 32 presets
    load SLOT [--now]        load preset SLOT (1..32); running, it waits for the end of the pattern unless --now
    save SLOT NAME           the sound as it is, into SLOT
    erase SLOT               empty SLOT
    pget SLOT FILE           preset SLOT into FILE (the record as the firmware keeps it)
    pput SLOT FILE           FILE into preset SLOT
    selftest [--write]       every command once; --write also saves, copies and erases presets, in empty slots only
  The port: the first MIDI port whose name has "ATEK303" (fm1-live --usb names its own after the firmware too)."""
import sys
import time

HDR = [0xF0, 0x7D, 0x41, 0x54]
RC = {0: "ok", 1: "bad arguments", 2: "flash failed", 3: "empty", 4: "not an ATEK303 preset", 5: "busy (a USB backup)"}
KIND = {0: "continuous", 1: "list", 2: "count"}


def v14(v):
    return [v & 0x7F, (v >> 7) & 0x7F]


def get14(b, i):
    return b[i] | b[i + 1] << 7


def cstr(b, i):
    """an ASCII string ended by 0 at b[i]: (text, the index after it)"""
    j = b.index(0, i)
    return bytes(b[i:j]).decode("ascii", "replace"), j + 1


def pack7(data):
    out = []
    for i in range(0, len(data), 7):
        g = data[i:i + 7]
        out.append(sum((x >> 7) << j for j, x in enumerate(g)))
        out += [x & 0x7F for x in g]
    return out


def unpack7(d):
    out, i = [], 0
    while i < len(d):
        hi = d[i]
        i += 1
        g = d[i:i + 7]
        out += [x | ((hi >> j) & 1) << 7 for j, x in enumerate(g)]
        i += len(g)
    return out


class Atek:
    def __init__(self, port=None):
        import mido
        names = mido.get_input_names()
        want = port or "ATEK303"
        inn = next((n for n in names if want.lower() in n.lower()), None)
        outn = next((n for n in mido.get_output_names() if want.lower() in n.lower()), None)
        if not inn or not outn:
            raise SystemExit(f"no MIDI port with {want!r} in its name (inputs: {names})")
        self.port = inn
        self.inp = mido.open_input(inn)
        self.out = mido.open_output(outn)
        self.mido = mido
        self.pushes = []                       # pushes (cmds 8, 9) that came in while waiting for an answer
        self.retries = 0                       # requests sent again (no answer the first time)

    def close(self):
        self.inp.close()
        self.out.close()

    def frames(self, timeout):
        """the SysEx frames of ours that come in within timeout s (as lists of bytes, F0 .. F7)"""
        end = time.time() + timeout
        while time.time() < end:
            for m in self.inp.iter_pending():
                if m.type == "sysex" and list(m.data[:3]) == HDR[1:]:
                    yield [0xF0] + list(m.data) + [0xF7]
            time.sleep(0.002)

    def ask(self, cmd, args=(), timeout=0.4, tries=3):
        """one request, its answer (the bytes after the cmd, F7 left out), or None. One at a time, as the protocol asks.
        A request with no answer is sent again (tries in all): in fm1-live about one in 200 requests never reaches the
        firmware (30/11; on a real FM-1 not measured yet). Every command is safe to send twice (see Atek.pput)"""
        for _ in range(tries):
            for _ in self.inp.iter_pending():  # anything left over from before
                pass
            self.out.send(self.mido.Message("sysex", data=HDR[1:] + [cmd] + [int(a) & 0x7F for a in args]))
            for f in self.frames(timeout):
                if f[4] == cmd:
                    return f[5:-1]
                if f[4] in (8, 9):
                    self.pushes.append(f)
            self.retries += 1
        return None

    # --- the commands ---
    def info(self):
        b = self.ask(1)
        if b is None:
            raise SystemExit("no answer to INFO: is it an ATEK303 with the editor's SysEx (1.6 or later)?")
        ver, i = cstr(b, 0)
        return {"version": ver, "protocol": b[i], "params": b[i + 1], "presets": b[i + 2], "pages": b[i + 3],
                "record": get14(b, i + 4), "part": get14(b, i + 6)}

    def desc(self, pid):
        b = self.ask(2, [pid])
        if b is None:
            return None
        lo, hi, page = get14(b, 2), get14(b, 4), b[6]
        label, i = cstr(b, 7)
        pname, i = cstr(b, i)
        n, names = b[i], []
        i += 1
        for _ in range(n):
            s, i = cstr(b, i)
            names.append(s)
        return {"id": b[0], "kind": KIND[b[1]], "min": lo, "max": hi, "page": page, "label": label, "page_name": pname,
                "list": names}

    def get(self, pid):
        b = self.ask(3, [pid])
        return None if b is None else (get14(b, 1), cstr(b, 3)[0])

    def set(self, pid, value):
        b = self.ask(4, [pid] + v14(value))
        return None if b is None else (get14(b, 1), cstr(b, 3)[0])

    def dump(self):
        b = self.ask(5)
        return None if b is None else {"preset": b[0], "dirty": b[1], "page": b[2],
                                       "values": [get14(b, 3 + 2 * i) for i in range((len(b) - 3) // 2)]}

    def watch(self, on):
        return self.ask(6, [1 if on else 0])

    def ping(self):
        return self.ask(7)

    def plist(self):
        out = []
        for start in (0, 16):
            b = self.ask(20, [start, 16])
            i = 2
            for k in range(b[1]):
                used = b[i]
                name, i = cstr(b, i + 1)
                out.append((b[0] + k, used, name))
        return out

    def pget(self, slot):
        rec, part = [], 0
        while True:
            b = self.ask(21, [slot, part])
            if b is None:
                break
            size = get14(b, 2)
            rec += unpack7(b[4:])
            part += 1
            if len(rec) >= size:
                return bytes(rec[:size])
        raise SystemExit(f"PRESET_GET {slot + 1}: no answer for part {part}")

    def pput(self, slot, rec, part_size):
        """the record into the slot, part by part. Sent twice is safe: part 0 starts it again; a later part sent again
        after the firmware took it is refused as out of order (1), and then what is in the slot says whether it took"""
        rc = None
        nparts = (len(rec) + part_size - 1) // part_size
        for part in range(nparts):
            chunk = list(rec[part * part_size:(part + 1) * part_size])
            before = self.retries
            b = self.ask(22, [slot, part] + v14(len(rec)) + pack7(chunk), timeout=3.0)
            if b is None:
                raise SystemExit(f"PRESET_PUT {slot + 1}: no answer for part {part}")
            rc = b[2]
            if rc == 1 and self.retries > before and part:   # its first send took after all
                if part == nparts - 1 and self.pget(slot)[16:] == bytes(rec[16:]):
                    rc = 0
                continue
            if rc:
                break
        return rc

    def slot_cmd(self, cmd, slot, extra=(), timeout=3.0):
        before = self.retries
        b = self.ask(cmd, [slot] + list(extra), timeout=timeout)
        if b is None:
            return None
        if cmd == 25 and b[1] == 3 and self.retries > before:   # ERASE sent again: empty means the first one did it
            return 0
        return b[1]


def param_id(a, labels):
    if a.isdigit():
        return int(a)
    up = a.upper()
    for i, lab in enumerate(labels):
        if lab == up:
            return i
    raise SystemExit(f"{a!r}: not a parameter (one of: {', '.join(labels)})")


def labels_of(at):
    return [at.desc(i)["label"] for i in range(32)]


def show_push(f):
    if f[4] == 8:
        print(f"  CHANGED  id {f[5]:2}  {get14(f, 6):5}  {cstr(f, 8)[0]}")
    elif f[4] == 9:
        print(f"  RELOAD   preset {f[5] or '-'}")


def selftest(at, write):
    ok = True

    def check(what, cond):
        nonlocal ok
        print(("  ok   " if cond else "  FAIL ") + what)
        ok = ok and bool(cond)
    inf = at.info()
    check(f"INFO {inf}", inf["protocol"] == 1 and inf["params"] == 32 and inf["presets"] == 32)
    descs = [at.desc(i) for i in range(32)]
    check("DESC of the 32 parameters", all(d and d["id"] == i for i, d in enumerate(descs)))
    check("DESC past the 32: no answer", at.ask(2, [32], tries=1) is None)
    at.retries = 0
    d = at.dump()
    check(f"DUMP: {len(d['values'])} values, preset {d['preset'] or '-'}", len(d["values"]) == 32)
    gets = [at.get(i) for i in range(32)]
    check("GET each agrees with DUMP", all(g and g[0] == d["values"][i] for i, g in enumerate(gets)))
    # SET and back: the first continuous parameter, to its other end, then as it was
    pid = next(i for i, x in enumerate(descs) if x["kind"] == "continuous")
    before = gets[pid][0]
    other = 0 if before > 8191 else 16383
    r = at.set(pid, other)
    check(f"SET {descs[pid]['label']} {other} -> {r}", r and r[0] == other)
    r = at.set(pid, before)
    check(f"SET back {before} -> {r}", r and r[0] == before)
    # a list: WAVE (or the first list) to its last entry and back
    lid = next(i for i, x in enumerate(descs) if x["kind"] == "list")
    lb = gets[lid][0]
    r = at.set(lid, descs[lid]["max"] + 5)
    check(f"SET {descs[lid]['label']} past its end is clamped -> {r}", r and r[0] == descs[lid]["max"])
    at.set(lid, lb)
    check("WATCH on", at.watch(1) == [1])
    check("PING", at.ping() == [0])
    check("WATCH off", at.watch(0) == [0])
    pl = at.plist()
    check(f"PRESET_LIST: {sum(u for _, u, _ in pl)} of 32 used", len(pl) == 32)
    used = [s for s, u, _ in pl if u]
    if used:
        rec = at.pget(used[0])
        check(f"PRESET_GET {used[0] + 1}: {len(rec)} bytes", len(rec) == inf["record"])
    if write:
        empty = [s for s, u, _ in pl if not u]
        if len(empty) < 2:
            print("  (skipped the writes: fewer than two empty slots)")
        else:
            a, b = empty[-1], empty[-2]
            check(f"PRESET_SAVE {a + 1} as SELFTEST", at.slot_cmd(24, a, list(b"SELFTEST")) == 0)
            rec = at.pget(a)
            check(f"PRESET_PUT its record into {b + 1}", at.pput(b, rec, inf["part"]) == 0)
            check("the copy reads back the same", at.pget(b) == rec)
            check(f"PRESET_LOAD {b + 1} at once", at.slot_cmd(23, b, [1]) == 0)
            bad = bytearray(rec)
            bad[16] = 0
            check("a record that is not an ATEK303 preset is refused", at.pput(a, bytes(bad), inf["part"]) == 4)
            check(f"PRESET_ERASE {a + 1} and {b + 1}", at.slot_cmd(25, a) == 0 and at.slot_cmd(25, b) == 0)
            pl2 = at.plist()
            check("both empty again", not pl2[a][1] and not pl2[b][1])
    print(f"selftest: {'all ok' if ok else 'FAILED'} ({at.retries} requests sent again)")
    return ok


def main(argv):
    port = None
    if len(argv) > 1 and argv[0] == "--port":
        port, argv = argv[1], argv[2:]
    if not argv:
        print(__doc__)
        return 2
    at = Atek(port)
    cmd, a = argv[0], argv[1:]
    try:
        if cmd == "info":
            print(at.port, at.info())
        elif cmd == "desc":
            ids = range(32) if not a or a[0] == "all" else [param_id(a[0], labels_of(at))]
            for i in ids:
                d = at.desc(i)
                extra = f"  [{', '.join(d['list'])}]" if d["list"] else ""
                print(f"{i:2}  {d['page_name']:6} {d['label']:10} {d['kind']:10} {d['min']}..{d['max']}{extra}")
        elif cmd == "dump":
            d = at.dump()
            labs = labels_of(at)
            print(f"preset {d['preset'] or '-'}, {'changed' if d['dirty'] else 'saved'}, page {d['page'] + 1}")
            for i, v in enumerate(d["values"]):
                print(f"{i:2}  {labs[i]:10} {v:5}  {at.get(i)[1]}")
        elif cmd == "get":
            i = param_id(a[0], labels_of(at))
            print(i, *at.get(i))
        elif cmd == "set":
            i = param_id(a[0], labels_of(at))
            print(i, *at.set(i, int(a[1])))
        elif cmd == "watch":
            secs = float(a[0]) if a else 30.0
            print("watching", at.watch(1), f"for {secs} s; turn the knobs")
            end, ping = time.time() + secs, 0.0
            while time.time() < end:
                if time.time() > ping:
                    at.ping()
                    ping = time.time() + 1.0
                    for f in at.pushes:
                        show_push(f)
                    at.pushes.clear()
                for f in at.frames(0.05):
                    show_push(f)
            at.watch(0)
        elif cmd == "list":
            for s, used, name in at.plist():
                print(f"{s + 1:2}  {name if used else '-'}")
        elif cmd == "load":
            print(RC.get(at.slot_cmd(23, int(a[0]) - 1, [1 if "--now" in a else 0])))
        elif cmd == "save":
            print(RC.get(at.slot_cmd(24, int(a[0]) - 1, list(" ".join(a[1:]).encode("ascii", "ignore")))))
        elif cmd == "erase":
            print(RC.get(at.slot_cmd(25, int(a[0]) - 1)))
        elif cmd == "pget":
            rec = at.pget(int(a[0]) - 1)
            open(a[1], "wb").write(rec)
            print(f"{len(rec)} bytes into {a[1]}")
        elif cmd == "pput":
            print(RC.get(at.pput(int(a[0]) - 1, open(a[1], "rb").read(), at.info()["part"])))
        elif cmd == "selftest":
            return 0 if selftest(at, "--write" in a) else 1
        else:
            print(__doc__)
            return 2
    finally:
        at.close()
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
