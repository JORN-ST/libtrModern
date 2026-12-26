// Generator modelu TR-181: XML -> C. Ten sam kontrakt co Python:
// deterministyczny output, sortowanie po sciezce, hash SHA256 modelu.
// Bez zaleznosci: prosty parser atrybutow object/parameter.
use std::collections::BTreeMap;
use std::env;
use std::fs;


fn attr(tag: &str, name: &str) -> Option<String> {
    let pat = format!("{}=\"", name);
    let start = tag.find(&pat)? + pat.len();
    let end = tag[start..].find('"')? + start;
    Some(tag[start..end].to_string())
}

fn main() {
    let args: Vec<String> = env::args().collect();
    let xml = fs::read_to_string(&args[1]).unwrap();
    let mut params: BTreeMap<String, (String, String)> = BTreeMap::new();
    let mut current_obj = String::new();
    let mut current_obj_access = String::from("readOnly");
    let mut in_model = false;
    for chunk in xml.split('<') {
        if chunk.starts_with("model ") {
            let name = attr(chunk, "name").unwrap_or_default();
            if !name.starts_with('_') { in_model = true; }
            continue;
        }
        if in_model && chunk.starts_with("/model") { in_model = false; continue; }
        if !in_model { continue; }
        if chunk.starts_with("object ") {
            current_obj = attr(chunk, "base").or_else(|| attr(chunk, "name")).unwrap_or_default();
            current_obj_access = attr(chunk, "access").unwrap_or_else(|| "readOnly".into());
        } else if chunk.starts_with("parameter ") {
            let name = attr(chunk, "base").or_else(|| attr(chunk, "name")).unwrap_or_default();
            if name.is_empty() { continue; }
            let access = attr(chunk, "access").unwrap_or_else(|| current_obj_access.clone());
            params.entry(format!("{}{}", current_obj, name)).or_insert((access, "string".into()));
        }
    }
    if let Some(profile) = args.get(5).filter(|s| s.as_str() != "FULL") {
        let prefixes: Vec<_> = include_str!("../../model-profiles.txt").lines()
            .find(|l| l.split_whitespace().next() == Some(profile.as_str()))
            .expect("unknown profile").split_whitespace().skip(1).collect();
        params.retain(|name, _| prefixes.iter().any(|prefix| name.starts_with(*prefix)));
    }
    assert!(!params.is_empty());
    let hash = std::process::Command::new("sha256sum").arg("--").arg(&args[1]).output().unwrap();
    assert!(hash.status.success());
    let digest = std::str::from_utf8(&hash.stdout).unwrap().split_whitespace().next().unwrap();
    let mut offset = 0u32;
    let mut pool = Vec::new();
    let mut rows = String::new();
    for (path, (access, _)) in &params {
        assert!(path.bytes().all(|b| b.is_ascii_alphanumeric() || b"_.{} -".contains(&b)));
        let len = u16::try_from(path.len()).expect("path exceeds uint16_t");
        let acc = if access == "readWrite" { "TRM_RW" } else { "TRM_RO" };
        pool.push(format!("    \"{path}\\0\""));
        rows.push_str(&format!("    {{{offset}, {len}, {acc}, TRM_TYPE_STRING}},\n"));
        offset = offset.checked_add(u32::from(len)+1).expect("pool exceeds uint32_t");
    }
    // The compiler supplies the last terminator.
    let last = pool.last_mut().unwrap();
    last.truncate(last.len() - 3);
    last.push('"');
    for (template, dest) in [
        include_str!("../../templates/model.h.in"),
        include_str!("../../templates/model.c.in"),
        include_str!("../../templates/model.hpp.in"),
    ].iter().zip(args.iter().skip(2)) {
        let text = template.replace("@HASH@",digest).replace("@COUNT@", &params.len().to_string())
            .replace("@BYTES@", &offset.to_string()).replace("@POOL@", &pool.join("\n")).replace("@ROWS@", &rows);
        fs::write(dest, text).unwrap();
    }
}
