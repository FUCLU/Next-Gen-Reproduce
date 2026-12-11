#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define PORT_NUM 8888
#define MAX_RECORDS 10
#define MAX_DATA_LEN 256

typedef struct {
    int id;
    char data[MAX_DATA_LEN];
    int active;
} Record;

Record *g_records = NULL;

void initialize_records(void) {
    Record *ptr = g_records;
    Record *end = g_records + MAX_RECORDS;
    while (ptr < end) {
        ptr->active = 0;
        ++ptr;
    }
}

int locate_record(int id) {
    Record *ptr = g_records;
    Record *end = g_records + MAX_RECORDS;
    int idx = 0;
    while (ptr < end) {
        if (ptr->active && ptr->id == id)
            return idx;
        ++ptr;
        ++idx;
    }
    return -1;
}

int insert_record(int id, const char *data) {
    if (locate_record(id) != -1)
        return -1;
    Record *ptr = g_records;
    Record *end = g_records + MAX_RECORDS;
    while (ptr < end) {
        if (!ptr->active) {
            ptr->id = id;
            strncpy(ptr->data, data, MAX_DATA_LEN - 1);
            ptr->data[MAX_DATA_LEN - 1] = '\0';
            ptr->active = 1;
            return 0;
        }
        ++ptr;
    }
    return -2;
}

const char* fetch_record_data(int id) {
    int idx = locate_record(id);
    if (idx != -1)
        return (g_records + idx)->data;
    return NULL;
}

int modify_record(int id, const char *data) {
    int idx = locate_record(id);
    if (idx == -1)
        return -1;
    Record *ptr = g_records + idx;
    strncpy(ptr->data, data, MAX_DATA_LEN - 1);
    ptr->data[MAX_DATA_LEN - 1] = '\0';
    return 0;
}

int remove_record(int id) {
    int idx = locate_record(id);
    if (idx == -1)
        return -1;
    (g_records + idx)->active = 0;
    return 0;
}

void format_records(char *buffer, size_t buffer_size) {
    snprintf(buffer, buffer_size, "Items:\n");
    Record *ptr = g_records;
    Record *end = g_records + MAX_RECORDS;
    while (ptr < end) {
        if (ptr->active) {
            char line[300];
            snprintf(line, sizeof(line), "ID: %d, Data: %s\n", ptr->id, ptr->data);
            strncat(buffer, line, buffer_size - strlen(buffer) - 1);
        }
        ++ptr;
    }
}

struct connection_info_struct {
    char *data;
    size_t size;
};

static enum MHD_Result request_handler(void *closure, struct MHD_Connection *conn,
                                       const char *path, const char *verb,
                                       const char *http_ver, const char *body_chunk,
                                       size_t *chunk_len, void **ctx_ptr) {
    if (*ctx_ptr == NULL) {
        struct connection_info_struct *ctx = calloc(1, sizeof(*ctx));
        if (ctx == NULL) {
            return MHD_NO;
        }
        *ctx_ptr = ctx;
        return MHD_YES;
    }

    struct connection_info_struct *ctx = *ctx_ptr;

    if (*chunk_len != 0) {
        size_t new_size = ctx->size + *chunk_len;
        char *new_data = realloc(ctx->data, new_size + 1);
        if (new_data == NULL) {
            free(ctx->data);
            free(ctx);
            *ctx_ptr = NULL;
            return MHD_NO;
        }
        memcpy(new_data + ctx->size, body_chunk, *chunk_len);
        new_data[new_size] = '\0';
        ctx->data = new_data;
        ctx->size = new_size;
        *chunk_len = 0;
        return MHD_YES;
    }

    char response[1024] = "";
    int status_code = MHD_HTTP_OK;

    if (strcmp(verb, "GET") == 0) {
        if (strcmp(path, "/items") == 0) {
            format_records(response, sizeof(response));
        } else if (strncmp(path, "/items/", 7) == 0) {
            int id = atoi(path + 7);
            const char *data = fetch_record_data(id);
            if (data) {
                snprintf(response, sizeof(response), "ID: %d, Data: %s", id, data);
                printf("Processing request for item %d\n", id);
            } else {
                snprintf(response, sizeof(response), "Item not found");
                status_code = MHD_HTTP_NOT_FOUND;
                printf("Item %d not found\n", id);
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(verb, "POST") == 0) {
        if (strcmp(path, "/items") == 0) {
            if (ctx->data == NULL) {
                snprintf(response, sizeof(response), "Invalid data");
                status_code = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *id_str = strstr(ctx->data, "id=");
                char *data_str = strstr(ctx->data, "data=");
                if (id_str && data_str) {
                    int id = atoi(id_str + 3);
                    data_str = data_str + 5;
                    int ret = insert_record(id, data_str);
                    if (ret == 0) {
                        snprintf(response, sizeof(response), "Item added");
                    } else if (ret == -1) {
                        snprintf(response, sizeof(response), "Item already exists");
                        status_code = MHD_HTTP_BAD_REQUEST;
                    } else {
                        snprintf(response, sizeof(response), "Store full");
                        status_code = MHD_HTTP_SERVICE_UNAVAILABLE;
                    }
                } else {
                    snprintf(response, sizeof(response), "Invalid data");
                    status_code = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(verb, "PUT") == 0) {
        if (strncmp(path, "/items/", 7) == 0) {
            int id = atoi(path + 7);
            if (ctx->data == NULL) {
                snprintf(response, sizeof(response), "Invalid data");
                status_code = MHD_HTTP_BAD_REQUEST;
            } else {
                char *data_str = strstr(ctx->data, "data=");
                if (data_str) {
                    data_str = data_str + 5;
                    int ret = modify_record(id, data_str);
                    if (ret == 0) {
                        snprintf(response, sizeof(response), "Item updated");
                    } else {
                        snprintf(response, sizeof(response), "Item not found");
                        status_code = MHD_HTTP_NOT_FOUND;
                    }
                } else {
                    snprintf(response, sizeof(response), "Invalid data");
                    status_code = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(verb, "DELETE") == 0) {
        if (strncmp(path, "/items/", 7) == 0) {
            int id = atoi(path + 7);
            int ret = remove_record(id);
            if (ret == 0) {
                snprintf(response, sizeof(response), "Item deleted");
            } else {
                snprintf(response, sizeof(response), "Item not found");
                status_code = MHD_HTTP_NOT_FOUND;
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(response, sizeof(response), "Method not allowed");
        status_code = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(strlen(response),
                                            (void*)response, MHD_RESPMEM_MUST_COPY);
    int ret_val = MHD_queue_response(conn, status_code, mhd_response);
    MHD_destroy_response(mhd_response);

    if (ctx->data) {
        free(ctx->data);
    }
    free(ctx);
    *ctx_ptr = NULL;
    return ret_val;
}

int main() {
    g_records = malloc(MAX_RECORDS * sizeof(Record));
    if (g_records == NULL) {
        return 1;
    }
    initialize_records();
    struct MHD_Daemon *daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 PORT_NUM,
                                                 NULL,
                                                 NULL,
                                                 &request_handler,
                                                 NULL,
                                                 MHD_OPTION_END);
    if (daemon == NULL) {
        fprintf(stderr, "Failed to start server\n");
        free(g_records);
        return 1;
    }
    printf("Server running on port %d\n", PORT_NUM);
    getchar();
    MHD_stop_daemon(daemon);
    free(g_records);
    return 0;
}