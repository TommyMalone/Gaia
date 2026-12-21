"""Checks that every ported C# file's members and comments came across to its C++ twin, in order.

For each C++ file under cpp/Gaia.Core, cpp/Gaia.Core.Tests and cpp/Gaia.Core.HostSpecs whose C# twin sits at the same
path (Foo.h and Foo.cpp against Foo.cs), it reads:

- the members of every type, in order. A C# member is matched by a C++ member of the same name after the rename
  rules: a property becomes GetX and SetX, a yes-or-no property keeps its name and gains SetX, so both sides are
  compared with a leading Get or Set removed. A spec file's tests are left to count_specs.py, which compares them;
  its fixture's other members are checked as "Local names" below says.
- the comments, in order, as blocks: a run of /// lines is one doc block, and a run of // lines one line block.
  Doc blocks are matched in order against the C++ doc blocks, and line blocks against the C++ line blocks, header
  first, then source.

What it allows, and nothing else:

- a C# member named in a "// Not in C++: <member>, <reason>." or "// Skipped: <TestName>, <reason>." comment of the
  twin, and every comment inside it (a note that names a signature, such as Equals(object), leaves out only that
  overload). The member must stand first in the note, alone, before a comma or the final period, or the note is
  reported as not read. Inside a function body the marker stands for a statement and names no member;
- for now, a C# member or test named in a "// Pending loading: <member>." comment, the same way; every such line is
  also listed in its own section, "Pending loading", so the list can be watched until it is empty;
- "// Not in the pilot:" is no longer accepted. Each such line is listed in its own section, and the member it names
  is reported as missing;
- a C# member a "// Port:" note says the C++ writes another way: "the static class of" free functions, "the static
  constructor" folded into a definition, "the implicit operator from" text given by the constructors;
- C++ members and comments after a "// Port only" comment, up to the next blank line, or to the end of the
  enclosing scope when the comment says "from here to the end of"; backing fields after a "// Backing field"
  comment; destructors and using-declarations;
- C++ line comments that begin with one of the port's markers (MARKERS): "Internal to the library.", "Internal to
  the library, and protected to a game's derived class.", "Not in C++:", "Pending loading:", "Port only:", "Port:",
  "Backing fields", "Skipped:", and "Not in the pilot:", which is listed apart as above;
- a C++ doc block that repeats a C# doc block's whole summary, or the whole block, as a setter repeats its property's;
- "Port:" notes inside a C++ doc block, for a file with a row in cpp/PORTING_COMMENTS.md;
- a comment listed for that file in cpp/PORTING_COMMENTS.md: a block holding a phrase of four or more words quoted
  in that file's rows;
- a C++ comment that stands at the place of a C# comment (the two are paired by the ordered match, never searched
  for elsewhere in the file), holds every word of it in order, and adds only a "Port:" note or words listed for that
  file in cpp/PORTING_COMMENTS.md, such as an ownership sentence added to a remarks;
- a marker line ("Port:", "Port only", ...) that ends a C++ line comment block: the block is compared without it, so
  "// An assembled option ... at enable." followed by "// Port: a DualUtilityReasoner stands in ..." matches the C#
  line alone;
- fixture helpers moved above their tests (the rule "Fixture helpers" in cpp/PORTING.md "Calls made", under
  "Specs"): in a spec file, the comments of a fixture's helper members (its methods, fields and nested types that
  are not tests) written below its first test are read as if they stood just above that first test, in their own
  order. Nothing else is read out of place.
- a body comment standing among a spec test's [TestCase] attributes, whose C++ twin stands at the test's rows (the
  rule "[TestCase] rows" in cpp/PORTING.md "Calls made", under "Specs": the attributes become a local array named
  rows and a loop over it, so a comment among them moves with them); see among_test_case_rows;
- an <exception> tag whose cref names GAIA_ASSERT, the blanket change PORTING_COMMENTS.md describes;
- the renames listed in RENAMES below, each logged in cpp/PORTING.md "Calls made";
- a C# file named in NOT_IN_CPP_FILES, with its reason, which has no C++ twin on purpose. It is listed in its own
  section, "Not in C++"; any other C# file with no twin is listed under "Not yet ported" and fails the run.

How declarations are read, so that a form of C# or C++ is not taken for a member:

- a declaration's name is the identifier before its own parameter list. Parentheses inside angle brackets belong to a
  type argument (C++ std::function<std::unique_ptr<TBase>()>, C# List<(SpecificationNode element, ...)>), and
  parentheses whose closing one is followed by an identifier are a C# tuple type ("static (BrainMonitor,
  BrainMonitor) RunFleetOnce()", "readonly (Vector3 OnTheBoundary, Vector3 Outward)[] BoxWaysOut"); neither is the
  parameter list (parameter_paren). The element names of a C# tuple type are not locals (in_tuple_type);
- a statement inside a function body, such as a call in a template's definition in an .inl file, is never read as a
  free function's declaration;
- a "Port only" comment under an access label marks the nested type below it, as it marks any other member.

Local names: every parameter and local of a ported C# member (declarations, out variables, pattern variables,
deconstructions, lambda parameters) must appear, with the same name, in its C++ twin: the C++ overload with as many
parameters, read from its definition where it has one, or every getter and setter of a property. In a spec file a
test's twin is the doctest test of its name, every private field of the fixture must be a C++ field of the same name,
and every other fixture member must have a C++ member of its name. A member reported missing is not read again here.
The differences allowed are listed by name in ALLOWED_LOCALS and ALLOWED_FIXTURE_MEMBERS, each with its reason. In
library files a private field is a member, compared in order with the rest.

Overloads: a C# overload is its own member, so an overload the C++ leaves out is reported with its parameters. Only a
C++ getter and the setter after it read as one name.

Comments are matched in order only. A C# comment whose words appear elsewhere in the twin file, out of order, is
reported, both where the C# has it and where the C++ has it. A body comment that keeps its order but stands before
another statement is reported too: each matched line comment is compared by its anchor, the identifiers of the code
line it stands before (or, for a comment at the end of a line, of the code to its left), with a leading Get or Set
removed and a few spellings that differ only by language read as one (STATEMENT_WORDS). The anchor reads past the
lines ANCHOR_SKIPPED and DECLARED_FOR_OUT name, each with the rule that allows it. A pair whose anchors share no
identifier is reported as moved.

Besides the pairs, the output lists, each in its own section: the C# files with no C++ twin yet (a cpp/ folder that
does not exist yet, as cpp/Gaia.Core.HostSpecs may not, lists all its project's files); the C# files NOT_IN_CPP_FILES
leaves out, with their reasons; every call in the host specs to a member declared under a "// Internal to the
library." line, or under "// Internal to the library, and protected to a game's derived class." (a C# protected
internal member) reached other than from a derived host class (see host_internal_calls); every "// Not in the pilot:"
line; and every "// Pending loading:" line. The run fails on anything reported, on a file not yet ported, on a host
call to an internal member and on a "// Not in the pilot:" line.

Everything else is reported. Run from anywhere: python3 cpp/tools/compare_names_and_comments.py [output.md].
Standard library only.
"""

import difflib
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import source_text  # noqa: E402

CPP_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO_ROOT = os.path.dirname(CPP_ROOT)

# C++ name -> C# name, per file, for renames the port's rules forced. Each is logged in cpp/PORTING.md.
RENAMES = {
    "Gaia.Core/Considerations/VariableConsiderationBase": {
        # The property MissingVariableWeights already takes GetMissingVariableWeights.
        "GetMissingVariableWeightsOrWarn": "GetMissingVariableWeights",
    },
}

# Markers a C++ comment line may begin with. A marker is never matched against the C# comments.
MARKERS = ("Internal to the library.", "Internal to the library, and protected to a game's derived class.", "Not in C++:",
           "Pending loading:", "Port only", "Port:", "Backing field", "Skipped:", "Not in the pilot:")
# Markers that leave a C# member out: "// Not in C++: <member>, <reason>." for what C++ cannot express,
# "// Pending loading: <member>." for the loading layer still being ported (listed apart, under "Pending loading"),
# and "// Skipped: <TestName>, <reason>." for a spec test. "// Not in the pilot:" is no longer accepted: each such line
# is listed under "Not in the pilot", and the member it names is reported as missing.
OMISSION_MARKERS = ("Not in C++:", "Pending loading:", "Skipped:")
TYPE_KEYWORD = re.compile(r"\b(class|struct|interface|enum|record)\b")
IDENTIFIER = re.compile(r"[A-Za-z_~]\w*")


def main():
    output = sys.argv[1] if len(sys.argv) > 1 else os.path.join(CPP_ROOT, "audit", "names_and_comments.md")
    listed = read_listed_comments(os.path.join(CPP_ROOT, "PORTING_COMMENTS.md"))
    pairs = find_pairs()

    summary = ["# Members and comments, C# against C++", "",
               "Written by `cpp/tools/compare_names_and_comments.py`. Members are compared for library files and spec",
               "helpers; spec files' tests are compared by `count_specs.py`. \"Allowed\" counts the differences the",
               "script's rules accept; \"Local names\" counts the parameters, locals and spec fixture fields",
               "checked; \"Reported\" counts the rest, each listed below.", "",
               "| File | C# members | Matched | Allowed | C# comment blocks | Matched | Allowed | Local names | Reported |",
               "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |"]
    details = []
    pending = []
    stale = []
    totals = [0] * 8

    for key, cs_path, cpp_paths in pairs:
        result = compare(key, cs_path, cpp_paths, listed, RENAMES.get(key, {}))
        pending.extend((key,) + entry for entry in result["pending"])
        stale.extend((key,) + entry for entry in result["stale"])
        row = [result["cs_members"], result["matched_members"], result["allowed_members"], result["cs_blocks"],
               result["matched_blocks"], result["allowed_blocks"], result["local_names"], len(result["reported"])]
        totals = [a + b for a, b in zip(totals, row)]
        summary.append(f"| {key} | " + " | ".join(str(v) for v in row) + " |")
        if result["reported"]:
            details.append(f"### {key}")
            details.append("")
            details.extend("- " + line for line in result["reported"])
            details.append("")

    summary.append("| **Total** | " + " | ".join(f"**{v}**" for v in totals) + " |")
    summary.append("")
    summary.append("## Reported")
    summary.append("")
    summary.extend(details if details else ["Nothing.", ""])
    summary.append("## Not yet ported")
    summary.append("")
    summary.append("Each C# file with no C++ twin at the same path under `cpp/`.")
    summary.append("")
    unported = not_yet_ported()
    left_out_files = []
    for project in PROJECTS:
        files = [f for f in unported.get(project, []) if (project, f) not in NOT_IN_CPP_FILES]
        left_out_files.extend((project, f) for f in unported.get(project, []) if (project, f) in NOT_IN_CPP_FILES)
        absent = "" if os.path.isdir(os.path.join(CPP_ROOT, project)) else f" `cpp/{project}/` does not exist yet."
        summary.append(f"- **{project}**: {len(files)} files.{absent} " + ", ".join(f"`{f}`" for f in files))
        unported[project] = files
    summary.append("")
    summary.append("## Not in C++")
    summary.append("")
    summary.append("Each C# file with no C++ twin on purpose, with the reason the script's list gives.")
    summary.append("")
    summary.extend([f"- {project}/{name}: {NOT_IN_CPP_FILES[(project, name)]}." for project, name in left_out_files]
                   or ["None."])
    summary.append("")
    summary.append("## Host specs calling internal members")
    summary.append("")
    summary.append("Each call in `cpp/Gaia.Core.HostSpecs/` to a member the library declares under")
    summary.append("`// Internal to the library.`, which a host cannot reach in C#, or under `// Internal to the library,")
    summary.append("and protected to a game's derived class.` reached other than from a host class derived from its own.")
    summary.append("")
    internal_calls = host_internal_calls()
    summary.extend(internal_calls or ["None."])
    summary.append("")
    summary.append("## Not in the pilot")
    summary.append("")
    summary.append("Each `// Not in the pilot:` line left in the C++. The marker is no longer accepted: the member it")
    summary.append("names is reported above as missing, and the line goes when the member is ported or marked")
    summary.append(f"`// Not in C++:` or `// Pending loading:`. {len(stale)} lines.")
    summary.append("")
    summary.extend([f"- {key}, {name} line {line}: {quote(note)}" for key, name, line, note in stale] or ["None."])
    summary.append("")
    summary.append("## Pending loading")
    summary.append("")
    summary.append("Each `// Pending loading:` line, accepted for now as an allowed omission while the loading layer is")
    summary.append(f"ported. This list must shrink to nothing. {len(pending)} lines.")
    summary.append("")
    summary.extend([f"- {key}, {name} line {line}: `{member}`" for key, name, line, member in pending] or ["None."])

    os.makedirs(os.path.dirname(output), exist_ok=True)
    with open(output, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(summary).rstrip() + "\n")
    print(f"{len(pairs)} file pairs compared, {totals[7]} differences reported, {len(stale)} Not in the pilot lines, "
          f"{len(pending)} Pending loading lines; written to {os.path.relpath(output)}")
    return 1 if totals[7] or stale or internal_calls or any(unported.values()) else 0


