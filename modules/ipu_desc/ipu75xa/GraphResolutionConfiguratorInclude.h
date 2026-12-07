/*
* INTEL CONFIDENTIAL
* Copyright (c) 2022 Intel Corporation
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
#include <vector>

#if defined(GRC_IPU7X)
#include "Ipu7xStaticGraphAutogen.h"
#include "Ipu7xStaticGraphTypesAutogen.h"
#include "Ipu7xGraphResolutionConfiguratorAutogen.h"
#elif defined(GRC_IPU7)
#include "Ipu7StaticGraphAutogen.h"
#include "Ipu7StaticGraphTypesAutogen.h"
#elif defined(GRC_IPU75XA)
#include "Ipu75xaStaticGraphAutogen.h"
#include "Ipu75xaStaticGraphTypesAutogen.h"
#include "Ipu75xaGraphResolutionConfiguratorAutogen.h"
#elif defined(GRC_IPU8)
#include "Ipu8StaticGraphAutogen.h"
#include "Ipu8StaticGraphTypesAutogen.h"
#include "Ipu8GraphResolutionConfiguratorAutogen.h"
#elif defined(GRC_IPU9P)
#include "Ipu9pStaticGraphAutogen.h"
#include "Ipu9pStaticGraphTypesAutogen.h"
#include "Ipu9pGraphResolutionConfiguratorAutogen.h"
#else
#include "StaticGraphAutogen.h"
#include "StaticGraphTypesAutogen.h"
#include "GraphResolutionConfiguratorAutogen.h"
#endif

// The log header is optional: builds that do not ship it compile without error logging
#if defined(__has_include)
#if __has_include("ResolutionConfiguratorLog.h")
#include "ResolutionConfiguratorLog.h"
#endif
#endif
#ifndef SG_LOG_ERROR
#define SG_LOG_ERROR(fmt, ...) do { } while ((void)0, 0)
#endif
