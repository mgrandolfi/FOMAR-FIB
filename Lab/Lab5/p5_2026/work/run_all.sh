#!/usr/bin/env bash
# =============================================================================
#  FOMAR -- Lab 5 / Collision asteroid-meteorite
#
#  All-in-one driver script:
#    1) compiles  update_T.cpp
#    2) validates against transforma0/1/2.dat        (point #3 of the assignment)
#    3) renders the 25 BEFORE-collision frames        (point #1)
#    4) loops update_T + povray to render 250 AFTER-collision frames (point #5)
#    5) reports dt vs dt/2 trajectories               (point #4)
#    6) encodes everything in a single MPG / MP4 / GIF animation
#
#  Requirements:  g++ (>=7), povray (>=3.7), ffmpeg, ImageMagick `convert`.
#
#  Author: Mateus Grandolfi Albuquerque  (NIE Y0481687N).
# =============================================================================

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "${SCRIPT_DIR}"

# --- timing parameters ------------------------------------------------------
DT=0.1                # physics & rendering time step (s, in lab time units)
NFRAMES_AFTER=250     # post-collision frames

# --- 1) build ---------------------------------------------------------------
echo "[1/6] Compiling  update_T.cpp ..."
g++ -O2 -std=c++17 -Wall -o update_T update_T.cpp

# --- 2) validation ---------------------------------------------------------
echo "[2/6] Validating  conserved quantities and T(t=0,1,2) ..."
./update_T --check > validation.log
echo "      see  validation.log"

# --- 3) pre-collision sequence --------------------------------------------
echo "[3/6] Rendering  25 pre-collision frames  (before00..before24.png) ..."
rm -f before*.png
povray before.ini > before_render.log 2>&1
echo "      $(ls before*.png | wc -l) frames produced."

# --- 4) post-collision sequence -------------------------------------------
echo "[4/6] Rendering  ${NFRAMES_AFTER} post-collision frames (dt = ${DT}) ..."
rm -f after*.png
./update_T --init                              # writes T(0) = identity
for i in $(seq 0 1 $((NFRAMES_AFTER - 1))); do
    frame=$(printf '%03d' "$i")
    povray after_frame.ini +O"after${frame}.png"  > /dev/null 2>&1
    ./update_T "${DT}"                          # advance one step for next frame
done
echo "      $(ls after*.png | wc -l) frames produced."

# --- 5) dt vs dt/2 study (point #4) ---------------------------------------
echo "[5/6] dt-vs-dt/2 study  ..."
{
    echo "==============================================================="
    echo " Same t_final = ${NFRAMES_AFTER}*${DT} ,  obtained two ways:"
    echo "==============================================================="
    ./update_T --report ${DT}                $((NFRAMES_AFTER))
    echo
    # compute  dt/2  and  2*N  via awk to avoid shell-fp issues
    DT2=$(awk "BEGIN{print ${DT}/2.0}")
    N2=$((2 * NFRAMES_AFTER))
    ./update_T --report ${DT2}               ${N2}
    echo
    # second comparison at t = 25 (default loop endpoint with N = 250, dt = 0.1)
    echo "==============================================================="
    echo " A coarser comparison at  t = 2.0:"
    echo "==============================================================="
    ./update_T --report 1.00                 2
    ./update_T --report 0.50                 4
    ./update_T --report 0.10                 20
    ./update_T --report 0.025                80
} > dt_study.log
echo "      see  dt_study.log"

# --- 6) animation encoding -------------------------------------------------
echo "[6/6] Encoding animations ..."

# Renumber the before / after frames into a single sequence  full000.. .png
rm -rf full_seq && mkdir full_seq
idx=0
for f in $(ls before*.png | sort); do
    ln "$f" "$(printf 'full_seq/full%04d.png' $idx)"
    idx=$((idx + 1))
done
for f in $(ls after*.png  | sort); do
    ln "$f" "$(printf 'full_seq/full%04d.png' $idx)"
    idx=$((idx + 1))
done

# (a) MP4  (high quality H.264, web-friendly)
ffmpeg -y -framerate 25 -i 'full_seq/full%04d.png'                       \
       -c:v libx264 -pix_fmt yuv420p -crf 18                              \
       -vf "pad=ceil(iw/2)*2:ceil(ih/2)*2"                                \
       collision_full.mp4  > /dev/null 2>&1

# (b) MPG  (requested in the assignment)
ffmpeg -y -framerate 25 -i 'full_seq/full%04d.png'                       \
       -c:v mpeg2video -qscale:v 4                                        \
       collision_full.mpg  > /dev/null 2>&1

# (c) GIF  (convenient for previewing inside a browser)
convert -delay 4 -loop 0 -layers Optimize 'full_seq/full*.png'           \
        collision_full.gif

echo
echo "Done."
ls -lh collision_full.* | awk '{ printf "      %-25s  %s\n", $9, $5 }'
