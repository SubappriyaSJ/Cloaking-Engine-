#include "../include/cloak.h"

CloakedRegistry g_cloaked;
void init_registry(void) {
    memset(&g_cloaked, 0, sizeof(g_cloaked));
    load_cloaked_list();     /* Defined in persist.c */
}
int cloak_by_pid(pid_t pid) {
    int i;
    char path[MAX_PATH_LEN];
    char proc_name[MAX_NAME_LEN] = "unknown";
    FILE *fp;
    char line[MAX_LINE_LEN];

    /* Verify the process exists */
    snprintf(path, sizeof(path), "/proc/%d", pid);
    if (access(path, F_OK) != 0) {
        printf("  [!] PID %d does not exist.\n", pid);
        return -3;
    }

    /* Check if already cloaked */
    for (i = 0; i < g_cloaked.count; i++) {
        if (g_cloaked.pids[i] == pid) {
            printf("  [!] PID %d is already cloaked.\n", pid);
            return -2;
        }
    }

    /* Check registry capacity */
    if (g_cloaked.count >= MAX_CLOAKED) {
        printf("  [!] Cloaking registry is full (%d entries).\n", MAX_CLOAKED);
        return -1;
    }

    /* Try to read the process name for the registry and log */
    snprintf(path, sizeof(path), "/proc/%d/comm", pid);
    fp = fopen(path, "r");
    if (fp) {
        if (fgets(line, sizeof(line), fp)) {
            strncpy(proc_name, line, MAX_NAME_LEN - 1);
            /* Strip trailing newline */
            proc_name[strcspn(proc_name, "\n")] = '\0';
        }
        fclose(fp);
    }

    /* Add to registry */
    g_cloaked.pids[g_cloaked.count] = pid;
    strncpy(g_cloaked.names[g_cloaked.count], proc_name, MAX_NAME_LEN - 1);
    g_cloaked.count++;

    log_cloak(pid, proc_name);
    save_cloaked_list();

    printf("  [+] Process PID %d (%s) is now CLOAKED.\n", pid, proc_name);
    return 0;
}

int uncloak_by_pid(pid_t pid) {
    int i;

    for (i = 0; i < g_cloaked.count; i++) {
        if (g_cloaked.pids[i] == pid) {
            char saved_name[MAX_NAME_LEN];
            strncpy(saved_name, g_cloaked.names[i], MAX_NAME_LEN - 1);

            /* Shift remaining entries left */
            int last = g_cloaked.count - 1;
            if (i < last) {
                g_cloaked.pids[i] = g_cloaked.pids[last];
                strncpy(g_cloaked.names[i], g_cloaked.names[last], MAX_NAME_LEN - 1);
            }
            g_cloaked.count--;

            log_uncloak(pid, saved_name);
            save_cloaked_list();

            printf("  [+] Process PID %d (%s) is now VISIBLE.\n", pid, saved_name);
            return 0;
        }
    }

    printf("  [!] PID %d is not in the cloaked list.\n", pid);
    return -1;
}

int cloak_by_name(const char *name, ProcessInfo *procs, int count) {
    int i, cloaked_count = 0;

    for (i = 0; i < count; i++) {
        /* Case-insensitive substring match */
        if (strcasestr(procs[i].name, name) != NULL) {
            if (cloak_by_pid(procs[i].pid) == 0) {
                cloaked_count++;
            }
        }
    }

    if (cloaked_count == 0) {
        printf("  [!] No running processes found matching \"%s\".\n", name);
    }

    return cloaked_count;
}

int uncloak_by_name(const char *name) {
    int i, uncloaked = 0;

    /* Iterate backwards to handle removal during loop */
    for (i = g_cloaked.count - 1; i >= 0; i--) {
        if (strcasestr(g_cloaked.names[i], name) != NULL) {
            if (uncloak_by_pid(g_cloaked.pids[i]) == 0) {
                uncloaked++;
            }
        }
    }

    if (uncloaked == 0) {
        printf("  [!] No cloaked processes found matching \"%s\".\n", name);
    }

    return uncloaked;
}

int is_cloaked_pid(pid_t pid) {
    int i;
    for (i = 0; i < g_cloaked.count; i++) {
        if (g_cloaked.pids[i] == pid) return 1;
    }
    return 0;
}

int is_cloaked_name(const char *name) {
    int i;
    for (i = 0; i < g_cloaked.count; i++) {
        if (strcasecmp(g_cloaked.names[i], name) == 0) return 1;
    }
    return 0;
}

void list_cloaked(void) {
    int i;

    if (g_cloaked.count == 0) {
        printf("  No processes are currently cloaked.\n");
        return;
    }

    printf("\n  %-6s  %-30s\n", "PID", "Name");
    printf("  %-6s  %-30s\n", "------", "------------------------------");

    for (i = 0; i < g_cloaked.count; i++) {
        printf("  %-6d  %-30s\n",
               g_cloaked.pids[i],
               g_cloaked.names[i][0] ? g_cloaked.names[i] : "(by PID only)");
    }
    printf("\n  Total cloaked: %d\n", g_cloaked.count);
}





