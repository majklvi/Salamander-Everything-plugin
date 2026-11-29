"""Check the installed SLGs using the Windows resource and version APIs."""
import ctypes as c
from ctypes import wintypes as w
import json
from pathlib import Path
import struct
import sys

resources = Path(__file__).resolve().parents[2] / 'lang'
plugin = Path(sys.argv[1]).resolve()
locales = json.loads((resources / 'locales.json').read_text(encoding='utf-8'))
kernel = c.WinDLL('kernel32', use_last_error=True)
user = c.WinDLL('user32', use_last_error=True)
version = c.WinDLL('version', use_last_error=True)

def api(dll, name, result, *args):
    fn = getattr(dll, name)
    fn.restype, fn.argtypes = result, args
    return fn

load = api(kernel, 'LoadLibraryExW', w.HMODULE, w.LPCWSTR, w.HANDLE, w.DWORD)
release = api(kernel, 'FreeLibrary', w.BOOL, w.HMODULE)
string = api(user, 'LoadStringW', c.c_int, w.HMODULE, w.UINT, c.POINTER(c.c_void_p), c.c_int)
find = api(kernel, 'FindResourceExW', w.HRSRC, w.HMODULE, c.c_void_p, c.c_void_p, w.WORD)
size = api(version, 'GetFileVersionInfoSizeW', w.DWORD, w.LPCWSTR, c.c_void_p)
info = api(version, 'GetFileVersionInfoW', w.BOOL, w.LPCWSTR, w.DWORD, w.DWORD, c.c_void_p)
query = api(version, 'VerQueryValueW', w.BOOL, c.c_void_p, w.LPCWSTR, c.POINTER(c.c_void_p), c.POINTER(w.UINT))

def version_bytes(path, key):
    block = c.create_string_buffer(size(str(path), None))
    assert info(str(path), 0, len(block), block), path
    ptr, length = c.c_void_p(), w.UINT()
    assert query(block, key, c.byref(ptr), c.byref(length)), (path, key)
    return c.string_at(ptr, length.value)

def check(path, language, catalog):
    module = load(str(path), None, 0x22)
    assert module, (path, c.get_last_error())
    try:
        for number, key in enumerate(sorted(catalog), 4000):
            ptr = c.c_void_p()
            n = string(module, number, c.byref(ptr), 0)
            assert n and c.wstring_at(ptr, n) == catalog[key], (path, number, key)
        for dialog in (101, 102):
            assert find(module, 5, dialog, language), (path, dialog)
    finally:
        release(module)

def catalog(name):
    return json.loads((resources / (name + '.json')).read_text(encoding='utf-8'))

english = catalog('english')
check(plugin, locales['english'], english)
plugin_version = version_bytes(plugin, '\\')[8:16]
assert {p.stem for p in (plugin.parent/'lang').glob('*.slg')} == set(locales)
for name, language in locales.items():
    path = plugin.parent/'lang'/(name+'.slg')
    labels = catalog(name)
    assert labels.keys() == english.keys(), name
    assert version_bytes(path, '\\')[8:16] == plugin_version, name
    assert version_bytes(path, '\\VarFileInfo\\Translation') == struct.pack('<HH', language, 1200), name
    check(path, language, labels)
print(f'{len(locales)} modules, {len(english)} strings and two dialogs per module verified.')