# The C# projects the port mirrors, each under cpp/ with the same name. cpp/Gaia.Core.HostSpecs may not exist yet.
PROJECTS = ("Gaia.Core", "Gaia.Core.Tests", "Gaia.Core.HostSpecs")

# C# files with no C++ twin on purpose, each with its reason, as (project, file): what "Not in C++" in cpp/PORTING.md
# leaves out whole. Listed in the output under "Not in C++"; any other file with no twin is "Not yet ported" and
# fails the run.
NOT_IN_CPP_FILES = {
    ("Gaia.Core", "Brains/FaultPolicy"):
        "the enum Brain.FaultPolicy and GaiaLoader.FaultPolicy read, which are not in C++ since the port throws no "
        "exception to catch (\"FaultPolicy, Fault, Contain and the catch in Brain.Update\" under \"The reasoner, the "
        "brain and the actor\" in \"Calls made\"; the // Not in C++: lines in Brain.h and GaiaLoader.h)",
    ("Gaia.Core.Tests", "Helpers/ThrowingAction"):
        "an action that throws, used only by BrainSpec.BuildThrowingBrain for the four fault tests, which are skipped "
        "and // Not in C++: since the port throws none (\"RecordAction\" under \"Actions and options\" in \"Calls "
        "made\")",
}


def find_pairs():
    pairs = []
    for project in PROJECTS:
        root = os.path.join(CPP_ROOT, project)
        for folder, _, files in os.walk(root):
            stems = sorted({os.path.splitext(f)[0] for f in files if f.endswith((".h", ".cpp"))})
            for stem in stems:
                relative = os.path.relpath(os.path.join(folder, stem), root)
                cs_path = os.path.join(REPO_ROOT, project, relative + ".cs")
                if not os.path.exists(cs_path):
                    continue
                cpp_paths = [os.path.join(folder, stem + ext) for ext in (".h", ".inl", ".cpp")
                             if os.path.exists(os.path.join(folder, stem + ext))]
                pairs.append((project + "/" + relative.replace(os.sep, "/"), cs_path, cpp_paths))
    pairs.sort()
    return pairs


def not_yet_ported():
    """Each C# file of the three projects with no C++ twin (no .h or .cpp at the same path under cpp/), by project.
    A project whose cpp/ folder does not exist yet lists every file."""
    found = {}
    for project in PROJECTS:
        cs_root = os.path.join(REPO_ROOT, project)
        cpp_root = os.path.join(CPP_ROOT, project)
        for folder, folders, files in os.walk(cs_root):
            folders[:] = sorted(f for f in folders if f not in ("bin", "obj"))
            for name in sorted(files):
                if not name.endswith(".cs"):
                    continue
                relative = os.path.relpath(os.path.join(folder, name[:-len(".cs")]), cs_root)
                if not any(os.path.exists(os.path.join(cpp_root, relative + ext)) for ext in (".h", ".cpp")):
                    found.setdefault(project, []).append(relative.replace(os.sep, "/"))
    return found


# ----------------------------------------------------------------------------------------------------------------
# Comments listed in PORTING_COMMENTS.md

def read_listed_comments(path):
    """Maps each file named in the table to the phrases quoted in its rows."""
    listed = {}
    for line in source_text.read(path).splitlines():
        if not line.startswith("| ") or line.startswith("| ---") or line.startswith("| File"):
            continue
        cells = [cell.strip() for cell in line.strip().strip("|").split("|")]
        if len(cells) < 4:
            continue
        files = expand_files(cells[0])
        row = comparable(" ".join(cells[1:]).replace("...", " ").replace("…", " "))
        for name in files:
            listed.setdefault(name, []).append(row)
    return listed


def expand_files(cell):
    """Turns "Tests Brains/BrainSpec, Entities/EntitySpec" into the keys compare() uses. "Tests " names files of the
    spec program, "HostSpecs " files of the host spec program, and a bare name a library file."""
    prefix = "Gaia.Core/"
    if cell.startswith("Tests "):
        prefix = "Gaia.Core.Tests/"
        cell = cell[len("Tests "):]
    elif cell.startswith("HostSpecs "):
        prefix = "Gaia.Core.HostSpecs/"
        cell = cell[len("HostSpecs "):]
    names = [part.strip() for part in cell.split(",")]
    folder = ""
    keys = []
    for name in names:
        if "/" in name:
            folder = name.rsplit("/", 1)[0] + "/"
            keys.append(prefix + name)
        else:
            keys.append(prefix + folder + name)
    return keys


def comparable(text):
    """Comment text reduced for matching: crefs to their names, quotes and markup gone, lower case."""
    text = re.sub(r"<see(?:also)?\s+(?:cref|langword)=\"([^\"]*)\"\s*/>", lambda m: cref_name(m.group(1)), text)
    text = re.sub(r"<paramref\s+name=\"([^\"]*)\"\s*/>", r"\1", text)
    text = re.sub(r"<exception\s+cref=\"[^\"]*\">", "<exception>", text)
    text = re.sub(r"</?(summary|remarks|returns|value|para|c|code|seealso|exception|param[^>]*|typeparam[^>]*)>", " ",
                  text)
    text = text.replace("`", "").replace("\"", "").replace("'", "")
    text = re.sub(r"\b(?:Get|Set)([A-Z]\w*)", r"\1", text)
    text = text.replace("::", ".")
    return source_text.normalize_space(text).lower()


def without_port_notes(text):
    """A C++ doc comment with its Port: notes taken out, and whether it held any."""
    stripped = re.sub(r"<(remarks|para)>\s*Port:.*?</\1>", " ", text, flags=re.DOTALL)
    stripped = re.sub(r"(?m)^\s*Port:.*$", " ", stripped)
    return stripped, stripped != text


def cref_name(name):
    parts = name.replace("::", ".").split(".")
    return ".".join(strip_accessor(p) for p in parts)


def strip_accessor(name):
    name = re.sub(r"\(.*\)$", "", name)
    match = re.match(r"^(Get|Set)([A-Z]\w*)$", name)
    return match.group(2) if match else name


# ----------------------------------------------------------------------------------------------------------------
# Markers

def marker_notes(text, comments, path):
    """Each marker note in a C++ file, as (marker, note, line): a // line beginning with one of MARKERS, with the
    lines of the same comment block after it that begin with no marker."""
    notes = []
    for block in comment_blocks(text, comments, path):
        if block.kind != "//":
            continue
        line = source_text.line_of(text, block.start)
        current = None
        for offset, body in enumerate(block.text.split("\n")):
            stripped = body.strip()
            marker = next((m for m in MARKERS if stripped.startswith(m)), None)
            if marker:
                current = [marker, stripped, line + offset]
                notes.append(current)
            elif current is not None and stripped:
                current[1] += " " + stripped
    return [tuple(note) for note in notes]


def omitted_member(rest):
    """The member a "Not in C++:", "Pending loading:" or "Skipped:" note names, as (name, parameters or None), or
    None when the note does not begin with one member name followed by a comma or the final period: "Init.",
    "Equals(object), C++ has ...", "RecordAction(List<string> log), which ..."."""
    match = re.match(r"\s*(~?[A-Za-z_]\w*)(?:\s*\(([^()]*)\))?\s*(?:,|\.\s*$|\.\s)", rest)
    if not match:
        return None
    return match.group(1), match.group(2)


# ----------------------------------------------------------------------------------------------------------------
# Members

class Member:
    def __init__(self, name, start, end, origin):
        self.name = name
        self.start = start
        self.end = end
        self.origin = origin
        self.port_only = False
        self.parameters = ""


def csharp_members(text, blank):
    members = []
    for type_match in TYPE_KEYWORD.finditer(blank):
        open_brace, stop = type_body_start(blank, type_match.end())
        if open_brace is None:
            continue
        name_match = IDENTIFIER.search(blank, type_match.end())
        if is_nested(blank, type_match.start(), members):
            continue
        close = source_text.matching_brace(blank, open_brace)
        members.append(Member(name_match.group(0), type_match.start(), close, "type"))
        members.extend(scan_body(text, blank, open_brace, close, type_match.group(1) == "enum", "cs"))
    members.sort(key=lambda m: m.start)
    return members


def is_nested(blank, position, members):
    return any(m.origin == "type" and m.start < position < m.end for m in members)


def type_body_start(blank, position):
    """The brace that opens a type's body, or None when a ; comes first (a forward declaration)."""
    depth = 0
    for k in range(position, len(blank)):
        ch = blank[k]
        if ch in "(<[":
            depth += 1
        elif ch in ")>]":
            depth -= 1
        elif ch == "{" and depth <= 0:
            return k, None
        elif ch in ";=" and depth <= 0:
            return None, k
    return None, None


