// Created on: 2025-11-23
// Created by: Andrey Betenev
// Public domain

#include <Standard_Assert.hxx>

// Define a macro to cause break break, depending on current system
#if (defined(_WIN32) || defined(__WIN32__))

#include <windows.h>
#include <debugapi.h>

#if defined(_MSC_VER) || defined(__MINGW64__)
  // VS-specific intrinsic
  #define Standard_ASSERT_DBGBREAK_() __debugbreak()
#else
  // WinAPI function
  #define Standard_ASSERT_DBGBREAK_() DebugBreak()
#endif

#elif defined(__EMSCRIPTEN__)
  #include <emscripten.h>
  #define Standard_ASSERT_DBGBREAK_() emscripten_debugger()
#else
  // POSIX systems
  #include <signal.h>
  #define Standard_ASSERT_DBGBREAK_() raise(SIGTRAP)
#endif

//#if defined(_MSC_VER) && defined(_DEBUG)
//#include <crtdbg.h>
//#endif

namespace {

  enum OcctAssertMode {
    OcctAssert_Abort,  //!< "abort" - print message to cerr and call abort(1)
    OcctAssert_Break,  //!< "break" - print message to cerr and raise debugger break
    OcctAssert_Debug,  //!< "debug" - (default) print message to cerr and raise debugger break,
    OcctAssert_Report, //!< "report" - only print report message to cerr and continue
    OcctAssert_Quiet   //!< "quiet" - do nothing, do not even print the report message
  };

  static OcctAssertMode GetAssertMode()
  {
    if (const char* var = ::getenv("CSF_ASSERT_MODE"))
    {
      if (strcasecmp(var, "abort") == 0)
        return OcctAssert_Abort;
      if (strcasecmp(var, "break") == 0)
        return OcctAssert_Break;
      if (strcasecmp(var, "debug") == 0)
        return OcctAssert_Debug;
      if (strcasecmp(var, "report") == 0)
        return OcctAssert_Report;
      if (strcasecmp(var, "quiet") == 0)
        return OcctAssert_Quiet;

      std::cerr << "Error: Environment variable CSF_ASSERT_MODE has value \"" << var <<
                   "which is not supported, should be one of \"abort\", \"break\", \"debug\", "
                   "\"report\", or \"quiet\". See Standard_Assert.hxx for details.";
    }
    return OcctAssert_Debug;
  }

  // On platforms other than Windows, define function IsDebuggerPresent()
#ifndef _WIN32

#ifdef __EMSCRIPTEN__

  // Assume that debugger is always present in WinASM
  bool IsDebuggerPresent()
  {
    return true;
  }

#else // Linux

  // the way to detect presence of debugger on Linux is suggested in
  // https://stackoverflow.com/questions/3596781/how-to-detect-if-the-current-process-is-being-run-by-gdb
  bool IsDebuggerPresent()
  {
    const int fd = open("/proc/self/status", O_RDONLY);
    if (fd < 0)
    {
      return true; // something is wrong, assume debugger is present
    }

    char buf[4096];
    const ssize_t numRead = read(fd, buf, sizeof(buf) - 1);
    buf[numRead] = '\0';

    close(fd);

    constexpr char tracerPidString[] = "TracerPid:";
    const auto tracerPidPtr = strstr(buf, tracerPidString);
    if (!tracerPidPtr)
      return;

    bool isTraced = false;
    for (const char* cPtr = tracerPidPtr + sizeof(tracerPidString) - 1; !isTraced && cPtr <= buf + numRead; ++cPtr)
    {
      isTraced = (!isspace(*characterPtr) && *characterPtr != '0');
    }
    return isTraced;
  }

#endif /* Linux */
#endif /* !Windows */
}

void Standard_ASSERT_HANDLER(const char* theFile, int theLine, const char* theExpr, const char* theDesc)
{
  static const OcctAssertMode aMode = GetAssertMode();

  if (aMode == OcctAssert_Quiet)
  {
    return;
  }

  // print error message
  std::cerr << "ERROR: assertion failed, statement '" << theExpr << "' is not TRUE!"
    << "\nFile: '" << theFile << "'"
    << "\nLine: " << theLine << "\n";
  if (theDesc != NULL && *theDesc != '\0')
    std::cerr << "Description: " << theDesc << "\n";
  std::cerr << std::flush;
  if (aMode == OcctAssert_Report)
  {
    return;
  }
  if (aMode == OcctAssert_Abort)
  {
    std::cerr << "Exiting the program" << std::flush;
    ::exit(1);
  }

  // in default "debug" mode, check whether we are under debugger, and if not, return
  if (aMode == OcctAssert_Debug && !IsDebuggerPresent())
  {
    return;
  }
//#if defined(_MSC_VER) && defined(_DEBUG)
//  else
//  {
//    // when running on Windows with Debug CRT but without debugger, ask the user interactively
//    // whether to start debugger (opens dialog with Abort / Retry / Ignore buttons)
//    // 1 means the user pressed Retry button
//    if (_CrtDbgReport(_CRT_ASSERT, theFile, theLine, NULL, "%s\n(Condition: \"%s\")\n", theDesc, theExpr) != 1)
//    {
//      return;
//    }
//  }
//#endif

  Standard_ASSERT_DBGBREAK_();
}
