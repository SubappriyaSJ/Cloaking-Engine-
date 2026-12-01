
#include "../include/cloak.h"

static void ensure_directories(void) {
    mkdir("config", 0755);
    mkdir("logs",   0755);
}
int save_cloaked_list(void) {
    FILE *fp;
    int   i;
    time_t now;
    char   timestamp[64];

    ensure_directories();

    fp = fopen(CONFIG_FILE, "w");
    if (!fp) {
        perror("  [!] Cannot open config file for writing");
        return -1;
    }
    time(&now);
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", localtime(&now));

    fprintf(fp, "# User Space Cloaking Engine - Cloaked Process List\n");
    fprintf(fp, "# Last saved: %s\n", timestamp);
    fprintf(fp, "# Format: PID:NAME\n");
    fprintf(fp, "# Lines starting with '#' are comments.\n\n");

    for (i = 0; i < g_cloaked.count; i++) {
        fprintf(fp, "%d:%s\n", g_cloaked.pids[i], g_cloaked.names[i]);
    }

    fclose(fp);
    return 0;
}
int load_cloaked_list(void) {
    FILE *fp;
    char  line[MAX_LINE_LEN];
    int   loaded = 0;

    ensure_directories();

    fp = fopen(CONFIG_FILE, "r");
    if (!fp) {
        /* File doesn't exist on first run - this is normal */
        return -1;
    }

    g_cloaked.count = 0;  /* Reset before loading */

    while (fgets(line, sizeof(line), fp) && g_cloaked.count < MAX_CLOAKED) {
        /* Skip blank lines and comments */
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;

        /* Strip trailing newline */
        line[strcspn(line, "\r\n")] = '\0';

        /* Parse PID:NAME */
        char *colon = strchr(line, ':');
        if (!colon) continue;  /* Malformed line, skip */

        *colon = '\0';
        char *pid_str  = line;
        char *name_str = colon + 1;

        pid_t pid = (pid_t)atoi(pid_str);
        if (pid <= 0) continue;

        /* Check if the PID still exists (skip stale entries) */
        char proc_path[64];
        snprintf(proc_path, sizeof(proc_path), "/proc/%d", pid);
        if (access(proc_path, F_OK) != 0) {
            /* Process no longer running - silently skip */
            continue;
        }

        /* Add to registry */
        g_cloaked.pids[g_cloaked.count] = pid;
        strncpy(g_cloaked.names[g_cloaked.count], name_str, MAX_NAME_LEN - 1);
        g_cloaked.names[g_cloaked.count][MAX_NAME_LEN - 1] = '\0';
        g_cloaked.count++;
        loaded++;
    }

    fclose(fp);

    if (loaded > 0) {
        printf("  [*] Loaded %d cloaked process(es) from config.\n", loaded);
    }

    return loaded;
}



