CC=gcc
CFLAGS=-Wall -g

project: main.c
	$(CC) $(CFLAGS) main.c -o project

run: project
	./project

clean:
	rm -f project
