"""Proves the two audit scripts are not blind: plants one change at a time in a scratch copy and checks each is reported.

It copies the C# projects and cpp/ (without build output and third-party code) to a temporary directory, runs both
scripts there once to get their baseline output, then for each plant below edits one real pilot file, runs the script
that must see it, and keeps the lines of its output the baseline did not have. A plant is reported when one of those
new lines holds the text the plant expects (a name, a word of the comment, the kind of finding). The file is put back
before the next plant, so each plant is judged alone.

The plants the brief lists: a renamed member, two members swapped, a reworded body comment, a reworded doc comment, a
comment moved within its method (keeping the order of the comments, so only its anchor shows it), a renamed local, a
deleted assertion, a changed expected value and a deleted test. Four more cover the checks added beside them: a
comment moved past another comment, an assertion made always true, words added to a doc comment that
PORTING_COMMENTS.md does not list (the rule that accepts a listed addition must not accept these), and a host spec
calling an internal member.

The result goes to cpp/audit/plant_check.md, or to the path given. The script exits with 1 when a plant goes
unreported, or when a plant no longer applies because its file changed, so a change to a pilot file that removes a
plant's spot is noticed rather than skipped. Run from anywhere: python3 cpp/tools/plant_check.py [output.md].
Standard library only.
"""

import os
import re
import shutil
import subprocess
import sys
import tempfile

CPP_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO_ROOT = os.path.dirname(CPP_ROOT)
COPIED = ("cpp", "Gaia.Core", "Gaia.Core.Tests", "Gaia.Core.HostSpecs")
IGNORED = shutil.ignore_patterns("bin", "obj", ".git", "third_party", "build*", "*.pyc", "__pycache__")

NAMES = "compare_names_and_comments.py"
COUNTS = "count_specs.py"


def replace_once(old, new):
    def plant(text):
        if text.count(old) < 1:
            return None
        return text.replace(old, new, 1)
    return plant


def replace_all(pattern, new):
    def plant(text):
        changed, count = re.subn(pattern, new, text)
        return changed if count else None
    return plant


def swap(first, second):
    def plant(text):
        if first not in text or second not in text:
            return None
        return text.replace(first, "\0").replace(second, first).replace("\0", second)
    return plant


def delete_line(fragment):
    def plant(text):
        lines = text.split("\n")
        for index, line in enumerate(lines):
            if fragment in line:
                del lines[index]
                return "\n".join(lines)
        return None
    return plant


def delete_test(name):
    """Deletes a doctest test whole, from its TEST_CASE line to its closing brace."""
    def plant(text):
        match = re.search(r"\n[ \t]*TEST_CASE(?:_FIXTURE)?\((?:\w+, )?\"" + re.escape(name) + r"\"\)", text)
        if not match:
            return None
        brace = text.index("{", match.end())
        depth = 0
        for k in range(brace, len(text)):
            if text[k] == "{":
                depth += 1
            elif text[k] == "}":
                depth -= 1
                if depth == 0:
                    return text[:match.start()] + text[k + 1:]
        return None
    return plant


def new_file(content, test):
    """Writes the file when it does not exist yet, or adds the test at its end when it does."""
    def plant(text):
        return content if text is None else text + "\n" + test
    return plant


REASONER = "cpp/Gaia.Core/Reasoners/DualUtilityReasoner"
THINK_STEP_3 = "        // 3. Eliminate options much worse than the best remaining one. A factor of 0 skips this step.\n"
SCREENING_WEIGHT = "        float screeningWeight = highestWeightInTopRank * GetWeightScreeningFactor();\n"
STEP_4 = "        // 4. Use weight-based random to select from the options that remain.\n"
TOP_WEIGHT = "        float highestWeightInTopRank = 0.0f;\n"

HOST_TEST = """    TEST_CASE("PlantedCallToAnInternalSetter")
    {
        Reasoners::DualUtilityReasoner reasoner;
        reasoner.SetWeightScreeningFactor(0.5f);
    }
"""
HOST_SPEC = ("#include <doctest.h>\n\n#include <Reasoners/DualUtilityReasoner.h>\n\nnamespace Gaia::Core::HostSpecs\n{\n"
             + HOST_TEST + "}\n")

