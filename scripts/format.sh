#!/usr/bin/env bash
# Format the Open BEAGLE C++ sources with clang-format and the repository's .clang-format.
#
# Usage, from anywhere in the repository:
#   scripts/format.sh            reformat the files in place
#   scripts/format.sh --check    list the files that need formatting, exit 1 if any
#   scripts/format.sh --list     print the files in scope
#
# Scope: the C++ sources tracked under src/ and tests/, except third-party code and the
# code that is not built (HPC, Master, DAGS, the Island TCP/IP transport, the -hpc examples).
# Output differs between clang-format major versions; CI pins the version below, and the
# script stops if another major is found. Set CLANG_FORMAT to choose the executable.

set -euo pipefail

REQUIRED_MAJOR=23
CLANG_FORMAT=${CLANG_FORMAT:-clang-format}

cd "$(git rev-parse --show-toplevel)"

list_files() {
	git ls-files -- 'src/*.hpp' 'src/*.cpp' 'tests/*.hpp' 'tests/*.cpp' \
		| grep -v -E '^src/Beagle/(HPC|Master)(/|\.hpp$)' \
		| grep -v -E '^src/DAGS/' \
		| grep -v -E '^src/Beagle/Island/[A-Za-z]*TCPIP' \
		| grep -v -E '^src/Beagle-Examples/[^/]*-hpc/'
}

mode=${1:-}
if [[ $mode == --list ]]; then
	list_files
	exit 0
fi

if ! command -v "$CLANG_FORMAT" > /dev/null; then
	echo "format.sh: '$CLANG_FORMAT' not found (set CLANG_FORMAT)" >&2
	exit 2
fi
major=$("$CLANG_FORMAT" --version | sed -E 's/.*version ([0-9]+).*/\1/')
if [[ $major != "$REQUIRED_MAJOR" ]]; then
	echo "format.sh: clang-format $REQUIRED_MAJOR required, found $major ($CLANG_FORMAT)" >&2
	exit 2
fi

case $mode in
	--check)
		list_files | xargs "$CLANG_FORMAT" --dry-run --Werror
		;;
	"")
		list_files | xargs "$CLANG_FORMAT" -i
		;;
	*)
		echo "usage: scripts/format.sh [--check | --list]" >&2
		exit 2
		;;
esac
