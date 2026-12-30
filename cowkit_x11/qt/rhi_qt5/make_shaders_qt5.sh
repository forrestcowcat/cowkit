#!/bin/sh
# make_shaders_qt5.sh -- CowKit 0.39.19 (requested by Forrest Cowcat): the shaders of ../rhi (and rhiHdr_qt.frag here) as .qsb that Qt 5.15's
# QShader reads.  Qt 6's qsb writes a newer form; this needs Qt 5.15's: https://github.com/qt-labs/qtshadertools built with Qt 5.15's qmake
# (qtbase5-private-dev on Ubuntu).      sh make_shaders_qt5.sh /path/to/qsb
set -e
QSB=${1:?qsb of Qt 5.15}
for f in present.vert present.frag shape.vert shape.frag sprite.frag; do
    "$QSB" --glsl "100 es,120,150" --hlsl 50 --msl 12 -o "$f.qsb" "../rhi/$f"
done
"$QSB" --glsl "100 es,120,150" --hlsl 50 --msl 12 -o rhiHdr_qt.frag.qsb rhiHdr_qt.frag
