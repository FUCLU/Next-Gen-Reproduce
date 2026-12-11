#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define LISTEN_PORT 8888
#define MAX_RECORDS 10
#define DATA_LEN 256

typedef struct {
    int id;
    char data[DATA_LEN];
    int active;
} Record;

Record inventory[MAX_RECORDS];

struct ConnInfo {
    char *data;
    size_t size;
};

void init_inventory_rec(int idx) {
    if (idx >= MAX_RECORDS) return;
    inventory[idx].active = 0;
    init_inventory_rec(idx + 1);
}

void init_inventory(void) {
    init_inventory_rec(0);
}

int find_record_index_rec(int id, int idx) {
    if (idx >= MAX_RECORDS) return -1;
    if (inventory[idx].active && inventory[idx].id == id) return idx;
    return find_record_index_rec(id, idx + 1);
}

int find_record_index(int id) {
    return find_record_index_rec(id, 0);
}

int find_free_slot_rec(int idx) {
    if (idx >= MAX_RECORDS) return -1;
    if (!inventory[idx].active) return idx;
    return find_free_slot_rec(idx + 1);
}

int add_record(int id, const char *data) {
    if (find_record_index(id) != -1) return -1;
    int slot = find_free_slot_rec(0);
    if (slot == -1) return -2;
    inventory[slot].id = id;
    strncpy(inventory[slot].data, data, DATA_LEN - 1);
    inventory[slot].data[DATA_LEN - 1] = '\0';
    inventory[slot].active = 1;
    return 0;
}

const char* get_record_data(int id) {
    int idx = find_record_index(id);
    if (idx != -1) return inventory[idx].data;
    return NULL;
}

int update_record(int id, const char *data) {
    int idx = find_record_index(id);
    if (idx == -1) return -1;
    strncpy(inventory[idx].data, data, DATA_LEN - 1);
    inventory[idx].data[DATA_LEN - 1] = '\0';
    return 0;
}

int delete_record(int id) {
    int idx = find_record_index(id);
    if (idx == -1) return -1;
    inventory[idx].active = 0;
    return 0;
}

void list_records_rec(int idx, char *buf, size_t buf_size) {
    if (idx >= MAX_RECORDS) return;
    if (inventory[idx].active) {
        char entry[300];
        snprintf(entry, sizeof(entry), "ID: %d, Data: %s\n", inventory[idx].id, inventory[idx].data);
        size_t space_left = buf_size - strlen(buf) - 1;
        strncat(buf, entry, space_left);
    }
    list_records_rec(idx + 1, buf, buf_size);
}

void list_records_str(char *buf, size_t buf_size) {
    snprintf(buf, buf_size, "Items:\n");
    list_records_rec(0, buf, buf_size);
}

static void handle_get(const char *url, char *resp, size_t resp_size, int *status) {
    if (strcmp(url, "/items") == 0) {
        list_records_str(resp, resp_size);
    } else if (strncmp(url, "/items/", 7) == 0) {
        int id = atoi(url + 7);
        const char *data = get_record_data(id);
        if (data) {
            snprintf(resp, resp_size, "ID: %d, Data: %s", id, data);
            printf("Processing request for item %d\n", id);
        } else {
            snprintf(resp, resp_size, "Item not found");
            *status = MHD_HTTP_NOT_FOUND;
            printf("Item %d not found\n", id);
        }
    } else {
        snprintf(resp, resp_size, "Not found");
        *status = MHD_HTTP_NOT_FOUND;
    }
}

static void handle_post(struct ConnInfo *cinfo, const char *url, char *resp, size_t resp_size, int *status) {
    if (strcmp(url, "/items") == 0) {
        if (cinfo->data == NULL) {
            snprintf(resp, resp_size, "Invalid data");
            *status = MHD_HTTP_BAD_REQUEST;
            printf("Invalid data\n");
        } else {
            char *id_param = strstr(cinfo->data, "id=");
            char *data_param = strstr(cinfo->data, "data=");
            if (id_param && data_param) {
                int id = atoi(id_param + 3);
                data_param = data_param + 5;
                int ret = add_record(id, data_param);
                if (ret == 0) {
                    snprintf(resp, resp_size, "Item added");
                } else if (ret == -1) {
                    snprintf(resp, resp_size, "Item already exists");
                    *status = MHD_HTTP_BAD_REQUEST;
                } else {
                    snprintf(resp, resp_size, "Store full");
                    *status = MHD_HTTP_SERVICE_UNAVAILABLE;
                }
            } else {
                snprintf(resp, resp_size, "Invalid data");
                *status = MHD_HTTP_BAD_REQUEST;
            }
        }
    } else {
        snprintf(resp, resp_size, "Not found");
        *status = MHD_HTTP_NOT_FOUND;
    }
}

