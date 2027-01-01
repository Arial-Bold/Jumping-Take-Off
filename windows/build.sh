# build.sh ZIG CONTENT OUT.exe LIBS SOURCES: the builder for Windows as one file (the locked file behind the program)
set -e; L=$4/win; S=$5; cd "$(dirname "$0")/.."
V=$(tr -d ' \r\n' < version.txt); N=$(printf '%s.0.0.0' "$V" | cut -d. -f1-4)      # (Windows wants four numbers)
for f in app.rc app.manifest; do sed "s/@VER,@/$(echo $N | tr . ,)/; s/@VER.@/$N/; s/@VER@/$V/" windows/$f > windows/made.${f##*.}; done
"$1" cc -target x86_64-windows-gnu -O2 "-DVER=\"$V\"" -s -w -municode -Wl,--subsystem,windows -DLIBARCHIVE_STATIC -I"$S/libarchive/libarchive" -I"$S/libchdr/include" windows/windows.c windows/made.rc ui/model.c core/*.c third/zstddeclib.c third/monocypher.c \
  "$L/libarchive.a" "$L/libchdr.a" "$L/liblzma.a" "$L/libbz2.a" "$L/libz.a" -lgdi32 -luser32 -lcomctl32 -lole32 -luuid -lshell32 -ladvapi32 -lgdiplus -lshlwapi -lbcrypt -o "$3.exe"
python3 - "$3.exe" "$2" "$3" <<'P'
import sys,struct,os
a=open(sys.argv[1],'rb').read(); a+=bytes(-len(a)%16); c=open(sys.argv[2],'rb').read(); open(sys.argv[3],'wb').write(a+c+b'JTOTAIL1'+struct.pack('<Q',len(a))); os.remove(sys.argv[1]); print(sys.argv[3],os.path.getsize(sys.argv[3]))
P
