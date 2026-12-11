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

struct connection_info_struct {
    char *data;
    size_t size;
};

enum http_method_code {
    METHOD_GET = 0,
    METHOD_POST,
    METHOD_PUT,
    METHOD_DELETE,
    METHOD_UNKNOWN
};

static inline void init_store(void) {
    int i;
    for (i = 0; i < MAX_ITEMS; i++) {
        store[i].active = 0;
    }
}

static inline int find_index(int id) {
    int i;
    for (i = 0; i < MAX_ITEMS; i++) {
        if (store[i].active && store[i].id == id) {
            return i;
        }
    }
    return -1;
}

static inline int add_item(int id, const char *data) {
    int i;
    if (find_index(id) != -1) {
        return -1;
    }
    for (i = 0; i < MAX_ITEMS; i++) {
        if (!store[i].active) {
            store[i].id = id;
            strncpy(store[i].data, data, DATA_SIZE - 1);
            store[i].data[DATA_SIZE - 1] = '\0';
            store[i].active = 1;
            return 0;
        }
    }
    return -2;
}

static inline const char *get_item_data(int id) {
    int index = find_index(id);
    if (index != -1) {
        return store[index].data;
    }
    return NULL;
}

static inline int update_item(int id, const char *data) {
    int index = find_index(id);
    if (index == -1) {
        return -1;
    }
    strncpy(store[index].data, data, DATA_SIZE - 1);
    store[index].data[DATA_SIZE - 1] = '\0';
    return 0;
}

static inline int delete_item(int id) {
    int index = find_index(id);
    if (index == -1) {
        return -1;
    }
    store[index].active = 0;
    return 0;
}

static inline void list_items_str(char *buffer, size_t buffer_size) {
    int i;
    snprintf(buffer, buffer_size, "Items:\n");
    for (i = 0; i < MAX_ITEMS; i++) {
        if (store[i].active) {
            char line[300];
            snprintf(line, sizeof(line), "ID: %d, Data: %s\n", store[i].id, store[i].data);
            strncat(buffer, line, buffer_size - strlen(buffer) - 1);
        }
    }
}

static inline enum http_method_code classify_method(const char *method) {
    if (strcmp(method, "GET") == 0) {
        return METHOD_GET;
    }
    if (strcmp(method, "POST") == 0) {
        return METHOD_POST;
    }
    if (strcmp(method, "PUT") == 0) {
        return METHOD_PUT;
    }
    if (strcmp(method, "DELETE") == 0) {
        return METHOD_DELETE;
    }
    return METHOD_UNKNOWN;
}

static inline int url_is_items_collection(const char *url) {
    return strcmp(url, "/items") == 0;
}

static inline int url_is_item_resource(const char *url) {
    return strncmp(url, "/items/", 7) == 0;
}

static inline int url_item_id(const char *url) {
    return atoi(url + 7);
}

static inline int extract_param(const char *body, const char *key, const char **value_out) {
    const char *found = strstr(body, key);
    if (found == NULL) {
        return 0;
    }
    *value_out = found + strlen(key);
    return 1;
}

static inline enum MHD_Result accumulate_upload(struct connection_info_struct *con_info,
                                                const char *upload_data,
                                                size_t *upload_data_size,
                                                void **con_cls) {
    size_t new_size = con_info->size + *upload_data_size;
    char *new_data = realloc(con_info->data, new_size + 1);
    if (new_data == NULL) {
        free(con_info->data);
        free(con_info);
        *con_cls = NULL;
        return MHD_NO;
    }
    memcpy(new_data + con_info->size, upload_data, *upload_data_size);
    new_data[new_size] = '\0';
    con_info->data = new_data;
    con_info->size = new_size;
    *upload_data_size = 0;
    return MHD_YES;
}

