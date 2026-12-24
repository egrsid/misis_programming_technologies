package main

import (
	"encoding/json"
	"log"
	"os"
)

func main() {
	var lines []string
	if err := json.NewDecoder(os.Stdin).Decode(&lines); err != nil {
		log.Fatal(err)
	}
	result := solve(lines)
	if result == nil {
		result = []string{}
	}
	if err := json.NewEncoder(os.Stdout).Encode(result); err != nil {
		log.Fatal(err)
	}
}
