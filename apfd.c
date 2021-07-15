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
#include <sndfile.h>

#include <errno.h>
#include <string.h>

#include "config.h"

#ifdef POLL
#include <poll.h>
#endif

#define errstr (strerror(errno))

int
sferrno(SNDFILE *sf)
{
        switch (sf_error(sf)) {
        case SF_ERR_MALFORMED_FILE:
        case SF_ERR_UNRECOGNISED_FORMAT:
        case SF_ERR_UNSUPPORTED_ENCODING:
                return EFTYPE;
        default:
                return 0;
        }
}

int
aosf(SNDFILE *sf, ao_device *ao)
{
	sf_count_t len;
	short buf[1024];

	while ((len = sf_read_short(sf, buf, sizeof(buf) / sizeof(*buf))) > 0) {
		if (!ao_play(ao, (char *)buf, len * sizeof(*buf)))
			return 1;
	}

	return len != 0;
}

char *
apfd(int fd)
{
	SF_INFO sfinfo;
	SNDFILE *sf;
	ao_device *dev;
	ao_sample_format aofmt;
	char *status;
#ifdef POLL
	struct pollfd pfd;

	if (fd < 0)
		return strerror(EBADF);

	pfd.fd = fd;
	pfd.events = POLLIN;
	if (poll(&pfd, 1, INFTIM) == -1)
		return errstr;
#endif

	sf = sf_open_fd(fd, SFM_READ, &sfinfo, 0);
	if (sf == NULL)
		return strerror(sferrno(NULL));

	memset(&aofmt, 0, sizeof(aofmt));
	aofmt.bits = sizeof(short) * 8;
	aofmt.byte_format = AO_FMT_NATIVE;
	aofmt.channels = sfinfo.channels;
	aofmt.rate = sfinfo.samplerate;

	dev = ao_open_live(0, &aofmt, NULL);
	if (dev == NULL) {
		sf_close(sf);
		return "unable to open audio output";
	}

	status = NULL;
	if (aosf(sf, dev))
		status = errstr;
	if (sf_close(sf))
		status = "unable to close sound file";
	if (!ao_close(dev))
		status = "unable to close audio output";

	return status;
}
