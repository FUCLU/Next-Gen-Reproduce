#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define PORT 8888
#define MAX_ITEMS 10
#define DATA_SIZE 256

typedef struct {
    long item_id;
    char item_data[DATA_SIZE];
    long is_active;
} StoreRecord;

StoreRecord g_item_store[MAX_ITEMS];

void initialize_items() {
    long init_idx = 0;
    while (init_idx < MAX_ITEMS) {
        g_item_store[init_idx].is_active = 0;
        init_idx++;
    }
}

long locate_item_index(long search_id) {
    long scan_idx = 0;
    while (scan_idx < MAX_ITEMS) {
        if (g_item_store[scan_idx].is_active && g_item_store[scan_idx].item_id == search_id)
            return scan_idx;
        scan_idx++;
    }
    return -1;
}

long insert_item(long new_id, const char *new_data) {
    if (locate_item_index(new_id) != -1)
        return -1;
    long slot_idx = 0;
    while (slot_idx < MAX_ITEMS) {
        if (!g_item_store[slot_idx].is_active) {
            g_item_store[slot_idx].item_id = new_id;
            strncpy(g_item_store[slot_idx].item_data, new_data, DATA_SIZE - 1);
            g_item_store[slot_idx].item_data[DATA_SIZE - 1] = '\0';
            g_item_store[slot_idx].is_active = 1;
            return 0;
        }
        slot_idx++;
    }
    return -2;
}

const char* fetch_item_data(long target_id) {
    long found_idx = locate_item_index(target_id);
    if (found_idx != -1)
        return g_item_store[found_idx].item_data;
    return NULL;
}

long modify_item(long update_id, const char *update_data) {
    long found_idx = locate_item_index(update_id);
    if (found_idx == -1)
        return -1;
    strncpy(g_item_store[found_idx].item_data, update_data, DATA_SIZE - 1);
    g_item_store[found_idx].item_data[DATA_SIZE - 1] = '\0';
    return 0;
}

long remove_item(long delete_id) {
    long found_idx = locate_item_index(delete_id);
    if (found_idx == -1)
        return -1;
    g_item_store[found_idx].is_active = 0;
    return 0;
}

void build_items_list(char *out_buf, size_t out_buf_size) {
    snprintf(out_buf, out_buf_size, "Items:\n");
    long list_idx = 0;
    while (list_idx < MAX_ITEMS) {
        if (g_item_store[list_idx].is_active) {
            char line_buf[300];
            snprintf(line_buf, sizeof(line_buf), "ID: %ld, Data: %s\n", g_item_store[list_idx].item_id, g_item_store[list_idx].item_data);
            strncat(out_buf, line_buf, out_buf_size - strlen(out_buf) - 1);
        }
        list_idx++;
    }
}

struct request_context {
    char *payload;
    size_t payload_len;
};

