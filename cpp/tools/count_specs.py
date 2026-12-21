"""Counts the tests and assertions of each ported spec file, C# against C++, and lists literal values that differ.

For every spec file under cpp/Gaia.Core.Tests that has a C# twin at the same path under Gaia.Core.Tests, it:

- lists the C# tests ([Test] and [TestCase] methods) and the C++ tests (TEST_CASE and TEST_CASE_FIXTURE), and sorts
  each C# test into ported, skipped (named by a "// Skipped: Name, reason" comment in the C++) or missing;
- counts the assertion statements in each test: Assert.That, Assert.Throws and Assert.Fail in C#, every CHECK and
  REQUIRE form and FAIL in C++, and the C++ spec program's CHECK_ASSERTS and CHECK_NO_ASSERTS;
- compares the literal values, numbers and strings, of each ported test (and its [TestCase] rows) as multisets, and
  the literals outside the tests (fixtures and helpers in the spec file) the same way.

Numbers are compared by value, so 2f and 2.0f are the same literal. A minus sign is kept when it is a unary minus.
Run from anywhere: python3 cpp/tools/count_specs.py [output.md]. Standard library only.
"""

import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import source_text  # noqa: E402

CPP_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO_ROOT = os.path.dirname(CPP_ROOT)
CPP_TESTS = os.path.join(CPP_ROOT, "Gaia.Core.Tests")
CS_TESTS = os.path.join(REPO_ROOT, "Gaia.Core.Tests")

CS_ASSERT = re.compile(r"\bAssert\s*\.\s*(That|Throws|Fail|AreEqual|IsTrue|IsFalse|IsNull|IsNotNull)\s*[<(]")
CPP_ASSERT = re.compile(r"\b(CHECK|REQUIRE|WARN)(_[A-Z_]+)?\s*\(|\bFAIL(_CHECK)?\s*\(")
CS_METHOD = re.compile(
    r"\b(?:public|private|internal|protected)?\s*(?:static\s+)?(?:async\s+)?(?:void|Task)\s+(\w+)\s*\(")
CPP_TEST = re.compile(r"\bTEST_CASE(?:_FIXTURE)?\s*\(\s*(?:([\w:]+)\s*,\s*)?\"([^\"]+)\"")
SKIPPED = re.compile(r"^\s*Skipped:\s*(\w+),?\s*(.*)$")
NUMBER = re.compile(
    r"(?<![\w.])(-\s*)?(0[xX][0-9a-fA-F_']+|(?:\d[\d_']*)?\.?\d[\d_']*(?:[eE][+-]?\d+)?)([fFdDmMuUlL]*)(?![\w.])")
STRING = re.compile(r"(\$*@?\$*)(\"\"\"[\s\S]*?\"\"\"|\"(?:\\.|[^\"\\\n])*\")|'(?:\\.|[^'\\\n])'")
NOT_VALUES = re.compile(r"^[ \t]*#[ \t]*include[^\n]*$|\bTEST_SUITE\s*\(\s*\"[^\"]*\"\s*\)", re.MULTILINE)
UNARY_BEFORE = set("(,=[{:?<>!&|+-*/%") | {""}


