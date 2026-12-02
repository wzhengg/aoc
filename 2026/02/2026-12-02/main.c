#define AOC_IMPLEMENTATION
#include "aoc.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

static int8_t m[] = {
	['o'] = 1, ['y'] = 2, ['g'] = 3,
	['b'] = 4, ['v'] = 5, ['r'] = 6
};
static uint16_t count[] = {
	['o'] = 0, ['y'] = 0, ['g'] = 0,
	['b'] = 0, ['v'] = 0, ['r'] = 0
};

static int get_dist(int from, int to)
{
	int a = from % 6;
	int b = m[to];
	int d = (6 + (b - a)) % 6;
	return d ? d : 6;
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
	uint8_t *input = mmap(0, size, PROT_READ, MAP_PRIVATE, fd, 0);
	if (input == MAP_FAILED)
		fatalf("mmap failed\n");

	if (close(fd) < 0)
		fatalf("close failed\n");

	for (size_t i = 0; i < size; ++i) {
		uint8_t c = input[i];
		if (m[c]) count[c]++;
	}

	int dist = count['r'] * 6;
	if (count['v'])
		dist += get_dist(dist, 'v') + --count['v']*6;
	if (count['b'])
		dist += get_dist(dist, 'b') + --count['b']*6;
	if (count['g'])
		dist += get_dist(dist, 'g') + --count['g']*6;
	if (count['y'])
		dist += get_dist(dist, 'y') + --count['y']*6;
	if (count['o'])
		dist += get_dist(dist, 'o') + --count['o']*6;

	printf("%d\n", dist);

	if (munmap(input, size) < 0)
		fatalf("munmap failed\n");

	return 0;
}
