#pragma once
#include "marker151.h"
#ifndef FLOW_SIZE
#define FLOW_SIZE 9789
#endif

/* The boot flow is common to all visits. Only the private diagnostic is allowed. */
static int flow151_edit(const uint8_t *raw, unsigned size, uint8_t *out, void *work) {
    struct sha256 sha;
    char digest[65];
    if (size != 9293) return -1;
    sha256_init(&sha); sha256_update(&sha, raw, size); sha256_hex(&sha,digest);
    if (strcmp(digest, FLOW_SOURCE)) return -1;
    int n = edit_run(flow_marker,sizeof flow_marker,raw,size,out,EDIT_CAP,work,EDIT_WORK);
    if (n != FLOW_SIZE) return -1;
    sha256_init(&sha); sha256_update(&sha,out,n); sha256_hex(&sha,digest);
    return strcmp(digest, FLOW_RESULT) ? -1 : n;
}
