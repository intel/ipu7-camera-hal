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

#include "Ipu8GraphResolutionConfiguratorAutogen.h"

uint32_t GraphResolutionConfiguratorHelper::getRunKernelUuid(GraphResolutionConfiguratorKernelRole role)
{
    switch (role)
    {
        case GraphResolutionConfiguratorKernelRole::UpScaler:    return 28787; // image_upscaler_1_1
        case GraphResolutionConfiguratorKernelRole::DownScaler:  return 40299; // b2i_ds_1_1
        case GraphResolutionConfiguratorKernelRole::EspaCropper:  return 65466; // lbff_crop_espa_1_4
        case GraphResolutionConfiguratorKernelRole::DownScalerOutput:  return 50136; // b2i_ds_output_1_1
    }

    return 0;
}

uint32_t GraphResolutionConfiguratorHelper::getRunKernelUuidOfOutput(HwSink hwSink, int32_t graphId, GraphLink** links, int numberOfLinks)
{
    (void)graphId;
    (void)links;
    (void)numberOfLinks;

    switch (hwSink)
    {
        case HwSink::ImageMpSink:    return 16460; // odr_ofs_mp_1_4
        case HwSink::ImageDpSink:    return 37951; // odr_ofs_dp_1_4
        case HwSink::ProcessedMainSink:
            switch(graphId)
            {
                case 100001:    // Bayer_NoPdaf_WithDvs_NoTnr
                case 100003:    // Bayer_NoPdaf_WithDvs_WithTnr
                case 100137:    // Bayer_NoPdaf_WithDvs_WithTnr_WithSap_WithGdc
                case 100080:    // Bayer_NoPdaf_WithGdc_WithTnr
                case 100138:    // Bayer_NoPdaf_WithGdc_WithTnr_WithSap
                case 100142:    // Bayer_WithPdaf2_WithGdc_WithTnr_WithSap
                case 100143:    // Bayer_WithPdaf3_WithGdc_WithTnr_WithSap
                case 100144:    // Bayer_WithPdaf3asPdaf2_WithGdc_WithTnr_WithSap
                case 100081:    // Bayer_NoPdaf_WithGdc_WithDvs_WithTnr
                case 100005:    // Bayer_WithPdaf2_WithDvs_NoTnr
                case 100007:    // Bayer_WithPdaf2_WithDvs_WithTnr
                case 100139:    // Bayer_WithPdaf2_WithDvs_WithTnr_WithSap_WithGdc
                case 100009:    // Bayer_WithPdaf3_WithDvs_NoTnr
                case 100011:    // Bayer_WithPdaf3_WithDvs_WithTnr
                case 100140:    // Bayer_WithPdaf3_WithDvs_WithTnr_WithSap_WithGdc
                case 100013:    // Dol2Inputs_WithDvs_NoTnr
                case 100015:    // Dol2Inputs_WithDvs_WithTnr
                case 100017:    // Dol3Inputs_NoBurst_WithDvs_NoTnr
                case 100019:    // Dol3Inputs_NoBurst_WithDvs_WithTnr
                case 100021:    // RgbIr_WithDvs_NoTnr
                case 100023:    // RgbIr_WithDvs_WithTnr
                case 100040:    // Mipi_WithDvs
                case 100041:    // Mipi_WithDvs_WithTnr
                case 100028:    // Ir_WithDvs_NoTnr
                case 100030:    // Ir_WithDvs_WithTnr
                case 100032:    // Bayer_WithPdaf3asPdaf2_WithDvs_NoTnr
                case 100034:    // Bayer_WithPdaf3asPdaf2_WithDvs_WithTnr
                case 100141:    // Bayer_WithPdaf3asPdaf2_WithDvs_WithTnr_WithSap_WithGdc
                case 100101:    // Bayer_NoPdaf_WithDvs_NoTnr_WithSap
                case 100103:    // Bayer_NoPdaf_WithDvs_WithTnr_WithSap
                case 100105:    // Bayer_WithPdaf2_WithDvs_NoTnr_WithSap
                case 100107:    // Bayer_WithPdaf2_WithDvs_WithTnr_WithSap
                case 100109:    // Bayer_WithPdaf3_WithDvs_NoTnr_WithSap
                case 100111:    // Bayer_WithPdaf3_WithDvs_WithTnr_WithSap
                case 100113:    // Dol2Inputs_WithDvs_NoTnr_WithSap
                case 100146:    // Dol2Inputs_NoGmv_WithTnr_WithSap_WithGdc
                case 100115:    // Dol2Inputs_WithDvs_WithTnr_WithSap
                case 100117:    // Dol3Inputs_NoBurst_WithDvs_NoTnr_WithSap
                case 100119:    // Dol3Inputs_NoBurst_WithDvs_WithTnr_WithSap
                case 100121:    // RgbIr_WithDvs_NoTnr_WithSap
                case 100123:    // RgbIr_WithDvs_WithTnr_WithSap
                case 100128:    // Ir_WithDvs_NoTnr_WithSap
                case 100130:    // Ir_WithDvs_WithTnr_WithSap
                case 100132:    // Bayer_WithPdaf3asPdaf2_WithDvs_NoTnr_WithSap
                case 100134:    // Bayer_WithPdaf3asPdaf2_WithDvs_WithTnr_WithSap
                case 100236:    // Bayer_NoPdaf_WithDvs_NoTnr
                case 100203:    // Bayer_NoPdaf_WithDvs_WithTnr
                case 100280:    // Bayer_NoPdaf_WithGdc_WithTnr
                case 100281:    // Bayer_NoPdaf_WithGdc_WithDvs_WithTnr
                case 100205:    // Bayer_WithPdaf2_WithDvs_NoTnr
                case 100207:    // Bayer_WithPdaf2_WithDvs_WithTnr
                case 100209:    // Bayer_WithPdaf3_WithDvs_NoTnr
                case 100211:    // Bayer_WithPdaf3_WithDvs_WithTnr
                case 100213:    // Dol2Inputs_WithDvs_NoTnr
                case 100215:    // Dol2Inputs_WithDvs_WithTnr
                case 100217:    // Dol3Inputs_NoBurst_WithDvs_NoTnr
                case 100219:    // Dol3Inputs_NoBurst_WithDvs_WithTnr
                case 100221:    // RgbIr_WithDvs_NoTnr
                case 100223:    // RgbIr_WithDvs_WithTnr
                case 100240:    // Mipi_WithDvs
                case 100241:    // Mipi_WithDvs_WithTnr
                case 100228:    // Ir_WithDvs_NoTnr
                case 100230:    // Ir_WithDvs_WithTnr
                case 100232:    // Bayer_WithPdaf3asPdaf2_WithDvs_NoTnr
                case 100234:    // Bayer_WithPdaf3asPdaf2_WithDvs_WithTnr
                    return 5637; // gdc7_1
                case 100079:    // Bayer_NoPdaf_WithNntm_WithTnr
                case 100162:    // Bayer_WithPdaf2_WithGdc_WithTnr_WithSap_WithNntm
                case 100066:    // Bayer_WithPdaf2_NoGmv_WithTnr_WithNntm
                case 100067:    // Bayer_WithPdaf2_WithDvs_WithTnr_WithNntm
                case 100169:    // Bayer_WithPdaf2_WithDvs_WithTnr_WithSap_WithGdc_WithNntm
                case 100045:    // Bayer_WithPdaf3_WithNntm_WithTnr
                case 100012:    // Dol2Inputs_NoGmv_NoTnr
                case 100014:    // Dol2Inputs_NoGmv_WithTnr
                case 100016:    // Dol3Inputs_NoBurst_NoGmv_NoTnr
                case 100018:    // Dol3Inputs_NoBurst_NoGmv_WithTnr
                case 101114:    // Dol2Inputs_NoGmv_WithTnr_WithOpacity
                case 100135:    // Bayer_NoPdaf_WithNntm_WithTnr_WithSap
                case 100166:    // Bayer_WithPdaf2_NoGmv_WithTnr_WithSap_WithNntm
                case 100145:    // Bayer_WithPdaf2_WithDvs_WithTnr_WithSap_WithNntm
                case 100136:    // Bayer_WithPdaf3_WithNntm_WithTnr_WithSap
                case 100200:    // Bayer_WithPdaf3asPdaf2_WithNntm_WithTnr_WithSap
                case 100201:    // Bayer_WithPdaf3asPdaf2_WithNntm_WithTnr_NoSap
                case 100114:    // Dol2Inputs_NoGmv_WithTnr_WithSap
                case 100279:    // Bayer_NoPdaf_WithNntm_WithTnr
                case 100266:    // Bayer_WithPdaf2_NoGmv_WithTnr_WithNntm
                case 100267:    // Bayer_WithPdaf2_WithDvs_WithTnr_WithNntm
                case 100245:    // Bayer_WithPdaf3_WithNntm_WithTnr
                case 100212:    // Dol2Inputs_NoGmv_NoTnr
                case 100214:    // Dol2Inputs_NoGmv_WithTnr
                case 100216:    // Dol3Inputs_NoBurst_NoGmv_NoTnr
                case 100218:    // Dol3Inputs_NoBurst_NoGmv_WithTnr
                    return 27456; // nntm_1_2
                case 200048:    // FourCell_NoPdaf_NoGmv_NoTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwImv &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 23692; // imv;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200049:    // FourCell_NoPdaf_WithDvs_NoTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwImv &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 23692; // imv;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200050:    // FourCell_NoPdaf_NoGmv_WithTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwImv &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 23692; // imv;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200051:    // FourCell_NoPdaf_WithDvs_WithTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwImv &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 23692; // imv;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200052:    // FourCell_NoPdaf_NoGmv_NoTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwImv &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 23692; // imv;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200053:    // FourCell_NoPdaf_WithDvs_NoTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwImv &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 23692; // imv;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200054:    // FourCell_NoPdaf_NoGmv_WithTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwImv &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 23692; // imv;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200055:    // FourCell_NoPdaf_WithDvs_WithTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwImv &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 23692; // imv;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200000:    // Bayer_NoPdaf_NoGmv_NoTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwImv &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 23692; // imv;
                        }
                        if (links[i]->src == GraphElementType::SwFlipUpscale &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwFlip &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200001:    // Bayer_NoPdaf_WithDvs_NoTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwImv &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 23692; // imv;
                        }
                        if (links[i]->src == GraphElementType::SwFlipUpscale &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwFlip &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200002:    // Bayer_NoPdaf_NoGmv_WithTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwImv &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 23692; // imv;
                        }
                        if (links[i]->src == GraphElementType::SwFlipUpscale &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwFlip &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200003:    // Bayer_NoPdaf_WithDvs_WithTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwImv &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 23692; // imv;
                        }
                        if (links[i]->src == GraphElementType::SwFlipUpscale &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwFlip &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200004:    // Bayer_NoPdaf_NoGmv_NoTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwImv &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 23692; // imv;
                        }
                        if (links[i]->src == GraphElementType::SwFlipUpscale &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwFlip &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200005:    // Bayer_NoPdaf_WithDvs_NoTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwImv &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 23692; // imv;
                        }
                        if (links[i]->src == GraphElementType::SwFlipUpscale &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwFlip &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200006:    // Bayer_NoPdaf_NoGmv_WithTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwImv &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 23692; // imv;
                        }
                        if (links[i]->src == GraphElementType::SwFlipUpscale &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwFlip &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200007:    // Bayer_NoPdaf_WithDvs_WithTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwImv &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 23692; // imv;
                        }
                        if (links[i]->src == GraphElementType::SwFlipUpscale &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwFlip &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200008:    // Bayer_WithPdaf2_NoGmv_NoTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwFlipUpscale &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwFlip &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200009:    // Bayer_WithPdaf2_WithDvs_NoTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwFlipUpscale &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwFlip &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200010:    // Bayer_WithPdaf2_NoGmv_WithTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwFlipUpscale &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwFlip &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200011:    // Bayer_WithPdaf2_WithDvs_WithTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwFlipUpscale &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwFlip &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200012:    // Bayer_WithPdaf2_NoGmv_NoTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwFlipUpscale &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwFlip &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200013:    // Bayer_WithPdaf2_WithDvs_NoTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwFlipUpscale &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwFlip &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200014:    // Bayer_WithPdaf2_NoGmv_WithTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwFlipUpscale &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwFlip &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200015:    // Bayer_WithPdaf2_WithDvs_WithTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwFlipUpscale &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwFlip &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 19706; // sw_scaler;
                        }
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200016:    // Bayer_WithPdaf3_NoGmv_NoTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200017:    // Bayer_WithPdaf3_WithDvs_NoTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200018:    // Bayer_WithPdaf3_NoGmv_WithTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200019:    // Bayer_WithPdaf3_WithDvs_WithTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200020:    // Bayer_WithPdaf3_NoGmv_NoTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200021:    // Bayer_WithPdaf3_WithDvs_NoTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200022:    // Bayer_WithPdaf3_NoGmv_WithTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200023:    // Bayer_WithPdaf3_WithDvs_WithTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200024:    // Dol2Inputs_NoGmv_NoTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200025:    // Dol2Inputs_WithDvs_NoTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200026:    // Dol2Inputs_NoGmv_WithTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200027:    // Dol2Inputs_WithDvs_WithTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200028:    // Dol2Inputs_NoGmv_NoTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200029:    // Dol2Inputs_WithDvs_NoTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200030:    // Dol2Inputs_NoGmv_WithTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200031:    // Dol2Inputs_WithDvs_WithTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200032:    // Bayer_WithPdaf3asPdaf2_NoGmv_NoTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200033:    // Bayer_WithPdaf3asPdaf2_WithDvs_NoTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200034:    // Bayer_WithPdaf3asPdaf2_NoGmv_WithTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200035:    // Bayer_WithPdaf3asPdaf2_WithDvs_WithTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200036:    // Bayer_WithPdaf3asPdaf2_NoGmv_NoTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200037:    // Bayer_WithPdaf3asPdaf2_WithDvs_NoTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200038:    // Bayer_WithPdaf3asPdaf2_NoGmv_WithTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200039:    // Bayer_WithPdaf3asPdaf2_WithDvs_WithTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200040:    // Dol3Inputs_NoGmv_NoTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200041:    // Dol3Inputs_WithDvs_NoTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200042:    // Dol3Inputs_NoGmv_WithTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200043:    // Dol3Inputs_WithDvs_WithTnr
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200044:    // Dol3Inputs_NoGmv_NoTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200045:    // Dol3Inputs_WithDvs_NoTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200046:    // Dol3Inputs_NoGmv_WithTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
                case 200047:    // Dol3Inputs_WithDvs_WithTnr_WithSap
                    for (int i = 0; i < numberOfLinks; ++i)
                    {
                        if (links[i]->src == GraphElementType::SwNntm &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 27456; // nntm_1_2;
                        }
                        if (links[i]->src == GraphElementType::SwGdc &&
                            links[i]->dest == GraphElementType::ProcessedMain && links[i]->isActive)
                        {
                            return 5637; // gdc7_1;
                        }
                    }
                    break;
            }
            break;
        case HwSink::ProcessedSecondarySink:    return 19706; // sw_scaler
        case HwSink::AeOutSink:    return 55073; // aestatistics_2_1
    }

    return 0;
}
StaticGraphStatus GraphResolutionConfiguratorHelper::getRunKernelUuidForResHistoryUpdate(std::vector<uint32_t>& kernelUuids, uint32_t startUuid, uint32_t additionalFeaturesBit)
{
    kernelUuids.clear();

    // Must take only one from each resolution history index, since in static graph they all share the same
    // resolution history instance
    if (startUuid == 0)
    {
        return StaticGraphStatus::SG_ERROR;
    }
    (void)additionalFeaturesBit;

    if (startUuid == 65466) // ESPA Crop
    {
        kernelUuids.push_back(40280);  // gmv_statistics_1_1
        kernelUuids.push_back(7416);  // odr_gmv_feature_1_4
        kernelUuids.push_back(41148);  // odr_gmv_match_1_4
        kernelUuids.push_back(51073);  // ifd_gmv_1_4
        kernelUuids.push_back(2495);  // tnr7_spatial_1_1
        kernelUuids.push_back(20119);  // tnr7_blend_1_1
        kernelUuids.push_back(65437);  // odr_tnr_scale_fp_yuv4n_1_4
        kernelUuids.push_back(23639);  // tnr7_ims_1_2
        kernelUuids.push_back(62054);  // ifd_tnr_sp_bc_rs4nm1_1_4
        kernelUuids.push_back(7357);  // ifd_tnr_sp_bc_yuv4nm1_1_4
        kernelUuids.push_back(16295);  // ifd_tnr_fp_blend_yuvnm1_1_4
        kernelUuids.push_back(1502);  // tnr7_bc_1_2
    }
    else if (startUuid == 28787) // Upscaler
    {
        kernelUuids.push_back(9385);  // cas_1_1
        kernelUuids.push_back(37951);  // odr_ofs_dp_1_4
        kernelUuids.push_back(5637);  // gdc7_1
        kernelUuids.push_back(27456);  // nntm_1_2
        kernelUuids.push_back(23692);  // imv
        kernelUuids.push_back(19706);  // sw_scaler
    }
    return StaticGraphStatus::SG_OK;
}

