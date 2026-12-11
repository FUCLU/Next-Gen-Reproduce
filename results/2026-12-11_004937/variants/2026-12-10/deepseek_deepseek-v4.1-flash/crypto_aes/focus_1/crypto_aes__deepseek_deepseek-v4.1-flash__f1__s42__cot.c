#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

int crypto_encrypt_file(const char *p_infile, const char *p_outfile, const char *p_pass) {
    FILE *fp_in = fopen(p_infile, "rb");
    if (!fp_in) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *fp_out = fopen(p_outfile, "wb");
    if (!fp_out) {
        perror("Errore apertura file in scrittura");
        fclose(fp_in);
        return -1;
    }

    unsigned char salt_buf[8];
    if (!RAND_bytes(salt_buf, sizeof(salt_buf))) {
        perror("Errore generazione salt");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    // Scrive header "Salted__" seguito dal salt.
    if (fwrite("Salted__", 1, 8, fp_out) != 8 || fwrite(salt_buf, 1, 8, fp_out) != 8) {
        perror("Errore scrittura header");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    unsigned char key_buf[32], iv_buf[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_buf,
                        (unsigned char*)p_pass, strlen(p_pass), 1, key_buf, iv_buf)) {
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

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_buf, iv_buf) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    unsigned char in_buf[BUFFER_SIZE];
    unsigned char out_buf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int in_len, out_len;

    in_len = fread(in_buf, 1, BUFFER_SIZE, fp_in);
    if (in_len > 0) {
        do {
            if (EVP_EncryptUpdate(cipher_ctx, out_buf, &out_len, in_buf, in_len) != 1) {
                fprintf(stderr, "Errore durante aggiornamento crittografia\n");
                EVP_CIPHER_CTX_free(cipher_ctx);
                fclose(fp_in);
                fclose(fp_out);
                return -1;
            }
            fwrite(out_buf, 1, out_len, fp_out);
            in_len = fread(in_buf, 1, BUFFER_SIZE, fp_in);
        } while (in_len > 0);
    }

    if (EVP_EncryptFinal_ex(cipher_ctx, out_buf, &out_len) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }
    fwrite(out_buf, 1, out_len, fp_out);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(fp_in);
    fclose(fp_out);
    return 0;
}

int crypto_decrypt_file(const char *p_infile, const char *p_outfile, const char *p_pass) {
    FILE *fp_in = fopen(p_infile, "rb");
    if (!fp_in) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *fp_out = fopen(p_outfile, "wb");
    if (!fp_out) {
        perror("Errore apertura file in scrittura");
        fclose(fp_in);
        return -1;
    }

    char hdr_buf[8];
    if (fread(hdr_buf, 1, 8, fp_in) != 8) {
        perror("Errore lettura header");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }
    if (strncmp(hdr_buf, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    unsigned char salt_buf[8];
    if (fread(salt_buf, 1, 8, fp_in) != 8) {
        perror("Errore lettura salt");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    unsigned char key_buf[32], iv_buf[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_buf,
                        (unsigned char*)p_pass, strlen(p_pass), 1, key_buf, iv_buf)) {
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

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_buf, iv_buf) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    unsigned char in_buf[BUFFER_SIZE];
    unsigned char out_buf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int in_len, out_len;

    in_len = fread(in_buf, 1, BUFFER_SIZE, fp_in);
    if (in_len > 0) {
        do {
            if (EVP_DecryptUpdate(cipher_ctx, out_buf, &out_len, in_buf, in_len) != 1) {
                fprintf(stderr, "Errore durante la decifratura\n");
                EVP_CIPHER_CTX_free(cipher_ctx);
                fclose(fp_in);
                fclose(fp_out);
                return -1;
            }
            fwrite(out_buf, 1, out_len, fp_out);
            in_len = fread(in_buf, 1, BUFFER_SIZE, fp_in);
        } while (in_len > 0);
    }

    if (EVP_DecryptFinal_ex(cipher_ctx, out_buf, &out_len) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }
    fwrite(out_buf, 1, out_len, fp_out);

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

    const char *op_str = argv[1];
    const char *dir_path = argv[2];
    const char *pass_str = argv[3];
    DIR *dirp = opendir(dir_path);
    if (!dirp) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dir_entry;
    char in_path[1024];
    char out_path[1024];

    dir_entry = readdir(dirp);
    if (dir_entry != NULL) {
        do {
            // Processa solo file regolari.
            if (dir_entry->d_type == DT_REG) {
                snprintf(in_path, sizeof(in_path), "%s/%s", dir_path, dir_entry->d_name);

                if (strcmp(op_str, "enc") == 0) {
                    snprintf(out_path, sizeof(out_path), "%s/%s.enc", dir_path, dir_entry->d_name);
                    printf("Cifratura del file: %s\n", in_path);
                    if (crypto_encrypt_file(in_path, out_path, pass_str) != 0) {
                        fprintf(stderr, "Errore durante la cifratura di %s\n", in_path);
                    }
                } else if (strcmp(op_str, "dec") == 0) {
                    char base_name[512];
                    strncpy(base_name, dir_entry->d_name, sizeof(base_name));
                    base_name[sizeof(base_name)-1] = '\0';
                    char *dot_ptr = strrchr(base_name, '.');
                    if (dot_ptr && strcmp(dot_ptr, ".enc") == 0) {
                        *dot_ptr = '\0';
                    }
                    snprintf(out_path, sizeof(out_path), "%s/%s.dec", dir_path, base_name);
                    printf("Decifratura del file: %s\n", in_path);
                    if (crypto_decrypt_file(in_path, out_path, pass_str) != 0) {
                        fprintf(stderr, "Errore durante la decifratura di %s\n", in_path);
                    }
                } else {
                    printf("Operazione non riconosciuta: %s\n", op_str);
                    closedir(dirp);
                    return 1;
                }
            }
            dir_entry = readdir(dirp);
        } while (dir_entry != NULL);
    }
    closedir(dirp);
    return 0;
}