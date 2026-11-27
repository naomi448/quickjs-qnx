# QuickJS for QNX 8.0 — port + native Neutrino IPC module

A port of the [QuickJS](https://bellard.org/quickjs/) JavaScript engine
(2025-04-26 release) to **QNX SDP 8.0, x86_64**, proven on the QEMU target,
plus a native `qnx` JavaScript module that exposes genuine QNX Neutrino
microkernel IPC — `ChannelCreate` / `ConnectAttach` / `MsgSend` /
`MsgReceive` / `MsgReply` — to JavaScript code.

Built for the QNX Global Hackathon on Devpost (category: Open-Source
Contribution & Ports).

## Results on the target (QNX 8.0.0, QEMU x86_64)

The official QuickJS test suite plus the QNX module test, run on the target
with `run-tests.sh`:

```
PASS  test_closure
PASS  test_language
PASS  test_builtin
PASS  test_loop
PASS  test_bigint
PASS  test_std
PASS  test_worker
PASS  test_cyclic_import
PASS  test_qnx
----------------------------------------
TOTAL: 9 passed, 0 failed
```

`os.platform` reports `"qnx"`, and the IPC demo (`qnx_ipc_demo.js`) prints:

```
Running on QNX 8.0.0 (x86pc, 2026/10/30-09:10:05EDT)
ClockTime(CLOCK_REALTIME) = 1795781339845.759 ms
MsgSend:    Hello from JavaScript on QNX
MsgReceive+MsgReply (reversed by the receiving thread): XNQ no tpircSavaJ morf olleH
QNX native message passing from JS: OK
```

## The `qnx` module

```js
import * as qnx from "qnx";

qnx.uname();          // {sysname:"QNX", nodename, release, version, machine:"x86pc"}
qnx.clockTime();      // milliseconds, from the real Neutrino ClockTime() call
qnx.channelEcho("abc"); // "cba" — the string travels through a QNX channel:
                        // a receiver thread MsgReceive()s it, reverses it,
                        // and MsgReply()s it back to the MsgSend() caller.
```

## What the port changes

Upstream is referenced, not forked: the pinned release tarball
`quickjs-2025-04-26.tar.xz` (SHA256
`2f20074c25166ef6f781f381c50d57b502cb85d470d639abccebbef7954c83bf`)
is downloaded and patched. The whole port is:

* **`quickjs-qnx.patch`** — three small changes:
  * `quickjs-libc.c`: QNX has neither `sig_t` nor `sighandler_t` in
    `<signal.h>` — typedef `sighandler_t` directly under `#ifdef __QNX__`.
  * `quickjs-libc.c`: use `clock_gettime(CLOCK_MONOTONIC)` on QNX too
    (it was gated to Linux/Apple only).
  * `quickjs-libc.c`: report `os.platform` as `"qnx"`.
  * `qjs.c`: register the `qnx` module next to `std`/`os`
    (under `#ifdef __QNX__`).
  * `Makefile`: link `qnx-bindings.o` into `qjs`.
* **`qnx-bindings.c`** — the native `qnx` module (new file).
* **`test_qnx.js`** — assert-based test for the module (new file, goes to
  `tests/`).
* **`qnx_ipc_demo.js`** — the demo above (new file).
* Build line: `make CROSS_PREFIX=ntox86_64- LIBS="-lm"` — QNX libc already
  contains `libdl` and `libpthread` functionality, so upstream's
  `-ldl -lpthread` are dropped. The Makefile's existing cross mechanism
  builds `host-qjsc` with the host compiler to generate `repl.c`.

Two things the real SDP 8.0 headers taught us the hard way (both are
reflected in the code): `ClockTime()` takes **uint64 nanoseconds**, not a
`struct timespec *`, and `uname().machine` on QNX is **`x86pc`**
(`x86_64` is the separate processor field).

## Build

Prerequisites: QNX SDP 8.0 installed, a host C compiler, `patch`, `make`,
`curl`/`wget`, `tar` with xz.

```sh
source ~/qnx800/qnxsdp-env.sh   # your SDP path may differ
./build-qnx.sh                  # downloads, verifies, patches, cross-builds
```

Result: `work/quickjs-2025-04-26/qjs` (QNX x86_64 ELF).

## Deploy to the QEMU target and run

With a `mkqnximage --type=qemu` project in `~/qnxvm`:

1. Stage the files:
   `qjs`, `run-tests.sh`, `qnx_ipc_demo.js`, `platform.js` into
   `~/qnxvm/local/quickjs/`, and the test files (`tests/*.js` listed in the
   snippet, from the built tree) into `~/qnxvm/local/quickjs/tests/`.
2. Append `qnxvm-data-files-snippet.txt` to
   `~/qnxvm/local/snippets/data_files.custom`.
3. Rebuild and boot: `mkqnximage --clean && mkqnximage --run`
   (plain `mkqnximage` says "Nothing to do" after snippet edits —
   `--clean` is the correct trigger; never use `--wipe`, it deletes
   `local/`).
4. On the target console:
   ```sh
   sh /data/quickjs/run-tests.sh
   /data/quickjs/qjs /data/quickjs/qnx_ipc_demo.js
   ```

## Scope note

To our knowledge this is the first build recipe + test-suite proof of
QuickJS on **QNX SDP 8.0 x86_64**. An older community project
(BerryCore/berrymuch) statically linked QuickJS into an ELinks build for
BlackBerry 10 (ARMv7) — a different OS target, architecture, and purpose,
with no SDP build recipe or test results; it is not the basis of this port.

## License

MIT, as QuickJS itself — see `LICENSE`. QuickJS is © Fabrice Bellard and
Charlie Gordon. The port files in this repository are released under the
same terms.
