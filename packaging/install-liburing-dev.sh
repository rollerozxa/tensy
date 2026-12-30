#!/bin/bash -eu

if [ "$1" = "x86_64" ]; then
    arch="amd64"
elif [ "$1" = "aarch64" ]; then
    arch="arm64"
else
    echo "Unsupported architecture: $1"
    exit 1
fi

cd /tmp

wget https://dl.principia-web.se/deps/linux/liburing-dev_2.9-1_${arch}.deb

dpkg-deb -x liburing-dev_2.9-1_${arch}.deb /