def main():
    output = sys.argv[1] if len(sys.argv) > 1 else os.path.join(CPP_ROOT, "audit", "count_specs.md")
    pairs = []
    unpaired = []
    for folder, _, files in os.walk(CPP_TESTS):
        for name in sorted(files):
            if not name.endswith("Spec.cpp"):
                continue
            cpp_path = os.path.join(folder, name)
            relative = os.path.relpath(cpp_path, CPP_TESTS)
            cs_path = os.path.join(CS_TESTS, relative[:-len(".cpp")] + ".cs")
            if os.path.exists(cs_path):
                pairs.append((relative[:-len(".cpp")], cs_path, cpp_path))
            else:
                unpaired.append((relative[:-len(".cpp")], cpp_path))
    pairs.sort()
    unpaired.sort()

    lines = ["# Spec counts, C# against C++", "",
             "Written by `cpp/tools/count_specs.py`. A C# test is ported when a C++ test has its name, skipped when a",
             "`// Skipped:` comment in the C++ names it, and missing otherwise. Assertions are counted as statements",
             "in the source, so a check inside a loop over `[TestCase]` rows counts once on each side.", "",
             "| Spec file | C# tests | `[TestCase]` rows | C++ tests | Skipped | Missing | C++ only | "
             "C# assertions (ported tests) | C++ assertions | Literal differences |",
             "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |"]
    details = []
    totals = collections.Counter()

    for name, cs_path, cpp_path in pairs:
        cs_tests, cs_outside = read_csharp(cs_path)
        cpp_tests, cpp_outside, skipped = read_cpp(cpp_path)
        ported = [t for t in cs_tests if t in cpp_tests]
        skipped_here = [t for t in cs_tests if t not in cpp_tests and t in skipped]
        missing = [t for t in cs_tests if t not in cpp_tests and t not in skipped]
        cpp_only = [t for t in cpp_tests if t not in cs_tests]
        rows = sum(cs_tests[t]["rows"] for t in cs_tests)
        cs_assertions = sum(cs_tests[t]["assertions"] for t in ported)
        cpp_assertions = sum(cpp_tests[t]["assertions"] for t in cpp_tests)
        file_details = []
        literal_differences = 0

        for test in ported:
            cs, cpp = cs_tests[test], cpp_tests[test]
            notes = []
            if cs["assertions"] != cpp["assertions"]:
                notes.append(f"assertions: C# {cs['assertions']}, C++ {cpp['assertions']}")
            only_cs, only_cpp = multiset_difference(cs["literals"], cpp["literals"])
            if only_cs:
                notes.append("literals only in C#: " + format_literals(only_cs))
            if only_cpp:
                notes.append("literals only in C++: " + format_literals(only_cpp))
            literal_differences += len(only_cs) + len(only_cpp)
            if notes:
                file_details.append(f"- `{test}`: " + "; ".join(notes))

        only_cs, only_cpp = multiset_difference(cs_outside, cpp_outside)
        if only_cs or only_cpp:
            notes = []
            if only_cs:
                notes.append("only in C#: " + format_literals(only_cs))
            if only_cpp:
                notes.append("only in C++: " + format_literals(only_cpp))
            file_details.append("- outside the tests (fixture and helpers): " + "; ".join(notes))
        for test in skipped_here:
            file_details.append(f"- skipped `{test}`: {skipped[test]}")
        for test in missing:
            file_details.append(f"- **missing** `{test}`: neither ported nor skipped")
        for test in cpp_only:
            file_details.append(f"- C++ only `{test}`")

        lines.append(f"| {name} | {len(cs_tests)} | {rows} | {len(cpp_tests)} | {len(skipped_here)} | {len(missing)} | "
                     f"{len(cpp_only)} | {cs_assertions} | {cpp_assertions} | {literal_differences} |")
        totals.update({"cs": len(cs_tests), "rows": rows, "cpp": len(cpp_tests), "skipped": len(skipped_here),
                       "missing": len(missing), "cpp_only": len(cpp_only), "cs_assertions": cs_assertions,
                       "cpp_assertions": cpp_assertions, "literals": literal_differences})
        if file_details:
            details.append(f"### {name}")
            details.append("")
            details.extend(file_details)
            details.append("")

    for name, cpp_path in unpaired:
        cpp_tests, _, _ = read_cpp(cpp_path)
        assertions = sum(t["assertions"] for t in cpp_tests.values())
        lines.append(f"| {name} (no C# twin) | 0 | 0 | {len(cpp_tests)} | 0 | 0 | {len(cpp_tests)} | 0 | {assertions} | 0 |")
        totals.update({"cpp": len(cpp_tests), "cpp_only": len(cpp_tests), "cpp_assertions": assertions})

    lines.append(f"| **Total** | {totals['cs']} | {totals['rows']} | {totals['cpp']} | {totals['skipped']} | "
                 f"{totals['missing']} | {totals['cpp_only']} | {totals['cs_assertions']} | {totals['cpp_assertions']} | "
                 f"{totals['literals']} |")
    lines.append("")
    lines.append("## Differences by file")
    lines.append("")
    lines.extend(details if details else ["None.", ""])

    os.makedirs(os.path.dirname(output), exist_ok=True)
    with open(output, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines).rstrip() + "\n")
    print(f"{len(pairs)} spec files compared, {totals['missing']} missing tests, "
          f"{totals['literals']} literal differences in ported tests; written to {os.path.relpath(output)}")
    return 1 if totals["missing"] else 0