def scan_body(text, blank, open_brace, close, is_enum, language):
    """The members declared directly in a type body, nested types scanned as their own entries."""
    members = []
    if is_enum:
        start = open_brace + 1
        for piece in re.finditer(r"[^,]+", blank[open_brace + 1:close - 1]):
            name = IDENTIFIER.search(piece.group(0))
            if name:
                members.append(Member(name.group(0), start + piece.start(), start + piece.end(), "enum"))
        return members

    i = open_brace + 1
    end = close - 1
    while i < end:
        lead_start = i
        while i < end and blank[i].isspace():
            i += 1
        if i >= end:
            break
        segment_start = i
        depth = 0
        k = i
        while k < end:
            ch = blank[k]
            if ch in "([":
                depth += 1
            elif ch in ")]":
                depth -= 1
            elif depth == 0:
                if ch == "{" or ch == ";":
                    break
                if ch == "=" and blank[k + 1:k + 2] != "=" and blank[k - 1:k] not in ("=", "!", "<", ">", "+", "-", "*",
                                                                                     "/", "%", "&", "|", "^") \
                        and not blank[segment_start:k].rstrip().endswith("operator"):
                    break
            k += 1
        header = blank[segment_start:k]
        header_clean = strip_header(header, language)

        if k >= end:
            break
        ch = blank[k]
        if ch == "{":
            type_keyword = TYPE_KEYWORD.search(header_clean)
            body_end = source_text.matching_brace(blank, k)
            if type_keyword and "(" not in header_clean:
                name = IDENTIFIER.search(header_clean, type_keyword.end())
                members.append(Member(name.group(0) if name else "?", lead_start, body_end, "type"))
                members.extend(scan_body(text, blank, k, body_end, type_keyword.group(1) == "enum", language))
            elif header_clean:
                members.append(with_parameters(Member(member_name(header_clean), lead_start, body_end, "member"),
                                               header_clean))
            i = skip_after_body(blank, body_end, end)
            continue
        if ch == "=":
            stop = find_statement_end(blank, k, end)
            if header_clean:
                members.append(with_parameters(Member(member_name(header_clean), lead_start, stop, "member"),
                                               header_clean))
            i = stop
            continue
        # A semicolon.
        if header_clean:
            members.append(with_parameters(Member(member_name(header_clean), lead_start, k + 1, "member"), header_clean))
        i = k + 1
    return members


def strip_header(header, language):
    header = source_text.normalize_space(header)
    # Attributes at the front of a C# declaration.
    while language == "cs" and header.startswith("["):
        depth = 0
        for k, ch in enumerate(header):
            if ch == "[":
                depth += 1
            elif ch == "]":
                depth -= 1
                if depth == 0:
                    header = header[k + 1:].strip()
                    break
        else:
            break
    if language == "cpp":
        header = re.sub(r"^(?:(?:public|private|protected)\s*:\s*)+", "", header).strip()
        if re.match(r"^(using|static_assert|typedef)\b", header):
            return ""
        header = re.sub(r"^friend\s+", "", header)
        if re.match(r"^template\s*<", header):
            depth = 0
            for k, ch in enumerate(header):
                if ch == "<":
                    depth += 1
                elif ch == ">":
                    depth -= 1
                    if depth == 0:
                        header = header[k + 1:].strip()
                        break
    return header


def member_name(header):
    static_constructor = re.match(r"^static\s+(\w+)\s*\(", header)
    if static_constructor:
        return "static " + static_constructor.group(1)
    operator = re.search(r"\boperator\s*([^\w\s(]+|\w+)\s*\(", header)
    if operator:
        return "operator" + operator.group(1).strip()
    if re.search(r"\bthis\s*\[", header):
        return "this[]"
    paren = parameter_paren(header)
    before = header[:paren] if paren >= 0 else header
    # A generic method's type parameters (Build<TEnum>) are not its name.
    previous = None
    while previous != before:
        previous = before
        before = re.sub(r"<[^<>]*>\s*$", "", before)
    names = IDENTIFIER.findall(before)
    return names[-1] if names else "?"


# Words that may follow a parameter list's closing parenthesis. Any other identifier there means the parentheses
# were a C# tuple type, as in "(BrainMonitor, BrainMonitor) RunFleetOnce()".
PARAMETER_LIST_FOLLOWERS = {"where", "const", "override", "final", "noexcept", "volatile", "requires", "mutable",
                            "throw", "base", "this"}


def parameter_paren(header):
    """Where a declaration's parameter list opens, or -1 for a field. Two forms are read past, so that the member's
    name is the identifier before its own parameter list: parentheses inside angle brackets, which belong to a type
    argument (C++ std::function<std::unique_ptr<TBase>()>, C# List<(SpecificationNode element, ...)>), and a C# tuple
    type, whose closing parenthesis is followed by an identifier ("static (BrainMonitor, BrainMonitor) RunFleetOnce()",
    "readonly (Vector3 OnTheBoundary, Vector3 Outward)[] BoxWaysOut")."""
    operator = re.search(r"\boperator\s*(?:\(\)|[^\w\s(]+|\w+)\s*\(", header)
    if operator:
        return operator.end() - 1
    depth = 0
    k = 0
    while k < len(header):
        ch = header[k]
        if ch == "<":
            depth += 1
        elif ch == ">" and depth > 0 and header[k - 1:k] != "-":
            depth -= 1
        elif ch == "(" and depth == 0:
            close = source_text.matching_paren(header, k)
            follower = re.match(r"[\s?\[\],]*([A-Za-z_]\w*)", header[close:])
            if follower and follower.group(1) not in PARAMETER_LIST_FOLLOWERS:
                k = close
                continue
            return k
        k += 1
    return -1


def with_parameters(member, header):
    paren = parameter_paren(header)
    if paren >= 0:
        close = source_text.matching_paren(header, paren)
        member.parameters = header[paren + 1:close - 1].strip()
    return member


def parameter_types(parameters):
    """The types of a parameter list, so "List<string> log" and "List<string>" read the same."""
    types = []
    for parameter in filter(None, (p.strip() for p in parameters.split(","))):
        parameter = parameter.split("=")[0].strip()
        words = parameter.split()
        if len(words) > 1 and re.fullmatch(r"\w+", words[-1]):
            words = words[:-1]
        types.append(" ".join(words).replace("?", "").replace(" ", ""))
    return tuple(types)


def find_statement_end(blank, position, end):
    depth = 0
    for k in range(position, end):
        ch = blank[k]
        if ch in "({[":
            depth += 1
        elif ch in ")}]":
            depth -= 1
        elif ch == ";" and depth == 0:
            return k + 1
    return end


def skip_after_body(blank, position, end):
    k = position
    while k < end and blank[k].isspace():
        k += 1
    if k < end and blank[k] == ";":
        return k + 1
    if k < end and blank[k] == "=" and blank[k + 1:k + 2] != ">":
        return find_statement_end(blank, k, end)
    return position


def cpp_header_members(text, blank, comments):
    members = []
    for type_match in re.finditer(r"\b(class|struct|enum\s+class|enum)\s+(\w+)", blank):
        open_brace, _ = type_body_start(blank, type_match.end())
        if open_brace is None:
            continue
        if any(m.origin == "type" and m.start < type_match.start() < m.end for m in members):
            continue
        close = source_text.matching_brace(blank, open_brace)
        members.append(Member(type_match.group(2), type_match.start(), close, "type"))
        members.extend(scan_body(text, blank, open_brace, close, type_match.group(1).startswith("enum"), "cpp"))

    # Free functions at namespace scope, which stand in for a static class of extension methods. A statement inside a
    # function body, such as a call in a template's definition in an .inl file, is not a declaration.
    covered = [(m.start, m.end) for m in members if m.origin == "type"]
    covered.extend((start, end) for name, start, end, _ in cpp_definitions(text, blank) if not name.startswith("test:"))
    for match in re.finditer(r"^[ \t]*(?!return\b)[\w:<>,&*\s]+?\b(\w+)\s*\([^;{}]*\)\s*(?:const\s*)?;", blank,
                             re.MULTILINE):
        if any(start <= match.start() < stop for start, stop in covered):
            continue
        if re.match(r"\s*(using|typedef|namespace|class|struct)\b", match.group(0)):
            continue
        members.append(Member(match.group(1), match.start(), match.end(), "member"))

    # Variables at namespace scope, which stand in for a spec fixture's static readonly fields
    # (ValueParsingSpecHelpers' PaceChoices). Only a variable can be declared inline, so no local is taken.
    for match in re.finditer(r"^[ \t]*inline\s+(?:const|constexpr)\b[^;(){}=]*?\b(\w+)\s*(?:=|\{)", blank, re.MULTILINE):
        if any(start <= match.start() < stop for start, stop in covered):
            continue
        members.append(Member(match.group(1), match.start(), match.end(), "member"))

    members.sort(key=lambda m: m.start)
    mark_port_only(text, comments, members)
    # Nested duplicates from the type scan of nested types inside a type already scanned.
    unique = []
    seen = set()
    for member in members:
        key = (member.start, member.name)
        if key not in seen:
            seen.add(key)
            unique.append(member)
    return unique


def mark_port_only(text, comments, members):
    for start, end, kind, body in comments:
        stripped = body.strip()
        if stripped.startswith(("Port only", "Backing field")):
            stop = port_only_end(text, start, end)
            for member in members:
                # A comment inside a type's body marks the members it stands before, not the type. A nested type's
                # start can lie before an access label ("public:") and the comment under it, so its body is taken to
                # open at the first brace after its type keyword.
                if member.origin == "type" and type_body_open(text, member) <= start < member.end:
                    continue
                if start <= member.end and member.start < stop and first_code(text, member, end) < stop:
                    member.port_only = True


def type_body_open(text, member):
    """Where a type member's body opens: the first brace after its type keyword."""
    keyword = TYPE_KEYWORD.search(text, first_code(text, member, member.start), member.end)
    brace = text.find("{", keyword.end() if keyword else member.start, member.end)
    return brace if brace >= 0 else member.start


def port_only_end(text, start, end):
    """Where a "Port only" or "Backing field" comment's reach ends: the next blank line, or the end of the enclosing
    scope when the comment says "from here to the end of"."""
    comment = text[start:end]
    following = text[end:end + 200]
    if "from here to the end of" in comment or "from here to the end of" in following.split("\n\n")[0]:
        depth = 0
        for k in range(end, len(text)):
            if text[k] == "{":
                depth += 1
            elif text[k] == "}":
                depth -= 1
                if depth < 0:
                    return k
        return len(text)
    blank_line = re.compile(r"\n[ \t]*\n").search(text, end)
    return blank_line.start() if blank_line else len(text)


def first_code(text, member, after):
    """Where a member's own declaration starts, past the comments and white space before it."""
    position = max(member.start, after)
    pattern = re.compile(r"(?:\s+|//[^\n]*)*")
    return pattern.match(text, position).end()


def normalize_member(name, renames):
    name = renames.get(name, name)
    return strip_accessor(name.replace(" ", ""))


# ----------------------------------------------------------------------------------------------------------------
# Comments

