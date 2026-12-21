"""Counts the tests and assertions of each ported spec file, C# against C++, and lists literal values that differ.

For every spec file under cpp/Gaia.Core.Tests and cpp/Gaia.Core.HostSpecs that has a C# twin at the same path under
Gaia.Core.Tests or Gaia.Core.HostSpecs, it:

- lists the C# tests ([Test] and [TestCase] methods) and the C++ tests (TEST_CASE and TEST_CASE_FIXTURE), and sorts
  each C# test into ported, skipped (named by a "// Skipped: Name, reason." or "// Not in C++: Name, reason." comment
  in the C++), pending (named by a "// Pending loading: Name." comment, accepted for now and listed in its own
  section, "Pending loading") or missing. "// Not in the pilot:" is not read: a test it names is missing;
- counts the assertion statements in each test: Assert.That, Assert.Throws and Assert.Fail in C#, every CHECK and
  REQUIRE form and FAIL in C++, and the C++ spec program's CHECK_ASSERTS and CHECK_NO_ASSERTS;
- compares the literal values, numbers and strings, of each ported test (and its [TestCase] rows) as multisets, and
  the literals outside the tests (fixtures and helpers in the spec file) the same way.

Numbers are compared by value, so 2f and 2.0f are the same literal. A minus sign is kept when it is a unary minus.

It also reports, under "Assertions that cannot fail", what a script can see of an assertion made always true:

- a C++ assertion whose text, outside strings, holds "true ||" or "|| true";
- a C++ assertion that compares a value with itself: the two sides of ==, !=, <, >, <= or >= (within each operand of
  a top-level && or ||), or the two arguments of CHECK_EQ and its kin, the same text once white space is removed;
- a C++ assertion of a bare literal: its condition, outer parentheses and a leading ! removed, is true, false,
  nullptr, a number, a string or a character;
- a ported C++ test with no assertion where its C# twin has at least one.

The fresh read covers what a script cannot see.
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
# The spec projects, each with the prefix its files carry in the output. cpp/Gaia.Core.HostSpecs may not exist yet.
SPEC_PROJECTS = (("Gaia.Core.Tests", ""), ("Gaia.Core.HostSpecs", "Gaia.Core.HostSpecs/"))

CS_ASSERT = re.compile(r"\bAssert\s*\.\s*(That|Throws|Fail|AreEqual|IsTrue|IsFalse|IsNull|IsNotNull)\s*[<(]")
CPP_ASSERT = re.compile(r"\b(CHECK|REQUIRE|WARN)(_[A-Z_]+)?\s*\(|\bFAIL(_CHECK)?\s*\(")
CS_METHOD = re.compile(
    r"\b(?:public|private|internal|protected)?\s*(?:static\s+)?(?:async\s+)?(?:void|Task)\s+(\w+)\s*(?:<[^<>()]*>\s*)?\(")
CPP_TEST = re.compile(r"\bTEST_CASE(?:_FIXTURE)?\s*\(\s*(?:([\w:]+)\s*,\s*)?\"([^\"]+)\"")
# "// Skipped: <TestName>, <reason>." and "// Not in C++: <TestName>, <reason>." skip a test. "// Pending loading:
# <TestName>." marks a test that waits for the loading layer: accepted for now, and listed under "Pending loading".
# "// Not in the pilot:" is no longer read: a test it names is missing.
SKIPPED = re.compile(r"^\s*(Skipped:|Not in C\+\+:|Pending loading:)\s*(\w+)(?:,|\.?\s*$|\.\s)\s*(.*)$")
NUMBER = re.compile(
    r"(?<![\w.])(-\s*)?(0[xX][0-9a-fA-F_']+|(?:\d[\d_']*)?\.?\d[\d_']*(?:[eE][+-]?\d+)?)([fFdDmMuUlL]*)(?![\w.])")
STRING = re.compile(r"(\$*@?\$*)(\"\"\"[\s\S]*?\"\"\"|\"(?:\\.|[^\"\\\n])*\")|'(?:\\.|[^'\\\n])'")
NOT_VALUES = re.compile(r"^[ \t]*#[ \t]*include[^\n]*$|\bTEST_SUITE\s*\(\s*\"[^\"]*\"\s*\)", re.MULTILINE)
UNARY_BEFORE = set("(,=[{:?<>!&|+-*/%") | {""}
PENDING = "pending loading"
MARKERS = ("Skipped:", "Not in C++:", "Pending loading:", "Not in the pilot:", "Port", "Internal to the library.",
           "Internal to the library, and protected to a game's derived class.",
           "Backing field")


def main():
    output = sys.argv[1] if len(sys.argv) > 1 else os.path.join(CPP_ROOT, "audit", "count_specs.md")
    pairs = []
    unpaired = []
    unported = []
    for project, prefix in SPEC_PROJECTS:
        cpp_root = os.path.join(CPP_ROOT, project)
        cs_root = os.path.join(REPO_ROOT, project)
        for folder, _, files in os.walk(cpp_root):
            for name in sorted(files):
                if not name.endswith("Spec.cpp"):
                    continue
                cpp_path = os.path.join(folder, name)
                relative = os.path.relpath(cpp_path, cpp_root)
                cs_path = os.path.join(cs_root, relative[:-len(".cpp")] + ".cs")
                key = prefix + relative[:-len(".cpp")].replace(os.sep, "/")
                if os.path.exists(cs_path):
                    pairs.append((key, cs_path, cpp_path))
                else:
                    unpaired.append((key, cpp_path))
        for folder, folders, files in os.walk(cs_root):
            folders[:] = sorted(f for f in folders if f not in ("bin", "obj"))
            for name in sorted(files):
                if not name.endswith("Spec.cs"):
                    continue
                relative = os.path.relpath(os.path.join(folder, name), cs_root)[:-len(".cs")]
                if not os.path.exists(os.path.join(cpp_root, relative + ".cpp")):
                    unported.append((prefix + relative.replace(os.sep, "/"), os.path.join(folder, name),
                                     os.path.isdir(cpp_root)))
    pairs.sort()
    unpaired.sort()
    unported.sort()

    lines = ["# Spec counts, C# against C++", "",
             "Written by `cpp/tools/count_specs.py`. A C# test is ported when a C++ test has its name, skipped when a",
             "`// Skipped:` comment in the C++ names it, and missing otherwise. Assertions are counted as statements",
             "in the source, so a check inside a loop over `[TestCase]` rows counts once on each side.", "",
             "| Spec file | C# tests | `[TestCase]` rows | C++ tests | Skipped | Pending loading | Missing | C++ only | "
             "C# assertions (ported tests) | C++ assertions | Literal differences | Cannot fail |",
             "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |"]
    details = []
    pending_tests = []
    cannot_fail = []
    totals = collections.Counter()

    for name, cs_path, cpp_path in pairs:
        cs_tests, cs_outside = read_csharp(cs_path)
        cpp_tests, cpp_outside, skipped = read_cpp(cpp_path)
        ported = [t for t in cs_tests if t in cpp_tests]
        skipped_here = [t for t in cs_tests if t not in cpp_tests and t in skipped and skipped[t] != PENDING]
        pending_here = [t for t in cs_tests if t not in cpp_tests and skipped.get(t) == PENDING]
        pending_tests.extend((name, t) for t in pending_here)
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

        suspects = [f"line {line}" + (f", `{test}`" if test else "") + f": {why}: `{shown}`"
                    for line, test, shown, why in suspect_assertions(cpp_path)]
        suspects.extend(f"line {cpp_tests[t]['line']}, `{t}`: has no assertion, where the C# test has "
                        f"{cs_tests[t]['assertions']}" for t in ported
                        if cs_tests[t]["assertions"] and not cpp_tests[t]["assertions"])
        if suspects:
            cannot_fail.append(f"### {name}")
            cannot_fail.append("")
            cannot_fail.extend("- " + line for line in suspects)
            cannot_fail.append("")

        lines.append(f"| {name} | {len(cs_tests)} | {rows} | {len(cpp_tests)} | {len(skipped_here)} | "
                     f"{len(pending_here)} | {len(missing)} | "
                     f"{len(cpp_only)} | {cs_assertions} | {cpp_assertions} | {literal_differences} | {len(suspects)} |")
        totals.update({"cs": len(cs_tests), "rows": rows, "cpp": len(cpp_tests), "skipped": len(skipped_here),
                       "pending": len(pending_here),
                       "missing": len(missing), "cpp_only": len(cpp_only), "cs_assertions": cs_assertions,
                       "cpp_assertions": cpp_assertions, "literals": literal_differences,
                       "cannot_fail": len(suspects)})
        if file_details:
            details.append(f"### {name}")
            details.append("")
            details.extend(file_details)
            details.append("")

    for name, cpp_path in unpaired:
        cpp_tests, _, _ = read_cpp(cpp_path)
        assertions = sum(t["assertions"] for t in cpp_tests.values())
        suspects = [f"line {line}" + (f", `{test}`" if test else "") + f": {why}: `{shown}`"
                    for line, test, shown, why in suspect_assertions(cpp_path)]
        if suspects:
            cannot_fail.append(f"### {name} (no C# twin)")
            cannot_fail.append("")
            cannot_fail.extend("- " + line for line in suspects)
            cannot_fail.append("")
        lines.append(f"| {name} (no C# twin) | 0 | 0 | {len(cpp_tests)} | 0 | 0 | 0 | {len(cpp_tests)} | 0 | {assertions} | "
                     f"0 | {len(suspects)} |")
        totals.update({"cpp": len(cpp_tests), "cpp_only": len(cpp_tests), "cpp_assertions": assertions,
                       "cannot_fail": len(suspects)})

    lines.append(f"| **Total** | {totals['cs']} | {totals['rows']} | {totals['cpp']} | {totals['skipped']} | "
                 f"{totals['pending']} | {totals['missing']} | {totals['cpp_only']} | {totals['cs_assertions']} | {totals['cpp_assertions']} | "
                 f"{totals['literals']} | {totals['cannot_fail']} |")
    lines.append("")
    lines.append("## Assertions that cannot fail")
    lines.append("")
    lines.append("An assertion holding `true ||` or `|| true`, comparing a value with itself, or checking a bare literal,")
    lines.append("and a ported test with no assertion where its C# twin has some.")
    lines.append("")
    lines.extend(cannot_fail if cannot_fail else ["None.", ""])
    unported_tests = 0
    unported_lines = []
    for name, cs_path, folder_exists in unported:
        cs_tests, _ = read_csharp(cs_path)
        unported_tests += len(cs_tests)
        unported_lines.append(f"- {name}: {len(cs_tests)} tests" + ("" if folder_exists else
                                                                    ", and its C++ folder does not exist yet"))
    lines.append("## Spec files not yet ported")
    lines.append("")
    lines.append("Each C# spec file with no C++ twin, with its tests, which the table above does not count. "
                 f"{len(unported)} files, {unported_tests} tests.")
    lines.append("")
    lines.extend(unported_lines or ["None."])
    lines.append("")
    lines.append("## Pending loading")
    lines.append("")
    lines.append("Each C# test the C++ marks `// Pending loading:`, accepted for now while the loading layer is ported.")
    lines.append(f"This list must shrink to nothing. {len(pending_tests)} tests.")
    lines.append("")
    lines.extend([f"- {name}: `{test}`" for name, test in pending_tests] or ["None."])
    lines.append("")
    lines.append("## Differences by file")
    lines.append("")
    lines.extend(details if details else ["None.", ""])

    os.makedirs(os.path.dirname(output), exist_ok=True)
    with open(output, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines).rstrip() + "\n")
    print(f"{len(pairs)} spec files compared, {totals['missing']} missing tests, "
          f"{totals['cannot_fail']} assertions that cannot fail, "
          f"{totals['literals']} literal differences in ported tests; written to {os.path.relpath(output)}")
    return 1 if totals["missing"] or totals["cannot_fail"] else 0


def read_csharp(path):
    text = source_text.read(path)
    code, blank, _ = source_text.mask(text, "cs")
    tests = collections.OrderedDict()
    taken = []
    previous_end = 0
    for match in CS_METHOD.finditer(blank):
        attributes_start = attributes_before(blank, match.start())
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


def attributes_before(blank, position):
    """Where the attribute lists ([Test], [TestCase(...)], ...) in front of a declaration begin. Read back over
    balanced brackets, so a brace inside an attribute's arguments (new[] { ... }) is not taken for the end of the
    member before."""
    k = position
    while True:
        j = k
        while j > 0 and blank[j - 1].isspace():
            j -= 1
        if j == 0 or blank[j - 1] != "]":
            return k
        depth = 0
        i = j - 1
        while i >= 0:
            if blank[i] == "]":
                depth += 1
            elif blank[i] == "[":
                depth -= 1
                if depth == 0:
                    break
            i -= 1
        if i < 0:
            return k
        k = i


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
                                 "literals": literals_in(code[body_start:body_end]),
                                 "line": source_text.line_of(text, match.start())}
        taken.append((match.start(), body_end))
    skipped = collections.OrderedDict()
    current = None
    previous_end = 0
    for start, end, kind, body in comments:
        found = SKIPPED.match(body)
        between = text[previous_end:start]
        if found:
            current = found.group(2)
            reason = found.group(3).strip()
            if found.group(1) == "Pending loading:":
                reason = PENDING
            skipped[current] = reason
        elif current and skipped[current] != PENDING and kind == "//" and body.strip() and between.strip() == "" \
                and between.count("\n") == 1 and not body.strip().startswith(MARKERS):
            # The next line of the same comment.
            skipped[current] = (skipped[current] + " " + body.strip()).strip()
        else:
            current = None
        previous_end = end
    return tests, literals_in(remove_ranges(code, taken)), skipped


# ----------------------------------------------------------------------------------------------------------------
# Assertions that cannot fail

COMPARISON = re.compile(r"==|!=|<=|>=|(?<![<-])<(?![<=])|(?<![>-])>(?![>=])")
TWO_ARGUMENTS = {"EQ", "NE", "LT", "GT", "LE", "GE"}
BARE_LITERAL = re.compile(
    r"^(?:true|false|nullptr|NULL|[-+]?(?:0[xX][0-9a-fA-F']+|\d[\d']*\.?\d*(?:[eE][+-]?\d+)?|\.\d+(?:[eE][+-]?\d+)?)"
    r"[fFuUlL]*|\"(?:\\.|[^\"\\])*\"|'(?:\\.|[^'\\])+')$")


def suspect_assertions(path):
    """Each C++ assertion in a spec file that cannot fail, as (line, test or None, assertion text, why)."""
    text = source_text.read(path)
    code, blank, _ = source_text.mask(text, "cpp")
    tests = []
    for match in CPP_TEST.finditer(code):
        if blank[match.start()] == " ":
            continue
        body_start = blank.find("{", source_text.matching_paren(blank, code.find("(", match.start())))
        tests.append((match.start(), source_text.matching_brace(blank, body_start), match.group(2)))
    found = []
    for match in CPP_ASSERT.finditer(blank):
        open_paren = blank.find("(", match.start())
        close = source_text.matching_paren(blank, open_paren)
        arguments_code = code[open_paren + 1:close - 1]
        arguments_blank = blank[open_paren + 1:close - 1]
        macro = match.group(0).rstrip("( \t\n")
        test = next((name for start, end, name in tests if start <= match.start() < end), None)
        shown = source_text.normalize_space(code[match.start():close])
        line = source_text.line_of(text, match.start())
        for why in assertion_problems(macro, arguments_code, arguments_blank):
            found.append((line, test, shown, why))
    return found


def assertion_problems(macro, arguments_code, arguments_blank):
    problems = []
    squeezed = " ".join(arguments_blank.split())
    if re.search(r"(?<![\w])true\s*\|\|", squeezed) or re.search(r"\|\|\s*true(?![\w])", squeezed):
        problems.append("holds `true ||` or `|| true`")
    suffix = macro.split("_")[-1] if "_" in macro else ""
    arguments = split_arguments(arguments_code, arguments_blank)
    if suffix in TWO_ARGUMENTS and len(arguments) >= 2:
        if squeeze(arguments[0][0]) == squeeze(arguments[1][0]):
            problems.append("compares a value with itself")
        return problems
    if macro.startswith("FAIL") or not arguments:
        return problems
    condition_code, condition_blank = arguments[0]
    for operand_code, operand_blank in split_logical(condition_code, condition_blank):
        sides = split_comparison(operand_code, operand_blank)
        if len(sides) == 2 and squeeze(sides[0]) and squeeze(sides[0]) == squeeze(sides[1]):
            problems.append("compares a value with itself")
            break
    bare = squeeze(condition_code)
    while bare.startswith("(") and bare.endswith(")") and source_text.matching_paren(bare, 0) == len(bare):
        bare = bare[1:-1]
    bare = bare.lstrip("!")
    while bare.startswith("(") and bare.endswith(")") and source_text.matching_paren(bare, 0) == len(bare):
        bare = bare[1:-1]
    if BARE_LITERAL.match(bare):
        problems.append("checks a bare literal")
    return problems


def squeeze(text):
    return "".join(text.split())


def split_arguments(code, blank):
    """Splits a macro's arguments at top-level commas, read from blank so a comma in a string never splits. Each piece
    is (code, blank)."""
    pieces = []
    depth = 0
    last = 0
    for k, ch in enumerate(blank):
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        elif ch == "," and depth == 0:
            pieces.append((code[last:k], blank[last:k]))
            last = k + 1
    pieces.append((code[last:], blank[last:]))
    return [piece for piece in pieces if piece[0].strip()]


def split_logical(code, blank):
    """The operands of a condition's top-level && and ||, each as (code, blank)."""
    pieces = []
    depth = 0
    last = 0
    k = 0
    while k < len(blank):
        ch = blank[k]
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        elif depth == 0 and blank.startswith(("&&", "||"), k):
            pieces.append((code[last:k], blank[last:k]))
            last = k + 2
            k += 2
            continue
        k += 1
    pieces.append((code[last:], blank[last:]))
    return pieces


def split_comparison(code, blank):
    """The two sides of an operand's one top-level comparison, or the operand alone."""
    depth = 0
    for k, ch in enumerate(blank):
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        elif depth == 0:
            match = COMPARISON.match(blank, k)
            if match and not blank[:k].rstrip().endswith("operator"):
                return [code[:k], code[match.end():]]
    return [code]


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
                data += chr(int(inner[i + 2:i + 6], 16)).encode("utf-8", "surrogatepass")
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
