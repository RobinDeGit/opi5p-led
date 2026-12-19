// SPDX-License-Identifier: GPL-2.0
#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>
#include "led_ioctl.h"

static int set_led(int fd, __u32 state)
{
	return ioctl(fd, LED_SET, &state);
}

int main(int argc, char **argv)
{
	const char *path = "/dev/opi5p-led";
	const struct timespec delay = { .tv_nsec = 300000000 };
	__u32 state;
	int fd, rc = 0;
	long count = 0;
	char *end;

	if (argc == 3 && !strcmp(argv[1], "blink")) {
		count = strtol(argv[2], &end, 10);
		if (*end || count < 1 || count > 1000)
			goto usage;
	} else if (argc != 2 || (strcmp(argv[1], "get") &&
		   strcmp(argv[1], "on") && strcmp(argv[1], "off"))) {
		goto usage;
	}

	fd = open(path, O_RDWR);
	if (fd < 0) {
		perror(path);
		return 1;
	}

	if (count) {
		for (long i = 0; i < count; i++) {
			if (set_led(fd, 1) || nanosleep(&delay, NULL) ||
			    set_led(fd, 0) || nanosleep(&delay, NULL)) {
				perror("blink");
				(void)set_led(fd, 0);
				close(fd);
				return 1;
			}
		}
	} else if (!strcmp(argv[1], "get")) {
		rc = ioctl(fd, LED_GET, &state);
		if (!rc)
			puts(state ? "on" : "off");
	} else {
		rc = set_led(fd, !strcmp(argv[1], "on"));
	}
	if (rc < 0)
		perror("ioctl");
	close(fd);
	return rc < 0;

usage:
	fprintf(stderr, "Usage: %s on|off|get|blink COUNT (1..1000)\n", argv[0]);
	return 2;
}
