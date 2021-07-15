/* Copyright 2021 Jacob R. Edwards
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <ao/ao.h>

#include <fcntl.h>
#include <stdio.h>

#include "apfd.h"
#include "die.h"

int
main(int argc, char *argv[])
{
	char *status;

	if (argc > 2) {
		fprintf(stderr, "usage: %s [file]\n", *argv);
		return 1;
	}

	ao_initialize();
	status = apfd(open(argv[1] ? argv[1] : "/dev/stdin", O_RDONLY));
	ao_shutdown();

	if (status) {
		fprintf(stderr, "%s.\n", status);
		return 1;
	}
	return 0;
}
