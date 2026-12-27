//! Read-only compact model generated directly from the canonical XML.
use core::str;

#[repr(u8)]
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Access {
    ReadOnly = 0,
    ReadWrite = 1,
}

#[repr(C)]
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct ParamDesc {
    pub path_offset: u32,
    pub path_length: u16,
    pub access: u8,
    pub type_id: u8,
}
const _: () = assert!(core::mem::size_of::<ParamDesc>() == 8);

include!(concat!(env!("OUT_DIR"), "/model.rs"));

pub fn descriptor(index: usize) -> Option<&'static ParamDesc> {
    PARAMS.get(index)
}

pub fn path_bytes(index: usize) -> Option<&'static [u8]> {
    let d = descriptor(index)?;
    let start = d.path_offset as usize;
    let end = start.checked_add(d.path_length as usize)?;
    if PATH_POOL.get(end) != Some(&0) {
        return None;
    }
    PATH_POOL.get(start..end)
}

pub fn path(index: usize) -> Option<&'static str> {
    str::from_utf8(path_bytes(index)?).ok()
}

pub fn access(index: usize) -> Option<Access> {
    match descriptor(index)?.access {
        0 => Some(Access::ReadOnly),
        1 => Some(Access::ReadWrite),
        _ => None,
    }
}
pub fn type_name(index: usize) -> Option<&'static str> {
    (descriptor(index)?.type_id == 1).then_some("string")
}

/// Exact byte lookup, including literal {i} and any significant trailing space.
pub fn find(name: &[u8]) -> Option<usize> {
    if name.is_empty() || name.len() > u16::MAX as usize {
        return None;
    }
    let mut lo = 0;
    let mut hi = PARAM_COUNT;
    while lo < hi {
        let mid = lo + (hi - lo) / 2;
        match path_bytes(mid)?.cmp(name) {
            core::cmp::Ordering::Less => lo = mid + 1,
            core::cmp::Ordering::Greater => hi = mid,
            core::cmp::Ordering::Equal => return Some(mid),
        }
    }
    None
}
