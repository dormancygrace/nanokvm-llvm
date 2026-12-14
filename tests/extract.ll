; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
define i32 @extract(ptr %p, ptr %q, i32 %fallback) {
  %x = load <4 x i32>, ptr %p, align 4
  %d = load <4 x i32>, ptr %q, align 4
  %m = icmp ne <4 x i32> %x, zeroinitializer
  %r = call i32 @llvm.experimental.vector.extract.last.active.v4i32(<4 x i32> %d, <4 x i1> %m, i32 %fallback)
  ret i32 %r
}

; The selected lane can be in any of four physical registers.
define i32 @extract16(ptr %p, ptr %q, i32 %fallback) {
  %x = load <16 x i32>, ptr %p, align 4
  %d = load <16 x i32>, ptr %q, align 4
  %m = icmp eq <16 x i32> %x, zeroinitializer
  %r = call i32 @llvm.experimental.vector.extract.last.active.v16i32(<16 x i32> %d, <16 x i1> %m, i32 %fallback)
  ret i32 %r
}

; A store between the load and the use must prevent sinking.
define i32 @before_store(ptr %p, ptr %q, i32 %fallback) {
  %x = load <4 x i32>, ptr %p, align 4
  store i32 1, ptr %p
  %d = load <4 x i32>, ptr %q, align 4
  %m = icmp ne <4 x i32> %x, zeroinitializer
  %r = call i32 @llvm.experimental.vector.extract.last.active.v4i32(<4 x i32> %d, <4 x i1> %m, i32 %fallback)
  ret i32 %r
}

; An unconstrained 64-bit iteration count can wrap a 32-bit lane index.
; The last chronological match then need not be the maximum per-lane value.
define i32 @wrap(ptr %p, i64 %count) {
entry:
  br label %body
body:
  %i = phi i64 [ 0, %entry ], [ %next, %body ]
  %idx = phi <4 x i32> [ <i32 0, i32 1, i32 2, i32 3>, %entry ], [ %inc, %body ]
  %prev = phi <4 x i32> [ zeroinitializer, %entry ], [ %update, %body ]
  %seen = phi <4 x i1> [ zeroinitializer, %entry ], [ %union, %body ]
  %addr = getelementptr <4 x i32>, ptr %p, i64 %i
  %v = load <4 x i32>, ptr %addr, align 4
  %mask = icmp ne <4 x i32> %v, zeroinitializer
  %update = select <4 x i1> %mask, <4 x i32> %idx, <4 x i32> %prev
  %union = or <4 x i1> %mask, %seen
  %inc = add <4 x i32> %idx, splat (i32 4)
  %next = add i64 %i, 1
  %stop = icmp eq i64 %next, %count
  br i1 %stop, label %exit, label %body
exit:
  %max = call i32 @llvm.vector.reduce.umax.v4i32(<4 x i32> %update)
  %bits = bitcast <4 x i1> %union to i4
  %empty = icmp eq i4 %bits, 0
  %r = select i1 %empty, i32 -1, i32 %max
  ret i32 %r
}
