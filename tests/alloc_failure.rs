//! Test-only allocator fault injection; production library forbids unsafe code.
#![cfg(feature = "alloc")]
use libtrmodern::{
    codec,
    runtime::{Error, Limits, RpcQueue, Session, ValueStore},
};
use std::{
    alloc::{GlobalAlloc, Layout, System},
    cell::Cell,
};
thread_local! { static FAIL_AFTER: Cell<Option<usize>> = const { Cell::new(None) }; }
struct FaultInjector;
fn should_fail() -> bool {
    FAIL_AFTER
        .try_with(|cell| match cell.get() {
            Some(0) => {
                cell.set(None);
                true
            }
            Some(n) => {
                cell.set(Some(n - 1));
                false
            }
            None => false,
        })
        .unwrap_or(false)
}
// SAFETY: successful operations delegate to System with the original layout;
// injected allocation failures return null and never transfer ownership.
unsafe impl GlobalAlloc for FaultInjector {
    unsafe fn alloc(&self, layout: Layout) -> *mut u8 {
        if should_fail() {
            core::ptr::null_mut()
        } else {
            unsafe { System.alloc(layout) }
        }
    }
    unsafe fn dealloc(&self, ptr: *mut u8, layout: Layout) {
        unsafe { System.dealloc(ptr, layout) }
    }
    unsafe fn realloc(&self, ptr: *mut u8, layout: Layout, size: usize) -> *mut u8 {
        if should_fail() {
            core::ptr::null_mut()
        } else {
            unsafe { System.realloc(ptr, layout, size) }
        }
    }
}
#[global_allocator]
static ALLOC: FaultInjector = FaultInjector;

fn fail_at<T>(after: usize, f: impl FnOnce() -> T) -> T {
    FAIL_AFTER.with(|cell| cell.set(Some(after)));
    let result = f();
    let remaining = FAIL_AFTER.with(|cell| cell.replace(None));
    assert_eq!(remaining, None, "expected allocation site not reached");
    result
}
fn limits() -> Limits {
    Limits {
        max_entries: 4,
        max_item_bytes: 1024,
        max_payload_bytes: 2048,
    }
}

#[test]
fn store_allocation_failure_is_transactional() {
    for site in [0, 1] {
        let mut store = ValueStore::new(limits());
        assert_eq!(
            fail_at(site, || store.record(0, "value")),
            Err(Error::AllocationFailed)
        );
        assert!(store.is_empty());
        assert_eq!(store.payload_bytes(), 0);
        store.record(0, "value").unwrap();
        assert_eq!(
            fail_at(0, || store.record(0, "replacement")),
            Err(Error::AllocationFailed)
        );
        assert_eq!(store.get(0), Some("value"));
        assert_eq!(store.payload_bytes(), 5);
    }
}

#[test]
fn queue_and_session_allocation_failure_is_transactional() {
    let mut buf = [0; 1024];
    let len = codec::write_inform_response(&mut buf, Some(b"abc")).unwrap();
    for site in [0, 1] {
        let mut q = RpcQueue::new(limits());
        assert_eq!(
            fail_at(site, || q.enqueue(&buf[..len])),
            Err(Error::AllocationFailed)
        );
        assert!(q.is_empty());
        assert_eq!(q.payload_bytes(), 0);
        q.enqueue(&buf[..len]).unwrap();
        assert_eq!(q.len(), 1);
    }
    let mut session = Session::new(limits());
    assert_eq!(
        fail_at(0, || session.begin(b"id")),
        Err(Error::AllocationFailed)
    );
    assert_eq!(session.active_id(), None);
    session.begin(b"id").unwrap();
}
