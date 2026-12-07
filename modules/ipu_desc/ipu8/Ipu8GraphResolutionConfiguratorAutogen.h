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
#include <vector>
#include "Ipu8StaticGraphAutogen.h"
#include "Ipu8StaticGraphTypesAutogen.h"
#include "GraphResolutionConfigurator.h"

// Buffer format layout, taken from the buffer formats DB
struct FormatLayoutInfo
{
    static const uint8_t MAX_PLANES = 3;

    uint32_t bitsPerElement;
    // Packed formats: whole elements (whole quads for QUAD formats) in a cache line
    uint32_t elementsPerCacheLine;
    // 0 when the format is not a QUAD format
    uint32_t elementsInQuad;
    uint8_t numberOfPlanes;
    uint8_t planeHorizSubSample[MAX_PLANES];
};

class GraphResolutionConfiguratorHelper
{
public:

    static uint32_t getRunKernelUuid(GraphResolutionConfiguratorKernelRole role);
    static uint32_t getRunKernelUuidOfOutput(HwSink hwSink, int32_t graphId, GraphLink** links, int numberOfLinks = 0);
    static StaticGraphStatus getRunKernelUuidForResHistoryUpdate(std::vector<uint32_t>& kernelUuids, uint32_t startUuid = 0, uint32_t additionalFeaturesBit = 0);
    static uint32_t getRunKernelIoBufferSystemApiUuid();
    static uint32_t getRunKernelDownscalerSystemApiUuid();
    static GraphResolutionConfiguratorKernelRole getKernelRole(uint32_t kernelUuid);
    static uint32_t getReferenceKernel(uint32_t kernelUuid, uint32_t additionalFeaturesBit);
    static FormatType getFormatForDrainer(uint32_t kernelUuid, uint8_t precision);
    static bool getFormatLayoutInfo(FormatType format, FormatLayoutInfo& info);
    static StaticGraphStatus getSmurfRunKernelUuid(std::vector<std::tuple<uint32_t, uint32_t, uint32_t>>& kernelUuids);
};
