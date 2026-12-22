CC = gcc
CFLAGS = -Wall

all: lib_impl1.so lib_impl2.so prog1 prog2

lib_impl1.so: lib1.c
	$(CC) -shared -fPIC lib1.c -o lib_impl1.so

lib_impl2.so: lib2.c
	$(CC) -shared -fPIC lib2.c -o lib_impl2.so

libs: lib_impl1.so lib_impl2.so

prog1: prog1.c lib_impl1.so
	$(CC) prog1.c -o prog1 -L. -l_impl1 -Wl,-rpath,. $(CFLAGS)

prog2: prog2.c
	$(CC) prog2.c -o prog2 -ldl $(CFLAGS)

run1: prog1
	./prog1

run2: prog2
	./prog2

clean:
	rm -f lib_impl1.so lib_impl2.so prog1 prog2

.PHONY: all libs run1 run2 clean