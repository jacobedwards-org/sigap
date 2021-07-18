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

#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <string.h>

#include "ap.h"

int
sferrno(int error)
{
        switch (error) {
        case SF_ERR_MALFORMED_FILE:
        case SF_ERR_UNRECOGNISED_FORMAT:
        case SF_ERR_UNSUPPORTED_ENCODING:
                return EFTYPE;
        default:
                return 0;
        }
}

struct ap *
apopen(int fd)
{
	SF_INFO infmt;
	struct ap *ap;
	struct pollfd pfd;

	if (fd < 0) {
		errno = EBADF;
		return NULL;
	}

	ap = calloc(1, sizeof(*ap));
	if (ap == NULL)
		return NULL;

	pfd.fd = fd;
	pfd.events = POLLIN;
	if (poll(&pfd, 1, INFTIM) == -1) {
		free(ap);
		return NULL;
	}

	ap->in = sf_open_fd(fd, SFM_READ, &infmt, 0);
	if (ap->in == NULL) {
		free(ap);
		errno = sferrno(sf_error(NULL));
		return NULL;
	}

	ap->fmt.bits = sizeof(sample) * 8;
	ap->fmt.byte_format = AO_FMT_NATIVE;
	ap->fmt.channels = infmt.channels;
	ap->fmt.rate = infmt.samplerate;

	ap->out = ao_open_live(0, &ap->fmt, NULL);
	if (ap->out == NULL) {
		sf_close(ap->in);
		free(ap);
		return NULL;
	}

	return ap;
}

int
apclose(struct ap *ap)
{
	if (ap == NULL)
		return 0;
	return (!!sf_close(ap->in) + !ao_close(ap->out));
}

ssize_t
applay(struct ap *ap, sample *buf, size_t len)
{
	if (len > SSIZE_MAX) {
		errno = EINVAL;
		return 1;
	}

	len = sf_read_short(ap->in, buf, len);
	if (len == 0)
		return 0;
	if (len < 0) {
		errno = sferrno(sf_error(ap->in));
		return -1;
	}

	if (!ao_play(ap->out, (char *)buf, len * sizeof(*buf)))
		return -1;
	return len;
}

int
ap(int fd)
{
	sample buf[4096];
	ssize_t wrote;
	struct ap *ap;

	ap = apopen(fd);
	if (ap == NULL)
		return 1;

	while ((wrote = applay(ap, buf, sizeof(buf) / sizeof(*buf))) > 0)
		;
	return wrote != 0;
}
