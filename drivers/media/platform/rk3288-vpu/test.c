#include <stdio.h>
#include <stdint.h>

struct test
{
	uint32_t a;
	uint8_t b;
};

main()
{
	printf("%lx\n", sizeof(struct test));
}
