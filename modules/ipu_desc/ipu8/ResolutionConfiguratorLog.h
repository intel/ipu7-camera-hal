/*
* INTEL CONFIDENTIAL
* Copyright (c) 2026 Intel Corporation
* All Rights Reserved.
*
* The source code contained or described herein and all documents related to
* the source code ("Material") are owned by Intel Corporation or its
* suppliers or licensors. Title to the Material remains with Intel
* Corporation or its suppliers and licensors. The Material may contain trade
* secrets and proprietary and confidential information of Intel Corporation
* and its suppliers and licensors, and is protected by worldwide copyright
* and trade secret laws and treaty provisions. No part of the Material may be
* used, copied, reproduced, modified, published, uploaded, posted,
* transmitted, distributed, or disclosed in any way without Intel's prior
* express written permission.
*
* No license under any patent, copyright, trade secret or other intellectual
* property right is granted to or conferred upon you by disclosure or
* delivery of the Materials, either expressly, by implication, inducement,
* estoppel or otherwise. Any license under such intellectual property rights
* must be express and approved by Intel in writing.
*
* Unless otherwise agreed by Intel in writing, you may not remove or alter
* this notice or any other notice embedded in Materials by Intel or Intels
* suppliers or licensors in any way.
*/
#pragma once

// Error logging for the resolution configurators.
// - STATIC_GRAPH_USE_IA_LOG defined: routed through ia_log, like PAL errors, so a host that called
//   ia_log_init() receives them through its own log callbacks. The host must link ia_log and be able
//   to load it at runtime.
// - Simulator / driver (ia_imaging types) without STATIC_GRAPH_USE_IA_LOG: compiled out.
// - Builds without ia_imaging (unit tests): printed to stderr.
// A host may define SG_LOG_ERROR itself before including this header.
#ifndef SG_LOG_ERROR
#if defined(STATIC_GRAPH_USE_IA_LOG)
#include "ia_log.h"
#define SG_LOG_ERROR(fmt, ...) \
    ((void)ia_log(ia_log_error, "SG_CONFIG: ERROR: %s: " fmt, __func__, ##__VA_ARGS__))
#elif defined(STATIC_GRAPH_USE_IA_LEGACY_TYPES) || defined(STATIC_GRAPH_USE_IA_AIC_TYPES)
#define SG_LOG_ERROR(fmt, ...) do { } while ((void)0, 0)
#else
#include <stdio.h>
#define SG_LOG_ERROR(fmt, ...) \
    do { fprintf(stderr, "SG_CONFIG: ERROR: %s: " fmt "\n", __func__, ##__VA_ARGS__); } while ((void)0, 0)
#endif
#endif
