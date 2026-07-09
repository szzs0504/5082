#pragma once

//===================================================
// PIXEL FORMATS
//===================================================
// Indicate if pixel is monochrome or RGB
#define OC_PIX_MONO                               0x01000000
#define OC_PIX_RGB                                0x02000000// deprecated in version 1.1
#define OC_PIX_COLOR                              0x02000000
#define OC_PIX_CUSTOM                             0x80000000
#define OC_PIX_COLOR_MASK                         0xFF000000 

// Indicate effective number of bits occupied by the pixel (including padding).
// This can be used to compute amount of memory required to store an image.
#define OC_PIX_OCCUPY1BIT                         0x00010000
#define OC_PIX_OCCUPY2BIT                         0x00020000
#define OC_PIX_OCCUPY4BIT                         0x00040000
#define OC_PIX_OCCUPY8BIT                         0x00080000
#define OC_PIX_OCCUPY10BIT                        0x000A0000
#define OC_PIX_OCCUPY12BIT                        0x000C0000
#define OC_PIX_OCCUPY16BIT                        0x00100000
#define OC_PIX_OCCUPY24BIT                        0x00180000
#define OC_PIX_OCCUPY32BIT                        0x00200000
#define OC_PIX_OCCUPY36BIT                        0x00240000
#define OC_PIX_OCCUPY48BIT                        0x00300000
#define OC_PIX_EFFECTIVE_PIXEL_SIZE_MASK          0x00FF0000
#define OC_PIX_EFFECTIVE_PIXEL_SIZE_SHIFT         16 

// Pixel ID: lower 16-bit of the pixel formats
#define OC_PIX_ID_MASK                            0x0000FFFF
#define OC_PIX_COUNT                              0x46 
// next Pixel ID available 


