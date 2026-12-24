const std = @import("std");
const solve = @import("solve.zig").solve;

pub fn main() !void {
    var arena = std.heap.ArenaAllocator.init(std.heap.page_allocator);
    defer arena.deinit();
    const alloc = arena.allocator();
    const input = try std.io.getStdIn().reader().readAllAlloc(alloc, 65536);
    const parsed = try std.json.parseFromSlice([]const []const u8, alloc, input, .{});
    const result = try solve(alloc, parsed.value);
    const out = std.io.getStdOut().writer();
    try std.json.stringify(result, .{}, out);
    try out.writeByte('\n');
}
