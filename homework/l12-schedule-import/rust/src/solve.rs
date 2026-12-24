use std::collections::HashSet;

pub fn solve(lines: &[&str]) -> Vec<String> {
    let mut seen = HashSet::new();
    let mut result = Vec::new();
    for &line in lines {
        let separator = ' ';
        // TODO: реализуйте расширение из README.
        let fields: Vec<_> = line.split(separator).collect();
        if let [day, slot, value] = fields[..] {
            if seen.insert((day, slot)) {
                result.push(format!("{day} {slot} {value}"));
            }
        }
    }
    result
}
