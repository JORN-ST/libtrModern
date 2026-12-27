//! Bounded SOAP/CWMP subset compatible with the C codec's local-name contract.
//! No heap, no recursion, no unsafe. Borrowed parameter slices never outlive input.
pub const MAX_DEPTH: usize = 32;
pub const MAX_NAMES: usize = 64;
pub const MAX_ID: usize = 63;

#[repr(u8)]
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Rpc {
    Unknown = 0,
    Inform,
    InformResponse,
    GetParameterValues,
    GetParameterValuesResponse,
    SetParameterValues,
    SetParameterValuesResponse,
    GetParameterNames,
    Reboot,
    FactoryReset,
    Download,
    Upload,
    TransferComplete,
    GetRpcMethods,
    Fault,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Error {
    InvalidXml,
    UnsupportedRpc,
    DepthLimit,
    NameLimit,
    IdLimit,
    InvalidId,
    OutputTooSmall,
}

#[derive(Debug)]
pub struct Message<'a> {
    pub rpc: Rpc,
    id: [u8; MAX_ID + 1],
    id_len: usize,
    names: [&'a [u8]; MAX_NAMES],
    name_count: usize,
}
impl<'a> Message<'a> {
    fn new() -> Self {
        Self {
            rpc: Rpc::Unknown,
            id: [0; MAX_ID + 1],
            id_len: 0,
            names: [&[]; MAX_NAMES],
            name_count: 0,
        }
    }
    pub fn id(&self) -> &[u8] {
        &self.id[..self.id_len]
    }
    pub fn id_str(&self) -> Option<&str> {
        core::str::from_utf8(self.id()).ok()
    }
    pub fn names(&self) -> &[&'a [u8]] {
        &self.names[..self.name_count]
    }
}
fn local(tag: &[u8]) -> &[u8] {
    if let Some(i) = tag.iter().position(|&b| b == b':') {
        &tag[i + 1..]
    } else {
        tag
    }
}
fn rpc(tag: &[u8]) -> Rpc {
    match local(tag) {
        b"Inform" => Rpc::Inform,
        b"InformResponse" => Rpc::InformResponse,
        b"GetParameterValues" => Rpc::GetParameterValues,
        b"GetParameterValuesResponse" => Rpc::GetParameterValuesResponse,
        b"SetParameterValues" => Rpc::SetParameterValues,
        b"SetParameterValuesResponse" => Rpc::SetParameterValuesResponse,
        b"GetParameterNames" => Rpc::GetParameterNames,
        b"Reboot" => Rpc::Reboot,
        b"FactoryReset" => Rpc::FactoryReset,
        b"Download" => Rpc::Download,
        b"Upload" => Rpc::Upload,
        b"TransferComplete" => Rpc::TransferComplete,
        b"GetRPCMethods" => Rpc::GetRpcMethods,
        b"Fault" => Rpc::Fault,
        _ => Rpc::Unknown,
    }
}
fn space(b: u8) -> bool {
    matches!(b, b' ' | b'\t' | b'\r' | b'\n')
}
fn skip_space(xml: &[u8], p: &mut usize) {
    while xml.get(*p).is_some_and(|b| space(*b)) {
        *p += 1;
    }
}
fn scan(xml: &[u8], needle: &[u8]) -> Option<usize> {
    xml.windows(needle.len()).position(|w| w == needle)
}
const ENTITIES: [(&[u8], u8); 5] = [
    (b"&amp;", b'&'),
    (b"&lt;", b'<'),
    (b"&gt;", b'>'),
    (b"&quot;", b'"'),
    (b"&apos;", b'\''),
];
fn decode_id(input: &[u8], msg: &mut Message<'_>) -> Result<(), Error> {
    let mut p = 0;
    while p < input.len() {
        if msg.id_len == MAX_ID {
            return Err(Error::IdLimit);
        }
        let (byte, consumed) = if input[p] == b'&' {
            let (entity, b) = ENTITIES
                .iter()
                .find(|(e, _)| input[p..].starts_with(e))
                .ok_or(Error::InvalidId)?;
            (*b, entity.len())
        } else {
            (input[p], 1)
        };
        msg.id[msg.id_len] = byte;
        msg.id_len += 1;
        p += consumed;
    }
    Ok(())
}
pub fn parse(xml: &[u8]) -> Result<Message<'_>, Error> {
    if xml.is_empty() || xml.iter().any(|b| *b < 0x20 && !space(*b)) {
        return Err(Error::InvalidXml);
    }
    let mut m = Message::new();
    let mut stack: [&[u8]; MAX_DEPTH] = [&[]; MAX_DEPTH];
    let (mut root, mut header, mut body, mut seen_id) = (false, false, false, false);
    let (mut p, mut depth) = (0, 0);
    while p < xml.len() {
        let text = p;
        while p < xml.len() && xml[p] != b'<' {
            if depth < 3 && !space(xml[p]) {
                return Err(Error::InvalidXml);
            }
            p += 1;
        }
        if p == xml.len() {
            break;
        }
        let text_end = p;
        let id = depth == 3 && local(stack[1]) == b"Header" && local(stack[2]) == b"ID";
        let param = depth == 5
            && local(stack[1]) == b"Body"
            && local(stack[3]) == b"ParameterNames"
            && local(stack[4]) == b"string";
        p += 1;
        match xml.get(p).copied().ok_or(Error::InvalidXml)? {
            b'/' => {
                p += 1;
                if depth == 0 {
                    return Err(Error::InvalidXml);
                }
                depth -= 1;
                let open = stack[depth];
                if !xml[p..].starts_with(open) {
                    return Err(Error::InvalidXml);
                }
                p += open.len();
                skip_space(xml, &mut p);
                if xml.get(p) != Some(&b'>') {
                    return Err(Error::InvalidXml);
                }
                if id {
                    decode_id(&xml[text..text_end], &mut m)?;
                }
                if param {
                    if m.name_count == MAX_NAMES {
                        return Err(Error::NameLimit);
                    }
                    m.names[m.name_count] = &xml[text..text_end];
                    m.name_count += 1;
                }
                p += 1;
                continue;
            }
            _ if id || param => return Err(Error::InvalidXml),
            b'?' => {
                p += 1;
                let i = scan(&xml[p..], b"?>").ok_or(Error::InvalidXml)?;
                p += i + 2;
                continue;
            }
            b'!' if xml[p..].starts_with(b"!--") => {
                p += 3;
                let i = scan(&xml[p..], b"-->").ok_or(Error::InvalidXml)?;
                p += i + 3;
                continue;
            }
            b'!' => return Err(Error::InvalidXml),
            _ => {}
        }
        if depth == MAX_DEPTH {
            return Err(Error::DepthLimit);
        }
        let start = p;
        while let Some(&b) = xml.get(p) {
            if space(b) || matches!(b, b'/' | b'>') {
                break;
            }
            if matches!(b, b'<' | b'=' | b'"' | b'\'') {
                return Err(Error::InvalidXml);
            }
            p += 1;
        }
        let tag = &xml[start..p];
        if tag.is_empty() {
            return Err(Error::InvalidXml);
        }
        while xml.get(p).is_some_and(|b| space(*b)) {
            skip_space(xml, &mut p);
            if matches!(xml.get(p), None | Some(b'/' | b'>')) {
                break;
            }
            let attr = p;
            while let Some(&b) = xml.get(p) {
                if space(b) || matches!(b, b'=' | b'>' | b'<') {
                    break;
                }
                p += 1;
            }
            if p == attr {
                return Err(Error::InvalidXml);
            }
            skip_space(xml, &mut p);
            if xml.get(p) != Some(&b'=') {
                return Err(Error::InvalidXml);
            }
            p += 1;
            skip_space(xml, &mut p);
            let quote = *xml.get(p).ok_or(Error::InvalidXml)?;
            if !matches!(quote, b'"' | b'\'') {
                return Err(Error::InvalidXml);
            }
            p += 1;
            while let Some(&b) = xml.get(p) {
                if b == quote {
                    break;
                }
                if b == b'<' {
                    return Err(Error::InvalidXml);
                }
                p += 1;
            }
            if xml.get(p) != Some(&quote) {
                return Err(Error::InvalidXml);
            }
            p += 1;
        }
        let empty = xml.get(p) == Some(&b'/');
        if empty {
            p += 1;
        }
        if xml.get(p) != Some(&b'>') {
            return Err(Error::InvalidXml);
        }
        p += 1;
        if depth == 0 {
            if root || local(tag) != b"Envelope" {
                return Err(Error::InvalidXml);
            }
            root = true;
        } else if depth == 1 {
            if !header && !body && local(tag) == b"Header" {
                header = true;
            } else if !body && local(tag) == b"Body" {
                body = true;
            } else {
                return Err(Error::InvalidXml);
            }
        } else if depth == 2 && body {
            if m.rpc != Rpc::Unknown {
                return Err(Error::InvalidXml);
            }
            m.rpc = rpc(tag);
            if m.rpc == Rpc::Unknown {
                return Err(Error::UnsupportedRpc);
            }
        } else if depth == 2 && local(tag) == b"ID" {
            if seen_id {
                return Err(Error::InvalidXml);
            }
            seen_id = true;
        }
        if !empty {
            stack[depth] = tag;
            depth += 1;
        }
    }
    if depth == 0 && m.rpc != Rpc::Unknown {
        Ok(m)
    } else {
        Err(Error::InvalidXml)
    }
}
const PREFIX:&[u8]=b"<?xml version=\"1.0\" encoding=\"UTF-8\"?><soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\" xmlns:cwmp=\"urn:dslforum-org:cwmp-1-0\"><soap:Header><cwmp:ID soap:mustUnderstand=\"1\">";
const SUFFIX:&[u8]=b"</cwmp:ID></soap:Header><soap:Body><cwmp:InformResponse><MaxEnvelopes>1</MaxEnvelopes></cwmp:InformResponse></soap:Body></soap:Envelope>";
/// Write the C-compatible InformResponse and terminating NUL. Returned length excludes NUL.
pub fn write_inform_response(buf: &mut [u8], id: Option<&[u8]>) -> Result<usize, Error> {
    let id = id.unwrap_or(b"1");
    if id.len() > MAX_ID {
        return Err(Error::IdLimit);
    }
    if id.iter().any(|b| *b < 32) {
        return Err(Error::InvalidId);
    }
    let escaped_len: usize = id
        .iter()
        .map(|b| {
            ENTITIES
                .iter()
                .find(|(_, s)| s == b)
                .map_or(1, |(e, _)| e.len())
        })
        .sum();
    let required = PREFIX.len() + escaped_len + SUFFIX.len() + 1;
    if buf.len() < required {
        return Err(Error::OutputTooSmall);
    }
    let mut p = PREFIX.len();
    buf[..p].copy_from_slice(PREFIX);
    for b in id {
        if let Some((entity, _)) = ENTITIES.iter().find(|(_, s)| s == b) {
            buf[p..p + entity.len()].copy_from_slice(entity);
            p += entity.len();
        } else {
            buf[p] = *b;
            p += 1;
        }
    }
    buf[p..p + SUFFIX.len()].copy_from_slice(SUFFIX);
    p += SUFFIX.len();
    buf[p] = 0;
    Ok(p)
}
