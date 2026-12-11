#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define PORT 8888
#define MAX_ENTRIES 10
#define BUF_SIZE 256

typedef struct {
    int id;
    char data[BUF_SIZE];
    int active;
} Entry;

Entry vault[MAX_ENTRIES];

void setup_vault() {
    int i_arr[1];
    i_arr[0] = MAX_ENTRIES;
    while (i_arr[0]--) {
        vault[i_arr[0]].active = 0;
    }
}

int locate_slot(int id) {
    int found_arr[1];
    found_arr[0] = -1;
    int i_arr[1];
    i_arr[0] = MAX_ENTRIES;
    while (i_arr[0]--) {
        if (vault[i_arr[0]].active && vault[i_arr[0]].id == id) {
            found_arr[0] = i_arr[0];
        }
    }
    return found_arr[0];
}

int insert_entry(int id, const char *data) {
    if (locate_slot(id) != -1)
        return -1;
    int slot_arr[1];
    slot_arr[0] = -1;
    int i_arr[1];
    i_arr[0] = MAX_ENTRIES;
    while (i_arr[0]--) {
        if (!vault[i_arr[0]].active) {
            slot_arr[0] = i_arr[0];
        }
    }
    if (slot_arr[0] == -1)
        return -2;
    vault[slot_arr[0]].id = id;
    strncpy(vault[slot_arr[0]].data, data, BUF_SIZE - 1);
    vault[slot_arr[0]].data[BUF_SIZE - 1] = '\0';
    vault[slot_arr[0]].active = 1;
    return 0;
}

const char* fetch_entry_data(int id) {
    int slot_arr[1];
    slot_arr[0] = locate_slot(id);
    if (slot_arr[0] != -1)
        return vault[slot_arr[0]].data;
    return NULL;
}

int modify_entry(int id, const char *data) {
    int slot_arr[1];
    slot_arr[0] = locate_slot(id);
    if (slot_arr[0] == -1)
        return -1;
    strncpy(vault[slot_arr[0]].data, data, BUF_SIZE - 1);
    vault[slot_arr[0]].data[BUF_SIZE - 1] = '\0';
    return 0;
}

int remove_entry(int id) {
    int slot_arr[1];
    slot_arr[0] = locate_slot(id);
    if (slot_arr[0] == -1)
        return -1;
    vault[slot_arr[0]].active = 0;
    return 0;
}

void build_list(char *buffer, size_t buffer_size) {
    snprintf(buffer, buffer_size, "Items:\n");
    int active_indices[MAX_ENTRIES];
    int count_arr[1];
    count_arr[0] = 0;
    int i_arr[1];
    i_arr[0] = MAX_ENTRIES;
    while (i_arr[0]--) {
        if (vault[i_arr[0]].active) {
            active_indices[count_arr[0]] = i_arr[0];
            count_arr[0]++;
        }
    }
    int j_arr[1];
    j_arr[0] = count_arr[0];
    while (j_arr[0]--) {
        int idx = active_indices[j_arr[0]];
        char line[300];
        snprintf(line, sizeof(line), "ID: %d, Data: %s\n", vault[idx].id, vault[idx].data);
        strncat(buffer, line, buffer_size - strlen(buffer) - 1);
    }
}

struct conn_ctx {
    char *data;
    size_t size;
};

