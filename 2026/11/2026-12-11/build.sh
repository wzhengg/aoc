#!/bin/sh

set -xe

CFLAGS="-Wall -Wextra -std=c99 -O0 -ggdb"
LIBS="-lm"

gcc $CFLAGS $LIBS -o main main.c
