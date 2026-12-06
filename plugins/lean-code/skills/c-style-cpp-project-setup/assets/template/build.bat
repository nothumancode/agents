@echo off
rem build.bat - the whole build for MSVC. Run from a shell where vcvarsall.bat has been called once.
rem One cl call per output. Not run when this template was written; check flags against your compiler.

set CommonCompilerFlags=-nologo -FC -Z7 -W4 -WX -wd4100 -wd4189 -wd4201 -wd4505 -GR- -EHa- -Oi
set CommonLinkerFlags=-incremental:no -opt:ref

if not exist build mkdir build
pushd build

rem Debug: no optimisation, internal tooling on, slow checks on.
cl %CommonCompilerFlags% -Od -MTd -DAPP_INTERNAL=1 -DAPP_SLOW=1 ..\code\app_main.cpp -Feapp_debug.exe /link %CommonLinkerFlags%

rem Release: optimised, internal tooling off, slow checks off.
cl %CommonCompilerFlags% -O2 -MT -DAPP_INTERNAL=0 -DAPP_SLOW=0 ..\code\app_main.cpp -Feapp_release.exe /link %CommonLinkerFlags%

popd
