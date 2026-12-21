"""Reads C# and C++ source the way the audit scripts need it.

Both scripts must find braces, tests and members without being fooled by a brace or a number inside a comment or a
string, and must read comments in order. mask() walks a file once and hands back three things of the same length as
the file, so a position found in one is the same position in the others:

- code: the text with every comment replaced by spaces, strings kept;
- blank: the text with every comment and every string or character literal replaced by spaces;
- comments: each comment as (start, end, kind, text), where kind is "///" for a doc comment line, "//" for a line
  comment and "/*" for a block comment.

Standard library only.
"""

import re

_CSHARP = "cs"
_CPP = "cpp"


def language_of(path):
    """Answers "cs" for a C# file and "cpp" for a C++ file, from the extension."""
    return _CSHARP if str(path).endswith(".cs") else _CPP


def read(path):
    """Reads a file as UTF-8, dropping a byte order mark."""
    with open(path, encoding="utf-8-sig") as handle:
        return handle.read()


def mask(text, language):
    """Splits text into code, blank and comments as the module describes."""
    code = list(text)
    blank = list(text)
    comments = []
    length = len(text)
    i = 0

    def wipe(start, end, keep_in_code):
        for k in range(start, end):
            if text[k] != "\n":
                blank[k] = " "
                if not keep_in_code:
                    code[k] = " "

    while i < length:
        c = text[i]
        nxt = text[i + 1] if i + 1 < length else ""

        if c == "/" and nxt == "/":
            end = text.find("\n", i)
            end = length if end < 0 else end
            kind = "///" if text.startswith("///", i) and not text.startswith("////", i) else "//"
            body = text[i + len(kind):end]
            comments.append((i, end, kind, body))
            wipe(i, end, False)
            i = end
            continue

        if c == "/" and nxt == "*":
            end = text.find("*/", i + 2)
            end = length if end < 0 else end + 2
            comments.append((i, end, "/*", text[i + 2:end - 2]))
            wipe(i, end, False)
            i = end
            continue

        if language == _CSHARP and c in "$@\"":
            end = _csharp_string_end(text, i)
            if end is not None:
                wipe(i, end, True)
                i = end
                continue

        if language == _CPP and c == "R" and nxt == "\"" and (i == 0 or not (text[i - 1].isalnum() or text[i - 1] == "_")):
            match = re.compile(r'R"([^(\s]*)\(').match(text, i)
            if match:
                closing = ")" + match.group(1) + "\""
                end = text.find(closing, match.end())
                end = length if end < 0 else end + len(closing)
                wipe(i, end, True)
                i = end
                continue

        if c == "\"":
            end = _quoted_end(text, i, "\"")
            wipe(i, end, True)
            i = end
            continue

        if c == "'":
            # A C++ digit separator sits between two digits; a character literal does not.
            if language == _CPP and i > 0 and text[i - 1].isalnum():
                i += 1
                continue
            end = _quoted_end(text, i, "'")
            wipe(i, end, True)
            i = end
            continue

        i += 1

    return "".join(code), "".join(blank), comments


def _quoted_end(text, start, quote):
    i = start + 1
    while i < len(text):
        if text[i] == "\\":
            i += 2
            continue
        if text[i] == quote or text[i] == "\n":
            return i + 1
        i += 1
    return len(text)


def _csharp_string_end(text, start):
    """The end of a C# string starting at start, or None when no string starts there."""
    match = re.compile(r'(\$*@?\$*)("+)').match(text, start)
    if not match:
        return None
    prefix, quotes = match.group(1), match.group(2)
    if text[start] in "$@" and not prefix:
        return None
    if len(quotes) >= 3:
        closing = quotes
        end = text.find(closing, match.end())
        return len(text) if end < 0 else end + len(closing)
    if "@" in prefix:
        i = match.start(2) + 1
        while i < len(text):
            if text[i] == "\"":
                if i + 1 < len(text) and text[i + 1] == "\"":
                    i += 2
                    continue
                return i + 1
            i += 1
        return len(text)
    if "$" in prefix:
        # An interpolated string: braces hold code, which may hold strings of its own.
        i = match.start(2) + 1
        depth = 0
        while i < len(text):
            ch = text[i]
            if depth == 0:
                if ch == "\\":
                    i += 2
                    continue
                if ch == "{" and i + 1 < len(text) and text[i + 1] == "{":
                    i += 2
                    continue
                if ch == "{":
                    depth = 1
                elif ch == "\"" or ch == "\n":
                    return i + 1
            else:
                if ch == "\"":
                    i = _quoted_end(text, i, "\"")
                    continue
                if ch == "{":
                    depth += 1
                elif ch == "}":
                    depth -= 1
            i += 1
        return len(text)
    if text[start] == "\"":
        return _quoted_end(text, start, "\"")
    return None


def matching_brace(blank, open_index):
    """The index just past the brace that closes the one at open_index, in masked text."""
    depth = 0
    for k in range(open_index, len(blank)):
        if blank[k] == "{":
            depth += 1
        elif blank[k] == "}":
            depth -= 1
            if depth == 0:
                return k + 1
    return len(blank)


def matching_paren(blank, open_index):
    """The index just past the parenthesis that closes the one at open_index, in masked text."""
    depth = 0
    for k in range(open_index, len(blank)):
        if blank[k] == "(":
            depth += 1
        elif blank[k] == ")":
            depth -= 1
            if depth == 0:
                return k + 1
    return len(blank)


def line_of(text, index):
    """The 1-based line number of a position."""
    return text.count("\n", 0, index) + 1


def normalize_space(text):
    """Collapses every run of white space to one space and trims the ends."""
    return " ".join(text.split())
