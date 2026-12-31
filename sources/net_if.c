/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <errno.h>
#include <limits.h>
#include <mint/mintbind.h>
#include <net/if.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

enum { IP_IF_GET = 0x4950, IP_IF_NEXT = 0x4952, IP_IF_VERSION = 1 };

/* Match version one of ptOS include/ip_interface_abi.h. These queries use
 * the native byte order and leave the addresses as network-order bytes. */
struct ip_if_config {
    uint16_t version, size;
    uint32_t id, flags;
    uint16_t mtu;
    int16_t unit;
    char name[16];
    uint8_t ipv4[4], mask[4], gateway[4], ipv6[16], link_local[16];
};

_Static_assert(sizeof(struct ip_if_config) == 76, "IP interface control size");
_Static_assert(offsetof(struct ip_if_config, id) == 4, "IP interface ID offset");
_Static_assert(offsetof(struct ip_if_config, unit) == 14, "IP interface unit offset");
_Static_assert(offsetof(struct ip_if_config, name) == 16, "IP interface name offset");

static int format_name(const struct ip_if_config *config, char name[IF_NAMESIZE])
{
    const char *end = memchr(config->name, 0, sizeof(config->name));
    char last;
    int length;

    if (!end || end == config->name || config->unit < 0)
        return EIO;
    last = end[-1];
    /* XIF reserves ':'. It disambiguates names that end in a digit. */
    length = snprintf(name, IF_NAMESIZE, last >= '0' && last <= '9' ? "%s:%u" : "%s%u",
                      config->name, (unsigned int)config->unit);
    return length > 0 && length < IF_NAMESIZE ? 0 : EIO;
}

unsigned int if_nametoindex(const char *name)
{
    struct ip_if_config config = {.version = IP_IF_VERSION, .size = sizeof(config)};
    char entry[IF_NAMESIZE];
    __ptos_fd_t fd;
    unsigned int index = 0;
    int error;

    if (!name || !*name || strnlen(name, IF_NAMESIZE) == IF_NAMESIZE) {
        errno = ENODEV;
        return 0;
    }
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0)
        return 0;
    for (;;) {
        uint32_t cursor = config.id;
        long result = Fcntl(fd, (long)&config, IP_IF_NEXT);

        if (result < 0) {
            error = -result;
            break;
        }
        error = config.id > cursor ? format_name(&config, entry) : EIO;
        if (error)
            break;
        if (strcmp(name, entry))
            continue;
#if UINT_MAX < UINT32_MAX
        if (config.id > UINT_MAX) {
            error = EOVERFLOW;
            break;
        }
#endif
        index = (unsigned int)config.id;
        break;
    }
    close(fd);
    if (!index)
        errno = error;
    return index;
}

char *if_indextoname(unsigned int index, char *name)
{
    struct ip_if_config config = {.version = IP_IF_VERSION, .size = sizeof(config), .id = index};
    char entry[IF_NAMESIZE];
    __ptos_fd_t fd;
    long result;
    int error;

    if (!index || !name) {
        errno = !name ? EFAULT : ENXIO;
        return NULL;
    }
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0)
        return NULL;
    result = Fcntl(fd, (long)&config, IP_IF_GET);
    close(fd);
    if (result < 0) {
        errno = result == -ENODEV ? ENXIO : -result;
        return NULL;
    }
    error = config.id == index ? format_name(&config, entry) : EIO;
    if (error) {
        errno = error;
        return NULL;
    }
    return strcpy(name, entry);
}