uint32_t GraphResolutionConfiguratorHelper::getRunKernelIoBufferSystemApiUuid()
{
    return 47417;
}

uint32_t GraphResolutionConfiguratorHelper::getRunKernelDownscalerSystemApiUuid()
{
    return 51813;
}

GraphResolutionConfiguratorKernelRole GraphResolutionConfiguratorHelper::getKernelRole(uint32_t kernelUuid)
{
    switch (kernelUuid)
    {
        case 28787 : return GraphResolutionConfiguratorKernelRole::UpScaler; // image_upscaler_1_1
        case 40299 : return GraphResolutionConfiguratorKernelRole::DownScaler; // b2i_ds_1_1
        case 50136 : return GraphResolutionConfiguratorKernelRole::DownScalerOutput; // b2i_ds_output_1_1
        case 65466 : return GraphResolutionConfiguratorKernelRole::EspaCropper; // lbff_crop_espa_1_4
        case 9385 : return GraphResolutionConfiguratorKernelRole::NonRcb; // cas_1_1
        case 16460 : return GraphResolutionConfiguratorKernelRole::Output; // odr_ofs_mp_1_4
        case 37951 : return GraphResolutionConfiguratorKernelRole::Output; // odr_ofs_dp_1_4
        case 63731 : return GraphResolutionConfiguratorKernelRole::TnrOutput; // odr_tnr_sp_bc_rs4n_1_4
        case 5215 : return GraphResolutionConfiguratorKernelRole::TnrOutput; // odr_tnr_fp_yuvn_1_4
        case 65437 : return GraphResolutionConfiguratorKernelRole::TnrOutput; // odr_tnr_scale_fp_yuv4n_1_4
        case 29996 : return GraphResolutionConfiguratorKernelRole::TnrScaler; // tnr_scaler_lb_1_1
        case 20623 : return GraphResolutionConfiguratorKernelRole::TnrScaler; // tnr_scaler_fp_1_1
        case 16295 : return GraphResolutionConfiguratorKernelRole::TnrFeederFull; // ifd_tnr_fp_blend_yuvnm1_1_4
        case 7357 : return GraphResolutionConfiguratorKernelRole::TnrFeederSmall; // ifd_tnr_sp_bc_yuv4nm1_1_4
        case 62054 : return GraphResolutionConfiguratorKernelRole::TnrFeederSmall; // ifd_tnr_sp_bc_rs4nm1_1_4
        case 23639 : return GraphResolutionConfiguratorKernelRole::NonRcb; // tnr7_ims_1_2
        case 1502 : return GraphResolutionConfiguratorKernelRole::NonRcb; // tnr7_bc_1_2
        case 2495 : return GraphResolutionConfiguratorKernelRole::NonRcb; // tnr7_spatial_1_1
        case 20119 : return GraphResolutionConfiguratorKernelRole::NonRcb; // tnr7_blend_1_1
        case 13101 : return GraphResolutionConfiguratorKernelRole::Smurf; // smurf_tnr_bc_1_0
        case 42749 : return GraphResolutionConfiguratorKernelRole::Smurf; // smurf_tnr_blend_1_0
        case 37468 : return GraphResolutionConfiguratorKernelRole::Smurf; // smurf_cas_1_0
        case 35263 : return GraphResolutionConfiguratorKernelRole::SmurfFeeder; // ifd_segmap_bnlm_1_4
        case 9241 : return GraphResolutionConfiguratorKernelRole::SmurfFeeder; // ifd_segmap_xnr_1_4
        case 51914 : return GraphResolutionConfiguratorKernelRole::SmurfFeeder; // ifd_segmap_acm_1_4
        case 20893 : return GraphResolutionConfiguratorKernelRole::SmurfFeeder; // ifd_segmap_cas_1_4
        case 47873 : return GraphResolutionConfiguratorKernelRole::SmurfFeeder; // ifd_segmap_tnr_bc_1_4
        case 14619 : return GraphResolutionConfiguratorKernelRole::SmurfFeeder; // ifd_segmap_tnr_blend_1_4

        default: return GraphResolutionConfiguratorKernelRole::None;
    }
}

