#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define PORT 8888
#define MAX_ITEMS 10
#define DATA_SIZE 256

typedef struct {
    int ident;
    char content[DATA_SIZE];
    int valid;
} Record;

Record vault[MAX_ITEMS];

void init_vault() {
    int i[1];
    i[0] = MAX_ITEMS;
    while (i[0]-- > 0) {
        vault[i[0]].valid = 0;
    }
}

int locate_index(int ident) {
    int i[1];
    i[0] = MAX_ITEMS - 1;
    while (i[0] >= 0) {
        if (vault[i[0]].valid && vault[i[0]].ident == ident)
            return i[0];
        i[0]--;
    }
    return -1;
}

int insert_record(int ident, const char *content) {
    if (locate_index(ident) != -1)
        return -1;
    int i[1];
    int candidate[1];
    candidate[0] = -1;
    i[0] = MAX_ITEMS - 1;
    while (i[0] >= 0) {
        if (!vault[i[0]].valid) {
            candidate[0] = i[0];
        }
        i[0]--;
    }
    if (candidate[0] != -1) {
        vault[candidate[0]].ident = ident;
        strncpy(vault[candidate[0]].content, content, DATA_SIZE - 1);
        vault[candidate[0]].content[DATA_SIZE - 1] = '\0';
        vault[candidate[0]].valid = 1;
        return 0;
    }
    return -2;
}

const char* fetch_content(int ident) {
    int idx[1];
    idx[0] = locate_index(ident);
    if (idx[0] != -1)
        return vault[idx[0]].content;
    return NULL;
}

int modify_record(int ident, const char *content) {
    int idx[1];
    idx[0] = locate_index(ident);
    if (idx[0] == -1)
        return -1;
    strncpy(vault[idx[0]].content, content, DATA_SIZE - 1);
    vault[idx[0]].content[DATA_SIZE - 1] = '\0';
    return 0;
}

int remove_record(int ident) {
    int idx[1];
    idx[0] = locate_index(ident);
    if (idx[0] == -1)
        return -1;
    vault[idx[0]].valid = 0;
    return 0;
}

void list_records(char *buffer, size_t buffer_size) {
    snprintf(buffer, buffer_size, "Items:\n");
    int active_indices[MAX_ITEMS];
    int count[1];
    count[0] = 0;
    int i[1];
    i[0] = MAX_ITEMS - 1;
    while (i[0] >= 0) {
        if (vault[i[0]].valid) {
            active_indices[count[0]] = i[0];
            count[0]++;
        }
        i[0]--;
    }
    int j[1];
    j[0] = count[0] - 1;
    while (j[0] >= 0) {
        int idx = active_indices[j[0]];
        char line[300];
        snprintf(line, sizeof(line), "ID: %d, Data: %s\n", vault[idx].ident, vault[idx].content);
        strncat(buffer, line, buffer_size - strlen(buffer) - 1);
        j[0]--;
    }
}

struct connection_info_struct {
    char *data;
    size_t size;
};