static enum MHD_Result handle_request(void *cls, struct MHD_Connection *connection,
                                      const char *url, const char *method,
                                      const char *version, const char *upload_data,
                                      size_t *upload_data_size, void **con_cls) {
    if (*con_cls == NULL) {
        struct conn_ctx *ctx = malloc(sizeof(struct conn_ctx));
        if (ctx == NULL) {
            return MHD_NO;
        }
        ctx->data = NULL;
        ctx->size = 0;
        *con_cls = ctx;
        return MHD_YES;
    }

    struct conn_ctx *ctx = *con_cls;

    if (*upload_data_size != 0) {
        size_t new_size_arr[1];
        new_size_arr[0] = ctx->size + *upload_data_size;
        char *new_data = realloc(ctx->data, new_size_arr[0] + 1);
        if (new_data == NULL) {
            free(ctx->data);
            free(ctx);
            *con_cls = NULL;
            return MHD_NO;
        }
        memcpy(new_data + ctx->size, upload_data, *upload_data_size);
        new_data[new_size_arr[0]] = '\0';
        ctx->data = new_data;
        ctx->size = new_size_arr[0];
        *upload_data_size = 0;
        return MHD_YES;
    }

    char response[1024] = "";
    int status_code_arr[1];
    status_code_arr[0] = MHD_HTTP_OK;

    if (strcmp(method, "GET") == 0) {
        if (strcmp(url, "/items") == 0) {
            build_list(response, sizeof(response));
        } else if (strncmp(url, "/items/", 7) == 0) {
            int id_arr[1];
            id_arr[0] = atoi(url + 7);
            const char *data = fetch_entry_data(id_arr[0]);
            if (data) {
                snprintf(response, sizeof(response), "ID: %d, Data: %s", id_arr[0], data);
                printf("Processing request for item %d\n", id_arr[0]);
            } else {
                snprintf(response, sizeof(response), "Item not found");
                status_code_arr[0] = MHD_HTTP_NOT_FOUND;
                printf("Item %d not found\n", id_arr[0]);
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code_arr[0] = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "POST") == 0) {
        if (strcmp(url, "/items") == 0) {
            if (ctx->data == NULL) {
                snprintf(response, sizeof(response), "Invalid data");
                status_code_arr[0] = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *id_str = strstr(ctx->data, "id=");
                char *data_str = strstr(ctx->data, "data=");
                if (id_str && data_str) {
                    int id_arr[1];
                    id_arr[0] = atoi(id_str + 3);
                    data_str = data_str + 5;
                    int ret_arr[1];
                    ret_arr[0] = insert_entry(id_arr[0], data_str);
                    if (ret_arr[0] == 0) {
                        snprintf(response, sizeof(response), "Item added");
                    } else if (ret_arr[0] == -1) {
                        snprintf(response, sizeof(response), "Item already exists");
                        status_code_arr[0] = MHD_HTTP_BAD_REQUEST;
                    } else {
                        snprintf(response, sizeof(response), "Store full");
                        status_code_arr[0] = MHD_HTTP_SERVICE_UNAVAILABLE;
                    }
                } else {
                    snprintf(response, sizeof(response), "Invalid data");
                    status_code_arr[0] = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code_arr[0] = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "PUT") == 0) {
        if (strncmp(url, "/items/", 7) == 0) {
            int id_arr[1];
            id_arr[0] = atoi(url + 7);
            if (ctx->data == NULL) {
                snprintf(response, sizeof(response), "Invalid data");
                status_code_arr[0] = MHD_HTTP_BAD_REQUEST;
            } else {
                char *data_str = strstr(ctx->data, "data=");
                if (data_str) {
                    data_str = data_str + 5;
                    int ret_arr[1];
                    ret_arr[0] = modify_entry(id_arr[0], data_str);
                    if (ret_arr[0] == 0) {
                        snprintf(response, sizeof(response), "Item updated");
                    } else {
                        snprintf(response, sizeof(response), "Item not found");
                        status_code_arr[0] = MHD_HTTP_NOT_FOUND;
                    }
                } else {
                    snprintf(response, sizeof(response), "Invalid data");
                    status_code_arr[0] = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code_arr[0] = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "DELETE") == 0) {
        if (strncmp(url, "/items/", 7) == 0) {
            int id_arr[1];
            id_arr[0] = atoi(url + 7);
            int ret_arr[1];
            ret_arr[0] = remove_entry(id_arr[0]);
            if (ret_arr[0] == 0) {
                snprintf(response, sizeof(response), "Item deleted");
            } else {
                snprintf(response, sizeof(response), "Item not found");
                status_code_arr[0] = MHD_HTTP_NOT_FOUND;
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code_arr[0] = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(response, sizeof(response), "Method not allowed");
        status_code_arr[0] = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(strlen(response),
                                            (void*)response, MHD_RESPMEM_MUST_COPY);
    int ret_val = MHD_queue_response(connection, status_code_arr[0], mhd_response);
    MHD_destroy_response(mhd_response);

    if (ctx->data) {
        free(ctx->data);
    }
    free(ctx);
    *con_cls = NULL;
    return ret_val;
}

int main() {
    setup_vault();
    struct MHD_Daemon *daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 PORT,
                                                 NULL,
                                                 NULL,
                                                 &handle_request,
                                                 NULL,
                                                 MHD_OPTION_END);
    if (daemon == NULL) {
        fprintf(stderr, "Failed to start server\n");
        return 1;
    }
    printf("Server running on port %d\n", PORT);
    getchar();
    MHD_stop_daemon(daemon);
    return 0;
}