#include "webserver.h"
#include <stdio.h>
#include <string.h>

void handle_root(request_t *req, response_t *res) {
    (void)req;
    response_set_status(res, 200, "OK");
    response_set_header(res, "Content-Type", "text/plain");
    response_set_body(res, "Welcome to the C Webserver Library!");
}

void handle_hello(request_t *req, response_t *res) {
    (void)req;
    response_set_status(res, 200, "OK");
    response_set_header(res, "Content-Type", "application/json");
    response_set_body(res, "{\"message\": \"Hello, World!\"}");
}

int main() {
    server_opts_t opts;
    opts.port = 8080;
    opts.num_threads = 4;
    opts.log_level = LOG_INFO;
    opts.log_fn = NULL; // Use default
    opts.alloc_fn = NULL; // Use default
    opts.free_fn = NULL; // Use default


    server_t *server = server_create(&opts);
    if (!server) {
        fprintf(stderr, "Failed to create server\n");
        return 1;
    }

    server_add_route(server, "GET", "/", handle_root);
    server_add_route(server, "GET", "/hello", handle_hello);

    printf("Starting server on port %d...\n", opts.port);
    server_start(server);

    server_free(server);
    return 0;
}
