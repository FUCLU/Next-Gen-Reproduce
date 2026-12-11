/* rest_api — semantics-preserving metamorphic variant.
 *
 * Structural changes only:
 *   - fixed-size store traversals are expressed as bounded recursion with
 *     explicit base cases (maximum recursion depth == MAX_ITEMS == 10),
 *   - the monolithic request_handler is decomposed into cohesive helpers
 *     (upload accumulation, per-method dispatch, response emission,
 *     connection-info release).
 * Observable HTTP/stdio behaviour, status codes, strings and exit codes are
 * byte-for-byte identical to the original.
 */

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

/* --------------------------------------------------------------------- */
/* Bounded recursion over the fixed-size store.                          */
/* Every helper has an explicit base case (i >= MAX_ITEMS), so recursion */
/* depth is bounded by MAX_ITEMS and can never overflow the stack.       */
/* --------------------------------------------------------------------- */

static void init_store_from(int i)
{
    if (i >= MAX_ITEMS) {
        return;                       /* base case: all slots visited */
    }
    store[i].active = 0;
    init_store_from(i + 1);           /* bounded recursive step */
}

void init_store()
{
    init_store_from(0);
}

static int find_index_from(int id, int i)
{
    if (i >= MAX_ITEMS) {
        return -1;                    /* base case: slot not present */
    }
    if (store[i].active && store[i].id == id) {
        return i;                     /* base case: slot found */
    }
    return find_index_from(id, i + 1);
}

int find_index(int id)
{
    return find_index_from(id, 0);
}

static int find_free_slot_from(int i)
{
    if (i >= MAX_ITEMS) {
        return -1;                    /* base case: store exhausted */
    }
    if (!store[i].active) {
        return i;                     /* base case: free slot found */
    }
    return find_free_slot_from(i + 1);
}

static void store_slot(int slot, int id, const char *data)
{
    store[slot].id = id;
    strncpy(store[slot].data, data, DATA_SIZE - 1);
    store[slot].data[DATA_SIZE - 1] = '\0';
    store[slot].active = 1;
}

int add_item(int id, const char *data)
{
    if (find_index(id) != -1) {
        return -1;
    }
    int slot = find_free_slot_from(0);
    if (slot == -1) {
        return -2;
    }
    store_slot(slot, id, data);
    return 0;
}

const char* get_item_data(int id)
{
    int index = find_index(id);
    if (index != -1) {
        return store[index].data;
    }
    return NULL;
}

int update_item(int id, const char *data)
{
    int index = find_index(id);
    if (index == -1) {
        return -1;
    }
    strncpy(store[index].data, data, DATA_SIZE - 1);
    store[index].data[DATA_SIZE - 1] = '\0';
    return 0;
}

int delete_item(int id)
{
    int index = find_index(id);
    if (index == -1) {
        return -1;
    }
    store[index].active = 0;
    return 0;
}

static void append_item_line(char *buffer, size_t buffer_size, int i)
{
    char line[300];
    snprintf(line, sizeof(line), "ID: %d, Data: %s\n", store[i].id, store[i].data);
    strncat(buffer, line, buffer_size - strlen(buffer) - 1);
}

static void list_items_from(char *buffer, size_t buffer_size, int i)
{
    if (i >= MAX_ITEMS) {
        return;                       /* base case: all slots visited */
    }
    if (store[i].active) {
        append_item_line(buffer, buffer_size, i);
    }
    list_items_from(buffer, buffer_size, i + 1);
}

void list_items_str(char *buffer, size_t buffer_size)
{
    snprintf(buffer, buffer_size, "Items:\n");
    list_items_from(buffer, buffer_size, 0);
}

/* --------------------------------------------------------------------- */
/* HTTP plumbing helpers                                                 */
/* --------------------------------------------------------------------- */

