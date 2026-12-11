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

Item store[MAX_ITEMS];

static void init_store_rec(int slot) {
    if (slot >= MAX_ITEMS) return;
    store[slot].active = 0;
    init_store_rec(slot + 1);
}

void init_store(void) {
    init_store_rec(0);
}

static int find_index_rec(int item_id, int slot) {
    if (slot >= MAX_ITEMS) return -1;
    if (store[slot].active && store[slot].id == item_id) return slot;
    return find_index_rec(item_id, slot + 1);
}

int find_index(int item_id) {
    return find_index_rec(item_id, 0);
}

static int add_item_rec(int item_id, const char *item_data, int slot) {
    if (slot >= MAX_ITEMS) return -2;
    if (!store[slot].active) {
        store[slot].id = item_id;
        strncpy(store[slot].data, item_data, DATA_SIZE - 1);
        store[slot].data[DATA_SIZE - 1] = '\0';
        store[slot].active = 1;
        return 0;
    }
    return add_item_rec(item_id, item_data, slot + 1);
}

int add_item(int item_id, const char *item_data) {
    if (find_index(item_id) != -1) return -1;
    return add_item_rec(item_id, item_data, 0);
}

const char* get_item_data(int item_id) {
    int slot = find_index(item_id);
    if (slot != -1) return store[slot].data;
    return NULL;
}

int update_item(int item_id, const char *item_data) {
    int slot = find_index(item_id);
    if (slot == -1) return -1;
    strncpy(store[slot].data, item_data, DATA_SIZE - 1);
    store[slot].data[DATA_SIZE - 1] = '\0';
    return 0;
}

int delete_item(int item_id) {
    int slot = find_index(item_id);
    if (slot == -1) return -1;
    store[slot].active = 0;
    return 0;
}

static void list_items_append(char *out_buf, size_t out_size, int slot) {
    if (slot >= MAX_ITEMS) return;
    if (store[slot].active) {
        char line_buf[300];
        snprintf(line_buf, sizeof(line_buf), "ID: %d, Data: %s\n", store[slot].id, store[slot].data);
        strncat(out_buf, line_buf, out_size - strlen(out_buf) - 1);
    }
    list_items_append(out_buf, out_size, slot + 1);
}

void list_items_str(char *out_buf, size_t out_size) {
    snprintf(out_buf, out_size, "Items:\n");
    list_items_append(out_buf, out_size, 0);
}

struct ConnState {
    char *data;
    size_t size;
};

static void handle_get(const char *url, char *resp, size_t resp_size, int *http_code) {
    if (strcmp(url, "/items") == 0) {
        list_items_str(resp, resp_size);
    } else if (strncmp(url, "/items/", 7) == 0) {
        int item_id = atoi(url + 7);
        const char *item_data = get_item_data(item_id);
        if (item_data) {
            snprintf(resp, resp_size, "ID: %d, Data: %s", item_id, item_data);
            printf("Processing request for item %d\n", item_id);
        } else {
            snprintf(resp, resp_size, "Item not found");
            *http_code = MHD_HTTP_NOT_FOUND;
            printf("Item %d not found\n", item_id);
        }
    } else {
        snprintf(resp, resp_size, "Not found");
        *http_code = MHD_HTTP_NOT_FOUND;
    }
}

static void handle_post(const char *url, struct ConnState *conn_ctx, char *resp, size_t resp_size, int *http_code) {
    if (strcmp(url, "/items") == 0) {
        if (conn_ctx->data == NULL) {
            snprintf(resp, resp_size, "Invalid data");
            *http_code = MHD_HTTP_BAD_REQUEST;
            printf("Invalid data\n");
        } else {
            char *id_part = strstr(conn_ctx->data, "id=");
            char *data_part = strstr(conn_ctx->data, "data=");
            if (id_part && data_part) {
                int item_id = atoi(id_part + 3);
                data_part = data_part + 5;
                int result = add_item(item_id, data_part);
                if (result == 0) {
                    snprintf(resp, resp_size, "Item added");
                } else if (result == -1) {
                    snprintf(resp, resp_size, "Item already exists");
                    *http_code = MHD_HTTP_BAD_REQUEST;
                } else {
                    snprintf(resp, resp_size, "Store full");
                    *http_code = MHD_HTTP_SERVICE_UNAVAILABLE;
                }
            } else {
                snprintf(resp, resp_size, "Invalid data");
                *http_code = MHD_HTTP_BAD_REQUEST;
            }
        }
    } else {
        snprintf(resp, resp_size, "Not found");
        *http_code = MHD_HTTP_NOT_FOUND;
    }
}

