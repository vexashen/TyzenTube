#!/usr/bin/env bash
# Linux, clang++ with libstdc++ and GNU ld. Run from the project root.
set -eu
bash tools/host-snapshots.sh build/scroll-preview home 1280 720
python3 tests/scroll_fixture.py
clang++ -std=c++20 -O2 -DGL_GLEXT_PROTOTYPES=1 -Isrc -Ihost -I.hostdeps/include -c build/test600.cpp -o build/test600.o
objs=()
for f in build/host-snapshots/obj/*.o; do
    [[ "$f" == *host_snapshot_main* ]] || objs+=("$f")
done
clang++ build/test600.o "${objs[@]}" -Wl,--wrap=_ZN3hui3app10ThumbCache7textureERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE -L.hostdeps/lib -lcurl -lEGL -lGL -lm -o build/test600
LD_LIBRARY_PATH="$PWD/.hostdeps/lib:$LD_LIBRARY_PATH" __EGL_VENDOR_LIBRARY_DIRS="$PWD/.hostdeps/egl_vendor.d" EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe build/test600 assets build/scroll-preview home 1280 720
