"""helpers.py SRC DST PLAN: copy the source tree and add the unused helper functions listed in PLAN (see ../README.md).
PLAN is {file: {n: count}}: put count helpers behind the n-th closing brace in column 0, on the same line, so no line moves."""
import json, os, re, shutil, sys


def function_ends(text):
    """Lines whose brace in column 0 closes a function, not a block inside a branch of #if."""
    blank = lambda m: re.sub(r"[^\n]", " ", m[0])
    text = re.sub(r"/\*.*?\*/|//[^\n]*|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'", blank, text, flags=re.S)
    ends, depth, base, stack, macro = set(), 0, 0, [], False
    for i, line in enumerate(text.split("\n")):
        s, was_macro = line.strip(), macro
        macro = (was_macro or s.startswith("#")) and s.endswith("\\")
        if was_macro:
            continue
        if s.startswith("#"):
            word = re.match(r"#\s*(\w*)", s)[1]
            if word.startswith("if"):
                stack.append(depth)
            elif word in ("else", "elif") and stack:
                depth = stack[-1]
            elif word == "endif" and stack:
                stack.pop()
            continue
        if re.match(r"extern\s+\{\s*$", line):  # extern "C" {
            base = depth + 1
        depth += line.count("{") - line.count("}")
        if line.startswith("}") and depth <= base:
            ends.add(i)
        if depth < base:
            base = 0
    return ends


src, dst, plan = sys.argv[1:]
plan = json.load(open(plan))
shutil.rmtree(dst, ignore_errors=True)
shutil.copytree(src, dst)
added = 0
for name, places in plan.items():
    path = os.path.join(dst, name)
    text = open(path, encoding="latin1", newline="").read()
    lines, ends, n = text.split("\n"), function_ends(text), 0
    tag = re.sub(r"\W", "_", name.rsplit(".", 1)[0])
    for i, line in enumerate(lines):
        if not re.match(r"^\}\s*(//.*)?\r?$", line):
            continue
        count = places.get(str(n), 0) if i in ends else 0
        if count:
            rest = line[1:].strip()
            lines[i] = "} " + " ".join("void icfh_%s_%d_%d(void){volatile int a[16];a[0]=0;}" % (tag, n, q) for q in range(count)) \
                + (" " + rest if rest else "") + ("\r" if line.endswith("\r") else "")
            added += count
        n += 1
    open(path, "w", encoding="latin1", newline="").write("\n".join(lines))
assert added == sum(sum(p.values()) for p in plan.values()), "a helper found no place"
print("helpers:", added)