def read_csharp(path):
    text = source_text.read(path)
    code, blank, _ = source_text.mask(text, "cs")
    tests = collections.OrderedDict()
    taken = []
    previous_end = 0
    for match in CS_METHOD.finditer(blank):
        attributes_start = max(blank.rfind(c, 0, match.start()) for c in ";{}")
        attributes_start = max(attributes_start, previous_end)
        attributes = code[attributes_start:match.start()]
        attributes_blank = blank[attributes_start:match.start()]
        open_paren = blank.find("(", match.end() - 1)
        after_parameters = source_text.matching_paren(blank, open_paren)
        body_start = blank.find("{", after_parameters)
        arrow = blank.find("=>", after_parameters)
        semicolon = blank.find(";", after_parameters)
        if arrow >= 0 and (body_start < 0 or arrow < body_start) and (semicolon < 0 or arrow < semicolon):
            body_end = blank.find(";", arrow) + 1
            body_start = arrow
        elif body_start >= 0 and (semicolon < 0 or body_start < semicolon):
            body_end = source_text.matching_brace(blank, body_start)
        else:
            continue
        previous_end = body_end
        is_test = re.search(r"\[\s*(Test|TestCase)\b", attributes_blank)
        if not is_test:
            continue
        rows = len(re.findall(r"\[\s*TestCase\b", attributes_blank))
        literals = []
        for row in re.finditer(r"\[\s*TestCase\s*\(", attributes_blank):
            row_open = attributes_blank.find("(", row.start())
            row_end = source_text.matching_paren(attributes_blank, row_open)
            literals.extend(literals_in(attributes[row_open:row_end]))
        body = code[body_start:body_end]
        literals.extend(literals_in(body))
        tests[match.group(1)] = {"assertions": len(CS_ASSERT.findall(blank[body_start:body_end])), "rows": rows,
                                 "literals": literals}
        taken.append((attributes_start, body_end))
    return tests, literals_in(remove_ranges(code, taken))


def read_cpp(path):
    text = source_text.read(path)
    code, blank, comments = source_text.mask(text, "cpp")
    tests = collections.OrderedDict()
    taken = []
    for match in CPP_TEST.finditer(code):
        if blank[match.start()] == " ":
            continue
        open_paren = code.find("(", match.start())
        after = source_text.matching_paren(blank, open_paren)
        body_start = blank.find("{", after)
        body_end = source_text.matching_brace(blank, body_start)
        tests[match.group(2)] = {"assertions": len(CPP_ASSERT.findall(blank[body_start:body_end])),
                                 "literals": literals_in(code[body_start:body_end])}
        taken.append((match.start(), body_end))
    skipped = collections.OrderedDict()
    pending = None
    previous_end = 0
    for start, end, kind, body in comments:
        found = SKIPPED.match(body)
        between = text[previous_end:start]
        if found:
            pending = found.group(1)
            skipped[pending] = found.group(2).strip()
        elif pending and kind == "//" and body.strip() and between.strip() == "" and between.count("\n") == 1:
            # The next line of the same comment.
            skipped[pending] = (skipped[pending] + " " + body.strip()).strip()
        else:
            pending = None
        previous_end = end
    return tests, literals_in(remove_ranges(code, taken)), skipped


