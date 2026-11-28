#!/bin/sh

set -xe

CFLAGS="-Wall -Wextra -std=c99 -O2"

gcc $CFLAGS -o main main.c
