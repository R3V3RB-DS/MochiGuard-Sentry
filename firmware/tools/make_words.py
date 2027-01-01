#!/usr/bin/env python3
"""Packs firmware/words/*.txt for the memory card, and writes src/core/words_data.h: the numbers of everything in it, and the
few lines that are also in the program for a board without its card.

make_words.py OUT      writes OUT/words.pak and src/core/words_data.h
make_words.py --check  only checks that src/core/words_data.h is up to date
--dog after these       for the dog version: with what words/dog.txt changes, and words_data_dog.h

words.pak: "SNTRYWRD", then in 32 bits, low byte first: format, size of the file in sectors, how many groups, number of records in all,
then for each group its first record and how many it has. From sector 1 on where each record starts (32 bits), one more than there are.
Then the records. Most are lines of text that end in 0. A step of a talk: see src/core/talk.h.
"""
import re
import struct
import sys
import zlib
from pathlib import Path

FW = Path(__file__).resolve().parent.parent
FORMAT = 1
errors = []
DOG = "--dog" in sys.argv[2:]


def bad(*a):
    errors.append(" ".join(map(str, a)))


def rows(name):
    return [l.rstrip() for l in (FW / "words" / name).read_text().split("\n") if l.strip() and not l.startswith("#")]


# A line of the cat, and what the dog says there.
swaps = {}
if DOG:
    both = rows("dog.txt")
    for a, b in zip(both[::2], both[1::2]):
        if not b.startswith("> ") or a in swaps:
            bad("dog.txt:", a, b)
        swaps[a] = b[2:]


def lines(name):
    out = []
    for l in rows(name):
        star = "*" if l[0] == "*" else ""
        out.append(star + swaps.pop(l[len(star):]) if l[len(star):] in swaps else l)
    return out


def text(s):
    if not s.isascii():
        bad("only plain letters:", s)
    return s.encode() + b"\0"


groups, builtin = [], []  # (name, records), (group, record number, bytes)


def group(name, records):
    groups.append((name, records))
    return len(groups) - 1


# What the cat says.
cur = None
for l in lines("lines.txt"):
    if l[0] == "[":
        cur = group(l[1:-1].title().replace(" ", ""), [])
        continue
    keep, l = l[0] == "*", l.lstrip("*")
    parts = [p.strip() for p in l.split("|")]
    for p in parts:
        if len(p) > 78:
            bad("too long:", p)
    rec = b"".join(text(p) for p in parts)
    if keep:
        builtin.append((cur, len(groups[cur][1]), rec))
    groups[cur][1].append(rec)

# The quiz.
quiz, level = [], 0
for l in rows("quiz.txt"):
    if l[0] == "[":
        level += 1
        continue
    p = [x.strip() for x in l.split("|")]
    if len(p) != 5 or len(p[0]) > 62 or len(p[4]) > 130 or any(not 0 < len(x) <= 27 for x in p[1:4]) or len(set(p[1:4])) != 3:
        bad("quiz:", l)
    quiz.append(b"".join(map(text, p)))
EACH = 15
if level != 5 or len(quiz) != 5 * EACH:
    bad("the quiz needs", EACH, "questions in each of 5 levels, not", len(quiz), "in", level)
group("Quiz", quiz)

# The lessons, in the order of Topic: four parts, question, three answers, why, then the number of the right answer.
lessons, body = [], None
for l in rows("lessons.txt") + ["[end]"]:
    if l[0] == "[":
        if body is not None:
            if len(body) != 7:
                bad("lesson with", len(body), "lines:", body[0])
                continue
            a = [x.strip() for x in body[5].split("|")]
            right = [i for i, x in enumerate(a) if x[0] == "*"]
            a = [x.lstrip("*") for x in a]
            if len(a) != 3 or len(right) != 1 or any(len(x) > 28 for x in a) or any(not 30 < len(x) <= 172 for x in body[:4]) or len(body[4]) > 80 or len(body[6]) > 110:
                bad("lesson:", body[4])
            lessons.append(b"".join(map(text, body[:5] + a + [body[6]])) + text(str(right[0])))
        body = []
    else:
        body.append(l)
