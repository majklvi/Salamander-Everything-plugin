"""Generate a Unicode Win32 resource script from one checked-in UI catalog."""
import math
import json
import re
import sys
import unicodedata
from pathlib import Path

root = Path(__file__).resolve().parents[1]
lang, version, output = sys.argv[1:]
def load(name):
    return json.loads((root / 'lang' / (name + '.json')).read_text(encoding='utf-8'))

english = load('english')
labels = load(lang)
langid = load('locales')[lang]
if labels.keys() != english.keys():
    raise ValueError(f'{lang}: catalog differs from English: {labels.keys() ^ english.keys()}')

def quote(text):
    return '"' + text.replace('"', '""').replace('\n', r'\n') + '"'

for key, text in labels.items():
    if not text.strip() or sorted(re.findall(r'\{\d+\}', key)) != sorted(re.findall(r'\{\d+\}', text)):
        raise ValueError(f'{lang}: missing text or changed placeholders in {key!r}')

def translate(match):
    return match[1] + quote(labels[match[2]])

dialogs = (root / 'src/settings.rc').read_text(encoding='utf-8')
captions = r'(?m)^(\s*(?:CAPTION|LTEXT|RTEXT|AUTOCHECKBOX|PUSHBUTTON|DEFPUSHBUTTON)\s+)"([^"]+)"'
dialogs = re.sub(captions, translate, dialogs)
if lang in ('arabic', 'hebrew'):
    dialogs = dialogs.replace('\nCAPTION ', '\nEXSTYLE WS_EX_LAYOUTRTL\nCAPTION ')

# Keep the same rows and tab order. Allow longer labels room by expanding
# each dialog horizontally, including its control columns and separators.
coordinates = re.compile(r'(?:,\s*|(?<=DIALOGEX)\s+)(\d+),\s*(\d+),\s*(\d+),\s*(\d+)(?=,|$)')
caption = re.compile(r'^\s*(LTEXT|RTEXT|AUTOCHECKBOX|PUSHBUTTON|DEFPUSHBUTTON)\s+"([^"]+)"')

def fit_dialog(lines):
    # Reserve extra space only between the edges of controls that need it.
    # Shared edges stay aligned and compact labels keep their original width.
    edges = {0}
    minimums = {}
    footer_y = max(int(rect[2]) for line in lines if (rect := coordinates.search(line)))
    footer_width = 0
    for line in lines:
        rect = coordinates.search(line)
        if not rect:
            continue
        x, _, width, _ = map(int, rect.groups())
        edges.update((x, x + width))
        label = caption.match(line)
        if label:
            kind, text = label.groups()
            units = sum(2 if unicodedata.east_asian_width(c) in ('W', 'F') else 1
                        for c in text.replace('&', ''))
            needed = math.ceil(units * 3.6) + (13 if kind == 'AUTOCHECKBOX' else 5)
            if kind.endswith('PUSHBUTTON') and int(rect[2]) == footer_y:
                footer_width = max(footer_width, needed)
            minimums.setdefault(x + width, []).append((x, needed))
    positions = {0: 0}
    previous = 0
    for edge in sorted(edges - {0}):
        position = positions[previous] + edge - previous
        for start, needed in minimums.get(edge, []):
            position = max(position, positions[start] + needed)
        positions[edge] = position
        previous = edge
    right = max(edges)
    positions[right] = max(positions[right], 16 + 4 * footer_width + 3 * 6)
    def resize(m):
        x, y, width, height = map(int, m.groups())
        prefix = ', ' if m[0].lstrip().startswith(',') else ' '
        return f'{prefix}{positions[x]}, {y}, {positions[x + width] - positions[x]}, {height}'
    fitted = [coordinates.sub(resize, line, count=1) for line in lines]
    # Keep the action buttons equally wide. Advanced has a left-aligned
    # Help button and two right-aligned actions.
    buttons = [i for i, line in enumerate(fitted)
               if re.match(r'\s*(?:DEF)?PUSHBUTTON', line)
               and int(coordinates.search(line)[2]) == footer_y]
    if buttons:
        dialog_width = positions[max(edges)]
        width = (dialog_width - 16 - 6 * (4 - 1)) // 4
        for j, index in enumerate(buttons):
            left = 8 if j == 0 else dialog_width - 8 - width - (len(buttons) - j - 1) * (width + 6)
            def place(m):
                return f', {left}, {m[2]}, {width}, {m[4]}'
            fitted[index] = coordinates.sub(place, fitted[index], count=1)
    return '\n'.join(fitted)

if lang != 'english':
    parts = dialogs.split(' DIALOGEX ')
    for i in range(1, len(parts)):
        parts[i] = fit_dialog((' DIALOGEX ' + parts[i]).splitlines())
    dialogs = ''.join(parts)

ver = version.replace('.', ',') + ',0'
header = f"""#include <windows.h>
LANGUAGE {langid & 1023}, {langid >> 10}
1 VERSIONINFO
 FILEVERSION {ver}
 PRODUCTVERSION {ver}
 FILEOS VOS_NT_WINDOWS32
 FILETYPE VFT_DLL
BEGIN
 BLOCK "StringFileInfo"
 BEGIN
  BLOCK "040904b0"
  BEGIN
   VALUE "SLGAuthor", "Everything Search"
   VALUE "SLGWeb", "https://github.com/majklvi/Salamander-Everything-plugin"
   VALUE "SLGComment", "Everything Search language resources"
  END
 END
 BLOCK "VarFileInfo"
 BEGIN
  VALUE "Translation", {langid}, 1200
 END
END
"""
strings = '\n'.join(f'    {i} {quote(labels[key])}' for i,key in enumerate(sorted(english),4000))
Path(output).write_text(f'{header}\n{dialogs}\nSTRINGTABLE\nBEGIN\n{strings}\nEND\n', encoding='utf-16')
