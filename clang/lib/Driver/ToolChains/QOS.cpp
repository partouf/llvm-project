//===--- QOS.cpp - QOS ToolChain Implementation -----------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "QOS.h"
#include "clang/Driver/CommonArgs.h"
#include "clang/Driver/Compilation.h"
#include "clang/Driver/Driver.h"
#include "clang/Options/Options.h"
#include "llvm/Option/ArgList.h"
#include "llvm/Support/VirtualFileSystem.h"

using namespace clang::driver;
using namespace clang::driver::toolchains;
using namespace clang;
using namespace llvm::opt;

void tools::qos::Linker::ConstructJob(Compilation &C, const JobAction &JA,
                                      const InputInfo &Output,
                                      const InputInfoList &Inputs,
                                      const ArgList &Args,
                                      const char *LinkingOutput) const {
  const ToolChain &TC = getToolChain();
  const Driver &D = TC.getDriver();
  const bool IsShared = Args.hasArg(options::OPT_shared);
  const bool IsRelocatable = Args.hasArg(options::OPT_r);
  const bool IsExecutable = !IsShared && !IsRelocatable;
  ArgStringList CmdArgs;

  if (!D.SysRoot.empty())
    CmdArgs.push_back(Args.MakeArgString("--sysroot=" + D.SysRoot));

  CmdArgs.push_back("-m");
  CmdArgs.push_back("elf_i386");

  if (IsRelocatable) {
    CmdArgs.push_back("-r");
  } else {
    CmdArgs.push_back("--build-id=none");
    CmdArgs.push_back("--hash-style=sysv");
    CmdArgs.push_back("-z");
    CmdArgs.push_back("now");
    CmdArgs.push_back("--eh-frame-hdr");
  }

  if (IsShared) {
    CmdArgs.push_back("-shared");
    CmdArgs.push_back("-z");
    CmdArgs.push_back("relro");
    CmdArgs.push_back("-z");
    CmdArgs.push_back("separate-code");
    CmdArgs.push_back("-z");
    CmdArgs.push_back("noexecstack");
  } else if (IsExecutable) {
    // Programs are loaded by the kernel at a fixed address: no PIE, no
    // dynamic linker. The start code (_start) is in the C library.
    if (Args.hasArg(options::OPT_static))
      CmdArgs.push_back("-static");
    if (Args.hasArg(options::OPT_rdynamic))
      CmdArgs.push_back("-export-dynamic");
    // The programs' linker script: -T on the command line, else user.ld
    // from the sysroot's library directory (or a -B directory), if any.
    if (!Args.hasArg(options::OPT_T)) {
      std::string Script = TC.GetFilePath("user.ld");
      if (Script != "user.ld") {
        CmdArgs.push_back("-T");
        CmdArgs.push_back(Args.MakeArgString(Script));
      }
    }
    CmdArgs.push_back("--gc-sections");
    CmdArgs.push_back("--no-dynamic-linker");
    CmdArgs.push_back("-u");
    CmdArgs.push_back("_start");
  }

  assert((Output.isFilename() || Output.isNothing()) && "Invalid output.");
  if (Output.isFilename()) {
    CmdArgs.push_back("-o");
    CmdArgs.push_back(Output.getFilename());
  }

  Args.addAllArgs(CmdArgs, {options::OPT_L, options::OPT_u});
  TC.AddFilePathLibArgs(Args, CmdArgs);

  if (auto LTO = TC.getLTOMode(Args); LTO != LTOK_None)
    addLTOOptions(TC, Args, CmdArgs, Output, Inputs, LTO == LTOK_Thin);

  Args.addAllArgs(CmdArgs, {options::OPT_T_Group, options::OPT_s,
                            options::OPT_t});

  addLinkerCompressDebugSectionsOption(TC, Args, CmdArgs);

  if (!IsRelocatable)
    CmdArgs.push_back("--as-needed");

  AddLinkerInputs(TC, Inputs, Args, CmdArgs, JA);

  // The default libraries: the C library (a linker script that also names
  // QOS's runtime, start code included) for programs, then the compiler
  // runtime. No C++ library: QOS programs have none unless they name one
  // (-lstdc++), the runtime provides operator new and friends.
  if (!Args.hasArg(options::OPT_nostdlib, options::OPT_nodefaultlibs,
                   options::OPT_r)) {
    if (IsExecutable && !Args.hasArg(options::OPT_nolibc))
      CmdArgs.push_back("-lc");
    switch (TC.GetRuntimeLibType(Args)) {
    case ToolChain::RLT_CompilerRT:
      CmdArgs.push_back(TC.getCompilerRTArgString(Args, "builtins"));
      break;
    case ToolChain::RLT_Libgcc:
      CmdArgs.push_back("-lgcc");
      break;
    default:
      break;
    }
  }
  // Silence warnings when linking C code with a C++ '-stdlib' argument.
  Args.ClaimAllArgs(options::OPT_stdlib_EQ);

  const char *Exec = Args.MakeArgString(TC.GetLinkerPath());
  C.addCommand(std::make_unique<Command>(JA, *this,
                                         ResponseFileSupport::AtFileCurCP(),
                                         Exec, CmdArgs, Inputs, Output));
}

QOS::QOS(const Driver &D, const llvm::Triple &Triple, const ArgList &Args)
    : Generic_ELF(D, Triple, Args) {
  getFilePaths().push_back(concat(getDriver().SysRoot, "/usr/lib"));
}

Tool *QOS::buildLinker() const { return new tools::qos::Linker(*this); }

void QOS::AddClangSystemIncludeArgs(const ArgList &DriverArgs,
                                    ArgStringList &CC1Args) const {
  const Driver &D = getDriver();

  if (DriverArgs.hasArg(options::OPT_nostdinc))
    return;

  if (!DriverArgs.hasArg(options::OPT_nobuiltininc))
    addSystemInclude(DriverArgs, CC1Args, concat(D.ResourceDir, "/include"));

  if (DriverArgs.hasArg(options::OPT_nostdlibinc))
    return;

  addSystemInclude(DriverArgs, CC1Args, concat(D.SysRoot, "/usr/include"));
}
