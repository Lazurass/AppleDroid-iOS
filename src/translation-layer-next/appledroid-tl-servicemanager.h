/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef APPLEDROID_TL_SERVICEMANAGER_H
#define APPLEDROID_TL_SERVICEMANAGER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Handle 0: android.os.IServiceManager (addService / getService / checkService / list). */
void appledroid_sm_start(void);
bool appledroid_sm_add(const char *name, uint32_t handle);
uint32_t appledroid_sm_get(const char *name);
int appledroid_sm_list(char *buf, int cap); /* names, one per line; returns count */

#ifdef __cplusplus
}
#endif

#endif
