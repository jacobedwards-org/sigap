# Copyright 2021 Jacob R. Edwards

cc = tcc
cflags = -Wall -Wno-write-strings -static
ldlibs = -lc -lsndfile -lao
prefix = /usr/local
manprefix = $prefix/man

name = sigap
src = apfd.c main.c die.c
obj = ${src:%.c=%.o}

all:V: $name

%.o: %.c
	$cc $cppflags $cflags -c -o $stem.o $stem.c

$name: $obj
	$cc $ldflags -o $target $prereq $ldlibs

clean:V:
	rm -f $name $obj

install:V: $name
	cp -f $name $prefix/bin
	cp -f $name.1 $manprefix/man1

uninstall:V:
	rm -f $prefix/bin/$name
	rm -f $manprefix/man1/$name.1
