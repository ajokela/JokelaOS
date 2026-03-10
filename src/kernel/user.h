#ifndef JOKELAOS_KERNEL_USER_H
#define JOKELAOS_KERNEL_USER_H

#include <stdint.h>

#define MAX_USERS     8
#define USER_NAME_MAX 16
#define USER_PASS_MAX 16

typedef struct {
    char     name[USER_NAME_MAX];
    char     pass[USER_PASS_MAX];
    uint32_t uid;
} user_t;

void     user_init(void);
int      user_add(const char *name, const char *pass);
int      user_login(const char *name, const char *pass);
user_t  *user_current(void);
void     user_logout(void);

#endif
