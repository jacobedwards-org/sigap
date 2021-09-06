# Copyright 2021 Jacob R. Edwards

cc = tcc
cflags = -Wall -Wno-write-strings
cppflags = -I/usr/local/include -I./libap
ldflags = -L/usr/local/lib -L./libap
ldlibs = -lsndfile -lao libap/libap.a

prefix = /usr/local
manprefix = $prefix/man

prog = ap sigap

all:V: $prog

%.o: %.c
	$cc $cflags $cppflags -c -o $stem.o $stem.c

libap/ap.o: libap/ap.c libap/ap.h

libap/libap.a: libap/ap.o
	ar rcs $target $newprereq

$prog: libap/libap.a ${prog:%=%.o} 
	for name in $target
	do
		$cc $cflags $ldflags -o $name $name.o $ldlibs 
	done

clean:V:
	rm -f $prog libap/libap.a libap/ap.o

install:V: libap/libap.a $names
	cp -f $prog $prefix/bin
	cp -f libap/ap.h $prefix/include
	for name in $prog
	do
		cp -f $name $prefix/bin
		cp -f $name.1 $manprefix/man1
	done

uninstall:V:
	rm -f $prefix/lib/libap.a $prefix/include/ap.h
	for name in $prog
	do
		rm -f $prefix/bin/$name
		rm -f $manprefix/man1/$name.1
	done
