
#include "../include/cloak.h"

static void uid_to_username(uid_t uid, char *buf, int bufsize) {
    struct passwd *pw = getpwuid(uid);
    if (pw) {
        strncpy(buf, pw->pw_name, bufsize - 1);
        buf[bufsize - 1] = '\0';
    } else {
        snprintf(buf, bufsize, "%d", (int)uid);
    }
}
int read_proc_stat(pid_t pid, ProcessInfo *proc) {
    char path[MAX_PATH_LEN];
    FILE *fp;
    char line[MAX_LINE_LEN];
    char comm[MAX_NAME_LEN];
    char state;
    pid_t ppid;
    long utime, stime;

    snprintf(path, sizeof(path), "/proc/%d/stat", pid);
    fp = fopen(path, "r");
    if (!fp) return -1;

    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    char *name_start = strchr(line, '(');
    char *name_end   = strrchr(line, ')');
    if (!name_start || !name_end) return -1;

    /* Extract process name between parentheses */
    int name_len = (int)(name_end - name_start - 1);
    if (name_len >= MAX_NAME_LEN) name_len = MAX_NAME_LEN - 1;
    strncpy(comm, name_start + 1, name_len);
    comm[name_len] = '\0';

    /* Parse fields after the closing ')' */
    char *rest = name_end + 2;  /* skip ') ' */
    unsigned long dummy_ul;
    int dummy_i;

    int parsed = sscanf(rest,
        "%c %d %d %d %d %d %lu"
        " %lu %lu %lu %lu %lu %lu",
        &state, &ppid,
        &dummy_i, &dummy_i, &dummy_i, &dummy_i, &dummy_ul,
        &dummy_ul, &dummy_ul, &dummy_ul, &dummy_ul,
        &utime, &stime
    );

    if (parsed < 13) return -1;

    proc->pid   = pid;
    proc->ppid  = ppid;
    proc->state = state;
    proc->utime = utime;
    proc->stime = stime;
    strncpy(proc->name, comm, MAX_NAME_LEN - 1);
    proc->name[MAX_NAME_LEN - 1] = '\0';

    return 0;
}

int read_proc_status(pid_t pid, ProcessInfo *proc) {
    char path[MAX_PATH_LEN];
    FILE *fp;
    char line[MAX_LINE_LEN];
    uid_t uid = 0;

    snprintf(path, sizeof(path), "/proc/%d/status", pid);
    fp = fopen(path, "r");
    if (!fp) return -1;

    proc->vmrss  = 0;
    proc->vmsize = 0;

    while (fgets(line, sizeof(line), fp)) {
        long val;
        if (sscanf(line, "VmRSS: %ld", &val) == 1) {
            proc->vmrss = val;          /* Already in kB from /proc */
        } else if (sscanf(line, "VmSize: %ld", &val) == 1) {
            proc->vmsize = val;
        } else if (sscanf(line, "Uid: %u", &uid) == 1) {
            uid_to_username(uid, proc->user, sizeof(proc->user));
        }
    }

    fclose(fp);
    return 0;
}

int read_proc_cmdline(pid_t pid, ProcessInfo *proc) {
    char path[MAX_PATH_LEN];
    FILE *fp;
    int  i, len;

    snprintf(path, sizeof(path), "/proc/%d/cmdline", pid);
    fp = fopen(path, "r");
    if (!fp) {
        strncpy(proc->cmdline, proc->name, MAX_CMDLINE_LEN - 1);
        return 0;
    }

    len = fread(proc->cmdline, 1, MAX_CMDLINE_LEN - 1, fp);
    fclose(fp);

    if (len <= 0) {
        /* Kernel thread: wrap name in brackets like ps does */
        snprintf(proc->cmdline, MAX_CMDLINE_LEN, "[%s]", proc->name);
        return 0;
    }

    proc->cmdline[len] = '\0';

    /* Replace null separators between args with spaces */
    for (i = 0; i < len - 1; i++) {
        if (proc->cmdline[i] == '\0') {
            proc->cmdline[i] = ' ';
        }
    }

    return 0;
}

float get_total_memory_mb(void) {
    FILE *fp;
    char line[256];
    long total_kb = 0;

    fp = fopen("/proc/meminfo", "r");
    if (!fp) return 1024.0f;

    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "MemTotal: %ld", &total_kb) == 1) {
            break;
        }
    }
    fclose(fp);

    return (float)total_kb / 1024.0f;
}

int read_processes(ProcessInfo *procs, int max_count) {
    DIR           *proc_dir;
    struct dirent *entry;
    int            count = 0;
    float          total_mem_mb;
    long           hz;          /* Clock ticks per second */
    double         uptime_sec;
    int            num_cpus;
    FILE          *fp;

    proc_dir = opendir("/proc");
    if (!proc_dir) {
        perror("opendir /proc");
        return 0;
    }

    /* Get system clock ticks per second (usually 100 or 250) */
    hz = sysconf(_SC_CLK_TCK);
    if (hz <= 0) hz = 100;

    /* Read system uptime from /proc/uptime */
    uptime_sec = 1.0;
    fp = fopen("/proc/uptime", "r");
    if (fp) {
        fscanf(fp, "%lf", &uptime_sec);
        fclose(fp);
    }

    /* Get CPU count for normalizing CPU% */
    num_cpus = (int)sysconf(_SC_NPROCESSORS_ONLN);
    if (num_cpus < 1) num_cpus = 1;

    total_mem_mb = get_total_memory_mb();

    /* Iterate over all /proc entries */
    while ((entry = readdir(proc_dir)) != NULL && count < max_count) {

        /* Skip non-numeric entries (not PIDs) */
        pid_t pid = (pid_t)atoi(entry->d_name);
        if (pid <= 0) continue;

        ProcessInfo *p = &procs[count];
        memset(p, 0, sizeof(ProcessInfo));
        p->pid = pid;

        /* Read each /proc/<pid>/ file - skip process on any failure */
        if (read_proc_stat(pid, p)   < 0) continue;
        if (read_proc_status(pid, p) < 0) continue;
        read_proc_cmdline(pid, p);   /* Non-fatal if cmdline missing */

        /* Compute CPU usage percentage */
        double total_time = (double)(p->utime + p->stime) / (double)hz;
        double elapsed    = uptime_sec;
        if (elapsed > 0.0) {
            p->cpu_percent = (float)((total_time / elapsed) * 100.0 / num_cpus);
            if (p->cpu_percent > 100.0f) p->cpu_percent = 100.0f;
        }

        /* Compute memory usage percentage */
        if (total_mem_mb > 0.0f) {
            float rss_mb = (float)p->vmrss / 1024.0f;
            p->mem_percent = (rss_mb / total_mem_mb) * 100.0f;
            if (p->mem_percent > 100.0f) p->mem_percent = 100.0f;
        }

        /* Mark if this process is currently cloaked */
        p->is_cloaked = is_cloaked_pid(pid) || is_cloaked_name(p->name);

        count++;
    }

    closedir(proc_dir);
    return count;
}








































