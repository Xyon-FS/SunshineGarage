#ifndef SUNSHINE_GAME_PROFILE_H
#define SUNSHINE_GAME_PROFILE_H
#include <string.h>

#define SG_VERIFIED_VERSION "01.002.001"
#define SG_EXPERIMENTAL_VERSION "01.003.001"

enum sg_profile { SG_UNKNOWN, SG_VERIFIED, SG_EXPERIMENTAL, SG_UNSUPPORTED, SG_CONFLICT };

static inline enum sg_profile sg_profile_for(const char *v) {
    if (!v || !*v) return SG_UNKNOWN;
    if (!strcmp(v, SG_VERIFIED_VERSION)) return SG_VERIFIED;
    if (!strcmp(v, SG_EXPERIMENTAL_VERSION)) return SG_EXPERIMENTAL;
    return SG_UNSUPPORTED;
}

// The unpatched base is not evidence of the running update.
static inline enum sg_profile sg_resolve(const char *installed, const char *mounted) {
    if (installed && *installed && mounted && *mounted && strcmp(installed, mounted))
        return SG_CONFLICT;
    return sg_profile_for(installed && *installed ? installed : mounted);
}

// Recognition alone never authorizes a game session.
static inline int sg_candidate(enum sg_profile profile) {
    return profile == SG_VERIFIED || profile == SG_EXPERIMENTAL;
}

static inline int sg_enabled(enum sg_profile profile, int reference_ok) {
    return profile == SG_VERIFIED || (profile == SG_EXPERIMENTAL && reference_ok);
}

// Only the live host can grant access. A symbols file from a reused PID
// cannot establish that this startup completed.
static inline int sg_session_pid(int pid, int installed, int checked,
                                 enum sg_profile profile, int reference_ok) {
    return pid > 0 && installed && checked && sg_enabled(profile, reference_ok) ? pid : 0;
}

static inline int sg_exact(const unsigned char *matches, int n) {
    if (!matches || n <= 0) return 0;
    for (int i = 0; i < n; ++i) if (matches[i] != 1) return 0;
    return 1;
}
#endif
