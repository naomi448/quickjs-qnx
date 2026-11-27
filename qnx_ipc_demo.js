// qnx_ipc_demo.js — demo for the QNX Global Hackathon entry.
// Run on the QNX target with the ported interpreter:  ./qjs qnx_ipc_demo.js
import * as qnx from "qnx";
import * as std from "std";

const u = qnx.uname();
std.out.printf("Running on %s %s (%s, %s)\n", u.sysname, u.release, u.machine, u.version);
std.out.printf("ClockTime(CLOCK_REALTIME) = %.3f ms\n", qnx.clockTime());

const msg = "Hello from JavaScript on QNX";
const back = qnx.channelEcho(msg);
std.out.printf("MsgSend:    %s\n", msg);
std.out.printf("MsgReceive+MsgReply (reversed by the receiving thread): %s\n", back);

if (back !== msg.split("").reverse().join(""))
    throw Error("channelEcho mismatch");
std.out.printf("QNX native message passing from JS: OK\n");
