/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef PT_LIBC_ARPA_INET_H
#define PT_LIBC_ARPA_INET_H

#include <netinet/in.h>

#ifdef __cplusplus
extern "C" {
#endif

int inet_pton(int, const char *, void *);
const char *inet_ntop(int, const void *, char *, socklen_t);

#ifdef __cplusplus
}
#endif

#endif
