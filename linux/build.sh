# build.sh ZIG OUT LIBS SOURCES [ROOT]: the Linux program, for the GTK 4.6 and libadwaita 1.1 of Ubuntu 22.04. ROOT: the folder that Ubuntu is in, when it isn't this computer's own
set -e; ZIG=$1; OUT=$2; L=$3/linux; S=$4; R=$5; cd "$(dirname "$0")/.."; U=$R/usr/lib/x86_64-linux-gnu
export PKG_CONFIG_SYSROOT_DIR=$R PKG_CONFIG_LIBDIR=$U/pkgconfig:$R/usr/share/pkgconfig
"$ZIG" cc -target x86_64-linux-gnu.2.35 -O2 "-DVER=\"$(tr -d ' \r\n' < version.txt)\"" -s -w -I"$S/libarchive/libarchive" -I"$S/libchdr/include" $(pkg-config --cflags libadwaita-1 | sed 's/-I/-isystem /g') ui/linux.c ui/model.c core/*.c third/zstddeclib.c third/monocypher.c \
  "$L/libarchive.a" "$L/libchdr.a" "$L/liblzma.a" "$L/libbz2.a" "$L/libz.a" "$U/libadwaita-1.so.0" "$U/libgtk-4.so.1" "$U/libgio-2.0.so.0" "$U/libgobject-2.0.so.0" "$U/libglib-2.0.so.0" -Wl,--allow-shlib-undefined -lpthread -lm -o "$OUT"
