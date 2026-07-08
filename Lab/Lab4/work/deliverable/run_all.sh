#!/usr/bin/env bash
# =============================================================================
#  FOMAR -- Lab 4
#  Convenience script: compiles  jacobian_ik.cpp,  runs  the three modes
#  (points  3,  4a,  4b)  and  encodes  the  per-mode  animation.
#
#  Requirements:  g++  (>= 7),  povray,  ffmpeg.
#  Author: Mateus Grandolfi Albuquerque  (NIE Y0481687N).
# =============================================================================

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "${SCRIPT_DIR}"

echo "[1/4] Compiling  jacobian_ik.cpp ..."
g++ -O2 -std=c++17 -Wall -o jacobian_ik jacobian_ik.cpp

run_mode () {
    local mode="$1"     # 3 | 4a | 4b
    local dir="p${mode}_run"
    echo "[$mode] preparing  ${dir} ..."
    mkdir -p  "${dir}"
    cp jcb.pov      "${dir}/jcb.pov"
    cp taula-DH     "${dir}/taula-DH"
    rm -f  "${dir}"/frame_*.png

    echo "[$mode] running  jacobian_ik ${mode}  (renders 91 frames) ..."
    ( cd "${dir}"  &&  ../jacobian_ik "${mode}"  >  run.log  2>&1 )

    echo "[$mode] encoding  animation_p${mode}.mp4  ..."
    ffmpeg  -y  -framerate 15                                          \
            -i "${dir}/frame_%03d.png"                                  \
            -c:v libx264  -pix_fmt yuv420p  -crf 18                     \
            -vf "pad=ceil(iw/2)*2:ceil(ih/2)*2"                         \
            "animation_p${mode}.mp4"   >  /dev/null  2>&1
}

echo "[2/4] Mode 3  (linear,  x: 13 -> 4) ..."
run_mode 3

echo "[3/4] Mode 4a (linear,  joint #5 frozen) ..."
run_mode 4a

echo "[4/4] Mode 4b (non-constant speed,  x: 13 -> 7,  d=7) ..."
run_mode 4b

echo
echo "Done.  Animations are in:"
ls -lh animation_p*.mp4
