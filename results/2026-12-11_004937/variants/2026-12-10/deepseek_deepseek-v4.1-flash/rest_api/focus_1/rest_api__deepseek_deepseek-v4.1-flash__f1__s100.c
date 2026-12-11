#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define PORT 8888
#define MAX_ITEMS 10
#define DATA_SIZE 256

typedef struct {
    long item_id;
    char item_payload[DATA_SIZE];
    long item_active;
} Item;

Item g_storage[MAX_ITEMS];

void init_store() {
    long idx = 0;
    while (idx < MAX_ITEMS) {
        g_storage[idx].item_active = 0;
        idx++;
    }
}

long find_index(long item_id) {
    long pos = 0;
    while (pos < MAX_ITEMS) {
        if (g_storage[pos].item_active && g_storage[pos].item_id == item_id)
            return pos;
        pos++;
    }
    return -1;
}

long add_item(long item_id, const char *item_data) {
    if (find_index(item_id) != -1)
        return -1;
    long pos = 0;
    while (pos < MAX_ITEMS) {
        if (!g_storage[pos].item_active) {
            g_storage[pos].item_id = item_id;
            strncpy(g_storage[pos].item_payload, item_data, DATA_SIZE - 1);
            g_storage[pos].item_payload[DATA_SIZE - 1] = '\0';
            g_storage[pos].item_active = 1;
            return 0;
        }
        pos++;
    }
    return -2;
}

const char* get_item_data(long item_id) {
    long pos = find_index(item_id);
    if (pos != -1)
        return g_storage[pos].item_payload;
    return NULL;
}

long update_item(long item_id, const char *item_data) {
    long pos = find_index(item_id);
    if (pos == -1)
        return -1;
    strncpy(g_storage[pos].item_payload, item_data, DATA_SIZE - 1);
    g_storage[pos].item_payload[DATA_SIZE - 1] = '\0';
    return 0;
}

long delete_item(long item_id) {
    long pos = find_index(item_id);
    if (pos == -1)
        return -1;
    g_storage[pos].item_active = 0;
    return 0;
}

void list_items_str(char *out_buf, size_t out_size) {
    snprintf(out_buf, out_size, "Items:\n");
    long pos = 0;
    while (pos < MAX_ITEMS) {
        if (g_storage[pos].item_active) {
            char entry_line[300];
            snprintf(entry_line, sizeof(entry_line), "ID: %ld, Data: %s\n", g_storage[pos].item_id, g_storage[pos].item_payload);
            strncat(out_buf, entry_line, out_size - strlen(out_buf) - 1);
        }
        pos++;
    }
}

struct connection_state {
    char *payload;
    size_t length;
};