static void handle_put(const char *url, struct ConnState *conn_ctx, char *resp, size_t resp_size, int *http_code) {
    if (strncmp(url, "/items/", 7) == 0) {
        int item_id = atoi(url + 7);
        if (conn_ctx->data == NULL) {
            snprintf(resp, resp_size, "Invalid data");
            *http_code = MHD_HTTP_BAD_REQUEST;
        } else {
            char *data_part = strstr(conn_ctx->data, "data=");
            if (data_part) {
                data_part = data_part + 5;
                int result = update_item(item_id, data_part);
                if (result == 0) {
                    snprintf(resp, resp_size, "Item updated");
                } else {
                    snprintf(resp, resp_size, "Item not found");
                    *http_code = MHD_HTTP_NOT_FOUND;
                }
            } else {
                snprintf(resp, resp_size, "Invalid data");
                *http_code = MHD_HTTP_BAD_REQUEST;
            }
        }
    } else {
        snprintf(resp, resp_size, "Not found");
        *http_code = MHD_HTTP_NOT_FOUND;
    }
}

static void handle_delete(const char *url, char *resp, size_t resp_size, int *http_code) {
    if (strncmp(url, "/items/", 7) == 0) {
        int item_id = atoi(url + 7);
        int result = delete_item(item_id);
        if (result == 0) {
            snprintf(resp, resp_size, "Item deleted");
        } else {
            snprintf(resp, resp_size, "Item not found");
            *http_code = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(resp, resp_size, "Not found");
        *http_code = MHD_HTTP_NOT_FOUND;
    }
}

static enum MHD_Result request_handler(void *cls, struct MHD_Connection *connection,
                                       const char *url, const char *method,
                                       const char *version, const char *upload_data,
                                       size_t *upload_data_size, void **con_cls) {
    if (*con_cls == NULL) {
        struct ConnState *conn_ctx = malloc(sizeof(struct ConnState));
        if (conn_ctx == NULL) {
            return MHD_NO;
        }
        conn_ctx->data = NULL;
        conn_ctx->size = 0;
        *con_cls = conn_ctx;
        return MHD_YES;
    }

    struct ConnState *conn_ctx = *con_cls;

    if (*upload_data_size != 0) {
        size_t total_size = conn_ctx->size + *upload_data_size;
        char *merged_data = realloc(conn_ctx->data, total_size + 1);
        if (merged_data == NULL) {
            free(conn_ctx->data);
            free(conn_ctx);
            *con_cls = NULL;
            return MHD_NO;
        }
        memcpy(merged_data + conn_ctx->size, upload_data, *upload_data_size);
        merged_data[total_size] = '\0';
        conn_ctx->data = merged_data;
        conn_ctx->size = total_size;
        *upload_data_size = 0;
        return MHD_YES;
    }

    char resp[1024] = "";
    int http_code = MHD_HTTP_OK;

    if (strcmp(method, "GET") == 0) {
        handle_get(url, resp, sizeof(resp), &http_code);
    } else if (strcmp(method, "POST") == 0) {
        handle_post(url, conn_ctx, resp, sizeof(resp), &http_code);
    } else if (strcmp(method, "PUT") == 0) {
        handle_put(url, conn_ctx, resp, sizeof(resp), &http_code);
    } else if (strcmp(method, "DELETE") == 0) {
        handle_delete(url, resp, sizeof(resp), &http_code);
    } else {
        snprintf(resp, sizeof(resp), "Method not allowed");
        http_code = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_resp = MHD_create_response_from_buffer(strlen(resp),
                                            (void*)resp, MHD_RESPMEM_MUST_COPY);
    int queue_result = MHD_queue_response(connection, http_code, mhd_resp);
    MHD_destroy_response(mhd_resp);

    if (conn_ctx->data) {
        free(conn_ctx->data);
    }
    free(conn_ctx);
    *con_cls = NULL;
    return queue_result;
}

int main() {
    init_store();
    struct MHD_Daemon *server_daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 PORT,
                                                 NULL,
                                                 NULL,
                                                 &request_handler,
                                                 NULL,
                                                 MHD_OPTION_END);
    if (server_daemon == NULL) {
        fprintf(stderr, "Failed to start server\n");
        return 1;
    }
    printf("Server running on port %d\n", PORT);
    getchar();
    MHD_stop_daemon(server_daemon);
    return 0;
}