topics = re.search(r"enum class Topic : uint8_t \{(.*?)Count", (FW / "src/core/guide.h").read_text(), re.S).group(1).count(",")
if topics != len(lessons):
    bad(topics, "topics,", len(lessons), "lessons")
group("Lesson", lessons)

# Makers by Bluetooth company number.
maker = {}
for l in rows("makers.txt"):
    maker[int(l[:4], 16)] = l[5:]
group("Maker", [text(maker.get(i, "")) for i in range(max(maker) + 1)])

# Talks.
names = lambda path, kind: {n.strip(): i for i, n in enumerate(re.sub(r"//.*", "", re.search(r"enum class " + kind + r" : uint8_t \{(.*?)\}", (FW / path).read_text(), re.S).group(1)).split(",")) if n.strip()}
act, fx, icon = names("src/core/art.h", "Act"), names("src/core/art.h", "Fx"), names("src/type.h", "Icon")
SPECIAL = ["DONE", "BREATHE", "JOKE", "DIARY_YES", "DIARY_NO", "AGE_CHILD", "AGE_TEEN", "AGE_ADULT"]  # talk::Done and on, from 0xFFFF down
steps, order = {}, []


def ages(s):  # a bit for each age, and one more for: only with a diary
    m = sum({"c": 1, "t": 2, "a": 4}.get(x, 0) for x in s)
    return (m or 7) | (8 if "d" in s else 0)


for l in lines("talk.txt"):
    if l[0] == "@":
        w = l[1:].split(" key=")
        f = w[0].split()
        s = steps[f[0]] = {"flags": set(f[1:]), "key": w[1].strip() if len(w) > 1 else "", "say": [], "to": []}
        order.append(f[0])
        if s["flags"] - {"secret", "write", "keep"}:
            bad("flags of", f[0])
    elif l[0] == ">":
        m = re.fullmatch(r"> (\w+) (.+?)(?: \[(\w+)\])? -> (\w+)", l)
        if not m or m[1] not in icon or len(m[2]) > 11:
            bad("button:", l)
            continue
        s["to"].append((icon[m[1]], m[2], ages(m[3] or ""), m[4]))
    else:
        m = re.fullmatch(r"(?:\[(\w+)\] )?(\w+) (\S+): (.*)", l)
        if not m or m[2] not in act or (m[3] != "-" and m[3] not in fx):
            bad("line:", l)
            continue
        v = [x.strip() for x in m[4].split(" / ")]
        for x in v:
            if len(x.replace("{name}", "Maximiliana Rose"[:15])) > 80 or "{" in x.replace("{name}", ""):
                bad("too long to say:", x)
        s["say"].append((ages(m[1] or ""), act[m[2]], fx.get(m[3], 254) + 1, [x.replace("{name}", "\1") for x in v]))
packed = []
for n in order:
    s = steps[n]
    b = bytes([("secret" in s["flags"]) | ("write" in s["flags"]) << 1, len(s["say"]), len(s["to"])]) + text(s["key"])
    for a, k, f, v in s["say"]:
        b += bytes([a, k, f % 256, len(v)]) + b"".join(map(text, v))
    for i, label, a, to in s["to"]:
        if to not in SPECIAL and to not in steps:
            bad(n, "leads to", to, "which isn't there")
            continue
        b += struct.pack("<BBH", a, i, 0xFFFF - SPECIAL.index(to) if to in SPECIAL else order.index(to)) + text(label)
    if len(b) > 1000:
        bad(n, "is too long")
    for bit in (1, 2, 4):
        if not 1 <= sum(1 for o in s["to"] if o[2] & bit) <= 6 or not any(x[0] & bit and not x[0] & 8 for x in s["say"]):
            bad(n, "has too many or no buttons or words for age", bit)
    packed.append(b)
    if "keep" in s["flags"]:
        builtin.append((len(groups), order.index(n), b))
        for o in s["to"]:
            if o[3] in steps and "keep" not in steps[o[3]]["flags"]:
                bad(n, "is kept in the program, but leads to", o[3])
    # Once something is a secret, it stays one, and what was written down before can't be taken back.
    for o in s["to"]:
        if "secret" in s["flags"] and o[3] in steps and "secret" not in steps[o[3]]["flags"]:
            bad("the secret", n, "leads to", o[3])


