#!/bin/bash

run() {

    local command="$1"
    echo "linux-build.sh: $command"
    $command

}

set -e
run_only=0
install_dependencies=0
generate_protocols=0

for arg in "$@"; do

    if [[ "$arg" == "-i" ]]; then
        
        install_dependencies=1
    
    elif [[ "$arg" == "-r" ]]; then
        
        run_only=1

    elif [[ "$arg" == "-g" ]]; then
        
        generate_protocols=1
    
    fi

done

if [[ $install_dependencies -eq 1 ]]; then

    sudo apt-get update
    sudo apt-get install -y libwayland-dev libwayland-bin libgl-dev libegl-dev libgles-dev libcglm-dev wayland-protocols

fi

scanner="wayland-scanner"
protocol_dir="$(pkg-config --variable=pkgdatadir wayland-protocols)"
protocol_out="deps/wayland"

mkdir -p "$protocol_out"

generate_protocol() {

    local name="$1"
    local xml="$2"

    "$scanner" client-header "$xml" "$protocol_out/$name-client-protocol.h"
    "$scanner" private-code  "$xml" "$protocol_out/$name-protocol.c"

    echo "[LOG]: generated $name"

}

if [[ $generate_protocols -eq 1 ]]; then

    generate_protocol "xdg-shell" "$protocol_dir/stable/xdg-shell/xdg-shell.xml"
    generate_protocol "pointer-constraints-unstable-v1" "$protocol_dir/unstable/pointer-constraints/pointer-constraints-unstable-v1.xml"
    generate_protocol "relative-pointer-unstable-v1" "$protocol_dir/unstable/relative-pointer/relative-pointer-unstable-v1.xml"
    generate_protocol "xdg-toplevel-icon-v1" "$protocol_dir/staging/xdg-toplevel-icon/xdg-toplevel-icon-v1.xml"
    
fi

if [[ $run_only -eq 0 ]]; then

    object_files=()
    source_files="
        ./source/main.c 
        ./source/base/base.c
        ./source/view/view.c
        ./source/config/config.c
        ./source/window/window.c
        ./source/graphics/graphics.c
    "

    includes="-L./deps/cglm -L./deps/core -I./deps/ -I./source"
    linkages="-lwayland-client -lwayland-cursor -lwayland-egl -lGL -lEGL -lGLESv2 -lrt -lcglm -lm"
    cflags=""
    compiler="gcc"
    
    run "gcc -o ./build/fast-raymarch $source_files $includes -lcore $linkages"

fi

echo

run "./build/fast-raymarch -fps"