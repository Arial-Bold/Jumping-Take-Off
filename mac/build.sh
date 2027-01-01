# build.sh ZIG OUT LIBS SOURCES arm64|x86_64: the Mac program, for Apple chips or for Intel (LIBS: from third/unpack_libs.sh)
set -e; ZIG=$1; OUT=$2; L=$3/$5; S=$4; cd "$(dirname "$0")/.."; case $5 in arm64) T=aarch64-macos.11.0;; x86_64) T=x86_64-macos.10.14;; *) exit 1;; esac
"$ZIG" cc -target $T -O2 "-DVER=\"$(tr -d ' \r\n' < version.txt)\"" -w -fno-objc-arc -I"$S/libarchive/libarchive" -I"$S/libchdr/include" mac/mac.m ui/model.c core/*.c third/zstddeclib.c third/monocypher.c mac/AppKit.tbd mac/Foundation.tbd mac/libobjc.tbd \
  "$L/libarchive.a" "$L/libchdr.a" "$L/liblzma.a" "$L/libbz2.a" "$L/libz.a" -Wl,-headerpad,0x1000 -o "$OUT"
