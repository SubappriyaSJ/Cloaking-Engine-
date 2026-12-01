#include "../include/cloak.h"

/* ─── ANSI Color Codes ─────────────────────────────────────────────────────── */
#define RESET       "\033[0m"
#define BOLD        "\033[1m"
#define DIM         "\033[2m"
#define RED         "\033[31m"
#define GREEN       "\033[32m"
#define YELLOW      "\033[33m"
#define BLUE        "\033[34m"
#define MAGENTA     "\033[35m"
#define CYAN        "\033[36m"
#define WHITE       "\033[37m"
#define BG_RED      "\033[41m"
#define BG_GREEN    "\033[42m"

/* ─── clear_screen() ───────────────────────────────────────────────────────── */
void clear_screen(void) {
    printf("\033[2J\033[H");   /* ANSI: clear screen + move cursor to top-left */
    fflush(stdout);
}

/* ─── print_separator() ────────────────────────────────────────────────────── */
void print_separator(int width, char ch) {
    int i;
    printf("  " CYAN);
    for (i = 0; i < width; i++) putchar(ch);
    printf(RESET "\n");
}

/* ─── print_header() ───────────────────────────────────────────────────────── */
void print_header(const char *title) {
    printf("\n  " CYAN BOLD "[ %s ]" RESET "\n", title);
    print_separator(60, '-');
}

/* ─── display_banner() ─────────────────────────────────────────────────────── */
void display_banner(void) {
    printf("\n");
    printf(CYAN "  ╔══════════════════════════════════════════════════════════╗\n" RESET);
    printf(CYAN "  ║" RESET BOLD "     USER SPACE CLOAKING ENGINE  v1.0                   " CYAN "║\n" RESET);
    printf(CYAN "  ║" RESET DIM "     System Call Interception via LD_PRELOAD              " CYAN "║\n" RESET);
    printf(CYAN "  ╚══════════════════════════════════════════════════════════╝\n" RESET);
    printf("\n");
}

void display_menu(int is_admin) {
    printf("\n");
    print_separator(62, '=');

    if (is_admin) {
        printf("  " GREEN BOLD "[ADMIN MODE ACTIVE]" RESET "\n");
    } else {
        printf("  " YELLOW "[ Guest Mode ]" RESET "  Login as admin to cloak/uncloak processes.\n");
    }

    print_separator(62, '-');

    printf("  " CYAN "PROCESS MANAGEMENT:\n" RESET);
    printf("  " WHITE "  1" RESET " │ List all running processes\n");
    printf("  " WHITE "  2" RESET " │ Refresh process list\n");
    printf("  " WHITE "  3" RESET " │ Show cloaked processes\n");
    printf("  " WHITE "  4" RESET " │ Show process details by PID\n");

    if (is_admin) {
        printf("\n  " CYAN "CLOAKING (ADMIN):\n" RESET);
        printf("  " WHITE "  5" RESET " │ Cloak process by PID\n");
        printf("  " WHITE "  6" RESET " │ Cloak process by name\n");
        printf("  " WHITE "  7" RESET " │ Uncloak process by PID\n");
        printf("  " WHITE "  8" RESET " │ Uncloak process by name\n");
        printf("  " WHITE "  9" RESET " │ Uncloak ALL processes\n");
        printf("\n  " CYAN "ADMIN:\n" RESET);
        printf("  " WHITE " 10" RESET " │ Change admin password\n");
        printf("  " WHITE " 11" RESET " │ View audit log\n");
        printf("  " WHITE " 12" RESET " │ Logout from admin mode\n");
    } else {
        printf("\n  " CYAN "ACCESS:\n" RESET);
        printf("  " WHITE "  5" RESET " │ Login as admin\n");
    }

    printf("\n  " WHITE "  0" RESET " │ Exit\n");
    print_separator(62, '=');
    printf("  " YELLOW "Enter choice: " RESET);
    fflush(stdout);
}

static const char *state_desc(char state) {
    switch (state) {
        case 'R': return "Running";
        case 'S': return "Sleeping";
        case 'D': return "Waiting";
        case 'Z': return "Zombie";
        case 'T': return "Stopped";
        case 'X': return "Dead";
        default:  return "Unknown";
    }
}

