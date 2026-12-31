#include <arpa/inet.h>
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

static void test_byte_order(void)
{
    uint16_t port = htons(0x1234);
    uint32_t address = htonl(0x01234567UL);
    const uint8_t port_bytes[] = {0x12, 0x34};
    const uint8_t address_bytes[] = {0x01, 0x23, 0x45, 0x67};

    assert(!memcmp(&port, port_bytes, sizeof(port_bytes)));
    assert(!memcmp(&address, address_bytes, sizeof(address_bytes)));
    assert(ntohs(port) == 0x1234);
    assert(ntohl(address) == 0x01234567UL);
}

static void test_roundtrip(int family, const char *input, const char *canonical)
{
    uint8_t bytes[16], decoded[16];
    char text[INET6_ADDRSTRLEN];
    unsigned address_size = family == AF_INET ? 4 : 16;
    socklen_t length = strlen(canonical) + 1;

    memset(bytes, 0xaa, sizeof(bytes));
    assert(inet_pton(family, input, bytes) == 1);
    if (family == AF_INET) {
        unsigned i;

        for (i = address_size; i < sizeof(bytes); i++)
            assert(bytes[i] == 0xaa);
    }
    assert(inet_ntop(family, bytes, text, length) == text);
    assert(!strcmp(text, canonical));
    assert(inet_pton(family, text, decoded) == 1);
    assert(!memcmp(bytes, decoded, address_size));

    memset(text, '?', sizeof(text));
    errno = 0;
    assert(!inet_ntop(family, bytes, text, length - 1) && errno == ENOSPC);
    assert(text[0] == '?');
}

static void test_bad_address(int family, const char *text)
{
    uint8_t address[16], original[16];

    memset(address, 0x5a, sizeof(address));
    memset(original, 0x5a, sizeof(original));
    assert(inet_pton(family, text, address) == 0);
    assert(!memcmp(address, original, sizeof(address)));
}

int main(void)
{
    static const char *const bad4[] = {
        "", "192.0.2", "192.0.2.1.", "192.0.2.1.8", "192..2.1",
        "192.0.02.1", "-1.0.1.0", "256.0.0.1", "1.0.0.256",
        "1.2.3.4444444444", " 1.2.3.4", "1.2.3.4\n", "0x7f.0.0.1",
    };
    static const char *const bad6[] = {
        "", ":", ":::1", "2001::db8::1", "2001:db8:1", "2001:db8::1:",
        ":2001:db8::1", "2001:db8::fffff", "2001:db8::g",
        "2001:db8:1:2:3:4:5:6:7", "1:2:3:4:5:6:7:8::", "::1:2:3:4:5:6:7:8",
        "192.0.2.1", "::ffff:192.0.02.1", "::ffff:192.0.2.256", "1:2:3:4:5:6:7:192.0.2.1",
        "::ffff:192.0.2.1:2", "fe80::1%vnet0", "[::1]", "::1\n",
    };
    uint8_t address[16];
    char text[INET6_ADDRSTRLEN];
    unsigned i;

    test_byte_order();
    test_roundtrip(AF_INET, "0.0.0.0", "0.0.0.0");
    test_roundtrip(AF_INET, "192.0.2.1", "192.0.2.1");
    test_roundtrip(AF_INET, "255.255.255.255", "255.255.255.255");

    test_roundtrip(AF_INET6, "::", "::");
    test_roundtrip(AF_INET6, "0:0:0:0:0:0:0:1", "::1");
    test_roundtrip(AF_INET6, "2001:0DB8:0:0:1:0:0:1", "2001:db8::1:0:0:1");
    test_roundtrip(AF_INET6, "2001:db8:0:1:2:3:4:5", "2001:db8:0:1:2:3:4:5");
    test_roundtrip(AF_INET6, "2001:db8:0:1:0:0:0:0", "2001:db8:0:1::");
    test_roundtrip(AF_INET6, "ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff",
                             "ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff");
    test_roundtrip(AF_INET6, "::ffff:c000:201", "::ffff:192.0.2.1");
    test_roundtrip(AF_INET6, "::ffff:255.255.255.255", "::ffff:255.255.255.255");
    test_roundtrip(AF_INET6, "2001:db8::192.0.2.1", "2001:db8::c000:201");
    test_roundtrip(AF_INET6, "1:2:3:4:5:6:192.0.2.1", "1:2:3:4:5:6:c000:201");

    assert(inet_pton(AF_INET6, "::", address) == 1 &&
           !memcmp(address, in6addr_any.s6_addr, sizeof(address)));
    assert(inet_pton(AF_INET6, "::1", address) == 1 &&
           !memcmp(address, in6addr_loopback.s6_addr, sizeof(address)));
    for (i = 0; i < sizeof(bad4) / sizeof(bad4[0]); i++)
        test_bad_address(AF_INET, bad4[i]);
    for (i = 0; i < sizeof(bad6) / sizeof(bad6[0]); i++)
        test_bad_address(AF_INET6, bad6[i]);

    errno = 0;
    assert(inet_pton(AF_UNIX, "::1", address) == -1 && errno == EAFNOSUPPORT);
    errno = 0;
    assert(!inet_ntop(AF_UNIX, address, text, sizeof(text)) && errno == EAFNOSUPPORT);
    errno = 0;
    assert(!inet_ntop(AF_INET6, address, text, 0) && errno == ENOSPC);
    puts("BSD IP address layout, byte order and numeric conversions: PASS");
    return 0;
}
