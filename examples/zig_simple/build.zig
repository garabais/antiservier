const std = @import("std");

pub fn build(b: *std.Build) void {
    const target = b.standardTargetOptions(.{});
    const optimize = b.standardOptimizeOption(.{});

    const exe = b.addExecutable(.{
        .name = "zig_example",
        .root_module = b.createModule(.{
            .root_source_file = b.path("src/main.zig"),
            .target = target,
            .optimize = optimize,
        }),
    });



    exe.addIncludePath(b.path("../../include"));
    exe.addObjectFile(b.path("../../build/libweb.a"));
    exe.linkLibC();
    exe.linkSystemLibrary("pthread");

    b.installArtifact(exe);

}
