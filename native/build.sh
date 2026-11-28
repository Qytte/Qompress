#!/bin/sh
# Builds the open-source Qompress native library, CLI and test program.
# Needs a C99 compiler plus libzstd, brotli, lz4, snappy and zlib development packages.
set -e
CC=${CC:-cc}
CFLAGS=${CFLAGS:-"-O3 -std=c99 -Wall -Wno-misleading-indentation -D_POSIX_C_SOURCE=200809L"}
LIBS="-lzstd -lbrotlienc -lbrotlidec -lbrotlicommon -llz4 -lsnappy -lz -lm"
$CC $CFLAGS -c qompress.c -o qompress.o
ar rcs libqompress.a qompress.o
$CC $CFLAGS qompress_cli.c libqompress.a $LDFLAGS $LIBS -o qompress
$CC $CFLAGS qompress_test.c libqompress.a $LDFLAGS $LIBS -o qompress_test
echo "built qompress, qompress_test, libqompress.a"
