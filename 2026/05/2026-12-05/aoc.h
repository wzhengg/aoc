#ifndef AOC_H
#define AOC_H

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ARRAYCOUNT(a) (sizeof(a) / sizeof(*(a)))

#define MIN(x, y) ((x) < (y) ? (x) : (y))
#define MAX(x, y) ((x) > (y) ? (x) : (y))

void fatalf(const char *restrict fmt, ...);

typedef struct {
	uint8_t *buf;
	uint64_t len;
	uint64_t off;
} Arena;

void arena_init(Arena *arena, uint8_t *buf, uint64_t len);
void *arena_alloc_align(Arena *arena, uint64_t size, uint64_t align);
#define arena_alloc(a, T, n) (T *)arena_alloc_align(a, (n)*sizeof(T), __alignof__(T))
void *arena_resize_align(Arena *arena, void *ptr, uint64_t old_size, uint64_t new_size, uint64_t align);

typedef struct {
	Arena *arena;
	uint64_t off;
} ArenaTemp;

ArenaTemp arena_temp_begin(Arena *arena);
void arena_temp_end(ArenaTemp temp);

#endif // AOC_H

// IMPLEMENTATION

#ifdef AOC_IMPLEMENTATION

void fatalf(const char *restrict fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	vfprintf(stderr, fmt, args);
	va_end(args);
	exit(1);
}

void arena_init(Arena *arena, uint8_t *buf, uint64_t len)
{
	arena->buf = buf;
	arena->len = len;
	arena->off = 0;
}

void *arena_alloc_align(Arena *arena, uint64_t size, uint64_t align)
{
	uintptr_t base = (uintptr_t)arena->buf;
	uintptr_t cur = base + arena->off;
	uintptr_t off = (cur + align - 1) & ~(align - 1);
	off -= base;

	if (off+size > arena->len)
		fatalf("out of memory\n");

	void *p = arena->buf + off;
	arena->off = off + size;
	return memset(p, 0, size);
}

void *arena_resize_align(Arena *arena, void *ptr, uint64_t old_size, uint64_t new_size, uint64_t align)
{
	// assume align is the same as for the original allocation

	// pointer arithmetic on NULL is undefined
	if (!ptr || !old_size)
		return arena_alloc_align(arena, new_size, align);

	uint8_t *old = ptr;

	// old is out of bounds of arena buffer
	if (old < arena->buf || old >= arena->buf+arena->len)
		*(int *)0 = 0; // we have assert at home

	void *new = ptr;
	if (old+old_size != arena->buf+arena->off) {
		new = arena_alloc_align(arena, new_size, align);
		memmove(new, old, MIN(old_size, new_size));
	} else if (new_size <= old_size) {
		uint64_t diff = old_size - new_size;
		arena->off -= diff;
	} else {
		uint64_t size = new_size - old_size;
		arena_alloc_align(arena, size, align);
	}

	return new;
}

ArenaTemp arena_temp_begin(Arena *arena)
{
	ArenaTemp temp;
	temp.arena = arena;
	temp.off = arena->off;
	return temp;
}

void arena_temp_end(ArenaTemp temp)
{
	temp.arena->off = temp.off;
}

#endif