static enum MHD_Result request_handler(void *cls, struct MHD_Connection *connection,
                                       const char *url, const char *method,
                                       const char *version, const char *upload_data,
                                       size_t *upload_data_size, void **con_cls) {
    if (*con_cls == NULL) {
        struct connection_info_struct *cinfo = malloc(sizeof(struct connection_info_struct));
        if (cinfo == NULL) {
            return MHD_NO;
        }
        cinfo->data = NULL;
        cinfo->size = 0;
        *con_cls = cinfo;
        return MHD_YES;
    }

    struct connection_info_struct *cinfo = *con_cls;

    if (*upload_data_size != 0) {
        size_t new_size = cinfo->size + *upload_data_size;
        char *new_data = realloc(cinfo->data, new_size + 1);
        if (new_data == NULL) {
            free(cinfo->data);
            free(cinfo);
            *con_cls = NULL;
            return MHD_NO;
        }
        memcpy(new_data + cinfo->size, upload_data, *upload_data_size);
        new_data[new_size] = '\0';
        cinfo->data = new_data;
        cinfo->size = new_size;
        *upload_data_size = 0;
        return MHD_YES;
    }

    char reply[1024] = "";
    int status_arr[1];
    status_arr[0] = MHD_HTTP_OK;

    if (strcmp(method, "GET") == 0) {
        if (strcmp(url, "/items") == 0) {
            list_records(reply, sizeof(reply));
        } else if (strncmp(url, "/items/", 7) == 0) {
            int id_arr[1];
            id_arr[0] = atoi(url + 7);
            const char *data = fetch_content(id_arr[0]);
            if (data) {
                snprintf(reply, sizeof(reply), "ID: %d, Data: %s", id_arr[0], data);
                printf("Processing request for item %d\n", id_arr[0]);
            } else {
                snprintf(reply, sizeof(reply), "Item not found");
                status_arr[0] = MHD_HTTP_NOT_FOUND;
                printf("Item %d not found\n", id_arr[0]);
            }
        } else {
            snprintf(reply, sizeof(reply), "Not found");
            status_arr[0] = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "POST") == 0) {
        if (strcmp(url, "/items") == 0) {
            if (cinfo->data == NULL) {
                snprintf(reply, sizeof(reply), "Invalid data");
                status_arr[0] = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *id_str = strstr(cinfo->data, "id=");
                char *data_str = strstr(cinfo->data, "data=");
                if (id_str && data_str) {
                    int id_arr[1];
                    id_arr[0] = atoi(id_str + 3);
                    data_str = data_str + 5;
                    int ret_arr[1];
                    ret_arr[0] = insert_record(id_arr[0], data_str);
                    if (ret_arr[0] == 0) {
                        snprintf(reply, sizeof(reply), "Item added");
                    } else if (ret_arr[0] == -1) {
                        snprintf(reply, sizeof(reply), "Item already exists");
                        status_arr[0] = MHD_HTTP_BAD_REQUEST;
                    } else {
                        snprintf(reply, sizeof(reply), "Store full");
                        status_arr[0] = MHD_HTTP_SERVICE_UNAVAILABLE;
                    }
                } else {
                    snprintf(reply, sizeof(reply), "Invalid data");
                    status_arr[0] = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(reply, sizeof(reply), "Not found");
            status_arr[0] = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "PUT") == 0) {
        if (strncmp(url, "/items/", 7) == 0) {
            int id_arr[1];
            id_arr[0] = atoi(url + 7);
            if (cinfo->data == NULL) {
                snprintf(reply, sizeof(reply), "Invalid data");
                status_arr[0] = MHD_HTTP_BAD_REQUEST;
            } else {
                char *data_str = strstr(cinfo->data, "data=");
                if (data_str) {
                    data_str = data_str + 5;
                    int ret_arr[1];
                    ret_arr[0] = modify_record(id_arr[0], data_str);
                    if (ret_arr[0] == 0) {
                        snprintf(reply, sizeof(reply), "Item updated");
                    } else {
                        snprintf(reply, sizeof(reply), "Item not found");
                        status_arr[0] = MHD_HTTP_NOT_FOUND;
                    }
                } else {
                    snprintf(reply, sizeof(reply), "Invalid data");
                    status_arr[0] = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(reply, sizeof(reply), "Not found");
            status_arr[0] = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "DELETE") == 0) {
        if (strncmp(url, "/items/", 7) == 0) {
            int id_arr[1];
            id_arr[0] = atoi(url + 7);
            int ret_arr[1];
            ret_arr[0] = remove_record(id_arr[0]);
            if (ret_arr[0] == 0) {
                snprintf(reply, sizeof(reply), "Item deleted");
            } else {
                snprintf(reply, sizeof(reply), "Item not found");
                status_arr[0] = MHD_HTTP_NOT_FOUND;
            }
        } else {
            snprintf(reply, sizeof(reply), "Not found");
            status_arr[0] = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(reply, sizeof(reply), "Method not allowed");
        status_arr[0] = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(strlen(reply),
                                            (void*)reply, MHD_RESPMEM_MUST_COPY);
    int ret_val = MHD_queue_response(connection, status_arr[0], mhd_response);
    MHD_destroy_response(mhd_response);

    if (cinfo->data) {
        free(cinfo->data);
    }
    free(cinfo);
    *con_cls = NULL;
    return ret_val;
}

int main() {
    init_vault();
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