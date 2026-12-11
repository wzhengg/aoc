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

void da_grow(void *da, uint64_t size, uint64_t align, Arena *arena);
#define da_push(da, arena)												\
	((da)->len >= (da)->cap ?											\
	 (da_grow(da, sizeof(*(da)->arr), __alignof__(*(da)->arr), arena),	\
	  (da)->arr + (da)->len++) :										\
	 ((da)->arr + (da)->len++))

#define sll_pushback(head, tail, node)			\
	((head) == 0 ?								\
	 ((head) = (tail) = (node)) :				\
	 ((tail)->next = (node), (tail) = (node)))

#define sll_popfront(head, tail)				\
	((head) == (tail) ?							\
	 ((head) = (tail) = 0) :					\
	 ((head) = (head)->next))

typedef struct {
	char  *data;
	size_t size;
} String;

String str(char *data, size_t size);
#define STR(s) str(s, sizeof(s)-1)
int str_eq(String a, String b);
String str_concat(String a, String b, Arena *arena);
String str_reverse(String s, Arena *arena);

typedef struct {
	String head;
	String tail;
} StrPair;

StrPair str_cut_set(String s, String set);
StrPair str_cut_sep(String s, String sep);

typedef struct {
	String  *arr;
	uint64_t len;
	uint64_t cap;
} Strings;

Strings str_split(String s, String set, Arena *arena);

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

void da_grow(void *da, uint64_t size, uint64_t align, Arena *arena)
{
	struct {
		void    *arr;
		uint64_t len;
		uint64_t cap;
	} tmp;
	memcpy(&tmp, da, sizeof(tmp));
	tmp.cap = tmp.cap ? tmp.cap : 1;
	tmp.arr = arena_resize_align(arena, tmp.arr, tmp.cap*size, 2*tmp.cap*size, align);
	tmp.cap *= 2;
	memcpy(da, &tmp, sizeof(tmp));
}

String str(char *data, size_t size)
{
	return (String){.data = data, .size = size};
}

int str_eq(String a, String b)
{
	return a.size == b.size && !memcmp(a.data, b.data, a.size);
}

int str_contains(String s, String sub)
{
	for (size_t i = 0; i+sub.size <= s.size; ++i)
		if (str_eq(str(s.data+i, sub.size), sub))
			return 1;
	return 0;
}

String str_concat(String a, String b, Arena *arena)
{
	String s = {0};
	s.size = a.size + b.size;
	s.data = arena_resize_align(arena, a.data, a.size, s.size, __alignof__(*a.data));
	memmove(s.data+a.size, b.data, b.size);
	return s;
}

String str_reverse(String s, Arena *arena)
{
	char *data = arena_alloc_align(arena, s.size, __alignof__(*s.data));
	memcpy(data, s.data, s.size);
	for (uint64_t l = 0, r = s.size-1; l < r; ++l, --r) {
		char tmp = data[l];
		data[l] = data[r];
		data[r] = tmp;
	}
	return str(data, s.size);
}

StrPair str_cut_set(String s, String set)
{
	size_t i;
	int found = 0;
	for (i = 0; i < s.size; ++i) {
		for (size_t j = 0; j < set.size; ++j) {
			if (s.data[i] == set.data[j]) {
				found = 1;
				break;
			}
		}
		if (found) break;
	}
	StrPair p = {.head = str(s.data, i)};
	if (i < s.size-1)
		p.tail = str(s.data+i+1, s.size-i-1);
	return p;
}

StrPair str_cut_sep(String s, String sep)
{
	size_t i;
	int found = 0;
	for (i = 0; i+sep.size <= s.size; ++i) {
		if (str_eq(str(s.data+i, sep.size), sep)) {
			found = 1;
			break;
		}
	}
	StrPair p = {0};
	if (found) {
		if (i > 0)
			p.head = str(s.data, i);
		if (i+sep.size < s.size)
			p.tail = str(s.data+i+sep.size, s.size-i-sep.size);
	} else {
		p.head = s;
	}
	return p;
}

Strings str_split(String s, String set, Arena *arena)
{
	Strings list = {0};
	StrPair p = {.tail = s};
	while (p.tail.size) {
		p = str_cut_set(p.tail, set);
		*da_push(&list, arena) = p.head;
	}
	return list;
}

#endif