class Block:
    def __init__(self, kind, start, end, text, source):
        self.kind = kind
        self.start = start
        self.end = end
        self.text = text
        self.source = source
        self.has_port_note = False
        self.trailing = False
        self.key = ""
        self.refresh()

    def refresh(self):
        text = self.text
        self.marker_tail = ""
        if self.kind == "///" and self.source != "cs":
            text, self.has_port_note = without_port_notes(text)
        elif self.kind == "//" and self.source != "cs":
            # A marker line ends the comment it follows: compare the lines above it.
            lines = text.split("\n")
            for index, line in enumerate(lines):
                if line.strip().startswith(MARKERS):
                    text = "\n".join(lines[:index])
                    self.marker_tail = "\n".join(lines[index:])
                    break
        self.key = comparable(text)


def comment_blocks(text, comments, source):
    blocks = []
    for start, end, kind, body in comments:
        if kind == "/*":
            blocks.append(Block("//", start, end, body, source))
            continue
        line_start = text.rfind("\n", 0, start) + 1
        starts_line = text[line_start:start].strip() == ""
        if blocks and blocks[-1].kind == kind and starts_line and text[blocks[-1].end:start].count("\n") == 1 \
                and text[blocks[-1].end:start].strip() == "" and not blocks[-1].trailing:
            blocks[-1].text += "\n" + body
            blocks[-1].end = end
            blocks[-1].refresh()
            continue
        block = Block(kind, start, end, body, source)
        block.trailing = not starts_line
        blocks.append(block)
    return blocks


def is_marker(block):
    return block.kind == "//" and block.marker_tail != "" and not block.key


# Words a statement spells differently in C# and C++, read as one for a comment's anchor, and words that carry no
# meaning there (types, qualifiers, the library's namespaces).
STATEMENT_WORDS = {"foreach": "for", "null": "nullptr", "var": "", "auto": "", "const": "", "std": "", "new": "",
                   "unique_ptr": "", "make_unique": "", "move": "", "get": "", "this": "", "static_cast": "",
                   "float": "", "double": "", "int": "", "bool": "", "void": "", "string": "", "string_view": "",
                   "uint32_t": "", "int32_t": "", "uint64_t": "", "size_t": "", "uint": "", "ulong": "", "f": "",
                   "Gaia": "", "Core": "", "Porting": "", "in": "", "out": "", "ref": "", "is": ""}


# Lines a comment's anchor reads past, with the rule that allows each:
# - "Assert.Multiple(() =>" and a lone "{": Assert.Multiple becomes consecutive checks (cpp/PORTING.md, "The specs");
# - a C++ local declared with no value ("float ammo;"), which the port writes before the statement that fills it
#   through an out argument ("Out parameters in specs" under "Calls made"): the anchor is that line and the next.
ANCHOR_SKIPPED = re.compile(r"^\s*(?:Assert\.Multiple\(\(\)\s*=>\s*\{?|\{)\s*$")
DECLARED_FOR_OUT = re.compile(r"^\s*(?!(?:return|delete|throw|goto|else|case|co_return)\b)[\w:<>]+(?:\s*[*&])?\s+\w+\s*;\s*$")


def anchor_lines(blank, block):
    """The code lines a comment's anchor is read from: the code to its left when it ends a line of code, otherwise
    the next code line, read past the lines ANCHOR_SKIPPED and DECLARED_FOR_OUT name."""
    if block.trailing:
        line_start = blank.rfind("\n", 0, block.start) + 1
        return [blank[line_start:block.start]]
    lines = []
    position = block.end
    while position < len(blank):
        next_line = blank.find("\n", position + 1)
        next_line = len(blank) if next_line < 0 else next_line
        code = blank[position:next_line]
        position = next_line
        if not code.strip() or ANCHOR_SKIPPED.match(code):
            continue
        lines.append(code)
        if not DECLARED_FOR_OUT.match(code):
            break
    return lines


def anchor_words(blank, block):
    """The identifiers of the code a comment stands before, or beside when it ends a line of code."""
    lines = anchor_lines(blank, block)
    if lines and lines[0].strip().startswith("}"):
        return {"<end of block>"}
    words = set()
    for word in re.findall(r"[A-Za-z_]\w*", " ".join(lines)):
        word = STATEMENT_WORDS.get(word, word)
        word = re.sub(r"^(?:Get|Set)(?=[A-Z])", "", word)
        if word:
            words.add(word.lower())
    return words


def among_test_case_rows(cs_blank, cs_block, cpp_words):
    """True when a C# comment stands among a test's [TestCase] attributes (before one, or between the last one and the
    method), and its C++ twin stands at the test's rows, which the port writes as a local array named rows and a loop
    over it ("[TestCase] rows" under "Specs" in cpp/PORTING.md "Calls made"). The attributes become that array, so a
    comment among them moves with them."""
    lines = anchor_lines(cs_blank, cs_block)
    if not lines:
        return False
    first = lines[0].strip()
    before = cs_blank[:cs_block.start].rstrip()
    # After the last attribute of a run: the text before ends with "]", and a [TestCase stands since the last ; { or }.
    after_attributes = before.endswith("]") and \
        before.rfind("[TestCase") > max(before.rfind(";"), before.rfind("{"), before.rfind("}"))
    among = first.startswith("[TestCase") or (re.match(r"(?:public\s+)?void\s+\w+", first) and after_attributes)
    return bool(among) and "rows" in cpp_words


def anchor_text(blank, block):
    """The code line a comment's anchor is read from, for the report."""
    return " ".join(source_text.normalize_space(line) for line in anchor_lines(blank, block))


def ordered_extension(cs_block, cpp_block, phrases):
    """True when a C++ comment standing at a C# comment's place holds all of its words in order and adds only a Port:
    note or words listed for the file in PORTING_COMMENTS.md."""
    cs_words = cs_block.key.split()
    cpp_words = cpp_block.key.split()
    if not cs_words or len(cpp_words) <= len(cs_words):
        return False
    matcher = difflib.SequenceMatcher(None, cs_words, cpp_words, autojunk=False)
    if sum(size for _, _, size in matcher.get_matching_blocks()) != len(cs_words):
        return False
    added = []
    for tag, a1, a2, b1, b2 in matcher.get_opcodes():
        if tag == "insert":
            added.append(" ".join(cpp_words[b1:b2]))
        elif tag != "equal":
            return False
    # The Port: notes of a C++ doc comment are already out of its key. Each added piece is a Port: note, or a phrase of four or more words quoted in the file's rows, so a word slipped
    # into a comment ("not") is never taken for a listed sentence.
    return all(piece.startswith("port:") or (len(piece.split()) >= 4 and
                                             listed_phrase(Block("//", 0, 0, piece, "listed"), phrases))
               for piece in added)


def spec_order(cs_text, cs_members, blocks):
    """Spec files only: the C# comments in the order the C++ fixture writes them, with each fixture's helpers (the
    members below its first test that are not tests) read as if they stood just above that first test."""
    tests = [m for m in cs_members if m.origin == "member" and is_test(cs_text, m)]
    fixtures = [m for m in cs_members if m.origin == "type" and any(m.start < t.start < m.end for t in tests)]
    helpers = []
    for fixture in fixtures:
        first = min(t.start for t in tests if fixture.start < t.start < fixture.end)
        for member in cs_members:
            if member is fixture or not (first < member.start and member.end <= fixture.end):
                continue
            if member.origin == "member" and is_test(cs_text, member):
                continue
            helpers.append((member.start, member.end, first))

    def position(block):
        for start, end, first in helpers:
            if start <= block.start < end:
                return (first, 0, block.start)
        return (block.start, 1, 0)

    return sorted(blocks, key=position)


def is_test(cs_text, member):
    head = cs_text[member.start:member.end]
    paren = head.find("(")
    return bool(re.search(r"\[\s*(?:Test|TestCase)\b", head[:paren if paren >= 0 else len(head)]))


# ----------------------------------------------------------------------------------------------------------------
# Local names

# C# words that can stand where a declaration's type or name would, and are never a local's name.
CS_KEYWORDS = set("""abstract as base bool break byte case catch char checked class const continue decimal default
delegate do double else enum event explicit extern false finally fixed float for foreach goto if implicit in int
interface internal is lock long namespace new null object operator out override params private protected public
readonly ref return sbyte sealed short sizeof stackalloc static string struct switch this throw true try typeof uint
ulong unchecked unsafe ushort using virtual void volatile while var get set nameof when and or not init required
record with global yield await async scoped let""".split())

# Names the C++ may leave out or spell otherwise, each with its reason. A key is a name alone, for a rule that holds
# in every file, or (file, member, name) for one place.
ALLOWED_LOCALS = {
    "_": "the C# discard (`out _`, `_ =`), which C++ cannot write; the port names a local the code never reads, as "
         "\"Out parameters in specs\" under \"Calls made\" says",
    ("Gaia.Core.Tests/Integration/AllocationSpec", "MeasureEntryWalks", "entry"):
        "the foreach's loop variable, which the C# never reads; a walk over a store is a MoveNext loop on its "
        "enumerator, named walk (\"DataStoreEntryEnumerator\" under \"Calls made\")",
    ("Gaia.Core.Tests/Reasoners/DualUtilityReasonerSpec", "BuildReasoner", "neutralTuning"):
        "the one tuning the C# shares between both options; an option owns its considerations, so the C++ makes one in "
        "each (\"DualUtilityReasonerSpec\" under \"Calls made\")",
    ("Gaia.Core/Factories/SlotDescription", "SlotDescription", "inline"):
        "a C++ keyword, so the parameter of both inline constructors is inline_, with a Port: line (\"Parameters named "
        "min and max\" under \"Layout and form\" in \"Calls made\")",
    ("Gaia.Core/Factories/DescriptionBuilder", "Slot", "inline"):
        "a C++ keyword, so the parameter is inline_, as in SlotDescription above",
    ("Gaia.Core.Tests/Specifications/XmlSpecificationReaderSpec", "ReportsAMalformedDocumentAndYieldsNoTree", "thrown"):
        "the exception XDocument.Parse throws, which the C# holds to check its line and message; the port has no "
        "XDocument, so the test checks Gaia's words only, with a Port: note (\"The report\" under \"Specifications "
        "and XML\" in \"Calls made\")",
    ("Gaia.Core.Tests/Specifications/XmlSpecificationReaderSpec",
     "ReportsADocumentWithNoRootElementUsingTheParsersMessageAndNoLine", "thrown"):
        "the exception XDocument.Parse throws, as in ReportsAMalformedDocumentAndYieldsNoTree above",
}

# Spec fixture members the C++ fixture does not have, each with its reason, keyed (file, member).
ALLOWED_FIXTURE_MEMBERS = {
    ("Gaia.Core.Tests/Services/Log/LogSinkSpec", "Write"):
        "a member of the C# trace listener; the C++ captures std::clog with a stream buffer instead (\"TraceLogSink\" "
        "under \"Strings\" and \"LogSinkSpec's capture\" under \"After the fresh read\" in \"Calls made\")",
    ("Gaia.Core.Tests/Services/Log/LogSinkSpec", "WriteLine"):
        "a member of the C# trace listener, as Write above",
}

