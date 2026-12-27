#!/bin/zsh
# Linux: cpptrace has C++20 module sources, which the Unix Makefiles generator can't build
generator=()
if [[ "$(uname)" == "Linux" ]]; then
    generator=(-G Ninja)
fi
rm -rf build && mkdir build && cd build && cmake "${generator[@]}" ..
