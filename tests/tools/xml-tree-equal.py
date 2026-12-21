#!/usr/bin/env python3
"""Compare two XML files (or two directories of XML files) as trees.

    xml-tree-equal.py A B          exit 0 when A and B hold equal trees
    xml-tree-equal.py [--exclude GLOB]... A B
                                   in directory mode, skip files whose relative
                                   name (without .gz) matches GLOB, e.g. ctest.txt
    xml-tree-equal.py [--rename OLD=NEW]... [--rel-tol R] [--rounded]
                      [--ignore-version] [--ignore-new-entries KEY]... A B
                                   on the first side, rename the elements named
                                   OLD, and the name attribute of
                                   <GP-Primitive name="OLD">, to NEW (a GP
                                   primitive renamed between A and B);
                                   with --rel-tol R, numbers in text and in
                                   attribute values are equal when they differ
                                   by at most R relative (see below);
                                   with --rounded, a number of A equals a
                                   number of B written with fewer digits
                                   (see below); with --ignore-version, the
                                   version attribute of the two root
                                   elements is not compared (the Open BEAGLE
                                   version that wrote the file); with
                                   --ignore-new-entries KEY, the register
                                   entry KEY of A is skipped when B does not
                                   have it (see below)
    xml-tree-equal.py --self-test  run the built-in checks

Two trees are equal when they have the same element names, the same attribute
names and values in the same order, and the same text. Text is compared with
leading and trailing whitespace stripped, and text that is only whitespace is
ignored, so reindenting a file does not matter. Comments, processing
instructions and the XML declaration (including its encoding) are ignored.
Files whose name ends in .gz are decompressed first.

Open BEAGLE writes a GP constant as an element named after its value, for example
<1/> or <0.5/>, which is not well-formed XML. A file that expat rejects is parsed
again with such names prefixed by an underscore, and the underscore is removed
after parsing, so the names compare as written.

Open BEAGLE 4.0 escapes element names that are not XML names (<_x0030_/> for
<0/>). Element names are decoded on both sides: each _xHHHH_ becomes the
character U+HHHH, so an escaped name equals the name written by earlier versions.

--rel-tol R (default 0, exact): a text or attribute value is split into tokens
separated by commas, semicolons and white space. Separators and non-numeric tokens
must be identical; two numeric tokens are equal when |a - b| <= R * max(|a|, |b|).
It is meant for floating-point state whose last digits depend on the platform's
math library (for example the CMA-ES matrices), not for whole-file comparisons.

--rounded: tokens are split as for --rel-tol; a numeric token a of A equals a
numeric token b of B when a, printed as C++ prints a double with 6, 9, 12 or 15
significant digits (printf %.Ng), gives exactly the text b. It compares a file
written with 17 digits (Open BEAGLE 4.0, so that values read back exactly) with
one written by earlier versions, which used 6 (Double, Float, arrays, float and
SA-ES vectors), 12 (fitness, statistics, data sets) or 15 (Vector, Matrix): the
values must be the same to the digits the earlier file holds.

--ignore-new-entries KEY (repeatable): in each pair of Register elements (the
n-th Register of A with the n-th Register of B, in document order), the
<Entry key="KEY"> child of A is removed before the comparison when B's Register
has no Entry with that key. A file written before a register parameter existed
then compares with a file written after: the entries both files hold are still
compared, value and order, an entry of B missing from A is still a difference,
and so is any other entry of A that B lacks (a parameter added by accident).
Open BEAGLE 4.1.0 added lg.flush.interval, which every milestone now holds.

With two directories, files with the same relative name are compared, and a
file present on one side only is reported as missing or extra. A file name is
compared without a trailing .gz, so x.obm and x.obm.gz match.

The first difference is printed with the path to it, for example
  /Beagle[1]/Evolution[1]/Pop[1]: attribute 'size': '10' != '12'
Exit status: 0 equal, 1 different (or unreadable), 2 usage error.
Python 3.8 or later (xml.etree.ElementTree keeps attribute order).
"""
import gzip
import fnmatch
import io
import os
import re
import sys
import tempfile
import xml.etree.ElementTree as ET


