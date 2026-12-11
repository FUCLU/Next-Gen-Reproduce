#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define PORT 8888
#define MAX_RECORDS 10
#define DATA_LEN 256

typedef struct {
    int id;
    char data[DATA_LEN];
    int active;
} Record;

static Record inventory[MAX_RECORDS];

static void init_inventory_recursive(int pos) {
    if (pos >= MAX_RECORDS) return;
    inventory[pos].active = 0;
    init_inventory_recursive(pos + 1);
}

static void init_inventory(void) {
    init_inventory_recursive(0);
}

static int locate_record_recursive(int target_id, int pos) {
    if (pos >= MAX_RECORDS) return -1;
    if (inventory[pos].active && inventory[pos].id == target_id) {
        return pos;
    }
    return locate_record_recursive(target_id, pos + 1);
}

static int locate_record(int target_id) {
    return locate_record_recursive(target_id, 0);
}

static int insert_record_recursive(int new_id, const char *new_data, int pos) {
    if (pos >= MAX_RECORDS) return -2;
    if (!inventory[pos].active) {
        inventory[pos].id = new_id;
        strncpy(inventory[pos].data, new_data, DATA_LEN - 1);
        inventory[pos].data[DATA_LEN - 1] = '\0';
        inventory[pos].active = 1;
        return 0;
    }
    return insert_record_recursive(new_id, new_data, pos + 1);
}

static int insert_record(int new_id, const char *new_data) {
    if (locate_record(new_id) != -1) return -1;
    return insert_record_recursive(new_id, new_data, 0);
}

static const char* fetch_record_data(int target_id) {
    int idx = locate_record(target_id);
    if (idx != -1) return inventory[idx].data;
    return NULL;
}

static int modify_record(int target_id, const char *new_data) {
    int idx = locate_record(target_id);
    if (idx == -1) return -1;
    strncpy(inventory[idx].data, new_data, DATA_LEN - 1);
    inventory[idx].data[DATA_LEN - 1] = '\0';
    return 0;
}

static int remove_record(int target_id) {
    int idx = locate_record(target_id);
    if (idx == -1) return -1;
    inventory[idx].active = 0;
    return 0;
}

static void format_inventory_recursive(char *buf, size_t cap, int pos) {
    if (pos >= MAX_RECORDS) return;
    if (inventory[pos].active) {
        char line_buf[300];
        snprintf(line_buf, sizeof(line_buf), "ID: %d, Data: %s\n", inventory[pos].id, inventory[pos].data);
        strncat(buf, line_buf, cap - strlen(buf) - 1);
    }
    format_inventory_recursive(buf, cap, pos + 1);
}

static void format_inventory(char *buf, size_t cap) {
    snprintf(buf, cap, "Items:\n");
    format_inventory_recursive(buf, cap, 0);
}

struct ConnCtx {
    char *body;
    size_t body_len;
};

static enum MHD_Result send_response(struct MHD_Connection *conn, int status, const char *body) {
    struct MHD_Response *mhd_resp = MHD_create_response_from_buffer(strlen(body), (void*)body, MHD_RESPMEM_MUST_COPY);
    enum MHD_Result queue_result = MHD_queue_response(conn, status, mhd_resp);
    MHD_destroy_response(mhd_resp);
    return queue_result;
}

static void handle_get_request(const char *url_path, char *resp_buf, size_t resp_cap, int *http_status) {
    if (strcmp(url_path, "/items") == 0) {
        format_inventory(resp_buf, resp_cap);
    } else if (strncmp(url_path, "/items/", 7) == 0) {
        int item_id = atoi(url_path + 7);
        const char *item_data = fetch_record_data(item_id);
        if (item_data) {
            snprintf(resp_buf, resp_cap, "ID: %d, Data: %s", item_id, item_data);
            printf("Processing request for item %d\n", item_id);
        } else {
            snprintf(resp_buf, resp_cap, "Item not found");
            *http_status = MHD_HTTP_NOT_FOUND;
            printf("Item %d not found\n", item_id);
        }
    } else {
        snprintf(resp_buf, resp_cap, "Not found");
        *http_status = MHD_HTTP_NOT_FOUND;
    }
}

