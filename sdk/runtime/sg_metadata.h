#ifndef SUNSHINE_METADATA_H
#define SUNSHINE_METADATA_H
#include "sg_profile.h"
#include <stdio.h>
#include <errno.h>
#ifndef SG_PARAM
#define SG_PARAM "/system_data/priv/appmeta/" FB_GAME_TITLE "/param.json"
#define SG_MOUNT "/mnt/sandbox/pfsmnt/" FB_GAME_TITLE "-app0-patch0-union/sce_sys/param.json"
#endif

static int profile_metadata(const char *path, char version[32]) {
    static char data[16384];
    FILE *f = fopen(path, "rb");
    if (!f) return errno == ENOENT;
    size_t n = fread(data, 1, sizeof data - 1, f);
    int bad = ferror(f) || !feof(f);
    fclose(f);
    data[n] = 0;
    char title[32] = "";
    while (n && strchr(" \t\r\n", data[n-1])) --n;
    if (bad || !n || data[n-1] != '}' || strlen(data) < n ||
        fb_json_str_(data, "contentVersion", version, 32) || !version[0]) return 0;
    if (strstr(data, "\"titleId\"")) {
        if (fb_json_str_(data, "titleId", title, sizeof title)) return 0;
        if (strcmp(title, FB_GAME_TITLE)) strcpy(version, "invalid");
    }
    return 1;
}

static enum sg_profile sg_detect(char installed[32], char mounted[32]) {
    installed[0] = mounted[0] = 0;
    int ok = profile_metadata(SG_PARAM, installed);
    if (!profile_metadata(SG_MOUNT, mounted) || !ok) return SG_UNKNOWN;
    return sg_resolve(installed, mounted);
}
#endif
