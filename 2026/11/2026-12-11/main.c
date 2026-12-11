#define AOC_IMPLEMENTATION
#include "aoc.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

static int64_t str_parse_int(String s)
{
	int64_t sign = 1;
	int64_t x = 0;
	uint64_t i = 0;
	if (s.size > 0 && s.data[i] == '-') {
		sign = -1;
		i++;
	}
	for (; i < s.size; ++i) {
		char c = s.data[i];
		if (c < '0' || c > '9') break;
		x = x*10 + c-'0';
	}
	return sign * x;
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

	static uint8_t mem[10*1024];
	Arena arena;
	arena_init(&arena, mem, sizeof(mem));

	String input = str(buf, size);
	Strings lines = str_split(input, STR("\n"), &arena);

	int64_t acc = 2026;
	for (uint64_t i = 0; i < lines.len; ++i) {
		String line = lines.arr[i];
		if (str_contains(line, STR("if"))) {
			StrPair p = str_cut_sep(line, STR(" if acc "));
			p = str_cut_sep(p.tail, STR(" "));
			int64_t x = str_parse_int(p.tail);
			if ((str_eq(p.head, STR("<")) && acc >= x) || (str_eq(p.head, STR(">")) && acc <= x)) {
				continue;
			}
		}
		if (str_contains(line, STR(" + "))) {
			StrPair p = str_cut_sep(line, STR("acc = acc + "));
			acc += str_parse_int(p.tail);
		} else {
			StrPair p = str_cut_sep(line, STR("acc = "));
			acc = str_parse_int(p.tail) - acc;
		}
	}

	printf("%ld\n", acc);

	if (munmap(buf, size) < 0)
		fatalf("munmap failed\n");

	return 0;
}
