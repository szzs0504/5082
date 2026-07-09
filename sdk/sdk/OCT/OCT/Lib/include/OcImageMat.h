#pragma once

#include"OcImageLib.h"
#include "OcPublicType.h"

typedef struct OcImageMsg
{
    int32_t PixelType;
    int32_t Channels;
    int32_t Width;
    int32_t Height;
    int32_t WidthStep;
    int32_t ImageSize;
    uint8_t* ImageData;
}OcImageMsg;

namespace OcImageInternalApi
{
    class ImageMat;
}

class OC_IMAGELIB_API OcImageMat
{
public:
    typedef enum
    {
        PIX_1BYTE = 1,
        PIX_2BYTE = 2,
        PIX_4BYTE = 4,
        PIX_8BYTE = 8,
        PIX_Unknow = 0xff,
    }PixelType;

    OcImageMat();
    OcImageMat(int32_t Width, int32_t Height, PixelType Type = PIX_1BYTE, int32_t Channels = 1, uint8_t* Buffer = NULL);
    OcImageMat(const OcSize & Size, PixelType Type = PIX_1BYTE, int32_t Channels = 1, uint8_t* Buffer = NULL);
    OcImageMat(const OcImageMat & Image);
    virtual ~OcImageMat();

    const OcImageMat &operator = (const OcImageMat &Mat);

    int32_t GetWidth() const;
    int32_t GetWidthStep() const;
    int32_t GetHeight() const;
    OcSize GetSize() const;
    OcRect GetRect() const;
    PixelType GetPixelType() const;
    int32_t GetChannels() const;
    uint8_t* GetImage() const;
    uint32_t GetImageSize() const;

    bool IsEmpty() const;

    OcImageMat Clone() const;
    
    OcResult setTo(int32_t Value = 0) const;

    OcResult CopyFromSrcRoi(OcImageMat & DstImage, const OcRect & SrcRoiRect = OcRect()) const;
    OcResult CopyToDstRoi(OcImageMat & DstImage) const;

    OcResult ResizeTo(OcImageMat & DstImage, const OcSize & DstSize = OcSize(), const OcRect & SrcROI = OcRect()) const;

    OcResult ConvertBgrToRgb(OcImageMat & DstImage);

    OcResult SaveTo(const OcString & FilePath) const;
    OcResult LoadFrom(const OcString & FilePath);

private:
    OcImageMsg *Msg;
    OcImageInternalApi::ImageMat *Image;
};


