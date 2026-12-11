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

/* ---------- bounded recursive store helpers ---------- */

static void init_store_rec(int idx) {
    if (idx >= MAX_ITEMS) {
        return;
    }
    store[idx].active = 0;
    init_store_rec(idx + 1);
}

void init_store(void) {
    init_store_rec(0);
}

static int find_index_rec(int id, int idx) {
    if (idx >= MAX_ITEMS) {
        return -1;
    }
    if (store[idx].active && store[idx].id == id) {
        return idx;
    }
    return find_index_rec(id, idx + 1);
}

int find_index(int id) {
    return find_index_rec(id, 0);
}

static int find_free_slot_rec(int idx) {
    if (idx >= MAX_ITEMS) {
        return -1;
    }
    if (!store[idx].active) {
        return idx;
    }
    return find_free_slot_rec(idx + 1);
}

int add_item(int id, const char *data) {
    if (find_index(id) != -1) {
        return -1;
    }
    int slot = find_free_slot_rec(0);
    if (slot == -1) {
        return -2;
    }
    store[slot].id = id;
    strncpy(store[slot].data, data, DATA_SIZE - 1);
    store[slot].data[DATA_SIZE - 1] = '\0';
    store[slot].active = 1;
    return 0;
}

const char* get_item_data(int id) {
    int index = find_index(id);
    if (index != -1) {
        return store[index].data;
    }
    return NULL;
}

int update_item(int id, const char *data) {
    int index = find_index(id);
    if (index == -1) {
        return -1;
    }
    strncpy(store[index].data, data, DATA_SIZE - 1);
    store[index].data[DATA_SIZE - 1] = '\0';
    return 0;
}

int delete_item(int id) {
    int index = find_index(id);
    if (index == -1) {
        return -1;
    }
    store[index].active = 0;
    return 0;
}

static void append_items_rec(char *buffer, size_t buffer_size, int idx) {
    if (idx >= MAX_ITEMS) {
        return;
    }
    if (store[idx].active) {
        char line[300];
        snprintf(line, sizeof(line), "ID: %d, Data: %s\n", store[idx].id, store[idx].data);
        strncat(buffer, line, buffer_size - strlen(buffer) - 1);
    }
    append_items_rec(buffer, buffer_size, idx + 1);
}

void list_items_str(char *buffer, size_t buffer_size) {
    snprintf(buffer, buffer_size, "Items:\n");
    append_items_rec(buffer, buffer_size, 0);
}

/* ---------- connection info lifecycle ---------- */

struct connection_info_struct {
    char *data;
    size_t size;
};

static struct connection_info_struct *con_info_new(void) {
    struct connection_info_struct *ci = malloc(sizeof(*ci));
    if (ci == NULL) {
        return NULL;
    }
    ci->data = NULL;
    ci->size = 0;
    return ci;
}

static int con_info_append(struct connection_info_struct *ci, const char *chunk, size_t chunk_size) {
    size_t new_size = ci->size + chunk_size;
    char *new_data = realloc(ci->data, new_size + 1);
    if (new_data == NULL) {
        return -1;
    }
    memcpy(new_data + ci->size, chunk, chunk_size);
    new_data[new_size] = '\0';
    ci->data = new_data;
    ci->size = new_size;
    return 0;
}

static void con_info_free(struct connection_info_struct *ci) {
    if (ci == NULL) {
        return;
    }
    free(ci->data);
    free(ci);
}

/* ---------- request parsing helpers ---------- */

static const char *find_param(const char *body, const char *key) {
    if (body == NULL) {
        return NULL;
    }
    const char *p = strstr(body, key);
    if (p == NULL) {
        return NULL;
    }
    return p + strlen(key);
}

/* ---------- response helper ---------- */

static enum MHD_Result send_response(struct MHD_Connection *connection, int status_code, const char *response) {
    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(strlen(response),
                                            (void*)response, MHD_RESPMEM_MUST_COPY);
    enum MHD_Result ret_val = MHD_queue_response(connection, status_code, mhd_response);
    MHD_destroy_response(mhd_response);
    return ret_val;
}

/* ---------- per-method handlers ---------- */

static void handle_get(const char *url, char *response, size_t response_size, int *status_code) {
    if (strcmp(url, "/items") == 0) {
        list_items_str(response, response_size);
    } else if (strncmp(url, "/items/", 7) == 0) {
        int id = atoi(url + 7);
        const char *data = get_item_data(id);
        if (data) {
            snprintf(response, response_size, "ID: %d, Data: %s", id, data);
            printf("Processing request for item %d\n", id);
        } else {
            snprintf(response, response_size, "Item not found");
            *status_code = MHD_HTTP_NOT_FOUND;
            printf("Item %d not found\n", id);
        }
    } else {
        snprintf(response, response_size, "Not found");
        *status_code = MHD_HTTP_NOT_FOUND;
    }
}