def reach(n, seen):
    for o in steps[n]["to"]:
        if o[3] in steps and o[3] not in seen:
            seen.add(o[3])
            reach(o[3], seen)
    return seen


for n in order:
    r = reach(n, {n})
    if "write" in steps[n]["flags"] and any("secret" in steps[x]["flags"] for x in r):
        bad(n, "writes before a secret")
    if not any(o[3] in ("DONE", "AGE_CHILD", "DIARY_YES") for x in r for o in steps[x]["to"]):
        bad(n, "never ends")
alive = set().union(*(reach(n, {n}) for n in ("age", "diary", "feel", "again", "basic")))
if set(order) - alive:
    bad("nobody gets to", set(order) - alive)
group("Step", packed)

for a in swaps:
    bad("dog.txt changes a line that isn't there:", a)
if errors:
    sys.exit("\n".join(errors))

table, records, first = [], [], 0
for n, r in groups:
    table.append((first, len(r)))
    records += r
    first += len(r)
start = 512 + (len(records) + 1) * 4
offsets, at = [], start
for r in records:
    offsets.append(at)
    at += len(r)
offsets.append(at)
sectors = (at + 511) // 512
head = b"SNTRYWRD" + struct.pack("<IIII", FORMAT, sectors, len(groups), len(records)) + b"".join(struct.pack("<II", *t) for t in table)
assert len(head) <= 508
pack = head.ljust(508, b"\0")
rest = struct.pack(f"<{len(offsets)}I", *offsets) + b"".join(records)
rest = rest.ljust(sectors * 512 - 512, b"\0")
pack += struct.pack("<I", zlib.crc32(rest)) + rest

blob, at = b"", []
for g, i, b in sorted(builtin):
    at.append(f"{{{g}, {i}, {len(blob)}, {len(b)}}}")
    blob += b
q = lambda b: "".join(chr(c) if 32 <= c < 127 and chr(c) not in '"\\?' else f"\\{c:03o}" for c in b)
lines = [blob[i:i + 60] for i in range(0, len(blob), 60)]
h = f"""// Generated by tools/make_words.py from words/*.txt. Do not edit by hand.
#pragma once
#include <cstdint>

namespace mc {{
namespace words {{

enum class Group : uint8_t {{ {', '.join(n for n, _ in groups)}, Count }};
enum Step : uint16_t {{ {', '.join(n[0].upper() + n[1:] + 'Step = ' + str(order.index(n)) for n in ("age", "diary", "feel", "again", "basic", "help"))} }};

#ifdef WORDS_BUILTIN
// What a board without its card can still say.
struct Kept {{ uint8_t group; uint16_t record, at, length; }};
static const Kept kKept[] = {{{', '.join(at)}}};
static const char kText[] =
""" + "\n".join(f'    "{q(l)}"' for l in lines) + """;
#endif

}  // namespace words
}  // namespace mc
"""
to = FW / ("src/core/words_data_dog.h" if DOG else "src/core/words_data.h")
if sys.argv[1] == "--check":
    sys.exit(0 if to.read_text() == h else f"{to.name} is not up to date: run tools/make_words.py")
if not to.exists() or to.read_text() != h:
    to.write_text(h)
out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)
(out / "words.pak").write_bytes(pack)
print(f"words.pak {len(pack)} bytes:", ", ".join(f"{n} {len(r)}" for n, r in groups) + f". In the program: {len(blob)} bytes")
