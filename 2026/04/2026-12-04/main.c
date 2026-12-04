#define AOC_IMPLEMENTATION
#include "aoc.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct {
	char  *data;
	size_t size;
} String;

static String str(char *data, size_t size)
{
	return (String){.data = data, .size = size};
}

static String cat(String a, String b, Arena *arena)
{
	String s = {0};
	s.size = a.size + b.size;
	s.data = arena_resize_align(arena, a.data, a.size, s.size, __alignof(char));
	memcpy(s.data+a.size, b.data, b.size);
	return s;
}

typedef struct {
	String a;
	String b;
} Pair;

static Pair cut(String s, char sep)
{
	size_t i = 0;
	while (i < s.size && s.data[i] != sep)
		i++;
	Pair p = {0};
	p.a = str(s.data, i);
	if (i < s.size-1)
		p.b = str(s.data+i+1, s.size-i-1);
	return p;
}

static int is_repeating_seq(String s, String seq)
{
	for (size_t i = 0; i < seq.size; ++i) {
		if (seq.data[i] == '?') {
			char c = 0;
			for (size_t j = i; j < s.size; j += seq.size) {
				if (s.data[j] == '?')
					continue;
				if (!c)
					c = s.data[j];
				else if (s.data[j] != c)
					return 0;
			}
		} else {
			for (size_t j = i; j < s.size; j += seq.size) {
				if (s.data[j] != seq.data[i] && s.data[j] != '?')
					return 0;
			}
		}
	}
	return 1;
}

static int get_fewest_instructions(String s)
{
	size_t len;
	for (len = 1; len <= s.size; ++len) {
		String seq = {s.data, len};
		if (is_repeating_seq(s, seq))
			break;
	}
	return len;
}

static uint8_t mem[32*1024*1024];

int main(void)
{
	int fd = open("input.txt", O_RDONLY);
	if (fd < 0)
		fatalf("open failed\n");

	struct stat st;
	if (fstat(fd, &st) < 0)
		fatalf("fstat failed\n");

	size_t size = st.st_size;
	char *buf = mmap(0, size, PROT_READ, MAP_PRIVATE, fd, 0);
	if (buf == MAP_FAILED)
		fatalf("mmap failed\n");

	if (close(fd) < 0)
		fatalf("close failed\n");

	Arena arena;
	arena_init(&arena, mem, sizeof(mem));

	String barcode = {0};
	String input = {buf, size};
	Pair pair = {.b = input};
	while (pair.b.size) {
		pair = cut(pair.b, '\n');
		barcode = cat(barcode, pair.a, &arena);
	}

	int res = get_fewest_instructions(barcode);
	printf("%d\n", res);

	if (munmap(buf, size) < 0)
		fatalf("munmap failed\n");

	return 0;
}
