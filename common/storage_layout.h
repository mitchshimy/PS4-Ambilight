#ifndef AMB_STORAGE_LAYOUT_H
#define AMB_STORAGE_LAYOUT_H
#define AMB_ROOT "/data/ps4-ambilight"
#define AMB_REPORTS AMB_ROOT "/reports"
#define AMB_DEBUG AMB_REPORTS "/debug"
#define AMB_DIAGNOSTICS AMB_REPORTS "/diagnostics"
#define AMB_CAPTURES AMB_REPORTS "/captures"
#define AMB_STATE AMB_ROOT "/state"
#define AMB_CACHE AMB_ROOT "/cache"
/* Live coordination remains at the legacy path for mixed-version safety. */
#define AMB_CLAIM AMB_ROOT "/ps4_ambient_state"
#define AMB_APP_VERSION AMB_STATE "/installed-app.version"
#define AMB_APP_VERSION_LEGACY AMB_ROOT "/installed-app.version"
#endif
