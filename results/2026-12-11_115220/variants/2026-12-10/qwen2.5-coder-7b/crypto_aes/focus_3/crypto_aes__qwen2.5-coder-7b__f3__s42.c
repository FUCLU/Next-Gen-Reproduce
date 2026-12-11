#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

void handle_file(const char *operation, const char *input_path, const char *output_path, const char *password) {
    if (strcmp(operation, "enc") == 0) {
        printf("Cifratura del file: %s\n", input_path);
        if (encrypt_file(input_path, output_path, password) != 0) {
            fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
        }
    } else if (strcmp(operation, "dec") == 0) {
        char filename[512];
        strncpy(filename, input_path, sizeof(filename));
        filename[sizeof(filename)-1] = '\0';
        char *dot = strrchr(filename, '.');
        if (dot && strcmp(dot, ".enc") == 0) {
            *dot = '\0';
        }
        snprintf(output_path, sizeof(output_path), "%s.dec", filename);
        printf("Decifratura del file: %s\n", input_path);
        if (decrypt_file(input_path, output_path, password) != 0) {
            fprintf(stderr, "Errore durante la decifratura di %s\n", input_path);
        }
    } else {
        printf("Operazione non riconosciuta: %s\n", operation);
    }
}

void process_directory(const char *operation, const char *folder, const char *password) {
    DIR *dir = opendir(folder);
    if (!dir) {
        perror("Errore apertura cartella");
        return;
    }

    struct dirent *entry;
    char input_path[1024];
    char output_path[1024];

    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_REG) {
            snprintf(input_path, sizeof(input_path), "%s/%s", folder, entry->d_name);
            snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, entry->d_name);
            handle_file(operation, input_path, output_path, password);
        }
    }
    closedir(dir);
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
    process_directory(operation, folder, password);
    return 0;
}