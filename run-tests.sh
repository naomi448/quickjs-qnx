#!/bin/sh
# run-tests.sh — run on the QNX target, in the directory containing qjs.
# Runs the official QuickJS test files plus the QNX module test (test_qnx).
pass=0
fail=0
run() {
    desc="$1"; shift
    if "$@" > /tmp/qjs-test-out.txt 2>&1; then
        echo "PASS  $desc"
        pass=$((pass+1))
    else
        echo "FAIL  $desc (exit $?)"
        sed -n '1,15p' /tmp/qjs-test-out.txt
        fail=$((fail+1))
    fi
}
cd "$(dirname "$0")"
run "test_closure"       ./qjs tests/test_closure.js
run "test_language"      ./qjs tests/test_language.js
run "test_builtin"       ./qjs --std tests/test_builtin.js
run "test_loop"          ./qjs tests/test_loop.js
run "test_bigint"        ./qjs tests/test_bigint.js
run "test_std"           ./qjs tests/test_std.js
run "test_worker"        ./qjs tests/test_worker.js
run "test_cyclic_import" ./qjs tests/test_cyclic_import.js
run "test_qnx"           ./qjs tests/test_qnx.js
echo "----------------------------------------"
echo "TOTAL: $pass passed, $fail failed"
