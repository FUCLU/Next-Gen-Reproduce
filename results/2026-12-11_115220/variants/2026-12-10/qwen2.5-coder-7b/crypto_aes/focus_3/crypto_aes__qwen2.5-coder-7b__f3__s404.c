#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

void process_file(const char *operation, const char *input_path, const char *output_path, const char *password, int (*process_func)(const char *, const char *, const char *)) {
    if (process_func(input_path, output_path, password) != 0) {
        fprintf(stderr, "Errore durante %s di %s\n", operation, input_path);
    }
}

int encrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    // Original function remains unchanged
}

int decrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    // Original function remains unchanged
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", argv[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *operation = argv[1];
    const char *folder = argv[2];
    const char *password = argv[3];
    DIR *dir = opendir(folder);
    if (!dir) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *entry;
    char input_path[1024];
    char output_path[1024];

    while ((entry = readdir(dir)) != NULL) {
        // Processa solo file regolari.
        if (entry->d_type == DT_REG) {
            snprintf(input_path, sizeof(input_path), "%s/%s", folder, entry->d_name);

            if (strcmp(operation, "enc") == 0) {
                snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, entry->d_name);
                printf("Cifratura del file: %s\n", input_path);
                process_file(operation, input_path, output_path, password, encrypt_file);
            } else if (strcmp(operation, "dec") == 0) {
                char filename[512];
                strncpy(filename, entry->d_name, sizeof(filename));
                filename[sizeof(filename)-1] = '\0';
                char *dot = strrchr(filename, '.');
                if (dot && strcmp(dot, ".enc") == 0) {
                    *dot = '\0';
                }
                snprintf(output_path, sizeof(output_path), "%s/%s.dec", folder, filename);
                printf("Decifratura del file: %s\n", input_path);
                process_file(operation, input_path, output_path, password, decrypt_file);
            } else {
                printf("Operazione non riconosciuta: %s\n", operation);
                closedir(dir);
                return 1;
            }
        }
    }
    closedir(dir);
    return 0;
}