static void handle_post(struct connection_info_struct *con_info, const char *url, char *response, size_t response_size, int *status_code) {
    if (strcmp(url, "/items") != 0) {
        snprintf(response, response_size, "Not found");
        *status_code = MHD_HTTP_NOT_FOUND;
        return;
    }
    if (con_info->data == NULL) {
        snprintf(response, response_size, "Invalid data");
        *status_code = MHD_HTTP_BAD_REQUEST;
        printf("Invalid data\n");
        return;
    }
    const char *id_val = find_param(con_info->data, "id=");
    const char *data_val = find_param(con_info->data, "data=");
    if (id_val == NULL || data_val == NULL) {
        snprintf(response, response_size, "Invalid data");
        *status_code = MHD_HTTP_BAD_REQUEST;
        return;
    }
    int id = atoi(id_val);
    int ret = add_item(id, data_val);
    if (ret == 0) {
        snprintf(response, response_size, "Item added");
    } else if (ret == -1) {
        snprintf(response, response_size, "Item already exists");
        *status_code = MHD_HTTP_BAD_REQUEST;
    } else {
        snprintf(response, response_size, "Store full");
        *status_code = MHD_HTTP_SERVICE_UNAVAILABLE;
    }
}

static void handle_put(struct connection_info_struct *con_info, const char *url, char *response, size_t response_size, int *status_code) {
    if (strncmp(url, "/items/", 7) != 0) {
        snprintf(response, response_size, "Not found");
        *status_code = MHD_HTTP_NOT_FOUND;
        return;
    }
    int id = atoi(url + 7);
    if (con_info->data == NULL) {
        snprintf(response, response_size, "Invalid data");
        *status_code = MHD_HTTP_BAD_REQUEST;
        return;
    }
    const char *data_val = find_param(con_info->data, "data=");
    if (data_val == NULL) {
        snprintf(response, response_size, "Invalid data");
        *status_code = MHD_HTTP_BAD_REQUEST;
        return;
    }
    int ret = update_item(id, data_val);
    if (ret == 0) {
        snprintf(response, response_size, "Item updated");
    } else {
        snprintf(response, response_size, "Item not found");
        *status_code = MHD_HTTP_NOT_FOUND;
    }
}

static void handle_delete(const char *url, char *response, size_t response_size, int *status_code) {
    if (strncmp(url, "/items/", 7) != 0) {
        snprintf(response, response_size, "Not found");
        *status_code = MHD_HTTP_NOT_FOUND;
        return;
    }
    int id = atoi(url + 7);
    int ret = delete_item(id);
    if (ret == 0) {
        snprintf(response, response_size, "Item deleted");
    } else {
        snprintf(response, response_size, "Item not found");
        *status_code = MHD_HTTP_NOT_FOUND;
    }
}

/* ---------- main request handler ---------- */

static enum MHD_Result request_handler(void *cls, struct MHD_Connection *connection,
                                       const char *url, const char *method,
                                       const char *version, const char *upload_data,
                                       size_t *upload_data_size, void **con_cls) {
    (void)cls;
    (void)version;

    if (*con_cls == NULL) {
        struct connection_info_struct *ci = con_info_new();
        if (ci == NULL) {
            return MHD_NO;
        }
        *con_cls = ci;
        return MHD_YES;
    }

    struct connection_info_struct *con_info = *con_cls;

    if (*upload_data_size != 0) {
        if (con_info_append(con_info, upload_data, *upload_data_size) != 0) {
            con_info_free(con_info);
            *con_cls = NULL;
            return MHD_NO;
        }
        *upload_data_size = 0;
        return MHD_YES;
    }

    char response[1024] = "";
    int status_code = MHD_HTTP_OK;

    if (strcmp(method, "GET") == 0) {
        handle_get(url, response, sizeof(response), &status_code);
    } else if (strcmp(method, "POST") == 0) {
        handle_post(con_info, url, response, sizeof(response), &status_code);
    } else if (strcmp(method, "PUT") == 0) {
        handle_put(con_info, url, response, sizeof(response), &status_code);
    } else if (strcmp(method, "DELETE") == 0) {
        handle_delete(url, response, sizeof(response), &status_code);
    } else {
        snprintf(response, sizeof(response), "Method not allowed");
        status_code = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    enum MHD_Result ret_val = send_response(connection, status_code, response);

    con_info_free(con_info);
    *con_cls = NULL;
    return ret_val;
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