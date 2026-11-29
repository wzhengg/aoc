#define AOC_IMPLEMENTATION
#include "aoc.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#define ROWS 323
#define COLS 31

static uint64_t count_trees(char *buf, int right, int down)
{
	uint64_t count = 0;

	int r = 0;
	int c = 0;
	while (r < ROWS) {
		r += down;
		c = (c + right) % COLS;
		if (buf[r*(COLS+1)+c] == '#')
			count++;
	}

	return count;
}

int main(void)
{
	int fd = open("input.txt", O_RDONLY);
	if (fd < 0)
		fatalf("open failed\n");

	struct stat st;
	if (fstat(fd, &st) < 0)
		fatalf("fstat failed\n");

	char *buf = mmap(0, st.st_size, PROT_READ|PROT_WRITE,
						MAP_PRIVATE, fd, 0);
	if (buf == MAP_FAILED)
		fatalf("mmap failed\n");

	if (close(fd) < 0)
		fatalf("close failed\n");

	uint64_t trees = count_trees(buf, 1, 1);
	trees *= count_trees(buf, 3, 1);
	trees *= count_trees(buf, 5, 1);
	trees *= count_trees(buf, 7, 1);
	trees *= count_trees(buf, 1, 2);

	printf("%lu\n", trees);

	if (munmap(buf, st.st_size) < 0)
		fatalf("munmap failed\n");

	return 0;
}
