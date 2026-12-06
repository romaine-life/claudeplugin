//! The crate side by side with the Go package (ATT-145). The Go's compare test
//! (compare/compare_test.go) writes its cases and answers into `CMP_DIR`; this runs each case
//! through the Rust, prints how many it compared and every difference, and fails on any.
//! With no `CMP_DIR` it returns at once, so `cargo test` passes over it. The cases are the
//! host's: Windows' list separator and quoting on Windows, Unix's elsewhere.

use serde_json::Value;

#[test]
fn compare_with_go() {
    let Ok(dir) = std::env::var("CMP_DIR") else {
        return;
    };
    let data = std::fs::read(std::path::Path::new(&dir).join("claudeplugin.json")).unwrap();
    let cases: Vec<Value> = serde_json::from_slice(&data).unwrap();
    let mut differ = 0;
    for c in &cases {
        let (dirs, name) = (c["dirs"].as_str().unwrap(), c["name"].as_str().unwrap());
        let got = claudeplugin::loaded(dirs, name);
        if got != c["loaded"].as_bool().unwrap() {
            differ += 1;
            println!("DIFFERS {c}: Rust {got}");
        }
    }
    println!(
        "claudeplugin: {} cases compared, {differ} differ",
        cases.len()
    );
    assert!(!cases.is_empty(), "no cases in {dir}");
    assert_eq!(differ, 0);
}
