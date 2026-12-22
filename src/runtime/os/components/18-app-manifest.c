#include "18-app-manifest.h"

/*
 * Application identifiers use reverse-domain-style ASCII segments.
 * Each segment starts with an ASCII letter; remaining characters may
 * be letters, digits, '-' or '_'. Dots separate non-empty segments.
 */
int nus_app_manifest_validate(const nus_app_manifest *m) {
    size_t segment_length = 0u;

    if (m == NULL || m->identifier == NULL ||
        m->identifier_length == 0u || m->identifier_length > 128u ||
        m->abi_major == 0u) {
        return 0;
    }

    for (size_t i = 0u; i < m->identifier_length; ++i) {
        const unsigned char c = (unsigned char)m->identifier[i];

        if (c == '.') {
            if (segment_length == 0u) {
                return 0;
            }
            segment_length = 0u;
            continue;
        }

        if (segment_length == 0u) {
            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))) {
                return 0;
            }
        } else if (!((c >= 'a' && c <= 'z') ||
                     (c >= 'A' && c <= 'Z') ||
                     (c >= '0' && c <= '9') ||
                     c == '-' || c == '_')) {
            return 0;
        }

        ++segment_length;
    }

    return segment_length != 0u;
}
