#!/bin/bash
# Renders everything with N processes. A picture that stops the renderer is noted and left out, and the others carry on.
cd "$(dirname "$0")"; OUT=${1:-/tmp/cl} N=${2:-3}
for i in $(seq 0 $((N-1))); do (for t in $(seq 1 900); do nice node --expose-gc build.js $OUT $i $N && break; done) > $OUT.part$i.log 2>&1 & done; wait
