
#include "../include/cloak.h"
#include <termios.h>

unsigned int simple_hash(const char *str) {
    unsigned int hash = 5381;
    int c;

    while ((c = (unsigned char)*str++) != '\0') {
        hash = ((hash << 5) + hash) ^ (unsigned int)c;
    }
    return hash;
}

/* ─── read_password_silent() ───────────────────────────────────────────────── */
/*
 * Reads a password from stdin without echoing characters.
 * Uses termios to temporarily disable terminal echo.
 */
static void read_password_silent(char *buf, int maxlen) {
    struct termios old_term, new_term;

    /* Save current terminal settings */
    tcgetattr(STDIN_FILENO, &old_term);
    new_term = old_term;

    /* Disable echo */
    new_term.c_lflag &= ~(ECHO | ECHOE | ECHOK | ECHONL);
    tcsetattr(STDIN_FILENO, TCSANOW, &new_term);

    /* Read password */
    if (fgets(buf, maxlen, stdin)) {
        buf[strcspn(buf, "\n")] = '\0';  /* Strip newline */
    }

    /* Restore original terminal settings */
    tcsetattr(STDIN_FILENO, TCSANOW, &old_term);
    printf("\n");  /* Print newline since Enter was suppressed */
}

/* ─── password_file_exists() ───────────────────────────────────────────────── */
/*
 * Returns 1 if the password hash file exists, 0 otherwise.
 */
int password_file_exists(void) {
    return access(PASSWD_FILE, F_OK) == 0;
}

/* ─── setup_password() ─────────────────────────────────────────────────────── */
/*
 * First-time setup: prompts admin to create a password and stores the hash.
 * Also allows password reset if the hash file is deleted manually.
 */
void setup_password(void) {
    char pass1[128], pass2[128];
    unsigned int hash;
    FILE *fp;

    printf("\n  ╔══════════════════════════════════════╗\n");
    printf("  ║      ADMIN PASSWORD SETUP            ║\n");
    printf("  ╚══════════════════════════════════════╝\n\n");
    printf("  No admin password found. Please create one.\n\n");

    while (1) {
        printf("  Enter new password: ");
        fflush(stdout);
        read_password_silent(pass1, sizeof(pass1));

        if (strlen(pass1) < 4) {
            printf("  [!] Password must be at least 4 characters.\n\n");
            continue;
        }

        printf("  Confirm password:   ");
        fflush(stdout);
        read_password_silent(pass2, sizeof(pass2));

        if (strcmp(pass1, pass2) != 0) {
            printf("  [!] Passwords do not match. Try again.\n\n");
            continue;
        }

        break;
    }

    /* Hash and store */
    hash = simple_hash(pass1);

    /* Ensure config directory exists */
    mkdir("config", 0700);

    fp = fopen(PASSWD_FILE, "w");
    if (!fp) {
        perror("  [!] Cannot create password file");
        return;
    }

    fprintf(fp, "%u\n", hash);
    fclose(fp);

    /* Restrict permissions: only owner can read */
    chmod(PASSWD_FILE, 0600);

    printf("  [+] Password set successfully.\n\n");
}

/* ─── verify_password() ────────────────────────────────────────────────────── */
/*
 * Prompts for admin password and verifies against stored hash.
 *
 * Returns:
 *   1 - password correct
 *   0 - password incorrect
 */
int verify_password(const char *input) {
    FILE *fp;
    unsigned int stored_hash, input_hash;

    fp = fopen(PASSWD_FILE, "r");
    if (!fp) {
        printf("  [!] Password file not found. Run setup first.\n");
        return 0;
    }

    if (fscanf(fp, "%u", &stored_hash) != 1) {
        fclose(fp);
        printf("  [!] Corrupted password file.\n");
        return 0;
    }
    fclose(fp);

    input_hash = simple_hash(input);
    return (input_hash == stored_hash) ? 1 : 0;
}

/* ─── prompt_admin_login() ─────────────────────────────────────────────────── */
/*
 * Exported function: prompts for admin password with retry limit.
 * Returns 1 on success, 0 after max attempts.
 */
int prompt_admin_login(void) {
    char input[128];
    int attempts = 0;
    int max_attempts = 3;

    printf("\n  ┌──────────────────────────────────┐\n");
    printf("  │        ADMIN AUTHENTICATION      │\n");
    printf("  └──────────────────────────────────┘\n\n");

    while (attempts < max_attempts) {
        printf("  Password (%d/%d): ", attempts + 1, max_attempts);
        fflush(stdout);
        read_password_silent(input, sizeof(input));

        if (verify_password(input)) {
            log_login_attempt(1);
            printf("  [+] Authentication successful.\n\n");
            return 1;
        }

        attempts++;
        log_login_attempt(0);

        if (attempts < max_attempts) {
            printf("  [!] Incorrect password. %d attempt(s) remaining.\n\n",
                   max_attempts - attempts);
        }
    }

    printf("  [!] Too many failed attempts. Access denied.\n\n");
    return 0;
}
