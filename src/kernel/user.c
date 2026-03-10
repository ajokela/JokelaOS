#include "user.h"
#include "mem.h"

static user_t users[MAX_USERS];
static int user_count;
static int current_uid = -1;

static int streq(const char *a, const char *b) {
    while (*a && *b) {
        if (*a++ != *b++)
            return 0;
    }
    return *a == *b;
}

static void strncopy(char *dst, const char *src, int max) {
    int i;
    for (i = 0; i < max - 1 && src[i]; i++)
        dst[i] = src[i];
    dst[i] = '\0';
}

void user_init(void) {
    memset(users, 0, sizeof(users));
    user_count = 0;
    current_uid = -1;
}

int user_add(const char *name, const char *pass) {
    if (user_count >= MAX_USERS)
        return -1;

    user_t *u = &users[user_count];
    u->uid = (uint32_t)user_count;
    strncopy(u->name, name, USER_NAME_MAX);
    strncopy(u->pass, pass, USER_PASS_MAX);
    user_count++;
    return 0;
}

int user_login(const char *name, const char *pass) {
    for (int i = 0; i < user_count; i++) {
        if (streq(users[i].name, name) && streq(users[i].pass, pass)) {
            current_uid = i;
            return 0;
        }
    }
    return -1;
}

user_t *user_current(void) {
    if (current_uid < 0 || current_uid >= user_count)
        return 0;
    return &users[current_uid];
}

void user_logout(void) {
    current_uid = -1;
}
