#include <ao/ao.h>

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

static int persist;

void
signals(void (*func)(int))
{
	signal(SIGCHLD, func);
	signal(SIGINFO, func);
	signal(SIGINT, func);
}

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

	signals(SIG_DFL);
	if ((status = apfd(open(path, O_RDONLY)))) {
		fprintf(stderr, "%s: %s.\n", path, status);
		_exit(1);
	}
	_exit(0);
}

int
main(int argc, char *argv[])
{
	int c;
	int i;

	while ((c = getopt(argc, argv, "p")) != -1) {
		switch (c) {
		case 'p':
			persist = 1;
			break;
		default:
			fprintf(stderr, "usage: %s [-p] [file ...]\n", *argv);
			return 1;
		}
	}
	argc -= optind;
	argv += optind;

	ao_initialize();
	signals(handle);

	for (i = 0; i < argc && (persist || player.status == 0); ++i) {
		if (play(argv[i]))
			die(argv[i]);
		while (player.state != OFF)
			pause();
	}

	ao_shutdown();
	return player.status;
}