def remove_ranges(text, ranges):
    pieces = []
    last = 0
    for start, end in sorted(ranges):
        pieces.append(text[last:start])
        last = max(last, end)
    pieces.append(text[last:])
    return "".join(pieces)


def literals_in(code):
    """The literal values in a stretch of comment-free code: numbers by value, strings by their text."""
    code = NOT_VALUES.sub(" ", code)
    found = []
    strings = []
    for match in STRING.finditer(code):
        strings.append((match.start(), match.end()))
        if match.group(2) is None:
            found.append(match.group(0))
        elif "$" in match.group(1):
            # An interpolated string compares as its fixed pieces, which the C++ writes as concatenated literals.
            for piece in re.split(r"(?<!\{)\{[^{}]*\}(?!\})", string_text(match.group(2))):
                if piece:
                    found.append("\"" + piece + "\"")
        else:
            found.append("\"" + string_text(match.group(2)) + "\"")
    without_strings = remove_ranges(code, strings)
    for match in NUMBER.finditer(without_strings):
        before = without_strings[:match.start()].rstrip()
        sign = ""
        if match.group(1):
            previous = before[-1:] if before else ""
            if previous in UNARY_BEFORE or before.endswith("return"):
                sign = "-"
        value = number_value(match.group(2), match.group(3))
        if value is None:
            continue
        found.append(sign + value)
    return found


def string_text(literal):
    if literal.startswith("\"\"\""):
        inner = literal[3:-3]
        lines = inner.split("\n")
        return source_text.normalize_space(" ".join(lines))
    return unescape(literal[1:-1])


def unescape(inner):
    """Reads the escapes C# and C++ share, so "a\\u0082" and "a\\xC2\\x82" are the same text."""
    data = bytearray()
    i = 0
    while i < len(inner):
        if inner[i] == "\\" and i + 1 < len(inner):
            kind = inner[i + 1]
            if kind == "u" and re.fullmatch(r"[0-9a-fA-F]{4}", inner[i + 2:i + 6]):
                data += chr(int(inner[i + 2:i + 6], 16)).encode("utf-8")
                i += 6
                continue
            if kind == "x":
                hex_digits = re.match(r"[0-9a-fA-F]{1,2}", inner[i + 2:])
                if hex_digits:
                    data.append(int(hex_digits.group(0), 16))
                    i += 2 + len(hex_digits.group(0))
                    continue
            simple = {"n": "\n", "t": "\t", "r": "\r", "0": "\0", "\\": "\\", "\"": "\"", "'": "'"}
            if kind in simple:
                data += simple[kind].encode("utf-8")
                i += 2
                continue
        data += inner[i].encode("utf-8")
        i += 1
    return data.decode("utf-8", errors="backslashreplace").encode("unicode_escape").decode("ascii")


def number_value(digits, suffix):
    cleaned = digits.replace("_", "").replace("'", "")
    try:
        if cleaned.lower().startswith("0x"):
            return str(int(cleaned, 16))
        if re.fullmatch(r"\d+", cleaned) and "f" not in suffix.lower() and "d" not in suffix.lower():
            return str(int(cleaned))
        value = float(cleaned)
        return str(int(value)) if value.is_integer() and abs(value) < 1e15 else repr(value)
    except ValueError:
        return None


def multiset_difference(first, second):
    a, b = collections.Counter(first), collections.Counter(second)
    return sorted((a - b).elements()), sorted((b - a).elements())


def format_literals(values):
    counted = collections.Counter(values)
    return ", ".join(f"`{v}`" + (f" ×{n}" if n > 1 else "") for v, n in sorted(counted.items()))


if __name__ == "__main__":
    sys.exit(main())
