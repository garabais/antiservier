const std = @import("std");
const c = @cImport({
    @cInclude("webserver.h");
});

fn handle_root(req: ?*c.request_t, res: ?*c.response_t) callconv(.c) void {
    _ = req;
    c.response_set_status(res, 200, "OK");
    c.response_set_header(res, "Content-Type", "text/plain");
    c.response_set_body(res, "Hello from Zig!");
}

pub fn main() !void {
    var opts: c.server_opts_t = undefined;
    opts.port = 8081;
    opts.num_threads = 4;
    opts.log_level = c.LOG_INFO;
    opts.log_fn = null;
    opts.alloc_fn = null;
    opts.free_fn = null;

    const server = c.server_create(&opts);
    if (server == null) {
        std.debug.print("Failed to create server\n", .{});
        return;
    }
    defer c.server_free(server);

    c.server_add_route(server, "GET", "/", handle_root);

    std.debug.print("Starting Zig server on port {d}...\n", .{opts.port});
    c.server_start(server);
}
