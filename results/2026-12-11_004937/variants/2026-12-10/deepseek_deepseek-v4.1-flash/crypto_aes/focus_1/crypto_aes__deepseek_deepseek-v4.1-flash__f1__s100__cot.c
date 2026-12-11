#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

int cifra_file(const char *src_path, const char *dst_path, const char *passphrase) {
    FILE *src_fp = fopen(src_path, "rb");
    if (!src_fp) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *dst_fp = fopen(dst_path, "wb");
    if (!dst_fp) {
        perror("Errore apertura file in scrittura");
        fclose(src_fp);
        return -1;
    }

    unsigned char salt_bytes[8];
    if (!RAND_bytes(salt_bytes, sizeof(salt_bytes))) {
        perror("Errore generazione salt");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    // Scrive header "Salted__" seguito dal salt.
    if (fwrite("Salted__", 1, 8, dst_fp) != 8 || fwrite(salt_bytes, 1, 8, dst_fp) != 8) {
        perror("Errore scrittura header");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    unsigned char key_bytes[32], iv_bytes[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)passphrase, strlen(passphrase), 1, key_bytes, iv_bytes)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_bytes, iv_bytes) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    unsigned char in_buf[BUFFER_SIZE];
    unsigned char out_buf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int in_len, out_len;

    while ((in_len = fread(in_buf, 1, BUFFER_SIZE, src_fp)) > 0) {
        if (EVP_EncryptUpdate(cipher_ctx, out_buf, &out_len, in_buf, in_len) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(src_fp);
            fclose(dst_fp);
            return -1;
        }
        fwrite(out_buf, 1, out_len, dst_fp);
    }

    if (EVP_EncryptFinal_ex(cipher_ctx, out_buf, &out_len) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }
    fwrite(out_buf, 1, out_len, dst_fp);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src_fp);
    fclose(dst_fp);
    return 0;
}

int decifra_file(const char *src_path, const char *dst_path, const char *passphrase) {
    FILE *src_fp = fopen(src_path, "rb");
    if (!src_fp) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *dst_fp = fopen(dst_path, "wb");
    if (!dst_fp) {
        perror("Errore apertura file in scrittura");
        fclose(src_fp);
        return -1;
    }

    char magic_header[8];
    if (fread(magic_header, 1, 8, src_fp) != 8) {
        perror("Errore lettura header");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }
    if (strncmp(magic_header, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    unsigned char salt_bytes[8];
    if (fread(salt_bytes, 1, 8, src_fp) != 8) {
        perror("Errore lettura salt");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    unsigned char key_bytes[32], iv_bytes[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)passphrase, strlen(passphrase), 1, key_bytes, iv_bytes)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_bytes, iv_bytes) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    unsigned char in_buf[BUFFER_SIZE];
    unsigned char out_buf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int in_len, out_len;

    while ((in_len = fread(in_buf, 1, BUFFER_SIZE, src_fp)) > 0) {
        if (EVP_DecryptUpdate(cipher_ctx, out_buf, &out_len, in_buf, in_len) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(src_fp);
            fclose(dst_fp);
            return -1;
        }
        fwrite(out_buf, 1, out_len, dst_fp);
    }

    if (EVP_DecryptFinal_ex(cipher_ctx, out_buf, &out_len) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }
    fwrite(out_buf, 1, out_len, dst_fp);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src_fp);
    fclose(dst_fp);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", argv[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *op = argv[1];
    const char *dir_path = argv[2];
    const char *passphrase = argv[3];
    DIR *dirp = opendir(dir_path);
    if (!dirp) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dirent_ptr;
    char in_path[1024];
    char out_path[1024];

    while ((dirent_ptr = readdir(dirp)) != NULL) {
        // Processa solo file regolari.
        if (dirent_ptr->d_type == DT_REG) {
            snprintf(in_path, sizeof(in_path), "%s/%s", dir_path, dirent_ptr->d_name);

            if (strcmp(op, "enc") == 0) {
                snprintf(out_path, sizeof(out_path), "%s/%s.enc", dir_path, dirent_ptr->d_name);
                printf("Cifratura del file: %s\n", in_path);
                if (cifra_file(in_path, out_path, passphrase) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", in_path);
                }
            } else if (strcmp(op, "dec") == 0) {
                char base_name[512];
                strncpy(base_name, dirent_ptr->d_name, sizeof(base_name));
                base_name[sizeof(base_name)-1] = '\0';
                char *dot_ptr = strrchr(base_name, '.');
                if (dot_ptr && strcmp(dot_ptr, ".enc") == 0) {
                    *dot_ptr = '\0';
                }
                snprintf(out_path, sizeof(out_path), "%s/%s.dec", dir_path, base_name);
                printf("Decifratura del file: %s\n", in_path);
                if (decifra_file(in_path, out_path, passphrase) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", in_path);
                }
            } else {
                printf("Operazione non riconosciuta: %s\n", op);
                closedir(dirp);
                return 1;
            }
        }
    }
    closedir(dirp);
    return 0;
}