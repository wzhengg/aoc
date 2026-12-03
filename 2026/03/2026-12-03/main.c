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
			for (int rr = r; rr < N-1; ++rr) {
				for (int cc = c+1; cc < N; ++cc) {
					if (input[rr*(N+1)+cc] != '#')
						continue;
					int x = cc - c;
					int y = rr - r;
					if (rr+x >= N || c-y < 0)
						break;
					if (input[(rr+x)*(N+1)+cc-y] == '#' && input[(r+x)*(N+1)+c-y] == '#')
						count++;
				}
			}
		}
	}

	printf("%d\n", count);

	if (munmap(input, size) < 0)
		fatalf("munmap failed\n");

	return 0;
}
