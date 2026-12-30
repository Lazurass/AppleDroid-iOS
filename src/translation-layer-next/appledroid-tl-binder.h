/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef APPLEDROID_TL_BINDER_H
#define APPLEDROID_TL_BINDER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * In-process /dev/binder. Threads in AppleDroid talk Binder without a kernel driver.
 * Handle 0 is the context manager (ServiceManager). Other handles are local C
 * services or sessions that published a binder object.
 */

bool appledroid_binder_is_path(const char *path);
int appledroid_binder_open(void);
bool appledroid_binder_is_fd(int fd);
int appledroid_binder_ioctl(int fd, unsigned long req, void *arg);
void *appledroid_binder_mmap(int fd, size_t len);
void appledroid_binder_close(int fd);

typedef struct appledroid_binder_reply {
    uint8_t *data;
    size_t data_size;
    uint64_t *offsets;
    size_t n_offsets;
} appledroid_binder_reply;

typedef void (*appledroid_binder_local_fn)(uint32_t code, uint32_t flags,
                                     const uint8_t *data, size_t data_size,
                                     const uint64_t *offsets, size_t n_offsets,
                                     appledroid_binder_reply *reply, void *cookie);

/* Handle 0 if the table is full. */
uint32_t appledroid_binder_add_local(appledroid_binder_local_fn fn, void *cookie);
void appledroid_binder_set_local(uint32_t handle, appledroid_binder_local_fn fn, void *cookie);
void appledroid_binder_set_ptr(uint32_t handle, void *ptr);
void *appledroid_binder_ptr(uint32_t handle);

int appledroid_binder_transact(uint32_t handle, uint32_t code, uint32_t flags,
                         const uint8_t *data, size_t data_size,
                         const uint64_t *offsets, size_t n_offsets,
                         appledroid_binder_reply *reply);
void appledroid_binder_reply_free(appledroid_binder_reply *r);

#ifdef __cplusplus
}
#endif

#endif