CS_DECLARATION = re.compile(
    r"(?:^|(?<=[;{}(]))\s*(?:(?:const|ref|readonly|scoped|using|await)\s+)*"
    r"(?P<type>[A-Za-z_][\w.]*(?:\s*<[^;{}()=]*?>)?(?:\s*\[[\s,]*\])*\??)\s+(?P<name>[A-Za-z_]\w*)\s*(?==[^=>]|;|,|\bin\b)")
CS_OUT = re.compile(r"\bout\s+(?:var\s+|[\w.]+(?:<[^;{}()]*?>)?(?:\[\])?\??\s+)?(?P<name>[A-Za-z_]\w*)\b(?!\s*[.(\[])")
CS_PATTERN = re.compile(
    r"\b(?:is|case)\s+(?:not\s+)?(?P<type>[A-Za-z_][\w.]*(?:<[^;{}()]*?>)?|\{[^{}]*\})\s+(?P<name>[A-Za-z_]\w*)\b")
CS_LAMBDA_ONE = re.compile(r"(?:^|(?<=[(,=]))\s*(?P<name>[A-Za-z_]\w*)\s*=>")
CS_LAMBDA_LIST = re.compile(r"\((?P<names>[\w\s,]*)\)\s*=>")
CS_DECONSTRUCTION = re.compile(r"\bvar\s*\((?P<names>[\w\s,]+)\)")


def split_top_level(text, separator=",", keep_empty=False):
    """Splits at separators outside (), <>, [] and {}. The > of -> closes nothing. Empty pieces are dropped unless
    keep_empty is set, for masked text where a string argument is blank."""
    pieces = []
    depth = 0
    current = []
    for k, ch in enumerate(text):
        if ch in "(<[{":
            depth += 1
        elif ch in ")]}" or (ch == ">" and text[k - 1:k] != "-"):
            depth -= 1
        if ch == separator and depth == 0:
            pieces.append("".join(current))
            current = []
        else:
            current.append(ch)
    pieces.append("".join(current))
    return [piece.strip() for piece in pieces if keep_empty or piece.strip()]


def csharp_parameter_names(parameters):
    names = []
    for parameter in split_top_level(parameters):
        parameter = re.sub(r"\[[^\]]*\]", " ", parameter).split("=")[0].strip()
        match = re.search(r"([A-Za-z_]\w*)\s*$", parameter)
        if match and len(parameter.split()) > 1 and match.group(1) not in CS_KEYWORDS:
            names.append(match.group(1))
    return names


def csharp_local_names(body):
    """The locals a C# body declares, in order: declarations, out variables, pattern variables, deconstructions
    and lambda parameters. body is masked text, so no comment or string can hold a name."""
    found = []
    for match in CS_DECLARATION.finditer(body):
        if in_tuple_type(body, match.start("type")):
            continue
        if match.group("type").split(".")[0] not in CS_KEYWORDS or match.group("type") in ("var", "string", "bool",
                                                                                           "int", "float", "double",
                                                                                           "uint", "ulong", "long",
                                                                                           "object", "char", "byte"):
            found.append((match.start("name"), match.group("name")))
    for pattern in (CS_OUT, CS_PATTERN, CS_LAMBDA_ONE):
        for match in pattern.finditer(body):
            found.append((match.start("name"), match.group("name")))
    for pattern in (CS_LAMBDA_LIST, CS_DECONSTRUCTION):
        for match in pattern.finditer(body):
            for piece in split_top_level(match.group("names")):
                words = piece.split()
                if words:
                    found.append((match.start("names"), words[-1]))
    names = []
    for _, name in sorted(found):
        if name not in CS_KEYWORDS and name not in names:
            names.append(name)
    return names


def in_tuple_type(body, position):
    """True when a position stands inside the parentheses of a C# tuple type, such as the element names of
    "List<(SpecificationNode element, ComponentDescription description)> elements": the parentheses open inside angle
    brackets, or their closing parenthesis is followed by an identifier, "[]" or "?". A tuple element's name is not a
    local."""
    depth = 0
    for k in range(position - 1, -1, -1):
        ch = body[k]
        if ch in ")]}":
            depth += 1
        elif ch in "([{":
            if depth == 0:
                if ch != "(":
                    return False
                before = body[:k].rstrip()
                close = source_text.matching_paren(body, k)
                after = body[close:]
                follower = re.match(r"\s*(?:\[\s*\]|\?)?\s*([A-Za-z_]\w*)", after)
                return before.endswith(("<", ",")) and bool(re.match(r"\s*[^;{}]*>", after)) or \
                    bool(follower) and follower.group(1) not in PARAMETER_LIST_FOLLOWERS | {"in"}
            depth -= 1
    return False


CPP_NOT_FUNCTIONS = {"if", "for", "while", "switch", "catch", "return", "sizeof", "alignof", "decltype", "static_assert",
                     "noexcept", "requires", "TEST_SUITE", "TEST_CASE", "TEST_CASE_FIXTURE", "SUBCASE", "defined"}
CPP_FUNCTION = re.compile(r"(?<![\w.>])(?P<name>~?[A-Za-z_]\w*(?:\s*::\s*~?[A-Za-z_]\w*)*|operator\s*[^\w\s(]+)\s*\(")
CPP_TEST_HEAD = re.compile(r"\bTEST_CASE(?:_FIXTURE)?\s*\(\s*(?:[\w:]+\s*,\s*)?\"([^\"]+)\"")


def cpp_definitions(text, blank):
    """Every function body in a C++ file, as (name, start, end, parameters), and every doctest test as ("test:" + its
    name, start, end, ""). Bodies inside a body found already (lambdas, local classes) belong to it."""
    found = []
    taken_until = -1
    for match in CPP_FUNCTION.finditer(blank):
        if match.start() < taken_until:
            continue
        name = re.sub(r"\s+", "", match.group("name"))
        last = name.split("::")[-1]
        if last in CPP_NOT_FUNCTIONS:
            continue
        open_paren = match.end() - 1
        after = source_text.matching_paren(blank, open_paren)
        body = cpp_body_start(blank, after)
        if body is None:
            continue
        end = source_text.matching_brace(blank, body)
        found.append((last, match.start(), end, blank[open_paren + 1:after - 1]))
        taken_until = end
    for match in CPP_TEST_HEAD.finditer(text):
        if blank[match.start()] == " ":
            continue
        open_paren = text.find("(", match.start())
        after = source_text.matching_paren(blank, open_paren)
        body = blank.find("{", after)
        if body >= 0:
            found.append(("test:" + match.group(1), match.start(), source_text.matching_brace(blank, body), ""))
    return found


CPP_QUALIFIER = re.compile(r"(?:(?:const|override|final|noexcept|volatile|mutable)\b|&&|&)")


def cpp_body_start(blank, position):
    """Where a function body opens after its parameter list, past qualifiers and an initializer list, or None when
    the declaration ends without a body."""
    k = position
    length = len(blank)
    while True:
        while k < length and blank[k].isspace():
            k += 1
        word = CPP_QUALIFIER.match(blank, k)
        if word and word.end() > k:
            k = word.end()
            continue
        break
    if blank.startswith("->", k):
        while k < length and blank[k] not in "{;=":
            k += 1
    if k < length and blank[k] == ":" and not blank.startswith("::", k):
        k += 1
        while k < length:
            while k < length and blank[k].isspace():
                k += 1
            name = re.compile(r"[\w:<>,\s]*?(?=[({])").match(blank, k)
            if not name:
                return None
            k = name.end()
            k = (source_text.matching_paren(blank, k) if blank[k] == "(" else source_text.matching_brace(blank, k))
            while k < length and blank[k].isspace():
                k += 1
            if k < length and blank[k] == ",":
                k += 1
                continue
            break
    return k if k < length and blank[k] == "{" else None


def cpp_names_by_member(cpp_sources, renames):
    """For each member name (Get and Set removed, renames applied), its C++ declarations and bodies, each as
    (parameter count, has a body, identifiers); and the names of every C++ data member, for private fields."""
    pieces = {}
    fields = set()
    for path, text, blank, comments in cpp_sources:
        for member in cpp_header_members(text, blank, comments):
            if member.origin == "member":
                key = normalize_member(member.name, renames)
                pieces.setdefault(key, []).append((len(split_top_level(member.parameters)), False,
                                                   set(re.findall(r"[A-Za-z_]\w*", blank[member.start:member.end]))))
                fields.add(member.name)
        for name, start, end, parameters in cpp_definitions(text, blank):
            key = name if name.startswith("test:") else normalize_member(name, renames)
            pieces.setdefault(key, []).append((len(split_top_level(parameters)), True,
                                               set(re.findall(r"[A-Za-z_]\w*", blank[start:end]))))
    return pieces, fields


def twin_identifiers(pieces, cs_parameter_count):
    """The identifiers of a C# member's C++ twin. A method's twin is the C++ overload with as many parameters, read
    from its body where it has one (so a parameter renamed in the definition is found though the header declares the
    C# name), or from its declaration where it has none (an abstract member). A property's twin is every getter and
    setter of its name."""
    if cs_parameter_count is not None:
        same = [p for p in pieces if p[0] == cs_parameter_count]
        if same:
            pieces = [p for p in same if p[1]] or same
    names = set()
    for _, _, identifiers in pieces:
        names |= identifiers
    return names


def csharp_member_names(cs_text, cs_blank, member):
    """A C# member's parameters and locals."""
    head_end = member.end
    body = cs_blank.find("{", member.start, member.end)
    arrow = cs_blank.find("=>", member.start, member.end)
    if arrow >= 0 and (body < 0 or arrow < body):
        body = arrow
    head_end = body if body >= 0 else member.end
    names = [("parameter", name) for name in csharp_parameter_names(member.parameters)]
    if body >= 0:
        names.extend(("local", name) for name in csharp_local_names(cs_blank[body:member.end]))
    return names


def is_private_field(cs_blank, member):
    """A field declared private, or with no access word, which C# reads as private."""
    head = source_text.normalize_space(re.sub(r"\[[^\]]*\]", " ", cs_blank[member.start:member.end]))
    if "(" in head.split("=")[0] or "{" in head.split("=")[0] or "=>" in head:
        return False
    words = head.split("=")[0].split()
    if any(w in ("public", "internal", "protected", "event", "const") for w in words):
        return False
    return True


def missing_fixture_members(key, cs_text, cs_blank, cs_members, cpp_sources, renames, left_out):
    """Spec files only: each member of a C# fixture that is not a test and not a private field (those two are checked
    elsewhere) with no C++ member of its name, and each nested type with no C++ type of its name, as (member, line).
    Members of a missing type are not listed apart."""
    identifiers, _ = cpp_names_by_member(cpp_sources, renames)
    cpp_types = set()
    for path, text, blank, comments in cpp_sources:
        cpp_types.update(m.group(2) for m in re.finditer(r"\b(class|struct)\s+(\w+)", blank))
    tests = [m for m in cs_members if m.origin == "member" and is_test(cs_text, m)]
    fixtures = [m for m in cs_members if m.origin == "type" and any(m.start < t.start < m.end for t in tests)]
    missing = []
    for member in cs_members:
        if member in fixtures or member.name in left_out or member in tests:
            continue
        if not any(f.start < member.start < f.end for f in fixtures):
            continue
        if any(t.start <= member.start < t.end for t in missing if t.origin == "type"):
            continue
        if any(t.origin == "type" and t.name in left_out and t.start <= member.start < t.end for t in cs_members):
            continue
        if (key, member.name) in ALLOWED_FIXTURE_MEMBERS:
            continue
        if member.origin == "type":
            if member.name not in cpp_types:
                missing.append(member)
            continue
        if member.parameters == "" and is_private_field(cs_blank, member):
            continue
        if normalize_member(member.name, {}) not in identifiers:
            missing.append(member)
    return [(m, source_text.line_of(cs_text, m.start + len(cs_blank[m.start:m.end]) - len(cs_blank[m.start:m.end].lstrip())))
            for m in missing]


