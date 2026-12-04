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

#include "GraphResolutionConfiguratorInclude.h"
#include "GraphResolutionConfigurator.h"
#include <algorithm>
#include <math.h>

#if SUPPORT_FRAGMENTS == 1
#include "FragmentsConfigurator.h"
#endif

#define GRA_CONVERT_TO_RADIANS(degreeAngle) ((double)((degreeAngle)*M_PI/180.0))
/*
 * External Interfaces
 */

 GraphResolutionConfigurator::GraphResolutionConfigurator(IStaticGraphConfig* staticGraph)
{
    _staticGraph = staticGraph;

    if (_staticGraph == nullptr)
    {
        return;
    }

    if (initRunKernelCoord(GraphResolutionConfiguratorKernelRole::DownScaler, _downscalerRunKernelCoord) != StaticGraphStatus::SG_OK ||
        initRunKernelCoord(GraphResolutionConfiguratorKernelRole::UpScaler, _upscalerRunKernelCoord) != StaticGraphStatus::SG_OK ||
        initRunKernelCoord(GraphResolutionConfiguratorKernelRole::EspaCropper, _cropperRunKernelCoord) != StaticGraphStatus::SG_OK ||
        initOutputRunKernelCoord(_outputRunKernelCoord) != StaticGraphStatus::SG_OK ||
        initKernelCoordsForUpdate() != StaticGraphStatus::SG_OK)
    {
        _staticGraph = nullptr;
        return;
    }

    auto outputRunKernel = getRunKernel(_outputRunKernelCoord);
    auto cropperRunKernel = getRunKernel(_cropperRunKernelCoord);
    if (outputRunKernel == nullptr || cropperRunKernel == nullptr || cropperRunKernel->resolution_info == nullptr)
    {
        _staticGraph = nullptr;
        return;
    }

    _originalCropOfFinalCropper = cropperRunKernel->resolution_info->input_crop;

    // Calculate total scaling between sensor and output
    // We want to calculate the scaling ratio without taking any cropping into consideration
    _widthIn2OutScale = static_cast<double>(outputRunKernel->resolution_history->input_width -
        outputRunKernel->resolution_history->input_crop.left -
        outputRunKernel->resolution_history->input_crop.right) / outputRunKernel->resolution_history->output_width;

    _heightIn2OutScale = static_cast<double>(outputRunKernel->resolution_history->input_height -
        outputRunKernel->resolution_history->input_crop.top -
        outputRunKernel->resolution_history->input_crop.bottom) / outputRunKernel->resolution_history->output_height;

    _originalCropInputToScaler = cropperRunKernel->resolution_history->input_crop;

    _originalCropScalerToOutput.left = outputRunKernel->resolution_history->input_crop.left - _originalCropInputToScaler.left;
    _originalCropScalerToOutput.right = outputRunKernel->resolution_history->input_crop.right - _originalCropInputToScaler.right;
    _originalCropScalerToOutput.top = outputRunKernel->resolution_history->input_crop.top - _originalCropInputToScaler.top;
    _originalCropScalerToOutput.bottom = outputRunKernel->resolution_history->input_crop.bottom - _originalCropInputToScaler.bottom;

    // Now take into account the scaling performed by this output
    // (Output kernel may perform scaling and cropping when graph contains post processing)
    if (outputRunKernel->resolution_info != nullptr)
    {
        // First add the crop, translated to sensor units, w/out this kernel's scaling since input crop is done before scaling.
        _originalCropScalerToOutput.left += static_cast<int32_t>(outputRunKernel->resolution_info->input_crop.left * _widthIn2OutScale);
        _originalCropScalerToOutput.right += static_cast<int32_t>(outputRunKernel->resolution_info->input_crop.right * _widthIn2OutScale);
        _originalCropScalerToOutput.top += static_cast<int32_t>(outputRunKernel->resolution_info->input_crop.top * _heightIn2OutScale);
        _originalCropScalerToOutput.bottom += static_cast<int32_t>(outputRunKernel->resolution_info->input_crop.bottom * _heightIn2OutScale);

        _widthIn2OutScale *= static_cast<double>(outputRunKernel->resolution_info->input_width -
            outputRunKernel->resolution_info->input_crop.left -
            outputRunKernel->resolution_info->input_crop.right) / outputRunKernel->resolution_info->output_width;

        _heightIn2OutScale *= static_cast<double>(outputRunKernel->resolution_info->input_height -
            outputRunKernel->resolution_info->input_crop.top -
            outputRunKernel->resolution_info->input_crop.bottom) / outputRunKernel->resolution_info->output_height;
    }

     // Remove sensor binning from In2Out total ratios and saved cropping values
    SensorMode* sensorMode = nullptr;
    _staticGraph->getSensorMode(&sensorMode);
    if (sensorMode == nullptr)
    {
        _staticGraph = nullptr;
        return;
    }

    if (sensorMode->horizontalScalingDenominator) {
        _sensorHorizontalScaling = static_cast<double>(sensorMode->horizontalScalingNumerator) / sensorMode->horizontalScalingDenominator;
    }
    if (sensorMode->verticalScalingDenominator) {
        _sensorVerticalScaling = static_cast<double>(sensorMode->verticalScalingNumerator) / sensorMode->verticalScalingDenominator;
    }

    _widthIn2OutScale = _widthIn2OutScale * _sensorHorizontalScaling;
    _heightIn2OutScale = _heightIn2OutScale * _sensorVerticalScaling;

    _sensorHorizontalCropLeft = sensorMode->horizontalCropOffset;
    _sensorHorizontalCropRight = outputRunKernel->resolution_history->input_width -
        sensorMode->horizontalCropOffset - sensorMode->croppedImageWidth;
    _sensorVerticalCropTop = sensorMode->verticalCropOffset;
    _sensorVerticalCropBottom = outputRunKernel->resolution_history->input_height -
        sensorMode->verticalCropOffset - sensorMode->croppedImageHeight;

    // Input crop to scaler includes sensor, so we need to remove it
    _originalCropInputToScaler.left = static_cast<int32_t>((_originalCropInputToScaler.left - static_cast<int32_t>(_sensorHorizontalCropLeft)) * _sensorHorizontalScaling);
    _originalCropInputToScaler.right = static_cast<int32_t>((_originalCropInputToScaler.right - static_cast<int32_t>(_sensorHorizontalCropRight)) * _sensorHorizontalScaling);
    _originalCropInputToScaler.top = static_cast<int32_t>((_originalCropInputToScaler.top - static_cast<int32_t>(_sensorVerticalCropTop)) * _sensorVerticalScaling);
    _originalCropInputToScaler.bottom = static_cast<int32_t>((_originalCropInputToScaler.bottom - static_cast<int32_t>(_sensorVerticalCropBottom)) * _sensorVerticalScaling);

    _originalCropScalerToOutput.left = static_cast<int32_t>(_originalCropScalerToOutput.left * _sensorHorizontalScaling);
    _originalCropScalerToOutput.right = static_cast<int32_t>(_originalCropScalerToOutput.right * _sensorHorizontalScaling);
    _originalCropScalerToOutput.top = static_cast<int32_t>(_originalCropScalerToOutput.top * _sensorVerticalScaling);
    _originalCropScalerToOutput.bottom = static_cast<int32_t>(_originalCropScalerToOutput.bottom * _sensorVerticalScaling);

    _originalCropScalerToOutput.left -= cropperRunKernel->resolution_info->input_crop.left;
    _originalCropScalerToOutput.right -= cropperRunKernel->resolution_info->input_crop.right;
    _originalCropScalerToOutput.top -= cropperRunKernel->resolution_info->input_crop.top;
    _originalCropScalerToOutput.bottom -= cropperRunKernel->resolution_info->input_crop.bottom;
 }

/*
 * External Interfaces
 */

#if SUPPORT_KEY_RESOLUTIONS == 1

StaticGraphStatus GraphResolutionConfigurator::getZoomKeyResolutionIndex(ZoomKeyResolutions* zoomKeyResolutions, SensorRoi sensorRoi, uint32_t& selectedIndex)
{
    uint32_t width = sensorRoi.width;
    uint32_t height = sensorRoi.height;

     // SelectedIndex 0 means use full sensor
     // SelectedIndex n+1 means use key resolution #n
    selectedIndex = zoomKeyResolutions->numberOfZoomKeyOptions;
    if (width > 0 && height > 0)
    {
        for (uint32_t i = 0; i < zoomKeyResolutions->numberOfZoomKeyOptions; ++i)
        {
            if (width > zoomKeyResolutions->zoomKeyResolutionOptions[i].width || height > zoomKeyResolutions->zoomKeyResolutionOptions[i].height)
            {
                // This key resolution is too small, so use previous one (selected index i means use previous key resolution, not this one)
                selectedIndex = i;
                break;
            }
        }
    }

    return StaticGraphStatus::SG_OK;
}

// This function receives a static graph and updates kernels resolution info and resolution history to
// perform the required crop and scaling for the give roi
// Expected changes in graph:
// Down scaler resolution info - crop & scale
// Up scaler resolution info - crop  & scale
//
// Up scaler resolution history
// All kerenls after upscaler - resolution history
//
// When using key resolutions:
// If previous ROI is supplied, the function will also return indication if key resolution has changed.
// A change of key resolution indicates that resolutions of entire pipe had changed until after the up scaler
StaticGraphStatus GraphResolutionConfigurator::updateStaticGraphConfig(const RegionOfInterest& roi, const RegionOfInterest& prevRoi,
    bool isCenteredZoom, bool prevIsCenteredZoom, bool& isKeyResolutionChanged)
{
    if (_staticGraph == nullptr)
    {
        SG_LOG_ERROR("Static graph is null");
        return StaticGraphStatus::SG_ERROR;
    }

    //
    // Step #1 Update according to this ROI's key resolution
    //
    // Get ROI in sensor dimensions

    // If zoom is centered, calculate the pan & tilt
    RegionOfInterest userRoi = roi;
    RegionOfInterest prevUserRoi = prevRoi;

    if (isCenteredZoom == true)
    {
        userRoi.panFactor = (1 - userRoi.zoomFactor) / 2;
        userRoi.tiltFactor = (1 - userRoi.zoomFactor) / 2;
    }

    if (prevIsCenteredZoom == true)
    {
        prevUserRoi.panFactor = (1 - prevUserRoi.zoomFactor) / 2;
        prevUserRoi.tiltFactor = (1 - prevUserRoi.zoomFactor) / 2;
    }

    SensorRoi sensorRoi;
    if (getSensorRoi(userRoi, sensorRoi) != StaticGraphStatus::SG_OK)
    {
        return StaticGraphStatus::SG_ERROR;
    }
    if (roi.fromInput == false)
    {
        // Key resolution index
        uint32_t keyResIndex = 0;
        if (isCenteredZoom == true)
        {
            ZoomKeyResolutions* zoomKeyResolutions = nullptr;
            if (_staticGraph->getZoomKeyResolutions(&zoomKeyResolutions) != StaticGraphStatus::SG_OK)
            {
                SG_LOG_ERROR("Failed to get zoom key resolutions");
                return StaticGraphStatus::SG_ERROR;
            }

            // Get key resolution for this ROI
            // Special case for factor 1, this means there is no zoom, so we select index 0
            if (userRoi.zoomFactor == 1.0)
            {
                keyResIndex = 0;
            }
            else if (getZoomKeyResolutionIndex(zoomKeyResolutions, sensorRoi, keyResIndex) != StaticGraphStatus::SG_OK)
            {
                return StaticGraphStatus::SG_ERROR;
            }

            // Update the static configuration according to the key resolution index
            // Copy the original kernels configuration a _kernels
            if (_staticGraph->updateConfiguration(keyResIndex) != StaticGraphStatus::SG_OK)
            {
                SG_LOG_ERROR("Failed to update configuration for key resolution index %u", keyResIndex);
                return StaticGraphStatus::SG_ERROR;
            }
        }
        else
        {
            if (_staticGraph->updateConfiguration() != StaticGraphStatus::SG_OK)
            {
                SG_LOG_ERROR("Failed to update configuration");
                return StaticGraphStatus::SG_ERROR;
            }
        }

        // Get key resolution for previous ROI
        uint32_t prevKeyResIndex = 0;

        if (prevIsCenteredZoom == true)
        {
            ZoomKeyResolutions* zoomKeyResolutions = nullptr;
            if (_staticGraph->getZoomKeyResolutions(&zoomKeyResolutions) != StaticGraphStatus::SG_OK)
            {
                SG_LOG_ERROR("Failed to get zoom key resolutions");
                return StaticGraphStatus::SG_ERROR;
            }

            SensorRoi prevSensorRoi;
            if (getSensorRoi(prevUserRoi, prevSensorRoi) != StaticGraphStatus::SG_OK)
            {
                return StaticGraphStatus::SG_ERROR;
            }

            // Special case for factor 1, this means there is no zoom, so we select index 0
            if (prevUserRoi.zoomFactor == 1.0)
            {
                prevKeyResIndex = 0;
            }
            else if (getZoomKeyResolutionIndex(zoomKeyResolutions, prevSensorRoi, prevKeyResIndex) != StaticGraphStatus::SG_OK)
            {
                return StaticGraphStatus::SG_ERROR;
            }
        }
        // Update whether if key resolution has changed
        isKeyResolutionChanged = (keyResIndex == prevKeyResIndex) ? false : true;
    }

    //
    // Step #2 Dynamic update according to this ROI
    //
    return updateRunKernelOfScalers(roi.fromInput,sensorRoi);
}

