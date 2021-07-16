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

#include <sys/wait.h>

#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>

#include "apfd.h"
#include "die.h"

enum state {
	OFF,
	STOPPED,
	RUNNING,
};

static struct player {
	char *path;
	int state;
	int status;
	pid_t pid;
} player;

static char *ap[] = { "ap", NULL };
static int loop;
static int persist;

void
handle(int sig)
{
	int status;

	switch (sig) {
	case SIGINFO:
		puts(player.path);
		break;
	case SIGINT:
		if (player.state != OFF && kill(player.pid, SIGTERM))
			perror("kill");
		break;
	case SIGCHLD:
		while ((waitpid(player.pid, &status, 0)) != -1) {
			if (WIFEXITED(status)) {
				player.state = OFF;
				player.status = WEXITSTATUS(status);
			} else if (WIFSIGNALED(status)) {
				player.state = OFF;
			} else if (WIFSTOPPED(status)) {
				player.state = STOPPED;
			} else if (WIFCONTINUED(status)) {
				player.state = RUNNING;
			}
		}
		break;
	}
}

int
play(char *path)
{
	char *status;

	player.state = RUNNING;
	player.path = path;
	player.pid = fork();
	if (player.pid != 0) {
		if (player.pid == -1)
			player.state = OFF;
		return player.pid == -1;
	}

	if (dup2(open(path, O_RDONLY), 0) == -1)
		die(path);
	execvp(*ap, ap);
	perror(*ap);
	_exit(1);
}

int
main(int argc, char *argv[])
{
	int c;
	int i;

#ifdef __OpenBSD__
	if (pledge("stdio rpath proc exec", NULL) == -1)
		die("pledge");
#endif

	while ((c = getopt(argc, argv, "e:lp")) != -1) {
		switch (c) {
		case 'e':
			*ap = optarg;
			break;
		case 'l':
			loop = 1;
			break;
		case 'p':
			persist = 1;
			break;
		default:
			fprintf(stderr, "usage: %s [-lp] [-e player] file ...\n",
			    *argv);
			return 1;
		}
	}
	argc -= optind;
	argv += optind;

	signal(SIGCHLD, handle);
	signal(SIGINFO, handle);
	signal(SIGINT, handle);

	for (i = 0; i < argc && (persist || player.status == 0);
	    i = ((loop) ? ((i + 1) % argc) : (i + 1))) {
		if (play(argv[i]))
			die(argv[i]);
		puts(player.path);
		while (player.state != OFF)
			pause();
	}

	return player.status;
}
