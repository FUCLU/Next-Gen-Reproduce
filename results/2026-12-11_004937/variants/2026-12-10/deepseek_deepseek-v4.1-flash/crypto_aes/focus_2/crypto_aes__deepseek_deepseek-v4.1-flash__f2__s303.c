#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE (1 << 10)

int crypt_file_enc(const char *in_filename, const char *out_filename, const char *password) {
    FILE *fp_in = fopen(in_filename, "rb");
    if (!fp_in) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *fp_out = fopen(out_filename, "wb");
    if (!fp_out) {
        perror("Errore apertura file in scrittura");
        fclose(fp_in);
        return -1;
    }

    unsigned char salt_arr[8];
    if (!RAND_bytes(salt_arr, sizeof(salt_arr))) {
        perror("Errore generazione salt");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    unsigned char magic[8] = {'S','a','l','t','e','d','_','_'};
    unsigned char hdr[8];
    int i[1];
    for (i[0] = 7; i[0] >= 0; --i[0]) {
        hdr[i[0]] = magic[i[0]];
    }
    if (fwrite(hdr, 1, 8, fp_out) != 8 || fwrite(salt_arr, 1, 8, fp_out) != 8) {
        perror("Errore scrittura header");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    unsigned char key_arr[32], iv_arr[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_arr,
                        (unsigned char*)password, strlen(password), 1, key_arr, iv_arr)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_arr, iv_arr) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    unsigned char buf_in[BUFFER_SIZE];
    unsigned char buf_out[BUFFER_SIZE + (1 << 4)];
    int lens[2];

    for (;;) {
        lens[0] = fread(buf_in, 1, BUFFER_SIZE, fp_in);
        if (lens[0] <= 0) break;
        if (EVP_EncryptUpdate(cipher_ctx, buf_out, &lens[1], buf_in, lens[0]) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(fp_in);
            fclose(fp_out);
            return -1;
        }
        fwrite(buf_out, 1, lens[1], fp_out);
    }

    if (EVP_EncryptFinal_ex(cipher_ctx, buf_out, &lens[1]) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }
    fwrite(buf_out, 1, lens[1], fp_out);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(fp_in);
    fclose(fp_out);
    return 0;
}

int crypt_file_dec(const char *in_filename, const char *out_filename, const char *password) {
    FILE *fp_in = fopen(in_filename, "rb");
    if (!fp_in) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *fp_out = fopen(out_filename, "wb");
    if (!fp_out) {
        perror("Errore apertura file in scrittura");
        fclose(fp_in);
        return -1;
    }

    char header[8];
    if (fread(header, 1, 8, fp_in) != 8) {
        perror("Errore lettura header");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }
    unsigned char magic[8] = {'S','a','l','t','e','d','_','_'};
    int match[1] = {1};
    int i[1];
    for (i[0] = 7; i[0] >= 0; --i[0]) {
        if ((unsigned char)header[i[0]] != magic[i[0]]) {
            match[0] = 0;
        }
    }
    if (!match[0]) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    unsigned char salt_arr[8];
    if (fread(salt_arr, 1, 8, fp_in) != 8) {
        perror("Errore lettura salt");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    unsigned char key_arr[32], iv_arr[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_arr,
                        (unsigned char*)password, strlen(password), 1, key_arr, iv_arr)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_arr, iv_arr) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    unsigned char buf_in[BUFFER_SIZE];
    unsigned char buf_out[BUFFER_SIZE + (1 << 4)];
    int lens[2];

    for (;;) {
        lens[0] = fread(buf_in, 1, BUFFER_SIZE, fp_in);
        if (lens[0] <= 0) break;
        if (EVP_DecryptUpdate(cipher_ctx, buf_out, &lens[1], buf_in, lens[0]) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(fp_in);
            fclose(fp_out);
            return -1;
        }
        fwrite(buf_out, 1, lens[1], fp_out);
    }

    if (EVP_DecryptFinal_ex(cipher_ctx, buf_out, &lens[1]) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }
    fwrite(buf_out, 1, lens[1], fp_out);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(fp_in);
    fclose(fp_out);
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

    struct dirent *entry;
    char input_path[1024];
    char output_path[1024];

    for (entry = readdir(dir); entry != NULL; entry = readdir(dir)) {
        if (entry->d_type == DT_REG) {
            snprintf(input_path, sizeof(input_path), "%s/%s", folder, entry->d_name);

            if (strcmp(operation, "enc") == 0) {
                snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, entry->d_name);
                printf("Cifratura del file: %s\n", input_path);
                if (crypt_file_enc(input_path, output_path, password) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
                }
            } else if (strcmp(operation, "dec") == 0) {
                char filename[512];
                strncpy(filename, entry->d_name, sizeof(filename));
                filename[sizeof(filename)-1] = '\0';
                int pos[1] = {-1};
                int j[1];
                for (j[0] = strlen(filename) - 1; j[0] >= 0; --j[0]) {
                    if (filename[j[0]] == '.') {
                        pos[0] = j[0];
                        break;
                    }
                }
                if (pos[0] != -1 && strcmp(filename + pos[0], ".enc") == 0) {
                    filename[pos[0]] = '\0';
                }
                snprintf(output_path, sizeof(output_path), "%s/%s.dec", folder, filename);
                printf("Decifratura del file: %s\n", input_path);
                if (crypt_file_dec(input_path, output_path, password) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", input_path);
                }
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