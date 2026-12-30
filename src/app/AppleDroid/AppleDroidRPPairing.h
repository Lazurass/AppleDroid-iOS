/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * On-device remote pairing (iOS 27 and later): src/rppairing-ios, linked as
 * libappledroid_rppairing.a by scripts/build_rppairing_ios.sh. Keep in step with
 * src/rppairing-ios/src/lib.rs.
 */
#ifndef APPLEDROID_RPPAIRING_H
#define APPLEDROID_RPPAIRING_H

#include <stddef.h>
#include <stdint.h>

typedef struct AppleDroidRPPairing AppleDroidRPPairing;
typedef void (*AppleDroidRPPairingPinCallback)(const char *pin, void *context);

/* New host identity and a listener on all IPv4 interfaces. NULL on failure,
   with *error set (free with appledroid_rppairing_string_free). */
AppleDroidRPPairing *appledroid_rppairing_new(const char *name, char **error);
uint16_t appledroid_rppairing_port(const AppleDroidRPPairing *session);
/* The Bonjour instance name to publish; owned by the session. */
const char *appledroid_rppairing_service_name(const AppleDroidRPPairing *session);
size_t appledroid_rppairing_txt_count(const AppleDroidRPPairing *session);
const char *appledroid_rppairing_txt_key(const AppleDroidRPPairing *session, size_t index);
const char *appledroid_rppairing_txt_value(const AppleDroidRPPairing *session, size_t index);
/* Blocks until paired (0), failed (1, *error set) or cancelled (2). On success
   *out_plist and *out_len hold the RPPairing plist (appledroid_rppairing_bytes_free)
   and *out_device_name the device's name (appledroid_rppairing_string_free). */
int32_t appledroid_rppairing_accept(const AppleDroidRPPairing *session,
                              AppleDroidRPPairingPinCallback pin_callback, void *pin_context,
                              uint8_t **out_plist, size_t *out_len,
                              char **out_device_name, char **error);
/* Ends a running or future accept with 2. Any thread. */
void appledroid_rppairing_cancel(const AppleDroidRPPairing *session);
/* Only after accept has returned (or was never called). */
void appledroid_rppairing_free(AppleDroidRPPairing *session);
void appledroid_rppairing_bytes_free(uint8_t *bytes, size_t len);
void appledroid_rppairing_string_free(char *string);

#endif /* APPLEDROID_RPPAIRING_H */
