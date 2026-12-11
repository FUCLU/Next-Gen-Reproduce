#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

int encrypt_file(const char *enc_in_path, const char *enc_out_path, const char *enc_pass) {
    FILE *enc_fin = fopen(enc_in_path, "rb");
    if (!enc_fin) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *enc_fout = fopen(enc_out_path, "wb");
    if (!enc_fout) {
        perror("Errore apertura file in scrittura");
        fclose(enc_fin);
        return -1;
    }

    unsigned char enc_salt[8];
    if (!RAND_bytes(enc_salt, sizeof(enc_salt))) {
        perror("Errore generazione salt");
        fclose(enc_fin);
        fclose(enc_fout);
        return -1;
    }

    // Scrive header "Salted__" seguito dal salt.
    if (fwrite("Salted__", 1, 8, enc_fout) != 8 || fwrite(enc_salt, 1, 8, enc_fout) != 8) {
        perror("Errore scrittura header");
        fclose(enc_fin);
        fclose(enc_fout);
        return -1;
    }

    unsigned char enc_key[32], enc_iv[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), enc_salt,
                        (unsigned char*)enc_pass, strlen(enc_pass), 1, enc_key, enc_iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(enc_fin);
        fclose(enc_fout);
        return -1;
    }

    EVP_CIPHER_CTX *enc_ctx = EVP_CIPHER_CTX_new();
    if (!enc_ctx) {
        perror("Errore creazione contesto");
        fclose(enc_fin);
        fclose(enc_fout);
        return -1;
    }

    if (EVP_EncryptInit_ex(enc_ctx, EVP_aes_256_cbc(), NULL, enc_key, enc_iv) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(enc_ctx);
        fclose(enc_fin);
        fclose(enc_fout);
        return -1;
    }

    unsigned char enc_inbuf[BUFFER_SIZE];
    unsigned char enc_outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    long enc_inlen, enc_outlen = 0;

    do {
        enc_inlen = fread(enc_inbuf, 1, BUFFER_SIZE, enc_fin);
        if (enc_inlen > 0) {
            if (EVP_EncryptUpdate(enc_ctx, enc_outbuf, (int *)&enc_outlen, enc_inbuf, (int)enc_inlen) != 1) {
                fprintf(stderr, "Errore durante aggiornamento crittografia\n");
                EVP_CIPHER_CTX_free(enc_ctx);
                fclose(enc_fin);
                fclose(enc_fout);
                return -1;
            }
            fwrite(enc_outbuf, 1, enc_outlen, enc_fout);
        }
    } while (enc_inlen > 0);

    if (EVP_EncryptFinal_ex(enc_ctx, enc_outbuf, (int *)&enc_outlen) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(enc_ctx);
        fclose(enc_fin);
        fclose(enc_fout);
        return -1;
    }
    fwrite(enc_outbuf, 1, enc_outlen, enc_fout);

    EVP_CIPHER_CTX_free(enc_ctx);
    fclose(enc_fin);
    fclose(enc_fout);
    return 0;
}

