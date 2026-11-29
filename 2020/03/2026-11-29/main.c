#define AOC_IMPLEMENTATION
#include "aoc.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void)
{
	int fd = open("input.txt", O_RDONLY);
	if (fd < 0)
		fatalf("open failed\n");

	struct stat st;
	if (fstat(fd, &st) < 0)
		fatalf("fstat failed\n");

	uint8_t *buf = mmap(0, st.st_size, PROT_READ|PROT_WRITE,
						MAP_PRIVATE, fd, 0);
	if (buf == MAP_FAILED)
		fatalf("mmap failed\n");

	if (close(fd) < 0)
		fatalf("close failed\n");

	int c = 0;
	int trees = 0;
	for (int r = 1; r <= 323; ++r) {
		c = (c + 3) % 31;
		if (buf[r*32+c] == '#')
			trees++;
	}

	printf("%d\n", trees);

	if (munmap(buf, st.st_size) < 0)
		fatalf("munmap failed\n");

	return 0;
}