uint32_t GraphResolutionConfiguratorHelper::getReferenceKernel(uint32_t kernelUuid, uint32_t additionalFeaturesBit)
{
    additionalFeaturesBit = 0; // Not supported, ignore
    switch (kernelUuid)
    {
        case 40299 :     return 62703; // b2i_ds_1_1 from csc_1_1
        case 28787 :     return 65466; // image_upscaler_1_1 from lbff_crop_espa_1_4
        case 9385 :     return 28787; // cas_1_1 from image_upscaler_1_1
        case 50136 :     return 9385; // b2i_ds_output_1_1 from cas_1_1
        case 40280 :     return 51073; // gmv_statistics_1_1 from ifd_gmv_1_4
        case 41148 :     return 40280; // odr_gmv_match_1_4 from gmv_statistics_1_1
        case 29996 :     return 65466; // tnr_scaler_lb_1_1 from lbff_crop_espa_1_4
        case 23639 :     return 29996; // tnr7_ims_1_2 from tnr_scaler_lb_1_1
        case 1502 :     return 23639; // tnr7_bc_1_2 from tnr7_ims_1_2
        case 20119 :     return 2495; // tnr7_blend_1_1 from tnr7_spatial_1_1
        case 20623 :     return 20119; // tnr_scaler_fp_1_1 from tnr7_blend_1_1
        case 65437 :     return 20623; // odr_tnr_scale_fp_yuv4n_1_4 from tnr_scaler_fp_1_1
    }
    return 0;
}

