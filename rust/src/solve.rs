use std::collections::BTreeMap;

pub fn solve(lines: &[&str]) -> Vec<String> {
    let Some((format, attempts)) = lines.split_first() else {
        return Vec::new();
    };
    let mut scores = BTreeMap::new();
    for row in attempts {
        let fields: Vec<_> = row.split_ascii_whitespace().collect();
        if let [group, student, score] = fields[..] {
            scores.insert((group, student), score);
        }
    }
    let separator = ' ';
    // TODO: реализуйте расширение из README.
    let _ = format;
    scores
        .into_iter()
        .map(|((group, student), score)| format!("{group}{separator}{student}{separator}{score}"))
        .collect()
}
