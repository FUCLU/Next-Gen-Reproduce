#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define SERVER_PORT 8888
#define MAX_RECORDS 10
#define RECORD_DATA_SIZE 256

typedef struct {
    int id;
    char data[RECORD_DATA_SIZE];
    int active;
} Record;

Record records[MAX_RECORDS];

typedef enum {
    M_GET,
    M_POST,
    M_PUT,
    M_DELETE,
    M_UNKNOWN
} HttpMethod;

typedef enum {
    R_ITEMS,
    R_ITEM_ID,
    R_UNKNOWN
} RouteType;

static inline HttpMethod get_method(const char *verb) {
    switch (verb[0]) {
        case 'G':
            if (strcmp(verb, "GET") == 0) return M_GET;
            break;
        case 'P':
            if (strcmp(verb, "POST") == 0) return M_POST;
            if (strcmp(verb, "PUT") == 0) return M_PUT;
            break;
        case 'D':
            if (strcmp(verb, "DELETE") == 0) return M_DELETE;
            break;
    }
    return M_UNKNOWN;
}

static inline RouteType get_route(const char *path) {
    if (strcmp(path, "/items") == 0) return R_ITEMS;
    if (strncmp(path, "/items/", 7) == 0) return R_ITEM_ID;
    return R_UNKNOWN;
}

static inline void initialize_repository(void) {
    int idx = 0;
    while (idx < MAX_RECORDS) {
        records[idx].active = 0;
        idx++;
    }
}

static inline int locate_record(int id) {
    int idx = 0;
    do {
        if (records[idx].active && records[idx].id == id) {
            return idx;
        }
        idx++;
    } while (idx < MAX_RECORDS);
    return -1;
}

static inline int insert_record(int id, const char *data) {
    if (locate_record(id) != -1) {
        return -1;
    }
    int idx = 0;
    while (idx < MAX_RECORDS) {
        if (!records[idx].active) {
            records[idx].id = id;
            strncpy(records[idx].data, data, RECORD_DATA_SIZE - 1);
            records[idx].data[RECORD_DATA_SIZE - 1] = '\0';
            records[idx].active = 1;
            return 0;
        }
        idx++;
    }
    return -2;
}

static inline const char* fetch_record_data(int id) {
    int idx = locate_record(id);
    if (idx != -1) {
        return records[idx].data;
    }
    return NULL;
}

static inline int modify_record(int id, const char *data) {
    int idx = locate_record(id);
    if (idx == -1) {
        return -1;
    }
    strncpy(records[idx].data, data, RECORD_DATA_SIZE - 1);
    records[idx].data[RECORD_DATA_SIZE - 1] = '\0';
    return 0;
}

static inline int remove_record(int id) {
    int idx = locate_record(id);
    if (idx == -1) {
        return -1;
    }
    records[idx].active = 0;
    return 0;
}

static inline void build_list_string(char *buffer, size_t buffer_size) {
    snprintf(buffer, buffer_size, "Items:\n");
    int idx = 0;
    while (idx < MAX_RECORDS) {
        if (records[idx].active) {
            char line[300];
            snprintf(line, sizeof(line), "ID: %d, Data: %s\n", records[idx].id, records[idx].data);
            strncat(buffer, line, buffer_size - strlen(buffer) - 1);
        }
        idx++;
    }
}

struct conn_ctx {
    char *data;
    size_t size;
};