#endif // if SUPPORT_KEY_RESOLUTIONS == 1
// This function translates ROI from factors (as given by user) to sensor resolution (as required by resolution Configurator)
// There are 2 modes of work -
// if userRoi.fromInput is true it means zoomFactor panFactor and tiltFactor are relative to sensor FOV
// if userRoi.fromInput is false it means zoomFactor panFactor and tiltFactor are relative to preview pin output FOV
StaticGraphStatus GraphResolutionConfigurator::getSensorRoi(const RegionOfInterest& userRoi, SensorRoi& sensorRoi)
{
    if (_staticGraph == nullptr)
    {
        SG_LOG_ERROR("Static graph is null");
        return StaticGraphStatus::SG_ERROR;
    }

    if (userRoi.fromInput == true)
    {
        if (userRoi.zoomFactor == 1 && userRoi.panFactor == 0)
        {
            auto cropRunKernel = getRunKernel(_cropperRunKernelCoord);
            if (cropRunKernel == nullptr || cropRunKernel->resolution_info == nullptr)
            {
                SG_LOG_ERROR("Cropper run kernel or its resolution info is missing");
                return StaticGraphStatus::SG_ERROR;
            }
            sensorRoi.width = cropRunKernel->resolution_info->output_width;
            sensorRoi.height = cropRunKernel->resolution_info->output_height;
            sensorRoi.cropLeft = cropRunKernel->resolution_info->input_crop.left;
            sensorRoi.cropRight = cropRunKernel->resolution_info->input_crop.right;
            sensorRoi.cropTop = GRA_ROUND_DOWN(std::min(cropRunKernel->resolution_history->input_height- cropRunKernel->resolution_info->output_height, std::max(0, static_cast<int32_t>(static_cast<int32_t>(cropRunKernel->resolution_history->input_height * userRoi.tiltFactor)))), 2);
            sensorRoi.cropBottom = cropRunKernel->resolution_info->input_height - cropRunKernel->resolution_info->output_height - sensorRoi.cropTop;
            // Not supported
            return StaticGraphStatus::SG_OK;
        }
        else
        {
            SG_LOG_ERROR("ROI relative to input is supported only without zoom and pan (zoom %f pan %f)",
                userRoi.zoomFactor, userRoi.panFactor);
            return StaticGraphStatus::SG_ERROR;
        }
    }
    auto outputRunKernel = getRunKernel(_outputRunKernelCoord);
    if (outputRunKernel == nullptr || outputRunKernel->resolution_history == nullptr)
    {
        SG_LOG_ERROR("Output run kernel or its resolution history is missing");
        return StaticGraphStatus::SG_ERROR;
    }
    // Calculate ROI on output, using original output since user ROI is relative to full output ROI (not after some zoom was performed)
    StaticGraphKernelRes* outputRunKernelResolution = outputRunKernel->resolution_info;
    if (outputRunKernelResolution == nullptr)
    {
        // Pipe output is not RCB (post processing kernel)
        outputRunKernelResolution = outputRunKernel->resolution_history;
    }

    uint32_t outputLeft = static_cast<uint32_t>(outputRunKernelResolution->output_width * userRoi.panFactor);
    uint32_t outputRight = static_cast<uint32_t>(outputRunKernelResolution->output_width * (1 - userRoi.panFactor - userRoi.zoomFactor));
    uint32_t outputTop = static_cast<uint32_t>(outputRunKernelResolution->output_height * userRoi.tiltFactor);
    uint32_t outputBottom = static_cast<uint32_t>(outputRunKernelResolution->output_height * (1 - userRoi.tiltFactor - userRoi.zoomFactor));

    uint32_t outputWidth = outputRunKernelResolution->output_width - outputLeft - outputRight;
    uint32_t outputHeight = outputRunKernelResolution->output_height - outputTop - outputBottom;

    // Total input to pipe (after sensor cropping and scaling)
    int32_t inputWidth = static_cast<uint32_t>((outputRunKernel->resolution_history->input_width - _sensorHorizontalCropLeft -_sensorHorizontalCropRight) * _sensorHorizontalScaling);
    int32_t inputHeight = static_cast<uint32_t>((outputRunKernel->resolution_history->input_height - _sensorVerticalCropTop - _sensorVerticalCropBottom) * _sensorVerticalScaling);

    // Translate to ROI on input
    // We round down to make sure crops are not less than original crop
    // We add to sensor ROI the cropping done after scalers since it will be cropped in zoom configurations as well.
    // Since these cropping were added, We need to make sure crop right and bottom are not negative
    sensorRoi.width = GRA_ROUND_DOWN(static_cast<uint32_t>(outputWidth * _widthIn2OutScale + _originalCropScalerToOutput.left + _originalCropScalerToOutput.right), 2);
    sensorRoi.height = GRA_ROUND_DOWN(static_cast<uint32_t>(outputHeight * _heightIn2OutScale + _originalCropScalerToOutput.top + _originalCropScalerToOutput.bottom), 2);
    sensorRoi.cropLeft = GRA_ROUND_UP(static_cast<uint32_t>((outputLeft * _widthIn2OutScale) + _originalCropInputToScaler.left), 2);
    sensorRoi.cropRight = (inputWidth - static_cast<int32_t>(sensorRoi.width) - static_cast<int32_t>(sensorRoi.cropLeft)) > 0 ? static_cast<uint32_t>(inputWidth - sensorRoi.width - sensorRoi.cropLeft) : 0;
    sensorRoi.cropTop = GRA_ROUND_UP(static_cast<uint32_t>((outputTop * _heightIn2OutScale) + _originalCropInputToScaler.top), 2);
    sensorRoi.cropBottom = (inputHeight - static_cast<int32_t>(sensorRoi.height) - static_cast<int32_t>(sensorRoi.cropTop)) > 0 ? static_cast<uint32_t>(inputHeight - sensorRoi.height - sensorRoi.cropTop) : 0;

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus GraphResolutionConfigurator::updateRunKernelOfScalers(bool fromInput, SensorRoi& roi)
{
    StaticGraphStatus ret = StaticGraphStatus::SG_OK;
    auto downscalerRunKernel = getRunKernel(_downscalerRunKernelCoord);
    auto upscalerRunKernel = getRunKernel(_upscalerRunKernelCoord);
    auto cropperRunKernel = getRunKernel(_cropperRunKernelCoord);
    if (downscalerRunKernel == nullptr || upscalerRunKernel == nullptr || cropperRunKernel == nullptr)
    {
        SG_LOG_ERROR("Scaler run kernels are missing (downscaler %p upscaler %p cropper %p)",
            static_cast<void*>(downscalerRunKernel), static_cast<void*>(upscalerRunKernel), static_cast<void*>(cropperRunKernel));
        return StaticGraphStatus::SG_ERROR;
    }

    if (fromInput)
    {
        cropperRunKernel->resolution_info->input_crop.top = roi.cropTop;
        cropperRunKernel->resolution_info->input_crop.bottom = roi.cropBottom;

        // Update resolution history for relevant kernels
        for (auto& runKernelForUpdate : _kernelsForUpdate)
        {
            // We update all histories according to upscaler... ignoring any cropping from now on, even if we configured ESPA cropper.
            StaticGraphRunKernel* runKernelPtr = getRunKernel(runKernelForUpdate);
            if (runKernelPtr == nullptr)
            {
                SG_LOG_ERROR("Run kernel for resolution history update is missing");
                ret = StaticGraphStatus::SG_ERROR;
                continue;
            }
            if (updateRunKernelResolutionHistory(runKernelPtr, cropperRunKernel, false) != StaticGraphStatus::SG_OK)
            {
                ret = StaticGraphStatus::SG_ERROR;
            }
        }
    }
    else
    {

        uint32_t inputWidth = downscalerRunKernel->resolution_info->input_width;
        uint32_t inputHeight = downscalerRunKernel->resolution_info->input_height;

        uint32_t outputWidth = cropperRunKernel->resolution_info->output_width;
        uint32_t outputHeight = cropperRunKernel->resolution_info->output_height;

        StaticGraphKernelResCrop downscalerCropHistory;
        downscalerCropHistory.left = static_cast<int32_t>((downscalerRunKernel->resolution_history->input_crop.left - static_cast<int32_t>(_sensorHorizontalCropLeft)) * _sensorHorizontalScaling);
        downscalerCropHistory.right = static_cast<int32_t>((downscalerRunKernel->resolution_history->input_crop.right - static_cast<int32_t>(_sensorHorizontalCropRight)) * _sensorHorizontalScaling);
        downscalerCropHistory.top = static_cast<int32_t>((downscalerRunKernel->resolution_history->input_crop.top - static_cast<int32_t>(_sensorVerticalCropTop)) * _sensorVerticalScaling);
        downscalerCropHistory.bottom = static_cast<int32_t>((downscalerRunKernel->resolution_history->input_crop.bottom - static_cast<int32_t>(_sensorVerticalCropBottom)) * _sensorVerticalScaling);
        if (roi.width == outputWidth || roi.height == outputHeight)
        {
            updateRunKernelPassThrough(downscalerRunKernel, inputWidth, inputHeight);
            updateRunKernelPassThrough(upscalerRunKernel, inputWidth, inputHeight);
            // Update ESPA crop if required
            updateRunKernelFinalCropper(cropperRunKernel, inputWidth, inputHeight, outputWidth, outputHeight);
        }
        // If ROI is larger than scaler's output resolution - we downscale
        else if (roi.width > outputWidth)
        {
            // Only down scaler is active
            if (updateRunKernelDownScaler(downscalerRunKernel, roi, inputWidth, inputHeight,
                outputWidth, outputHeight, &downscalerCropHistory) != StaticGraphStatus::SG_OK)
            {
                ret = StaticGraphStatus::SG_ERROR;
            }

            updateRunKernelPassThrough(upscalerRunKernel, outputWidth, outputHeight);

            // When downscaling, cropper is not a part of dynamic scaling, even if it was a part of static configuration.
            updateRunKernelPassThrough(cropperRunKernel, outputWidth, outputHeight);

        }
        else
        {
            // Configure downscaler and upscaler according to upscaler constraints

            // Update upscaler info, according constraints. Returns the expected input width and height for upscaler.
            uint32_t upscalerActualInputWidth;
            uint32_t upscalerActualInputHeight;
            uint32_t upscalerActualOutputWidth;
            uint32_t upscalerActualOutputHeight;
            if (updateRunKernelUpScaler(upscalerRunKernel, roi.width, roi.height, outputWidth, outputHeight,
                upscalerActualInputWidth, upscalerActualInputHeight,
                upscalerActualOutputWidth, upscalerActualOutputHeight) != StaticGraphStatus::SG_OK)
            {
                ret = StaticGraphStatus::SG_ERROR;
            }

            // Update DS cropping and downscale according to the resolution the upscaler requires.
            if (updateRunKernelDownScaler(downscalerRunKernel, roi, inputWidth, inputHeight,
                upscalerActualInputWidth, upscalerActualInputHeight, &downscalerCropHistory) != StaticGraphStatus::SG_OK)
            {
                ret = StaticGraphStatus::SG_ERROR;
            }

            // Now that we're done, if downscaler is not doing any scaling, it is better to let it be bypassed and move the cropping to upscaler
            updateCroppingScaler(downscalerRunKernel, upscalerRunKernel);

            // Update ESPA crop if required
            updateRunKernelFinalCropper(cropperRunKernel, upscalerActualOutputWidth, upscalerActualOutputHeight, outputWidth, outputHeight);
        }

        // Update resolution histories according to decisions made above
        if (updateRunKernelResolutionHistory(upscalerRunKernel, downscalerRunKernel) != StaticGraphStatus::SG_OK)
        {
            ret = StaticGraphStatus::SG_ERROR;
        }

        if (updateRunKernelResolutionHistory(cropperRunKernel, upscalerRunKernel) != StaticGraphStatus::SG_OK)
        {
            ret = StaticGraphStatus::SG_ERROR;
        }

        // Update resolution history for relevant kernels
        for (auto& runKernelForUpdate : _kernelsForUpdate)
        {
            // We update all histories according to upscaler... ignoring any cropping from now on, even if we configured ESPA cropper.
            // Anna - I don't know why cropping was ignored. I think it should be after cropping
            StaticGraphRunKernel* runKernelPtr = getRunKernel(runKernelForUpdate);
            if (runKernelPtr == nullptr)
            {
                SG_LOG_ERROR("Run kernel for resolution history update is missing");
                ret = StaticGraphStatus::SG_ERROR;
                continue;
            }
            if (updateRunKernelResolutionHistory(runKernelPtr, cropperRunKernel, false) != StaticGraphStatus::SG_OK)
            {
                ret = StaticGraphStatus::SG_ERROR;
            }
        }
    }

    return ret;
}

StaticGraphStatus GraphResolutionConfigurator::updateRunKernelDownScaler(StaticGraphRunKernel* runKernel, SensorRoi& roi,
    uint32_t inputWidth, uint32_t inputHeight,
    uint32_t outputWidth, uint32_t outputHeight,
    StaticGraphKernelResCrop* originalScalerCrop)
{
    if (runKernel == nullptr || runKernel->resolution_info == nullptr || originalScalerCrop == nullptr)
    {
        SG_LOG_ERROR("Downscaler run kernel, its resolution info or original crop is missing");
        return StaticGraphStatus::SG_ERROR;
    }
    //
    // Configure scaler
    //
    runKernel->resolution_info->input_width = inputWidth;
    runKernel->resolution_info->input_height = inputHeight;

    runKernel->resolution_info->output_width = outputWidth;
    runKernel->resolution_info->output_height = outputHeight;

    // Take into consideration original crop from downscaler's resolution history
    // We assume that originally DS was configured to crop all the padding in its resolution history.
    // Otherwise - we will need to save original DS crop (but for each key resolution...)
    // roi crops were rounded, while original crop may still be odd numbers. We need to ignore 1 pixel diffs
    StaticGraphKernelResCrop* runKernelCrop = &runKernel->resolution_info->input_crop;
    runKernelCrop->left = static_cast<int32_t>(roi.cropLeft) - originalScalerCrop->left;
    runKernelCrop->right = static_cast<int32_t>(roi.cropRight) - originalScalerCrop->right;
    runKernelCrop->top = static_cast<int32_t>(roi.cropTop) - originalScalerCrop->top;
    runKernelCrop->bottom = static_cast<int32_t>(roi.cropBottom) - originalScalerCrop->bottom;

    // If we are very close to key resolution sizes, and sensor BYR order is not GRBG, we may have small negative crops here
    if (runKernelCrop->left < 0)
    {
        runKernelCrop->left = 0;
    }
    if (runKernelCrop->right < 0)
    {
        runKernelCrop->right = 0;
    }
    if (runKernelCrop->top < 0)
    {
        runKernelCrop->top = 0;
    }
    if (runKernelCrop->bottom < 0)
    {
        runKernelCrop->bottom = 0;
    }

    if (runKernelCrop->left & 1)
    {
        runKernelCrop->left = runKernelCrop->left - 1;
    }
    if (runKernelCrop->right & 1)
    {
        runKernelCrop->right = runKernelCrop->right - 1;
    }
    if (runKernelCrop->top & 1)
    {
        runKernelCrop->top = runKernelCrop->top - 1;
    }
    if (runKernelCrop->bottom & 1)
    {
        runKernelCrop->bottom = runKernelCrop->bottom - 1;
    }

    // In case ROI is too small for desired output resolution, we increase ROI
    if (adjustDownscalerCrop(runKernel->resolution_info) != StaticGraphStatus::SG_OK)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus GraphResolutionConfigurator::adjustDownscalerCrop(StaticGraphKernelRes* scalerResInfo)
{
    if (scalerResInfo->input_width - scalerResInfo->input_crop.left - scalerResInfo->input_crop.right <
        scalerResInfo->output_width)
    {
        int32_t extraPixels = scalerResInfo->output_width -
            (scalerResInfo->input_width - scalerResInfo->input_crop.left - scalerResInfo->input_crop.right);

        extraPixels = GRA_ROUND_UP(extraPixels, 4);
        int32_t neededCrop = extraPixels / 2;

        if (scalerResInfo->input_crop.left + scalerResInfo->input_crop.right <= extraPixels)
        {
            // Cannot reach this resolution
            SG_LOG_ERROR("Downscaler cannot reach output width %d: crop left %d right %d, need %d more pixels",
                scalerResInfo->output_width, scalerResInfo->input_crop.left, scalerResInfo->input_crop.right, extraPixels);
            return StaticGraphStatus::SG_ERROR;
        }

        if (scalerResInfo->input_crop.left >= neededCrop && scalerResInfo->input_crop.right >= neededCrop)
        {
            // Both sides have enough for fix
            scalerResInfo->input_crop.left -= neededCrop;
            scalerResInfo->input_crop.right -= neededCrop;
        }
        else if (scalerResInfo->input_crop.left >= neededCrop)
        {
            // Only left has enough
            neededCrop += (neededCrop - scalerResInfo->input_crop.right);
            scalerResInfo->input_crop.left -= neededCrop;
            scalerResInfo->input_crop.right = 0;
        }
        else
        {
            // Only right has enough
            neededCrop += (neededCrop - scalerResInfo->input_crop.left);
            scalerResInfo->input_crop.right -= neededCrop;
            scalerResInfo->input_crop.left = 0;
        }
    }

    if (scalerResInfo->input_height - scalerResInfo->input_crop.top - scalerResInfo->input_crop.bottom <
        scalerResInfo->output_height)
    {
        int32_t extraPixels = scalerResInfo->output_height -
            (scalerResInfo->input_height - scalerResInfo->input_crop.top - scalerResInfo->input_crop.bottom);

        extraPixels = GRA_ROUND_UP(extraPixels, 4);
        int32_t neededCrop = extraPixels / 2;

        if (scalerResInfo->input_crop.top + scalerResInfo->input_crop.bottom <= extraPixels)
        {
            // Cannot reach this resolution
            SG_LOG_ERROR("Downscaler cannot reach output height %d: crop top %d bottom %d, need %d more pixels",
                scalerResInfo->output_height, scalerResInfo->input_crop.top, scalerResInfo->input_crop.bottom, extraPixels);
            return StaticGraphStatus::SG_ERROR;
        }

        if (scalerResInfo->input_crop.top >= neededCrop && scalerResInfo->input_crop.bottom >= neededCrop)
        {
            // Both sides have enough for fix
            scalerResInfo->input_crop.top -= neededCrop;
            scalerResInfo->input_crop.bottom -= neededCrop;
        }
        else if (scalerResInfo->input_crop.top >= neededCrop)
        {
            // Only top has enough
            neededCrop += (neededCrop - scalerResInfo->input_crop.bottom);
            scalerResInfo->input_crop.top -= neededCrop;
            scalerResInfo->input_crop.bottom = 0;
        }
        else
        {
            // Only bottom has enough
            neededCrop += (neededCrop - scalerResInfo->input_crop.top);
            scalerResInfo->input_crop.bottom -= neededCrop;
            scalerResInfo->input_crop.top = 0;
        }
    }

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus GraphResolutionConfigurator::updateRunKernelUpScaler(StaticGraphRunKernel* runKernel,
    uint32_t inputWidth, uint32_t inputHeight,
    uint32_t outputWidth, uint32_t outputHeight,
    uint32_t& upscalerActualInputWidth, uint32_t& upscalerActualInputHeight,
    uint32_t& upscalerActualOutputWidth, uint32_t& upscalerActualOutputHeight)
{
    const uint32_t ia_pal_isp_upscaler_1_0__scaling_ratio__min = 4096;

    const uint32_t max_upscaling = (1 << SCALE_PREC) / ia_pal_isp_upscaler_1_0__scaling_ratio__min;

    StaticGraphStatus ret = StaticGraphStatus::SG_OK;

    upscalerActualOutputWidth = outputWidth;
    upscalerActualOutputHeight = outputHeight;

     // Find valid output configurations
    uint32_t stepW1 = 1;
    uint32_t stepH1 = 1;

    for (stepH1 = 1; stepH1 < outputHeight / 2; stepH1++)
    {
        double horStep = static_cast<double>(stepH1) * outputWidth / 2 / outputHeight;
        if (floor((horStep)) == horStep)
        {
            stepW1 = static_cast<uint32_t>(horStep) * 2;
            break;
        }
    }

    // Try to work with "sensor" resolution - take original ESPA crop's values
    // This is usually better when US output is not regular (and mp/dp cropping is used) and/or DS input is irregular (and ESPA is fixing A/R in original settings)
    // HSD 15016169206 and 15017041003 are 2 examples
    uint32_t newOutputWidth = outputWidth + _originalCropOfFinalCropper.left + _originalCropOfFinalCropper.right;
    uint32_t newOutputHeight = outputHeight + _originalCropOfFinalCropper.top + _originalCropOfFinalCropper.bottom;

    uint32_t stepW2 = 1;
    uint32_t stepH2 = 1;

    for (stepH2 = 1; stepH2 < newOutputHeight / 2; stepH2++)
    {
        double horStep = static_cast<double>(stepH2) * newOutputWidth / 2 / newOutputHeight;
        if (floor((horStep)) == horStep)
        {
            stepW2 = static_cast<uint32_t>(horStep) * 2;
            break;
        }
    }

     // Select which steps to take
    uint32_t stepW = stepW1;
    uint32_t stepH = stepH1;

    if (stepW2 > 1 && stepW2 < stepW1)
    {
        stepW = stepW2;
        stepH = stepH2;
        upscalerActualOutputWidth = newOutputWidth;
        upscalerActualOutputHeight = newOutputHeight;
    }

    // Now try to work with upscaler's direct output (remove espa cropping from output size)
    newOutputWidth = runKernel->resolution_info->output_width;
    newOutputHeight = runKernel->resolution_info->output_height;

    stepW2 = 1;
    stepH2 = 1;

    for (stepH2 = 1; stepH2 < newOutputHeight / 2; stepH2++)
    {
        double horStep = static_cast<double>(stepH2) * newOutputWidth / 2 / newOutputHeight;
        if (floor((horStep)) == horStep)
        {
            stepW2 = static_cast<uint32_t>(horStep) * 2;
            break;
        }
    }

    // Select which steps to take
    if (stepW2 > 1 && stepW2 < stepW)
    {
        stepW = stepW2;
        stepH = stepH2;
        upscalerActualOutputWidth = newOutputWidth;
        upscalerActualOutputHeight = newOutputHeight;
    }

    // The input to the upscaler should be multiple of (stepW, stepH) and also even numbers
    stepW *= 2;
    stepH *= 2;

    // Increase ROI to minimum possible ROI
    upscalerActualInputWidth = (inputWidth > stepW && inputHeight > stepH) ? inputWidth : stepW;

    // Make sure ROI is a multiple of (stepW, stepH)
    upscalerActualInputWidth = GRA_ROUND_DOWN(upscalerActualInputWidth, stepW);
    upscalerActualInputHeight = (upscalerActualInputWidth / stepW) * stepH;

    if ((static_cast<double>(upscalerActualOutputWidth) / upscalerActualInputWidth) > max_upscaling)
    {
        // Perform the max possible up scaling, downscaler will adjust itself
        upscalerActualInputWidth = upscalerActualOutputWidth / max_upscaling;
        upscalerActualInputWidth = GRA_ROUND_UP(upscalerActualInputWidth, stepW);
        upscalerActualInputHeight = (upscalerActualInputWidth / stepW) * stepH;
    }

    //
    // Configure scaler
    //
    runKernel->resolution_info->input_width = upscalerActualInputWidth;
    runKernel->resolution_info->input_height = upscalerActualInputHeight;

    runKernel->resolution_info->output_width = upscalerActualOutputWidth;
    runKernel->resolution_info->output_height = upscalerActualOutputHeight;

    // Upscaler crop is always 0
    runKernel->resolution_info->input_crop.left = 0;
    runKernel->resolution_info->input_crop.right = 0;
    runKernel->resolution_info->input_crop.top = 0;
    runKernel->resolution_info->input_crop.bottom = 0;

    return ret;
}

StaticGraphStatus GraphResolutionConfigurator::updateRunKernelPassThrough(StaticGraphRunKernel* runKernel, uint32_t width, uint32_t height)
{
    runKernel->resolution_info->input_width = width;
    runKernel->resolution_info->output_width = width;

    runKernel->resolution_info->input_height = height;
    runKernel->resolution_info->output_height = height;

    runKernel->resolution_info->input_crop.left = 0;
    runKernel->resolution_info->input_crop.right = 0;
    runKernel->resolution_info->input_crop.top = 0;
    runKernel->resolution_info->input_crop.bottom = 0;

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus GraphResolutionConfigurator::updateRunKernelFinalCropper(StaticGraphRunKernel* runKernel, uint32_t inputWidth, uint32_t inputHeight,
    uint32_t outputWidth, uint32_t outputHeight)
{
    runKernel->resolution_info->input_width = inputWidth;
    runKernel->resolution_info->input_height = inputHeight;

    runKernel->resolution_info->output_width = outputWidth;
    runKernel->resolution_info->output_height = outputHeight;

    // Crop symmetrically
    runKernel->resolution_info->input_crop.left = GRA_ROUND_DOWN(static_cast<int32_t>((inputWidth - outputWidth) / 2.0), 2);
    runKernel->resolution_info->input_crop.right = inputWidth - outputWidth - runKernel->resolution_info->input_crop.left;
    runKernel->resolution_info->input_crop.top = GRA_ROUND_DOWN(static_cast<int32_t>((inputHeight - outputHeight) / 2.0), 2);
    runKernel->resolution_info->input_crop.bottom = inputHeight - outputHeight - runKernel->resolution_info->input_crop.top;

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus GraphResolutionConfigurator::updateCroppingScaler(StaticGraphRunKernel* downscalerRunKernel, StaticGraphRunKernel* upscalerRunKernel)
 {
     // Is DS performing DS?
    int32_t widthAfterCtop = downscalerRunKernel->resolution_info->input_width -
        downscalerRunKernel->resolution_info->input_crop.left - downscalerRunKernel->resolution_info->input_crop.right;
    int32_t heightAfterCtop = downscalerRunKernel->resolution_info->input_height -
        downscalerRunKernel->resolution_info->input_crop.top - downscalerRunKernel->resolution_info->input_crop.bottom;

    int32_t extraPixelsWidth = (downscalerRunKernel->resolution_info->input_width - downscalerRunKernel->resolution_info->input_crop.left - downscalerRunKernel->resolution_info->input_crop.right)-
                                downscalerRunKernel->resolution_info->output_width;

    widthAfterCtop -= extraPixelsWidth % 4;

    int32_t extraPixelsHeight = (downscalerRunKernel->resolution_info->input_width - downscalerRunKernel->resolution_info->input_crop.left - downscalerRunKernel->resolution_info->input_crop.right) -
                                downscalerRunKernel->resolution_info->output_width;

    heightAfterCtop -= extraPixelsHeight % 4;

     if (widthAfterCtop == downscalerRunKernel->resolution_info->output_width &&
         heightAfterCtop == downscalerRunKernel->resolution_info->output_height)
     {
         // Better move the cropping to US
         upscalerRunKernel->resolution_info->input_crop.left = downscalerRunKernel->resolution_info->input_crop.left;
         upscalerRunKernel->resolution_info->input_crop.right = downscalerRunKernel->resolution_info->input_crop.right;
         upscalerRunKernel->resolution_info->input_crop.top = downscalerRunKernel->resolution_info->input_crop.top;
         upscalerRunKernel->resolution_info->input_crop.bottom = downscalerRunKernel->resolution_info->input_crop.bottom;

         upscalerRunKernel->resolution_info->input_width = downscalerRunKernel->resolution_info->input_width;
         upscalerRunKernel->resolution_info->input_height = downscalerRunKernel->resolution_info->input_height;

         downscalerRunKernel->resolution_info->input_crop.left = 0;
         downscalerRunKernel->resolution_info->input_crop.right = 0;
         downscalerRunKernel->resolution_info->input_crop.top = 0;
         downscalerRunKernel->resolution_info->input_crop.bottom = 0;

         downscalerRunKernel->resolution_info->output_width = downscalerRunKernel->resolution_info->input_width;
         downscalerRunKernel->resolution_info->output_height = downscalerRunKernel->resolution_info->input_height;
     }

     return StaticGraphStatus::SG_OK;
 }

StaticGraphStatus GraphResolutionConfigurator::updateRunKernelResolutionHistory(StaticGraphRunKernel* runKernel, StaticGraphRunKernel* prevRunKernel, bool updateResolution)
{
    if (runKernel == NULL || prevRunKernel == NULL)
    {
        SG_LOG_ERROR("Run kernel or previous run kernel is missing");
        return StaticGraphStatus::SG_ERROR;
    }

    if (updateResolution == true)
    {
        runKernel->resolution_history->output_width = runKernel->resolution_info->input_width;
        runKernel->resolution_history->output_height = runKernel->resolution_info->input_height;
    }

    double horScaleFactor = _sensorHorizontalScaling;
    double verScaleFactor = _sensorVerticalScaling;

    if (prevRunKernel->resolution_info != nullptr)
    {
        // Take our crop, translate according to our history. Take into account the scaling that prev kernel performed.
        horScaleFactor = (double)prevRunKernel->resolution_history->output_width /
            (prevRunKernel->resolution_history->input_width - prevRunKernel->resolution_history->input_crop.left - prevRunKernel->resolution_history->input_crop.right);

        verScaleFactor = (double)prevRunKernel->resolution_history->output_height /
            (prevRunKernel->resolution_history->input_height - prevRunKernel->resolution_history->input_crop.top - prevRunKernel->resolution_history->input_crop.bottom);

        runKernel->resolution_history->input_crop.left = prevRunKernel->resolution_history->input_crop.left +
            static_cast<uint32_t>(prevRunKernel->resolution_info->input_crop.left / horScaleFactor);
        runKernel->resolution_history->input_crop.right = prevRunKernel->resolution_history->input_crop.right +
            static_cast<uint32_t>(prevRunKernel->resolution_info->input_crop.right / horScaleFactor);
        runKernel->resolution_history->input_crop.top = prevRunKernel->resolution_history->input_crop.top +
            static_cast<uint32_t>(prevRunKernel->resolution_info->input_crop.top / verScaleFactor);
        runKernel->resolution_history->input_crop.bottom = prevRunKernel->resolution_history->input_crop.bottom +
            static_cast<uint32_t>(prevRunKernel->resolution_info->input_crop.bottom / verScaleFactor);
    }

    return StaticGraphStatus::SG_OK;
}

StaticGraphRunKernel* GraphResolutionConfigurator::getRunKernel(RunKernelCoords& coord)
{
    if (_staticGraph == nullptr) {
        return nullptr;
    }

    GraphTopology* graphTopology = nullptr;
    StaticGraphStatus status = _staticGraph->getGraphTopology(&graphTopology);

    if (status != StaticGraphStatus::SG_OK || graphTopology == nullptr || graphTopology->links == nullptr) {
        return nullptr;
    }

    if (coord.nodeInd >= static_cast<uint32_t>(graphTopology->numOfLinks)) {
        return nullptr;
    }

    auto link = graphTopology->links[coord.nodeInd];
    if (link == nullptr || link->destNode == nullptr) {
        return nullptr;
    }

    auto node = link->destNode;
    if (coord.kernelInd >= node->nodeKernels.kernelCount) {
        return nullptr;
    }

    return &node->nodeKernels.kernelList[coord.kernelInd].run_kernel;
}

StaticGraphStatus GraphResolutionConfigurator::findRunKernel(uint32_t kernelUuid, RunKernelCoords& coord)
{
    GraphTopology* graphTopology = nullptr;
    StaticGraphStatus status = _staticGraph->getGraphTopology(&graphTopology);

    if (status != StaticGraphStatus::SG_OK) {
        SG_LOG_ERROR("Failed to get graph topology");
        return StaticGraphStatus::SG_ERROR;
    }

    for (int32_t i = 0; i < graphTopology->numOfLinks; i++)
    {
        auto node = graphTopology->links[i]->destNode;
        if (node != nullptr)
        {
            for (uint32_t j = 0; j < node->nodeKernels.kernelCount; j++)
            {
                if (node->nodeKernels.kernelList[j].run_kernel.kernel_uuid == kernelUuid)
                {
                    //return &node->nodeKernels.kernelList[j].run_kernel;
                    coord.nodeInd = i;
                    coord.kernelInd = j;
                    return StaticGraphStatus::SG_OK;
                }
            }
        }
    }

    return StaticGraphStatus::SG_ERROR;
}

StaticGraphStatus GraphResolutionConfigurator::initRunKernelCoord(GraphResolutionConfiguratorKernelRole role, RunKernelCoords &coord)
{
    uint32_t kernelUuid = GraphResolutionConfiguratorHelper::getRunKernelUuid(role);
    return findRunKernel(kernelUuid, coord);
}

StaticGraphStatus GraphResolutionConfigurator::initOutputRunKernelCoord(RunKernelCoords& coord)
{
    GraphTopology* graphTopology = nullptr;
    StaticGraphStatus status = _staticGraph->getGraphTopology(&graphTopology);
    GraphLink** links = graphTopology->links;

    int32_t graphId;
    _staticGraph->getGraphId(&graphId);

    HwSink hwSink = HwSink::Disconnected;

    // Try to get output resolution according to priority - first preview then video or stills
    std::vector<VirtualSink> virtualSinks;
    virtualSinks.push_back(VirtualSink::PreviewSink);
    virtualSinks.push_back(VirtualSink::VideoSink);
    virtualSinks.push_back(VirtualSink::StillsSink);

    for (auto virtualSink : virtualSinks)
    {
        status = _staticGraph->getVirtualSinkConnection(virtualSink, &hwSink);

        if (status != StaticGraphStatus::SG_OK) {
            SG_LOG_ERROR("Failed to get connection of virtual sink %d", static_cast<int>(virtualSink));
            return StaticGraphStatus::SG_ERROR;
        }

        if (hwSink != HwSink::Disconnected)
        {
            // found it
            break;
        }
    }

    if (hwSink == HwSink::Disconnected)
    {
        SG_LOG_ERROR("No preview, video or stills sink is connected");
        return StaticGraphStatus::SG_ERROR;
    }

    // Find output device
    auto kernelUuid = GraphResolutionConfiguratorHelper::getRunKernelUuidOfOutput(hwSink, graphId, links, graphTopology->numOfLinks);
    if (findRunKernel(kernelUuid, coord) != StaticGraphStatus::SG_OK)
    {
        SG_LOG_ERROR("Output run kernel %u was not found", kernelUuid);
        return StaticGraphStatus::SG_ERROR;
    }
    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus GraphResolutionConfigurator::initKernelCoordsForUpdate()
{
    std::vector<uint32_t> kernelUuids;

    GraphResolutionConfiguratorHelper::getRunKernelUuidForResHistoryUpdate(kernelUuids);

    for (auto& kernelUuid : kernelUuids)
    {
        RunKernelCoords coord;
        if (findRunKernel(kernelUuid, coord) == StaticGraphStatus::SG_OK)
        {
            _kernelsForUpdate.push_back(coord);
        }
    }

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus GraphResolutionConfigurator::getInputRoiForOutput(const ResolutionRoi& roi, HwSink hwSink, SensorRoi& sensorRoi)
{
     if (_staticGraph == nullptr)
     {
         SG_LOG_ERROR("Static graph is null");
         return StaticGraphStatus::SG_ERROR;
     }

     int32_t graphId;
     _staticGraph->getGraphId(&graphId);

     GraphTopology* graphTopology = nullptr;
     _staticGraph->getGraphTopology(&graphTopology);

     GraphLink** links = graphTopology->links;

     auto kernelUuid = GraphResolutionConfiguratorHelper::getRunKernelUuidOfOutput(hwSink, graphId, links, graphTopology->numOfLinks);
     RunKernelCoords coord;
     if (findRunKernel(kernelUuid, coord) != StaticGraphStatus::SG_OK)
     {
         SG_LOG_ERROR("Output run kernel %u of HW sink %d was not found", kernelUuid, static_cast<int>(hwSink));
         return StaticGraphStatus::SG_ERROR;
     }

     auto outputRunKernel = getRunKernel(coord);
     if (outputRunKernel == nullptr) {
         SG_LOG_ERROR("Output run kernel %u is missing", kernelUuid);
         return StaticGraphStatus::SG_ERROR;
     }
     // We want to calculate the scaling ratio without taking any cropping into consideration
     double widthIn2OutScale = static_cast<double>(outputRunKernel->resolution_history->input_width -
         outputRunKernel->resolution_history->input_crop.left -
         outputRunKernel->resolution_history->input_crop.right) / outputRunKernel->resolution_history->output_width;

     double heightIn2OutScale = static_cast<double>(outputRunKernel->resolution_history->input_height -
         outputRunKernel->resolution_history->input_crop.top -
         outputRunKernel->resolution_history->input_crop.bottom) / outputRunKernel->resolution_history->output_height;

     StaticGraphKernelResCrop outputCropHist = outputRunKernel->resolution_history->input_crop;
     StaticGraphKernelResCrop outputCrop = { 0,0,0,0 };
     if (outputRunKernel->resolution_info != nullptr)
     {
         outputCrop = outputRunKernel->resolution_info->input_crop;

         // Translate crop to sensor units, w/out this kernel's scaling since input crop is done before scaling.
         outputCrop.left = static_cast<int32_t>(outputCrop.left * widthIn2OutScale);
         outputCrop.right = static_cast<int32_t>(outputCrop.right * widthIn2OutScale);
         outputCrop.top = static_cast<int32_t>(outputCrop.top * heightIn2OutScale);
         outputCrop.bottom = static_cast<int32_t>(outputCrop.bottom * heightIn2OutScale);

         widthIn2OutScale *= static_cast<double>(outputRunKernel->resolution_info->input_width -
             outputRunKernel->resolution_info->input_crop.left -
             outputRunKernel->resolution_info->input_crop.right) / outputRunKernel->resolution_info->output_width;

         heightIn2OutScale *= static_cast<double>(outputRunKernel->resolution_info->input_height -
             outputRunKernel->resolution_info->input_crop.top -
             outputRunKernel->resolution_info->input_crop.bottom) / outputRunKernel->resolution_info->output_height;
     }

     // Now remove any scaling done by sensor itself
     widthIn2OutScale *= _sensorHorizontalScaling;
     heightIn2OutScale *= _sensorVerticalScaling;

     if ((outputCropHist.left < _sensorHorizontalCropLeft) ||
        (outputCropHist.right < _sensorHorizontalCropRight) ||
        (outputCropHist.top < _sensorVerticalCropTop) ||
        (outputCropHist.bottom < _sensorVerticalCropBottom)) {
         SG_LOG_ERROR("Output crop history (l %d r %d t %d b %d) is smaller than the sensor crop",
             outputCropHist.left, outputCropHist.right, outputCropHist.top, outputCropHist.bottom);
         return StaticGraphStatus::SG_ERROR;
     }

     // Translate to ROI on input
     sensorRoi.width = GRA_ROUND_UP(static_cast<uint32_t>(roi.width * widthIn2OutScale), 2);
     sensorRoi.height = GRA_ROUND_UP(static_cast<uint32_t>(roi.height * heightIn2OutScale), 2);
     sensorRoi.cropLeft = GRA_ROUND_UP(static_cast<uint32_t>((roi.left * widthIn2OutScale) + ( (outputCropHist.left - _sensorHorizontalCropLeft) * _sensorHorizontalScaling ) + outputCrop.left), 2);
     sensorRoi.cropRight = GRA_ROUND_UP(static_cast<uint32_t>((roi.right * widthIn2OutScale) + ( (outputCropHist.right - _sensorHorizontalCropRight) * _sensorHorizontalScaling ) + outputCrop.right), 2);
     sensorRoi.cropTop = GRA_ROUND_UP(static_cast<uint32_t>((roi.top * heightIn2OutScale) + ( ( outputCropHist.top - _sensorVerticalCropTop) * _sensorVerticalScaling ) + outputCrop.top), 2);
     sensorRoi.cropBottom = GRA_ROUND_UP(static_cast<uint32_t>((roi.bottom * heightIn2OutScale) + ( ( outputCropHist.bottom - _sensorVerticalCropBottom ) * _sensorVerticalScaling ) + outputCrop.bottom), 2);

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus GraphResolutionConfigurator::getStatsRoiFromInputRoi(const SensorRoi& inputRoi, ResolutionRoi& statsRoi, uint32_t& statsWidth, uint32_t& statsHeight)
{
    int32_t graphId;
    _staticGraph->getGraphId(&graphId);

    GraphTopology* graphTopology = nullptr;
    _staticGraph->getGraphTopology(&graphTopology);

    GraphLink** links = graphTopology->links;

    RunKernelCoords coord;
    auto kernelUuid = GraphResolutionConfiguratorHelper::getRunKernelUuidOfOutput(HwSink::AeOutSink, graphId, links, graphTopology->numOfLinks);

    if (findRunKernel(kernelUuid, coord) != StaticGraphStatus::SG_OK)
    {
        SG_LOG_ERROR("AE output run kernel %u was not found", kernelUuid);
        return StaticGraphStatus::SG_ERROR;
    }

    auto aeRunKernel = getRunKernel(coord);
    if (aeRunKernel == nullptr) {
        SG_LOG_ERROR("AE output run kernel %u is missing", kernelUuid);
        return StaticGraphStatus::SG_ERROR;
    }

    StaticGraphKernelResCrop aeCropHist = aeRunKernel->resolution_history->input_crop;

    // Compute stat ROI relative to sensor roi

    SensorRoi pixelArrayRoi = inputRoi;
    undoSensorCropandScale(pixelArrayRoi);

    statsWidth = aeRunKernel->resolution_history->output_width;
    statsHeight = aeRunKernel->resolution_history->output_height;

    double widthIn2OutScale = static_cast<double>(aeRunKernel->resolution_history->output_width) /
        (aeRunKernel->resolution_history->input_width - aeCropHist.left - aeCropHist.right);

    double heightIn2OutScale = static_cast<double>(aeRunKernel->resolution_history->output_height) /
        (aeRunKernel->resolution_history->input_height - aeCropHist.top - aeCropHist.bottom);

    statsRoi.width = GRA_ROUND_UP(static_cast<uint32_t>(pixelArrayRoi.width * widthIn2OutScale), 2);
    statsRoi.height = GRA_ROUND_UP(static_cast<uint32_t>(pixelArrayRoi.height * heightIn2OutScale), 2);
    statsRoi.left = GRA_ROUND_UP(static_cast<uint32_t>(std::max(0.0, (static_cast<double>(pixelArrayRoi.cropLeft) - aeCropHist.left) * widthIn2OutScale)), 2);
    statsRoi.right = GRA_ROUND_UP(static_cast<uint32_t>(std::max(0.0, (static_cast<double>(pixelArrayRoi.cropRight) - aeCropHist.right) * widthIn2OutScale)), 2);
    statsRoi.top = GRA_ROUND_UP(static_cast<uint32_t>(std::max(0.0, (static_cast<double>(pixelArrayRoi.cropTop) - aeCropHist.top) * heightIn2OutScale)), 2);
    statsRoi.bottom = GRA_ROUND_UP(static_cast<uint32_t>(std::max(0.0, (static_cast<double>(pixelArrayRoi.cropBottom) - aeCropHist.bottom) * heightIn2OutScale)), 2);

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus GraphResolutionConfigurator::getOutputRoiFromInputRoi(const SensorRoi& inputRoi, const HwSink hwSink, ResolutionRoi& outputRoi, uint32_t& outputWidth, uint32_t& outputHeight)
{
    if (getOutputResolution(hwSink, outputWidth, outputHeight) != StaticGraphStatus::SG_OK)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    ResolutionRoi fullOutputRoi = { outputWidth, outputHeight, 0, 0, 0, 0 };
    SensorRoi fullOutputInputRoi;
    if (getInputRoiForOutput(fullOutputRoi, hwSink, fullOutputInputRoi) != StaticGraphStatus::SG_OK ||
        fullOutputInputRoi.width == 0 || fullOutputInputRoi.height == 0)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    double widthIn2OutScale = static_cast<double>(outputWidth) / fullOutputInputRoi.width;
    double heightIn2OutScale = static_cast<double>(outputHeight) / fullOutputInputRoi.height;

    auto clampToFrame = [](double value, uint32_t frameSize) { return std::min(std::max(0.0, value), static_cast<double>(frameSize)); };
    double left = clampToFrame((static_cast<double>(inputRoi.cropLeft) - fullOutputInputRoi.cropLeft) * widthIn2OutScale, outputWidth);
    double top = clampToFrame((static_cast<double>(inputRoi.cropTop) - fullOutputInputRoi.cropTop) * heightIn2OutScale, outputHeight);
    double right = clampToFrame((static_cast<double>(inputRoi.cropLeft) + inputRoi.width - fullOutputInputRoi.cropLeft) * widthIn2OutScale, outputWidth);
    double bottom = clampToFrame((static_cast<double>(inputRoi.cropTop) + inputRoi.height - fullOutputInputRoi.cropTop) * heightIn2OutScale, outputHeight);

    outputRoi.left = static_cast<uint32_t>(left);
    outputRoi.top = static_cast<uint32_t>(top);
    outputRoi.width = static_cast<uint32_t>(right) - outputRoi.left;
    outputRoi.height = static_cast<uint32_t>(bottom) - outputRoi.top;
    outputRoi.right = outputWidth - (outputRoi.left + outputRoi.width);
    outputRoi.bottom = outputHeight - (outputRoi.top + outputRoi.height);

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus GraphResolutionConfigurator::getOutputResolution(const HwSink hwSink, uint32_t& outputWidth, uint32_t& outputHeight)
{
    if (_staticGraph == nullptr)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    int32_t graphId;
    _staticGraph->getGraphId(&graphId);

    GraphTopology* graphTopology = nullptr;
    _staticGraph->getGraphTopology(&graphTopology);

    GraphLink** links = graphTopology->links;

    auto kernelUuid = GraphResolutionConfiguratorHelper::getRunKernelUuidOfOutput(hwSink, graphId, links, graphTopology->numOfLinks);
    RunKernelCoords coord;
    if (findRunKernel(kernelUuid, coord) != StaticGraphStatus::SG_OK)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    return getRunKernelOutputResolution(getRunKernel(coord), outputWidth, outputHeight);
}

StaticGraphStatus GraphResolutionConfigurator::getRunKernelOutputResolution(const StaticGraphRunKernel* runKernel, uint32_t& outputWidth, uint32_t& outputHeight)
{
    if (runKernel == nullptr || runKernel->enable == 0)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    if (runKernel->resolution_info != nullptr)
    {
        outputWidth = runKernel->resolution_info->output_width;
        outputHeight = runKernel->resolution_info->output_height;
    }
    else if (runKernel->resolution_history != nullptr)
    {
        outputWidth = runKernel->resolution_history->output_width;
        outputHeight = runKernel->resolution_history->output_height;
    }
    else
    {
        return StaticGraphStatus::SG_ERROR;
    }

    if (outputWidth == 0 || outputHeight == 0)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus GraphResolutionConfigurator::undoSensorCropandScale(SensorRoi& sensor_roi)
{
    sensor_roi.width = GRA_ROUND_UP(static_cast<uint32_t>(sensor_roi.width / _sensorHorizontalScaling), 2);
    sensor_roi.height = GRA_ROUND_UP(static_cast<uint32_t>(sensor_roi.height / _sensorVerticalScaling), 2);
    sensor_roi.cropLeft = GRA_ROUND_UP(static_cast<uint32_t>((sensor_roi.cropLeft / _sensorHorizontalScaling) + _sensorHorizontalCropLeft), 2);
    sensor_roi.cropRight = GRA_ROUND_UP(static_cast<uint32_t>((sensor_roi.cropRight / _sensorHorizontalScaling) + _sensorHorizontalCropRight), 2);
    sensor_roi.cropTop = GRA_ROUND_UP(static_cast<uint32_t>((sensor_roi.cropTop / _sensorVerticalScaling) + _sensorVerticalCropTop), 2);
    sensor_roi.cropBottom = GRA_ROUND_UP(static_cast<uint32_t>((sensor_roi.cropBottom / _sensorVerticalScaling) + _sensorVerticalCropBottom ), 2);
    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus GraphResolutionConfigurator::undoSensorScaleRipAngle(int32_t& rip_angle)
{
    rip_angle = static_cast<int32_t>(GRA_ROUND(
        atan((_sensorHorizontalScaling / _sensorVerticalScaling) *
            tan(GRA_CONVERT_TO_RADIANS(rip_angle)))));
    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus GraphResolutionConfigurator::sensorCropOrScaleExist(bool& sensor_crop_or_scale_exist)
{
    sensor_crop_or_scale_exist = false;
    if ((abs(_sensorHorizontalScaling - 1.0F) > 0.01F) ||
        (abs(_sensorVerticalScaling - 1.0F) > 0.01F) ||
        (_sensorHorizontalCropLeft > 0) ||
        (_sensorHorizontalCropRight > 0) ||
        (_sensorVerticalCropTop > 0) ||
        (_sensorVerticalCropBottom > 0))
    {
        sensor_crop_or_scale_exist = true;
    }

    return StaticGraphStatus::SG_OK;
}

#if SUPPORT_KEY_RESOLUTIONS == 0
//
//      Gen2 (shared by IPU8 and IPU9)
//

Gen2GraphResolutionConfigurator::Gen2GraphResolutionConfigurator(IStaticGraphConfig* staticGraph) : GraphResolutionConfigurator(staticGraph)
{
    _staticGraph = staticGraph;
    if (_staticGraph == nullptr)
    {
        return;
    }

    if (initRunKernel(GraphResolutionConfiguratorKernelRole::DownScaler, _downscalerRunKernel) != StaticGraphStatus::SG_OK ||
        initRunKernel(GraphResolutionConfiguratorKernelRole::UpScaler, _upscalerRunKernel) != StaticGraphStatus::SG_OK ||
        initRunKernel(GraphResolutionConfiguratorKernelRole::EspaCropper, _cropperRunKernel) != StaticGraphStatus::SG_OK ||
        initOutputRunKernel() != StaticGraphStatus::SG_OK ||
        initKernelsForUpdate() != StaticGraphStatus::SG_OK ||
        _node == nullptr)
    {
        SG_LOG_ERROR("Failed to find the scaler, cropper or output run kernels of this graph");
        _staticGraph = nullptr;
        return;
    }

    // Save original values for kernels that are being updated

    _originalCropOfDownScaler = _downscalerRunKernel->resolution_info->input_crop;
    _originalCropOfCropper = _cropperRunKernel->resolution_info->input_crop;
    _originalCropOfUpscaler = _upscalerRunKernel->resolution_info->input_crop;
    _originaHistoryOfOutput = _outputRunKernel->resolution_history->input_crop;

    if (_outputRunKernel->resolution_info != nullptr)
    {
        _originalCropOfOutput = _outputRunKernel->resolution_info->input_crop;
    }

    SensorMode* sensorMode = nullptr;
    _staticGraph->getSensorMode(&sensorMode);
    if (sensorMode == nullptr)
    {
        SG_LOG_ERROR("Sensor mode is missing");
        _staticGraph = nullptr;
        return;
    }

    if (sensorMode->horizontalScalingDenominator)
    {
        _sensorHorizontalScaling = static_cast<double>(sensorMode->horizontalScalingNumerator) / sensorMode->horizontalScalingDenominator;
    }

    if (sensorMode->verticalScalingDenominator)
    {
        _sensorVerticalScaling = static_cast<double>(sensorMode->verticalScalingNumerator) / sensorMode->verticalScalingDenominator;
    }

#if SUPPORT_FRAGMENTS == 1

    initIsFragments();

    // We configure the fragments that were provided even if the required number of fragments is 0.
    // This is done since some configuration decisions are made according to these theoretical fragments,
    // in order to have bit-match results when fragments are disabled.
    // Fragment configurator is created by derived class constructors.

#endif
}

Gen2GraphResolutionConfigurator::~Gen2GraphResolutionConfigurator()
{
    _kernelsForUpdateAfterCropper.clear();
    _kernelsForUpdateAfterUpscaler.clear();

#if SUPPORT_FRAGMENTS == 1
    if (_fragmentsConfigurator != nullptr)
    {
        delete _fragmentsConfigurator;
        _fragmentsConfigurator = nullptr;
    }

    for (auto& smurfInfo : _smurfKernels)
    {
        delete smurfInfo;
    }
    _smurfKernels.clear();

#endif
}

StaticGraphStatus Gen2GraphResolutionConfigurator::doFragmentsUpdate(bool& isFragmentsChanged)
{
    if (_fragmentsConfigurator != nullptr)
    {
        StaticGraphStatus ret = _fragmentsConfigurator->configureFragments(_smurfKernels);
        isFragmentsChanged = true;
        return ret;
    }
    return StaticGraphStatus::SG_OK;
}

uint8_t Gen2GraphResolutionConfigurator::GetNumberOfProvidedFragments()
{
    if (_node == nullptr || _node->nodeKernels.kernelCount == 0)
    {
        return 0;
    }

    if (_node->GetNumberOfFragments() > 0)
    {
        // Fragments were not disabled
        return _node->GetNumberOfFragments();
    }

    StaticGraphFragmentDesc* kernelFragments = _node->nodeKernels.kernelList[0].fragment_descs;

    // Count the non-empty fragments in the fragments_descs array
    if (kernelFragments == nullptr)
    {
        return 0;
    }

    uint8_t fragmentCount = 0;
	uint8_t maxFragments = sizeof(_node->fragmentVanishStatus) / sizeof(_node->fragmentVanishStatus[0]);

    while (fragmentCount < maxFragments &&
           (kernelFragments[fragmentCount].fragmentInputWidth != 0 ||
            kernelFragments[fragmentCount].fragmentOutputWidth != 0))
    {
        ++fragmentCount;
    }

    return fragmentCount;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::initRunKernel(GraphResolutionConfiguratorKernelRole role, StaticGraphRunKernel*& runKernel)
{
    uint32_t kernelUuid = GraphResolutionConfiguratorHelper::getRunKernelUuid(role);
    return initRunKernel(kernelUuid, runKernel);
}

StaticGraphStatus Gen2GraphResolutionConfigurator::initRunKernel(uint32_t kernelUuid, StaticGraphRunKernel*& runKernel)
{
    GraphTopology* graphTopology = nullptr;
    StaticGraphStatus status = _staticGraph->getGraphTopology(&graphTopology);

    if (status != StaticGraphStatus::SG_OK) {
        SG_LOG_ERROR("Failed to get graph topology");
        return StaticGraphStatus::SG_ERROR;
    }

    for (int32_t i = 0; i < graphTopology->numOfLinks; i++)
    {
        auto node = graphTopology->links[i]->destNode;
        if (node != nullptr)
        {
            for (uint32_t j = 0; j < node->nodeKernels.kernelCount; j++)
            {
                if (node->nodeKernels.kernelList[j].run_kernel.kernel_uuid == kernelUuid)
                {
                    runKernel = &node->nodeKernels.kernelList[j].run_kernel;
                    if (node->type == NodeTypes::Cb)
                    {
                        _node = node;
                    }
                    return StaticGraphStatus::SG_OK;
                }
            }
        }
    }

    return StaticGraphStatus::SG_ERROR;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::initRunKernelOfOutput(uint32_t kernelUuid, StaticGraphRunKernel*& runKernel)
{
    GraphTopology* graphTopology = nullptr;
    StaticGraphStatus status = _staticGraph->getGraphTopology(&graphTopology);

    if (status != StaticGraphStatus::SG_OK) {
        SG_LOG_ERROR("Failed to get graph topology");
        return StaticGraphStatus::SG_ERROR;
    }

    for (int32_t i = 0; i < graphTopology->numOfLinks; i++)
    {
        GraphLink* link = graphTopology->links[i];
        if (link->destNode != nullptr || !link->isActive || link->srcNode == nullptr)
        {
            continue;
        }

        OuterNode* node = link->srcNode;
        for (uint32_t j = 0; j < node->nodeKernels.kernelCount; j++)
        {
            if (node->nodeKernels.kernelList[j].run_kernel.kernel_uuid == kernelUuid)
            {
                runKernel = &node->nodeKernels.kernelList[j].run_kernel;
                return StaticGraphStatus::SG_OK;
            }
        }
    }

    return StaticGraphStatus::SG_ERROR;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::computeMinimumSafePanStep(double zoomFactor, double& outMinPanStep)
{
    outMinPanStep = 0.0;

    if (_staticGraph == nullptr || _outputRunKernel == nullptr || _downscalerRunKernel == nullptr)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    StaticGraphRunKernel* outputDsRunKernel = nullptr;
    if (initRunKernel(GraphResolutionConfiguratorKernelRole::DownScalerOutput, outputDsRunKernel) != StaticGraphStatus::SG_OK ||
        outputDsRunKernel == nullptr || outputDsRunKernel->enable == 0)
    {
        // No enabled DownScalerOutput in this graph - no restriction needed.
        return StaticGraphStatus::SG_OK;
    }

    auto outputDsResInfo = outputDsRunKernel->resolution_info;
    if (outputDsResInfo == nullptr)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    const int32_t outputDsInputWidth = static_cast<int32_t>(outputDsResInfo->input_width)
        - static_cast<int32_t>(outputDsResInfo->input_crop.left)
        - static_cast<int32_t>(outputDsResInfo->input_crop.right);

    if (outputDsResInfo->output_width == 0 || outputDsInputWidth <= 0)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    // DownScalerOutput's scale factor is architecturally independent of zoom/pan (cropper's
    // target size is fixed); kept as a parameter for documentation only.
    (void)zoomFactor;

    const double scaleFactorOutputDs = static_cast<double>(outputDsResInfo->output_width) / static_cast<double>(outputDsInputWidth);
    if (scaleFactorOutputDs <= 0.0)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    // Matches Gen2FragmentsConfigurator::B2I_DS_MIN_STRIPE_OUTPUT_WIDTH and Resolutionary validation.
    int32_t criticalInputWidth = static_cast<int32_t>(ceil(
        static_cast<double>(Gen2FragmentsConfigurator::B2I_DS_MIN_STRIPE_OUTPUT_WIDTH) / scaleFactorOutputDs));
    // CasEspaCropper's output-width alignment (feeds DownScalerOutput).
    const int32_t kCasEspaCropperGranularity = 4;
    // MIN_STRIPE_WIDTH_BEFORE_TNR: below this, EspaCropper fully vanishes the stripe.
    const int32_t kMinStripeWidthBeforeTnr = Gen2FragmentsConfigurator::MIN_STRIPE_WIDTH_BEFORE_TNR;
    criticalInputWidth = GRA_ROUND_UP(criticalInputWidth, kCasEspaCropperGranularity);

    if (criticalInputWidth <= kMinStripeWidthBeforeTnr)
    {
        // Vanishes before it could ever reach the illegal output-width range.
        return StaticGraphStatus::SG_OK;
    }

    // Only the gap between "vanished" and "first legal width" is actually dangerous.
    const int32_t dangerZoneWidth = criticalInputWidth - kMinStripeWidthBeforeTnr;

    // Translate the danger-zone width into ROI-factor units (mirrors getDownscalerInputRoi()).
    StaticGraphKernelRes* outputRunKernelResolution = _outputRunKernel->resolution_history;
    if (_outputRunKernel->resolution_info != nullptr)
    {
        outputRunKernelResolution = _outputRunKernel->resolution_info;
    }

    if (outputRunKernelResolution == nullptr || _downscalerRunKernel->resolution_history == nullptr)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    const double widthHistScale = _widthIn2OutScale / _sensorHorizontalScaling;

    const double scaleWidth = static_cast<double>(
        _downscalerRunKernel->resolution_history->input_width
        - _downscalerRunKernel->resolution_history->input_crop.left
        - _downscalerRunKernel->resolution_history->input_crop.right)
        / _downscalerRunKernel->resolution_history->output_width;

    if (outputRunKernelResolution->output_width == 0 || widthHistScale <= 0.0 || scaleWidth <= 0.0)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    outMinPanStep = (static_cast<double>(dangerZoneWidth) * scaleWidth)
        / (static_cast<double>(outputRunKernelResolution->output_width) * widthHistScale);

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::initOutputRunKernel()
{
    GraphTopology* graphTopology = nullptr;
    StaticGraphStatus status = _staticGraph->getGraphTopology(&graphTopology);
    GraphLink** links = graphTopology->links;

    int32_t graphId;
    _staticGraph->getGraphId(&graphId);

    HwSink hwSink = HwSink::Disconnected;

    // Try to get output resolution according to priority - first preview then video or stills
    std::vector<VirtualSink> virtualSinks;
    virtualSinks.push_back(VirtualSink::PreviewSink);
    virtualSinks.push_back(VirtualSink::VideoSink);
    virtualSinks.push_back(VirtualSink::StillsSink);

    for (auto virtualSink : virtualSinks)
    {
        status = _staticGraph->getVirtualSinkConnection(virtualSink, &hwSink);

        if (status != StaticGraphStatus::SG_OK) {
            SG_LOG_ERROR("Failed to get connection of virtual sink %d", static_cast<int>(virtualSink));
            return StaticGraphStatus::SG_ERROR;
        }

        if (hwSink != HwSink::Disconnected)
        {
            // found it
            break;
        }
    }

    if (hwSink == HwSink::Disconnected)
    {
        SG_LOG_ERROR("No preview, video or stills sink is connected");
        return StaticGraphStatus::SG_ERROR;
    }

    // Find output device
    auto kernelUuid = GraphResolutionConfiguratorHelper::getRunKernelUuidOfOutput(hwSink, graphId, links, graphTopology->numOfLinks);
    if (initRunKernelOfOutput(kernelUuid, _outputRunKernel) != StaticGraphStatus::SG_OK)
    {
        SG_LOG_ERROR("Output run kernel %u of HW sink %d was not found on an active link", kernelUuid, static_cast<int>(hwSink));
        return StaticGraphStatus::SG_ERROR;
    }
    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::initKernelsForUpdate()
{
    std::vector<uint32_t> kernelUuids;
    int32_t additionalFeaturesBit = 0;
    _staticGraph->getAdditionalFeaturesBit(&additionalFeaturesBit);
    GraphResolutionConfiguratorHelper::getRunKernelUuidForResHistoryUpdate(kernelUuids, _cropperRunKernel->kernel_uuid, additionalFeaturesBit);

    for (auto& kernelUuid : kernelUuids)
    {
        StaticGraphRunKernel* runKernel;
        if (initRunKernel(kernelUuid, runKernel) == StaticGraphStatus::SG_OK)
        {
            _kernelsForUpdateAfterCropper.push_back(runKernel);
        }
    }

    GraphResolutionConfiguratorHelper::getRunKernelUuidForResHistoryUpdate(kernelUuids, _upscalerRunKernel->kernel_uuid, additionalFeaturesBit);

    for (auto& kernelUuid : kernelUuids)
    {
        StaticGraphRunKernel* runKernel;
        if (initRunKernel(kernelUuid, runKernel) == StaticGraphStatus::SG_OK)
        {
            _kernelsForUpdateAfterUpscaler.push_back(runKernel);
        }
    }

    std::vector<std::tuple<uint32_t, uint32_t, uint32_t>> smurfUuids;
    GraphResolutionConfiguratorHelper::getSmurfRunKernelUuid(smurfUuids);

    for (auto& smurfUuid : smurfUuids)
    {
        StaticGraphRunKernel* runKernel;
        StaticGraphRunKernel* deviceRunKernel;
        StaticGraphRunKernel* feederRunKernel;

        if (initRunKernel(std::get<0>(smurfUuid), feederRunKernel) == StaticGraphStatus::SG_OK &&
            initRunKernel(std::get<1>(smurfUuid), runKernel) == StaticGraphStatus::SG_OK &&
            initRunKernel(std::get<2>(smurfUuid), deviceRunKernel) == StaticGraphStatus::SG_OK)
        {
            SmurfKernelInfo* smurfInfo = new SmurfKernelInfo();
            smurfInfo->_feederRunKernel = feederRunKernel;
            smurfInfo->_smurfRunKernel = runKernel;
            smurfInfo->_deviceRunKernel = deviceRunKernel;
            smurfInfo->_originalDeviceCropHistory = deviceRunKernel->resolution_history->input_crop;
            smurfInfo->_originalSmurfOutputCrop = runKernel->resolution_info->output_crop;

            _smurfKernels.push_back(smurfInfo);
        }
    }

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::initIsFragments()
{
    _isFragments = false;

    if (_downscalerRunKernel == nullptr)
    {
        SG_LOG_ERROR("Downscaler run kernel is missing");
        return StaticGraphStatus::SG_ERROR;
    }

#ifdef STATIC_GRAPH_USE_IA_LEGACY_TYPES
    if (_downscalerRunKernel->system_api.size != ((GRA_ROUND_UP(sizeof(SystemApiRecordHeader), 4)) + (sizeof(StaticGraphKernelSystemApiB2iDs))))
    {
        SG_LOG_ERROR("Downscaler %u system API size %u does not match b2i_ds system API",
            _downscalerRunKernel->kernel_uuid, static_cast<uint32_t>(_downscalerRunKernel->system_api.size));
        return StaticGraphStatus::SG_ERROR;
    }
#endif

    auto systemApiHeader = static_cast<SystemApiRecordHeader*>(_downscalerRunKernel->system_api.data);
    if (systemApiHeader->systemApiUuid != GraphResolutionConfiguratorHelper::getRunKernelDownscalerSystemApiUuid())
    {
        SG_LOG_ERROR("Downscaler %u system API uuid %u is not the b2i_ds system API",
            _downscalerRunKernel->kernel_uuid, static_cast<uint32_t>(systemApiHeader->systemApiUuid));
        return StaticGraphStatus::SG_ERROR;
    }

    StaticGraphKernelSystemApiB2iDs* systemApi = reinterpret_cast<StaticGraphKernelSystemApiB2iDs*>
        (static_cast<int8_t*>(_downscalerRunKernel->system_api.data) + GRA_ROUND_UP(sizeof(SystemApiRecordHeader), 4));

    _isFragments = systemApi->is_striping;
    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::updateStaticGraphConfig(const RegionOfInterest& roi, bool isCenteredZoom)
{
    bool isFragmentsChanged;
    return updateStaticGraphConfig(roi, isCenteredZoom, isFragmentsChanged);
}

StaticGraphStatus Gen2GraphResolutionConfigurator::updateStaticGraphConfig(const RegionOfInterest& roi, bool isCenteredZoom, bool& isFragmentsChanged)
{
    if (_staticGraph == nullptr)
    {
        SG_LOG_ERROR("Static graph is null (configurator failed to initialize)");
        return StaticGraphStatus::SG_ERROR;
    }

    // Get ROI in sensor dimensions

    // If zoom is centered, calculate the pan & tilt
    RegionOfInterest userRoi = roi;

    if (isCenteredZoom == true)
    {
        userRoi.panFactor = (1 - userRoi.zoomFactor) / 2;
        userRoi.tiltFactor = (1 - userRoi.zoomFactor) / 2;
    }

    ResolutionRoi downscalerInputRoi;
    StaticGraphStatus status = applyUserRoi(userRoi, downscalerInputRoi, isFragmentsChanged);
    if (status == StaticGraphStatus::SG_OK)
    {
        return StaticGraphStatus::SG_OK;
    }

    if (_fragmentsConfigurator == nullptr || !_fragmentsConfigurator->hadStripeWidthViolation())
    {
        // Some other, non-recoverable failure - propagate as-is.
        return status;
    }

    // A stripe boundary landed in the illegal (< 64px output) range - nudge to the nearest
    // legal ROI instead of rejecting outright; fall back to the original error if none is found.
    RegionOfInterest correctedUserRoi = userRoi;
    if (findNearestLegalRoi(userRoi, isCenteredZoom, correctedUserRoi, downscalerInputRoi, isFragmentsChanged) == StaticGraphStatus::SG_OK)
    {
        return StaticGraphStatus::SG_OK;
    }

    SG_LOG_ERROR("A stripe is below the minimum output width and no legal ROI was found near zoom %f pan %f tilt %f%s",
        userRoi.zoomFactor, userRoi.panFactor, userRoi.tiltFactor, isCenteredZoom ? " (centered)" : "");
    return status;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::applyUserRoi(const RegionOfInterest& userRoi, ResolutionRoi& downscalerInputRoi, bool& isFragmentsChanged)
{
    if (userRoi.fromInput == true)
    {
        if (userRoi.zoomFactor == 1 && userRoi.panFactor == 0)
        {
            auto cropRunKernel = _cropperRunKernel;
            _cropperRunKernel->resolution_info->input_crop.top = GRA_ROUND_DOWN(std::min(cropRunKernel->resolution_info->input_height - cropRunKernel->resolution_info->output_height - std::abs(std::min(0,_cropperRunKernel->resolution_history->input_crop.bottom)), std::max(0, static_cast<int32_t>(static_cast<int32_t>(cropRunKernel->resolution_history->input_height * _sensorVerticalScaling * userRoi.tiltFactor - _cropperRunKernel->resolution_history->input_crop.top)))), 2);
            _cropperRunKernel->resolution_info->input_crop.bottom = std::max(std::abs(_cropperRunKernel->resolution_history->input_crop.bottom), static_cast<int32_t>(cropRunKernel->resolution_info->input_height - cropRunKernel->resolution_info->output_height - _cropperRunKernel->resolution_info->input_crop.top));
            StaticGraphStatus ret = StaticGraphStatus::SG_OK;
            updateAfterRecalculation(ret, isFragmentsChanged);
            return ret;
        }
        else
        {
            SG_LOG_ERROR("ROI relative to input is supported only without zoom and pan (zoom %f pan %f)",
                userRoi.zoomFactor, userRoi.panFactor);
            return StaticGraphStatus::SG_ERROR;
        }
    }

    if (getDownscalerInputRoi(userRoi, downscalerInputRoi) != StaticGraphStatus::SG_OK)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    //
    // Step #2 Dynamic update according to this ROI
    //
    return updateRunKernelOfScalers(downscalerInputRoi, isFragmentsChanged);
}

StaticGraphStatus Gen2GraphResolutionConfigurator::findNearestLegalRoi(const RegionOfInterest& originalUserRoi, bool isCenteredZoom,
    RegionOfInterest& correctedUserRoi, ResolutionRoi& downscalerInputRoi, bool& isFragmentsChanged)
{
    double step = 0.0;
    if (computeMinimumSafePanStep(originalUserRoi.zoomFactor, step) != StaticGraphStatus::SG_OK)
    {
        step = 0.0;
    }
    if (step <= 0.0)
    {
        // b2i_ds_output may have no danger zone while an ESPA or output
        // cropper still produced a zero or negative stripe. Step by one
        // pre-TNR minimum stripe so the search can leave that boundary.
        uint32_t outputWidth = 0;
        if (_outputRunKernel != nullptr)
        {
            StaticGraphKernelRes* outputRes = _outputRunKernel->resolution_info != nullptr
                ? _outputRunKernel->resolution_info
                : _outputRunKernel->resolution_history;
            if (outputRes != nullptr)
            {
                outputWidth = outputRes->output_width;
            }
        }
        if (outputWidth == 0)
        {
            return StaticGraphStatus::SG_ERROR;
        }
        step = static_cast<double>(Gen2FragmentsConfigurator::MIN_STRIPE_WIDTH_BEFORE_TNR)
            / static_cast<double>(outputWidth);
    }

    static constexpr int kMaxAttemptsPerAxis = 8;
    static const double kSigns[2] = { -1.0, 1.0 };

    if (isCenteredZoom)
    {
        // Keep the ROI centered while adjusting zoom.
        for (int attempt = 1; attempt <= kMaxAttemptsPerAxis; attempt++)
        {
            const double delta = step * attempt;
            for (double sign : kSigns)
            {
                RegionOfInterest candidate = originalUserRoi;
                candidate.zoomFactor = originalUserRoi.zoomFactor + sign * delta;
                if (candidate.zoomFactor < 0.0 || candidate.zoomFactor > 1.0)
                {
                    continue;
                }

                candidate.panFactor = (1 - candidate.zoomFactor) / 2;
                candidate.tiltFactor = (1 - candidate.zoomFactor) / 2;
                if (applyUserRoi(candidate, downscalerInputRoi, isFragmentsChanged) == StaticGraphStatus::SG_OK)
                {
                    correctedUserRoi = candidate;
                    return StaticGraphStatus::SG_OK;
                }
            }
        }

        return StaticGraphStatus::SG_ERROR;
    }

    // In PTZ mode, preserve zoom and tilt so recovery does not change the field of view.
    // Find the closest legal pan on each side instead of moving by the full danger-zone width.
    static constexpr int kPanBinarySearchIterations = 20;
    auto findNearestLegalPanInDirection = [&](double sign, RegionOfInterest& nearestCandidate, double& distance) -> bool
    {
        RegionOfInterest legalCandidate = originalUserRoi;
        bool foundLegalCandidate = false;

        for (int attempt = 1; attempt <= kMaxAttemptsPerAxis; attempt++)
        {
            RegionOfInterest candidate = originalUserRoi;
            candidate.panFactor = originalUserRoi.panFactor + sign * step * attempt;
            if (candidate.panFactor < 0.0 || candidate.panFactor + candidate.zoomFactor > 1.0)
            {
                continue;
            }

            if (applyUserRoi(candidate, downscalerInputRoi, isFragmentsChanged) == StaticGraphStatus::SG_OK)
            {
                legalCandidate = candidate;
                foundLegalCandidate = true;
                break;
            }
        }

        if (!foundLegalCandidate)
        {
            return false;
        }

        double illegalPan = originalUserRoi.panFactor;
        double legalPan = legalCandidate.panFactor;
        for (int iteration = 0; iteration < kPanBinarySearchIterations; iteration++)
        {
            RegionOfInterest candidate = originalUserRoi;
            candidate.panFactor = (illegalPan + legalPan) / 2;
            if (applyUserRoi(candidate, downscalerInputRoi, isFragmentsChanged) == StaticGraphStatus::SG_OK)
            {
                legalPan = candidate.panFactor;
            }
            else
            {
                illegalPan = candidate.panFactor;
            }
        }

        nearestCandidate = originalUserRoi;
        nearestCandidate.panFactor = legalPan;
        distance = std::abs(legalPan - originalUserRoi.panFactor);
        return true;
    };

    RegionOfInterest lowerPanCandidate = originalUserRoi;
    RegionOfInterest higherPanCandidate = originalUserRoi;
    double lowerPanDistance = 0.0;
    double higherPanDistance = 0.0;
    bool foundLowerPan = findNearestLegalPanInDirection(-1.0, lowerPanCandidate, lowerPanDistance);
    bool foundHigherPan = findNearestLegalPanInDirection(1.0, higherPanCandidate, higherPanDistance);

    if (!foundLowerPan && !foundHigherPan)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    // Prefer increasing pan when both directions are equally close.
    correctedUserRoi = foundHigherPan && (!foundLowerPan || higherPanDistance <= lowerPanDistance)
        ? higherPanCandidate
        : lowerPanCandidate;

    if (applyUserRoi(correctedUserRoi, downscalerInputRoi, isFragmentsChanged) == StaticGraphStatus::SG_OK)
    {
        return StaticGraphStatus::SG_OK;
    }

    return StaticGraphStatus::SG_ERROR;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::getDownscalerInputRoi(const RegionOfInterest& userRoi, ResolutionRoi& downscalerInputRoi)
{
    if (_staticGraph == nullptr)
    {
        SG_LOG_ERROR("Static graph is null");
        return StaticGraphStatus::SG_ERROR;
    }

    if (userRoi.fromInput == true)
    {
        // Not supported
        SG_LOG_ERROR("ROI relative to input is not supported");
        return StaticGraphStatus::SG_ERROR;
    }

    // Use resolution history in case pipe output is not RCB (post processing kernel)
    StaticGraphKernelRes* outputRunKernelResolution = _outputRunKernel->resolution_history;
    if (_outputRunKernel->resolution_info != nullptr)
    {
        outputRunKernelResolution = _outputRunKernel->resolution_info;
    }

    uint32_t outputLeft = static_cast<uint32_t>(outputRunKernelResolution->output_width * userRoi.panFactor);
    uint32_t outputTop = static_cast<uint32_t>(outputRunKernelResolution->output_height * userRoi.tiltFactor);

    // Translate the ROI to input, using res hist of output
    ResolutionRoi pipeInputRoi;

    // _widthIn2OutScale and _heightIn2OutScale are relative to pipe input. History is relative to full sensor resolution
    double widthHistScale = _widthIn2OutScale / _sensorHorizontalScaling;
    double heightHistScale = _heightIn2OutScale / _sensorVerticalScaling;

    pipeInputRoi.left = static_cast<uint32_t>(outputLeft * widthHistScale + _originaHistoryOfOutput.left);
    pipeInputRoi.top = static_cast<uint32_t>(outputTop * heightHistScale + _originaHistoryOfOutput.top);

    // Translate ROI on input to ROI as input to downscaler
    double scaleWidth = static_cast<double>(_downscalerRunKernel->resolution_history->input_width
        - _downscalerRunKernel->resolution_history->input_crop.left - _downscalerRunKernel->resolution_history->input_crop.right) /
        _downscalerRunKernel->resolution_history->output_width;

    double scaleHeight = static_cast<double>(_downscalerRunKernel->resolution_history->input_height
        - _downscalerRunKernel->resolution_history->input_crop.top - _downscalerRunKernel->resolution_history->input_crop.bottom) /
        _downscalerRunKernel->resolution_history->output_height;

    downscalerInputRoi.left = GRA_ROUND_UP(static_cast<uint32_t>((pipeInputRoi.left - _downscalerRunKernel->resolution_history->input_crop.left) / scaleWidth), 2);
    downscalerInputRoi.top = GRA_ROUND_UP(static_cast<uint32_t>((pipeInputRoi.top - _downscalerRunKernel->resolution_history->input_crop.top) / scaleHeight), 2);

    // The ROI size depends only on the zoom factor. Truncating each edge separately would make it
    // change with pan/tilt, and the upscaler's whole-unit crop turns that into a visible zoom jump.
    const uint32_t dsOutputWidth = _downscalerRunKernel->resolution_history->output_width;
    const uint32_t dsOutputHeight = _downscalerRunKernel->resolution_history->output_height;

    const StaticGraphKernelResCrop& dsHistCrop = _downscalerRunKernel->resolution_history->input_crop;
    const double exactWidth = dsOutputWidth -
        ((1 - userRoi.zoomFactor) * outputRunKernelResolution->output_width * widthHistScale +
         _originaHistoryOfOutput.left + _originaHistoryOfOutput.right - dsHistCrop.left - dsHistCrop.right) / scaleWidth;
    const double exactHeight = dsOutputHeight -
        ((1 - userRoi.zoomFactor) * outputRunKernelResolution->output_height * heightHistScale +
         _originaHistoryOfOutput.top + _originaHistoryOfOutput.bottom - dsHistCrop.top - dsHistCrop.bottom) / scaleHeight;

    downscalerInputRoi.width = static_cast<uint32_t>(GRA_ROUND(exactWidth / 2)) * 2;
    downscalerInputRoi.height = static_cast<uint32_t>(GRA_ROUND(exactHeight / 2)) * 2;
    downscalerInputRoi.width = std::min(downscalerInputRoi.width, dsOutputWidth);
    downscalerInputRoi.height = std::min(downscalerInputRoi.height, dsOutputHeight);

    if (downscalerInputRoi.left + downscalerInputRoi.width > dsOutputWidth)
    {
        downscalerInputRoi.left = dsOutputWidth - downscalerInputRoi.width;
    }
    if (downscalerInputRoi.top + downscalerInputRoi.height > dsOutputHeight)
    {
        downscalerInputRoi.top = dsOutputHeight - downscalerInputRoi.height;
    }

    downscalerInputRoi.right = dsOutputWidth - downscalerInputRoi.left - downscalerInputRoi.width;
    downscalerInputRoi.bottom = dsOutputHeight - downscalerInputRoi.top - downscalerInputRoi.height;

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::updateRunKernelOfScalers(ResolutionRoi& roi, bool& isFragmentsChanged)
{
    StaticGraphStatus ret = StaticGraphStatus::SG_OK;

    if (_downscalerRunKernel == nullptr || _upscalerRunKernel == nullptr || _cropperRunKernel == nullptr)
    {
        SG_LOG_ERROR("Scaler run kernels are missing (downscaler %p upscaler %p cropper %p)",
            static_cast<void*>(_downscalerRunKernel), static_cast<void*>(_upscalerRunKernel), static_cast<void*>(_cropperRunKernel));
        return StaticGraphStatus::SG_ERROR;
    }

    uint32_t inputWidth = _downscalerRunKernel->resolution_info->input_width;
    uint32_t inputHeight = _downscalerRunKernel->resolution_info->input_height;

    uint32_t outputWidthCropper = _cropperRunKernel->resolution_info->output_width;
    uint32_t outputHeightCropper = _cropperRunKernel->resolution_info->output_height;

    uint32_t outputWidth = _upscalerRunKernel->resolution_info->output_width;
    uint32_t outputHeight = _upscalerRunKernel->resolution_info->output_height;

    StaticGraphKernelResCrop downscalerCropHist = _downscalerRunKernel->resolution_history->input_crop;

    // If ROI is larger than scaler's output resolution - we downscale
    if (roi.width >= outputWidth)
    {
        // Downsacler is active.
        // We keep upscaler's original configuration (bypass, only crop or upscale)
        // We need to add the upscaler's crop to DS ROI since US will crop from it
        ResolutionRoi downscalerRoi = roi;
        downscalerRoi.left = roi.left > static_cast<uint32_t>(_originalCropOfUpscaler.left) ? roi.left - _originalCropOfUpscaler.left : 0;
        downscalerRoi.right = roi.right > static_cast<uint32_t>(_originalCropOfUpscaler.right) ? roi.right - _originalCropOfUpscaler.right : 0;
        downscalerRoi.top = roi.top > static_cast<uint32_t>(_originalCropOfUpscaler.top) ? roi.top - _originalCropOfUpscaler.top : 0;
        downscalerRoi.bottom = roi.bottom > static_cast<uint32_t>(_originalCropOfUpscaler.bottom) ? roi.bottom - _originalCropOfUpscaler.bottom : 0;

        uint32_t dsOutputWidth = outputWidthCropper;
        uint32_t dsOutputHeight = outputHeightCropper;

        if (updateRunKernelDownScaler(_downscalerRunKernel, downscalerRoi, dsOutputWidth, dsOutputHeight) != StaticGraphStatus::SG_OK)
        {
            ret = StaticGraphStatus::SG_ERROR;
        }

        if (updateRunKernelCropper(_cropperRunKernel, downscalerRoi, _downscalerRunKernel, outputWidthCropper, outputHeightCropper) != StaticGraphStatus::SG_OK)
        {
            ret = StaticGraphStatus::SG_ERROR;
        }

        // Keep upscaler original configuration
        updateRunKernelUpScalerToOriginal(_upscalerRunKernel, outputWidthCropper, outputHeightCropper, outputWidth, outputHeight);
    }
    else
    {
        updateRunKernelPassThrough(_downscalerRunKernel, inputWidth, inputHeight);

        // Configure ESPA crop to output resolution (TNR ROI)
        if (updateRunKernelCropper(_cropperRunKernel, roi, _downscalerRunKernel, outputWidthCropper, outputHeightCropper) != StaticGraphStatus::SG_OK)
        {
            ret = StaticGraphStatus::SG_ERROR;
        }

        // Configure upscaler to crop from output resolution to ROI
        if (updateRunKernelUpScaler(_upscalerRunKernel, roi, _cropperRunKernel->resolution_info->input_crop,
            outputWidthCropper, outputHeightCropper, outputWidth, outputHeight) != StaticGraphStatus::SG_OK)
        {
            ret = StaticGraphStatus::SG_ERROR;
        }
    }

    updateAfterRecalculation(ret, isFragmentsChanged);

    return ret;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::updateRunKernelUpScalerToOriginal(StaticGraphRunKernel* runKernel,
    uint32_t inputWidth, uint32_t inputHeight, uint32_t outputWidth, uint32_t outputHeight)
{
    runKernel->resolution_info->input_width = inputWidth;
    runKernel->resolution_info->input_height = inputHeight;
    runKernel->resolution_info->output_width = outputWidth;
    runKernel->resolution_info->output_height = outputHeight;
    runKernel->resolution_info->input_crop = _originalCropOfUpscaler;

    return StaticGraphStatus::SG_OK;
}

void Gen2GraphResolutionConfigurator::updateAfterRecalculation(StaticGraphStatus& ret, bool& isFragmentsChanged)
{
    // Update resolution histories according to decisions made above
    if (updateRunKernelResolutionHistory(_cropperRunKernel, _downscalerRunKernel) != StaticGraphStatus::SG_OK)
    {
        ret = StaticGraphStatus::SG_ERROR;
    }

    if (updateRunKernelResolutionHistory(_upscalerRunKernel, _cropperRunKernel) != StaticGraphStatus::SG_OK)
    {
        ret = StaticGraphStatus::SG_ERROR;
    }

    postScalerUpdate();

    // Update resolution history for relevant kernels
    for (auto& runKernelForUpdate : _kernelsForUpdateAfterCropper)
    {
        // We update all histories according to our changes... assuming no more cropping from now on
        if (updateRunKernelResolutionHistory(runKernelForUpdate, _cropperRunKernel, false) != StaticGraphStatus::SG_OK)
        {
            ret = StaticGraphStatus::SG_ERROR;
        }
    }

    for (auto& runKernelForUpdate : _kernelsForUpdateAfterUpscaler)
    {
        // We update all histories according to our changes... assuming no more cropping from now on
        if (updateRunKernelResolutionHistory(runKernelForUpdate, _upscalerRunKernel, false) != StaticGraphStatus::SG_OK)
        {
            ret = StaticGraphStatus::SG_ERROR;
        }
    }

    // After resolution history was updated, re-configure SAP devices to get the correct FOV
    // We do not change the sap feeders configuration, only update the crop & scale of smurfs
    for (auto& smurfInfo : _smurfKernels)
    {
        if (updateRunKernelSmurf(smurfInfo) != StaticGraphStatus::SG_OK)
        {
            ret = StaticGraphStatus::SG_ERROR;
        }
    }

    if (ret == StaticGraphStatus::SG_OK)
    {
        ret = SanityCheck();
    }

    if (ret == StaticGraphStatus::SG_OK)
    {
        ret = doFragmentsUpdate(isFragmentsChanged);
    }
}

StaticGraphStatus Gen2GraphResolutionConfigurator::updateRunKernelDownScaler(StaticGraphRunKernel* runKernel, ResolutionRoi& roi,
    uint32_t& outputWidth, uint32_t& outputHeight)
{
    StaticGraphStatus ret = StaticGraphStatus::SG_OK;

    if (_isFragments == false)
    {
        // No fragments, crop to ROI and downscale to output resolution
        runKernel->resolution_info->output_width = outputWidth;
        runKernel->resolution_info->output_height = outputHeight;

        runKernel->resolution_info->input_crop.left = roi.left;
        runKernel->resolution_info->input_crop.right = roi.right;
        runKernel->resolution_info->input_crop.top = roi.top;
        runKernel->resolution_info->input_crop.bottom = roi.bottom;
    }
    else
    {
        // Fragments, leave the crop to espa crop, configure according to desired scale factor
        // Since ESPA can only crop, make sure new output sizes are larger or equal to requested sizes
        auto resInfo = runKernel->resolution_info;

        // If we have frgments, downscaler cannot perform left cropping
        auto scaleFactorW = static_cast<double>(roi.width) / outputWidth;
        auto scaleFactorH = static_cast<double>(roi.height) / outputHeight;
        auto scaleFactor = std::max(scaleFactorW, scaleFactorH);

        runKernel->resolution_info->input_crop = _originalCropOfDownScaler;

        runKernel->resolution_info->output_width = std::max(outputWidth,
            GRA_ROUND_UP(static_cast<uint32_t>(ceil(static_cast<double>(resInfo->input_width - resInfo->input_crop.left - resInfo->input_crop.right) / scaleFactor)), 4));
        runKernel->resolution_info->output_height = std::max(outputHeight,
            GRA_ROUND_UP(static_cast<uint32_t>(ceil(static_cast<double>(resInfo->input_height - resInfo->input_crop.top - resInfo->input_crop.bottom) / scaleFactor)), 2));

        outputWidth = runKernel->resolution_info->output_width;
        outputHeight = runKernel->resolution_info->output_height;
    }

    return ret;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::updateRunKernelCropper(StaticGraphRunKernel* runKernel, ResolutionRoi& roi,
    StaticGraphRunKernel* downscalerRunKernel,
    uint32_t outputWidth, uint32_t outputHeight)
{
    StaticGraphKernelRes* downscalerResInfo = downscalerRunKernel->resolution_info;
    StaticGraphKernelRes* downscalerResHist = downscalerRunKernel->resolution_history;

    runKernel->resolution_info->input_width = downscalerResInfo->output_width;
    runKernel->resolution_info->input_height = downscalerResInfo->output_height;

    runKernel->resolution_info->output_width = outputWidth;
    runKernel->resolution_info->output_height = outputHeight;

    // Configure to crop the required amount.
    int32_t totalHorizontalCrop = runKernel->resolution_info->input_width - outputWidth;

    if (totalHorizontalCrop > 0)
    {
        // Now crop to TNR size if any more cropping is required, according to the required ROI
        uint32_t cropLeft = roi.left;
        uint32_t cropRight = roi.right;

        double scale = static_cast<double>(downscalerResInfo->output_width) /
            (downscalerResInfo->input_width - downscalerResInfo->input_crop.left - downscalerResInfo->input_crop.right);

        if (downscalerResInfo->input_crop.right > 0)
        {
            cropRight -= GRA_ROUND_UP(static_cast<uint32_t>(downscalerResInfo->input_crop.right * scale), 2);
        }

        // Check if we have more padding on the right that was originally removed by DS but now it is not removed
        uint32_t paddingToRemove = 0;
        int32_t histPadRight = static_cast<int32_t>(-downscalerResHist->input_crop.right * _sensorHorizontalScaling);
        if (downscalerResHist->input_crop.right < 0 &&
            downscalerResInfo->input_crop.right < histPadRight &&
            _originalCropOfDownScaler.right > 0)
        {
            paddingToRemove = histPadRight - downscalerResInfo->input_crop.right;
            paddingToRemove = GRA_ROUND_UP(static_cast<uint32_t>(paddingToRemove * scale), 2);
            totalHorizontalCrop -= paddingToRemove;
        }

        // Remove origianl ESPA cropping from left and right, in order to calulate the proportions.
        // (The original ESPA cropping is inside the roi.left right so we expect it to always be larger)
        cropLeft -= _originalCropOfCropper.left;
        cropRight -= _originalCropOfCropper.right;
        totalHorizontalCrop -= (_originalCropOfCropper.left + _originalCropOfCropper.right);

        // Calculate the crop after downscale, relatively to the desired crop before the downscale
        cropLeft = (cropLeft + cropRight - paddingToRemove) == 0 ? 0 :
            GRA_ROUND_DOWN(static_cast<int32_t>(GRA_ROUND(static_cast<double>(cropLeft) / (cropLeft + cropRight - paddingToRemove) * (totalHorizontalCrop))), 2);

        runKernel->resolution_info->input_crop.left = _originalCropOfCropper.left + cropLeft;
        runKernel->resolution_info->input_crop.right = _originalCropOfCropper.right + (totalHorizontalCrop - cropLeft) + paddingToRemove;

        if (roi.left < static_cast<uint32_t>(runKernel->resolution_info->input_crop.left))
        {
            runKernel->resolution_info->input_crop.right += (runKernel->resolution_info->input_crop.left - roi.left);
            runKernel->resolution_info->input_crop.left = roi.left;
        }
        if (roi.right < static_cast<uint32_t>(runKernel->resolution_info->input_crop.right))
        {
            runKernel->resolution_info->input_crop.left += (runKernel->resolution_info->input_crop.right - roi.right);
            runKernel->resolution_info->input_crop.right = roi.right;
        }
    }
    else
    {
        runKernel->resolution_info->input_crop.left = 0;
        runKernel->resolution_info->input_crop.right = 0;
    }

    int32_t totalVerticalCrop = runKernel->resolution_info->input_height - outputHeight;

    if (totalVerticalCrop > 0)
    {
        // Now crop to TNR size if any more cropping is required, according to the required ROI
        uint32_t cropTop = roi.top;
        uint32_t cropBottom = roi.bottom;

        double scale = static_cast<double>(downscalerResInfo->output_height) /
            (downscalerResInfo->input_height - downscalerResInfo->input_crop.top - downscalerResInfo->input_crop.bottom);

        if (downscalerResInfo->input_crop.bottom > 0)
        {
            cropBottom -= GRA_ROUND_UP(static_cast<uint32_t>(downscalerResInfo->input_crop.bottom * scale), 2);
        }

        // Check if we have more padding on the bottom that was not removed by DS
        uint32_t paddingToRemove = 0;
        int32_t histPadBottom = static_cast<int32_t>(-downscalerResHist->input_crop.bottom * _sensorVerticalScaling);
        if (downscalerResHist->input_crop.bottom < 0 &&
            downscalerResInfo->input_crop.bottom < histPadBottom &&
            _originalCropOfDownScaler.bottom > 0)
        {
            paddingToRemove = histPadBottom - downscalerResInfo->input_crop.bottom;
            paddingToRemove = GRA_ROUND_UP(static_cast<uint32_t>(paddingToRemove * scale), 2);
            totalVerticalCrop -= paddingToRemove;
        }

        // Remove origianl ESPA cropping from top and bottom, in order to calulate the proportions.
        // (The original ESPA cropping is inside the roi.top and bottom so we expect it to always be larger)
        cropTop -= _originalCropOfCropper.top;
        cropBottom -= _originalCropOfCropper.bottom;
        totalVerticalCrop -= (_originalCropOfCropper.top + _originalCropOfCropper.bottom);

        // Calculate the crop after downscale, relatively to the desired crop before the downscale
        cropTop = (cropTop + cropBottom - paddingToRemove) == 0 ? 0 :
            GRA_ROUND_DOWN(static_cast<int32_t>(GRA_ROUND(static_cast<double>(cropTop) / (cropTop + cropBottom - paddingToRemove) * (totalVerticalCrop))), 2);

        runKernel->resolution_info->input_crop.top = _originalCropOfCropper.top + cropTop;
        runKernel->resolution_info->input_crop.bottom = _originalCropOfCropper.bottom + (totalVerticalCrop - cropTop) + paddingToRemove;

        if (roi.top < static_cast<uint32_t>(runKernel->resolution_info->input_crop.top))
        {
            runKernel->resolution_info->input_crop.bottom += (runKernel->resolution_info->input_crop.top - roi.top);
            runKernel->resolution_info->input_crop.top = roi.top;
        }
        if (roi.bottom < static_cast<uint32_t>(runKernel->resolution_info->input_crop.bottom))
        {
            runKernel->resolution_info->input_crop.top += (runKernel->resolution_info->input_crop.bottom - roi.bottom);
            runKernel->resolution_info->input_crop.bottom = roi.bottom;
        }
    }
    else
    {
        runKernel->resolution_info->input_crop.top = 0;
        runKernel->resolution_info->input_crop.bottom = 0;
    }

#ifdef STATIC_GRAPH_USE_IA_LEGACY_TYPES
    // Update the left crop in striping system api. Currently assuming one stripe
    if (runKernel->system_api.size != ((GRA_ROUND_UP(sizeof(SystemApiRecordHeader), 4)) + (sizeof(StaticGraphKernelSystemApiIoBuffer))))
    {
        SG_LOG_ERROR("Kernel %u system API size %u does not match io_buffer system API",
            runKernel->kernel_uuid, static_cast<uint32_t>(runKernel->system_api.size));
        return StaticGraphStatus::SG_ERROR;
    }
#endif

    auto systemApiHeader = static_cast<SystemApiRecordHeader*>(runKernel->system_api.data);
    if (systemApiHeader->systemApiUuid != GraphResolutionConfiguratorHelper::getRunKernelIoBufferSystemApiUuid())
    {
        SG_LOG_ERROR("Kernel %u system API uuid %u is not the io_buffer system API",
            runKernel->kernel_uuid, static_cast<uint32_t>(systemApiHeader->systemApiUuid));
        return StaticGraphStatus::SG_ERROR;
    }

    // The following will update the system API for single stripe. In case there are additional stripes system API will
    // be configured by FrgamentsConfigurator.
    StaticGraphKernelSystemApiIoBuffer* systemApi = reinterpret_cast<StaticGraphKernelSystemApiIoBuffer*>
        (static_cast<int8_t*>(runKernel->system_api.data) + GRA_ROUND_UP(sizeof(SystemApiRecordHeader), 4));

    systemApi->x_output_offset_per_stripe[0] = runKernel->resolution_info->input_crop.left;

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::updateRunKernelSmurf(SmurfKernelInfo* smurfInfo)
{
    StaticGraphStatus ret = StaticGraphStatus::SG_OK;

    auto resInfo = smurfInfo->_smurfRunKernel->resolution_info;
    if (resInfo->input_width == 0 || resInfo->input_height == 0)
    {
        return StaticGraphStatus::SG_OK;
    }

    // We need to update smurf's output crop according to device's new crop history
    StaticGraphKernelRes* deviceResHist = smurfInfo->_deviceRunKernel->resolution_history;
    StaticGraphKernelRes* smurfResHist = smurfInfo->_smurfRunKernel->resolution_history;
    if (deviceResHist == nullptr || smurfResHist == nullptr)
    {
        // TODO log error
        return StaticGraphStatus::SG_ERROR;
    }

    //
    // Smurf's history input crop is the sensor area that the smurf input (feeder output) covers, and it does not change
    // since feeders are not reconfigured. New crop is the distance from that area to the device's new area, translated
    // from sensor to device units.
    //

    // Sensor pixels per device pixel
    double newInputToDeviceFactor = std::min(
        static_cast<double>(deviceResHist->input_width - deviceResHist->input_crop.left - deviceResHist->input_crop.right) /
        deviceResHist->output_width,
        static_cast<double>(deviceResHist->input_height - deviceResHist->input_crop.top - deviceResHist->input_crop.bottom) /
        deviceResHist->output_height);

    double newCropLeft = (deviceResHist->input_crop.left - smurfResHist->input_crop.left) / newInputToDeviceFactor;
    double newCropRight = (deviceResHist->input_crop.right - smurfResHist->input_crop.right) / newInputToDeviceFactor;
    double newCropTop = (deviceResHist->input_crop.top - smurfResHist->input_crop.top) / newInputToDeviceFactor;
    double newCropBottom = (deviceResHist->input_crop.bottom - smurfResHist->input_crop.bottom) / newInputToDeviceFactor;

    smurfInfo->_smurfRunKernel->resolution_info->output_crop.left = static_cast<int32_t>(newCropLeft);
    smurfInfo->_smurfRunKernel->resolution_info->output_crop.right = static_cast<int32_t>(newCropRight);
    smurfInfo->_smurfRunKernel->resolution_info->output_crop.top = static_cast<int32_t>(newCropTop);
    smurfInfo->_smurfRunKernel->resolution_info->output_crop.bottom = static_cast<int32_t>(newCropBottom);

    return ret;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::SanityCheck()
{
    // Resolution hist output must be same as info input
    if (_downscalerRunKernel->resolution_info->input_width != _downscalerRunKernel->resolution_history->output_width ||
        _downscalerRunKernel->resolution_info->input_height != _downscalerRunKernel->resolution_history->output_height ||

        _upscalerRunKernel->resolution_info->input_width != _upscalerRunKernel->resolution_history->output_width ||
        _upscalerRunKernel->resolution_info->input_height != _upscalerRunKernel->resolution_history->output_height ||

        _cropperRunKernel->resolution_info->input_width != _cropperRunKernel->resolution_history->output_width ||
        _cropperRunKernel->resolution_info->input_height != _cropperRunKernel->resolution_history->output_height)
    {
        SG_LOG_ERROR("Scaler input resolution does not match its resolution history output");
        return StaticGraphStatus::SG_ERROR;
    }

    // Resolution consistency
    if (_downscalerRunKernel->resolution_info->output_width != _cropperRunKernel->resolution_info->input_width ||
        _downscalerRunKernel->resolution_info->output_height != _cropperRunKernel->resolution_info->input_height ||

        _cropperRunKernel->resolution_info->output_width != _upscalerRunKernel->resolution_info->input_width ||
        _cropperRunKernel->resolution_info->output_height != _upscalerRunKernel->resolution_info->input_height)
    {
        SG_LOG_ERROR("Resolutions are not consistent: downscaler out %dx%d, cropper in %dx%d out %dx%d, upscaler in %dx%d",
            _downscalerRunKernel->resolution_info->output_width, _downscalerRunKernel->resolution_info->output_height,
            _cropperRunKernel->resolution_info->input_width, _cropperRunKernel->resolution_info->input_height,
            _cropperRunKernel->resolution_info->output_width, _cropperRunKernel->resolution_info->output_height,
            _upscalerRunKernel->resolution_info->input_width, _upscalerRunKernel->resolution_info->input_height);
        return StaticGraphStatus::SG_ERROR;
    }

    // Cropping values

    if (SanityCheckCrop(&_downscalerRunKernel->resolution_info->input_crop) == StaticGraphStatus::SG_ERROR ||
        SanityCheckCrop(&_upscalerRunKernel->resolution_info->input_crop) == StaticGraphStatus::SG_ERROR ||
        SanityCheckCrop(&_cropperRunKernel->resolution_info->input_crop) == StaticGraphStatus::SG_ERROR)
    {
        SG_LOG_ERROR("A scaler crop is negative or odd: downscaler l %d r %d t %d b %d, upscaler l %d r %d t %d b %d, cropper l %d r %d t %d b %d",
            _downscalerRunKernel->resolution_info->input_crop.left, _downscalerRunKernel->resolution_info->input_crop.right,
            _downscalerRunKernel->resolution_info->input_crop.top, _downscalerRunKernel->resolution_info->input_crop.bottom,
            _upscalerRunKernel->resolution_info->input_crop.left, _upscalerRunKernel->resolution_info->input_crop.right,
            _upscalerRunKernel->resolution_info->input_crop.top, _upscalerRunKernel->resolution_info->input_crop.bottom,
            _cropperRunKernel->resolution_info->input_crop.left, _cropperRunKernel->resolution_info->input_crop.right,
            _cropperRunKernel->resolution_info->input_crop.top, _cropperRunKernel->resolution_info->input_crop.bottom);
        return StaticGraphStatus::SG_ERROR;
    }

    // Make sure DS is actually down scaling
    int32_t widthAfterCrop = _downscalerRunKernel->resolution_info->input_width - _downscalerRunKernel->resolution_info->input_crop.left - _downscalerRunKernel->resolution_info->input_crop.right;
    int32_t heightAfterCrop = _downscalerRunKernel->resolution_info->input_height - _downscalerRunKernel->resolution_info->input_crop.top - _downscalerRunKernel->resolution_info->input_crop.bottom;

    if (widthAfterCrop < 0 || widthAfterCrop < _downscalerRunKernel->resolution_info->output_width ||
        heightAfterCrop < 0 || heightAfterCrop < _downscalerRunKernel->resolution_info->output_height ||
        static_cast<double>(widthAfterCrop) / _downscalerRunKernel->resolution_info->output_width > 16)
    {
        SG_LOG_ERROR("Downscaler is not downscaling by 1 to 16: %dx%d after crop to %dx%d",
            widthAfterCrop, heightAfterCrop,
            _downscalerRunKernel->resolution_info->output_width, _downscalerRunKernel->resolution_info->output_height);
        return StaticGraphStatus::SG_ERROR;
    }

    // Make sure US is actually up scaling
    widthAfterCrop = _upscalerRunKernel->resolution_info->input_width - _upscalerRunKernel->resolution_info->input_crop.left - _upscalerRunKernel->resolution_info->input_crop.right;
    heightAfterCrop = _upscalerRunKernel->resolution_info->input_height - _upscalerRunKernel->resolution_info->input_crop.top - _upscalerRunKernel->resolution_info->input_crop.bottom;

    if (widthAfterCrop < 0 || widthAfterCrop > _upscalerRunKernel->resolution_info->output_width ||
        heightAfterCrop < 0 || heightAfterCrop > _upscalerRunKernel->resolution_info->output_height ||
        static_cast<double>(_upscalerRunKernel->resolution_info->output_width) / widthAfterCrop > 16)
    {
        SG_LOG_ERROR("Upscaler is not upscaling by 1 to 16: %dx%d after crop to %dx%d",
            widthAfterCrop, heightAfterCrop,
            _upscalerRunKernel->resolution_info->output_width, _upscalerRunKernel->resolution_info->output_height);
        return StaticGraphStatus::SG_ERROR;
    }

    // Validate upscaler scale ratio constraints
    if (enforceUpscalerAspectRatioConstraints() &&
        static_cast<double>(widthAfterCrop) / _upscalerRunKernel->resolution_info->output_width !=
        static_cast<double>(heightAfterCrop) / _upscalerRunKernel->resolution_info->output_height)
    {
        SG_LOG_ERROR("Upscaler width and height ratios differ: %dx%d after crop to %dx%d",
            widthAfterCrop, heightAfterCrop,
            _upscalerRunKernel->resolution_info->output_width, _upscalerRunKernel->resolution_info->output_height);
        return StaticGraphStatus::SG_ERROR;
    }

    // Make sure cropper is actually cropping
    widthAfterCrop = _cropperRunKernel->resolution_info->input_width - _cropperRunKernel->resolution_info->input_crop.left - _cropperRunKernel->resolution_info->input_crop.right;
    heightAfterCrop = _cropperRunKernel->resolution_info->input_height - _cropperRunKernel->resolution_info->input_crop.top - _cropperRunKernel->resolution_info->input_crop.bottom;

    if (widthAfterCrop < 0 || widthAfterCrop != _cropperRunKernel->resolution_info->output_width ||
        heightAfterCrop < 0 || heightAfterCrop != _cropperRunKernel->resolution_info->output_height)
    {
        SG_LOG_ERROR("Cropper output %dx%d does not match its input after crop %dx%d",
            _cropperRunKernel->resolution_info->output_width, _cropperRunKernel->resolution_info->output_height,
            widthAfterCrop, heightAfterCrop);
        return StaticGraphStatus::SG_ERROR;
    }

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::SanityCheckCrop(StaticGraphKernelResCrop* crop)
{
    if (crop->top < 0 || crop->bottom < 0 || crop->left < 0 || crop->right < 0 ||
        crop->top & 1 || crop->bottom & 1 || crop->left & 1 || crop->right & 1)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::getInputRoiForOutput(const ResolutionRoi& roi, HwSink hwSink, SensorRoi& sensorRoi)
{
    if (_staticGraph == nullptr)
    {
        SG_LOG_ERROR("Static graph is null");
        return StaticGraphStatus::SG_ERROR;
    }

    int32_t graphId;
    _staticGraph->getGraphId(&graphId);

    GraphTopology* graphTopology = nullptr;
    _staticGraph->getGraphTopology(&graphTopology);

    GraphLink** links = graphTopology->links;

    auto kernelUuid = GraphResolutionConfiguratorHelper::getRunKernelUuidOfOutput(hwSink, graphId, links);

    StaticGraphRunKernel* outputRunKernel;
    if (initRunKernelOfOutput(kernelUuid, outputRunKernel) != StaticGraphStatus::SG_OK)
    {
        SG_LOG_ERROR("Output run kernel %u of HW sink %d was not found on an active link", kernelUuid, static_cast<int>(hwSink));
        return StaticGraphStatus::SG_ERROR;
    }
    if (outputRunKernel == nullptr)
    {
        SG_LOG_ERROR("Output run kernel %u is missing", kernelUuid);
        return StaticGraphStatus::SG_ERROR;
    }

    // We want to calculate the scaling ratio without taking any cropping into consideration
    double widthIn2OutScale = static_cast<double>(outputRunKernel->resolution_history->input_width -
        outputRunKernel->resolution_history->input_crop.left -
        outputRunKernel->resolution_history->input_crop.right) / outputRunKernel->resolution_history->output_width;

    double heightIn2OutScale = static_cast<double>(outputRunKernel->resolution_history->input_height -
        outputRunKernel->resolution_history->input_crop.top -
        outputRunKernel->resolution_history->input_crop.bottom) / outputRunKernel->resolution_history->output_height;

    StaticGraphKernelResCrop outputCropHist = outputRunKernel->resolution_history->input_crop;
    StaticGraphKernelResCrop outputCrop = { 0,0,0,0 };
    if (outputRunKernel->resolution_info != nullptr)
    {
        outputCrop = outputRunKernel->resolution_info->input_crop;

        // Translate crop to sensor units, w/out this kernel's scaling since input crop is done before scaling.
        outputCrop.left = static_cast<int32_t>(outputCrop.left * widthIn2OutScale);
        outputCrop.right = static_cast<int32_t>(outputCrop.right * widthIn2OutScale);
        outputCrop.top = static_cast<int32_t>(outputCrop.top * heightIn2OutScale);
        outputCrop.bottom = static_cast<int32_t>(outputCrop.bottom * heightIn2OutScale);

        widthIn2OutScale *= static_cast<double>(outputRunKernel->resolution_info->input_width -
            outputRunKernel->resolution_info->input_crop.left -
            outputRunKernel->resolution_info->input_crop.right) / outputRunKernel->resolution_info->output_width;

        heightIn2OutScale *= static_cast<double>(outputRunKernel->resolution_info->input_height -
            outputRunKernel->resolution_info->input_crop.top -
            outputRunKernel->resolution_info->input_crop.bottom) / outputRunKernel->resolution_info->output_height;
    }

    // Now remove any scaling done by sensor itself
    widthIn2OutScale *= _sensorHorizontalScaling;
    heightIn2OutScale *= _sensorVerticalScaling;

    // outputCrop was computed at history-level scale (before sensor scale); bring it into sensor space now
    outputCrop.left = static_cast<int32_t>(outputCrop.left * _sensorHorizontalScaling);
    outputCrop.right = static_cast<int32_t>(outputCrop.right * _sensorHorizontalScaling);
    outputCrop.top = static_cast<int32_t>(outputCrop.top * _sensorVerticalScaling);
    outputCrop.bottom = static_cast<int32_t>(outputCrop.bottom * _sensorVerticalScaling);

    if ((outputCropHist.left < _sensorHorizontalCropLeft) ||
        (outputCropHist.right < _sensorHorizontalCropRight) ||
        (outputCropHist.top < _sensorVerticalCropTop) ||
        (outputCropHist.bottom < _sensorVerticalCropBottom)) {
        SG_LOG_ERROR("Output crop history (l %d r %d t %d b %d) is smaller than the sensor crop",
            outputCropHist.left, outputCropHist.right, outputCropHist.top, outputCropHist.bottom);
        return StaticGraphStatus::SG_ERROR;
    }

    // Translate to ROI on input
    sensorRoi.width = GRA_ROUND_UP(static_cast<uint32_t>(roi.width * widthIn2OutScale), 2);
    sensorRoi.height = GRA_ROUND_UP(static_cast<uint32_t>(roi.height * heightIn2OutScale), 2);
    sensorRoi.cropLeft = GRA_ROUND_UP(static_cast<uint32_t>((roi.left * widthIn2OutScale) + ((outputCropHist.left - _sensorHorizontalCropLeft) * _sensorHorizontalScaling) + outputCrop.left), 2);
    sensorRoi.cropRight = GRA_ROUND_UP(static_cast<uint32_t>((roi.right * widthIn2OutScale) + ((outputCropHist.right - _sensorHorizontalCropRight) * _sensorHorizontalScaling) + outputCrop.right), 2);
    sensorRoi.cropTop = GRA_ROUND_UP(static_cast<uint32_t>((roi.top * heightIn2OutScale) + ((outputCropHist.top - _sensorVerticalCropTop) * _sensorVerticalScaling) + outputCrop.top), 2);
    sensorRoi.cropBottom = GRA_ROUND_UP(static_cast<uint32_t>((roi.bottom * heightIn2OutScale) + ((outputCropHist.bottom - _sensorVerticalCropBottom) * _sensorVerticalScaling) + outputCrop.bottom), 2);

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::getStatsRoiFromInputRoi(const SensorRoi& inputRoi, ResolutionRoi& statsRoi, uint32_t& statsWidth, uint32_t& statsHeight)
{
    int32_t graphId;
    _staticGraph->getGraphId(&graphId);

    GraphTopology* graphTopology = nullptr;
    _staticGraph->getGraphTopology(&graphTopology);

    GraphLink** links = graphTopology->links;

    auto kernelUuid = GraphResolutionConfiguratorHelper::getRunKernelUuidOfOutput(HwSink::AeOutSink, graphId, links);
    StaticGraphRunKernel* aeRunKernel;
    if (initRunKernel(kernelUuid, aeRunKernel) != StaticGraphStatus::SG_OK)
    {
        SG_LOG_ERROR("AE output run kernel %u was not found", kernelUuid);
        return StaticGraphStatus::SG_ERROR;
    }

    StaticGraphKernelResCrop aeCropHist = aeRunKernel->resolution_history->input_crop;

    // Compute stat ROI relative to sensor roi

    SensorRoi pixelArrayRoi = inputRoi;
    undoSensorCropandScale(pixelArrayRoi);

    statsWidth = aeRunKernel->resolution_history->output_width;
    statsHeight = aeRunKernel->resolution_history->output_height;

    double widthIn2OutScale = static_cast<double>(aeRunKernel->resolution_history->output_width) /
        (aeRunKernel->resolution_history->input_width - aeCropHist.left - aeCropHist.right);

    double heightIn2OutScale = static_cast<double>(aeRunKernel->resolution_history->output_height) /
        (aeRunKernel->resolution_history->input_height - aeCropHist.top - aeCropHist.bottom);

    statsRoi.width = GRA_ROUND_UP(static_cast<uint32_t>(pixelArrayRoi.width * widthIn2OutScale), 2);
    statsRoi.height = GRA_ROUND_UP(static_cast<uint32_t>(pixelArrayRoi.height * heightIn2OutScale), 2);
    statsRoi.left = GRA_ROUND_UP(static_cast<uint32_t>(std::max(0.0, (static_cast<double>(pixelArrayRoi.cropLeft) - aeCropHist.left) * widthIn2OutScale)), 2);
    statsRoi.right = GRA_ROUND_UP(static_cast<uint32_t>(std::max(0.0, (static_cast<double>(pixelArrayRoi.cropRight) - aeCropHist.right) * widthIn2OutScale)), 2);
    statsRoi.top = GRA_ROUND_UP(static_cast<uint32_t>(std::max(0.0, (static_cast<double>(pixelArrayRoi.cropTop) - aeCropHist.top) * heightIn2OutScale)), 2);
    statsRoi.bottom = GRA_ROUND_UP(static_cast<uint32_t>(std::max(0.0, (static_cast<double>(pixelArrayRoi.cropBottom) - aeCropHist.bottom) * heightIn2OutScale)), 2);

    return StaticGraphStatus::SG_OK;
}

StaticGraphStatus Gen2GraphResolutionConfigurator::getOutputResolution(const HwSink hwSink, uint32_t& outputWidth, uint32_t& outputHeight)
{
    if (_staticGraph == nullptr)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    int32_t graphId;
    _staticGraph->getGraphId(&graphId);

    GraphTopology* graphTopology = nullptr;
    _staticGraph->getGraphTopology(&graphTopology);

    GraphLink** links = graphTopology->links;

    auto kernelUuid = GraphResolutionConfiguratorHelper::getRunKernelUuidOfOutput(hwSink, graphId, links);

    StaticGraphRunKernel* outputRunKernel;
    if (initRunKernelOfOutput(kernelUuid, outputRunKernel) != StaticGraphStatus::SG_OK)
    {
        return StaticGraphStatus::SG_ERROR;
    }

    return getRunKernelOutputResolution(outputRunKernel, outputWidth, outputHeight);
}

#if SUPPORT_HISTORY_CHANGE_BASED_ON_GRAPH == 0
//
//      IPU 8 (unique methods only)
//

Ipu8GraphResolutionConfigurator::Ipu8GraphResolutionConfigurator(IStaticGraphConfig* staticGraph) : Gen2GraphResolutionConfigurator(staticGraph)
{
    if (_staticGraph == nullptr)
    {
        return;
    }

    // Find crop steps for zoom using upscaler
    uint32_t outputWidth = _upscalerRunKernel->resolution_info->output_width;
    uint32_t outputHeight = _upscalerRunKernel->resolution_info->output_height;

    for (_upscalerStepH = 1; _upscalerStepH < outputHeight / 2; _upscalerStepH++)
    {
        double horStep = static_cast<double>(_upscalerStepH) * outputWidth / 2 / outputHeight;
        if (floor((horStep)) == horStep)
        {
            _upscalerStepW = static_cast<uint32_t>(horStep) * 2;
            break;
        }
    }

    _upscalerStepW *= 2;
    _upscalerStepH *= 2;

    if (_isFragments == true)
    {
        // Due to upscaler constraints, we should avoid having too many units.
        // Number of pixels that cannot be used when upscaling a stripe may be up to ~ 2*units
        // For details: https://hsdes.intel.com/appstore/article-one/#/article/15018342122
        // This affects the number of possible zoom steps, but for large resolutions it is OK to enlarge the step
        while (outputWidth / _upscalerStepW > 70)
        {
            _upscalerStepW *= 2;
            _upscalerStepH *= 2;
        }
    }

    // We configure the fragments that were provided even if the required number of fragments is 0.
    // This is done since some configuration decisions are made according to these theoretical fragments,
    // in order to have bit-match results when fragments are disabled.
    uint8_t numberOfFragmentsProvided = GetNumberOfProvidedFragments();

    if (_node != nullptr && numberOfFragmentsProvided > 1)
    {
        _fragmentsConfigurator = createFragmentsConfigurator(_staticGraph, _node, numberOfFragmentsProvided);
    }
}

Ipu8GraphResolutionConfigurator::~Ipu8GraphResolutionConfigurator()
{
}

#if SUPPORT_FRAGMENTS == 1
Gen2FragmentsConfigurator* Ipu8GraphResolutionConfigurator::createFragmentsConfigurator(IStaticGraphConfig* staticGraph, OuterNode* node, uint8_t numberOfFragments)
{
    return new Ipu8FragmentsConfigurator(staticGraph, node, numberOfFragments);
}
#endif

StaticGraphStatus Ipu8GraphResolutionConfigurator::updateRunKernelUpScaler(StaticGraphRunKernel* runKernel, ResolutionRoi& roi, StaticGraphKernelResCrop& cropperKernelCrop,
    uint32_t inputWidth, uint32_t inputHeight, uint32_t outputWidth, uint32_t outputHeight)
{
    StaticGraphStatus ret = StaticGraphStatus::SG_OK;

    runKernel->resolution_info->input_width = inputWidth;
    runKernel->resolution_info->input_height = inputHeight;
    runKernel->resolution_info->output_width = outputWidth;
    runKernel->resolution_info->output_height = outputHeight;

    // How much cropping is left for the upscaler to do after the cropper?
    uint32_t totalCropW = roi.left + roi.right - cropperKernelCrop.left - cropperKernelCrop.right - _originalCropOfUpscaler.left - _originalCropOfUpscaler.right;
    uint32_t totalCropH = roi.top + roi.bottom - cropperKernelCrop.top - cropperKernelCrop.bottom - _originalCropOfUpscaler.top - _originalCropOfUpscaler.bottom;

    // Cropping must be done in units of stepW x stepH.
    // How many units of stepW x stepH should we crop?
    uint32_t unitsW = GRA_ROUND_DOWN(totalCropW, _upscalerStepW) / _upscalerStepW;
    uint32_t unitsH = GRA_ROUND_DOWN(totalCropH, _upscalerStepH) / _upscalerStepH;

    uint32_t units = unitsW < unitsH ? unitsW : unitsH;

    // Cannot scale more than x16. If required, we crop less instead (keep a larger ROI
    // remaining for the upscaler)
    const uint32_t ia_pal_isp_upscaler_1_0__scaling_ratio__min = 4096;
    const uint32_t max_upscaling = (1 << SCALE_PREC) / ia_pal_isp_upscaler_1_0__scaling_ratio__min;

    uint32_t minRemainingWidth = GRA_ROUND_UP(outputWidth, max_upscaling) / max_upscaling;
    uint32_t minRemainingHeight = GRA_ROUND_UP(outputHeight, max_upscaling) / max_upscaling;

    uint32_t maxCropAllowedW = inputWidth > minRemainingWidth ? inputWidth - minRemainingWidth : 0;
    uint32_t maxCropAllowedH = inputHeight > minRemainingHeight ? inputHeight - minRemainingHeight : 0;

    uint32_t maxUnitsW = maxCropAllowedW / _upscalerStepW;
    uint32_t maxUnitsH = maxCropAllowedH / _upscalerStepH;
    uint32_t maxUnitsAllowed = maxUnitsW < maxUnitsH ? maxUnitsW : maxUnitsH;

    if (units > maxUnitsAllowed)
    {
        units = maxUnitsAllowed;
    }

    uint32_t actualCropW = units * _upscalerStepW;
    uint32_t actualCropH = units * _upscalerStepH;

    uint32_t deltaLeft = GRA_ROUND_DOWN((totalCropW - actualCropW) / 2, 2);
    uint32_t deltaRight = totalCropW - actualCropW - deltaLeft;
    uint32_t deltaTop = GRA_ROUND_DOWN((totalCropH - actualCropH) / 2, 2);
    uint32_t deltaBottom = totalCropH - actualCropH - deltaTop;

    runKernel->resolution_info->input_crop.left = roi.left - cropperKernelCrop.left - deltaLeft;
    runKernel->resolution_info->input_crop.right = roi.right - cropperKernelCrop.right - deltaRight;
    runKernel->resolution_info->input_crop.top = roi.top - cropperKernelCrop.top - deltaTop;
    runKernel->resolution_info->input_crop.bottom = roi.bottom - cropperKernelCrop.bottom - deltaBottom;

    if (runKernel->resolution_info->input_crop.left < 0)
    {
        runKernel->resolution_info->input_crop.right += runKernel->resolution_info->input_crop.left;
        runKernel->resolution_info->input_crop.left = 0;
    }
    if (runKernel->resolution_info->input_crop.right < 0)
    {
        runKernel->resolution_info->input_crop.left += runKernel->resolution_info->input_crop.right;
        runKernel->resolution_info->input_crop.right = 0;
    }
    if (runKernel->resolution_info->input_crop.top < 0)
    {
        runKernel->resolution_info->input_crop.bottom += runKernel->resolution_info->input_crop.top;
        runKernel->resolution_info->input_crop.top = 0;
    }
    if (runKernel->resolution_info->input_crop.bottom < 0)
    {
        runKernel->resolution_info->input_crop.top += runKernel->resolution_info->input_crop.bottom;
        runKernel->resolution_info->input_crop.bottom = 0;
    }

    return ret;
}

// IPU9
#else // if SUPPORT_HISTORY_CHANGE_BASED_ON_GRAPH == 0

void copyRunKernel(StaticGraphRunKernel* runKernel, StaticGraphRunKernel* runKernelOther)
{
    if (runKernelOther == nullptr)
    {
        return;
    }
    // No fragments, crop to ROI and downscale to output resolution
    runKernelOther->resolution_info->input_width = runKernel->resolution_info->input_width;
    runKernelOther->resolution_info->input_height = runKernel->resolution_info->input_height;
    runKernelOther->resolution_info->output_width = runKernel->resolution_info->output_width;
    runKernelOther->resolution_info->output_height = runKernel->resolution_info->output_height;

    runKernelOther->resolution_info->input_crop.left = runKernel->resolution_info->input_crop.left;
    runKernelOther->resolution_info->input_crop.right = runKernel->resolution_info->input_crop.right;
    runKernelOther->resolution_info->input_crop.top = runKernel->resolution_info->input_crop.top;
    runKernelOther->resolution_info->input_crop.bottom = runKernel->resolution_info->input_crop.bottom;

    runKernelOther->resolution_history->input_width = runKernel->resolution_history->input_width;
    runKernelOther->resolution_history->input_height = runKernel->resolution_history->input_height;
    runKernelOther->resolution_history->output_width = runKernel->resolution_history->output_width;
    runKernelOther->resolution_history->output_height = runKernel->resolution_history->output_height;

    runKernelOther->resolution_history->input_crop.left = runKernel->resolution_history->input_crop.left;
    runKernelOther->resolution_history->input_crop.right = runKernel->resolution_history->input_crop.right;
    runKernelOther->resolution_history->input_crop.top = runKernel->resolution_history->input_crop.top;
    runKernelOther->resolution_history->input_crop.bottom = runKernel->resolution_history->input_crop.bottom;

#ifdef STATIC_GRAPH_USE_IA_LEGACY_TYPES
    // Update the left crop in striping system api. Currently assuming one stripe
    if (runKernel->system_api.size != ((GRA_ROUND_UP(sizeof(SystemApiRecordHeader), 4)) + (sizeof(StaticGraphKernelSystemApiIoBuffer))))
    {
        return;
    }
#endif

    auto systemApiHeader = static_cast<SystemApiRecordHeader*>(runKernel->system_api.data);
    if (systemApiHeader->systemApiUuid != GraphResolutionConfiguratorHelper::getRunKernelIoBufferSystemApiUuid())
    {
        return;
    }

    // The following will update the system API for single stripe. In case there are additional stripes system API will
    // be configured by FrgamentsConfigurator.
    StaticGraphKernelSystemApiIoBuffer* systemApi = reinterpret_cast<StaticGraphKernelSystemApiIoBuffer*>
        (static_cast<int8_t*>(runKernel->system_api.data) + GRA_ROUND_UP(sizeof(SystemApiRecordHeader), 4));

    StaticGraphKernelSystemApiIoBuffer* systemApiOther = reinterpret_cast<StaticGraphKernelSystemApiIoBuffer*>
        (static_cast<int8_t*>(runKernelOther->system_api.data) + GRA_ROUND_UP(sizeof(SystemApiRecordHeader), 4));

    systemApiOther->x_output_offset_per_stripe[0] = systemApi->x_output_offset_per_stripe[0];
}

Ipu9GraphResolutionConfigurator::Ipu9GraphResolutionConfigurator(IStaticGraphConfig* staticGraph) : Gen2GraphResolutionConfigurator(staticGraph)
{
    if (_staticGraph == nullptr)
    {
        return;
    }

    _downscalerSmallRunKernel = nullptr;
    _cropperSmallRunKernel = nullptr;
    initRunKernel(GraphResolutionConfiguratorKernelRole::DownScalerSmall, _downscalerSmallRunKernel);
    initRunKernel(GraphResolutionConfiguratorKernelRole::EspaCropperSmall, _cropperSmallRunKernel);

#if SUPPORT_FRAGMENTS == 1

    // We configure the fragments that were provided even if the required number of fragments is 0.
    // This is done since some configuration decisions are made according to these theoretical fragments,
    // in order to have bit-match results when fragments are disabled.
    uint8_t numberOfFragmentsProvided = GetNumberOfProvidedFragments();

    if (_node != nullptr && numberOfFragmentsProvided > 1)
    {
        _fragmentsConfigurator = createFragmentsConfigurator(_staticGraph, _node, numberOfFragmentsProvided);
    }

#endif
}

Ipu9GraphResolutionConfigurator::~Ipu9GraphResolutionConfigurator()
{
}

#if SUPPORT_FRAGMENTS == 1
Gen2FragmentsConfigurator* Ipu9GraphResolutionConfigurator::createFragmentsConfigurator(IStaticGraphConfig* staticGraph, OuterNode* node, uint8_t numberOfFragments)
{
    return new Ipu9FragmentsConfigurator(staticGraph, node, numberOfFragments);
}
#endif

StaticGraphStatus Ipu9GraphResolutionConfigurator::updateRunKernelUpScaler(StaticGraphRunKernel* runKernel, ResolutionRoi& roi, StaticGraphKernelResCrop& cropperKernelCrop,
    uint32_t inputWidth, uint32_t inputHeight, uint32_t outputWidth, uint32_t outputHeight)
{
    StaticGraphStatus ret = StaticGraphStatus::SG_OK;

    runKernel->resolution_info->input_width = inputWidth;
    runKernel->resolution_info->input_height = inputHeight;
    runKernel->resolution_info->output_width = outputWidth;
    runKernel->resolution_info->output_height = outputHeight;

    // How much cropping is left for the upscaler to do after the cropper?
    uint32_t totalCropW = roi.left + roi.right - cropperKernelCrop.left - cropperKernelCrop.right - _originalCropOfUpscaler.left - _originalCropOfUpscaler.right;
    uint32_t totalCropH = roi.top + roi.bottom - cropperKernelCrop.top - cropperKernelCrop.bottom - _originalCropOfUpscaler.top - _originalCropOfUpscaler.bottom;

    // We must make sure that the scale facotr of width and height are matching. So we recalculate the extra crop to get this.
    uint32_t widthAfterCrop = runKernel->resolution_info->input_width - totalCropW;
    uint32_t heightAfterCrop = runKernel->resolution_info->input_height - totalCropH;
    auto scaleFactorW = static_cast<double>(widthAfterCrop) / outputWidth;
    auto scaleFactorH = static_cast<double>(heightAfterCrop) / outputHeight;
    auto scaleFactor = std::max(scaleFactorW, scaleFactorH);

    widthAfterCrop = std::min(inputWidth,
        GRA_ROUND_DOWN(static_cast<uint32_t>(floor(static_cast<double>(outputWidth * scaleFactor))), 2));
    heightAfterCrop = std::min(inputHeight,
        GRA_ROUND_DOWN(static_cast<uint32_t>(floor(static_cast<double>(outputHeight * scaleFactor))), 2));

    // Cannot scale more than x16. If required, crop less and keep a larger ROI
    // for the upscaler. Input crops are even, so the retained dimensions must be even.
    const uint32_t ia_pal_isp_upscaler_1_0__scaling_ratio__min = 4096;
    const uint32_t maxUpscaling = (1U << SCALE_PREC) / ia_pal_isp_upscaler_1_0__scaling_ratio__min;
    const uint32_t minRemainingWidth =
        GRA_ROUND_UP(GRA_ROUND_UP(outputWidth, maxUpscaling) / maxUpscaling, 2);
    const uint32_t minRemainingHeight =
        GRA_ROUND_UP(GRA_ROUND_UP(outputHeight, maxUpscaling) / maxUpscaling, 2);
    widthAfterCrop = std::min(inputWidth, std::max(widthAfterCrop, minRemainingWidth));
    heightAfterCrop = std::min(inputHeight, std::max(heightAfterCrop, minRemainingHeight));

    // Signed: actual crop may exceed the ROI crop, giving negative deltas (crop more than the ROI)
    int32_t actualCropW = static_cast<int32_t>(inputWidth) - static_cast<int32_t>(widthAfterCrop);
    int32_t actualCropH = static_cast<int32_t>(inputHeight) - static_cast<int32_t>(heightAfterCrop);
    int32_t extraCropW = static_cast<int32_t>(totalCropW) - actualCropW;
    int32_t extraCropH = static_cast<int32_t>(totalCropH) - actualCropH;

    int32_t deltaLeft = GRA_ROUND_DOWN(extraCropW / 2, 2);
    int32_t deltaRight = extraCropW - deltaLeft;
    int32_t deltaTop = GRA_ROUND_DOWN(extraCropH / 2, 2);
    int32_t deltaBottom = extraCropH - deltaTop;

    runKernel->resolution_info->input_crop.left = static_cast<int32_t>(roi.left) - cropperKernelCrop.left - deltaLeft;
    runKernel->resolution_info->input_crop.right = static_cast<int32_t>(roi.right) - cropperKernelCrop.right - deltaRight;
    runKernel->resolution_info->input_crop.top = static_cast<int32_t>(roi.top) - cropperKernelCrop.top - deltaTop;
    runKernel->resolution_info->input_crop.bottom = static_cast<int32_t>(roi.bottom) - cropperKernelCrop.bottom - deltaBottom;

    if (runKernel->resolution_info->input_crop.left < 0)
    {
        runKernel->resolution_info->input_crop.right += runKernel->resolution_info->input_crop.left;
        runKernel->resolution_info->input_crop.left = 0;
    }
    if (runKernel->resolution_info->input_crop.right < 0)
    {
        runKernel->resolution_info->input_crop.left += runKernel->resolution_info->input_crop.right;
        runKernel->resolution_info->input_crop.right = 0;
    }
    if (runKernel->resolution_info->input_crop.top < 0)
    {
        runKernel->resolution_info->input_crop.bottom += runKernel->resolution_info->input_crop.top;
        runKernel->resolution_info->input_crop.top = 0;
    }
    if (runKernel->resolution_info->input_crop.bottom < 0)
    {
        runKernel->resolution_info->input_crop.top += runKernel->resolution_info->input_crop.bottom;
        runKernel->resolution_info->input_crop.bottom = 0;
    }

    return ret;
}

void Ipu9GraphResolutionConfigurator::postScalerUpdate()
{
    copyRunKernel(_downscalerRunKernel, _downscalerSmallRunKernel);
    copyRunKernel(_cropperRunKernel, _cropperSmallRunKernel);
}
#endif // if SUPPORT_HISTORY_CHANGE_BASED_ON_GRAPH == 0
#endif // if SUPPORT_KEY_RESOLUTIONS == 0
