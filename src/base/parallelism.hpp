// *********************************************************************************************
/// @file parallelism.hpp
/// @version 0.4
/// @date 2026 July 21
/// @author Kyle Webster
/// @brief Parallelism tools
// *************************
#pragma once

/// @section Parallelism compiler defines
/// @details
/// * EOS_MPI - indicates MPI should be used
/// * EOS_OMP - indicates OpenMP should be used

#if defined(EOS_MPI)
#include <mpi.h>
#endif

#if defined(EOS_OMP)
#include <omp.h>
#endif
