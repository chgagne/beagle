#!/usr/bin/env python3
"""Check that a change to C++ sources touches comments only.

Usage: scripts/strip-comments-compare.py <git-revision> [path ...]

For each C++ file (.hpp, .cpp, .h) that differs between <git-revision> and the
working tree (limited to the given paths, if any), removes comments and all
white space from both versions and compares what is left. Prints the files whose
code differs and exits with status 1 if there is any, 0 otherwise. New and
deleted files are reported as code changes.

String and character literals are kept as they are, so a // or /* inside a
string is not taken for a comment.
"""
import re
import subprocess
import sys

TOKEN = re.compile(
    r'//[^\n]*'                     # line comment
    r'|/\*.*?\*/'                   # block comment
    r'|"(?:\\.|[^"\\\n])*"'         # string literal
    r"|'(?:\\.|[^'\\\n])*'",        # character literal
    re.S)


def strip(text):
    """Return text without comments and without any white space."""
    def keep(match):
        token = match.group(0)
        return token if token[0] in '"\'' else ' '
    code = TOKEN.sub(keep, text)
    return re.sub(r'\s+', '', code.replace('\\\n', ' '))


def main(argv):
    if len(argv) < 2:
        print(__doc__, file=sys.stderr)
        return 2
    rev, paths = argv[1], argv[2:]
    root = subprocess.run(['git', 'rev-parse', '--show-toplevel'],
                          capture_output=True, text=True, check=True).stdout.strip()
    changed = subprocess.run(['git', 'diff', '--name-only', rev, '--'] + paths,
                             capture_output=True, text=True, check=True, cwd=root).stdout.split()
    bad = []
    for name in changed:
        if not name.endswith(('.hpp', '.cpp', '.h')):
            continue
        old = subprocess.run(['git', 'show', '%s:%s' % (rev, name)],
                             capture_output=True, cwd=root)
        try:
            new = open('%s/%s' % (root, name), encoding='utf-8', errors='surrogateescape').read()
        except FileNotFoundError:
            bad.append(name + ' (deleted)')
            continue
        if old.returncode != 0:
            bad.append(name + ' (new)')
            continue
        if strip(old.stdout.decode('utf-8', 'surrogateescape')) != strip(new):
            bad.append(name)
    for name in bad:
        print('code changed: ' + name)
    print('%d C++ files changed, %d with code changes' %
          (sum(n.endswith(('.hpp', '.cpp', '.h')) for n in changed), len(bad)))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
