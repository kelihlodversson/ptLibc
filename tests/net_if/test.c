/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <errno.h>
#include <net/if.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static const struct {
    uint32_t index;
    int16_t unit;
    const char *name;
} interfaces[] = {
    {1, 0, "vnet"}, {7, 23, "vnet"}, {18, 3, "tap9"},
    {29, 32767, "abcdef012345678"},
};
static int opened, closes, failure;

int socket(int family, int type, int protocol)
{
    assert(!opened && family == AF_INET && type == SOCK_DGRAM && protocol == 0);
    if (failure == EAFNOSUPPORT) {
        errno = failure;
        return -1;
    }
    opened = 1;
    return 70000;
}

int close(int fd)
{
    assert(opened && fd == 70000);
    opened = 0;
    closes++;
    return 0;
}

long Fcntl(int32_t fd, long argument, unsigned short command)
{
    char *config = (char *)argument;
    uint16_t version, size;
    uint32_t cursor;
    unsigned i;

    assert(opened && fd == 70000);
    assert(command == 0x4950 || command == 0x4952);
    memcpy(&version, config, sizeof(version));
    memcpy(&size, config + 2, sizeof(size));
    memcpy(&cursor, config + 4, sizeof(cursor));
    assert(version == 1 && size == 76);
    if (failure == ENOSYS)
        return -ENOSYS;
    if (failure == EIO)
        return 0; /* Broken kernel response with no cursor progress. */
    for (i = 0; i < sizeof(interfaces) / sizeof(*interfaces); i++) {
        if (command == 0x4950 ? interfaces[i].index == cursor : interfaces[i].index > cursor) {
            memcpy(config + 4, &interfaces[i].index, 4);
            memcpy(config + 14, &interfaces[i].unit, 2);
            memset(config + 16, 0, 16);
            strcpy(config + 16, interfaces[i].name);
            return 0;
        }
    }
    return -ENODEV;
}

int main(void)
{
    char name[IF_NAMESIZE];
    const char longest[] = "abcdef012345678:32767";

    assert(if_nametoindex("vnet0") == 1 && if_nametoindex("vnet23") == 7);
    assert(if_nametoindex("tap9:3") == 18 && if_nametoindex(longest) == 29);
    assert(if_indextoname(7, name) == name && !strcmp(name, "vnet23"));
    assert(if_indextoname(29, name) == name && !strcmp(name, longest));
    assert(if_nametoindex("tap93") == 0 && errno == ENODEV);
    assert(if_indextoname(5, name) == NULL && errno == ENXIO && !strcmp(name, longest));
    assert(if_indextoname(0, name) == NULL && errno == ENXIO && !strcmp(name, longest));
    assert(if_nametoindex("") == 0 && errno == ENODEV);
    assert(if_nametoindex("abcdef012345678:3276799") == 0 && errno == ENODEV);
    assert(closes == 8 && !opened);

    failure = ENOSYS;
    assert(if_nametoindex("vnet0") == 0 && errno == ENOSYS);
    assert(if_indextoname(1, name) == NULL && errno == ENOSYS);
    failure = EAFNOSUPPORT;
    assert(if_nametoindex("vnet0") == 0 && errno == EAFNOSUPPORT);
    assert(if_indextoname(1, name) == NULL && errno == EAFNOSUPPORT);
    failure = EIO;
    assert(if_nametoindex("vnet0") == 0 && errno == EIO);
    assert(closes == 11 && !opened);
    puts("BSD interface names, stable scope IDs and errors: PASS");
    return 0;
}
