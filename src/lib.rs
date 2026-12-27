//! Native Rust libtrModern: compact TR-181 model and bounded CWMP codec.
//! Runtime is no_std, allocation-free, and has no external or native dependencies.
#![no_std]
#![forbid(unsafe_code)]

pub mod codec;
pub mod model;

pub const VERSION: &str = env!("CARGO_PKG_VERSION");
pub const CODEC_VERSION: u32 = 1;
pub const MODEL_VERSION: &str = "Device:2.14";