def check_local_names(key, cs_text, cs_blank, cs_members, cpp_sources, renames, left_out, is_spec, missing_members):
    """Reports each parameter, local and (in spec files) private field of a ported C# member that its C++ twin does
    not hold under the same name. A member reported missing is not read. Returns (names checked, report lines)."""
    identifiers, fields = cpp_names_by_member(cpp_sources, renames)
    checked = 0
    reported = []
    types = [m for m in cs_members if m.origin == "type"]
    for member in cs_members:
        if member.origin != "member" or member.name in left_out or member in missing_members:
            continue
        if any(t.name in left_out and t.start <= member.start < t.end for t in types):
            continue
        line = source_text.line_of(cs_text, member.start + len(cs_blank[member.start:member.end]) -
                                   len(cs_blank[member.start:member.end].lstrip()))
        is_method = "(" in cs_blank[member.start:member.end].split("{")[0].split("=>")[0]
        if is_spec and is_test(cs_text, member):
            twin = identifiers.get("test:" + member.name)
        else:
            twin = identifiers.get(normalize_member(member.name, {}))
        if twin is not None:
            twin = twin_identifiers(twin, len(split_top_level(member.parameters)) if is_method else None)
        if any(m.origin == "type" and m.start <= member.start < m.end for m in missing_members):
            continue
        if twin is None:
            if is_spec and is_private_field(cs_blank, member) and "(" not in member.name:
                checked += 1
                if member.name not in fields and not allowed_local(key, member.name, member.name):
                    reported.append(f"private field `{member.name}` (line {line}) is not a C++ field of that name")
            continue
        for kind, name in csharp_member_names(cs_text, cs_blank, member):
            checked += 1
            if name in twin or allowed_local(key, member.name, name):
                continue
            reported.append(f"{kind} `{name}` of `{member.name}` (line {line}) is not in its C++ twin")
    return checked, reported


def allowed_local(key, member, name):
    return name in ALLOWED_LOCALS or (key, member, name) in ALLOWED_LOCALS


# ----------------------------------------------------------------------------------------------------------------
# Host specs calling internal members

INTERNAL = "Internal to the library."
# The mark of a C# protected internal member: internal to the library, and reachable as protected from a game's class
# that derives from the member's class. It stands where "Internal to the library." would.
PROTECTED_INTERNAL = "Internal to the library, and protected to a game's derived class."
# White space, comments (already blank) and access labels before a member's declaration.
DECLARATION_LEAD = re.compile(r"(?:\s+|(?:public|private|protected)\s*:(?!:))*")
# Words before a member's name that are not part of the type it returns.
SPECIFIERS = re.compile(r"\b(?:virtual|static|inline|explicit|constexpr|consteval|friend|extern|mutable)\b|\[\[[^\]]*\]\]")


class Declaration:
    """A member a class declares: its class, its name, the fewest and most arguments it takes, how it is internal
    ("internal", "protected internal", or "" when it is not), whether the host spec program declares it, and the type
    it returns."""

    def __init__(self, owner, name, fewest, most, internal, host, returns):
        self.owner = owner
        self.name = name
        self.fewest = fewest
        self.most = most
        self.internal = internal
        self.host = host
        self.returns = returns


def declarations_under(root, host):
    """Every member declared under root, and each class's bases: the library's headers, or every file of the host
    spec program, whose sources declare the specs' own classes."""
    declarations = []
    bases = {}
    extensions = (".h", ".inl", ".cpp") if host else (".h", ".inl")
    for folder, _, files in os.walk(root):
        for name in sorted(files):
            if not name.endswith(extensions):
                continue
            text = source_text.read(os.path.join(folder, name))
            code, blank, comments = source_text.mask(text, "cpp")
            members = cpp_header_members(text, blank, comments)
            types = [m for m in members if m.origin == "type"]
            for match in re.finditer(r"\b(?:class|struct)\s+(\w+)\s*(?:final\s*)?:\s*([^{;]+)\{", blank):
                bases[match.group(1)] = re.findall(r"(?:public|protected|private)?\s*(?:[\w]+::)*(\w+)\s*(?:,|$)",
                                                   match.group(2).strip())
            markers = [(end, body.strip()) for start, end, kind, body in comments
                       if kind == "//" and body.strip() in (INTERNAL, PROTECTED_INTERNAL)]

            def mark(item):
                declaration = DECLARATION_LEAD.match(blank, item.start).end()
                found = [kind for marker, kind in markers
                         if marker <= declaration and only_comments_between(text, marker, declaration)]
                if not found:
                    return ""
                return "protected internal" if found[-1] == PROTECTED_INTERNAL else "internal"

            # A class under the marker (an internal class in C#) makes every member of it internal.
            internal_types = [(t, mark(t)) for t in types if mark(t)]
            for member in members:
                if member.origin != "member":
                    continue
                if re.search(r"=\s*delete\s*;", blank[member.start:member.end]):
                    continue
                owner = max((t for t in types if t.start < member.start < t.end), key=lambda t: t.start, default=None)
                internal = mark(member) or next((kind for t, kind in internal_types if t.start < member.start < t.end),
                                                "")
                parameters = split_top_level(member.parameters)
                defaults = len([p for p in parameters if "=" in p])
                head = source_text.normalize_space(blank[DECLARATION_LEAD.match(blank, member.start).end():member.end])
                paren = parameter_paren(head)
                before = head[:paren] if paren >= 0 else head
                at = before.rfind(member.name)
                returns = source_text.normalize_space(SPECIFIERS.sub(" ", before[:at])) if at >= 0 else ""
                declarations.append(Declaration(owner.name if owner else "", member.name, len(parameters) - defaults,
                                                len(parameters), internal, host, returns))
    return declarations, bases


def library_declarations():
    """Every member declared in the library's headers, and each class's bases."""
    return declarations_under(os.path.join(CPP_ROOT, "Gaia.Core"), False)


def only_comments_between(text, start, end):
    """True when nothing but comments and white space stands between two positions: the marker belongs to the next
    declaration only."""
    return all(not line.strip() or line.strip().startswith("//") for line in text[start:end].split("\n"))


def count_arguments(code, blank, open_index, close):
    """How many arguments an argument list holds. A string is blank in masked text, so the list is read from the code
    to tell ("Patrol") from ()."""
    if not code[open_index + 1:close - 1].strip():
        return 0
    return len(split_top_level(blank[open_index + 1:close - 1], keep_empty=True))


def host_internal_calls():
    """Each call in the host specs to a member declared under an "Internal to the library." line, as a report line.

    A call is a name followed by an argument list: x.Name(...), x->Name(...), Owner::Name(...), Name(...), and for a
    constructor std::make_unique<Name>(...), Name(...), Name{...} and a local declared as Name value(...), Name value{...}
    or Name value;. The candidates are the library's and the host spec program's own declarations of that name that
    take as many arguments. The class the call reaches is then read, where it can be:

    - x.Name(...) and x->Name(...): the class of the expression x, read from the host file. A local or field declared
      as Name, Name&, Name*, std::unique_ptr<Name> or auto with std::make_unique<Name> gives its class, and a chain of
      calls and indexes after it (brain->GetRootReasoner()->GetOptions()[0]) is followed through the type each member
      returns, a list's index giving its item and a smart pointer its object;
    - Owner::Name(...): the class Owner;
    - Name(...) with nothing before it: the class whose body, or whose member's definition (Owner::Method(...) { }),
      holds the call, since C++ looks a bare name up in that class and its bases first.

    The member is looked up in that class and then in its bases, the host's classes included, and the first class
    that declares it decides: a member the host spec program declares, or one not under the internal line, is not
    reported. A member under "Internal to the library, and protected to a game's derived class." (a C# protected
    internal member) is not reported when reached by a bare name from inside a host class that derives from its class,
    which is the protected access C# gives a game; reached through an object, it is reported as an internal one is.
    Where the class cannot be read, the call is reported when every candidate is internal, and listed for a reader to
    check when only some are."""
    host_root = os.path.join(CPP_ROOT, "Gaia.Core.HostSpecs")
    if not os.path.isdir(host_root):
        return []
    library, library_bases = library_declarations()
    hosted, host_bases = declarations_under(host_root, True)
    bases = dict(library_bases)
    bases.update(host_bases)
    by_name = {}
    for declaration in library + hosted:
        by_name.setdefault(declaration.name, []).append(declaration)
    internal_names = {d.name for d in library if d.internal}
    reports = []
    for folder, _, files in os.walk(host_root):
        for file_name in sorted(files):
            if not file_name.endswith((".h", ".cpp", ".inl")):
                continue
            path = os.path.join(folder, file_name)
            text = source_text.read(path)
            code, blank, _ = source_text.mask(text, "cpp")
            relative = os.path.relpath(path, CPP_ROOT).replace(os.sep, "/")
            classes = enclosing_classes(text, blank)
            for match in re.finditer(r"(?P<access>\.|->|::)?\s*\b(?P<name>[A-Za-z_]\w*)\s*"
                                     r"(?:<[^<>;(){}]*>\s*)?(?P<open>[({])", blank):
                name = match.group("name")
                target = name
                if name == "make_unique":
                    template = re.match(r"make_unique\s*<\s*(?:[\w]+::)*(\w+)", blank[match.start("name"):])
                    target = template.group(1) if template else name
                if target not in internal_names:
                    continue
                close = (source_text.matching_paren(blank, match.start("open")) if match.group("open") == "("
                         else source_text.matching_brace(blank, match.start("open")))
                arguments = count_arguments(code, blank, match.start("open"), close)
                access = match.group("access") if target == name else None
                context = call_context(blank, match.start(), access, classes, by_name, bases)
                verdict = internal_verdict(target, arguments, by_name, bases, context)
                if verdict:
                    line = source_text.line_of(text, match.start("name"))
                    reports.append(f"- {relative} line {line}: {verdict}: "
                                   f"`{source_text.normalize_space(code[match.start('name'):close])}`")
            # A qualified name, Class::Name, read without a call: an internal constant or static.
            for match in re.finditer(r"\b(\w+)\s*::\s*(\w+)\b(?!\s*[({<])", blank):
                owner, name = match.group(1), match.group(2)
                if any(d.owner == owner and d.internal and not d.host for d in by_name.get(name, [])):
                    reports.append(f"- {relative} line {source_text.line_of(text, match.start())}: reads `{owner}::{name}`, "
                                   f"internal")
            # A local of a class whose default constructor is internal: "Name value;".
            for match in re.finditer(r"(?<![\w:.>])(\w+)\s+\w+\s*;", blank):
                if match.group(1) in internal_names:
                    verdict = internal_verdict(match.group(1), 0, by_name, bases, ("object", match.group(1)))
                    if verdict:
                        reports.append(f"- {relative} line {source_text.line_of(text, match.start())}: {verdict}: "
                                       f"`{source_text.normalize_space(code[match.start():match.end()])}`")
    return sorted(reports, key=lambda r: (r.split(" line ")[0], int(r.split(" line ")[1].split(":")[0])))


