#!/bin/bash

run_case() {
    M=$1
    N=$2
    S=$3
    E=$4
    LABEL=$5

    OUTPUT=$(./test-trans -M "$M" -N "$N" -s "$S" -E "$E" -b 5)

    MISSES=$(echo "$OUTPUT" \
        | grep "Summary for official submission" \
        | grep -o 'misses=[0-9]*' \
        | cut -d= -f2)

    printf "%-7s %-10s misses=%s\n" "${M}x${N}" "$LABEL" "$MISSES"
}

for SHAPE in \
    "32 32" \
    "64 64" \
    "67 61" \
    "48 48" \
    "57 57" \
    "96 32" \
    "32 96"
do
    set -- $SHAPE
    M=$1
    N=$2

    run_case "$M" "$N" 5 1 "direct"
    run_case "$M" "$N" 4 2 "2-way"
    run_case "$M" "$N" 3 4 "4-way"

    echo
done
