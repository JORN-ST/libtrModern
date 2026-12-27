use libtrmodern::{
    codec::{self, Error, Rpc},
    model,
};
use sha2::{Digest, Sha256};

fn hex(bytes: &[u8]) -> String {
    bytes.iter().map(|b| format!("{b:02x}")).collect()
}
fn unhex(s: &str) -> Vec<u8> {
    let (pairs, remainder) = s.as_bytes().as_chunks::<2>();
    assert!(remainder.is_empty());
    pairs
        .iter()
        .map(|p| u8::from_str_radix(std::str::from_utf8(p).unwrap(), 16).unwrap())
        .collect()
}
#[test]
fn golden_model_exact_bytes_for_selected_profile() {
    let line = include_str!("model_golden.tsv")
        .lines()
        .find(|line| line.split('\t').next() == Some(model::MODEL_PROFILE))
        .expect("profile fixture");
    let values: Vec<_> = line.split('\t').collect();
    assert_eq!(model::PARAM_COUNT, values[1].parse::<usize>().unwrap());
    assert_eq!(model::POOL_BYTES, values[2].parse::<usize>().unwrap());
    let mut sha = Sha256::new();
    sha.update(model::PATH_POOL);
    for p in &model::PARAMS {
        sha.update(p.path_offset.to_le_bytes());
        sha.update(p.path_length.to_le_bytes());
        sha.update([p.access, p.type_id]);
    }
    assert_eq!(format!("{:x}", sha.finalize()), values[3]);
    assert_eq!(
        model::MODEL_SHA256,
        "4e155835a5cb32b1e7e3a3ecd5ebcaf396a9a279bb2807cbeaefd2d99efa627b"
    );
    assert_eq!(size_of::<model::ParamDesc>(), 8);
}
#[test]
fn all_model_paths_find_by_exact_bytes() {
    let mut offset = 0;
    for (i, p) in model::PARAMS.iter().enumerate() {
        let path = model::path_bytes(i).unwrap();
        assert_eq!(model::find(path), Some(i));
        assert_eq!(p.path_offset as usize, offset);
        assert!(model::access(i).is_some());
        assert_eq!(model::type_name(i), Some("string"));
        assert_eq!(model::PATH_POOL[offset + path.len()], 0);
        if i > 0 {
            assert!(model::path_bytes(i - 1).unwrap() < path);
        }
        offset += path.len() + 1;
    }
    assert_eq!(offset, model::POOL_BYTES);
    assert_eq!(model::find(b""), None);
    assert_eq!(model::find(b"Device.DeviceInfo.Manufacturer!"), None);
    assert!(model::find(b"Device.DeviceInfo.Manufacturer").is_some());
    assert_eq!(model::path(model::PARAM_COUNT), None);
}
#[test]
fn differential_c_codec_golden() {
    let mut total = 0;
    let mut tightened = 0;
    for (i, line) in include_str!("codec_golden.tsv").lines().enumerate() {
        let (input, expected) = line.split_once('\t').unwrap();
        let data = unhex(input);
        let got = match codec::parse(&data) {
            Ok(m) => format!(
                "OK:{}:{}:{}:{}",
                m.rpc as u8,
                hex(m.id()),
                m.names().len(),
                m.names()
                    .iter()
                    .map(|x| hex(x))
                    .collect::<Vec<_>>()
                    .join(",")
            ),
            Err(_) => "ERR".to_string(),
        };
        let prohibited = data
            .iter()
            .any(|b| *b < 0x20 && !matches!(*b, b'\t' | b'\n' | b'\r'));
        if prohibited && expected.starts_with("OK:") {
            assert_eq!(got, "ERR", "strict XML control rejection case {}", i + 1);
            tightened += 1;
        } else {
            assert_eq!(got, expected, "C differential case {}", i + 1);
        }
        total += 1;
    }
    assert_eq!(total, 667);
    assert_eq!(tightened, 2);
}
#[test]
fn inform_response_roundtrip_and_bounds() {
    let mut buf = [0u8; 1024];
    let id = b"A&B<>'\"";
    let n = codec::write_inform_response(&mut buf, Some(id)).unwrap();
    assert_eq!(buf[n], 0);
    let response = codec::parse(&buf[..n]).unwrap();
    assert_eq!(response.rpc, Rpc::InformResponse);
    assert_eq!(response.id(), id);
    assert_eq!(
        codec::write_inform_response(&mut buf[..n], Some(id)),
        Err(Error::OutputTooSmall)
    );
    assert_eq!(
        codec::write_inform_response(&mut buf[..n + 1], Some(id)),
        Ok(n)
    );
    assert_eq!(
        codec::write_inform_response(&mut buf, Some(&[b'a'; 64])),
        Err(Error::IdLimit)
    );
    assert_eq!(
        codec::write_inform_response(&mut buf, Some(b"bad\0id")),
        Err(Error::InvalidId)
    );
    let n = codec::write_inform_response(&mut buf, None).unwrap();
    assert_eq!(codec::parse(&buf[..n]).unwrap().id(), b"1");
}
#[test]
fn no_heap_required_and_borrowed_paths() {
    let xml=b"<Envelope><Header><ID>42</ID></Header><Body><GetParameterValues><ParameterNames><string>Device.DeviceInfo.Manufacturer</string></ParameterNames></GetParameterValues></Body></Envelope>";
    let m = codec::parse(xml).unwrap();
    assert_eq!(m.names()[0], b"Device.DeviceInfo.Manufacturer");
    assert!(model::find(m.names()[0]).is_some());
    assert_eq!(m.id_str(), Some("42"));
}
#[test]
fn arbitrary_bytes_do_not_panic() {
    let mut seed = 0x5EED_u64;
    let mut data = [0u8; 256];
    for i in 0..10000 {
        for byte in &mut data {
            seed = seed.wrapping_mul(6364136223846793005).wrapping_add(1);
            *byte = (seed >> 32) as u8;
        }
        let _ = codec::parse(&data[..i % 257]);
    }
}

#[test]
fn reject_illegal_xml_control_bytes() {
    let body = b"<Envelope><Body><!-- \x06 --><Inform/></Body></Envelope>";
    let id = b"<Envelope><Header><ID>ok\x01</ID></Header><Body><Inform/></Body></Envelope>";
    assert!(codec::parse(body).is_err());
    assert!(codec::parse(id).is_err());
    assert!(codec::parse(b"<Envelope>\n\t<Body><Inform/></Body>\r</Envelope>").is_ok());
}
