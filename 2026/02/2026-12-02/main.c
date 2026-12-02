#define AOC_IMPLEMENTATION
#include "aoc.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

static int8_t m[] = {
	['r'] = 0, ['o'] = 1, ['y'] = 2, ['g'] = 3, ['b'] = 4, ['v'] = 5
};

int main(void)
{
	int fd = open("input.txt", O_RDONLY);
	if (fd < 0)
		fatalf("open failed\n");

	struct stat st;
	if (fstat(fd, &st) < 0)
		fatalf("fstat failed\n");

	size_t size = st.st_size;
	uint8_t *input = mmap(0, size, PROT_READ, MAP_PRIVATE, fd, 0);
	if (input == MAP_FAILED)
		fatalf("mmap failed\n");

	if (close(fd) < 0)
		fatalf("close failed\n");

	int dist = m['r'];
	for (size_t i = 0; i < size; ++i) {
		uint8_t c = input[i];
		if (c == 'r' || m[c]) {
			int a = dist % 6;
			int b = m[c];
			int d = (6 + (b - a)) % 6;
			if (!d) d = 6;
			dist += d;
		}
	}

	printf("%d\n", dist);

	if (munmap(input, size) < 0)
		fatalf("munmap failed\n");

	return 0;
}