static enum MHD_Result request_handler(void *ctx, struct MHD_Connection *conn,
                                       const char *req_url, const char *req_method,
                                       const char *http_version, const char *incoming_data,
                                       size_t *incoming_size, void **conn_ctx) {
    if (*conn_ctx == NULL) {
        struct connection_state *conn_info = malloc(sizeof(struct connection_state));
        if (conn_info == NULL) {
            return MHD_NO;
        }
        conn_info->payload = NULL;
        conn_info->length = 0;
        *conn_ctx = conn_info;
        return MHD_YES;
    }

    struct connection_state *conn_info = *conn_ctx;

    // Handle incoming POST/PUT data
    if (*incoming_size != 0) {
        size_t new_total = conn_info->length + *incoming_size;
        char *new_payload = realloc(conn_info->payload, new_total + 1);
        if (new_payload == NULL) {
            free(conn_info->payload);
            free(conn_info);
            *conn_ctx = NULL;
            return MHD_NO;
        }
        memcpy(new_payload + conn_info->length, incoming_data, *incoming_size);
        new_payload[new_total] = '\0';
        conn_info->payload = new_payload;
        conn_info->length = new_total;
        *incoming_size = 0;
        return MHD_YES;
    }

    char resp_buf[1024] = "";
    long resp_status = MHD_HTTP_OK;

    if (strcmp(req_method, "GET") == 0) {
        if (strcmp(req_url, "/items") == 0) {
            list_items_str(resp_buf, sizeof(resp_buf));
        } else if (strncmp(req_url, "/items/", 7) == 0) {
            long item_id = atoi(req_url + 7);
            const char *item_data = get_item_data(item_id);
            if (item_data) {
                snprintf(resp_buf, sizeof(resp_buf), "ID: %ld, Data: %s", item_id, item_data);
                printf("Processing request for item %ld\n", item_id);
            } else {
                snprintf(resp_buf, sizeof(resp_buf), "Item not found");
                resp_status = MHD_HTTP_NOT_FOUND;
                printf("Item %ld not found\n", item_id);
            }
        } else {
            snprintf(resp_buf, sizeof(resp_buf), "Not found");
            resp_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(req_method, "POST") == 0) {
        if (strcmp(req_url, "/items") == 0) {
            if (conn_info->payload == NULL) {
                snprintf(resp_buf, sizeof(resp_buf), "Invalid data");
                resp_status = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *id_ptr = strstr(conn_info->payload, "id=");
                char *data_ptr = strstr(conn_info->payload, "data=");
                if (id_ptr && data_ptr) {
                    long item_id = atoi(id_ptr + 3);
                    data_ptr = data_ptr + 5;
                    long add_res = add_item(item_id, data_ptr);
                    if (add_res == 0) {
                        snprintf(resp_buf, sizeof(resp_buf), "Item added");
                    } else if (add_res == -1) {
                        snprintf(resp_buf, sizeof(resp_buf), "Item already exists");
                        resp_status = MHD_HTTP_BAD_REQUEST;
                    } else {
                        snprintf(resp_buf, sizeof(resp_buf), "Store full");
                        resp_status = MHD_HTTP_SERVICE_UNAVAILABLE;
                    }
                } else {
                    snprintf(resp_buf, sizeof(resp_buf), "Invalid data");
                    resp_status = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(resp_buf, sizeof(resp_buf), "Not found");
            resp_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(req_method, "PUT") == 0) {
        if (strncmp(req_url, "/items/", 7) == 0) {
            long item_id = atoi(req_url + 7);
            if (conn_info->payload == NULL) {
                snprintf(resp_buf, sizeof(resp_buf), "Invalid data");
                resp_status = MHD_HTTP_BAD_REQUEST;
            } else {
                char *data_ptr = strstr(conn_info->payload, "data=");
                if (data_ptr) {
                    data_ptr = data_ptr + 5;
                    long upd_res = update_item(item_id, data_ptr);
                    if (upd_res == 0) {
                        snprintf(resp_buf, sizeof(resp_buf), "Item updated");
                    } else {
                        snprintf(resp_buf, sizeof(resp_buf), "Item not found");
                        resp_status = MHD_HTTP_NOT_FOUND;
                    }
                } else {
                    snprintf(resp_buf, sizeof(resp_buf), "Invalid data");
                    resp_status = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(resp_buf, sizeof(resp_buf), "Not found");
            resp_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(req_method, "DELETE") == 0) {
        if (strncmp(req_url, "/items/", 7) == 0) {
            long item_id = atoi(req_url + 7);
            long del_res = delete_item(item_id);
            if (del_res == 0) {
                snprintf(resp_buf, sizeof(resp_buf), "Item deleted");
            } else {
                snprintf(resp_buf, sizeof(resp_buf), "Item not found");
                resp_status = MHD_HTTP_NOT_FOUND;
            }
        } else {
            snprintf(resp_buf, sizeof(resp_buf), "Not found");
            resp_status = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(resp_buf, sizeof(resp_buf), "Method not allowed");
        resp_status = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_resp = MHD_create_response_from_buffer(strlen(resp_buf),
                                            (void*)resp_buf, MHD_RESPMEM_MUST_COPY);
    long queue_res = MHD_queue_response(conn, resp_status, mhd_resp);
    MHD_destroy_response(mhd_resp);

    if (conn_info->payload) {
        free(conn_info->payload);
    }
    free(conn_info);
    *conn_ctx = NULL;
    return queue_res;
}


int main() {
    init_store();
    struct MHD_Daemon *srv_daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 PORT,
                                                 NULL,
                                                 NULL,
                                                 &request_handler,
                                                 NULL,
                                                 MHD_OPTION_END);
    if (srv_daemon == NULL) {
        fprintf(stderr, "Failed to start server\n");
        return 1;
    }
    printf("Server running on port %d\n", PORT);
    getchar();
    MHD_stop_daemon(srv_daemon);
    return 0;
}