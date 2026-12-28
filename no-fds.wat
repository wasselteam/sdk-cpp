;; The guest world has no file descriptors. libc++ links stdio even when
;; the application uses no files. Report WASI errno BADF for every fd.
(module
  (func (export "fd_close") (param i32) (result i32) i32.const 8)
  (func (export "fd_seek") (param i32 i64 i32 i32) (result i32) i32.const 8)
  (func (export "fd_write") (param i32 i32 i32 i32) (result i32) i32.const 8))
