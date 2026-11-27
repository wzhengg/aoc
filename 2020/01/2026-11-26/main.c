#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <stdio.h>
#include <stdlib.h>

#define NMAX 2000
static unsigned char set[NMAX+1];

int main(void)
{
  int fd = open("input.txt", O_RDONLY);
  if (fd < 0) {
	exit(1);
  }

  struct stat status;
  if (fstat(fd, &status) < 0) {
	exit(1);
  }

  char *contents = mmap(NULL, status.st_size,
			 PROT_READ|PROT_WRITE, MAP_PRIVATE, fd, 0);
  if (contents == MAP_FAILED) {
	exit(1);
  }

  if (close(fd) < 0) {
	exit(1);
  }

  int x = 0;
  int res = 0;
  for (int i = 0; i < status.st_size; ++i) {
	char c = contents[i];
	if ('0' <= c && c <= '9') {
	  x = x*10 + c-'0';
	} else if (set[2020 - x]) {
	  res = x * (2020 - x);
	  break;
	} else {
	  set[x] = 1;
	  x = 0;
	}
  }

  printf("%d\n", res);

  if (munmap(contents, status.st_size) < 0) {
	exit(1);
  }

  return 0;
}
