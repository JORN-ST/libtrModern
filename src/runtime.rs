//! Optional bounded, owned runtime state. No std, FFI or unsafe code.
//! Limits count retained payload bytes, not allocator overhead or capacity.
use crate::{codec, model};
use alloc::{collections::VecDeque, string::String, vec::Vec};

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct Limits {
    pub max_entries: usize,
    pub max_item_bytes: usize,
    pub max_payload_bytes: usize,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Error {
    UnknownParameter,
    ReadOnly,
    EntryLimit,
    ItemLimit,
    PayloadLimit,
    AllocationFailed,
    InvalidMessage(codec::Error),
    InvalidId,
    SessionBusy,
    NoActiveSession,
    IdMismatch,
}

fn next_payload(limits: Limits, used: usize, old: usize, new: usize) -> Result<usize, Error> {
    if new > limits.max_item_bytes {
        return Err(Error::ItemLimit);
    }
    let next = used
        .checked_sub(old)
        .and_then(|n| n.checked_add(new))
        .ok_or(Error::PayloadLimit)?;
    if next > limits.max_payload_bytes {
        return Err(Error::PayloadLimit);
    }
    Ok(next)
}

fn owned_string(s: &str) -> Result<String, Error> {
    let mut result = String::new();
    result
        .try_reserve_exact(s.len())
        .map_err(|_| Error::AllocationFailed)?;
    result.push_str(s);
    Ok(result)
}

fn owned_bytes(bytes: &[u8]) -> Result<Vec<u8>, Error> {
    let mut result = Vec::new();
    result
        .try_reserve_exact(bytes.len())
        .map_err(|_| Error::AllocationFailed)?;
    result.extend_from_slice(bytes);
    Ok(result)
}

/// Sparse owned values keyed by the selected model's descriptor index.
/// Values are textual; schema types, instance expansion and persistence are external.
#[derive(Debug)]
pub struct ValueStore {
    limits: Limits,
    values: Vec<(usize, String)>,
    payload_bytes: usize,
}

impl ValueStore {
    pub const fn new(limits: Limits) -> Self {
        Self {
            limits,
            values: Vec::new(),
            payload_bytes: 0,
        }
    }
    pub fn len(&self) -> usize {
        self.values.len()
    }
    pub fn is_empty(&self) -> bool {
        self.values.is_empty()
    }
    pub fn payload_bytes(&self) -> usize {
        self.payload_bytes
    }
    /// Bytes reserved by the value table and strings, excluding inline Self,
    /// allocator metadata, alignment overhead and transient allocations.
    pub fn reserved_capacity_bytes(&self) -> usize {
        self.values.iter().fold(
            self.values
                .capacity()
                .saturating_mul(core::mem::size_of::<(usize, String)>()),
            |sum, (_, value)| sum.saturating_add(value.capacity()),
        )
    }
    fn position(&self, index: usize) -> Result<usize, usize> {
        self.values.binary_search_by_key(&index, |(key, _)| *key)
    }
    pub fn get(&self, index: usize) -> Option<&str> {
        self.position(index)
            .ok()
            .map(|pos| self.values[pos].1.as_str())
    }
    /// Write a parameter on behalf of a controller; rejects read-only descriptors.
    pub fn set(&mut self, index: usize, value: &str) -> Result<(), Error> {
        match model::access(index).ok_or(Error::UnknownParameter)? {
            model::Access::ReadOnly => Err(Error::ReadOnly),
            model::Access::ReadWrite => self.record(index, value),
        }
    }
    /// Record a device-side observation, including read-only telemetry.
    pub fn record(&mut self, index: usize, value: &str) -> Result<(), Error> {
        model::descriptor(index).ok_or(Error::UnknownParameter)?;
        let position = self.position(index);
        let old = position.ok().map_or(0, |p| self.values[p].1.len());
        let next = next_payload(self.limits, self.payload_bytes, old, value.len())?;
        if position.is_err() && self.len() >= self.limits.max_entries {
            return Err(Error::EntryLimit);
        }
        match position {
            Ok(p) => {
                let current = &mut self.values[p].1;
                // Reserve before clearing: a failed growth must preserve the value.
                // If existing capacity suffices, neither reserve nor copying
                // into that capacity needs another allocation.
                if value.len() > current.capacity() {
                    current
                        .try_reserve_exact(value.len() - current.len())
                        .map_err(|_| Error::AllocationFailed)?;
                }
                current.clear();
                current.push_str(value);
            }
            Err(p) => {
                let value = owned_string(value)?;
                self.values
                    .try_reserve_exact(1)
                    .map_err(|_| Error::AllocationFailed)?;
                self.values.insert(p, (index, value));
            }
        }
        self.payload_bytes = next;
        Ok(())
    }
    pub fn remove(&mut self, index: usize) -> Option<String> {
        let p = self.position(index).ok()?;
        let (_, value) = self.values.remove(p);
        self.payload_bytes -= value.len();
        Some(value)
    }
    /// Drops retained values and backing storage, not merely their lengths.
    pub fn clear(&mut self) {
        self.values = Vec::new();
        self.payload_bytes = 0;
    }
}

/// A FIFO of complete, codec-validated SOAP messages owned by the queue.
/// A popped message belongs to the caller and is no longer in the queue budget.
#[derive(Debug)]
pub struct RpcQueue {
    limits: Limits,
    messages: VecDeque<Vec<u8>>,
    payload_bytes: usize,
}

impl RpcQueue {
    pub const fn new(limits: Limits) -> Self {
        Self {
            limits,
            messages: VecDeque::new(),
            payload_bytes: 0,
        }
    }
    pub fn len(&self) -> usize {
        self.messages.len()
    }
    pub fn is_empty(&self) -> bool {
        self.messages.is_empty()
    }
    pub fn payload_bytes(&self) -> usize {
        self.payload_bytes
    }
    pub fn enqueue(&mut self, xml: &[u8]) -> Result<(), Error> {
        let next = next_payload(self.limits, self.payload_bytes, 0, xml.len())?;
        if self.len() >= self.limits.max_entries {
            return Err(Error::EntryLimit);
        }
        codec::parse(xml).map_err(Error::InvalidMessage)?;
        let owned = owned_bytes(xml)?;
        self.messages
            .try_reserve_exact(1)
            .map_err(|_| Error::AllocationFailed)?;
        self.messages.push_back(owned);
        self.payload_bytes = next;
        Ok(())
    }
    pub fn front(&self) -> Option<&[u8]> {
        self.messages.front().map(Vec::as_slice)
    }
    pub fn pop(&mut self) -> Option<Vec<u8>> {
        let message = self.messages.pop_front()?;
        self.payload_bytes -= message.len();
        Some(message)
    }
    pub fn clear(&mut self) {
        self.messages = VecDeque::new();
        self.payload_bytes = 0;
    }
}

/// Tracks one outstanding correlation ID and owns its pending RPC queue.
/// Does not implement the complete CWMP session state machine.
#[derive(Debug)]
pub struct Session {
    active: Option<Vec<u8>>,
    queue: RpcQueue,
}

impl Session {
    pub const fn new(queue_limits: Limits) -> Self {
        Self {
            active: None,
            queue: RpcQueue::new(queue_limits),
        }
    }
    pub fn active_id(&self) -> Option<&[u8]> {
        self.active.as_deref()
    }
    pub fn queue(&self) -> &RpcQueue {
        &self.queue
    }
    pub fn queue_mut(&mut self) -> &mut RpcQueue {
        &mut self.queue
    }
    pub fn begin(&mut self, id: &[u8]) -> Result<(), Error> {
        if self.active.is_some() {
            return Err(Error::SessionBusy);
        }
        if id.is_empty()
            || id.len() > codec::MAX_ID
            || id
                .iter()
                .any(|&b| b < 0x20 && !matches!(b, b'\t' | b'\n' | b'\r'))
        {
            return Err(Error::InvalidId);
        }
        self.active = Some(owned_bytes(id)?);
        Ok(())
    }
    pub fn complete(&mut self, id: &[u8]) -> Result<(), Error> {
        match self.active_id() {
            None => Err(Error::NoActiveSession),
            Some(active) if active != id => Err(Error::IdMismatch),
            Some(_) => {
                self.active = None;
                Ok(())
            }
        }
    }
    pub fn reset(&mut self) {
        self.active = None;
        self.queue.clear();
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn arithmetic_overflow_is_rejected() {
        let limits = Limits {
            max_entries: usize::MAX,
            max_item_bytes: usize::MAX,
            max_payload_bytes: usize::MAX,
        };
        assert_eq!(
            next_payload(limits, usize::MAX, 0, 1),
            Err(Error::PayloadLimit)
        );
        assert_eq!(next_payload(limits, 0, 1, 0), Err(Error::PayloadLimit));
    }
}
