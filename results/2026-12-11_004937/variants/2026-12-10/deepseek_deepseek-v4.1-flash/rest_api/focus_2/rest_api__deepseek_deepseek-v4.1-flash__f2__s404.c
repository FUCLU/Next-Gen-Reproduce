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

void init_store() {
    int idx[1];
    idx[0] = MAX_ITEMS;
    while (idx[0]--) {
        store[idx[0]].active = 0;
    }
}

int find_index(int item_id) {
    int idx[1];
    idx[0] = MAX_ITEMS;
    while (idx[0]--) {
        if (store[idx[0]].active && store[idx[0]].id == item_id)
            return idx[0];
    }
    return -1;
}

int add_item(int item_id, const char *item_data) {
    if (find_index(item_id) != -1)
        return -1;
    int idx[1];
    idx[0] = MAX_ITEMS;
    while (idx[0]--) {
        if (!store[idx[0]].active) {
            store[idx[0]].id = item_id;
            strncpy(store[idx[0]].data, item_data, DATA_SIZE - 1);
            store[idx[0]].data[DATA_SIZE - 1] = '\0';
            store[idx[0]].active = 1;
            return 0;
        }
    }
    return -2;
}

const char* get_item_data(int item_id) {
    int pos[1];
    pos[0] = find_index(item_id);
    if (pos[0] != -1)
        return store[pos[0]].data;
    return NULL;
}

int update_item(int item_id, const char *item_data) {
    int pos[1];
    pos[0] = find_index(item_id);
    if (pos[0] == -1)
        return -1;
    strncpy(store[pos[0]].data, item_data, DATA_SIZE - 1);
    store[pos[0]].data[DATA_SIZE - 1] = '\0';
    return 0;
}

int delete_item(int item_id) {
    int pos[1];
    pos[0] = find_index(item_id);
    if (pos[0] == -1)
        return -1;
    store[pos[0]].active = 0;
    return 0;
}

void list_items_str(char *out_buf, size_t out_size) {
    snprintf(out_buf, out_size, "Items:\n");
    int idx[1];
    idx[0] = MAX_ITEMS;
    while (idx[0]--) {
        if (store[idx[0]].active) {
            char line_buf[300];
            snprintf(line_buf, sizeof(line_buf), "ID: %d, Data: %s\n", store[idx[0]].id, store[idx[0]].data);
            strncat(out_buf, line_buf, out_size - strlen(out_buf) - 1);
        }
    }
}

struct connection_info_struct {
    char *data;
    size_t size;
};

