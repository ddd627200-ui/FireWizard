#include "fwz.h"

// ─────────────────────────────────────────────
//  STRING UTILS
// ─────────────────────────────────────────────

void trim(char *s) {
    if (!s) return;
    char *p = s;
    while (isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    int len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len-1])) s[--len] = '\0';
}

void str_upper(char *s) {
    for (; *s; s++) *s = toupper((unsigned char)*s);
}

void str_lower(char *s) {
    for (; *s; s++) *s = tolower((unsigned char)*s);
}

int starts_with_ci(const char *s, const char *prefix) {
    while (*prefix) {
        if (tolower((unsigned char)*s) != tolower((unsigned char)*prefix))
            return 0;
        s++; prefix++;
    }
    return 1;
}

// Skip first word, return pointer to rest
char *skip_word(char *s) {
    while (*s && !isspace((unsigned char)*s)) s++;
    while (isspace((unsigned char)*s)) s++;
    return s;
}

// Strip surrounding quotes
void strip_quotes(char *s) {
    int len = strlen(s);
    if (len >= 2 && ((s[0]=='"' && s[len-1]=='"') || (s[0]=='\'' && s[len-1]=='\''))) {
        memmove(s, s+1, len-2);
        s[len-2] = '\0';
    }
}

// ─────────────────────────────────────────────
//  VARIABLE STORE
// ─────────────────────────────────────────────

void var_set(FWZVars *v, const char *name, const char *value) {
    for (int i = 0; i < v->count; i++) {
        if (strcmp(v->vars[i].name, name) == 0) {
            strncpy(v->vars[i].value, value, FWZ_MAX_STR-1);
            return;
        }
    }
    if (v->count < FWZ_MAX_VARS) {
        strncpy(v->vars[v->count].name,  name,  FWZ_VAR_NAME-1);
        strncpy(v->vars[v->count].value, value, FWZ_MAX_STR-1);
        v->count++;
    }
}

const char *var_get(FWZVars *v, const char *name) {
    for (int i = 0; i < v->count; i++)
        if (strcmp(v->vars[i].name, name) == 0)
            return v->vars[i].value;
    return NULL;
}

// Resolve: if token is a var name return its value, else return token (strip quotes)
const char *var_resolve(FWZVars *v, const char *token) {
    static char buf[FWZ_MAX_STR];
    const char *val = var_get(v, token);
    if (val) return val;
    strncpy(buf, token, FWZ_MAX_STR-1);
    strip_quotes(buf);
    return buf;
}

// Interpolate {varname} in a string
void var_interpolate(FWZVars *v, const char *src, char *dst, int dstlen) {
    int si = 0, di = 0;
    int srclen = strlen(src);
    while (si < srclen && di < dstlen-1) {
        if (src[si] == '{') {
            int end = si+1;
            while (end < srclen && src[end] != '}') end++;
            if (src[end] == '}') {
                char varname[FWZ_VAR_NAME] = {0};
                strncpy(varname, src+si+1, end-si-1);
                const char *val = var_get(v, varname);
                if (val) {
                    int vlen = strlen(val);
                    strncpy(dst+di, val, dstlen-di-1);
                    di += vlen < dstlen-di-1 ? vlen : dstlen-di-1;
                }
                si = end+1;
                continue;
            }
        }
        dst[di++] = src[si++];
    }
    dst[di] = '\0';
}
