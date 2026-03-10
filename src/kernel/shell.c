#include "shell.h"
#include "serial.h"
#include "keyboard.h"
#include "ramfs.h"
#include "loader.h"
#include "proc.h"
#include "pmm.h"
#include "mem.h"
#include "user.h"
#include "net/net.h"
#include "net/icmp.h"
#include "timer.h"

#define CMD_MAX 128

static int streq(const char *a, const char *b) {
    while (*a && *b) {
        if (*a++ != *b++)
            return 0;
    }
    return *a == *b;
}

static int starts_with(const char *str, const char *prefix) {
    while (*prefix) {
        if (*str++ != *prefix++)
            return 0;
    }
    return 1;
}

static void read_line(char *buf, int max, int echo) {
    int pos = 0;
    for (;;) {
        int c = keyboard_getchar();
        if (c < 0) {
            asm volatile("hlt");
            continue;
        }
        if (c == '\n') {
            serial_putchar('\n');
            buf[pos] = '\0';
            return;
        } else if (c == '\b') {
            if (pos > 0) {
                pos--;
                if (echo)
                    serial_puts("\b \b");
            }
        } else if (pos < max - 1) {
            buf[pos++] = (char)c;
            serial_putchar(echo ? (char)c : '*');
        }
    }
}

static void prompt(void) {
    user_t *u = user_current();
    if (u)
        serial_printf("%s$ ", u->name);
    else
        serial_puts("$ ");
}

static void cmd_help(void) {
    serial_puts("Commands:\n");
    serial_puts("  help          Show this message\n");
    serial_puts("  ls            List files in ramfs\n");
    serial_puts("  run <name>    Run a program from ramfs\n");
    serial_puts("  ps            Show processes\n");
    serial_puts("  mem           Show memory usage\n");
    serial_puts("  ping <ip>     Ping an IP address\n");
    serial_puts("  uptime        Show uptime\n");
    serial_puts("  whoami        Show current user\n");
    serial_puts("  logout        Log out\n");
}

static void cmd_ls(void) {
    const char *names[RAMFS_MAX_FILES];
    int n = ramfs_list(names, RAMFS_MAX_FILES);
    if (n == 0) {
        serial_puts("(empty)\n");
        return;
    }
    for (int i = 0; i < n; i++) {
        ramfs_file_t *f = ramfs_find(names[i]);
        serial_printf("  %s\t%u bytes\n", names[i], (unsigned)f->size);
    }
}

static void cmd_run(const char *name) {
    ramfs_file_t *f = ramfs_find(name);
    if (!f) {
        serial_printf("run: '%s' not found\n", name);
        return;
    }
    int pid = prog_load(f->data, f->size);
    if (pid < 0) {
        serial_puts("run: failed to create process\n");
        return;
    }
    serial_printf("Started PID %u\n", (unsigned)pid);
}

static void cmd_ps(void) {
    serial_puts("  PID  STATE\n");
    for (int i = 0; i < MAX_PROCS; i++) {
        process_t *p = proc_get(i);
        if (!p || p->state == PROC_UNUSED)
            continue;
        const char *state;
        switch (p->state) {
            case PROC_READY:   state = "ready";   break;
            case PROC_RUNNING: state = "running"; break;
            case PROC_DEAD:    state = "dead";    break;
            default:           state = "?";       break;
        }
        serial_printf("  %u\t%s\n", (unsigned)p->pid, state);
    }
}

static void cmd_mem(void) {
    serial_printf("  Bump heap used: %u bytes\n", (unsigned)mem_used());
    serial_printf("  PMM free:       %u frames (%u KB)\n",
                  (unsigned)pmm_free_count(),
                  (unsigned)(pmm_free_count() * 4));
}

static uint32_t parse_ip(const char *s) {
    uint32_t parts[4] = {0};
    int p = 0;
    for (int i = 0; s[i] && p < 4; i++) {
        if (s[i] == '.') {
            p++;
        } else if (s[i] >= '0' && s[i] <= '9') {
            parts[p] = parts[p] * 10 + (uint32_t)(s[i] - '0');
        }
    }
    return IP_ADDR(parts[0], parts[1], parts[2], parts[3]);
}

static void cmd_ping(const char *arg) {
    if (!arg || !*arg) {
        serial_puts("Usage: ping <ip>\n");
        return;
    }
    uint32_t ip = parse_ip(arg);
    serial_puts("Pinging ");
    net_print_ip(ip);
    serial_puts("...\n");
    for (int i = 0; i < 4; i++) {
        ping_send(ip);
        timer_wait(1000);
    }
}

static void cmd_uptime(void) {
    uint32_t ms = timer_ticks();
    uint32_t secs = ms / 1000;
    uint32_t mins = secs / 60;
    serial_printf("  %u min %u sec\n", (unsigned)mins, (unsigned)(secs % 60));
}

static void cmd_whoami(void) {
    user_t *u = user_current();
    if (u)
        serial_printf("%s (uid %u)\n", u->name, (unsigned)u->uid);
    else
        serial_puts("(not logged in)\n");
}

static int process_command(char *cmd) {
    while (*cmd == ' ')
        cmd++;

    if (*cmd == '\0')
        return 0;

    if (streq(cmd, "help"))
        cmd_help();
    else if (streq(cmd, "ls"))
        cmd_ls();
    else if (starts_with(cmd, "run "))
        cmd_run(cmd + 4);
    else if (streq(cmd, "ps"))
        cmd_ps();
    else if (streq(cmd, "mem"))
        cmd_mem();
    else if (starts_with(cmd, "ping "))
        cmd_ping(cmd + 5);
    else if (streq(cmd, "uptime"))
        cmd_uptime();
    else if (streq(cmd, "whoami"))
        cmd_whoami();
    else if (streq(cmd, "logout"))
        return 1;
    else
        serial_printf("Unknown command: %s\n", cmd);

    return 0;
}

static int login_prompt(void) {
    char name[USER_NAME_MAX];
    char pass[USER_PASS_MAX];

    serial_puts("login: ");
    read_line(name, USER_NAME_MAX, 1);

    serial_puts("password: ");
    read_line(pass, USER_PASS_MAX, 0);

    if (user_login(name, pass) < 0) {
        serial_puts("Login incorrect.\n\n");
        return -1;
    }

    serial_printf("\nWelcome, %s!\n\n", name);
    return 0;
}

void shell_run(void) {
    char line[CMD_MAX];

    serial_puts("Type 'help' for commands.\n\n");

    for (;;) {
        /* Login loop */
        while (login_prompt() < 0)
            ;

        /* Command loop */
        prompt();
        for (;;) {
            read_line(line, CMD_MAX, 1);
            if (process_command(line))
                break;
            prompt();
        }

        user_logout();
        serial_puts("\nLogged out.\n\n");
    }
}
