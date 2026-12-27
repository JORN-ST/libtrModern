#![cfg(feature = "alloc")]
use libtrmodern::{
    codec, model,
    runtime::{Error, Limits, RpcQueue, Session, ValueStore},
};

fn limits(entries: usize, item: usize, total: usize) -> Limits {
    Limits {
        max_entries: entries,
        max_item_bytes: item,
        max_payload_bytes: total,
    }
}
fn xml(id: &[u8]) -> Vec<u8> {
    let mut buffer = [0; 1024];
    let len = codec::write_inform_response(&mut buffer, Some(id)).unwrap();
    buffer[..len].to_vec()
}

#[test]
fn sparse_sorted_store_and_ownership() {
    let mut s = ValueStore::new(limits(3, 10, 20));
    assert!(s.is_empty());
    let mut input = String::from("first");
    s.record(2, &input).unwrap();
    input.clear();
    s.record(0, "zero").unwrap();
    s.record(1, "one").unwrap();
    assert_eq!(s.get(2), Some("first"));
    assert_eq!(s.get(0), Some("zero"));
    assert_eq!(s.get(1), Some("one"));
    assert_eq!(s.payload_bytes(), 12);
    s.record(2, "x").unwrap();
    assert_eq!(s.payload_bytes(), 8);
    assert_eq!(s.remove(1).as_deref(), Some("one"));
    assert_eq!(s.remove(1), None);
    assert_eq!(s.payload_bytes(), 5);
    s.record(3, "new").unwrap();
    s.clear();
    assert!(s.is_empty());
    assert_eq!(s.payload_bytes(), 0);
}

#[test]
fn value_limits_preserve_previous_state() {
    let mut s = ValueStore::new(limits(2, 5, 6));
    s.record(0, "1234").unwrap();
    s.record(1, "ab").unwrap();
    assert_eq!(s.record(0, "12345"), Err(Error::PayloadLimit));
    assert_eq!(s.record(0, "123456"), Err(Error::ItemLimit));
    assert_eq!(s.record(2, ""), Err(Error::EntryLimit));
    assert_eq!(
        s.record(model::PARAM_COUNT, ""),
        Err(Error::UnknownParameter)
    );
    assert_eq!(s.get(0), Some("1234"));
    assert_eq!(s.get(1), Some("ab"));
    assert_eq!(s.payload_bytes(), 6);
    s.record(0, "é").unwrap(); // UTF-8 bytes, not characters
    assert_eq!(s.payload_bytes(), 4);
    s.record(1, "1234").unwrap();
    assert_eq!(s.payload_bytes(), 6);
}

#[test]
fn access_control_and_telemetry() {
    let ro = (0..model::PARAM_COUNT)
        .find(|&i| model::access(i) == Some(model::Access::ReadOnly))
        .unwrap();
    let mut s = ValueStore::new(limits(5, 20, 40));
    assert_eq!(s.set(ro, "remote"), Err(Error::ReadOnly));
    s.record(ro, "local").unwrap();
    assert_eq!(s.get(ro), Some("local"));
    // Some generated profiles may contain only read-only items.
    if let Some(rw) =
        (0..model::PARAM_COUNT).find(|&i| model::access(i) == Some(model::Access::ReadWrite))
    {
        s.set(rw, "remote").unwrap();
        assert_eq!(s.get(rw), Some("remote"));
    }
    assert_eq!(s.set(usize::MAX, "bad"), Err(Error::UnknownParameter));
}

#[test]
fn zero_limits_and_empty_values() {
    let mut s = ValueStore::new(limits(0, 0, 0));
    assert_eq!(s.record(0, ""), Err(Error::EntryLimit));
    let mut s = ValueStore::new(limits(1, 0, 0));
    s.record(0, "").unwrap();
    assert_eq!(s.get(0), Some(""));
    assert_eq!(s.record(0, "x"), Err(Error::ItemLimit));
    assert_eq!(s.payload_bytes(), 0);
}

#[test]
fn rpc_fifo_owned_and_budget_reclaimed() {
    let mut a = xml(b"first");
    let b = xml(b"next");
    let mut queue = RpcQueue::new(limits(2, 1024, a.len() + b.len()));
    queue.enqueue(&a).unwrap();
    a.fill(0);
    queue.enqueue(&b).unwrap();
    assert_eq!(queue.len(), 2);
    assert_eq!(queue.enqueue(&[]), Err(Error::EntryLimit));
    assert_eq!(codec::parse(queue.front().unwrap()).unwrap().id(), b"first");
    let popped = queue.pop().unwrap();
    assert_eq!(codec::parse(&popped).unwrap().id(), b"first");
    assert_eq!(queue.payload_bytes(), b.len());
    assert_eq!(queue.pop().unwrap(), b);
    assert!(queue.pop().is_none());
    assert_eq!(queue.payload_bytes(), 0);
}

#[test]
fn rpc_error_paths_do_not_mutate() {
    let a = xml(b"1");
    let mut q = RpcQueue::new(limits(3, a.len(), 2 * a.len() - 1));
    q.enqueue(&a).unwrap();
    assert_eq!(q.enqueue(&a), Err(Error::PayloadLimit));
    assert_eq!(q.enqueue(&vec![0; a.len() + 1]), Err(Error::ItemLimit));
    assert!(matches!(q.enqueue(b"bad"), Err(Error::InvalidMessage(_))));
    assert_eq!(q.len(), 1);
    assert_eq!(q.payload_bytes(), a.len());
    assert_eq!(q.front(), Some(a.as_slice()));
    q.clear();
    assert!(q.is_empty());
    assert_eq!(q.payload_bytes(), 0);
}

#[test]
fn session_correlation_and_reset() {
    let mut session = Session::new(limits(2, 1024, 2048));
    assert_eq!(session.complete(b"42"), Err(Error::NoActiveSession));
    assert_eq!(session.begin(b""), Err(Error::InvalidId));
    assert_eq!(
        session.begin(&[b'a'; codec::MAX_ID + 1]),
        Err(Error::InvalidId)
    );
    assert_eq!(session.begin(b"x\0"), Err(Error::InvalidId));
    let mut id = b"42".to_vec();
    session.begin(&id).unwrap();
    id.fill(b'0');
    assert_eq!(session.begin(b"second"), Err(Error::SessionBusy));
    assert_eq!(session.complete(b"00"), Err(Error::IdMismatch));
    assert_eq!(session.active_id(), Some(b"42".as_slice()));
    session.complete(b"42").unwrap();
    assert_eq!(session.active_id(), None);
    session.begin(&[b'a'; codec::MAX_ID]).unwrap();
    session.queue_mut().enqueue(&xml(b"1")).unwrap();
    session.reset();
    assert!(session.queue().is_empty());
    assert_eq!(session.active_id(), None);
}

#[test]
fn repeated_fill_update_drain() {
    let mut s = ValueStore::new(limits(16, 16, 256));
    for _ in 0..1000 {
        for i in (0..16).rev() {
            s.record(i, "12345678").unwrap();
        }
        for i in 0..16 {
            s.record(i, "changed").unwrap();
        }
        assert_eq!(s.payload_bytes(), 16 * 7);
        for i in 0..16 {
            assert_eq!(s.remove(i).as_deref(), Some("changed"));
        }
        assert!(s.is_empty());
        assert_eq!(s.payload_bytes(), 0);
    }
}
