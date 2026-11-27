// test_qnx.js — assert-based test for the "qnx" native module. Run on target.
import * as qnx from "qnx";
import { assert } from "./assert.js";

const u = qnx.uname();
assert(u.sysname, "QNX");
assert(u.machine, "x86pc");

const t1 = qnx.clockTime();
assert(typeof t1, "number");
assert(t1 > 0, true);

assert(qnx.channelEcho("abc"), "cba");
assert(qnx.channelEcho("QNX message passing"), "gnissap egassem XNQ");
assert(qnx.channelEcho(""), "");

console.log("test_qnx: all assertions passed");