ESCAPE = re.compile(r"_x([0-9A-Fa-f]{4})_")


def decode_name(name):
    return ESCAPE.sub(lambda m: chr(int(m.group(1), 16)), name)


def load(path, rename=None):
    with open(path, "rb") as f:
        data = f.read()
    if path.endswith(".gz"):
        data = gzip.decompress(data)
    prefixed = False
    try:
        root = ET.parse(io.BytesIO(data)).getroot()
    except ET.ParseError:
        # Element names that start with a digit, a dot or a minus sign.
        data = re.sub(rb"(</?)(?=[0-9.\-])", rb"\1_", data)
        root = ET.parse(io.BytesIO(data)).getroot()
        prefixed = True
    for e in root.iter():
        if prefixed and re.match(r"_[0-9.\-]", e.tag):
            e.tag = e.tag[1:]
        e.tag = decode_name(e.tag)
        if rename:
            if e.tag in rename:
                e.tag = rename[e.tag]
            if e.tag == "GP-Primitive" and e.get("name") in rename:
                e.set("name", rename[e.get("name")])
    return root


def text_of(s):
    return (s or "").strip()


# --rel-tol: relative tolerance for numbers (0 = exact comparison).
REL_TOL = 0.0
# --rounded: numbers of the first side may be written with more digits.
ROUNDED = False
ROUNDED_DIGITS = (6, 9, 12, 15)
# --ignore-version: skip the version attribute of the root elements.
IGNORE_VERSION = False
# --ignore-new-entries KEY: register entries of the first side that may be absent from the second.
IGNORE_NEW_ENTRIES = set()
_TOKEN = re.compile(r"[^,;\s]+|[,;\s]+")


def _float(t):
    try:
        return float(t)
    except ValueError:
        return None


def same_value(va, vb):
    """Equal strings, or (with --rel-tol) the same tokens with numbers within REL_TOL."""
    if va == vb:
        return True
    if REL_TOL <= 0.0 and not ROUNDED:
        return False
    ta, tb = _TOKEN.findall(va), _TOKEN.findall(vb)
    if len(ta) != len(tb):
        return False
    for x, y in zip(ta, tb):
        if x == y:
            continue
        fx, fy = _float(x), _float(y)
        if fx is None or fy is None:
            return False
        if ROUNDED and any("%.*g" % (n, fx) == y for n in ROUNDED_DIGITS):
            continue
        if REL_TOL <= 0.0 or abs(fx - fy) > REL_TOL * max(abs(fx), abs(fy)):
            return False
    return True


def first_difference(a, b, path=""):
    """Return a description of the first difference between elements, or None.

    path is the path of a and b themselves, for example /Beagle[1]/Pop[2].
    """
    if a.tag != b.tag:
        return "%s: element name %r != %r" % (path, a.tag, b.tag)
    ai, bi = list(a.attrib.items()), list(b.attrib.items())
    if [k for k, _ in ai] != [k for k, _ in bi] or not all(
            same_value(va, vb) for (_, va), (_, vb) in zip(ai, bi)):
        an, bn = [k for k, _ in ai], [k for k, _ in bi]
        if an != bn:
            return "%s: attribute names %r != %r" % (path, an, bn)
        for (k, va), (_, vb) in zip(ai, bi):
            if not same_value(va, vb):
                return "%s: attribute %r: %r != %r" % (path, k, va, vb)
    if not same_value(text_of(a.text), text_of(b.text)):
        return "%s: text %r != %r" % (path, text_of(a.text), text_of(b.text))
    ca, cb = list(a), list(b)
    seen = {}
    for x, y in zip(ca, cb):
        seen[x.tag] = seen.get(x.tag, 0) + 1
        d = first_difference(x, y, "%s/%s[%d]" % (path, x.tag, seen[x.tag]))
        if d is not None:
            return d
        if not same_value(text_of(x.tail), text_of(y.tail)):
            return "%s: text after <%s>: %r != %r" % (path, x.tag, text_of(x.tail), text_of(y.tail))
    if len(ca) != len(cb):
        if len(ca) > len(cb):
            return "%s: child <%s> missing on the second side (%d != %d children)" % (
                path, ca[len(cb)].tag, len(ca), len(cb))
        return "%s: extra child <%s> on the second side (%d != %d children)" % (
            path, cb[len(ca)].tag, len(ca), len(cb))
    return None


