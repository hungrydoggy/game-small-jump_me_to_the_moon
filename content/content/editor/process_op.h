#pragma once
#ifndef NDEBUG

#include <string>



namespace fun_gate {


struct ProcessResult {
    int exit_code = -1;
    std::string output; // stdout + stderr
};


namespace ProcessOp {

    void enableConsoleAnsiAndUtf8 ();

    ProcessResult runProcessCaptureMerged (char const* cmd, char const* working_dir=nullptr);

} // namespace ProcessOp


} // namespace fun_gate
#endif  // #ifndef NDEBUG