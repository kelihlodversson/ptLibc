/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <arpa/inet.h>
#include <errno.h>
#include <string.h>

const struct in6_addr in6addr_any = IN6ADDR_ANY_INIT;
const struct in6_addr in6addr_loopback = IN6ADDR_LOOPBACK_INIT;

uint16_t htons(uint16_t value)
{
    uint8_t bytes[] = {value >> 8, value};
    uint16_t result;

    memcpy(&result, bytes, sizeof(result));
    return result;
}

uint32_t htonl(uint32_t value)
{
    uint8_t bytes[] = {value >> 24, value >> 16, value >> 8, value};
    uint32_t result;

    memcpy(&result, bytes, sizeof(result));
    return result;
}

uint16_t ntohs(uint16_t value)
{
    return htons(value);
}

uint32_t ntohl(uint32_t value)
{
    return htonl(value);
}

static int decimal_digit(char c)
{
    return c >= '0' && c <= '9';
}

static int parse_ipv4(const char *text, uint8_t bytes[4])
{
    unsigned i;

    for (i = 0; i < 4; i++) {
        unsigned value = 0;

        if (!decimal_digit(*text) || (*text == '0' && decimal_digit(text[1])))
            return 0;
        do {
            value = value * 10 + (*text++ - '0');
            if (value > 255)
                return 0;
        } while (decimal_digit(*text));
        bytes[i] = value;
        if (i < 3 && *text++ != '.')
            return 0;
    }
    return *text == '\0';
}

static int hex_digit(char c)
{
    if (decimal_digit(c))
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

static int parse_ipv6(const char *text, uint8_t bytes[16])
{
    unsigned used = 0;
    int gap = -1;

    if (*text == ':') {
        if (*++text != ':')
            return 0;
        gap = 0;
        text++;
    }

    while (*text) {
        const char *start = text;
        unsigned value = 0, digits = 0;
        int digit;

        while ((digit = hex_digit(*text)) >= 0) {
            if (++digits > 4)
                return 0;
            value = (value << 4) | digit;
            text++;
        }
        if (*text == '.') {
            if (used > 12 || !parse_ipv4(start, bytes + used))
                return 0;
            used += 4;
            break;
        }
        if (!digits || used == 16)
            return 0;
        bytes[used++] = value >> 8;
        bytes[used++] = value;
        if (!*text)
            break;
        if (*text++ != ':')
            return 0;
        if (*text == ':') {
            if (gap >= 0)
                return 0;
            gap = used;
            text++;
        } else if (!*text) {
            return 0;
        }
    }

    if (gap < 0)
        return used == 16;
    if (used == 16)
        return 0;
    memmove(bytes + gap + 16 - used, bytes + gap, used - gap);
    memset(bytes + gap, 0, 16 - used);
    return 1;
}

int inet_pton(int family, const char *text, void *address)
{
    uint8_t bytes[16];
    unsigned size;
    int parsed;

    if (family == AF_INET) {
        parsed = parse_ipv4(text, bytes);
        size = 4;
    } else if (family == AF_INET6) {
        parsed = parse_ipv6(text, bytes);
        size = 16;
    } else {
        errno = EAFNOSUPPORT;
        return -1;
    }

    if (parsed)
        memcpy(address, bytes, size);
    return parsed;
}

static char *format_ipv4(char *out, const uint8_t bytes[4])
{
    unsigned i;

    for (i = 0; i < 4; i++) {
        unsigned value = bytes[i];

        if (i)
            *out++ = '.';
        if (value >= 100)
            *out++ = '0' + value / 100;
        if (value >= 10)
            *out++ = '0' + value / 10 % 10;
        *out++ = '0' + value % 10;
    }
    return out;
}

static char *format_hex_word(char *out, uint16_t word)
{
    static const char digits[] = "0123456789abcdef";
    unsigned shift = 12;

    while (shift && !(word >> shift))
        shift -= 4;
    for (;;) {
        *out++ = digits[(word >> shift) & 15];
        if (!shift)
            return out;
        shift -= 4;
    }
}

static char *format_ipv6(char *out, const uint8_t bytes[16])
{
    static const uint8_t mapped_prefix[12] = {[10] = 0xff, [11] = 0xff};
    char *start = out;
    uint16_t words[8];
    unsigned first_zero = 0, zero_count = 0, i;

    if (!memcmp(bytes, mapped_prefix, sizeof(mapped_prefix))) {
        memcpy(out, "::ffff:", 7);
        return format_ipv4(out + 7, bytes + 12);
    }
    for (i = 0; i < 8; i++)
        words[i] = ((uint16_t)bytes[2 * i] << 8) | bytes[2 * i + 1];

    for (i = 0; i < 8;) {
        unsigned first = i;

        if (words[i]) {
            i++;
            continue;
        }
        while (i < 8 && !words[i])
            i++;
        if (i - first > zero_count) {
            first_zero = first;
            zero_count = i - first;
        }
    }

    for (i = 0; i < 8;) {
        if (zero_count >= 2 && i == first_zero) {
            *out++ = ':';
            *out++ = ':';
            i += zero_count;
        } else {
            if (out != start && out[-1] != ':')
                *out++ = ':';
            out = format_hex_word(out, words[i++]);
        }
    }
    return out;
}

const char *inet_ntop(int family, const void *address, char *text, socklen_t size)
{
    char buffer[INET6_ADDRSTRLEN], *end;
    size_t length;

    if (family == AF_INET) {
        end = format_ipv4(buffer, address);
    } else if (family == AF_INET6) {
        end = format_ipv6(buffer, address);
    } else {
        errno = EAFNOSUPPORT;
        return NULL;
    }

    length = end - buffer + 1;
    if (length > size) {
        errno = ENOSPC;
        return NULL;
    }
    *end = '\0';
    memcpy(text, buffer, length);
    return text;
}