def drop_new_entries(ra, rb, ignored):
    """Remove from each Register of ra the Entry children whose key is in ignored and absent from the matching Register of rb."""
    for ga, gb in zip(ra.iter("Register"), rb.iter("Register")):
        keys = {e.get("key") for e in gb if e.tag == "Entry"}
        for e in [e for e in ga if e.tag == "Entry" and e.get("key") in ignored and e.get("key") not in keys]:
            ga.remove(e)


def compare_files(pa, pb, rename=None):
    try:
        ra, rb = load(pa, rename), load(pb)
    except (ET.ParseError, OSError, EOFError, gzip.BadGzipFile) as e:
        return "cannot read: %s" % e
    if IGNORE_VERSION:
        ra.attrib.pop("version", None)
        rb.attrib.pop("version", None)
    if IGNORE_NEW_ENTRIES:
        drop_new_entries(ra, rb, IGNORE_NEW_ENTRIES)
    return first_difference(ra, rb, "/%s[1]" % ra.tag)


def list_files(root, exclude=()):
    out = {}
    for d, _, files in os.walk(root):
        for f in files:
            full = os.path.join(d, f)
            rel = os.path.relpath(full, root)
            key = rel[:-3] if rel.endswith(".gz") else rel
            if any(fnmatch.fnmatch(key, g) for g in exclude):
                continue
            out[key] = full
    return out


def compare(a, b, exclude=(), rename=None):
    """Return a list of difference messages (empty when equal).

    rename maps element names (and GP-Primitive name attributes) of a to those of b.
    """
    da, db = os.path.isdir(a), os.path.isdir(b)
    if da != db:
        return ["%s and %s: one is a directory, the other a file" % (a, b)]
    if not da:
        d = compare_files(a, b, rename)
        return [] if d is None else ["%s vs %s: %s" % (a, b, d)]
    fa, fb = list_files(a, exclude), list_files(b, exclude)
    msgs = []
    for k in sorted(fa.keys() - fb.keys()):
        msgs.append("%s: missing in %s" % (k, b))
    for k in sorted(fb.keys() - fa.keys()):
        msgs.append("%s: extra in %s (absent from %s)" % (k, b, a))
    for k in sorted(fa.keys() & fb.keys()):
        d = compare_files(fa[k], fb[k], rename)
        if d is not None:
            msgs.append("%s: %s" % (k, d))
    return msgs


