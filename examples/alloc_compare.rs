//! Synthetic fixed-capacity vs heap-backed runtime storage comparison.
use libtrmodern::runtime::{Limits, ValueStore};
use std::{hint::black_box, time::Instant};

const CAPACITY: usize = 64;
const ITEM: usize = 128;
const ITER: usize = 100_000;
const REPEATS: usize = 7;

#[derive(Clone, Copy)]
struct Entry {
    index: usize,
    len: usize,
    data: [u8; ITEM],
}
struct FixedStore {
    entries: [Entry; CAPACITY],
    len: usize,
}
impl FixedStore {
    fn new() -> Self {
        Self {
            entries: [Entry {
                index: 0,
                len: 0,
                data: [0; ITEM],
            }; CAPACITY],
            len: 0,
        }
    }
    fn record(&mut self, index: usize, data: &str) {
        assert!(index < libtrmodern::model::PARAM_COUNT && data.len() <= ITEM);
        let pos = match self.entries[..self.len].binary_search_by_key(&index, |e| e.index) {
            Ok(pos) => pos,
            Err(pos) => {
                assert!(self.len < CAPACITY);
                self.entries.copy_within(pos..self.len, pos + 1);
                self.len += 1;
                self.entries[pos].index = index;
                pos
            }
        };
        self.entries[pos].len = data.len();
        self.entries[pos].data[..data.len()].copy_from_slice(data.as_bytes());
    }
    fn get(&self, index: usize) -> &[u8] {
        let p = self.entries[..self.len]
            .binary_search_by_key(&index, |e| e.index)
            .unwrap();
        &self.entries[p].data[..self.entries[p].len]
    }
}
fn measure(mut f: impl FnMut(usize)) -> f64 {
    for i in 0..1000 {
        f(i);
    }
    let start = Instant::now();
    for i in 0..ITER {
        f(i);
    }
    start.elapsed().as_secs_f64() * 1e9 / ITER as f64
}
fn median(mut samples: [f64; REPEATS]) -> f64 {
    samples.sort_by(f64::total_cmp);
    samples[REPEATS / 2]
}
fn main() {
    println!("entries,value_bytes,fixed_bytes,alloc_bytes,fixed_ns,alloc_ns");
    for length in [16, 128] {
        let a = "a".repeat(length);
        let b = "b".repeat(length);
        for n in [0, 1, 8, 16, 32, 64] {
            let mut fixed = FixedStore::new();
            let mut dynamic = ValueStore::new(Limits {
                max_entries: CAPACITY,
                max_item_bytes: ITEM,
                max_payload_bytes: CAPACITY * ITEM,
            });
            for i in 0..n {
                fixed.record(i, &a);
                dynamic.record(i, &a).unwrap();
            }
            let fixed_bytes = size_of_val(&fixed);
            let dynamic_bytes = size_of_val(&dynamic) + dynamic.reserved_capacity_bytes();
            if n == 0 {
                println!("{n},{length},{fixed_bytes},{dynamic_bytes},,");
                continue;
            }
            let mut ft = [0.0; REPEATS];
            let mut at = [0.0; REPEATS];
            let mut f = || {
                measure(|i| {
                    let key = black_box(i % n);
                    let value = black_box(if i % 2 == 0 { a.as_str() } else { b.as_str() });
                    fixed.record(key, value);
                    assert_eq!(black_box(fixed.get(key)).first(), value.as_bytes().first());
                })
            };
            let mut d = || {
                measure(|i| {
                    let key = black_box(i % n);
                    let value = black_box(if i % 2 == 0 { a.as_str() } else { b.as_str() });
                    dynamic.record(key, value).unwrap();
                    assert_eq!(
                        black_box(dynamic.get(key).unwrap()).as_bytes().first(),
                        value.as_bytes().first()
                    );
                })
            };
            for rep in 0..REPEATS {
                if rep % 2 == 0 {
                    ft[rep] = f();
                    at[rep] = d();
                } else {
                    at[rep] = d();
                    ft[rep] = f();
                }
            }
            for i in 0..n {
                assert_eq!(fixed.get(i), dynamic.get(i).unwrap().as_bytes());
            }
            println!(
                "{n},{length},{fixed_bytes},{dynamic_bytes},{:.2},{:.2}",
                median(ft),
                median(at)
            );
        }
    }
}