typedef enum
{
    //Mono buffer format defines 
    OC_PIX_MONO1P                                 = (OC_PIX_MONO | OC_PIX_OCCUPY1BIT   | 0x0037),
    OC_PIX_MONO2P                                 = (OC_PIX_MONO | OC_PIX_OCCUPY2BIT   | 0x0038),
    OC_PIX_MONO4P                                 = (OC_PIX_MONO | OC_PIX_OCCUPY4BIT   | 0x0039),
    OC_PIX_MONO8                                  = (OC_PIX_MONO | OC_PIX_OCCUPY8BIT   | 0x0001),
    OC_PIX_MONO8S                                 = (OC_PIX_MONO | OC_PIX_OCCUPY8BIT   | 0x0002),
    OC_PIX_MONO10                                 = (OC_PIX_MONO | OC_PIX_OCCUPY16BIT  | 0x0003),
    OC_PIX_MONO10_P                               = (OC_PIX_MONO | OC_PIX_OCCUPY10BIT  | 0x0046),
    OC_PIX_MONO10_PACKED                          = (OC_PIX_MONO | OC_PIX_OCCUPY12BIT  | 0x0004),
    OC_PIX_MONO12                                 = (OC_PIX_MONO | OC_PIX_OCCUPY16BIT  | 0x0005),
    OC_PIX_MONO12_PACKED                          = (OC_PIX_MONO | OC_PIX_OCCUPY12BIT  | 0x0006),
    OC_PIX_MONO14                                 = (OC_PIX_MONO | OC_PIX_OCCUPY16BIT  | 0x0025),
    OC_PIX_MONO16                                 = (OC_PIX_MONO | OC_PIX_OCCUPY16BIT  | 0x0007),

    //Bayer buffer format defines 
    OC_PIX_BAYGR8                                 = (OC_PIX_MONO | OC_PIX_OCCUPY8BIT   | 0x0008),
    OC_PIX_BAYRG8                                 = (OC_PIX_MONO | OC_PIX_OCCUPY8BIT   | 0x0009),
    OC_PIX_BAYGB8                                 = (OC_PIX_MONO | OC_PIX_OCCUPY8BIT   | 0x000A),
    OC_PIX_BAYBG8                                 = (OC_PIX_MONO | OC_PIX_OCCUPY8BIT   | 0x000B),
    OC_PIX_BAYGR10                                = (OC_PIX_MONO | OC_PIX_OCCUPY16BIT  | 0x000C),
    OC_PIX_BAYRG10                                = (OC_PIX_MONO | OC_PIX_OCCUPY16BIT  | 0x000D),
    OC_PIX_BAYGB10                                = (OC_PIX_MONO | OC_PIX_OCCUPY16BIT  | 0x000E),
    OC_PIX_BAYBG10                                = (OC_PIX_MONO | OC_PIX_OCCUPY16BIT  | 0x000F),
    OC_PIX_BAYGR12                                = (OC_PIX_MONO | OC_PIX_OCCUPY16BIT  | 0x0010),
    OC_PIX_BAYRG12                                = (OC_PIX_MONO | OC_PIX_OCCUPY16BIT  | 0x0011),
    OC_PIX_BAYGB12                                = (OC_PIX_MONO | OC_PIX_OCCUPY16BIT  | 0x0012),
    OC_PIX_BAYBG12                                = (OC_PIX_MONO | OC_PIX_OCCUPY16BIT  | 0x0013),
    OC_PIX_BAYGR10_PACKED                         = (OC_PIX_MONO | OC_PIX_OCCUPY12BIT  | 0x0026),
    OC_PIX_BAYRG10_PACKED                         = (OC_PIX_MONO | OC_PIX_OCCUPY12BIT  | 0x0027),
    OC_PIX_BAYGB10_PACKED                         = (OC_PIX_MONO | OC_PIX_OCCUPY12BIT  | 0x0028),
    OC_PIX_BAYBG10_PACKED                         = (OC_PIX_MONO | OC_PIX_OCCUPY12BIT  | 0x0029),
    OC_PIX_BAYGR12_PACKED                         = (OC_PIX_MONO | OC_PIX_OCCUPY12BIT  | 0x002A),
    OC_PIX_BAYRG12_PACKED                         = (OC_PIX_MONO | OC_PIX_OCCUPY12BIT  | 0x002B),
    OC_PIX_BAYGB12_PACKED                         = (OC_PIX_MONO | OC_PIX_OCCUPY12BIT  | 0x002C),
    OC_PIX_BAYBG12_PACKED                         = (OC_PIX_MONO | OC_PIX_OCCUPY12BIT  | 0x002D),
    OC_PIX_BAYGR10_P                              = (OC_PIX_MONO | OC_PIX_OCCUPY10BIT  | 0x0056),
    OC_PIX_BAYRG10_P                              = (OC_PIX_MONO | OC_PIX_OCCUPY10BIT  | 0x0058),
    OC_PIX_BAYGB10_P                              = (OC_PIX_MONO | OC_PIX_OCCUPY10BIT  | 0x0054),
    OC_PIX_BAYBG10_P                              = (OC_PIX_MONO | OC_PIX_OCCUPY10BIT  | 0x0052),
    OC_PIX_BAYGR16                                = (OC_PIX_MONO | OC_PIX_OCCUPY16BIT  | 0x002E),
    OC_PIX_BAYRG16                                = (OC_PIX_MONO | OC_PIX_OCCUPY16BIT  | 0x002F),
    OC_PIX_BAYGB16                                = (OC_PIX_MONO | OC_PIX_OCCUPY16BIT  | 0x0030),
    OC_PIX_BAYBG16                                = (OC_PIX_MONO | OC_PIX_OCCUPY16BIT  | 0x0031),

    //RGB Packed buffer format defines 
    OC_PIX_RGB8                                   = (OC_PIX_COLOR | OC_PIX_OCCUPY24BIT | 0x0014),
    OC_PIX_BGR8                                   = (OC_PIX_COLOR | OC_PIX_OCCUPY24BIT | 0x0015),
    OC_PIX_RGBA8                                  = (OC_PIX_COLOR | OC_PIX_OCCUPY32BIT | 0x0016),
    OC_PIX_BGRA8                                  = (OC_PIX_COLOR | OC_PIX_OCCUPY32BIT | 0x0017),
    OC_PIX_RGB10                                  = (OC_PIX_COLOR | OC_PIX_OCCUPY48BIT | 0x0018),
    OC_PIX_BGR10                                  = (OC_PIX_COLOR | OC_PIX_OCCUPY48BIT | 0x0019),
    OC_PIX_RGB12                                  = (OC_PIX_COLOR | OC_PIX_OCCUPY48BIT | 0x001A),
    OC_PIX_BGR12                                  = (OC_PIX_COLOR | OC_PIX_OCCUPY48BIT | 0x001B),
    OC_PIX_RGB16                                  = (OC_PIX_COLOR | OC_PIX_OCCUPY48BIT | 0x0033),
    OC_PIX_RGB10V1_PACKED                         = (OC_PIX_COLOR | OC_PIX_OCCUPY32BIT | 0x001C),
    OC_PIX_RGB10P32                               = (OC_PIX_COLOR | OC_PIX_OCCUPY32BIT | 0x001D),
    OC_PIX_RGB12V1_PACKED                         = (OC_PIX_COLOR | OC_PIX_OCCUPY36BIT | 0X0034),
    OC_PIX_RGB565P                                = (OC_PIX_COLOR | OC_PIX_OCCUPY16BIT | 0x0035),
    OC_PIX_BGR565P                                = (OC_PIX_COLOR | OC_PIX_OCCUPY16BIT | 0X0036),

    // YUV and YCbCr Packed buffer format defines 
    OC_PIX_YUV411_8_UYYVYY                        = (OC_PIX_COLOR | OC_PIX_OCCUPY12BIT | 0x001E),
    OC_PIX_YUV422_8_UYVY                          = (OC_PIX_COLOR | OC_PIX_OCCUPY16BIT | 0x001F),
    OC_PIX_YUV422_8                               = (OC_PIX_COLOR | OC_PIX_OCCUPY16BIT | 0x0032),
    OC_PIX_YUV8_UYV                               = (OC_PIX_COLOR | OC_PIX_OCCUPY24BIT | 0x0020),
    OC_PIX_YCBCR8_CBYCR                           = (OC_PIX_COLOR | OC_PIX_OCCUPY24BIT | 0x003A),
    OC_PIX_YCBCR422_8                             = (OC_PIX_COLOR | OC_PIX_OCCUPY16BIT | 0x003B),
    OC_PIX_YCBCR422_8_CBYCRY                      = (OC_PIX_COLOR | OC_PIX_OCCUPY16BIT | 0x0043),
    OC_PIX_YCBCR411_8_CBYYCRYY                    = (OC_PIX_COLOR | OC_PIX_OCCUPY12BIT | 0x003C),
    OC_PIX_YCBCR601_8_CBYCR                       = (OC_PIX_COLOR | OC_PIX_OCCUPY24BIT | 0x003D),
    OC_PIX_YCBCR601_422_8                         = (OC_PIX_COLOR | OC_PIX_OCCUPY16BIT | 0x003E),
    OC_PIX_YCBCR601_422_8_CBYCRY                  = (OC_PIX_COLOR | OC_PIX_OCCUPY16BIT | 0x0044),
    OC_PIX_YCBCR601_411_8_CBYYCRYY                = (OC_PIX_COLOR | OC_PIX_OCCUPY12BIT | 0x003F),
    OC_PIX_YCBCR709_8_CBYCR                       = (OC_PIX_COLOR | OC_PIX_OCCUPY24BIT | 0x0040),
    OC_PIX_YCBCR709_422_8                         = (OC_PIX_COLOR | OC_PIX_OCCUPY16BIT | 0x0041), 
    OC_PIX_YCBCR709_422_8_CBYCRY                  = (OC_PIX_COLOR | OC_PIX_OCCUPY16BIT | 0x0045),
    OC_PIX_YCBCR709_411_8_CBYYCRYY                = (OC_PIX_COLOR | OC_PIX_OCCUPY12BIT | 0x0042),

    //RGB Planar buffer format defines 
    OC_PIX_RGB8_PLANAR                            = (OC_PIX_COLOR | OC_PIX_OCCUPY24BIT | 0x0021),
    OC_PIX_RGB10_PLANAR                           = (OC_PIX_COLOR | OC_PIX_OCCUPY48BIT | 0x0022),
    OC_PIX_RGB12_PLANAR                           = (OC_PIX_COLOR | OC_PIX_OCCUPY48BIT | 0x0023),
    OC_PIX_RGB16_PLANAR                           = (OC_PIX_COLOR | OC_PIX_OCCUPY48BIT | 0x0024),
}OcPixelFormat;