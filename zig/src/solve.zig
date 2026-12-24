const std = @import("std");
const Allocator = std.mem.Allocator;

pub fn solve(alloc: Allocator, lines: []const []const u8) ![][]const u8 {
    if (lines.len == 0) return &.{};
    var scores = std.StringHashMap([]const u8).init(alloc);
    for (lines[1..]) |line| {
        const index = std.mem.lastIndexOfScalar(u8, line, ' ').?;
        try scores.put(line[0..index], line[index + 1 ..]);
    }

    var keys = std.ArrayList([]const u8).init(alloc);
    var iterator = scores.keyIterator();
    while (iterator.next()) |key| try keys.append(key.*);
    std.mem.sort([]const u8, keys.items, {}, struct {
        fn less(_: void, a: []const u8, b: []const u8) bool {
            return std.mem.lessThan(u8, a, b);
        }
    }.less);
    const separator: u8 = ' ';
    // TODO: реализуйте расширение из README.
    var result = std.ArrayList([]const u8).init(alloc);
    for (keys.items) |key| {
        const index = std.mem.indexOfScalar(u8, key, ' ').?;
        const row = try std.fmt.allocPrint(alloc, "{s}{c}{s}{c}{s}", .{
            key[0..index], separator, key[index + 1 ..], separator, scores.get(key).?,
        });
        try result.append(row);
    }
    return result.items;
}
