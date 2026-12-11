#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

void handle_file(const char *operation, const char *path, const char *password) {
    if (strcmp(operation, "enc") == 0) {
        char output_path[1024];
        snprintf(output_path, sizeof(output_path), "%s.enc", path);
        printf("Cifratura del file: %s\n", path);
        if (encrypt_file(path, output_path, password) != 0) {
            fprintf(stderr, "Errore durante la cifratura di %s\n", path);
        }
    } else if (strcmp(operation, "dec") == 0) {
        char output_path[1024];
        char filename[512];
        strncpy(filename, path, sizeof(filename));
        filename[sizeof(filename)-1] = '\0';
        char *dot = strrchr(filename, '.');
        if (dot && strcmp(dot, ".enc") == 0) {
            *dot = '\0';
        }
        snprintf(output_path, sizeof(output_path), "%s.dec", filename);
        printf("Decifratura del file: %s\n", path);
        if (decrypt_file(path, output_path, password) != 0) {
            fprintf(stderr, "Errore durante la decifratura di %s\n", path);
        }
    } else {
        printf("Operazione non riconosciuta: %s\n", operation);
    }
}

int process_directory(const char *operation, const char *folder, const char *password, DIR *dir) {
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_REG) {
            char input_path[1024];
            snprintf(input_path, sizeof(input_path), "%s/%s", folder, entry->d_name);
            handle_file(operation, input_path, password);
        } else if (entry->d_type == DT_DIR && strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
            DIR *subdir = opendir(entry->d_name);
            if (subdir) {
                process_directory(operation, entry->d_name, password, subdir);
                closedir(subdir);
            }
        }
    }
    return 0;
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

    process_directory(operation, folder, password, dir);

    closedir(dir);
    return 0;
}