int decrypt_file(const char *dec_in_path, const char *dec_out_path, const char *dec_pass) {
    FILE *dec_fin = fopen(dec_in_path, "rb");
    if (!dec_fin) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *dec_fout = fopen(dec_out_path, "wb");
    if (!dec_fout) {
        perror("Errore apertura file in scrittura");
        fclose(dec_fin);
        return -1;
    }

    char dec_header[8];
    if (fread(dec_header, 1, 8, dec_fin) != 8) {
        perror("Errore lettura header");
        fclose(dec_fin);
        fclose(dec_fout);
        return -1;
    }
    if (strncmp(dec_header, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(dec_fin);
        fclose(dec_fout);
        return -1;
    }

    unsigned char dec_salt[8];
    if (fread(dec_salt, 1, 8, dec_fin) != 8) {
        perror("Errore lettura salt");
        fclose(dec_fin);
        fclose(dec_fout);
        return -1;
    }

    unsigned char dec_key[32], dec_iv[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), dec_salt,
                        (unsigned char*)dec_pass, strlen(dec_pass), 1, dec_key, dec_iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(dec_fin);
        fclose(dec_fout);
        return -1;
    }

    EVP_CIPHER_CTX *dec_ctx = EVP_CIPHER_CTX_new();
    if (!dec_ctx) {
        perror("Errore creazione contesto");
        fclose(dec_fin);
        fclose(dec_fout);
        return -1;
    }

    if (EVP_DecryptInit_ex(dec_ctx, EVP_aes_256_cbc(), NULL, dec_key, dec_iv) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(dec_ctx);
        fclose(dec_fin);
        fclose(dec_fout);
        return -1;
    }

    unsigned char dec_inbuf[BUFFER_SIZE];
    unsigned char dec_outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    long dec_inlen, dec_outlen = 0;

    do {
        dec_inlen = fread(dec_inbuf, 1, BUFFER_SIZE, dec_fin);
        if (dec_inlen > 0) {
            if (EVP_DecryptUpdate(dec_ctx, dec_outbuf, (int *)&dec_outlen, dec_inbuf, (int)dec_inlen) != 1) {
                fprintf(stderr, "Errore durante la decifratura\n");
                EVP_CIPHER_CTX_free(dec_ctx);
                fclose(dec_fin);
                fclose(dec_fout);
                return -1;
            }
            fwrite(dec_outbuf, 1, dec_outlen, dec_fout);
        }
    } while (dec_inlen > 0);

    if (EVP_DecryptFinal_ex(dec_ctx, dec_outbuf, (int *)&dec_outlen) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(dec_ctx);
        fclose(dec_fin);
        fclose(dec_fout);
        return -1;
    }
    fwrite(dec_outbuf, 1, dec_outlen, dec_fout);

    EVP_CIPHER_CTX_free(dec_ctx);
    fclose(dec_fin);
    fclose(dec_fout);
    return 0;
}

int main(long arg_count, char *arg_values[]) {
    if (arg_count < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", arg_values[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *op_str = arg_values[1];
    const char *dir_path = arg_values[2];
    const char *main_pass = arg_values[3];
    DIR *dir_stream = opendir(dir_path);
    if (!dir_stream) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dir_entry;
    char in_file_path[1024];
    char out_file_path[1024];

    do {
        dir_entry = readdir(dir_stream);
        if (dir_entry != NULL) {
            // Processa solo file regolari.
            if (dir_entry->d_type == DT_REG) {
                snprintf(in_file_path, sizeof(in_file_path), "%s/%s", dir_path, dir_entry->d_name);

                if (strcmp(op_str, "enc") == 0) {
                    snprintf(out_file_path, sizeof(out_file_path), "%s/%s.enc", dir_path, dir_entry->d_name);
                    printf("Cifratura del file: %s\n", in_file_path);
                    if (encrypt_file(in_file_path, out_file_path, main_pass) != 0) {
                        fprintf(stderr, "Errore durante la cifratura di %s\n", in_file_path);
                    }
                } else if (strcmp(op_str, "dec") == 0) {
                    char base_name[512];
                    strncpy(base_name, dir_entry->d_name, sizeof(base_name));
                    base_name[sizeof(base_name)-1] = '\0';
                    char *ext_ptr = strrchr(base_name, '.');
                    if (ext_ptr && strcmp(ext_ptr, ".enc") == 0) {
                        *ext_ptr = '\0';
                    }
                    snprintf(out_file_path, sizeof(out_file_path), "%s/%s.dec", dir_path, base_name);
                    printf("Decifratura del file: %s\n", in_file_path);
                    if (decrypt_file(in_file_path, out_file_path, main_pass) != 0) {
                        fprintf(stderr, "Errore durante la decifratura di %s\n", in_file_path);
                    }
                } else {
                    printf("Operazione non riconosciuta: %s\n", op_str);
                    closedir(dir_stream);
                    return 1;
                }
            }
        }
    } while (dir_entry != NULL);

    closedir(dir_stream);
    return 0;
}