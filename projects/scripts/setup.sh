#!/usr/bin/env bash
set -e

if [ "$(id -u)" -eq 0 ]; then
    SUDO=""
else
    SUDO="sudo"
fi

echo "Installing build dependencies..."

if command -v dnf >/dev/null 2>&1; then
    $SUDO dnf install -y gcc-c++ cmake make glibc-devel sqlite-devel git
elif command -v yum >/dev/null 2>&1; then
    $SUDO yum install -y gcc-c++ cmake make glibc-devel sqlite-devel git
elif command -v apt-get >/dev/null 2>&1; then
    $SUDO apt-get update
    $SUDO apt-get install -y g++ cmake make libc6-dev libsqlite3-dev git
else
    echo "Unsupported package manager. Install g++, cmake, make, pthread development headers and SQLite3 development headers manually."
    exit 1
fi

if [ ! -f /usr/include/pthread.h ]; then
    echo "pthread.h not found. Install glibc-devel or libc6-dev."
    exit 1
fi

if [ ! -f /usr/include/sqlite3.h ]; then
    echo "sqlite3.h not found. Install sqlite-devel or libsqlite3-dev."
    exit 1
fi

echo "Build dependencies are installed."
g++ --version | head -n 1
cmake --version | head -n 1
