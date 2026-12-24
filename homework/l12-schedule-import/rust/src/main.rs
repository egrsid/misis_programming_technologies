mod solve;

use std::io::{self, Read};

fn main() -> io::Result<()> {
    let mut input = String::new();
    io::stdin().read_to_string(&mut input)?;
    // В допустимых строках ASCII нет JSON-экранирования.
    let lines: Vec<_> = input.split('"').skip(1).step_by(2).collect();
    let result = solve::solve(&lines);
    let rows: Vec<_> = result.iter().map(|line| format!(r#""{line}""#)).collect();
    println!("[{}]", rows.join(","));
    Ok(())
}