static void handle_post_request(const char *url_path, struct ConnCtx *ctx, char *resp_buf, size_t resp_cap, int *http_status) {
    if (strcmp(url_path, "/items") == 0) {
        if (ctx->body == NULL) {
            snprintf(resp_buf, resp_cap, "Invalid data");
            *http_status = MHD_HTTP_BAD_REQUEST;
            printf("Invalid data\n");
        } else {
            char *id_field = strstr(ctx->body, "id=");
            char *data_field = strstr(ctx->body, "data=");
            if (id_field && data_field) {
                int item_id = atoi(id_field + 3);
                data_field = data_field + 5;
                int insert_result = insert_record(item_id, data_field);
                if (insert_result == 0) {
                    snprintf(resp_buf, resp_cap, "Item added");
                } else if (insert_result == -1) {
                    snprintf(resp_buf, resp_cap, "Item already exists");
                    *http_status = MHD_HTTP_BAD_REQUEST;
                } else {
                    snprintf(resp_buf, resp_cap, "Store full");
                    *http_status = MHD_HTTP_SERVICE_UNAVAILABLE;
                }
            } else {
                snprintf(resp_buf, resp_cap, "Invalid data");
                *http_status = MHD_HTTP_BAD_REQUEST;
            }
        }
    } else {
        snprintf(resp_buf, resp_cap, "Not found");
        *http_status = MHD_HTTP_NOT_FOUND;
    }
}

static void handle_put_request(const char *url_path, struct ConnCtx *ctx, char *resp_buf, size_t resp_cap, int *http_status) {
    if (strncmp(url_path, "/items/", 7) == 0) {
        int item_id = atoi(url_path + 7);
        if (ctx->body == NULL) {
            snprintf(resp_buf, resp_cap, "Invalid data");
            *http_status = MHD_HTTP_BAD_REQUEST;
        } else {
            char *data_field = strstr(ctx->body, "data=");
            if (data_field) {
                data_field = data_field + 5;
                int update_result = modify_record(item_id, data_field);
                if (update_result == 0) {
                    snprintf(resp_buf, resp_cap, "Item updated");
                } else {
                    snprintf(resp_buf, resp_cap, "Item not found");
                    *http_status = MHD_HTTP_NOT_FOUND;
                }
            } else {
                snprintf(resp_buf, resp_cap, "Invalid data");
                *http_status = MHD_HTTP_BAD_REQUEST;
            }
        }
    } else {
        snprintf(resp_buf, resp_cap, "Not found");
        *http_status = MHD_HTTP_NOT_FOUND;
    }
}

static void handle_delete_request(const char *url_path, char *resp_buf, size_t resp_cap, int *http_status) {
    if (strncmp(url_path, "/items/", 7) == 0) {
        int item_id = atoi(url_path + 7);
        int delete_result = remove_record(item_id);
        if (delete_result == 0) {
            snprintf(resp_buf, resp_cap, "Item deleted");
        } else {
            snprintf(resp_buf, resp_cap, "Item not found");
            *http_status = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(resp_buf, resp_cap, "Not found");
        *http_status = MHD_HTTP_NOT_FOUND;
    }
}

static enum MHD_Result handle_request(void *unused_cls, struct MHD_Connection *conn,
                                      const char *url_path, const char *http_method,
                                      const char *http_version, const char *upload_chunk,
                                      size_t *upload_size, void **conn_ctx_ptr) {
    (void)unused_cls;
    (void)http_version;

    if (*conn_ctx_ptr == NULL) {
        struct ConnCtx *new_ctx = malloc(sizeof(struct ConnCtx));
        if (new_ctx == NULL) {
            return MHD_NO;
        }
        new_ctx->body = NULL;
        new_ctx->body_len = 0;
        *conn_ctx_ptr = new_ctx;
        return MHD_YES;
    }

    struct ConnCtx *ctx = *conn_ctx_ptr;

    if (*upload_size != 0) {
        size_t new_len = ctx->body_len + *upload_size;
        char *new_body = realloc(ctx->body, new_len + 1);
        if (new_body == NULL) {
            free(ctx->body);
            free(ctx);
            *conn_ctx_ptr = NULL;
            return MHD_NO;
        }
        memcpy(new_body + ctx->body_len, upload_chunk, *upload_size);
        new_body[new_len] = '\0';
        ctx->body = new_body;
        ctx->body_len = new_len;
        *upload_size = 0;
        return MHD_YES;
    }

    char resp_buf[1024] = "";
    int http_status = MHD_HTTP_OK;

    if (strcmp(http_method, "GET") == 0) {
        handle_get_request(url_path, resp_buf, sizeof(resp_buf), &http_status);
    } else if (strcmp(http_method, "POST") == 0) {
        handle_post_request(url_path, ctx, resp_buf, sizeof(resp_buf), &http_status);
    } else if (strcmp(http_method, "PUT") == 0) {
        handle_put_request(url_path, ctx, resp_buf, sizeof(resp_buf), &http_status);
    } else if (strcmp(http_method, "DELETE") == 0) {
        handle_delete_request(url_path, resp_buf, sizeof(resp_buf), &http_status);
    } else {
        snprintf(resp_buf, sizeof(resp_buf), "Method not allowed");
        http_status = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    enum MHD_Result queue_result = send_response(conn, http_status, resp_buf);

    if (ctx->body) {
        free(ctx->body);
    }
    free(ctx);
    *conn_ctx_ptr = NULL;
    return queue_result;
}

int main(void) {
    init_inventory();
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
    return 0;
}