def self_test():
    base = ('<?xml version="1.0" encoding="ISO-8859-1"?>\n<A x="1" y="2"><!-- c -->'
            '<B>hello</B><B>w</B><C/></A>')
    cases = [
        ("reindented", base.replace("><", ">\n    <"), True),
        ("other declaration, no comment",
         '<?xml version="1.0" encoding="UTF-8"?><A x="1" y="2"><B> hello </B><B>w</B><C/></A>', True),
        ("numeric element name, same", base.replace("<C/>", "<1/><0.5/>"), None),
        ("changed attribute value", base.replace('y="2"', 'y="3"'), False),
        ("reordered attributes", base.replace('x="1" y="2"', 'y="2" x="1"'), False),
        ("missing element", base.replace("<C/>", ""), False),
        ("extra element", base.replace("<C/>", "<C/><D/>"), False),
        ("changed text", base.replace(">hello<", ">help<"), False),
        ("renamed element", base.replace("<C/>", "<D/>"), False),
        ("moved element", base.replace("<B>hello</B><B>w</B>", "<B>w</B><B>hello</B>"), False),
    ]
    failed = 0
    with tempfile.TemporaryDirectory() as tmp:
        pa = os.path.join(tmp, "a.xml")
        with open(pa, "w", encoding="latin-1") as f:
            f.write(base)
        for name, text, expect in cases:
            pb = os.path.join(tmp, "b.xml.gz" if name == "reindented" else "b.xml")
            data = text.encode("latin-1")
            if pb.endswith(".gz"):
                data = gzip.compress(data)
            with open(pb, "wb") as f:
                f.write(data)
            if expect is None:
                # Numeric element names: parsed leniently, still compared.
                with open(pa, "w", encoding="latin-1") as f:
                    f.write(text)
                ok = not compare(pa, pb)
                with open(pb, "w", encoding="latin-1") as f:
                    f.write(text.replace("<0.5/>", "<0.6/>"))
                ok = ok and bool(compare(pa, pb))
                with open(pa, "w", encoding="latin-1") as f:
                    f.write(base)
                print("%s %s" % ("ok  " if ok else "FAIL", name))
                failed += not ok
                continue
            same = not compare(pa, pb)
            ok = same == expect
            print("%s %s" % ("ok  " if ok else "FAIL", name))
            failed += not ok
        # Directory mode.
        da, db = os.path.join(tmp, "da"), os.path.join(tmp, "db")
        os.makedirs(os.path.join(da, "sub"))
        os.makedirs(os.path.join(db, "sub"))
        for d in (da, db):
            with open(os.path.join(d, "sub", "f.xml"), "w") as f:
                f.write(base)
        ok = not compare(da, db)
        print("%s directories equal" % ("ok  " if ok else "FAIL"))
        failed += not ok
        with open(os.path.join(da, "only-a.xml"), "w") as f:
            f.write(base)
        with open(os.path.join(db, "only-b.xml"), "w") as f:
            f.write(base)
        with open(os.path.join(db, "sub", "f.xml"), "w") as f:
            f.write(base.replace(">w<", ">z<"))
        m = compare(da, db)
        ok = (len(m) == 3 and "missing" in m[0] and "extra" in m[1] and "text" in m[2])
        print("%s directories: missing, extra, different" % ("ok  " if ok else "FAIL"))
        if not ok:
            print(m)
        failed += not ok
        # Escaped names (Open BEAGLE 4.0) equal the names written before.
        old = '<G><NOT><0/></NOT><1/><-2.5 v="1"/><_y/></G>'
        new = '<G><NOT><_x0030_/></NOT><_x0031_/><_x002D_2.5 v="1"/><_x005F_y/></G>'
        with open(pa, "w") as f:
            f.write(old)
        with open(pb, "w") as f:
            f.write(new)
        ok = not compare(pa, pb)
        with open(pb, "w") as f:
            f.write(new.replace("_x0031_", "_x0032_"))
        ok = ok and bool(compare(pa, pb))
        print("%s escaped element names decoded" % ("ok  " if ok else "FAIL"))
        failed += not ok
        # --rename: a renamed GP primitive, element and GP-Primitive name.
        old = '<B><Set><GP-Primitive name="0" bias="1"/><GP-Primitive name="IN0"/></Set><OR><0/><1/></OR></B>'
        new = '<B><Set><GP-Primitive name="FALSE" bias="1"/><GP-Primitive name="IN0"/></Set><OR><FALSE/><TRUE/></OR></B>'
        with open(pa, "w") as f:
            f.write(old)
        with open(pb, "w") as f:
            f.write(new)
        rename = {"0": "FALSE", "1": "TRUE"}
        ok = bool(compare(pa, pb)) and not compare(pa, pb, rename=rename)
        ok = ok and bool(compare(pa, pb, rename={"0": "FALSE"}))
        with open(pb, "w") as f:
            f.write(new.replace('name="FALSE"', 'name="0"'))
        ok = ok and bool(compare(pa, pb, rename=rename))
        print("%s --rename maps element names and GP-Primitive names" % ("ok  " if ok else "FAIL"))
        failed += not ok
    # --rel-tol: numbers within the tolerance are equal, other differences are not.
    global REL_TOL
    with tempfile.TemporaryDirectory() as tmp:
        pa, pb = os.path.join(tmp, "a.xml"), os.path.join(tmp, "b.xml")
        with open(pa, "w") as f:
            f.write('<M v="0.41736239681519"><B>0.0653030504707629,-0.902209482117044;1</B></M>')
        with open(pb, "w") as f:
            f.write('<M v="0.417362396815191"><B>0.0653030504707669,-0.902209482117045;1</B></M>')
        REL_TOL = 0.0
        ok = bool(compare(pa, pb))
        REL_TOL = 1e-9
        ok = ok and not compare(pa, pb)
        with open(pb, "w") as f:
            f.write('<M v="0.417362396815191"><B>0.0653031,-0.902209482117045;1</B></M>')
        ok = ok and bool(compare(pa, pb))
        with open(pb, "w") as f:
            f.write('<M v="0.417362396815191"><B>0.0653030504707669,-0.902209482117045,1</B></M>')
        ok = ok and bool(compare(pa, pb))
        with open(pb, "w") as f:
            f.write('<M v="x"><B>0.0653030504707629,-0.902209482117044;1</B></M>')
        ok = ok and bool(compare(pa, pb))
        REL_TOL = 0.0
        print("%s --rel-tol compares numbers within the tolerance, separators and words exactly" % ("ok  " if ok else "FAIL"))
        failed += not ok
    # --rounded: 17-digit numbers equal the same values written with fewer digits.
    global ROUNDED
    with tempfile.TemporaryDirectory() as tmp:
        pa, pb = os.path.join(tmp, "a.xml"), os.path.join(tmp, "b.xml")
        with open(pa, "w") as f:
            f.write('<M v="0.10000000000000001"><B>0.82323241396212345;2.5</B><C>3.1689123456789008</C></M>')
        with open(pb, "w") as f:
            f.write('<M v="0.1"><B>0.823232413962;2.5</B><C>3.16891</C></M>')
        ok = bool(compare(pa, pb))
        ROUNDED = True
        ok = ok and not compare(pa, pb)
        with open(pb, "w") as f:
            f.write('<M v="0.1"><B>0.823232413963;2.5</B><C>3.16891</C></M>')
        ok = ok and bool(compare(pa, pb))
        with open(pb, "w") as f:
            f.write('<M v="0.1"><B>0.823232413962,2.5</B><C>3.16891</C></M>')
        ok = ok and bool(compare(pa, pb))
        # Only the first side may hold more digits.
        ok = ok and bool(compare(pb, pa))
        ROUNDED = False
        print("%s --rounded compares 17-digit numbers with the same values written with fewer digits" % ("ok  " if ok else "FAIL"))
        failed += not ok
    # --ignore-version: the root version attribute only.
    global IGNORE_VERSION
    with tempfile.TemporaryDirectory() as tmp:
        pa, pb = os.path.join(tmp, "a.xml"), os.path.join(tmp, "b.xml")
        with open(pa, "w") as f:
            f.write('<Beagle version="4.0.0-rc1"><S version="1">x</S></Beagle>')
        with open(pb, "w") as f:
            f.write('<Beagle version="4.0.0-dev"><S version="1">x</S></Beagle>')
        ok = bool(compare(pa, pb))
        IGNORE_VERSION = True
        ok = ok and not compare(pa, pb)
        with open(pb, "w") as f:
            f.write('<Beagle version="4.0.0-dev"><S version="2">x</S></Beagle>')
        ok = ok and bool(compare(pa, pb))
        IGNORE_VERSION = False
        print("%s --ignore-version skips the root version attribute only" % ("ok  " if ok else "FAIL"))
        failed += not ok
    # --ignore-new-entries: entries of the first side's registers that the second lacks.
    global IGNORE_NEW_ENTRIES
    with tempfile.TemporaryDirectory() as tmp:
        pa, pb = os.path.join(tmp, "a.xml"), os.path.join(tmp, "b.xml")
        new = ('<B><S><Register><Entry key="a">1</Entry><Entry key="lg.new">100</Entry>'
               '<Entry key="z">2</Entry></Register></S><Register><Entry key="n">3</Entry></Register></B>')
        old = ('<B><S><Register><Entry key="a">1</Entry>'
               '<Entry key="z">2</Entry></Register></S><Register><Entry key="n">3</Entry></Register></B>')
        with open(pa, "w") as f:
            f.write(new)
        with open(pb, "w") as f:
            f.write(old)
        ok = bool(compare(pa, pb))
        IGNORE_NEW_ENTRIES = {"lg.new"}
        ok = ok and not compare(pa, pb)
        # Another new key is still a difference.
        IGNORE_NEW_ENTRIES = {"lg.other"}
        ok = ok and bool(compare(pa, pb))
        IGNORE_NEW_ENTRIES = {"lg.new"}
        with open(pa, "w") as f:
            f.write(new.replace('<Entry key="z">', '<Entry key="ms.extra">7</Entry><Entry key="z">'))
        ok = ok and bool(compare(pa, pb))
        with open(pa, "w") as f:
            f.write(new)
        # An entry both sides hold is still compared.
        with open(pb, "w") as f:
            f.write(old.replace(">2<", ">5<"))
        ok = ok and bool(compare(pa, pb))
        # An entry of the second side missing from the first is a difference.
        with open(pb, "w") as f:
            f.write(new)
        with open(pa, "w") as f:
            f.write(old)
        ok = ok and bool(compare(pa, pb))
        # Only Entry children of Register elements are skipped.
        with open(pa, "w") as f:
            f.write(new.replace('<Entry key="n">3</Entry></Register>', '<Entry key="n">3</Entry></Register><Entry key="x"/>'))
        with open(pb, "w") as f:
            f.write(old)
        ok = ok and bool(compare(pa, pb))
        IGNORE_NEW_ENTRIES = set()
        print("%s --ignore-new-entries KEY skips that register entry when the second side lacks it, and only it" % ("ok  " if ok else "FAIL"))
        failed += not ok
    print("self-test: %s" % ("FAILED (%d)" % failed if failed else "passed"))
    return 1 if failed else 0