static inline enum MHD_Result finish_request(struct MHD_Connection *connection,
                                             const char *response,
                                             int status_code,
                                             struct connection_info_struct *con_info,
                                             void **con_cls) {
    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(strlen(response),
                                            (void *)response, MHD_RESPMEM_MUST_COPY);
    int ret_val = MHD_queue_response(connection, status_code, mhd_response);
    MHD_destroy_response(mhd_response);

    if (con_info->data) {
        free(con_info->data);
    }
    free(con_info);
    *con_cls = NULL;
    return ret_val;
}

static enum MHD_Result request_handler(void *cls, struct MHD_Connection *connection,
                                       const char *url, const char *method,
                                       const char *version, const char *upload_data,
                                       size_t *upload_data_size, void **con_cls) {
    struct connection_info_struct *con_info;
    char response[1024] = "";
    int status_code = MHD_HTTP_OK;
    enum http_method_code method_code;

    (void)cls;
    (void)version;

    if (*con_cls == NULL) {
        con_info = malloc(sizeof(struct connection_info_struct));
        if (con_info == NULL) {
            return MHD_NO;
        }
        con_info->data = NULL;
        con_info->size = 0;
        *con_cls = con_info;
        return MHD_YES;
    }

    con_info = *con_cls;

    /* Handle incoming POST/PUT data */
    if (*upload_data_size != 0) {
        return accumulate_upload(con_info, upload_data, upload_data_size, con_cls);
    }

    method_code = classify_method(method);

    switch (method_code) {
    case METHOD_GET:
        if (url_is_items_collection(url)) {
            list_items_str(response, sizeof(response));
        } else if (url_is_item_resource(url)) {
            int id = url_item_id(url);
            const char *data = get_item_data(id);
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
        break;

    case METHOD_POST:
        if (url_is_items_collection(url)) {
            if (con_info->data == NULL) {
                snprintf(response, sizeof(response), "Invalid data");
                status_code = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                const char *id_value = NULL;
                const char *data_value = NULL;
                if (extract_param(con_info->data, "id=", &id_value) &&
                    extract_param(con_info->data, "data=", &data_value)) {
                    int id = atoi(id_value);
                    int ret = add_item(id, data_value);
                    switch (ret) {
                    case 0:
                        snprintf(response, sizeof(response), "Item added");
                        break;
                    case -1:
                        snprintf(response, sizeof(response), "Item already exists");
                        status_code = MHD_HTTP_BAD_REQUEST;
                        break;
                    default:
                        snprintf(response, sizeof(response), "Store full");
                        status_code = MHD_HTTP_SERVICE_UNAVAILABLE;
                        break;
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
        break;

    case METHOD_PUT:
        if (url_is_item_resource(url)) {
            int id = url_item_id(url);
            if (con_info->data == NULL) {
                snprintf(response, sizeof(response), "Invalid data");
                status_code = MHD_HTTP_BAD_REQUEST;
            } else {
                const char *data_value = NULL;
                if (extract_param(con_info->data, "data=", &data_value)) {
                    int ret = update_item(id, data_value);
                    switch (ret) {
                    case 0:
                        snprintf(response, sizeof(response), "Item updated");
                        break;
                    default:
                        snprintf(response, sizeof(response), "Item not found");
                        status_code = MHD_HTTP_NOT_FOUND;
                        break;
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
        break;

    case METHOD_DELETE:
        if (url_is_item_resource(url)) {
            int id = url_item_id(url);
            int ret = delete_item(id);
            switch (ret) {
            case 0:
                snprintf(response, sizeof(response), "Item deleted");
                break;
            default:
                snprintf(response, sizeof(response), "Item not found");
                status_code = MHD_HTTP_NOT_FOUND;
                break;
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code = MHD_HTTP_NOT_FOUND;
        }
        break;

    default:
        snprintf(response, sizeof(response), "Method not allowed");
        status_code = MHD_HTTP_METHOD_NOT_ALLOWED;
        break;
    }

    return finish_request(connection, response, status_code, con_info, con_cls);
}

int main(void) {
    struct MHD_Daemon *daemon;

    init_store();

    daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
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