static void handle_put(struct ConnInfo *cinfo, const char *url, char *resp, size_t resp_size, int *status) {
    if (strncmp(url, "/items/", 7) == 0) {
        int id = atoi(url + 7);
        if (cinfo->data == NULL) {
            snprintf(resp, resp_size, "Invalid data");
            *status = MHD_HTTP_BAD_REQUEST;
        } else {
            char *data_param = strstr(cinfo->data, "data=");
            if (data_param) {
                data_param = data_param + 5;
                int ret = update_record(id, data_param);
                if (ret == 0) {
                    snprintf(resp, resp_size, "Item updated");
                } else {
                    snprintf(resp, resp_size, "Item not found");
                    *status = MHD_HTTP_NOT_FOUND;
                }
            } else {
                snprintf(resp, resp_size, "Invalid data");
                *status = MHD_HTTP_BAD_REQUEST;
            }
        }
    } else {
        snprintf(resp, resp_size, "Not found");
        *status = MHD_HTTP_NOT_FOUND;
    }
}

static void handle_delete(const char *url, char *resp, size_t resp_size, int *status) {
    if (strncmp(url, "/items/", 7) == 0) {
        int id = atoi(url + 7);
        int ret = delete_record(id);
        if (ret == 0) {
            snprintf(resp, resp_size, "Item deleted");
        } else {
            snprintf(resp, resp_size, "Item not found");
            *status = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(resp, resp_size, "Not found");
        *status = MHD_HTTP_NOT_FOUND;
    }
}

static enum MHD_Result handle_request(void *cls, struct MHD_Connection *connection,
                                       const char *url, const char *method,
                                       const char *version, const char *upload_buf,
                                       size_t *upload_size, void **con_cls) {
    if (*con_cls == NULL) {
        struct ConnInfo *cinfo = malloc(sizeof(struct ConnInfo));
        if (cinfo == NULL) {
            return MHD_NO;
        }
        cinfo->data = NULL;
        cinfo->size = 0;
        *con_cls = cinfo;
        return MHD_YES;
    }

    struct ConnInfo *cinfo = *con_cls;

    if (*upload_size != 0) {
        size_t combined_size = cinfo->size + *upload_size;
        char *merged_data = realloc(cinfo->data, combined_size + 1);
        if (merged_data == NULL) {
            free(cinfo->data);
            free(cinfo);
            *con_cls = NULL;
            return MHD_NO;
        }
        memcpy(merged_data + cinfo->size, upload_buf, *upload_size);
        merged_data[combined_size] = '\0';
        cinfo->data = merged_data;
        cinfo->size = combined_size;
        *upload_size = 0;
        return MHD_YES;
    }

    char resp[1024] = "";
    int status = MHD_HTTP_OK;

    if (strcmp(method, "GET") == 0) {
        handle_get(url, resp, sizeof(resp), &status);
    } else if (strcmp(method, "POST") == 0) {
        handle_post(cinfo, url, resp, sizeof(resp), &status);
    } else if (strcmp(method, "PUT") == 0) {
        handle_put(cinfo, url, resp, sizeof(resp), &status);
    } else if (strcmp(method, "DELETE") == 0) {
        handle_delete(url, resp, sizeof(resp), &status);
    } else {
        snprintf(resp, sizeof(resp), "Method not allowed");
        status = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_resp = MHD_create_response_from_buffer(strlen(resp),
                                            (void*)resp, MHD_RESPMEM_MUST_COPY);
    int queue_result = MHD_queue_response(connection, status, mhd_resp);
    MHD_destroy_response(mhd_resp);

    if (cinfo->data) {
        free(cinfo->data);
    }
    free(cinfo);
    *con_cls = NULL;
    return queue_result;
}

int main() {
    init_inventory();
    struct MHD_Daemon *daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 LISTEN_PORT,
                                                 NULL,
                                                 NULL,
                                                 &handle_request,
                                                 NULL,
                                                 MHD_OPTION_END);
    if (daemon == NULL) {
        fprintf(stderr, "Failed to start server\n");
        return 1;
    }
    printf("Server running on port %d\n", LISTEN_PORT);
    getchar();
    MHD_stop_daemon(daemon);
    return 0;
}