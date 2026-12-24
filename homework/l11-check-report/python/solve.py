def solve(lines):
    if not lines:
        return []
    scores = {}
    for line in lines[1:]:
        group, student, score = line.split()
        scores[group, student] = int(score)
    separator = " "
    # TODO: реализуйте расширение из README.
    return [separator.join((group, student, str(score)))
            for (group, student), score in sorted(scores.items())]
