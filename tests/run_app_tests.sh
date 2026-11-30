#!/bin/bash
# run_app_tests.sh - end-to-end tests of the complete application (menu and command-line modes)
# Run from the repository root after building ./route_optimizer:   bash tests/run_app_tests.sh
pass=0; fail=0
check() {   # name, expected exit code, actual exit code, text that must appear, output
    if [ "$2" = "$3" ] && grep -q -- "$4" <<< "$5"; then
        echo "PASS  $1"; pass=$((pass + 1))
    else
        echo "FAIL  $1 (exit $3, expected $2; looked for: $4)"; fail=$((fail + 1))
    fi
}
APP=./route_optimizer
[ -x "$APP" ] || { echo "Build $APP first (see README)."; exit 1; }

out=$($APP 2>&1);                                    check "A1 no arguments prints usage" 1 $? "Usage" "$out"
out=$($APP tests/data/no_such_file.csv 2>&1);        check "A2 missing file is reported" 1 $? "cannot open file" "$out"
out=$($APP tests/data/header_only.csv nn 2>&1);      check "A3 empty file: nothing to plan" 1 $? "No valid stops" "$out"
out=$($APP data/stops_10.csv xyz 2>&1);              check "A4 unknown algorithm name" 1 $? "unknown algorithm" "$out"
out=$($APP data/stops_10.csv nn 2>&1);               check "A5 command line: Nearest Neighbor" 0 $? "Route length:           31.150 km" "$out"
out=$($APP data/stops_10.csv ci 2>&1);               check "A6 command line: Cheapest Insertion" 0 $? "Route length:           30.365 km" "$out"
out=$($APP data/stops_10.csv compare 2>&1);          check "A7 command line: compare both" 0 $? "Cheapest Insertion is 2.5 % shorter" "$out"
out=$($APP data/stops_with_errors.csv compare 2>&1); check "A8 invalid rows skipped, still plans" 0 $? "skipped 5 invalid rows" "$out"
rm -f /tmp/dro_route.csv
out=$($APP data/stops_10.csv compare /tmp/dro_route.csv 2>&1)
lines=$(wc -l < /tmp/dro_route.csv 2>/dev/null | tr -d ' ')
check "A9 save route: header + 11 rows" 0 $? "saved to" "$out$([ "$lines" = 12 ] || echo ' WRONG LINE COUNT')"
[ "$lines" = 12 ] || { pass=$((pass - 1)); fail=$((fail + 1)); echo "      (route file has $lines lines, expected 12)"; }
out=$(printf '7\nabc\n\n2\n0\n' | $APP data/stops_10.csv 2>&1)
check "A10 menu rejects 7, text and empty input, then runs CI" 0 $? "Please enter a number from 0 to 5" "$out"
out=$(printf '4\n5\nmissing.csv\n1\n0\n' | $APP data/stops_10.csv 2>&1)
check "A11 menu: save before any run, load a missing file, keep old data" 0 $? "Keeping the previous file" "$out"
out=$(printf '3' | $APP data/stops_10.csv 2>&1)
check "A12 menu: end of input exits cleanly" 0 $? "Goodbye" "$out"

echo; echo "$pass passed, $fail failed"
[ $fail -eq 0 ]
