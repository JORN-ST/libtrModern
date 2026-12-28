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

fn assert_no_allocation<T>(f: impl FnOnce() -> T) -> T {
    FAIL_AFTER.with(|cell| cell.set(Some(0)));
    let result = f();
    let remaining = FAIL_AFTER.with(|cell| cell.replace(None));
    assert_eq!(remaining, Some(0), "unexpected allocation attempt");
    result
}

#[test]
fn existing_value_reuses_capacity_without_allocation() {
    let mut store = ValueStore::new(limits());
    store.record(0, "abcdefgh").unwrap();
    let reserved = store.reserved_capacity_bytes();
    for value in ["12345678", "é", "", "abcdefgh"] {
        assert_eq!(assert_no_allocation(|| store.record(0, value)), Ok(()));
        assert_eq!(store.get(0), Some(value));
        assert_eq!(store.payload_bytes(), value.len());
        assert_eq!(store.reserved_capacity_bytes(), reserved);
    }
    // Force a growth well beyond the small initial capacity.
    let larger = "x".repeat(1024);
    assert_eq!(
        fail_at(0, || store.record(0, &larger)),
        Err(Error::AllocationFailed)
    );
    assert_eq!(store.get(0), Some("abcdefgh"));
    assert_eq!(store.payload_bytes(), 8);
    assert_eq!(store.reserved_capacity_bytes(), reserved);
    store.record(0, &larger).unwrap();
    let grown = store.reserved_capacity_bytes();
    assert!(grown >= reserved + 1016);
    assert_eq!(assert_no_allocation(|| store.record(0, "small")), Ok(()));
    assert_eq!(store.payload_bytes(), 5);
    assert_eq!(store.reserved_capacity_bytes(), grown);
    assert_eq!(store.remove(0).as_deref(), Some("small"));
    assert_eq!(store.payload_bytes(), 0);
    store.clear();
    assert_eq!(store.reserved_capacity_bytes(), 0);
}

#[test]
fn rejected_over_budget_update_does_not_change_reservation() {
    let mut store = ValueStore::new(Limits {
        max_entries: 2,
        max_item_bytes: 10,
        max_payload_bytes: 10,
    });
    store.record(0, "123456").unwrap();
    store.record(1, "1234").unwrap();
    let reserved = store.reserved_capacity_bytes();
    assert_eq!(
        assert_no_allocation(|| store.record(1, "12345")),
        Err(Error::PayloadLimit)
    );
    assert_eq!(
        assert_no_allocation(|| store.record(1, "12345678901")),
        Err(Error::ItemLimit)
    );
    assert_eq!(store.get(1), Some("1234"));
    assert_eq!(store.payload_bytes(), 10);
    assert_eq!(store.reserved_capacity_bytes(), reserved);
}
