#include "../include/cloak.h"

static void get_timestamp(char *buf, int bufsize) {
    time_t     now;
    struct tm *tm_info;

    time(&now);
    tm_info = localtime(&now);
    strftime(buf, bufsize, "%Y-%m-%d %H:%M:%S", tm_info);
}

/* ─── ensure_log_dir() ─────────────────────────────────────────────────────── */
static void ensure_log_dir(void) {
    mkdir("logs", 0755);
}

void log_action(const char *action, const char *detail) {
    FILE *fp;
    char  timestamp[32];

    ensure_log_dir();

    fp = fopen(LOG_FILE, "a");
    if (!fp) return;  /* Silent fail; logging should never crash the app */

    get_timestamp(timestamp, sizeof(timestamp));
    fprintf(fp, "[%s] %-10s | %s\n", timestamp, action, detail);
    fclose(fp);
}

void log_cloak(pid_t pid, const char *name) {
    char detail[256];
    snprintf(detail, sizeof(detail), "PID=%-6d  Name=%s", pid, name);
    log_action("CLOAK", detail);
}

void log_uncloak(pid_t pid, const char *name) {
    char detail[256];
    snprintf(detail, sizeof(detail), "PID=%-6d  Name=%s", pid, name);
    log_action("UNCLOAK", detail);
}

void log_login_attempt(int success) {
    char detail[128];
    char timestamp[32];
    get_timestamp(timestamp, sizeof(timestamp));

    snprintf(detail, sizeof(detail),
             "Result=%-8s  User=root",
             success ? "SUCCESS" : "FAILED");

    log_action("AUTH-LOGIN", detail);
}

void log_startup(void) {
    char detail[128];
    snprintf(detail, sizeof(detail), "PID=%-6d  Event=APPLICATION_STARTED", getpid());
    log_action("SYSTEM", detail);
}

void log_shutdown(void) {
    char detail[128];
    snprintf(detail, sizeof(detail), "PID=%-6d  Event=APPLICATION_STOPPED", getpid());
    log_action("SYSTEM", detail);
}
