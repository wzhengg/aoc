#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define between(x, a, b) ((a) <= (x) && (x) <= (b))

static void fatalf(const char *restrict fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	vfprintf(stderr, fmt, args);
	va_end(args);
	exit(1);
}

typedef struct {
  uint8_t *data;
  uint64_t size;
} String;

static int is_digit(uint8_t c)
{
	return between(c, '0', '9');
}

static int is_alpha(uint8_t c)
{
	return between(c, 'a', 'z');
}

typedef struct {
  uint8_t *buf;
  uint64_t len;
  uint64_t pos;
} Parser;

static void parser_init(Parser *p, uint8_t *buf, uint64_t len)
{
	p->buf = buf;
	p->len = len;
	p->pos = 0;
}

static int parser_eof(Parser *p)
{
	return p->pos >= p->len;
}

static uint8_t peek_char(Parser *p)
{
	uint8_t c = 0;
	if (!parser_eof(p))
	  c = p->buf[p->pos];
	return c;
}

static uint8_t parse_char(Parser *p)
{
	uint8_t c = peek_char(p);
	if (c)
	  p->pos++;
	return c;
}

static uint64_t parse_number(Parser *p)
{
	uint64_t x = 0;
	while (!parser_eof(p) && is_digit(p->buf[p->pos])) {
	  x = x*10 + p->buf[p->pos]-'0';
	  p->pos += 1;
	}
	return x;
}

static String parse_word(Parser *p)
{
	String s = {0};

	uint64_t start = p->pos;
	while (is_alpha(peek_char(p)))
	  parse_char(p);
	if (p->pos != start) {
	  s.data = p->buf + start;
	  s.size = p->pos - start;
	}

	return s;
}

static void expect_char(Parser *p, char c)
{
	if (parser_eof(p))
	  fatalf("expected '%c', got eof\n", c);
	if (p->buf[p->pos] != c)
	  fatalf("expected '%c', got '%c'\n", c, p->buf[p->pos]);
	p->pos += 1;
}

int main(void)
{
	int fd = open("input.txt", O_RDONLY);
	if (fd < 0)
	  fatalf("open failed\n");

	struct stat st;
	if (fstat(fd, &st) < 0)
	  fatalf("fstat failed\n");

	uint8_t *input = mmap(NULL, st.st_size, PROT_READ|PROT_WRITE,
						  MAP_PRIVATE, fd, 0);
	if (input == MAP_FAILED)
	  fatalf("mmap failed\n");

	if (close(fd) < 0)
	  fatalf("close failed\n");

	Parser parser = {0};
	parser_init(&parser, input, st.st_size);

	uint64_t res = 0;

	while (!parser_eof(&parser)) {
	  uint64_t a = parse_number(&parser);
	  expect_char(&parser, '-');
	  uint64_t b = parse_number(&parser);
	  expect_char(&parser, ' ');
	  uint8_t c = parse_char(&parser);
	  expect_char(&parser, ':');
	  expect_char(&parser, ' ');
	  String s = parse_word(&parser);
	  expect_char(&parser, '\n');

	  if (a == 0 || b == 0 || a > s.size || b > s.size)
		  continue;
	  a--;
	  b--;

	  if ((s.data[a] == c || s.data[b] == c) && s.data[a] != s.data[b])
		  res++;
	}

	printf("%lu\n", res);

	if (munmap(input, st.st_size) < 0)
	  fatalf("munmap failed\n");

	return 0;
}
