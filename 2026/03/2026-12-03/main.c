#define AOC_IMPLEMENTATION
#include "aoc.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#define N 141

int main(void)
{
	int fd = open("input.txt", O_RDONLY);
	if (fd < 0)
		fatalf("open failed\n");

	struct stat st;
	if (fstat(fd, &st) < 0)
		fatalf("fstat failed\n");

	size_t size = st.st_size;
	char *input = mmap(0, size, PROT_READ, MAP_PRIVATE, fd, 0);
	if (input == MAP_FAILED)
		fatalf("mmap failed\n");

	if (close(fd) < 0)
		fatalf("close failed\n");

	int count = 0;
	for (int r = 0; r < N-1; ++r) {
		for (int c = 0; c < N-1; ++c) {
			if (input[r*(N+1)+c] != '#')
				continue;
			for (int x = c+1; x < N; ++x) {
				if (input[r*(N+1)+x] != '#')
					continue;
				int s = x - c;
				if (r+s >= N)
					break;
				if (input[(r+s)*(N+1)+c] == '#' && input[(r+s)*(N+1)+x] == '#')
					count++;
			}
		}
	}

	printf("%d\n", count);

	if (munmap(input, size) < 0)
		fatalf("munmap failed\n");

	return 0;
}
