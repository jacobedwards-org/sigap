# Copyright 2021 Jacob R. Edwards

cc = tcc
cflags = -Wall -Wno-write-strings -static
ldlibs = -lc -lsndfile -lao
prefix = /usr/local
manprefix = $prefix/man

names = sigap ap
src = apfd.c die.c
libobj = ${src:%.c=%.o}
obj = ${names:%=%.o} $libobj

all:V: $names

%.o: %.c
	$cc $cppflags $cflags -c -o $stem.o $stem.c

$names: $obj
	for name in $target
	do
		$cc $ldflags -o $name $name.o $libobj $ldlibs
	done

clean:V:
	rm -f $names $obj

install:V: $names
	for name in $names
	do
		cp -f $name $prefix/bin
		cp -f $name.1 $manprefix/man1
	done

uninstall:V:
	for name in $names
	do
		rm -f $prefix/bin/$name
		rm -f $manprefix/man1/$name.1
	done
