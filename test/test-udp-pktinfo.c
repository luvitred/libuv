/* Copyright libuv project contributors. All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "uv.h"
#include "task.h"

#include <string.h>

#if !defined(_WIN32) && !defined(__APPLE__)

static uv_udp_t server;
static uv_udp_t client;
static uv_udp_send_t send_req;
static char slab[256];
static char daddr_name[64];
static char saddr_name[64];
static int recv_cb_called;


static void alloc_cb(uv_handle_t* handle, size_t size, uv_buf_t* buf) {
  buf->base = slab;
  buf->len = sizeof(slab);
}


static void addr_name(const struct sockaddr* addr, char* dst, size_t size) {
  if (addr->sa_family == AF_INET6)
    ASSERT_OK(uv_ip6_name((const struct sockaddr_in6*) addr, dst, size));
  else
    ASSERT_OK(uv_ip4_name((const struct sockaddr_in*) addr, dst, size));
}


static void recv_cb(uv_udp_t* handle,
                    ssize_t nread,
                    const uv_buf_t* buf,
                    const struct sockaddr* daddr,
                    const struct sockaddr* saddr,
                    unsigned flags) {
  if (nread == 0 && saddr == NULL)
    return;
  ASSERT_EQ(2, nread);
  ASSERT_NOT_NULL(daddr);
  ASSERT_NOT_NULL(saddr);
  addr_name(daddr, daddr_name, sizeof(daddr_name));
  addr_name(saddr, saddr_name, sizeof(saddr_name));
  recv_cb_called++;
  uv_close((uv_handle_t*) &server, NULL);
  uv_close((uv_handle_t*) &client, NULL);
}


static void run_pktinfo(const char* any, const char* loopback, int ipv6) {
  struct sockaddr_storage addr;
  int namelen;
  uv_buf_t buf;

  recv_cb_called = 0;
  memset(&addr, 0, sizeof(addr));
  if (ipv6)
    ASSERT_OK(uv_ip6_addr(any, 0, (struct sockaddr_in6*) &addr));
  else
    ASSERT_OK(uv_ip4_addr(any, 0, (struct sockaddr_in*) &addr));

  /* No address family at init: the socket is made by the bind. */
  ASSERT_OK(uv_udp_init(uv_default_loop(), &server));
  ASSERT_OK(uv_udp_bind(&server, (const struct sockaddr*) &addr,
                        UV_UDP_PKTINFO));
  namelen = sizeof(addr);
  ASSERT_OK(uv_udp_getsockname(&server, (struct sockaddr*) &addr, &namelen));
  ASSERT_OK(uv_udp_recv_start(&server, alloc_cb, recv_cb));

  if (ipv6)
    ASSERT_OK(uv_inet_pton(AF_INET6, loopback,
                           &((struct sockaddr_in6*) &addr)->sin6_addr));
  else
    ASSERT_OK(uv_inet_pton(AF_INET, loopback,
                           &((struct sockaddr_in*) &addr)->sin_addr));

  ASSERT_OK(uv_udp_init(uv_default_loop(), &client));
  buf = uv_buf_init("hi", 2);
  ASSERT_OK(uv_udp_send(&send_req, &client, &buf, 1,
                        (const struct sockaddr*) &addr, NULL));

  ASSERT_OK(uv_run(uv_default_loop(), UV_RUN_DEFAULT));
  ASSERT_EQ(1, recv_cb_called);
  ASSERT_OK(strcmp(daddr_name, loopback));
  ASSERT_OK(strcmp(saddr_name, loopback));
}

#endif


TEST_IMPL(udp_pktinfo) {
#if defined(_WIN32) || defined(__APPLE__)
  RETURN_SKIP("UV_UDP_PKTINFO is not supported on this platform");
#else
  run_pktinfo("0.0.0.0", "127.0.0.1", 0);
  MAKE_VALGRIND_HAPPY(uv_default_loop());
  return 0;
#endif
}


TEST_IMPL(udp_pktinfo_ipv6) {
#if defined(_WIN32) || defined(__APPLE__)
  RETURN_SKIP("UV_UDP_PKTINFO is not supported on this platform");
#else
  if (!can_ipv6())
    RETURN_SKIP("IPv6 not supported");
  run_pktinfo("::", "::1", 1);
  MAKE_VALGRIND_HAPPY(uv_default_loop());
  return 0;
#endif
}
