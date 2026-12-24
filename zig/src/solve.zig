const std = @import("std");
const Allocator = std.mem.Allocator;

pub fn solve(alloc: Allocator, lines: []const []const u8) ![][]const u8 {
    var seen = std.StringHashMap(void).init(alloc);
    var result = std.ArrayList([]const u8).init(alloc);
    for (lines) |line| {
        const separator: u8 = ' ';
        // TODO: реализуйте расширение из README.
        var fields = std.mem.splitScalar(u8, line, separator);
        const day = fields.next().?;
        const slot = fields.next() orelse continue;
        const value = fields.next() orelse continue;
        const key = try std.fmt.allocPrint(alloc, "{s} {s}", .{ day, slot });
        const entry = try seen.getOrPut(key);
        if (!entry.found_existing) {
            try result.append(try std.fmt.allocPrint(alloc, "{s} {s}", .{ key, value }));
        }
    }
    return result.items;
}
