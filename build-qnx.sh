#!/bin/sh
# build-qnx.sh — build the QuickJS QNX 8.0 port from the pinned upstream release.
#
# Prerequisites:
#   - QNX SDP 8.0 installed, environment sourced:
#         source ~/qnx800/qnxsdp-env.sh
#   - Host tools: curl or wget, tar (xz), patch, make, a host C compiler
#     (gcc) for the host-qjsc code generator.
#
# Result: ./work/quickjs-2025-04-26/qjs  (QNX x86_64 ELF)
set -e
cd "$(dirname "$0")"

REL=quickjs-2025-04-26
TARBALL=$REL.tar.xz
SHA256=2f20074c25166ef6f781f381c50d57b502cb85d470d639abccebbef7954c83bf
URL=https://bellard.org/quickjs/$TARBALL

if [ -z "$QNX_TARGET" ]; then
    echo "error: QNX SDP environment not set — run: source ~/qnx800/qnxsdp-env.sh" >&2
    exit 1
fi

mkdir -p work
if [ ! -f work/$TARBALL ]; then
    echo "Downloading $TARBALL ..."
    if command -v curl >/dev/null 2>&1; then
        curl -fL -o work/$TARBALL $URL
    else
        wget -O work/$TARBALL $URL
    fi
fi
echo "$SHA256  work/$TARBALL" | sha256sum -c -

rm -rf work/$REL
tar -xJf work/$TARBALL -C work
cd work/$REL
patch -p1 < ../../quickjs-qnx.patch
cp ../../qnx-bindings.c .
cp ../../qnx_ipc_demo.js .
cp ../../test_qnx.js tests/
make CROSS_PREFIX=ntox86_64- LIBS="-lm"
echo
echo "Built: work/$REL/qjs"
file qjs || true
