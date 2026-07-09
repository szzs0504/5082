#pragma once

#include "OcImageMat.h"
#include "OcPixelFormat.h"
#include "OcStreamImage.h"

class OC_IMAGELIB_API OcImageConverParam
{
public:
    OcImageConverParam();
    virtual ~OcImageConverParam();

    const OcImageConverParam &operator = (const OcImageConverParam & Param);

    typedef enum
    {
        BayerCFA_Normal = 0,
        BayerCFA_VNG,
        BayerCFA_EA,
    }BayerCFAMode;

    OcResult SetBayerCFAMode(BayerCFAMode Mode);
    BayerCFAMode GetBayerCFAMode() const;

private:
    BayerCFAMode mCFAMode;

};


namespace OcImageInternalApi
{
    class ImageConver;
}

class OC_IMAGELIB_API OcImageConverPlatform
{
public:
    OcImageConverPlatform();
    virtual ~OcImageConverPlatform();

    OcImageConverPlatform * Clone() const;

    OcResult StreamBufferToRGB24(OcStreamBuffer * StreamBuffer, OcImageMat & OutImage);
    void SetConverParam(const OcImageConverParam * ConverParam);

private:
    OcImageInternalApi::ImageConver *mConver;

};