static enum MHD_Result handle_http_request(void *handler_cls, struct MHD_Connection *conn,
                                           const char *req_url, const char *req_method,
                                           const char *http_version, const char *incoming_data,
                                           size_t *incoming_size, void **connection_context) {
    (void)handler_cls;
    (void)http_version;

    if (*connection_context == NULL) {
        struct request_context *ctx_info = malloc(sizeof(struct request_context));
        if (ctx_info == NULL) {
            return MHD_NO;
        }
        ctx_info->payload = NULL;
        ctx_info->payload_len = 0;
        *connection_context = ctx_info;
        return MHD_YES;
    }

    struct request_context *ctx_info = *connection_context;

    // Handle incoming POST/PUT data
    if (*incoming_size != 0) {
        size_t combined_size = ctx_info->payload_len + *incoming_size;
        char *grown_payload = realloc(ctx_info->payload, combined_size + 1);
        if (grown_payload == NULL) {
            free(ctx_info->payload);
            free(ctx_info);
            *connection_context = NULL;
            return MHD_NO;
        }
        memcpy(grown_payload + ctx_info->payload_len, incoming_data, *incoming_size);
        grown_payload[combined_size] = '\0';
        ctx_info->payload = grown_payload;
        ctx_info->payload_len = combined_size;
        *incoming_size = 0;
        return MHD_YES;
    }

    char reply_buf[1024] = "";
    long http_status = MHD_HTTP_OK;

    if (strcmp(req_method, "GET") == 0) {
        if (strcmp(req_url, "/items") == 0) {
            build_items_list(reply_buf, sizeof(reply_buf));
        } else if (strncmp(req_url, "/items/", 7) == 0) {
            long parsed_id = atoi(req_url + 7);
            const char *item_payload = fetch_item_data(parsed_id);
            if (item_payload) {
                snprintf(reply_buf, sizeof(reply_buf), "ID: %ld, Data: %s", parsed_id, item_payload);
                printf("Processing request for item %ld\n", parsed_id);
            } else {
                snprintf(reply_buf, sizeof(reply_buf), "Item not found");
                http_status = MHD_HTTP_NOT_FOUND;
                printf("Item %ld not found\n", parsed_id);
            }
        } else {
            snprintf(reply_buf, sizeof(reply_buf), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(req_method, "POST") == 0) {
        if (strcmp(req_url, "/items") == 0) {
            if (ctx_info->payload == NULL) {
                snprintf(reply_buf, sizeof(reply_buf), "Invalid data");
                http_status = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *id_field = strstr(ctx_info->payload, "id=");
                char *data_field = strstr(ctx_info->payload, "data=");
                if (id_field && data_field) {
                    long parsed_id = atoi(id_field + 3);
                    data_field = data_field + 5;
                    long op_result = insert_item(parsed_id, data_field);
                    if (op_result == 0) {
                        snprintf(reply_buf, sizeof(reply_buf), "Item added");
                    } else if (op_result == -1) {
                        snprintf(reply_buf, sizeof(reply_buf), "Item already exists");
                        http_status = MHD_HTTP_BAD_REQUEST;
                    } else {
                        snprintf(reply_buf, sizeof(reply_buf), "Store full");
                        http_status = MHD_HTTP_SERVICE_UNAVAILABLE;
                    }
                } else {
                    snprintf(reply_buf, sizeof(reply_buf), "Invalid data");
                    http_status = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(reply_buf, sizeof(reply_buf), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(req_method, "PUT") == 0) {
        if (strncmp(req_url, "/items/", 7) == 0) {
            long parsed_id = atoi(req_url + 7);
            if (ctx_info->payload == NULL) {
                snprintf(reply_buf, sizeof(reply_buf), "Invalid data");
                http_status = MHD_HTTP_BAD_REQUEST;
            } else {
                char *data_field = strstr(ctx_info->payload, "data=");
                if (data_field) {
                    data_field = data_field + 5;
                    long op_result = modify_item(parsed_id, data_field);
                    if (op_result == 0) {
                        snprintf(reply_buf, sizeof(reply_buf), "Item updated");
                    } else {
                        snprintf(reply_buf, sizeof(reply_buf), "Item not found");
                        http_status = MHD_HTTP_NOT_FOUND;
                    }
                } else {
                    snprintf(reply_buf, sizeof(reply_buf), "Invalid data");
                    http_status = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(reply_buf, sizeof(reply_buf), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(req_method, "DELETE") == 0) {
        if (strncmp(req_url, "/items/", 7) == 0) {
            long parsed_id = atoi(req_url + 7);
            long op_result = remove_item(parsed_id);
            if (op_result == 0) {
                snprintf(reply_buf, sizeof(reply_buf), "Item deleted");
            } else {
                snprintf(reply_buf, sizeof(reply_buf), "Item not found");
                http_status = MHD_HTTP_NOT_FOUND;
            }
        } else {
            snprintf(reply_buf, sizeof(reply_buf), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(reply_buf, sizeof(reply_buf), "Method not allowed");
        http_status = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_resp = MHD_create_response_from_buffer(strlen(reply_buf),
                                            (void*)reply_buf, MHD_RESPMEM_MUST_COPY);
    long queue_result = MHD_queue_response(conn, http_status, mhd_resp);
    MHD_destroy_response(mhd_resp);

    if (ctx_info->payload) {
        free(ctx_info->payload);
    }
    free(ctx_info);
    *connection_context = NULL;
    return (enum MHD_Result)queue_result;
}

int main() {
    initialize_items();
    struct MHD_Daemon *server_daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 PORT,
                                                 NULL,
                                                 NULL,
                                                 &handle_http_request,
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