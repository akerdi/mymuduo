#!/bin/bash

set -e

if [ ! -d `pwd`/build ]; then
    mkdir -p `pwd`/build
fi

# build

cd `pwd`/build \
    && cmake .. -DCMAKE_BUILD_TYPE=Debug -G Ninja \
    && ninja