def enclosing_classes(text, blank):
    """The classes a host file's code stands in, as (start, end, class): each class body, and each member function
    defined outside its class (Owner::Method(...) { })."""
    found = []
    for match in re.finditer(r"\b(?:class|struct)\s+(\w+)\b[^;{()]*\{", blank):
        open_brace = match.end() - 1
        found.append((open_brace, source_text.matching_brace(blank, open_brace), match.group(1)))
    for match in re.finditer(r"(?<![\w:])(\w+)\s*::\s*~?\w+\s*\(", blank):
        open_paren = match.end() - 1
        body = cpp_body_start(blank, source_text.matching_paren(blank, open_paren))
        if body is not None:
            found.append((body, source_text.matching_brace(blank, body), match.group(1)))
    return found


def call_context(blank, position, access, classes, by_name, bases):
    """How a call at position reaches its member: ("bare", class) for a bare name inside a class, ("object", class)
    through an object or a qualifier whose class is read, or None when the class cannot be read."""
    if access == "::":
        qualifier = re.search(r"(\w+)\s*::\s*$", blank[:position + 2])
        return ("object", qualifier.group(1)) if qualifier else None
    if access in (".", "->"):
        receiver = receiver_expression(blank, position)
        if receiver == "this":
            inside = [c for c in classes if c[0] < position < c[1]]
            return ("bare", max(inside)[2]) if inside else None
        owner = expression_class(receiver, blank, position, by_name, bases)
        return ("object", owner) if owner else None
    inside = [c for c in classes if c[0] < position < c[1]]
    return ("bare", max(inside)[2]) if inside else None


def receiver_expression(blank, position):
    """The expression before a . or -> at position, read back over names, calls, indexes, . and ->, and a leading *."""
    k = position
    while k > 0 and blank[k - 1] in " \t\n":
        k -= 1
    end = k
    while k > 0:
        ch = blank[k - 1]
        if ch in ")]":
            depth = 0
            while k > 0:
                k -= 1
                if blank[k] in ")]":
                    depth += 1
                elif blank[k] in "([":
                    depth -= 1
                    if depth == 0:
                        break
            continue
        if ch.isalnum() or ch == "_":
            k -= 1
            continue
        if ch == "." or (ch == ">" and blank[k - 2:k] == "->"):
            k -= 1 if ch == "." else 2
            continue
        break
    return source_text.normalize_space(blank[k:end])


def expression_class(expression, blank, position, by_name, bases):
    """The class an expression's value is, read from the host file and the declarations, or None. The expression's
    first name is a local or field of the host file, declared last before position, or a class whose constructor it
    calls (DescriptionBuilder(...).Add(...)); each call after it gives the type its member returns, and an index gives a
    list's item."""
    expression = re.sub(r"^\*", "", expression.strip())
    first = re.match(r"(\w+)", expression)
    if not first:
        return None
    rest = expression[first.end():]
    constructed = re.match(r"\s*\(", rest)
    if constructed and any(d.owner == first.group(1) and d.name == first.group(1)
                           for d in by_name.get(first.group(1), [])):
        current = first.group(1)
        rest = rest[source_text.matching_paren(rest, constructed.end() - 1):]
    else:
        current = declared_type(first.group(1), blank, position)
    while current and rest:
        call = re.match(r"\s*(?:\.|->)\s*(\w+)\s*\(", rest)
        index = re.match(r"\s*\[", rest)
        if call:
            returned = None
            for owner in class_and_bases(class_of(current), bases):
                here = [d for d in by_name.get(call.group(1), []) if d.owner == owner and d.returns]
                if here:
                    returned = here[0].returns
                    break
            current = returned
            rest = rest[source_text.matching_paren(rest, call.end() - 1):]
        elif index:
            item = re.search(r"\bvector\s*<(.*)>", current)
            current = item.group(1) if item else None
            close = rest.find("]")
            rest = rest[close + 1:]
        else:
            return None
    return class_of(current) if current else None


def declared_type(name, blank, position):
    """The type a host file declares a local or field as, the declaration nearest before position first, or None."""
    for pattern in (rf"((?:const\s+)?(?:std::(?:unique_ptr|shared_ptr|optional)\s*<\s*)?(?:\w+::)*\w+\s*>?)\s*[&*]?\s*"
                    rf"\b{name}\b\s*[;=({{]",
                    rf"auto\s*[&*]?\s*\b{name}\b\s*=\s*(?:std::)?make_unique\s*<\s*((?:\w+::)*\w+)"):
        matches = [m for m in re.finditer(pattern, blank)
                   if class_of(m.group(1)) not in ("auto", "return", "const", None)]
        before = [m for m in matches if m.start() < position]
        if before or matches:
            return (before or matches)[-1].group(1)
    return None


def class_of(type_text):
    """The class a type names: const, references, pointers, smart pointers and namespaces taken off."""
    if not type_text:
        return None
    text = re.sub(r"\b(?:const|volatile)\b|[&*]", " ", type_text)
    smart = re.search(r"\b(?:unique_ptr|shared_ptr|optional)\s*<(.*)>", text)
    if smart:
        text = smart.group(1)
    names = re.findall(r"\w+", text)
    return names[-1] if names else None


def internal_verdict(name, arguments, by_name, bases, context):
    """Why a call is reported, or "" when it reaches a member that is not internal, or one the host's own class
    declares."""
    fitting = [d for d in by_name.get(name, []) if d.fewest <= arguments <= d.most] or by_name.get(name, [])
    if not any(d.internal for d in fitting):
        return ""
    if context:
        how, start = context
        for owner in class_and_bases(start, bases):
            here = [d for d in fitting if d.owner == owner]
            if not here:
                continue
            if any(d.host for d in here) or not all(d.internal for d in here):
                return ""
            if how == "bare" and owner != start and all(d.internal == "protected internal" for d in here):
                return ""
            return f"calls `{owner}::{name}`, {here[0].internal}"
    owners = sorted({d.owner for d in fitting if d.internal})
    if all(d.internal for d in fitting):
        return f"calls `{name}`, internal in {', '.join(owners)}"
    return (f"may call `{name}`, internal in {', '.join(owners)} and not internal in "
            f"{', '.join(sorted({d.owner for d in fitting if not d.internal}))}; check the receiver by hand")


def class_and_bases(name, bases):
    order = [name]
    for current in order:
        for base in bases.get(current, []):
            if base not in order:
                order.append(base)
    return order


# ----------------------------------------------------------------------------------------------------------------
# One pair

