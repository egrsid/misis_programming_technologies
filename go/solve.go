package main

import "strings"

func solve(lines []string) []string {
	var result []string
	seen := map[[2]string]bool{}
	for _, line := range lines {
		// TODO: реализуйте расширение из README.
		fields := strings.Fields(line)
		if len(fields) != 3 {
			continue
		}
		key := [2]string{fields[0], fields[1]}
		if !seen[key] {
			seen[key] = true
			result = append(result, strings.Join(fields, " "))
		}
	}
	return result
}