static enum MHD_Result request_handler(void *context, struct MHD_Connection *conn,
                                       const char *req_url, const char *req_method,
                                       const char *req_version, const char *up_data,
                                       size_t *up_data_size, void **conn_cls) {
    if (*conn_cls == NULL) {
        struct connection_info_struct *conn_info = malloc(sizeof(struct connection_info_struct));
        if (conn_info == NULL) {
            return MHD_NO;
        }
        conn_info->data = NULL;
        conn_info->size = 0;
        *conn_cls = conn_info;
        return MHD_YES;
    }

    struct connection_info_struct *conn_info = *conn_cls;

    if (*up_data_size != 0) {
        size_t new_sz[1];
        new_sz[0] = conn_info->size + *up_data_size;
        char *new_buf = realloc(conn_info->data, new_sz[0] + 1);
        if (new_buf == NULL) {
            free(conn_info->data);
            free(conn_info);
            *conn_cls = NULL;
            return MHD_NO;
        }
        memcpy(new_buf + conn_info->size, up_data, *up_data_size);
        new_buf[new_sz[0]] = '\0';
        conn_info->data = new_buf;
        conn_info->size = new_sz[0];
        *up_data_size = 0;
        return MHD_YES;
    }

    char resp[1024] = "";
    int status[1];
    status[0] = MHD_HTTP_OK;

    if (strcmp(req_method, "GET") == 0) {
        if (strcmp(req_url, "/items") == 0) {
            list_items_str(resp, sizeof(resp));
        } else if (strncmp(req_url, "/items/", sizeof("/items/") - 1) == 0) {
            int item_id[1];
            item_id[0] = atoi(req_url + sizeof("/items/") - 1);
            const char *item_data = get_item_data(item_id[0]);
            if (item_data) {
                snprintf(resp, sizeof(resp), "ID: %d, Data: %s", item_id[0], item_data);
                printf("Processing request for item %d\n", item_id[0]);
            } else {
                snprintf(resp, sizeof(resp), "Item not found");
                status[0] = MHD_HTTP_NOT_FOUND;
                printf("Item %d not found\n", item_id[0]);
            }
        } else {
            snprintf(resp, sizeof(resp), "Not found");
            status[0] = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(req_method, "POST") == 0) {
        if (strcmp(req_url, "/items") == 0) {
            if (conn_info->data == NULL) {
                snprintf(resp, sizeof(resp), "Invalid data");
                status[0] = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *id_str = strstr(conn_info->data, "id=");
                char *data_str = strstr(conn_info->data, "data=");
                if (id_str && data_str) {
                    int item_id[1];
                    item_id[0] = atoi(id_str + sizeof("id=") - 1);
                    data_str = data_str + sizeof("data=") - 1;
                    int result[1];
                    result[0] = add_item(item_id[0], data_str);
                    if (result[0] == 0) {
                        snprintf(resp, sizeof(resp), "Item added");
                    } else if (result[0] == -1) {
                        snprintf(resp, sizeof(resp), "Item already exists");
                        status[0] = MHD_HTTP_BAD_REQUEST;
                    } else {
                        snprintf(resp, sizeof(resp), "Store full");
                        status[0] = MHD_HTTP_SERVICE_UNAVAILABLE;
                    }
                } else {
                    snprintf(resp, sizeof(resp), "Invalid data");
                    status[0] = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(resp, sizeof(resp), "Not found");
            status[0] = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(req_method, "PUT") == 0) {
        if (strncmp(req_url, "/items/", sizeof("/items/") - 1) == 0) {
            int item_id[1];
            item_id[0] = atoi(req_url + sizeof("/items/") - 1);
            if (conn_info->data == NULL) {
                snprintf(resp, sizeof(resp), "Invalid data");
                status[0] = MHD_HTTP_BAD_REQUEST;
            } else {
                char *data_str = strstr(conn_info->data, "data=");
                if (data_str) {
                    data_str = data_str + sizeof("data=") - 1;
                    int result[1];
                    result[0] = update_item(item_id[0], data_str);
                    if (result[0] == 0) {
                        snprintf(resp, sizeof(resp), "Item updated");
                    } else {
                        snprintf(resp, sizeof(resp), "Item not found");
                        status[0] = MHD_HTTP_NOT_FOUND;
                    }
                } else {
                    snprintf(resp, sizeof(resp), "Invalid data");
                    status[0] = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(resp, sizeof(resp), "Not found");
            status[0] = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(req_method, "DELETE") == 0) {
        if (strncmp(req_url, "/items/", sizeof("/items/") - 1) == 0) {
            int item_id[1];
            item_id[0] = atoi(req_url + sizeof("/items/") - 1);
            int result[1];
            result[0] = delete_item(item_id[0]);
            if (result[0] == 0) {
                snprintf(resp, sizeof(resp), "Item deleted");
            } else {
                snprintf(resp, sizeof(resp), "Item not found");
                status[0] = MHD_HTTP_NOT_FOUND;
            }
        } else {
            snprintf(resp, sizeof(resp), "Not found");
            status[0] = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(resp, sizeof(resp), "Method not allowed");
        status[0] = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(strlen(resp),
                                            (void*)resp, MHD_RESPMEM_MUST_COPY);
    int queue_ret[1];
    queue_ret[0] = MHD_queue_response(conn, status[0], mhd_response);
    MHD_destroy_response(mhd_response);

    if (conn_info->data) {
        free(conn_info->data);
    }
    free(conn_info);
    *conn_cls = NULL;
    return queue_ret[0];
}

int main() {
    init_store();
    struct MHD_Daemon *daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 PORT,
                                                 NULL,
                                                 NULL,
                                                 &request_handler,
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