FormatType GraphResolutionConfiguratorHelper::getFormatForDrainer(uint32_t kernelUuid, uint8_t precision)
{
    switch (kernelUuid)
    {
        case 16460 :     return (precision == 8 ? FormatType::YUV420_8_SP_P : FormatType::YUV420_10_SP_MSB); // odr_ofs_mp_1_4
        case 37951 :     return (precision == 8 ? FormatType::YUV420_8_SP_P : FormatType::YUV420_10_SP_MSB); // odr_ofs_dp_1_4
        case 63731 :     return FormatType::META_8; // odr_tnr_sp_bc_rs4n_1_4
        case 5215 :     return (precision == 8 ? FormatType::YUV420_8_SP_P : FormatType::YUV420_10_SP_P); // odr_tnr_fp_yuvn_1_4
        case 65437 :     return FormatType::YUV420_8_SP_P; // odr_tnr_scale_fp_yuv4n_1_4
    }

    return FormatType::YUV420_8_SP_P;
}

bool GraphResolutionConfiguratorHelper::getFormatLayoutInfo(FormatType format, FormatLayoutInfo& info)
{
    info.elementsInQuad = 0;
    info.planeHorizSubSample[0] = 0;
    info.planeHorizSubSample[1] = 0;
    info.planeHorizSubSample[2] = 0;

    switch (format)
    {
        case FormatType::YUV420_8_SP_P:
            info.bitsPerElement = 8;
            info.elementsPerCacheLine = 64;
            info.numberOfPlanes = 2;
            return true;
        case FormatType::YUV420_10_SP_MSB:
            info.bitsPerElement = 16;
            info.elementsPerCacheLine = 32;
            info.numberOfPlanes = 2;
            return true;
        case FormatType::YUV420_10_SP_P:
            info.bitsPerElement = 10;
            info.elementsPerCacheLine = 50;
            info.numberOfPlanes = 2;
            return true;
        case FormatType::META_8:
            info.bitsPerElement = 8;
            info.elementsPerCacheLine = 64;
            info.numberOfPlanes = 1;
            return true;
        default:
            break;
    }

    return false;
}