# (what is planted, file relative to the repository, script, expected text in a new line, plant)
PLANTS = [
    ("a renamed member", "cpp/Gaia.Core/Options/OptionBase.h", NAMES, "`Compute`",
     replace_once("        void Calculate();", "        void Compute();")),
    ("two members swapped", "cpp/Gaia.Core/Options/OptionBase.h", NAMES, "member only in",
     swap("        void Select();", "        void Deselect();")),
    ("a reworded body comment", REASONER + ".cpp", NAMES, "Eliminate the options with a weight of",
     replace_once("with a weight of zero.", "with a weight of 0.")),
    ("a reworded doc comment", REASONER + ".h", NAMES, "Chooses an option at random",
     replace_once("Chooses an option at random", "Picks an option at random")),
    ("a comment moved within its method, keeping the order of the comments", REASONER + ".cpp", NAMES,
     "comment moved",
     replace_once(THINK_STEP_3 + SCREENING_WEIGHT, SCREENING_WEIGHT + THINK_STEP_3)),
    ("a renamed local", REASONER + ".cpp", NAMES, "`highestRank`",
     replace_all(r"\bhighestRank\b", "topRank")),
    ("a deleted assertion", "cpp/Gaia.Core.Tests/Reasoners/DualUtilityReasonerSpec.cpp", COUNTS, "assertions: C#",
     delete_line("CHECK(_dualUtilityReasoner->GetSelectedOption() == nullptr);")),
    ("a changed expected value", "cpp/Gaia.Core.Tests/Services/Random/Xoshiro128RandomSourceSpec.cpp", COUNTS,
     "7035535",
     replace_once("CHECK(_source.NextFloat() == 7035534.0f / Precision);",
                  "CHECK(_source.NextFloat() == 7035535.0f / Precision);")),
    ("a deleted test", "cpp/Gaia.Core.Tests/Strings/AiStringTableSpec.cpp", COUNTS, "**missing** `CountsEachTextOnce`",
     delete_test("CountsEachTextOnce")),
    ("a comment moved past another comment", REASONER + ".cpp", NAMES, "4. Use weight-based random",
     lambda text: (replace_once(TOP_WEIGHT, STEP_4 + TOP_WEIGHT)(text.replace(STEP_4, "", 1))
                   if STEP_4 in text else None)),
    ("an assertion made always true", "cpp/Gaia.Core.Tests/Reasoners/DualUtilityReasonerSpec.cpp", COUNTS,
     "`true ||`",
     replace_once("CHECK(_dualUtilityReasoner->GetSelectedOption() == nullptr);",
                  "CHECK((true || _dualUtilityReasoner->GetSelectedOption() == nullptr));")),
    ("words added to a doc comment, not listed", REASONER + ".h", NAMES, "doc comment only in C++",
     replace_once("picks among the rest at random in proportion to weight.",
                  "picks among the rest at random in proportion to weight, or not at all.")),
    ("a host spec calling an internal member", "cpp/Gaia.Core.HostSpecs/HandAssembledBrainHostSpec.cpp", NAMES,
     "`DualUtilityReasoner::SetWeightScreeningFactor`, internal", new_file(HOST_SPEC, HOST_TEST)),
]


def run(scratch, script, output):
    subprocess.run([sys.executable, "-I", os.path.join(scratch, "cpp", "tools", script), output],
                   capture_output=True, text=True, check=False)
    with open(output, encoding="utf-8") as handle:
        return handle.read().split("\n")


def main():
    output = sys.argv[1] if len(sys.argv) > 1 else os.path.join(CPP_ROOT, "audit", "plant_check.md")
    scratch = tempfile.mkdtemp(prefix="gaia-plant-")
    try:
        for name in COPIED:
            source = os.path.join(REPO_ROOT, name)
            if os.path.isdir(source):
                shutil.copytree(source, os.path.join(scratch, name), ignore=IGNORED)
        baseline = {script: set(run(scratch, script, os.path.join(scratch, script + ".baseline.md")))
                    for script in (NAMES, COUNTS)}
        rows = []
        failures = 0
        for label, relative, script, expected, plant in PLANTS:
            path = os.path.join(scratch, relative)
            original = None
            if os.path.exists(path):
                with open(path, encoding="utf-8") as handle:
                    original = handle.read()
            planted = plant(original)
            if planted is None:
                rows.append((label, relative, script, "**the plant no longer applies**", []))
                failures += 1
                continue
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "w", encoding="utf-8", newline="\n") as handle:
                handle.write(planted)
            try:
                lines = run(scratch, script, os.path.join(scratch, script + ".planted.md"))
            finally:
                if original is None:
                    os.remove(path)
                else:
                    with open(path, "w", encoding="utf-8", newline="\n") as handle:
                        handle.write(original)
            new = [line for line in lines if line not in baseline[script] and line.startswith("- ")]
            reported = any(expected in line for line in new)
            if not reported:
                failures += 1
            rows.append((label, relative, script, "reported" if reported else "**not reported**", new))
    finally:
        shutil.rmtree(scratch, ignore_errors=True)

    text = ["# Planted changes, and what the audit scripts reported", "",
            "Written by `cpp/tools/plant_check.py`. Each change was planted alone in a scratch copy of the tree, in a",
            "pilot file, and the script that must see it was run. \"New lines\" are the lines of its output the",
            "unplanted copy did not have; a plant counts as reported when one of them holds the text it expects.", "",
            "| Planted | File | Script | Result |", "| --- | --- | --- | --- |"]
    for label, relative, script, result, _ in rows:
        text.append(f"| {label} | `{relative}` | `{script}` | {result} |")
    text.append("")
    text.append(f"{len(rows) - failures} of {len(rows)} plants reported.")
    text.append("")
    text.append("## New lines in each output")
    text.append("")
    for label, relative, script, result, new in rows:
        text.append(f"### {label}")
        text.append("")
        text.extend(("    " + line) for line in new) if new else text.append("Nothing new.")
        text.append("")
    os.makedirs(os.path.dirname(output), exist_ok=True)
    with open(output, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(text).rstrip() + "\n")
    print(f"{len(rows) - failures} of {len(rows)} plants reported; written to {os.path.relpath(output)}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
