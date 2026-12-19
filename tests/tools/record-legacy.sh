#!/bin/bash
# Record the legacy milestones in tests/data/legacy/ with a devel (PACC XML) build.
# Usage: record-legacy.sh <build-dir> <out-dir>
# For each case, writes <case>-gen3.obm.gz (seed 1, 3 generations) and
# <case>-gen5.obm.gz (restart from the gen3 milestone, 2 more generations).
# The cases must match the table in tests/CMakeLists.txt. Record with Apple clang; the
# knapsack-nsga2-gen5-libstdcxx.obm.gz variant was made by restarting the clang gen3
# milestone with a g++-16 build (see tests/check_legacy_milestone.cmake).
# Since Phase 10 (ruling 3c) the knapsack-nsga2 continuation is compared with
# knapsack-nsga2-gen5-libcxx.obm.gz and -libstdcxx.obm.gz, made by restarting the
# PACC gen3 milestone with a 4.0 Apple clang and g++-16 build (see tests/CMakeLists.txt);
# since 4.1.0 (wave 5, the two-objective NSGA-II sort), with a 4.1 build, OpenMP NONE.
set -eu
B=$(cd "$1" && pwd); O=$(mkdir -p "$2" && cd "$2" && pwd)
run() { # <example> <case> [extra args for the first run]
  # The register stored in a milestone holds the log file name and the
  # milestone prefix, so the recording and the test use the same ones.
  local ex=$1 case=$2; shift 2
  local names="-OBms.write.prefix=legacy_$case -OBlg.file.name=legacy_$case.log"
  (cd "$B/bin/$ex" &&
   "./$ex" "$@" -OBec.term.maxgen=3 -OBec.rand.seed=1 $names >/dev/null &&
   mv legacy_$case.obm.gz "$O/$case-gen3.obm.gz" &&
   "./$ex" -OBrestart="$O/$case-gen3.obm.gz" -OBec.term.maxgen=5 $names >/dev/null &&
   mv legacy_$case.obm.gz "$O/$case-gen5.obm.gz" &&
   rm -f legacy_$case.log)
}
run onemax onemax
run symbreg symbreg
# symbreg-gen5.obm.gz in tests/data/legacy/ is the 4.0 continuation of the PACC
# symbreg-gen3 (reading a GP tree no longer draws random numbers, gp-07): restart
# that file with a 4.0 build as the second command of run() does. The PACC
# continuation is kept as pacc-symbreg-gen5.obm.gz (read by test_beagle_xml.cpp).
run knapsack knapsack-nsga2 -OBconf=knapsack-nsga2.conf
run maxfctfloat maxfctfloat-cmaes -OBconf=maxfctfloat-cmaes.conf
# The maxfctfloat-cmaes continuation is no longer compared (LOAD_ONLY in
# tests/CMakeLists.txt): only its gen3 milestone is kept.
rm -f "$O/maxfctfloat-cmaes-gen5.obm.gz"
run ant ant
ls -l "$O"
