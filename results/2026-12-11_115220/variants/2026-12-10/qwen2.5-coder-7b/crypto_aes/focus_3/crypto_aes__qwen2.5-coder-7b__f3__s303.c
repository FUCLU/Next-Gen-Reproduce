#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

void process_file(const char *operation, const char *path, const char *password, int (*process)(const char *, const char *, const char *)) {
    FILE *fin = fopen(path, "rb");
    if (!fin) {
        perror("Errore apertura file in lettura");
        return;
    }
    FILE *fout = fopen(strcat(strdup(path), operation == "enc" ? ".enc" : ".dec"), "wb");
    if (!fout) {
        perror("Errore apertura file in scrittura");
        fclose(fin);
        return;
    }

    unsigned char salt[8];
    if (!RAND_bytes(salt, sizeof(salt))) {
        perror("Errore generazione salt");
        fclose(fin);
        fclose(fout);
        return;
    }

    // Scrive header "Salted__" seguito dal salt.
    if (fwrite("Salted__", 1, 8, fout) != 8 || fwrite(salt, 1, 8, fout) != 8) {
        perror("Errore scrittura header");
        fclose(fin);
        fclose(fout);
        return;
    }

    unsigned char key[32], iv[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)password, strlen(password), 1, key, iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(fin);
        fclose(fout);
        return;
    }

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        perror("Errore creazione contesto");
        fclose(fin);
        fclose(fout);
        return;
    }

    if (operation == "enc" ? EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1 : EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, operation == "enc" ? "Errore inizializzazione crittografia\n" : "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return;
    }

    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int inlen, outlen;

    while ((inlen = fread(inbuf, 1, BUFFER_SIZE, fin)) > 0) {
        if (operation == "enc" ? EVP_EncryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1 : EVP_DecryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
            fprintf(stderr, operation == "enc" ? "Errore durante aggiornamento crittografia\n" : "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(ctx);
            fclose(fin);
            fclose(fout);
            return;
        }
        fwrite(outbuf, 1, outlen, fout);
    }

    if (operation == "enc" ? EVP_EncryptFinal_ex(ctx, outbuf, &outlen) != 1 : EVP_DecryptFinal_ex(ctx, outbuf, &outlen) != 1) {
        fprintf(stderr, operation == "enc" ? "Errore finale di crittografia\n" : "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return;
    }
    fwrite(outbuf, 1, outlen, fout);

    EVP_CIPHER_CTX_free(ctx);
    fclose(fin);
    fclose(fout);
}

int encrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    return process_file("enc", in_filename, password, encrypt_file);
}

int decrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    return process_file("dec", in_filename, password, decrypt_file);
}

void process_directory(const char *operation, const char *folder, const char *password) {
    DIR *dir = opendir(folder);
    if (!dir) {
        perror("Errore apertura cartella");
        return;
    }

    struct dirent *entry;
    char input_path[1024];

    while ((entry = readdir(dir)) != NULL) {
        // Processa solo file regolari.
        if (entry->d_type == DT_REG) {
            snprintf(input_path, sizeof(input_path), "%s/%s", folder, entry->d_name);

            printf("%s del file: %s\n", operation == "enc" ? "Cifratura" : "Decifratura", input_path);
            if (operation == "enc" ? encrypt_file(input_path, NULL, password) != 0 : decrypt_file(input_path, NULL, password) != 0) {
                fprintf(stderr, "Errore durante %s di %s\n", operation == "enc" ? "cifratura" : "decifratura", input_path);
            }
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