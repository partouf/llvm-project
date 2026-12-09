; RUN: llc < %s -mtriple=i686-pc-qos | FileCheck %s
; RUN: llc < %s -mtriple=i386-unknown-qos | FileCheck %s
; RUN: llc < %s -mtriple=i686-pc-linux-gnu | FileCheck %s --check-prefix=LINUX

; QOS has no TLS runtime: thread-locals are emulated.
@x = thread_local global i32 0

define i32 @get_x() nounwind {
; CHECK-LABEL: get_x:
; CHECK:       __emutls_v.x
; CHECK:       calll __emutls_get_address
; CHECK-NOT:   %gs:
; LINUX-LABEL: get_x:
; LINUX:       %gs:
entry:
  %v = load i32, ptr @x
  ret i32 %v
}

; The stack is 4-byte aligned (GCC's -mpreferred-stack-boundary=2): a call
; with one argument needs no padding, where Linux keeps 16 bytes.
declare void @f(i32)

define void @call_f() nounwind {
; CHECK-LABEL: call_f:
; CHECK:       # %bb.0:
; CHECK-NEXT:    pushl $42
; CHECK-NEXT:    calll f
; CHECK-NEXT:    addl $4, %esp
; CHECK-NEXT:    retl
; LINUX-LABEL: call_f:
; LINUX:       subl $12, %esp
entry:
  call void @f(i32 42)
  ret void
}
