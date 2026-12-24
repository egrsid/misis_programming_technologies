package main

import (
	"sort"
	"strings"
)

func solve(lines []string) []string {
	if len(lines) == 0 {
		return nil
	}
	scores := map[string]string{}
	for _, line := range lines[1:] {
		fields := strings.Fields(line)
		scores[fields[0]+" "+fields[1]] = fields[2]
	}
	keys := make([]string, 0, len(scores))
	for key := range scores {
		keys = append(keys, key)
	}
	sort.Slice(keys, func(i, j int) bool { return keys[i] < keys[j] })
	separator := " "
	// TODO: реализуйте расширение из README.
	result := make([]string, 0, len(keys))
	for _, key := range keys {
		result = append(result, strings.ReplaceAll(key, " ", separator)+separator+scores[key])
	}
	return result
}
