"""Names for the addresses in a packaged build's crash report.

    python tools/symbolize.py <exe> <offset-hex> [<offset-hex> ...]

A Shipping package reports a crash as module offsets ("AsCharged-Win64-Shipping 0x... + 44414b0" in
CrashContext.runtime-xml, under %LOCALAPPDATA%/<Project>/Saved/Crashes). This resolves them against the PDB that
sits beside the exe in <Project>/Binaries/Win64, with the dbghelp library that ships with the engine (Windows'
own copy and the compiler's symbolizer both failed on a PDB of this size). Written during the jam, 2026-11-12,
for the launch crash of the loading card. It holds no game content.
"""
import ctypes
import os
import sys
from ctypes import wintypes

ENGINE_DBGHELP = "C:/Program Files/Epic Games/UE_5.9/Engine/Binaries/ThirdParty/DbgHelp/dbghelp.dll"
BASE = 0x140000000


class SYMBOL_INFOW(ctypes.Structure):
    _fields_ = [("SizeOfStruct", wintypes.ULONG), ("TypeIndex", wintypes.ULONG), ("Reserved", ctypes.c_uint64 * 2),
                ("Index", wintypes.ULONG), ("Size", wintypes.ULONG), ("ModBase", ctypes.c_uint64),
                ("Flags", wintypes.ULONG), ("Value", ctypes.c_uint64), ("Address", ctypes.c_uint64),
                ("Register", wintypes.ULONG), ("Scope", wintypes.ULONG), ("Tag", wintypes.ULONG),
                ("NameLen", wintypes.ULONG), ("MaxNameLen", wintypes.ULONG), ("Name", wintypes.WCHAR * 1024)]


class IMAGEHLP_LINEW64(ctypes.Structure):
    _fields_ = [("SizeOfStruct", wintypes.DWORD), ("Key", ctypes.c_void_p), ("LineNumber", wintypes.DWORD),
                ("FileName", wintypes.LPWSTR), ("Address", ctypes.c_uint64)]


def main():
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    exe = os.path.abspath(sys.argv[1])
    offsets = [int(text, 16) for text in sys.argv[2:]]

    library = os.environ.get("DBGHELP", ENGINE_DBGHELP if os.path.exists(ENGINE_DBGHELP) else "dbghelp.dll")
    dbghelp = ctypes.WinDLL(library, use_last_error=True)
    kernel32 = ctypes.WinDLL("kernel32.dll")
    kernel32.GetCurrentProcess.restype = wintypes.HANDLE
    process = kernel32.GetCurrentProcess()

    undecorate, load_lines = 0x2, 0x10
    dbghelp.SymSetOptions.argtypes = [wintypes.DWORD]
    dbghelp.SymSetOptions(undecorate | load_lines)
    dbghelp.SymInitializeW.argtypes = [wintypes.HANDLE, wintypes.LPCWSTR, wintypes.BOOL]
    if not dbghelp.SymInitializeW(process, os.path.dirname(exe), False):
        raise SystemExit("SymInitialize failed: %d" % ctypes.get_last_error())
    dbghelp.SymLoadModuleExW.restype = ctypes.c_uint64
    dbghelp.SymLoadModuleExW.argtypes = [wintypes.HANDLE, wintypes.HANDLE, wintypes.LPCWSTR, wintypes.LPCWSTR,
                                         ctypes.c_uint64, wintypes.DWORD, ctypes.c_void_p, wintypes.DWORD]
    if not dbghelp.SymLoadModuleExW(process, None, exe, None, BASE, 0, None, 0):
        raise SystemExit("SymLoadModuleEx failed: %d" % ctypes.get_last_error())
    dbghelp.SymFromAddrW.argtypes = [wintypes.HANDLE, ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint64),
                                     ctypes.POINTER(SYMBOL_INFOW)]
    dbghelp.SymGetLineFromAddrW64.argtypes = [wintypes.HANDLE, ctypes.c_uint64, ctypes.POINTER(wintypes.DWORD),
                                              ctypes.POINTER(IMAGEHLP_LINEW64)]

    for offset in offsets:
        address = BASE + offset
        symbol = SYMBOL_INFOW()
        symbol.SizeOfStruct = 88            # the structure with a one-character name, as the library expects it
        symbol.MaxNameLen = 1023
        displacement = ctypes.c_uint64(0)
        if dbghelp.SymFromAddrW(process, address, ctypes.byref(displacement), ctypes.byref(symbol)):
            name = "%s +0x%x" % (symbol.Name, displacement.value)
        else:
            name = "? (error %d)" % ctypes.get_last_error()
        line = IMAGEHLP_LINEW64()
        line.SizeOfStruct = ctypes.sizeof(IMAGEHLP_LINEW64)
        moved = wintypes.DWORD(0)
        where = ""
        if dbghelp.SymGetLineFromAddrW64(process, address, ctypes.byref(moved), ctypes.byref(line)):
            where = "  [%s:%d]" % (line.FileName[-70:], line.LineNumber)
        print("%8x  %s%s" % (offset, name, where))


if __name__ == "__main__":
    main()
