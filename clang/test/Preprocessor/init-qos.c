// RUN: %clang_cc1 -triple i686-pc-qos -E -dM < /dev/null > %t
// RUN: FileCheck -match-full-lines -check-prefix QOS %s < %t
// RUN: FileCheck -check-prefix NOUNIX %s < %t
// RUN: FileCheck -check-prefix C %s < %t
// RUN: %clang_cc1 -x c++ -triple i686-pc-qos -E -dM < /dev/null \
// RUN:   | FileCheck -match-full-lines -check-prefixes QOS,CXX %s
// RUN: %clang_cc1 -triple i386-unknown-qos -E -dM < /dev/null \
// RUN:   | FileCheck -match-full-lines -check-prefix QOS %s

// QOS-DAG: #define __QOS__ 1
// QOS-DAG: #define __ELF__ 1
// QOS-DAG: #define __i386__ 1
// QOS-DAG: #define __SIZEOF_POINTER__ 4
// QOS-DAG: #define __SIZEOF_LONG_DOUBLE__ 12

// NOUNIX-NOT: #define {{_*}}linux
// NOUNIX-NOT: #define __gnu_linux__
// NOUNIX-NOT: #define {{_*}}unix

// C-NOT: #define _GNU_SOURCE
// CXX-DAG: #define _GNU_SOURCE 1
