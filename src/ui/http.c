// SPDX-License-Identifier: GPL-3.0-or-later
#include "http.h"
#include <ctype.h>
#include <string.h>
#include <strings.h>

static int64_t number(const char **s) {
    int64_t value=0;
    if (!isdigit((unsigned char)**s)) return -1;
    while (isdigit((unsigned char)**s)) {
        int digit=*(*s)++-'0';
        if (value>(INT64_MAX-digit)/10) return -1;
        value=value*10+digit;
    }
    return value;
}

bool http_range(const char *s, int64_t size, int64_t *first, int64_t *last) {
    if (size<=0 || strncmp(s,"bytes=",6)) return false;
    s+=6;
    *last=size-1;
    if (*s=='-') {
        s++;
        int64_t tail=number(&s);
        if (tail<=0) return false;
        *first=tail<size ? size-tail : 0;
    } else {
        *first=number(&s);
        if (*first<0 || *first>=size || *s++!='-') return false;
        if (*s) {
            int64_t end=number(&s);
            if (end<*first) return false;
            if (end<size) *last=end;
        }
    }
    return !*s;
}

static int hex(int c) {
    if (c>='0' && c<='9') return c-'0';
    c=tolower((unsigned char)c);
    return c>='a' && c<='f' ? c-'a'+10 : -1;
}

// Decode exactly once. Slashes must be literal separators. Reject empty,
// hidden, dot and platform-specific path components before any filesystem I/O.
bool http_path(char *path) {
    char *out=path, *start=path;
    for (char *p=path; *p; p++) {
        unsigned char c=*p;
        if (c=='%') {
            int a=hex(*++p);
            if (a<0) return false;
            int b=hex(*++p);
            if (b<0 || (c=a*16+b)=='/') return false;
        }
        if (c<32 || c==127 || strchr("\\:\"%?#",c) || (out==start && (c=='.' || c=='/'))) return false;
        *out++=c;
        if (c=='/') start=out;
        if (out-start>255) return false;
    }
    *out=0;
    return out!=start;
}

bool http_parse(Request *r, char *buf, size_t n) {
    *r=(Request){.length=-1};
    if (n<4 || n>HTTP_HEADER || memcmp(buf+n-4,"\r\n\r\n",4)) return false;
    for (size_t i=0; i<n; i++) {
        unsigned char c=buf[i];
        if (c=='\r') {
            if (++i>=n || buf[i]!='\n') return false;
            buf[i-1]=buf[i]=0;
        } else if ((c<32 && c!='\t') || c==127) return false;
    }
    char *line=buf+strlen(buf)+2;
    r->method=buf;
    char *p=strchr(buf,' ');
    if (!p) return false;
    *p++=0;
    r->head=!strcmp(buf,"HEAD");
    if (!r->head && strcmp(buf,"GET") && strcmp(buf,"POST") && strcmp(buf,"PUT")) return false;
    r->target=p;
    p=strchr(p,' ');
    if (!p || strcmp(p," HTTP/1.1") || *r->target!='/') return false;
    *p=0;
    while (line<buf+n-2) {
        char *next=line+strlen(line)+2;
        char *value=strchr(line,':');
        if (!value || line==value) return false;
        *value++=0;
        for (char *c=line; *c; c++) if (!isalnum((unsigned char)*c) && *c!='-') return false;
        value+=strspn(value," \t");
        char **field=NULL;
        if (!strcasecmp(line,"Host")) field=&r->host;
        else if (!strcasecmp(line,"Origin")) field=&r->origin;
        else if (!strcasecmp(line,"Cookie")) field=&r->cookie;
        else if (!strcasecmp(line,"Range")) field=&r->range;
        else if (!strcasecmp(line,"X-Replace")) field=&r->replace;
        else if (!strcasecmp(line,"Expect")) field=&r->expect;
        else if (!strcasecmp(line,"Transfer-Encoding")) return false;
        else if (!strcasecmp(line,"Content-Length")) {
            const char *s=value;
            if (r->length>=0 || (r->length=number(&s))<0 || *s) return false;
        }
        if (field) {
            if (*field) return false;
            *field=value;
        }
        line=next;
    }
    return r->host && *r->host;
}
