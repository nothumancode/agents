# Windows notes

The steps below describe the Handmade Hero approach as reported in community notes on days 21 to 23, plus standard Win32 practice. No Windows code was compiled when this bundle was built. Treat the snippets as a guide and check them against the current Win32 documentation.

## Loading and reloading the application DLL

1. Find the DLL next to the executable: `GetModuleFileNameA` gives the executable's path; replace the file name.
2. Read the DLL's last write time: `GetFileAttributesExA(path, GetFileExInfoStandard, &data)` and use `data.ftLastWriteTime`.
3. Copy it to a temporary name: `CopyFileA(source_dll, temp_dll, FALSE)`. The build can then overwrite the original while the copy is loaded.
4. `LoadLibraryA(temp_dll)`, then `GetProcAddress(handle, "AppUpdate")`.
5. If either fails, point the function pointer at a stub.
6. Each frame, read the write time again. `CompareFileTime` different from the stored time means: `FreeLibrary(handle)`, then repeat steps 3 to 5.
7. If the copy fails because the compiler is still writing the file, keep the old code and retry on the next frame.

```c
/* Shape only; error handling shortened. Not compiled. */
typedef struct {
    HMODULE        Library;
    FILETIME       LastWriteTime;
    app_update_fn *Update;
    int            IsValid;
} win32_app_code;

static win32_app_code Win32LoadAppCode(const char *SourceDLL, const char *TempDLL) {
    win32_app_code Result = {0};
    WIN32_FILE_ATTRIBUTE_DATA Data;
    Result.Update = AppUpdateStub;
    if (GetFileAttributesExA(SourceDLL, GetFileExInfoStandard, &Data)) {
        Result.LastWriteTime = Data.ftLastWriteTime;
    }
    if (CopyFileA(SourceDLL, TempDLL, FALSE)) {
        Result.Library = LoadLibraryA(TempDLL);
        if (Result.Library) {
            app_update_fn *Update = (app_update_fn *)GetProcAddress(Result.Library, "AppUpdate");
            if (Update) { Result.Update = Update; Result.IsValid = 1; }
        }
    }
    return Result;
}
```

## Memory at a fixed address

```c
/* Internal builds pass a base address; release builds pass 0. Memory from VirtualAlloc is zero-filled. */
LPVOID BaseAddress = APP_INTERNAL ? (LPVOID)0x0000020000000000ull : 0;
void *Block = VirtualAlloc(BaseAddress, TotalSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
```

## Build

The application is compiled as a DLL and exports the entry point. The platform is a separate executable. Flags as reported for Handmade Hero:

```bat
set Common=-nologo -Z7 -FC -W4 -WX -wd4100 -wd4189 -wd4201 -GR- -EHa- -Oi -Od -MTd -DAPP_INTERNAL=1 -DAPP_SLOW=1

rem Application DLL. A unique debug-database name per build avoids the debugger's lock on the old one.
del *.pdb > NUL 2> NUL
cl %Common% ..\code\app.cpp -LD /link -incremental:no -opt:ref -PDB:app_%random%.pdb -EXPORT:AppUpdate

rem Platform executable.
cl %Common% ..\code\win32_platform.cpp /link -incremental:no -opt:ref user32.lib gdi32.lib winmm.lib
```

## Debugger

- A debugger keeps the debug database of a loaded DLL open, which blocks the linker from writing a new one with the same name. A random suffix per build avoids this.
- Old debug-database files accumulate; delete them at the start of each build (the delete fails harmlessly for the one in use).
- Wait until the debug database has finished writing before loading the new DLL, or breakpoints will not bind. A simple method: the build creates a lock file first and deletes it last; the platform skips reloading while the lock file exists.

## Recording and replay

- Recording: `CreateFileA` a file, write the permanent block with `WriteFile`, then append each frame's input struct.
- Replay: read the block back into the same address, then read input structs until the end of the file; on end, seek back to the start for looped playback.
- For large state blocks, a memory-mapped file or an in-memory copy makes restoring the snapshot fast enough to loop every few seconds.
