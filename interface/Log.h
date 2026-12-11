/**
 * @file Log.h
 * @brief Console output of the framework
 *
 * A setup step prints a section: Log::section(title), its lines, then Log::done(title).
 * Problems go to std::cerr as "Warning in <where>: ..." or "Error in <where>: ...", the way ROOT prints its own, so
 * they stand out in a job's error file. Lines printed for every event stay behind each class's debug/verbose flag.
 */
#ifndef Log_h
#define Log_h

#include <iostream>
#include <string_view>

namespace Log
{
/// @brief Opens a setup step: a blank line, then the title between rules
inline void section(std::string_view title)
{
    std::cout << "\n========== " << title << " ==========" << std::endl;
}

/// @brief Closes a setup step, then a blank line
inline void done(std::string_view title)
{
    std::cout << "---------- " << title << ": done\n" << std::endl;
}

/// @brief "Warning in <where>: " followed by the parts, to std::cerr
template <class... Parts>
void warning(std::string_view where, const Parts&... parts)
{
    std::cerr << "Warning in <" << where << ">: ";
    (std::cerr << ... << parts) << std::endl;
}

/// @brief "Error in <where>: " followed by the parts, to std::cerr (for problems the job carries on after)
template <class... Parts>
void error(std::string_view where, const Parts&... parts)
{
    std::cerr << "Error in <" << where << ">: ";
    (std::cerr << ... << parts) << std::endl;
}
}  // namespace Log

#endif  // Log_h