static enum MHD_Result handle_request(void *user_data, struct MHD_Connection *conn,
                                      const char *path, const char *verb,
                                      const char *ver, const char *upload,
                                      size_t *upload_size, void **context_ptr) {
    if (*context_ptr == NULL) {
        struct conn_ctx *ctx = malloc(sizeof(struct conn_ctx));
        if (ctx == NULL) {
            return MHD_NO;
        }
        ctx->data = NULL;
        ctx->size = 0;
        *context_ptr = ctx;
        return MHD_YES;
    }

    struct conn_ctx *ctx = *context_ptr;

    if (*upload_size != 0) {
        size_t new_size = ctx->size + *upload_size;
        char *new_data = realloc(ctx->data, new_size + 1);
        if (new_data == NULL) {
            free(ctx->data);
            free(ctx);
            *context_ptr = NULL;
            return MHD_NO;
        }
        memcpy(new_data + ctx->size, upload, *upload_size);
        new_data[new_size] = '\0';
        ctx->data = new_data;
        ctx->size = new_size;
        *upload_size = 0;
        return MHD_YES;
    }

    char reply[1024] = "";
    int status = MHD_HTTP_OK;

    HttpMethod method = get_method(verb);
    RouteType route = get_route(path);

    switch (method) {
        case M_GET:
            switch (route) {
                case R_ITEMS:
                    build_list_string(reply, sizeof(reply));
                    break;
                case R_ITEM_ID: {
                    int id = atoi(path + 7);
                    const char *data = fetch_record_data(id);
                    if (data) {
                        snprintf(reply, sizeof(reply), "ID: %d, Data: %s", id, data);
                        printf("Processing request for item %d\n", id);
                    } else {
                        snprintf(reply, sizeof(reply), "Item not found");
                        status = MHD_HTTP_NOT_FOUND;
                        printf("Item %d not found\n", id);
                    }
                    break;
                }
                default:
                    snprintf(reply, sizeof(reply), "Not found");
                    status = MHD_HTTP_NOT_FOUND;
                    break;
            }
            break;

        case M_POST:
            switch (route) {
                case R_ITEMS:
                    if (ctx->data == NULL) {
                        snprintf(reply, sizeof(reply), "Invalid data");
                        status = MHD_HTTP_BAD_REQUEST;
                        printf("Invalid data\n");
                    } else {
                        char *id_str = strstr(ctx->data, "id=");
                        char *data_str = strstr(ctx->data, "data=");
                        if (id_str && data_str) {
                            int id = atoi(id_str + 3);
                            data_str = data_str + 5;
                            int ret = insert_record(id, data_str);
                            switch (ret) {
                                case 0:
                                    snprintf(reply, sizeof(reply), "Item added");
                                    break;
                                case -1:
                                    snprintf(reply, sizeof(reply), "Item already exists");
                                    status = MHD_HTTP_BAD_REQUEST;
                                    break;
                                default:
                                    snprintf(reply, sizeof(reply), "Store full");
                                    status = MHD_HTTP_SERVICE_UNAVAILABLE;
                                    break;
                            }
                        } else {
                            snprintf(reply, sizeof(reply), "Invalid data");
                            status = MHD_HTTP_BAD_REQUEST;
                        }
                    }
                    break;
                default:
                    snprintf(reply, sizeof(reply), "Not found");
                    status = MHD_HTTP_NOT_FOUND;
                    break;
            }
            break;

        case M_PUT:
            switch (route) {
                case R_ITEM_ID: {
                    int id = atoi(path + 7);
                    if (ctx->data == NULL) {
                        snprintf(reply, sizeof(reply), "Invalid data");
                        status = MHD_HTTP_BAD_REQUEST;
                    } else {
                        char *data_str = strstr(ctx->data, "data=");
                        if (data_str) {
                            data_str = data_str + 5;
                            int ret = modify_record(id, data_str);
                            switch (ret) {
                                case 0:
                                    snprintf(reply, sizeof(reply), "Item updated");
                                    break;
                                default:
                                    snprintf(reply, sizeof(reply), "Item not found");
                                    status = MHD_HTTP_NOT_FOUND;
                                    break;
                            }
                        } else {
                            snprintf(reply, sizeof(reply), "Invalid data");
                            status = MHD_HTTP_BAD_REQUEST;
                        }
                    }
                    break;
                }
                default:
                    snprintf(reply, sizeof(reply), "Not found");
                    status = MHD_HTTP_NOT_FOUND;
                    break;
            }
            break;

        case M_DELETE:
            switch (route) {
                case R_ITEM_ID: {
                    int id = atoi(path + 7);
                    int ret = remove_record(id);
                    switch (ret) {
                        case 0:
                            snprintf(reply, sizeof(reply), "Item deleted");
                            break;
                        default:
                            snprintf(reply, sizeof(reply), "Item not found");
                            status = MHD_HTTP_NOT_FOUND;
                            break;
                    }
                    break;
                }
                default:
                    snprintf(reply, sizeof(reply), "Not found");
                    status = MHD_HTTP_NOT_FOUND;
                    break;
            }
            break;

        default:
            snprintf(reply, sizeof(reply), "Method not allowed");
            status = MHD_HTTP_METHOD_NOT_ALLOWED;
            break;
    }

    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(strlen(reply),
                                            (void*)reply, MHD_RESPMEM_MUST_COPY);
    int ret_val = MHD_queue_response(conn, status, mhd_response);
    MHD_destroy_response(mhd_response);

    if (ctx->data) {
        free(ctx->data);
    }
    free(ctx);
    *context_ptr = NULL;
    return ret_val;
}

int main(void) {
    initialize_repository();
    struct MHD_Daemon *server_daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 SERVER_PORT,
                                                 NULL,
                                                 NULL,
                                                 &handle_request,
                                                 NULL,
                                                 MHD_OPTION_END);
    if (server_daemon == NULL) {
        fprintf(stderr, "Failed to start server\n");
        return 1;
    }
    printf("Server running on port %d\n", SERVER_PORT);
    getchar();
    MHD_stop_daemon(server_daemon);
    return 0;
}