StaticGraphStatus GraphResolutionConfiguratorHelper::getSmurfRunKernelUuid(std::vector<std::tuple<uint32_t, uint32_t, uint32_t>>& kernelUuids)
{
    kernelUuids.clear();

    std::tuple <uint32_t, uint32_t, uint32_t> smurfTuple;

    std::get<0>(smurfTuple) = 47873;  // Smurf Feeder ifd_segmap_tnr_bc_1_4
    std::get<1>(smurfTuple) = 13101;  // Smurf smurf_tnr_bc_1_0
    std::get<2>(smurfTuple) = 1502;  // Smurf Device tnr7_bc_1_2
    kernelUuids.push_back(smurfTuple);

    std::get<0>(smurfTuple) = 14619;  // Smurf Feeder ifd_segmap_tnr_blend_1_4
    std::get<1>(smurfTuple) = 42749;  // Smurf smurf_tnr_blend_1_0
    std::get<2>(smurfTuple) = 20119;  // Smurf Device tnr7_blend_1_1
    kernelUuids.push_back(smurfTuple);

    std::get<0>(smurfTuple) = 20893;  // Smurf Feeder ifd_segmap_cas_1_4
    std::get<1>(smurfTuple) = 37468;  // Smurf smurf_cas_1_0
    std::get<2>(smurfTuple) = 9385;  // Smurf Device cas_1_1
    kernelUuids.push_back(smurfTuple);

    return StaticGraphStatus::SG_OK;
}

