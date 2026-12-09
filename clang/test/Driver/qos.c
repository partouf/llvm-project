// UNSUPPORTED: system-windows

/// Compile defaults: i686, static relocation model, no unwind tables, and the
/// sysroot's headers.
// RUN: %clang -### -c %s --target=i686-pc-qos --sysroot=%S/Inputs/qos_tree \
// RUN:   -resource-dir=%S/Inputs/resource_dir 2>&1 \
// RUN:   | FileCheck %s --check-prefix=CC1
// RUN: %clang -### -c %s --target=i386-unknown-qos --sysroot=%S/Inputs/qos_tree \
// RUN:   -resource-dir=%S/Inputs/resource_dir 2>&1 \
// RUN:   | FileCheck %s --check-prefix=CC1
// CC1:      "-cc1" "-triple" "i{{[36]}}86-{{pc|unknown}}-qos"
// CC1-SAME: "-mrelocation-model" "static"
// CC1-NOT:  "-pic-level"
// CC1-NOT:  "-funwind-tables
// CC1-NOT:  "-stack-protector"
// CC1-SAME: "-target-cpu" "i686"
// CC1-SAME: "-resource-dir" "[[RESOURCE:[^"]+]]"
// CC1-SAME: "-isysroot" "[[SYSROOT:[^"]+]]"
// CC1-SAME: "-internal-isystem" "[[RESOURCE]]/include"
// CC1-SAME: "-internal-isystem" "[[SYSROOT]]/usr/include"
// CC1-SAME: "-femulated-tls"

/// -nostdinc and -nostdlibinc.
// RUN: %clang -### -fsyntax-only %s --target=i686-pc-qos \
// RUN:   --sysroot=%S/Inputs/qos_tree -nostdinc 2>&1 \
// RUN:   | FileCheck %s --check-prefix=NOSTDINC
// NOSTDINC: "-nostdsysteminc" "-nobuiltininc"
// NOSTDINC-NOT: "-internal-isystem"
// RUN: %clang -### -fsyntax-only %s --target=i686-pc-qos \
// RUN:   --sysroot=%S/Inputs/qos_tree -resource-dir=%S/Inputs/resource_dir \
// RUN:   -nostdlibinc 2>&1 | FileCheck %s --check-prefix=NOSTDLIBINC
// NOSTDLIBINC:     "-internal-isystem" "{{[^"]+}}resource_dir{{/|\\\\}}include"
// NOSTDLIBINC-NOT: "-internal-isystem" "{{[^"]+}}/usr/include"

/// The link of a program: ld.lld, no crt files, the sysroot's user.ld, -lc
/// and libgcc.
// RUN: %clang -### %s --target=i686-pc-qos --sysroot=%S/Inputs/qos_tree \
// RUN:   -fuse-ld=lld 2>&1 | FileCheck %s --check-prefix=LINK
// LINK:      "{{[^"]*}}ld.lld{{(\.exe)?}}" "--sysroot=[[SYSROOT:[^"]+]]"
// LINK-SAME: "-m" "elf_i386" "--build-id=none" "--hash-style=sysv"
// LINK-SAME: "-z" "now" "--eh-frame-hdr"
// LINK-SAME: "-T" "[[SYSROOT]]/usr/lib/user.ld"
// LINK-SAME: "--gc-sections" "--no-dynamic-linker" "-u" "_start"
// LINK-SAME: "-o" "a.out" "-L[[SYSROOT]]/usr/lib" "--as-needed"
// LINK-SAME: "{{[^"]+}}.o" "-lc" "-lgcc"
// LINK-NOT:  crt
// LINK-NOT:  "-pie"
// LINK-NOT:  "-dynamic-linker"
// LINK-NOT:  "-lstdc++"

/// A -T given on the command line replaces user.ld.
// RUN: %clang -### %s --target=i686-pc-qos --sysroot=%S/Inputs/qos_tree \
// RUN:   -T my.ld 2>&1 | FileCheck %s --check-prefix=SCRIPT
// SCRIPT-NOT: user.ld
// SCRIPT:     "-T" "my.ld"
// SCRIPT-NOT: user.ld

/// No user.ld in the sysroot: no -T.
// RUN: %clang -### %s --target=i686-pc-qos --sysroot=%S/Inputs/basic_linux_tree \
// RUN:   2>&1 | FileCheck %s --check-prefix=NOSCRIPT
// NOSCRIPT-NOT: "-T"

/// C++ programs get no C++ library by default.
// RUN: %clangxx -### %s --target=i686-pc-qos --sysroot=%S/Inputs/qos_tree \
// RUN:   2>&1 | FileCheck %s --check-prefix=CXX
// CXX:     "{{[^"]+}}.o" "-lc" "-lgcc"
// CXX-NOT: "-lstdc++"
// CXX-NOT: "-lc++"

/// Shared libraries: no -lc, no linker script, no _start.
// RUN: %clang -### %s --target=i686-pc-qos --sysroot=%S/Inputs/qos_tree \
// RUN:   -shared 2>&1 | FileCheck %s --check-prefix=SHARED
// SHARED:      "-m" "elf_i386" "--build-id=none" "--hash-style=sysv"
// SHARED-SAME: "-z" "now" "--eh-frame-hdr" "-shared" "-z" "relro"
// SHARED-SAME: "-z" "separate-code" "-z" "noexecstack"
// SHARED-NOT:  "-T"
// SHARED-NOT:  "_start"
// SHARED-NOT:  "-lc"
// SHARED-SAME: "-lgcc"

/// -nostdlib, -nodefaultlibs and -nolibc.
// RUN: %clang -### %s --target=i686-pc-qos --sysroot=%S/Inputs/qos_tree \
// RUN:   -nostdlib 2>&1 | FileCheck %s --check-prefix=NOSTDLIB
// RUN: %clang -### %s --target=i686-pc-qos --sysroot=%S/Inputs/qos_tree \
// RUN:   -nodefaultlibs 2>&1 | FileCheck %s --check-prefix=NOSTDLIB
// NOSTDLIB-NOT: "-lc"
// NOSTDLIB-NOT: "-lgcc"
// RUN: %clang -### %s --target=i686-pc-qos --sysroot=%S/Inputs/qos_tree \
// RUN:   -nolibc 2>&1 | FileCheck %s --check-prefix=NOLIBC
// NOLIBC-NOT: "-lc"
// NOLIBC:     "-lgcc"

/// compiler-rt builtins in place of libgcc.
// RUN: %clang -### %s --target=i686-pc-qos --sysroot=%S/Inputs/qos_tree \
// RUN:   -rtlib=compiler-rt -resource-dir=%S/Inputs/resource_dir 2>&1 \
// RUN:   | FileCheck %s --check-prefix=CRT
// CRT:     "-lc" "{{[^"]*}}libclang_rt.builtins{{[^"]*}}.a"
// CRT-NOT: "-lgcc"

/// Relocatable links.
// RUN: %clang -### %s --target=i686-pc-qos --sysroot=%S/Inputs/qos_tree \
// RUN:   -r 2>&1 | FileCheck %s --check-prefix=RELOC
// RELOC:     "-m" "elf_i386" "-r"
// RELOC-NOT: "-T"
// RELOC-NOT: "--gc-sections"
// RELOC-NOT: "-lc"
