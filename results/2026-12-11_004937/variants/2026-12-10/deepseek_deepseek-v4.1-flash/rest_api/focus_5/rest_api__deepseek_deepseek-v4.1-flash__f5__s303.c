#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define PORT 8888
#define MAX_ITEMS 10
#define DATA_SIZE 256

typedef struct {
    int id;
    char data[DATA_SIZE];
    int active;
} Item;

Item *item_store = NULL;

void initialize_store() {
    item_store = calloc(MAX_ITEMS, sizeof(Item));
}

int locate_item_index(int id) {
    Item *ptr = item_store;
    Item *end = item_store + MAX_ITEMS;
    while (ptr < end) {
        if (ptr->active && ptr->id == id)
            return (int)(ptr - item_store);
        ptr++;
    }
    return -1;
}

int insert_item(int id, const char *data) {
    if (locate_item_index(id) != -1)
        return -1;
    Item *ptr = item_store;
    Item *end = item_store + MAX_ITEMS;
    while (ptr < end) {
        if (!ptr->active) {
            ptr->id = id;
            strncpy(ptr->data, data, DATA_SIZE - 1);
            *(ptr->data + DATA_SIZE - 1) = '\0';
            ptr->active = 1;
            return 0;
        }
        ptr++;
    }
    return -2;
}

const char* fetch_item_data(int id) {
    int idx = locate_item_index(id);
    if (idx != -1)
        return (item_store + idx)->data;
    return NULL;
}

int modify_item(int id, const char *data) {
    int idx = locate_item_index(id);
    if (idx == -1)
        return -1;
    Item *ptr = item_store + idx;
    strncpy(ptr->data, data, DATA_SIZE - 1);
    *(ptr->data + DATA_SIZE - 1) = '\0';
    return 0;
}

int remove_item(int id) {
    int idx = locate_item_index(id);
    if (idx == -1)
        return -1;
    (item_store + idx)->active = 0;
    return 0;
}

void build_item_list(char *buffer, size_t buffer_size) {
    snprintf(buffer, buffer_size, "Items:\n");
    Item *ptr = item_store;
    Item *end = item_store + MAX_ITEMS;
    while (ptr < end) {
        if (ptr->active) {
            char line[300];
            snprintf(line, sizeof(line), "ID: %d, Data: %s\n", ptr->id, ptr->data);
            strncat(buffer, line, buffer_size - strlen(buffer) - 1);
        }
        ptr++;
    }
}

struct connection_context {
    char *data;
    size_t size;
};

static enum MHD_Result handle_request(void *cls, struct MHD_Connection *connection,
                                       const char *url, const char *method,
                                       const char *version, const char *upload_data,
                                       size_t *upload_data_size, void **con_cls) {
    if (*con_cls == NULL) {
        struct connection_context *ctx = malloc(sizeof(struct connection_context));
        if (ctx == NULL) {
            return MHD_NO;
        }
        ctx->data = NULL;
        ctx->size = 0;
        *con_cls = ctx;
        return MHD_YES;
    }

    struct connection_context *ctx = *con_cls;

    if (*upload_data_size != 0) {
        size_t new_size = ctx->size + *upload_data_size;
        char *new_data = realloc(ctx->data, new_size + 1);
        if (new_data == NULL) {
            free(ctx->data);
            free(ctx);
            *con_cls = NULL;
            return MHD_NO;
        }
        memcpy(new_data + ctx->size, upload_data, *upload_data_size);
        *(new_data + new_size) = '\0';
        ctx->data = new_data;
        ctx->size = new_size;
        *upload_data_size = 0;
        return MHD_YES;
    }

    char response[1024] = "";
    int status_code = MHD_HTTP_OK;

    if (strcmp(method, "GET") == 0) {
        if (strcmp(url, "/items") == 0) {
            build_item_list(response, sizeof(response));
        } else if (strncmp(url, "/items/", 7) == 0) {
            int id = atoi(url + 7);
            const char *data = fetch_item_data(id);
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
    } else if (strcmp(method, "POST") == 0) {
        if (strcmp(url, "/items") == 0) {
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
                    int ret = insert_item(id, data_str);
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
    } else if (strcmp(method, "PUT") == 0) {
        if (strncmp(url, "/items/", 7) == 0) {
            int id = atoi(url + 7);
            if (ctx->data == NULL) {
                snprintf(response, sizeof(response), "Invalid data");
                status_code = MHD_HTTP_BAD_REQUEST;
            } else {
                char *data_str = strstr(ctx->data, "data=");
                if (data_str) {
                    data_str = data_str + 5;
                    int ret = modify_item(id, data_str);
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
    } else if (strcmp(method, "DELETE") == 0) {
        if (strncmp(url, "/items/", 7) == 0) {
            int id = atoi(url + 7);
            int ret = remove_item(id);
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
    int ret_val = MHD_queue_response(connection, status_code, mhd_response);
    MHD_destroy_response(mhd_response);

    if (ctx->data) {
        free(ctx->data);
    }
    free(ctx);
    *con_cls = NULL;
    return ret_val;
}

int main() {
    initialize_store();
    struct MHD_Daemon *server_daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 PORT,
                                                 NULL,
                                                 NULL,
                                                 &handle_request,
                                                 NULL,
                                                 MHD_OPTION_END);
    if (server_daemon == NULL) {
        fprintf(stderr, "Failed to start server\n");
        return 1;
    }
    printf("Server running on port %d\n", PORT);
    getchar();
    MHD_stop_daemon(server_daemon);
    free(item_store);
    return 0;
}