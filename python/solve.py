def solve(lines):
    seen = set()
    result = []
    for line in lines:
    # TODO: реализуйте расширение из README.
        fields = line.split()
        if len(fields) != 3:
            continue
        day, slot, value = fields
        if (day, slot) not in seen:
            seen.add((day, slot))
            result.append(f"{day} {slot} {value}")
    return result
