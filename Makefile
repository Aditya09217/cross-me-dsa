CC     = gcc
CFLAGS = -Wall -Wextra -std=c99

cross_me: src/cross_me.c
	$(CC) $(CFLAGS) -o cross_me src/cross_me.c

test: cross_me
	@for t in tests/*.txt; do echo "=== $$t"; ./cross_me --brief < $$t; done

clean:
	rm -f cross_me