void display_processes(ProcessInfo *procs, int count, int show_all) {
    int i, displayed = 0;

    printf("\n");
    /* Table header */
    printf("  " CYAN BOLD
           "%-7s %-6s %-16s %-8s %-6s %-6s %-8s %-10s\n" RESET,
           "PID", "PPID", "NAME", "STATE", "CPU%", "MEM%", "RSS(KB)", "USER");
    print_separator(76, '-');

    for (i = 0; i < count; i++) {
        ProcessInfo *p = &procs[i];

        /* In non-admin view, skip cloaked processes entirely */
        if (!show_all && p->is_cloaked) continue;

        if (p->is_cloaked) {
            /* Highlight cloaked entries in red */
            printf("  " RED "%-7d %-6d %-16s %-8s %5.1f%% %5.1f%% %-8ld %-10s  " RESET
                   BG_RED WHITE " HIDDEN " RESET "\n",
                   p->pid, p->ppid,
                   p->name, state_desc(p->state),
                   p->cpu_percent, p->mem_percent,
                   p->vmrss, p->user);
        } else {
            /* Normal process */
            const char *state_color = (p->state == 'R') ? GREEN : WHITE;
            printf("  %s%-7d" RESET " %-6d %-16s %-8s %5.1f%% %5.1f%% %-8ld %-10s\n",
                   state_color,
                   p->pid, p->ppid,
                   p->name, state_desc(p->state),
                   p->cpu_percent, p->mem_percent,
                   p->vmrss, p->user);
        }
        displayed++;
    }

    print_separator(76, '-');
    printf("  " YELLOW "Total visible: %d" RESET, displayed);
    if (g_cloaked.count > 0) {
        printf("  │  " RED "Cloaked: %d" RESET, g_cloaked.count);
    }
    printf("\n\n");
}

void display_process_detail(ProcessInfo *p) {
    if (!p) {
        printf("  [!] Process not found.\n");
        return;
    }

    print_header("PROCESS DETAIL");

    printf("  " CYAN "PID:       " RESET "%-10d", p->pid);
    printf("  " CYAN "Parent PID:" RESET " %d\n", p->ppid);
    printf("  " CYAN "Name:      " RESET "%-30s\n", p->name);
    printf("  " CYAN "State:     " RESET "%c - %s\n", p->state,
           (p->state == 'R') ? "Running" :
           (p->state == 'S') ? "Sleeping" :
           (p->state == 'D') ? "Uninterruptible Wait" :
           (p->state == 'Z') ? "Zombie" :
           (p->state == 'T') ? "Stopped" : "Other");
    printf("  " CYAN "User:      " RESET "%s\n", p->user);
    printf("  " CYAN "CPU Usage: " RESET "%.2f%%\n", p->cpu_percent);
    printf("  " CYAN "Mem Usage: " RESET "%.2f%%  (RSS: %ld KB  |  Virtual: %ld KB)\n",
           p->mem_percent, p->vmrss, p->vmsize);
    printf("  " CYAN "Command:   " RESET "%s\n", p->cmdline);
    printf("  " CYAN "Cloaked:   " RESET "%s\n",
           p->is_cloaked ? RED "YES (hidden from system tools)" RESET
                         : GREEN "NO" RESET);
    print_separator(60, '-');
}

/* ─── display_cloaked_list() ───────────────────────────────────────────────── */
void display_cloaked_list(void) {
    print_header("CURRENTLY CLOAKED PROCESSES");
    list_cloaked();
}

void display_log_tail(int lines) {
    FILE *fp;
    char  line[MAX_LINE_LEN];
    char  buffer[100][MAX_LINE_LEN];  /* Ring buffer for last N lines */
    int   idx = 0, total = 0, i;

    print_header("AUDIT LOG (last 20 entries)");

    fp = fopen(LOG_FILE, "r");
    if (!fp) {
        printf("  No log file found at: %s\n\n", LOG_FILE);
        return;
    }

    /* Read all lines into ring buffer */
    while (fgets(line, sizeof(line), fp)) {
        strncpy(buffer[idx % 100], line, MAX_LINE_LEN - 1);
        idx++;
        total++;
    }
    fclose(fp);

    if (total == 0) {
        printf("  Log file is empty.\n\n");
        return;
    }

    /* Print the last 'lines' entries */
    int start = (total > lines) ? total - lines : 0;
    for (i = start; i < total; i++) {
        char *entry = buffer[i % 100];
        /* Color-code by action type */
        if (strstr(entry, "CLOAK"))        printf("  " RED    "%s" RESET, entry);
        else if (strstr(entry, "UNCLOAK")) printf("  " GREEN  "%s" RESET, entry);
        else if (strstr(entry, "AUTH"))    printf("  " YELLOW "%s" RESET, entry);
        else if (strstr(entry, "SYSTEM"))  printf("  " CYAN   "%s" RESET, entry);
        else                               printf("  %s", entry);
    }
    printf("\n");
}