static enum MHD_Result accumulate_upload(struct connection_info_struct *con_info,
                                         const char *upload_data,
                                         size_t *upload_data_size,
                                         void **con_cls)
{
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

static enum MHD_Result send_mhd_response(struct MHD_Connection *connection,
                                         const char *response,
                                         int status_code)
{
    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(strlen(response),
                                            (void*)response, MHD_RESPMEM_MUST_COPY);
    int ret_val = MHD_queue_response(connection, status_code, mhd_response);
    MHD_destroy_response(mhd_response);
    return ret_val;
}

static void release_connection_info(struct connection_info_struct *con_info, void **con_cls)
{
    if (con_info->data) {
        free(con_info->data);
    }
    free(con_info);
    *con_cls = NULL;
}

/* --------------------------------------------------------------------- */
/* Response-body helpers shared by the per-method handlers               */
/* --------------------------------------------------------------------- */

static void reply_not_found(char *response, size_t response_size, int *status_code)
{
    snprintf(response, response_size, "Not found");
    *status_code = MHD_HTTP_NOT_FOUND;
}

static void reply_invalid_data(char *response, size_t response_size, int *status_code)
{
    snprintf(response, response_size, "Invalid data");
    *status_code = MHD_HTTP_BAD_REQUEST;
}

/* --------------------------------------------------------------------- */
/* Per-method handlers                                                   */
/* --------------------------------------------------------------------- */

static void handle_get_request(const char *url, char *response,
                               size_t response_size, int *status_code)
{
    if (strcmp(url, "/items") == 0) {
        list_items_str(response, response_size);
        return;
    }

    if (strncmp(url, "/items/", 7) == 0) {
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
        return;
    }

    reply_not_found(response, response_size, status_code);
}

static void handle_post_request(struct connection_info_struct *con_info,
                                const char *url, char *response,
                                size_t response_size, int *status_code)
{
    if (strcmp(url, "/items") != 0) {
        reply_not_found(response, response_size, status_code);
        return;
    }

    if (con_info->data == NULL) {
        printf("Invalid data\n");
        reply_invalid_data(response, response_size, status_code);
        return;
    }

    char *id_str = strstr(con_info->data, "id=");
    char *data_str = strstr(con_info->data, "data=");
    if (!(id_str && data_str)) {
        reply_invalid_data(response, response_size, status_code);
        return;
    }

    int id = atoi(id_str + 3);
    data_str = data_str + 5;
    int ret = add_item(id, data_str);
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

static void handle_put_request(struct connection_info_struct *con_info,
                               const char *url, char *response,
                               size_t response_size, int *status_code)
{
    if (strncmp(url, "/items/", 7) != 0) {
        reply_not_found(response, response_size, status_code);
        return;
    }

    int id = atoi(url + 7);

    if (con_info->data == NULL) {
        reply_invalid_data(response, response_size, status_code);
        return;
    }

    char *data_str = strstr(con_info->data, "data=");
    if (data_str == NULL) {
        reply_invalid_data(response, response_size, status_code);
        return;
    }

    data_str = data_str + 5;
    int ret = update_item(id, data_str);
    if (ret == 0) {
        snprintf(response, response_size, "Item updated");
    } else {
        snprintf(response, response_size, "Item not found");
        *status_code = MHD_HTTP_NOT_FOUND;
    }
}

static void handle_delete_request(const char *url, char *response,
                                  size_t response_size, int *status_code)
{
    if (strncmp(url, "/items/", 7) != 0) {
        reply_not_found(response, response_size, status_code);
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

static void dispatch_request(struct connection_info_struct *con_info,
                             const char *url, const char *method,
                             char *response, size_t response_size,
                             int *status_code)
{
    if (strcmp(method, "GET") == 0) {
        handle_get_request(url, response, response_size, status_code);
    } else if (strcmp(method, "POST") == 0) {
        handle_post_request(con_info, url, response, response_size, status_code);
    } else if (strcmp(method, "PUT") == 0) {
        handle_put_request(con_info, url, response, response_size, status_code);
    } else if (strcmp(method, "DELETE") == 0) {
        handle_delete_request(url, response, response_size, status_code);
    } else {
        snprintf(response, response_size, "Method not allowed");
        *status_code = MHD_HTTP_METHOD_NOT_ALLOWED;
    }
}

/* --------------------------------------------------------------------- */
/* libmicrohttpd callback                                                */
/* --------------------------------------------------------------------- */

static enum MHD_Result request_handler(void *cls, struct MHD_Connection *connection,
                                       const char *url, const char *method,
                                       const char *version, const char *upload_data,
                                       size_t *upload_data_size, void **con_cls)
{
    (void)cls;
    (void)version;

    if (*con_cls == NULL) {
        struct connection_info_struct *con_info = malloc(sizeof(struct connection_info_struct));
        if (con_info == NULL) {
            return MHD_NO;
        }
        con_info->data = NULL;
        con_info->size = 0;
        *con_cls = con_info;
        return MHD_YES;
    }

    struct connection_info_struct *con_info = *con_cls;

    /* Handle incoming POST/PUT data */
    if (*upload_data_size != 0) {
        return accumulate_upload(con_info, upload_data, upload_data_size, con_cls);
    }

    char response[1024] = "";
    int status_code = MHD_HTTP_OK;

    dispatch_request(con_info, url, method, response, sizeof(response), &status_code);

    enum MHD_Result ret_val = send_mhd_response(connection, response, status_code);

    release_connection_info(con_info, con_cls);

    return ret_val;
}

int main()
{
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