#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
font=${1:?Supply the path to Inter Bold TTF}
magick brand/mark.png -resize 512x512 -strip PNG32:sce_sys/icon0.png
magick brand/mark.png -resize 192x192 -alpha set -channel A -fx 'max(0,min(1,(r-0.18)*7))' +channel -strip PNG32:assets/icons/logo.png
magick brand/ribbon.png -resize '3840x2160^' -gravity center -extent 3840x2160 -strip PNG24:sce_sys/background-source.png
magick sce_sys/background-source.png -resize 1088x612 -strip PNG24:assets/icons/cinema.png
magick sce_sys/background-source.png \( brand/mark.png -resize 340x340 -alpha set -channel A -fx 'max(0,min(1,(r-0.18)*7))' +channel \) -geometry +305+910 -compose over -composite -font "$font" -pointsize 196 -kerning -9 -fill '#fff8fa' -annotate +675+1145 'TyzenTube' -strip PNG24:sce_sys/launch-background-source.png
python3 tools/pack-icons.py
set -o pipefail
mkdir -p build
g++ -O3 -std=c++17 tools/wallpaper-bc7.cpp -o build/wallpaper-bc7
magick sce_sys/background-source.png -depth 8 rgb:- | build/wallpaper-bc7 >sce_sys/pic0.dds
magick sce_sys/launch-background-source.png -depth 8 rgb:- | build/wallpaper-bc7 >sce_sys/pic1.dds
bash tools/validate-assets.sh
