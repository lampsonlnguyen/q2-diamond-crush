check:
	cc -Wall -Wextra -Werror -Isrc tests/ro_test.c src/ro.c -o /tmp/q2-diamond-crush-ro-test
	/tmp/q2-diamond-crush-ro-test
.PHONY: check
