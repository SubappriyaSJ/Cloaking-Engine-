#ifndef CLOAK_H
#define CLOAK_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <pwd.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>

/* ─── Configuration Constants ─────────────────────────────────────────────── */

#define MAX_PROCESSES       1024        /* Max processes to display           */
#define MAX_CLOAKED         256         /* Max simultaneously cloaked PIDs    */
#define MAX_NAME_LEN        256         /* Max process name length            */
#define MAX_PATH_LEN        512         /* Max file path length               */
#define MAX_LINE_LEN        1024        /* Max line length for file parsing   */
#define MAX_CMDLINE_LEN     2048        /* Max command line string            */

#define CONFIG_FILE         "config/cloaked.conf"   /* Persistence config     */
#define LOG_FILE            "logs/cloak.log"         /* Audit log file         */
#define PASSWD_FILE         "config/admin.hash"      /* Hashed password file   */

#define REFRESH_INTERVAL    3           /* Seconds between auto-refresh       */
#define DEFAULT_ADMIN_PASS  "admin123"  /* Default password (change on setup) */

/* ─── Process Information Structure ───────────────────────────────────────── */

typedef struct {
    pid_t   pid;                        /* Process ID                         */
    pid_t   ppid;                       /* Parent Process ID                  */
    char    name[MAX_NAME_LEN];         /* Process name (comm field)          */
    char    cmdline[MAX_CMDLINE_LEN];   /* Full command line                  */
    char    state;                      /* Process state (R/S/D/Z/T)         */
    char    user[64];                   /* Owner username                     */
    long    utime;                      /* User CPU time (jiffies)            */
    long    stime;                      /* System CPU time (jiffies)          */
    long    vmrss;                      /* Resident Set Size (KB)             */
    long    vmsize;                     /* Virtual memory size (KB)           */
    float   cpu_percent;                /* CPU usage percentage               */
    float   mem_percent;                /* Memory usage percentage            */
    int     is_cloaked;                 /* Flag: 1 if process is hidden       */
} ProcessInfo;

/* ─── Cloaked Process Registry ────────────────────────────────────────────── */

typedef struct {
    pid_t   pids[MAX_CLOAKED];          /* Array of cloaked PIDs              */
    char    names[MAX_CLOAKED][MAX_NAME_LEN]; /* Cloaked process names        */
    int     count;                      /* Number of currently cloaked procs  */
} CloakedRegistry;

/* ─── Global Registry (defined in cloak_core.c) ───────────────────────────── */
extern CloakedRegistry g_cloaked;

/* ─── Function Prototypes: proc.c ─────────────────────────────────────────── */
int     read_processes(ProcessInfo *procs, int max_count);
int     read_proc_stat(pid_t pid, ProcessInfo *proc);
int     read_proc_status(pid_t pid, ProcessInfo *proc);
int     read_proc_cmdline(pid_t pid, ProcessInfo *proc);
float   get_total_memory_mb(void);

/* ─── Function Prototypes: cloak_core.c ───────────────────────────────────── */
void    init_registry(void);
int     cloak_by_pid(pid_t pid);
int     uncloak_by_pid(pid_t pid);
int     cloak_by_name(const char *name, ProcessInfo *procs, int count);
int     uncloak_by_name(const char *name);
int     is_cloaked_pid(pid_t pid);
int     is_cloaked_name(const char *name);
void    list_cloaked(void);

/* ─── Function Prototypes: auth.c ─────────────────────────────────────────── */
int     verify_password(const char *input);
void    setup_password(void);
int     password_file_exists(void);
unsigned int simple_hash(const char *str);

/* ─── Function Prototypes: persist.c ──────────────────────────────────────── */
int     save_cloaked_list(void);
int     load_cloaked_list(void);

/* ─── Function Prototypes: logger.c ───────────────────────────────────────── */
void    log_action(const char *action, const char *detail);
void    log_cloak(pid_t pid, const char *name);
void    log_uncloak(pid_t pid, const char *name);
void    log_login_attempt(int success);

/* ─── Function Prototypes: ui.c ───────────────────────────────────────────── */
void    display_banner(void);
void    display_menu(int is_admin);
void    display_processes(ProcessInfo *procs, int count, int show_all);
void    display_cloaked_list(void);
void    clear_screen(void);
void    print_separator(int width, char ch);
void    print_header(const char *title);

#endif /* CLOAK_H */
