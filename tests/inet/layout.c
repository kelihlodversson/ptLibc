#include <stddef.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>

_Static_assert(sizeof(sa_family_t) == 2 && sizeof(socklen_t) == 4, "socket scalar widths");
_Static_assert(sizeof(in_port_t) == 2 && sizeof(in_addr_t) == 4, "IP scalar widths");
_Static_assert(sizeof(struct sockaddr) == 16, "generic sockaddr size");
_Static_assert(sizeof(struct sockaddr_in) == 16, "IPv4 sockaddr size");
_Static_assert(offsetof(struct sockaddr_in, sin_port) == 2, "IPv4 port offset");
_Static_assert(offsetof(struct sockaddr_in, sin_addr) == 4, "IPv4 address offset");
_Static_assert(sizeof(struct sockaddr_in6) == 28, "IPv6 sockaddr size");
_Static_assert(offsetof(struct sockaddr_in6, sin6_port) == 2, "IPv6 port offset");
_Static_assert(offsetof(struct sockaddr_in6, sin6_flowinfo) == 4, "IPv6 flowinfo offset");
_Static_assert(offsetof(struct sockaddr_in6, sin6_addr) == 8, "IPv6 address offset");
_Static_assert(offsetof(struct sockaddr_in6, sin6_scope_id) == 24, "IPv6 scope ID offset");
_Static_assert(sizeof(struct sockaddr_storage) == 128, "address storage size");
_Static_assert(offsetof(struct sockaddr_storage, ss_family) == 0, "address storage family offset");
_Static_assert(_Alignof(struct sockaddr_storage) >= _Alignof(struct sockaddr_in6),
               "storage alignment supports IPv6 addresses");
_Static_assert(AF_INET == 2 && AF_INET6 == 10, "GEMDOS socket families");
_Static_assert(SO_REUSEADDR == 2 && SO_KEEPALIVE == 9 && IPV6_V6ONLY == 26 && TCP_NODELAY == 1,
               "GEMDOS socket options");
