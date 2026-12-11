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

#ifndef UV_STDATOMIC_H_
#define UV_STDATOMIC_H_

#if defined(__GNUC__) && !defined(__clang__) && \
    (__GNUC__ < 4 || (__GNUC__ == 4 && __GNUC_MINOR__ < 9))

/* GCC before 4.9 has neither <stdatomic.h> nor _Atomic. Map the C11 atomics
 * libuv uses onto the __sync builtins. Each operation is a full barrier,
 * which is at least as strong as any memory order that is asked for.
 */

#define _Atomic volatile

typedef enum {
  memory_order_relaxed,
  memory_order_consume,
  memory_order_acquire,
  memory_order_release,
  memory_order_acq_rel,
  memory_order_seq_cst
} memory_order;

#define atomic_load_explicit(p, o)                                            \
  __extension__ ({                                                            \
    __typeof__(*(p)) uv__atomic_v;                                            \
    __sync_synchronize();                                                     \
    uv__atomic_v = *(p);                                                      \
    __sync_synchronize();                                                     \
    uv__atomic_v;                                                             \
  })
#define atomic_load(p) atomic_load_explicit(p, memory_order_seq_cst)

#define atomic_store_explicit(p, v, o)                                        \
  __extension__ ({                                                            \
    __sync_synchronize();                                                     \
    *(p) = (v);                                                               \
    __sync_synchronize();                                                     \
    (void) 0;                                                                 \
  })
#define atomic_store(p, v) atomic_store_explicit(p, v, memory_order_seq_cst)

#define atomic_exchange_explicit(p, v, o)                                     \
  __extension__ ({                                                            \
    __typeof__(*(p)) uv__atomic_r;                                            \
    __sync_synchronize();                                                     \
    uv__atomic_r = __sync_lock_test_and_set((p), (v));                        \
    __sync_synchronize();                                                     \
    uv__atomic_r;                                                             \
  })
#define atomic_exchange(p, v)                                                 \
  atomic_exchange_explicit(p, v, memory_order_seq_cst)

#define atomic_compare_exchange_strong_explicit(p, e, d, s, f)                \
  __extension__ ({                                                            \
    __typeof__(*(p)) uv__atomic_e = *(e);                                     \
    __typeof__(*(p)) uv__atomic_o =                                           \
        __sync_val_compare_and_swap((p), uv__atomic_e, (d));                  \
    if (uv__atomic_o != uv__atomic_e)                                         \
      *(e) = uv__atomic_o;                                                    \
    uv__atomic_o == uv__atomic_e;                                             \
  })
#define atomic_compare_exchange_strong(p, e, d)                               \
  atomic_compare_exchange_strong_explicit(p, e, d, memory_order_seq_cst,     \
                                          memory_order_seq_cst)
#define atomic_compare_exchange_weak_explicit                                 \
  atomic_compare_exchange_strong_explicit
#define atomic_compare_exchange_weak atomic_compare_exchange_strong

#define atomic_fetch_add_explicit(p, v, o) __sync_fetch_and_add((p), (v))
#define atomic_fetch_add(p, v) __sync_fetch_and_add((p), (v))
#define atomic_fetch_sub_explicit(p, v, o) __sync_fetch_and_sub((p), (v))
#define atomic_fetch_sub(p, v) __sync_fetch_and_sub((p), (v))
#define atomic_fetch_and_explicit(p, v, o) __sync_fetch_and_and((p), (v))
#define atomic_fetch_and(p, v) __sync_fetch_and_and((p), (v))
#define atomic_fetch_or_explicit(p, v, o) __sync_fetch_and_or((p), (v))
#define atomic_fetch_or(p, v) __sync_fetch_and_or((p), (v))

#else
# include <stdatomic.h>
#endif

#endif  /* UV_STDATOMIC_H_ */