def main(argv):
    args = argv[1:]
    if args == ["--self-test"]:
        return self_test()
    exclude = []
    rename = {}
    global REL_TOL, ROUNDED, IGNORE_VERSION, IGNORE_NEW_ENTRIES
    while args and args[0] in ("--rounded", "--ignore-version") or len(args) >= 2 and args[0] in ("--exclude", "--rename", "--rel-tol", "--ignore-new-entries"):
        if args[0] == "--rounded":
            ROUNDED = True
            args = args[1:]
            continue
        if args[0] == "--ignore-version":
            IGNORE_VERSION = True
            args = args[1:]
            continue
        if args[0] == "--ignore-new-entries":
            IGNORE_NEW_ENTRIES.add(args[1])
            args = args[2:]
            continue
        if args[0] == "--exclude":
            exclude.append(args[1])
        elif args[0] == "--rel-tol":
            try:
                REL_TOL = float(args[1])
            except ValueError:
                REL_TOL = -1.0
            if not REL_TOL >= 0.0:
                sys.stderr.write("xml-tree-equal: --rel-tol expects a number >= 0\n")
                return 2
        else:
            old, sep, new = args[1].partition("=")
            if not sep or not old or not new:
                sys.stderr.write("xml-tree-equal: --rename expects OLD=NEW\n")
                return 2
            rename[old] = new
        args = args[2:]
    if len(args) != 2 or args[0] in ("-h", "--help"):
        sys.stderr.write(__doc__)
        return 2
    for p in args:
        if not os.path.exists(p):
            sys.stderr.write("xml-tree-equal: no such file or directory: %s\n" % p)
            return 2
    msgs = compare(args[0], args[1], exclude, rename or None)
    if msgs:
        # The first difference; in directory mode the first one of each file.
        print("DIFFERENT: " + msgs[0])
        for m in msgs[1:]:
            print("           " + m)
        return 1
    print("EQUAL")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
