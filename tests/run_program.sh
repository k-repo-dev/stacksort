#!/bin/sh
if [ "$#" -lt 5 ]; then
    echo "usage: $0 program stdin stdout stderr status [args...]" >&2
    exit 2
fi
program=$1
input=$2
want_out=$3
want_err=$4
want_status=$5
shift 5

dir=$(mktemp -d) || exit 2
trap 'rm -rf "$dir"' EXIT

printf '%b' "$input" >"$dir/in"
printf '%b' "$want_out" >"$dir/want_out"
printf '%b' "$want_err" >"$dir/want_err"
"$program" "$@" <"$dir/in" >"$dir/out" 2>"$dir/err"
status=$?

failed=0
if ! cmp -s "$dir/out" "$dir/want_out"; then
    echo "stdout differs: got '$(cat "$dir/out")', expected '$(cat "$dir/want_out")'" >&2
    failed=1
fi
if ! cmp -s "$dir/err" "$dir/want_err"; then
    echo "stderr differs: got '$(cat "$dir/err")', expected '$(cat "$dir/want_err")'" >&2
    failed=1
fi
if [ "$status" -ne "$want_status" ]; then
    echo "exit status $status, expected $want_status" >&2
    failed=1
fi
exit "$failed"
