check:
	cc -Wall -Wextra -Werror -Isrc tests/ro_test.c src/ro.c -o /tmp/q2-diamond-crush-ro-test
	/tmp/q2-diamond-crush-ro-test
	cc -Wall -Wextra -Werror -Isrc tests/bejeweled_test.c src/ro.c -o /tmp/q2-diamond-crush-palette-test
	/tmp/q2-diamond-crush-palette-test
preview:
	mkdir -p build
	cc -Wall -Wextra -Werror -Isrc tools/plane-preview.c src/ro.c -o build/plane-preview
.PHONY: check preview
