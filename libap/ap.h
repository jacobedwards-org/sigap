#ifndef _LIBAP_H_
#define _LIBAP_H_

#include <ao/ao.h>
#include <sndfile.h>

struct ap {
	SNDFILE *in;
	ao_device *out;
	ao_sample_format fmt;
};

typedef short sample;

struct ap	*apopen(int);
int	apclose(struct ap *);
ssize_t	applay(struct ap *, sample *, size_t);
int	ap(int);

#endif /* _LIBAP_H_ */
