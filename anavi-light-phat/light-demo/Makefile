CC=gcc
CFLAGS=-Wall -Wextra
LDLIBS=-lgpiod

demo: demo.c
	$(CC) -o $@ $< $(CFLAGS) $(LDLIBS)

.PHONY: clean

clean:
	rm -f demo
