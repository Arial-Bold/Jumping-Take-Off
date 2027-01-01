# pack.py OUT ROOT(Ubuntu 22.04's files, "" for this computer's own) PROGRAM CONTENT ICON ZIG: the builder for Linux as one file
import os,shutil,subprocess,sys,re
out,jx,prog,content,icon,zig=sys.argv[1:7]; here=os.path.dirname(os.path.abspath(__file__)); L=jx+'/usr/lib/x86_64-linux-gnu'; app=out+'/linux.app'; shutil.rmtree(app,ignore_errors=True); os.makedirs(app+'/lib/loaders'); os.makedirs(app+'/lib/none'); os.makedirs(app+'/licences')
SYS=re.compile(r'^(ld-linux|libc\.|libm\.|libdl\.|libpthread|librt\.|libresolv|libutil|libnsl|libGL|libEGL|libGLX|libOpenGL|libgbm)')
def need(p): return re.findall(r'NEEDED\s+(\S+)',subprocess.run(['objdump','-p',p],capture_output=True,text=True,check=True).stdout)
def find(n):
    for d in (L,jx+'/lib/x86_64-linux-gnu',L+'/blas',L+'/lapack',jx+'/usr/lib'):
        p=os.path.join(d,n)
        if os.path.lexists(p): return os.path.realpath(p)
    sys.exit('not found: '+n)
exe=app+'/Jumping Take Off'; shutil.copy(prog,exe); os.chmod(exe,0o755); svg=L+'/gdk-pixbuf-2.0/2.10.0/loaders/libpixbufloader-svg.so'; shutil.copy(svg,app+'/lib/loaders/'); todo=need(exe)+need(svg); done={}
while todo:
    n=todo.pop()
    if n in done or SYS.match(n): continue
    p=find(n); assert open(p,'rb').read(4)==b'\x7fELF',p; done[n]=p; shutil.copy(p,app+'/lib/'+n); os.chmod(app+'/lib/'+n,0o644); todo+=need(p)
subprocess.run(['patchelf','--force-rpath','--set-rpath','$ORIGIN/lib',exe],check=True); subprocess.run(['patchelf','--force-rpath','--set-rpath','$ORIGIN/..',app+'/lib/loaders/libpixbufloader-svg.so'],check=True)
open(app+'/lib/loaders.cache','w').write('"@HERE@/lib/loaders/libpixbufloader-svg.so"\n"svg" 6 "gdk-pixbuf" "Scalable Vector Graphics" "LGPL"\n"image/svg+xml" "image/svg" "image/svg-xml" "image/vnd.adobe.svg+xml" "text/xml-svg" "image/svg+xml-compressed" ""\n"svg" "svgz" "svg.gz" ""\n" <svg" "*    " 100\n" <!DOCTYPE svg" "*             " 100\n\n')
s=app+'/share/glib-2.0/schemas'; os.makedirs(s)
for n in os.listdir(jx+'/usr/share/glib-2.0/schemas'):
    if n.startswith('org.gtk.gtk4') : shutil.copy(jx+'/usr/share/glib-2.0/schemas/'+n,s)
subprocess.run(['glib-compile-schemas',s],check=True)
I=jx+'/usr/share/icons/Adwaita'; J=app+'/share/icons/Adwaita'; os.makedirs(J); shutil.copy(I+'/index.theme',J)
for d,_,fs in os.walk(I):
    for n in fs:
        if re.match(r'(media-optical|object-select|window-(close|minimize|maximize|restore)|pan-.*|go-.*|folder.*|user-.*|drive-.*|document-.*|edit-find|view-.*|list-.*|emblem-.*|image-missing|dialog-.*|adw-.*|starred|computer|network-.*)-symbolic\.(svg|symbolic\.png)$',n): q=J+'/'+os.path.relpath(d,I); os.makedirs(q,exist_ok=True); shutil.copy(d+'/'+n,q)
# every library's licence goes along
docs=jx+'/usr/share/doc'
for n in os.listdir(docs):
    c=docs+'/'+n+'/copyright'
    if re.match(r'lib(gtk-4|adwaita|glib2|pango|cairo|gdk-pixbuf|graphene|epoxy|harfbuzz|fribidi|freetype|fontconfig|png|jpeg|tiff|rsvg|x11|xcb|wayland|xkb|pixman|expat|ffi|pcre|xml2|icu|lzma|zstd|webp|deflate|jbig|lz4|gcrypt|gpg|systemd|cloudproviders|colord|cups|json|vulkan|datrie|thai|graphite|blkid|mount|selinux|uuid|brotli|bsd|md|stdc|gcc|avahi|dbus|gnutls|nettle|hogweed|gmp|idn|unistring|p11|tasn|krb5|gssapi|k5|com-err|keyutils|sql|lcms|soup|tracker)',n) and os.path.isfile(c): shutil.copy(c,app+'/licences/'+n+'.txt')
shutil.copy(here+'/AppImage licence.txt',app+'/licences/'); shutil.copy(here+'/../third/LICENCE.md',app+'/licences/monocypher.md'); shutil.copy(here+'/../third/LICENSE',app+'/licences/zstd.txt'); shutil.copy(here+'/../third/Licences.txt',app+'/licences/unpacking.txt')
shutil.copy(content,app+'/content.bin'); shutil.copy(icon,app+'/icon.png'); shutil.copy(here+'/../READ ME.txt',app+'/READ ME.txt'); shutil.copy(here+'/AppRun',app+'/AppRun'); os.chmod(app+'/AppRun',0o755)
for n in ('.DirIcon','jumping-take-off.png'): os.symlink('icon.png',app+'/'+n)
open(app+'/jumping-take-off.desktop','w').write('[Desktop Entry]\nType=Application\nName=Jumping Take Off\nComment=Builds Propeller Arena from your own copy\nExec=AppRun\nIcon=jumping-take-off\nTerminal=false\nCategories=Game;\nStartupWMClass=jumping-take-off\n')
one=out+'/Jumping-Take-Off-Linux-v%s.AppImage'%open(here+'/../version.txt').read().strip(); st=out+'/st'; sq=out+'/sq'
subprocess.run([zig,'cc','-target','x86_64-linux-musl','-static','-O2','-s','-DRUNTIME="%s/runtime"'%here,here+'/one_file.c','-o',st],check=True)
subprocess.run(['mksquashfs',app,sq,'-comp','zstd','-Xcompression-level','19','-noappend','-all-root','-quiet','-no-progress'],check=True,stdout=subprocess.DEVNULL); h=bytearray(open(st,'rb').read()); h[8:11]=b'AI\x02'
with open(one,'wb') as f: f.write(h); f.write(open(sq,'rb').read())
os.chmod(one,0o755); os.remove(st); os.remove(sq); print(one,os.path.getsize(one),'libraries',len(done))
