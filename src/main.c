
#include "../include/cloak.h"
void display_log_tail(int lines);
void display_process_detail(ProcessInfo *p);
int  prompt_admin_login(void);
void log_startup(void);
void log_shutdown(void);
void setup_password(void);
static ProcessInfo *find_process_by_pid(ProcessInfo *procs, int count, pid_t pid) {
    int i;
    for (i = 0; i < count; i++) {
        if (procs[i].pid == pid) return &procs[i];
    }
    return NULL;
}

/* ─── uncloak_all() ─────────────────────────────────────────────────────────── */
static void uncloak_all(void) {
    int i;
    if (g_cloaked.count == 0) {
        printf("  [!] No processes are currently cloaked.\n");
        return;
    }

    printf("  [*] Uncloaking all %d process(es)...\n", g_cloaked.count);

    /* Iterate backwards since uncloak_by_pid() modifies the array */
    for (i = g_cloaked.count - 1; i >= 0; i--) {
        uncloak_by_pid(g_cloaked.pids[i]);
    }

    printf("  [+] All processes uncloaked.\n");
}

static int handle_guest_menu(ProcessInfo *procs, int count, int choice) {
    pid_t pid;

    switch (choice) {
        case 1:
            display_processes(procs, count, 0);  /* 0 = hide cloaked */
            break;

        case 2:
            return 1;  /* Signal to re-read processes */

        case 3:
            display_cloaked_list();
            break;

        case 4:
            printf("  Enter PID: ");
            if (scanf("%d", &pid) == 1) {
                ProcessInfo *p = find_process_by_pid(procs, count, pid);
                display_process_detail(p);
            }
            while (getchar() != '\n');  /* Flush input buffer */
            break;

        case 5:
            return 2;  /* Signal to enter admin login */

        case 0:
            return -1;  /* Exit */

        default:
            printf("  [!] Invalid option.\n");
    }
    return 0;
}

static int handle_admin_menu(ProcessInfo *procs, int *count, int choice) {
    pid_t  pid;
    char   name[MAX_NAME_LEN];

    switch (choice) {
        case 1:
            display_processes(procs, *count, 1);  /* 1 = show all including cloaked */
            break;

        case 2:
            return 1;  /* Refresh */

        case 3:
            display_cloaked_list();
            break;

        case 4:
            printf("  Enter PID: ");
            if (scanf("%d", &pid) == 1) {
                ProcessInfo *p = find_process_by_pid(procs, *count, pid);
                display_process_detail(p);
            }
            while (getchar() != '\n');
            break;

        case 5:
            printf("  Enter PID to cloak: ");
            if (scanf("%d", &pid) == 1) {
                cloak_by_pid(pid);
                return 1;  /* Refresh to update display */
            }
            while (getchar() != '\n');
            break;

        case 6:
            printf("  Enter process name to cloak: ");
            if (scanf("%255s", name) == 1) {
                /* Re-read processes to get current snapshot */
                *count = read_processes(procs, MAX_PROCESSES);
                cloak_by_name(name, procs, *count);
                return 1;
            }
            while (getchar() != '\n');
            break;

        case 7:
            printf("  Enter PID to uncloak: ");
            if (scanf("%d", &pid) == 1) {
                uncloak_by_pid(pid);
                return 1;
            }
            while (getchar() != '\n');
            break;

        case 8:
            printf("  Enter process name to uncloak: ");
            if (scanf("%255s", name) == 1) {
                uncloak_by_name(name);
                return 1;
            }
            while (getchar() != '\n');
            break;

        case 9:
            uncloak_all();
            return 1;

        case 10:
            /* Change password: delete old hash, trigger setup */
            remove(PASSWD_FILE);
            setup_password();
            break;

        case 11:
            display_log_tail(20);
            break;

        case 12:
            return -2;  /* Logout */

        case 0:
            return -1;  /* Exit */

        default:
            printf("  [!] Invalid option.\n");
    }
    return 0;
}

/* ─── wait_for_enter() ─────────────────────────────────────────────────────── */
static void wait_for_enter(void) {
    printf("\n  \033[1mPress ENTER to continue...\033[0m");
    /* Consume anything left in stdin, then wait for Enter */
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
    getchar();
}

/* ─── main() ────────────────────────────────────────────────────────────────── */
int main(void) {
    ProcessInfo procs[MAX_PROCESSES];
    int         count     = 0;
    int         is_admin  = 0;
    int         choice    = 0;
    int         running   = 1;
    char        input_buf[16];

    /* ── Initialization ── */
    init_registry();    /* Load cloaked list from disk, zero registry */
    log_startup();

    /* First-run password setup */
    if (!password_file_exists()) {
        clear_screen();
        display_banner();
        setup_password();
    }

    /* Initial process read */
    count = read_processes(procs, MAX_PROCESSES);

    /* ── Main Application Loop ── */
    while (running) {
        clear_screen();
        display_banner();

        display_menu(is_admin);

        /* Read choice as string to handle multi-digit input (10, 11, 12) */
        if (!fgets(input_buf, sizeof(input_buf), stdin)) break;
        choice = atoi(input_buf);

        clear_screen();
        display_banner();

        if (is_admin) {
            int result = handle_admin_menu(procs, &count, choice);

            if (result == -1) {
                /* Exit */
                running = 0;
            } else if (result == -2) {
                /* Logout */
                is_admin = 0;
                printf("  [+] Logged out of admin mode.\n");
                wait_for_enter();
            } else if (result == 1) {
                /* Refresh process list */
                count = read_processes(procs, MAX_PROCESSES);
            } else {
                /* Normal action - wait before redrawing menu */
                if (choice != 0) wait_for_enter();
            }

        } else {
            /* Guest mode */
            int result = handle_guest_menu(procs, count, choice);

            if (result == -1) {
                running = 0;
            } else if (result == 1) {
                count = read_processes(procs, MAX_PROCESSES);
            } else if (result == 2) {
                /* Try admin login */
                is_admin = prompt_admin_login();
                if (!is_admin) {
                    printf("  [!] Login failed.\n");
                    wait_for_enter();
                }
            } else {
                if (choice != 0) wait_for_enter();
            }
        }
    }

    /* ── Shutdown ── */
    log_shutdown();
    clear_screen();
    printf("\n  \033[36mUser Space Cloaking Engine exited cleanly.\n\033[0m");
    printf("  Cloaked processes are saved in: %s\n\n", CONFIG_FILE);

    return 0;
}









