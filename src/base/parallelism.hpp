// *********************************************************************************************
/// @file parallelism.hpp
/// @version 0.3
/// @date 2026 July 21
/// @author Kyle Webster
/// @brief Parallel tools
// **********************
#pragma once

namespace eos {

/// @brief Level of parallelism flag
enum ParallelismMode { SEQUENTIAL, MULTITHREADED, MESSAGEPASSING };

/// @brief parallelism configuration
struct ParallelismConfig {
  ParallelismMode mode; ///< renderer compute mode
};

} // namespace eos