def compare(key, cs_path, cpp_paths, listed, renames):
    cs_text = source_text.read(cs_path)
    cs_code, cs_blank, cs_comments = source_text.mask(cs_text, "cs")
    cs_members = csharp_members(cs_text, cs_blank)
    cs_blocks = comment_blocks(cs_text, cs_comments, "cs")

    cpp_sources = []
    for path in cpp_paths:
        text = source_text.read(path)
        code, blank, comments = source_text.mask(text, "cpp")
        cpp_sources.append((path, text, blank, comments))

    left_out = set()
    signatures = set()
    pending = []
    stale = []
    unreadable = []
    for path, text, blank, comments in cpp_sources:
        bodies = [(start, end) for name, start, end, _ in cpp_definitions(text, blank) if not name.startswith("test:")]
        for marker, note, line in marker_notes(text, comments, path):
            position = len("\n".join(text.split("\n")[:line - 1]))
            if marker in OMISSION_MARKERS and any(start < position < end for start, end in bodies):
                # A statement left out inside a body names no member.
                if marker == "Pending loading:":
                    pending.append((os.path.basename(path), line, note[len(marker):].strip()))
                continue
            if marker in OMISSION_MARKERS:
                member = omitted_member(note[len(marker):])
                if member is None:
                    unreadable.append(f"marker not read, {os.path.basename(path)} line {line}: the member must stand "
                                      f"first, alone, before a comma or the final period: {quote(note)}")
                    continue
                name, parameters = member
                if parameters is not None:
                    signatures.add((name, parameter_types(parameters)))
                left_out.add(name)
                if marker == "Pending loading:":
                    pending.append((os.path.basename(path), line, name + ("(" + parameters + ")" if parameters else "")))
            elif marker == "Not in the pilot:":
                stale.append((os.path.basename(path), line, note))
            elif marker in ("Port:", "Port only"):
                # A Port: note that names a C# member it stands in for: the static class of free functions, or the
                # static constructor folded into a definition.
                if "the static class of" in note:
                    left_out.add(os.path.basename(key))
                if "the static constructor" in note:
                    left_out.add("static " + os.path.basename(key))
                if "the implicit operator from" in note:
                    left_out.add("operator" + os.path.basename(key))

    is_spec = key.endswith("Spec")
    reported = []
    result = {"cs_members": 0, "matched_members": 0, "allowed_members": 0}

    # Members.
    cpp_members = []
    if not is_spec:
        for path, text, blank, comments in cpp_sources:
            if path.endswith((".h", ".inl")) or not any(p.endswith(".h") for p, _, _, _ in cpp_sources):
                cpp_members.extend(cpp_header_members(text, blank, comments))
    cpp_kept = [m for m in cpp_members if not m.port_only and not m.name.startswith("~")]
    cpp_known = {normalize_member(m.name, renames) for m in cpp_kept}
    # A name the C++ still declares is not left out, even where a Not in the pilot note mentions it in passing.
    left_out = {name for name in left_out if normalize_member(name, {}) not in cpp_known}
    for member in cs_members:
        if (member.name, parameter_types(member.parameters)) in signatures:
            member.name = member.name + "(" + member.parameters + ")"
            left_out.add(member.name)
    excluded_ranges = [(m.start, m.end) for m in cs_members if m.name in left_out]
    missing_members = []
    if not is_spec:
        cs_kept = [m for m in cs_members if m.name not in left_out]
        cs_names = [normalize_member(m.name, {}) for m in cs_kept]
        # An overloaded name is reported with its parameters, so the report says which overload.
        cs_shown = [n + ("(" + m.parameters + ")" if cs_names.count(n) > 1 else "") for n, m in zip(cs_names, cs_kept)]
        cpp_entries = collapse([(normalize_member(m.name, renames), m) for m in cpp_kept])
        cpp_names = [name for name, _ in cpp_entries]
        result["cs_members"] = len(cs_names) + len([m for m in cs_members if m.name in left_out])
        result["allowed_members"] = len([m for m in cs_members if m.name in left_out])
        opcodes = settle_overloads(ordered_opcodes(cs_names, cpp_names), cs_kept, cs_names, cpp_entries)
        matched = 0
        for tag, a1, a2, b1, b2 in opcodes:
            if tag == "equal":
                matched += a2 - a1
                continue
            if a2 > a1:
                reported.append("member only in C# (or out of order): " + ", ".join(f"`{n}`" for n in cs_shown[a1:a2]))
                missing_members.extend(cs_kept[a1:a2])
            if b2 > b1:
                reported.append("member only in C++ (or out of order): " + ", ".join(f"`{n}`" for n in cpp_names[b1:b2]))
        result["matched_members"] = matched
    else:
        for member, line in missing_fixture_members(key, cs_text, cs_blank, cs_members, cpp_sources, renames, left_out):
            kind = "fixture type" if member.origin == "type" else "fixture member"
            reported.append(f"{kind} `{member.name}` (line {line}) has no C++ {kind.split()[1]} of that name")
            missing_members.append(member)

    # Comments.
    def excluded(block):
        return any(start <= block.start < end for start, end in excluded_ranges)

    excluded_count = len([b for b in cs_blocks if excluded(b)])
    def with_missing_member(block):
        return any(m.start <= block.start < m.end for m in missing_members)

    ordered_cs = spec_order(cs_text, cs_members, cs_blocks) if is_spec else cs_blocks
    # The comments of a member reported missing are reported with it, and take no part in the ordered match.
    cs_doc = [b for b in ordered_cs if b.kind == "///" and not excluded(b) and not with_missing_member(b)]
    cs_line = [b for b in ordered_cs if b.kind != "///" and not excluded(b) and not with_missing_member(b)]
    cpp_doc = []
    cpp_line = []
    cpp_texts = {}
    for path, text, blank, comments in cpp_sources:
        cpp_texts[path] = (text, blank)
        port_only = [(start, port_only_end(text, start, end)) for start, end, kind, body in comments
                     if body.strip().startswith("Port only") and "from here to the end of" in body + text[end:end + 200]]
        for block in comment_blocks(text, comments, path):
            if any(start <= block.start < stop for start, stop in port_only):
                continue
            if block.kind == "///":
                cpp_doc.append(block)
            elif not is_marker(block):
                cpp_line.append(block)

    phrases = listed.get(key, [])
    cs_doc_keys = [b.key for b in cs_blocks if b.kind == "///"]
    cs_summary_keys = [comparable(m.group(0)) for b in cs_blocks if b.kind == "///"
                       for m in [re.search(r"<summary>.*?</summary>", b.text, re.DOTALL)] if m]
    matched_blocks = 0
    allowed_blocks = excluded_count

    for cs_list, cpp_list, label in ((cs_doc, cpp_doc, "doc comment"), (cs_line, cpp_line, "comment")):
        remaining = list(cs_list)
        unmatched_cpp = []
        pairs = []
        sources = []
        for block in cpp_list:
            if block.source not in sources:
                sources.append(block.source)
        for source in sources:
            these = [b for b in cpp_list if b.source == source]
            used_cs = set()
            used_cpp = set()
            for tag, a1, a2, b1, b2 in ordered_opcodes([b.key for b in remaining], [b.key for b in these]):
                if tag == "equal":
                    for offset in range(a2 - a1):
                        used_cs.add(a1 + offset)
                        used_cpp.add(b1 + offset)
                        pairs.append((remaining[a1 + offset], these[b1 + offset]))
                elif tag == "replace":
                    # A C++ comment at the C# comment's own place that only adds a Port: note or a listed sentence.
                    b = b1
                    for a in range(a1, a2):
                        for candidate in range(b, b2):
                            if ordered_extension(remaining[a], these[candidate], phrases):
                                used_cs.add(a)
                                used_cpp.add(candidate)
                                b = candidate + 1
                                break
            matched_blocks += len(used_cs)
            remaining = [blk for index, blk in enumerate(remaining) if index not in used_cs]
            unmatched_cpp.extend(blk for index, blk in enumerate(these) if index not in used_cpp)

        for block in remaining:
            if excluded(block):
                allowed_blocks += 1
            elif listed_phrase(block, phrases):
                allowed_blocks += 1
            else:
                reported.append(f"{label} only in C# (or out of order), line {source_text.line_of(cs_text, block.start)}:"
                                f" {quote(block.text)}")
        for block in (b for b in cpp_list if b.has_port_note and not phrases):
            reported.append(f"doc comment with a Port: note, {os.path.basename(block.source)}, and no row for the file in "
                            f"PORTING_COMMENTS.md: {quote(block.text)}")
        for block in unmatched_cpp:
            # A setter repeating its property's whole summary, or its whole doc comment.
            if label == "doc comment" and block.key and (block.key in cs_doc_keys or block.key in cs_summary_keys):
                continue
            if listed_phrase(block, phrases):
                continue
            cpp_text = cpp_texts[block.source][0]
            reported.append(f"{label} only in C++ (or out of order), {os.path.basename(block.source)} line "
                            f"{source_text.line_of(cpp_text, block.start)}: {quote(block.text)}")

        # A body comment that kept its order but stands before another statement.
        if label == "comment":
            for cs_block, cpp_block in pairs:
                cs_words = anchor_words(cs_blank, cs_block)
                cpp_text, cpp_blank = cpp_texts[cpp_block.source]
                cpp_words = anchor_words(cpp_blank, cpp_block)
                if is_spec and among_test_case_rows(cs_blank, cs_block, cpp_words):
                    continue
                if cs_words and cpp_words and not cs_words & cpp_words:
                    reported.append(f"comment moved: line {source_text.line_of(cs_text, cs_block.start)} stands before "
                                    f"`{anchor_text(cs_blank, cs_block)}` in C#, and "
                                    f"{os.path.basename(cpp_block.source)} line "
                                    f"{source_text.line_of(cpp_text, cpp_block.start)} before "
                                    f"`{anchor_text(cpp_blank, cpp_block)}`: {quote(cs_block.text)}")

    # Local names.
    checked, local_reports = check_local_names(key, cs_text, cs_blank, cs_members, cpp_sources, renames, left_out,
                                               is_spec, missing_members)
    reported.extend(local_reports)
    result["local_names"] = checked

    reported.extend(unreadable)
    result["pending"] = pending
    result["stale"] = stale

    result["cs_blocks"] = len(cs_blocks)
    result["matched_blocks"] = matched_blocks
    result["allowed_blocks"] = allowed_blocks
    result["reported"] = reported
    return result


def ordered_opcodes(first, second):
    """The opcodes of a longest common subsequence of two lists, in the form difflib gives them. difflib's matcher
    takes the longest run first, which can pair a constructor with the class's own name across a gap; a longest
    common subsequence pairs as many items as order allows."""
    rows, columns = len(first), len(second)
    lengths = [[0] * (columns + 1) for _ in range(rows + 1)]
    for i in range(rows - 1, -1, -1):
        for j in range(columns - 1, -1, -1):
            if first[i] == second[j]:
                lengths[i][j] = lengths[i + 1][j + 1] + 1
            else:
                lengths[i][j] = max(lengths[i + 1][j], lengths[i][j + 1])
    pairs = []
    i = j = 0
    while i < rows and j < columns:
        if first[i] == second[j]:
            pairs.append((i, j))
            i += 1
            j += 1
        elif lengths[i + 1][j] >= lengths[i][j + 1]:
            i += 1
        else:
            j += 1
    opcodes = []
    a = b = 0
    for i, j in pairs + [(rows, columns)]:
        if i > a or j > b:
            tag = "replace" if i > a and j > b else ("delete" if i > a else "insert")
            opcodes.append((tag, a, i, b, j))
        if i < rows and j < columns:
            if opcodes and opcodes[-1][0] == "equal":
                opcodes[-1] = ("equal", opcodes[-1][1], i + 1, opcodes[-1][3], j + 1)
            else:
                opcodes.append(("equal", i, i + 1, j, j + 1))
        a, b = i + 1, j + 1
    return opcodes


def listed_phrase(block, rows):
    words = block.key.split()
    if not words:
        return False
    runs = {" ".join(words[k:k + 5]) for k in range(max(1, len(words) - 4))}
    for row in rows:
        if block.key in row:
            return True
        if len(words) >= 5 and any(run in row for run in runs):
            return True
    return False


def collapse(entries):
    """Reads a C++ getter and the setter after it as the one C# property they port: drops an entry whose name repeats
    the one before it when the two were spelled differently (GetX then SetX, IsX then SetIsX). Overloads, spelled the
    same, are kept, so a C# overload the C++ leaves out is reported. Entries are (name, member)."""
    collapsed = []
    previous = None
    for name, member in entries:
        if previous and previous[0] == name and previous[1].name != member.name:
            previous = None
            continue
        collapsed.append((name, member))
        previous = (name, member)
    return collapsed


def settle_overloads(opcodes, cs_kept, cs_names, cpp_entries):
    """Where the C# has more overloads of a name than the C++, the ordered match pairs the C++ member with whichever
    overload comes first. Pair it instead with the overload whose parameter names it shares, which the port keeps, so
    the overload reported missing is the one that is."""
    pairs = {}
    for tag, a1, a2, b1, b2 in opcodes:
        if tag == "equal":
            for offset in range(a2 - a1):
                pairs[a1 + offset] = b1 + offset
    unmatched = [a for a in range(len(cs_names)) if a not in pairs]
    changed = False
    for a in list(pairs):
        b = pairs[a]
        cpp_parameters = set(re.findall(r"\w+", cpp_entries[b][1].parameters))
        for other in unmatched:
            if cs_names[other] != cs_names[a] or abs(other - a) > len(cs_names):
                continue
            mine = parameter_names(cs_kept[a].parameters)
            theirs = parameter_names(cs_kept[other].parameters)
            if len(theirs & cpp_parameters) > len(mine & cpp_parameters):
                del pairs[a]
                pairs[other] = b
                unmatched.remove(other)
                unmatched.append(a)
                changed = True
                break
    if not changed:
        return opcodes
    # Rebuild the opcodes from the pairs, in C# order.
    result = []
    a = b = 0
    for cs_index in sorted(pairs):
        cpp_index = pairs[cs_index]
        if cpp_index < b:
            continue
        if cs_index > a or cpp_index > b:
            result.append(("replace", a, cs_index, b, cpp_index))
        result.append(("equal", cs_index, cs_index + 1, cpp_index, cpp_index + 1))
        a, b = cs_index + 1, cpp_index + 1
    if a < len(cs_names) or b < len(cpp_entries):
        result.append(("replace", a, len(cs_names), b, len(cpp_entries)))
    return result


def parameter_names(parameters):
    return {match.group(1) for match in (re.search(r"(\w+)\s*(?:=.*)?$", p.strip()) for p in split_top_level(parameters))
            if match}


def quote(text):
    flat = source_text.normalize_space(text)
    return "\"" + (flat if len(flat) <= 160 else flat[:157] + "...") + "\""


if __name__ == "__main__":
    sys.exit(main())
