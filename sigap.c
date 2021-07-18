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

#include <ap.h>

#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>

static int info;
static int loop;
static int next;
static int persist;
static int quit;

void
handle(int sig)
{
	switch (sig) {
	case SIGINFO:
		info = 1;
		break;
	case SIGINT:
		next = 1;
		break;
	case SIGQUIT:
		quit = 1;
		break;
	}
}

int
main(int argc, char *argv[])
{
	int c;
	int fd;
	int i;
	sample buf[4096];
	ssize_t wrote;
	struct ap *ap;

	while ((c = getopt(argc, argv, "lp")) != -1) {
		switch (c) {
		case 'l':
			loop = 1;
			break;
		case 'p':
			persist = 1;
			break;
		default:
			fprintf(stderr, "usage: %s [-lp] file ...\n",
			    *argv);
			return 1;
		}
	}
	argc -= optind;
	argv += optind;

	signal(SIGINFO, handle);
	signal(SIGINT, handle);
	signal(SIGQUIT, handle);

	ao_initialize();

	for (i = 0; i < argc; ++i) {
		ap = apopen((fd = open(argv[i], O_RDONLY)));
		if (ap == NULL) {
aperror:
			perror(argv[i]);
			if (persist)
				continue;
			exit(1);
		}

		info = 1;
		while (!next &&
		    (wrote = applay(ap, buf, sizeof(buf) / sizeof(*buf))) > 0) {
			if (quit) {
				apclose(ap);
				return 0;
			}
			if (info) {
				info = 0;
				puts(argv[i]);
			}
		}

		apclose(ap);
		if (loop && i + 1 == argc)
			i = 0;
		if (next)
			next = 0;
		if (wrote < 0)
			goto aperror;
	}

	ao_shutdown();
	return 0;
}
