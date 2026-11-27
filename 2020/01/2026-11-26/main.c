#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define fatal(msg)								\
  do {											\
	write(STDERR_FILENO, msg, sizeof(msg)-1);	\
	exit(1);									\
  } while (0)

typedef struct {
  uint8_t *buf;
  uint64_t len;
  uint64_t off;
} Arena;

static void arena_init(Arena *arena, uint8_t *buf, uint64_t len)
{
  arena->buf = buf;
  arena->len = len;
  arena->off = 0;
}

static void *arena_alloc_align(Arena *arena, uint64_t size, uint64_t align)
{
  uintptr_t base = (uintptr_t)arena->buf;
  uintptr_t cur = base + arena->off;
  uintptr_t off = (cur + align - 1) & ~(align - 1);
  off -= base;

  if (off+size > arena->len)
	fatal("out of memory\n");

  void *p = arena->buf + off;
  arena->off = off + size;
  return memset(p, 0, size);
}

#define arena_alloc(a, t, n) (t *)arena_alloc_align(a, (n)*sizeof(t), __alignof__(t))

typedef struct {
  Arena *arena;
  uint64_t off;
} ArenaTemp;

static ArenaTemp arena_temp_begin(Arena *arena)
{
  ArenaTemp temp;
  temp.arena = arena;
  temp.off = arena->off;
  return temp;
}

static void arena_temp_end(ArenaTemp temp)
{
  temp.arena->off = temp.off;
}

typedef struct {
  int32_t *arr;
  int32_t len;
  int32_t cap;
} Numbers;

static void resize(Numbers *nums, Arena *arena)
{
  if (!nums->arr) {
	nums->cap = 1;
	nums->arr = arena_alloc(arena, int32_t, 2*nums->cap);
  } else if ((uint8_t *)nums->arr + nums->cap*sizeof(int32_t) == arena->buf + arena->off) {
	arena_alloc(arena, int32_t, nums->cap);
  } else {
	int32_t *arr = arena_alloc(arena, int32_t, 2*nums->cap);
	memcpy(arr, nums->arr, sizeof(int32_t)*nums->len);
	nums->arr = arr;
  }

  nums->cap *= 2;
}

static int *push(Numbers *nums, Arena *arena)
{
  if (nums->len >= nums->cap)
	resize(nums, arena);
  return nums->arr + nums->len++;
}

int main(void)
{
  int fd = open("input.txt", O_RDONLY);
  if (fd < 0) {
	fatal("open failed\n");
  }

  struct stat status;
  if (fstat(fd, &status) < 0) {
	fatal("fstat failed\n");
  }

  char *contents = mmap(NULL, status.st_size,
						PROT_READ|PROT_WRITE, MAP_PRIVATE, fd, 0);
  if (contents == MAP_FAILED) {
	fatal("mmap failed\n");
  }

  if (close(fd) < 0) {
	fatal("close failed\n");
  }

  uint64_t len = 1<<20; // 1MB
  uint8_t *buf = mmap(NULL, len, PROT_READ|PROT_WRITE,
					  MAP_PRIVATE|MAP_ANONYMOUS, -1, 0);
  if (buf == MAP_FAILED) {
	fatal("mmap failed\n");
  }

  Arena arena;
  arena_init(&arena, buf, len);

  Numbers nums = {0};

  int x = 0;
  for (int i = 0; i < status.st_size; ++i) {
	char c = contents[i];
	if ('0' <= c && c <= '9') {
	  x = x*10 + c-'0';
	} else {
	  *push(&nums, &arena) = x;
	  x = 0;
	}
  }

  if (munmap(contents, status.st_size) < 0) {
	fatal("munmap failed\n");
  }

  int32_t res = 0;
  for (int32_t i = 0; i < nums.len; ++i) {
	int32_t target = 2020 - nums.arr[i];
	ArenaTemp scratch = arena_temp_begin(&arena);
	uint8_t *set = arena_alloc(&arena, uint8_t, 2001);

	for (int32_t j = i+1; j < nums.len; ++j) {
	  int32_t x = nums.arr[j];
	  if (target > x && set[target - x]) {
		res = nums.arr[i] * x * (target-x);
		goto found;
	  } else {
		set[x] = 1;
	  }
	}

	arena_temp_end(scratch);
  }
 found:
  printf("%d\n", res);

  if (munmap(buf, len) < 0) {
	fatal("munmap failed\n");
  }

  return 0;
}
