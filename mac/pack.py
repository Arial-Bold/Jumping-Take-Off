# pack.py OUT PROGRAM arm|intel content.bin icon_1024.png rcodesign readme.txt: Jumping Take Off.app, signed without a certificate, in a zip
import os, shutil, struct, subprocess, sys, plistlib, zipfile, stat
from PIL import Image
out, prog, kind, content, icon, rcs, note = sys.argv[1:]; ver = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../version.txt')).read().strip(); name = 'Jumping-Take-Off-Mac-%s-v%s' % ('Apple-Silicon' if kind == 'arm' else 'Intel', ver); top = os.path.join(out, 'Jumping Take Off'); app = os.path.join(top, 'Jumping Take Off.app'); C = os.path.join(app, 'Contents'); shutil.rmtree(top, True)
for d in 'MacOS', 'Resources': os.makedirs(os.path.join(C, d))
b = bytearray(open(prog, 'rb').read()); n, at = struct.unpack_from('<I', b, 16)[0], 32; ok = 0
for _ in range(n):                                       # "made with the macOS 26 SDK": newer systems then draw their newest controls
    cmd, size = struct.unpack_from('<II', b, at)
    if cmd == 0x32: struct.pack_into('<I', b, at + 16, 26 << 16); ok = 1
    at += size
assert ok, 'no LC_BUILD_VERSION'
exe = os.path.join(C, 'MacOS/Jumping Take Off'); open(exe, 'wb').write(b); os.chmod(exe, 0o755); shutil.copyfile(content, os.path.join(C, 'Resources/content.bin'))
shutil.copyfile(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../third/Licences.txt'), os.path.join(C, 'Resources/Licences.txt')); im = Image.open(icon).convert('RGBA'); im.save(os.path.join(C, 'Resources/AppIcon.icns')); im.crop((100, 100, 924, 924)).resize((192, 192), Image.LANCZOS).save(os.path.join(C, 'Resources/picture.png'))
why = 'To read your copy of the game, and to save the games it builds.'
plistlib.dump({'CFBundleName': 'Jumping Take Off', 'CFBundleDisplayName': 'Jumping Take Off', 'CFBundleExecutable': 'Jumping Take Off', 'CFBundleIdentifier': 'arena.propeller.jumpingtakeoff', 'CFBundlePackageType': 'APPL', 'CFBundleShortVersionString': ver, 'CFBundleVersion': ver, 'CFBundleInfoDictionaryVersion': '6.0', 'CFBundleDevelopmentRegion': 'en', 'CFBundleIconFile': 'AppIcon', 'LSMinimumSystemVersion': '11.0' if kind == 'arm' else '10.14', 'CFBundleSupportedPlatforms': ['MacOSX'], 'NSHighResolutionCapable': True, 'NSPrincipalClass': 'NSApplication', 'LSApplicationCategoryType': 'public.app-category.utilities',
    'NSDesktopFolderUsageDescription': why, 'NSDocumentsFolderUsageDescription': why, 'NSDownloadsFolderUsageDescription': why, 'NSRemovableVolumesUsageDescription': why, 'NSNetworkVolumesUsageDescription': why, 'CFBundleDocumentTypes': [{'CFBundleTypeName': 'Disc image or folder', 'CFBundleTypeRole': 'Viewer', 'LSHandlerRank': 'None', 'LSItemContentTypes': ['public.data', 'public.folder']}]}, open(os.path.join(C, 'Info.plist'), 'wb'))
subprocess.run([rcs, 'sign', app], check=True, capture_output=True); shutil.copyfile(note, os.path.join(top, 'READ ME FIRST.txt')); z = os.path.join(out, name + '.zip')
with zipfile.ZipFile(z, 'w', zipfile.ZIP_DEFLATED) as q:
    for d, ds, fs in os.walk(top):
        for f in sorted(fs): p = os.path.join(d, f); q.write(p, os.path.relpath(p, out), zipfile.ZIP_STORED if f == 'content.bin' else None)
print(z, os.path.getsize(z))
