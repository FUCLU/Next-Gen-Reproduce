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
} Record;

Record db[MAX_ITEMS];

void initialize_db() {
    int i = MAX_ITEMS - 1;
    while (i >= 0) {
        db[i].active = 0;
        i = i - 1;
    }
}

int locate_record(int id_val) {
    int i = MAX_ITEMS - 1;
    while (i >= 0) {
        if (db[i].active && db[i].id == id_val) {
            return i;
        }
        i = i - 1;
    }
    return -1;
}

int insert_record(int id_val, const char *data_val) {
    if (locate_record(id_val) != -1)
        return -1;
    int slot = -1;
    int i = MAX_ITEMS - 1;
    while (i >= 0) {
        if (!db[i].active) {
            slot = i;
        }
        i = i - 1;
    }
    if (slot != -1) {
        db[slot].id = id_val;
        strncpy(db[slot].data, data_val, DATA_SIZE - 1);
        db[slot].data[DATA_SIZE - 1] = '\0';
        db[slot].active = 1;
        return 0;
    }
    return -2;
}

const char* fetch_record_data(int id_val) {
    int idx[1];
    idx[0] = locate_record(id_val);
    if (idx[0] != -1)
        return db[idx[0]].data;
    return NULL;
}

int modify_record(int id_val, const char *data_val) {
    int idx[1];
    idx[0] = locate_record(id_val);
    if (idx[0] == -1)
        return -1;
    strncpy(db[idx[0]].data, data_val, DATA_SIZE - 1);
    db[idx[0]].data[DATA_SIZE - 1] = '\0';
    return 0;
}

int remove_record(int id_val) {
    int idx[1];
    idx[0] = locate_record(id_val);
    if (idx[0] == -1)
        return -1;
    db[idx[0]].active = 0;
    return 0;
}

void build_list_string(char *buffer, size_t buffer_size) {
    snprintf(buffer, buffer_size, "Items:\n");
    int active_indices[MAX_ITEMS];
    int count = 0;
    int i = MAX_ITEMS - 1;
    while (i >= 0) {
        if (db[i].active) {
            active_indices[count] = i;
            count = count + 1;
        }
        i = i - 1;
    }
    int j = count - 1;
    while (j >= 0) {
        int idx = active_indices[j];
        char line[300];
        snprintf(line, sizeof(line), "ID: %d, Data: %s\n", db[idx].id, db[idx].data);
        strncat(buffer, line, buffer_size - strlen(buffer) - 1);
        j = j - 1;
    }
}

struct ConnInfo {
    char *payload;
    size_t length;
};

static enum MHD_Result request_handler(void *cls, struct MHD_Connection *connection,
                                       const char *url, const char *method,
                                       const char *version, const char *upload_data,
                                       size_t *upload_data_size, void **con_cls) {
    if (*con_cls == NULL) {
        struct ConnInfo *ci = malloc(sizeof(struct ConnInfo));
        if (ci == NULL) {
            return MHD_NO;
        }
        ci->payload = NULL;
        ci->length = 0;
        *con_cls = ci;
        return MHD_YES;
    }

    struct ConnInfo *ci = *con_cls;

    if (*upload_data_size != 0) {
        size_t new_len = ci->length + *upload_data_size;
        char *new_payload = realloc(ci->payload, new_len + 1);
        if (new_payload == NULL) {
            free(ci->payload);
            free(ci);
            *con_cls = NULL;
            return MHD_NO;
        }
        memcpy(new_payload + ci->length, upload_data, *upload_data_size);
        new_payload[new_len] = '\0';
        ci->payload = new_payload;
        ci->length = new_len;
        *upload_data_size = 0;
        return MHD_YES;
    }

    char response[1024] = "";
    int status_code[1];
    status_code[0] = MHD_HTTP_OK;

    if (strcmp(method, "GET") == 0) {
        if (strcmp(url, "/items") == 0) {
            build_list_string(response, sizeof(response));
        } else if (strncmp(url, "/items/", 7) == 0) {
            int id[1];
            id[0] = atoi(url + 7);
            const char *data = fetch_record_data(id[0]);
            if (data) {
                snprintf(response, sizeof(response), "ID: %d, Data: %s", id[0], data);
                printf("Processing request for item %d\n", id[0]);
            } else {
                snprintf(response, sizeof(response), "Item not found");
                status_code[0] = MHD_HTTP_NOT_FOUND;
                printf("Item %d not found\n", id[0]);
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code[0] = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "POST") == 0) {
        if (strcmp(url, "/items") == 0) {
            if (ci->payload == NULL) {
                snprintf(response, sizeof(response), "Invalid data");
                status_code[0] = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *id_str = strstr(ci->payload, "id=");
                char *data_str = strstr(ci->payload, "data=");
                if (id_str && data_str) {
                    int id[1];
                    id[0] = atoi(id_str + 3);
                    data_str = data_str + 5;
                    int ret[1];
                    ret[0] = insert_record(id[0], data_str);
                    if (ret[0] == 0) {
                        snprintf(response, sizeof(response), "Item added");
                    } else if (ret[0] == -1) {
                        snprintf(response, sizeof(response), "Item already exists");
                        status_code[0] = MHD_HTTP_BAD_REQUEST;
                    } else {
                        snprintf(response, sizeof(response), "Store full");
                        status_code[0] = MHD_HTTP_SERVICE_UNAVAILABLE;
                    }
                } else {
                    snprintf(response, sizeof(response), "Invalid data");
                    status_code[0] = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code[0] = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "PUT") == 0) {
        if (strncmp(url, "/items/", 7) == 0) {
            int id[1];
            id[0] = atoi(url + 7);
            if (ci->payload == NULL) {
                snprintf(response, sizeof(response), "Invalid data");
                status_code[0] = MHD_HTTP_BAD_REQUEST;
            } else {
                char *data_str = strstr(ci->payload, "data=");
                if (data_str) {
                    data_str = data_str + 5;
                    int ret[1];
                    ret[0] = modify_record(id[0], data_str);
                    if (ret[0] == 0) {
                        snprintf(response, sizeof(response), "Item updated");
                    } else {
                        snprintf(response, sizeof(response), "Item not found");
                        status_code[0] = MHD_HTTP_NOT_FOUND;
                    }
                } else {
                    snprintf(response, sizeof(response), "Invalid data");
                    status_code[0] = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code[0] = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "DELETE") == 0) {
        if (strncmp(url, "/items/", 7) == 0) {
            int id[1];
            id[0] = atoi(url + 7);
            int ret[1];
            ret[0] = remove_record(id[0]);
            if (ret[0] == 0) {
                snprintf(response, sizeof(response), "Item deleted");
            } else {
                snprintf(response, sizeof(response), "Item not found");
                status_code[0] = MHD_HTTP_NOT_FOUND;
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code[0] = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(response, sizeof(response), "Method not allowed");
        status_code[0] = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(strlen(response),
                                            (void*)response, MHD_RESPMEM_MUST_COPY);
    int ret_val = MHD_queue_response(connection, status_code[0], mhd_response);
    MHD_destroy_response(mhd_response);

    if (ci->payload) {
        free(ci->payload);
    }
    free(ci);
    *con_cls = NULL;
    return ret_val;
}

int main() {
    initialize_db();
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