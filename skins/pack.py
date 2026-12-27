"""Packs an exported skin folder (from src/draw) and the fonts it names into one .brackenskin file.
   python3 pack.py <skin folder> <out.brackenskin>"""
import json, os, subprocess, sys, tempfile, zipfile
here = os.path.dirname(os.path.abspath(__file__))
folder, out = sys.argv[1], sys.argv[2]
skin = json.load(open(os.path.join(folder, 'skin.json')))
fonts = sorted(set(skin.get('fonts', {}).values()))
# The background is a large, textured picture: as a high-quality JPEG it's a quarter of the size and looks the same
tmp = tempfile.mkdtemp(); jpg = os.path.join(tmp, 'background.jpg')
subprocess.run(['sips', '-s', 'format', 'jpeg', '-s', 'formatOptions', '92', os.path.join(folder, 'background.png'), '--out', jpg], check=True, capture_output=True)
skin['background'] = 'background.jpg'; skin['files'] = [f for f in skin['files'] if f != 'background.png']
with zipfile.ZipFile(out + '.part', 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    z.writestr('skin.json', json.dumps(skin, indent=1, sort_keys=True)); z.write(jpg, 'background.jpg')
    for name in skin['files']:
        z.write(os.path.join(folder, name), name)
    where = lambda f: os.path.join(folder, f) if os.path.exists(os.path.join(folder, f)) else os.path.join(here, 'fonts', f)    # a skin's own fonts, or the shared ones
    for f in fonts:
        z.write(where(f), f)
    for licence in sorted({f.split('-')[0] for f in fonts}):           # the font licences travel with the fonts
        for d in (folder, os.path.join(here, 'fonts')):
            for txt in os.listdir(d):
                if txt.endswith('OFL.txt') and txt.replace('_', '').lower().startswith(licence.replace('_', '').lower()[:5]) and txt not in z.namelist():
                    z.write(os.path.join(d, txt), txt)
os.replace(out + '.part', out)
print(out, os.path.getsize(out) // 1024, 'KB,', len(skin['files']), 'pictures,', len(fonts), 'fonts')
