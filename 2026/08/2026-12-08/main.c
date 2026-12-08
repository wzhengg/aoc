#define AOC_IMPLEMENTATION
#include "aoc.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

static uint32_t str_parse_uint(String s)
{
	uint32_t x = 0;
	for (uint64_t i = 0; i < s.size; ++i) {
		char c = s.data[i];
		if (c < '0' || c > '9') break;
		x = x*10 + c-'0';
	}
	return x;
}

static String extend_seed(String seed, uint32_t start, uint32_t len, Arena *perm, Arena scratch)
{
	String ext = {0};
	ext = str_concat(ext, seed, perm);
	for (uint32_t n = 1; ext.size < start+len; ++n) {
		String sub = str(ext.data+n-1, n);
		ext = str_concat(ext, str_reverse(sub, &scratch), perm);
	}
	return ext;
}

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

	String input = str(buf, size);
	StrPair p = {.tail = input};
	p = str_cut_sep(p.tail, STR("\n"));

	StrPair parts = str_cut_sep(p.head, STR("Seed: "));
	String seed = parts.tail;

	p = str_cut_sep(p.tail, STR("\n"));
	parts = str_cut_sep(p.head, STR("Password start: "));
	uint32_t start = str_parse_uint(parts.tail);

	p = str_cut_sep(p.tail, STR("\n"));
	parts = str_cut_sep(p.head, STR("Password length: "));
	uint32_t length = str_parse_uint(parts.tail);

	static uint8_t mem_perm[1*1024*1024];
	static uint8_t mem_temp[1*1024*1024];
	Arena arena, scratch;
	arena_init(&arena, mem_perm, sizeof(mem_perm));
	arena_init(&scratch, mem_temp, sizeof(mem_temp));

	String extended = extend_seed(seed, start, length, &arena, scratch);
	String pass = str(extended.data+start-1, length);
	printf("%.*s\n", (int)pass.size, pass.data);

	if (munmap(buf, size) < 0)
		fatalf("munmap closed\n");

	return 0;
}
