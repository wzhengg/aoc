#!/bin/sh

set -xe

CFLAGS="-Wall -Wextra -std=c99 -O0 -ggdb"

gcc $CFLAGS -o main main.c
