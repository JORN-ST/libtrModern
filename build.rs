// Pure Rust build-time generator for the canonical TR-181 common model.
// Same deterministic object/parameter extraction contract as tools/gen-rs on C branch.
use sha2::{Digest, Sha256};
use std::{collections::BTreeMap, env, fs, path::PathBuf};

fn attr<'a>(tag: &'a str, name: &str) -> Option<&'a str> {
    let pattern = format!("{name}=\"");
    let start = tag.find(&pattern)? + pattern.len();
    let end = tag[start..].find('"')? + start;
    Some(&tag[start..end])
}

fn main() {
    println!("cargo:rerun-if-changed=model/tr-181-2-14-1-common.xml");
    println!("cargo:rerun-if-changed=tools/model-profiles.txt");
    let bytes = fs::read("model/tr-181-2-14-1-common.xml").expect("canonical TR-181 XML");
    let xml = std::str::from_utf8(&bytes).expect("UTF-8 XML");
    let sha = format!("{:x}", Sha256::digest(&bytes));
    let mut params: BTreeMap<String, u8> = BTreeMap::new();
    let (mut object, mut object_access, mut in_model) = ("", "readOnly", false);
    for chunk in xml.split('<') {
        if chunk.starts_with("model ") {
            let name = attr(chunk, "name").unwrap_or_default();
            if !name.starts_with('_') {
                in_model = true;
            }
            continue;
        }
        if in_model && chunk.starts_with("/model") {
            in_model = false;
            continue;
        }
        if !in_model {
            continue;
        }
        if chunk.starts_with("object ") {
            object = attr(chunk, "base")
                .or_else(|| attr(chunk, "name"))
                .unwrap_or_default();
            object_access = attr(chunk, "access").unwrap_or("readOnly");
        } else if chunk.starts_with("parameter ") {
            let name = attr(chunk, "base")
                .or_else(|| attr(chunk, "name"))
                .unwrap_or_default();
            if name.is_empty() {
                continue;
            }
            let access = attr(chunk, "access").unwrap_or(object_access);
            params
                .entry(format!("{object}{name}"))
                .or_insert(u8::from(access == "readWrite"));
        }
    }
    let chosen: Vec<&str> = ["MINIMAL", "GPON", "ROUTER", "WIFI"]
        .into_iter()
        .filter(|p| env::var_os(format!("CARGO_FEATURE_PROFILE_{p}")).is_some())
        .collect();
    assert!(chosen.len() <= 1, "model profiles are mutually exclusive");
    let profile = chosen.first().copied().unwrap_or("FULL");
    if profile != "FULL" {
        let prefixes: Vec<_> = include_str!("tools/model-profiles.txt")
            .lines()
            .find(|l| l.split_whitespace().next() == Some(profile))
            .expect("known model profile")
            .split_whitespace()
            .skip(1)
            .collect();
        params.retain(|p, _| prefixes.iter().any(|prefix| p.starts_with(prefix)));
    }
    assert!(!params.is_empty(), "empty model");
    let mut pool = Vec::new();
    let mut rows = String::new();
    for (path, access) in &params {
        assert!(
            path.bytes()
                .all(|b| b.is_ascii_alphanumeric() || b"_.{} -".contains(&b)),
            "unexpected path characters"
        );
        let offset = u32::try_from(pool.len()).expect("pool too large");
        let len = u16::try_from(path.len()).expect("path exceeds u16");
        pool.extend_from_slice(path.as_bytes());
        pool.push(0);
        rows.push_str(&format!("    ParamDesc {{ path_offset: {offset}, path_length: {len}, access: {access}, type_id: 1 }},\n"));
    }
    let out = PathBuf::from(env::var_os("OUT_DIR").unwrap());
    fs::write(out.join("path_pool.bin"), &pool).unwrap();
    fs::write(out.join("model.rs"), format!(
        "pub const MODEL_SHA256: &str = \"{sha}\";\npub const MODEL_PROFILE: &str = \"{profile}\";\npub const PARAM_COUNT: usize = {};\npub const POOL_BYTES: usize = {};\npub static PATH_POOL: &[u8; POOL_BYTES] = include_bytes!(concat!(env!(\"OUT_DIR\"), \"/path_pool.bin\"));\npub static PARAMS: [ParamDesc; PARAM_COUNT] = [\n{rows}];\n",
        params.len(),pool.len()
    )).unwrap();
}
