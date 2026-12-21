"""Real x64 forwarding, ABI and dependency checks against Windows DirectInput."""
import ctypes as c
from ctypes import wintypes as w
import pefile
from pathlib import Path
import sys, uuid
dllpath=Path(sys.argv[1]).resolve()
pe=pefile.PE(str(dllpath))
assert pe.FILE_HEADER.Machine==0x8664,'Proxy must be AMD64'
imports={fn.name.decode() for dll in pe.DIRECTORY_ENTRY_IMPORT
         if dll.dll.lower()==b'user32.dll' for fn in dll.imports if fn.name}
window_calls={'CreateWindowExW','CreateWindowExA','ShowWindow','ShowWindowAsync',
              'SetWindowPos','SetForegroundWindow','SetActiveWindow','SetFocus'}
assert not imports & window_calls, f'Options must stay in the game frame: {sorted(imports & window_calls)}'
print('Reader has no direct window creation, activation, visibility or positioning calls')
expected={'DirectInput8Create','DllCanUnloadNow','DllGetClassObject','DllRegisterServer','DllUnregisterServer','GetdfDIJoystick'}
exports={e.name.decode():e.ordinal for e in pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name}
assert set(exports)==expected, f'System DirectInput exports missing: {expected-set(exports)}'
assert exports['DirectInput8Create']==1 and exports['GetdfDIJoystick']==6,'System export ordinals must match'
proxy=c.WinDLL(str(dllpath));system=c.WinDLL('C:/Windows/System32/dinput8.dll')
for mod in (proxy,system):
    mod.GetdfDIJoystick.restype=c.c_void_p
    pointer=mod.GetdfDIJoystick()
    assert pointer,'Joystick format forwarding failed'
    size=c.c_uint32.from_address(pointer).value
    assert 24<=size<=64,'Joystick format has an invalid structure size'
assert c.string_at(proxy.GetdfDIJoystick(),8)==c.string_at(system.GetdfDIJoystick(),8),'Joystick format header differs from Windows'
kernel=c.WinDLL('kernel32');kernel.GetModuleHandleW.argtypes=[w.LPCWSTR];kernel.GetModuleHandleW.restype=w.HMODULE
interface=c.c_void_p()
iid=(c.c_ubyte*16).from_buffer_copy(uuid.UUID('bf798031-483a-4da2-aa99-5d64ed369700').bytes_le)
proxy.DirectInput8Create.argtypes=[w.HINSTANCE,w.DWORD,c.c_void_p,c.POINTER(c.c_void_p),c.c_void_p]
proxy.DirectInput8Create.restype=c.c_long
hr=proxy.DirectInput8Create(kernel.GetModuleHandleW(None),0x0800,iid,c.byref(interface),None)
assert hr==0 and interface.value,'DirectInput8Create forwarding failed: '+hex(hr&0xffffffff)
vtable=c.cast(interface,c.POINTER(c.c_void_p))[0]
release=c.WINFUNCTYPE(w.ULONG,c.c_void_p)(c.c_void_p.from_address(vtable+16).value)
release(interface)
print('Native x64 exports, ordinals, joystick format and DirectInput8Create forwarding passed')
