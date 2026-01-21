#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <tiffio.h>
#include <tiffio.hxx>

// 禁止显示 libtiff 的警告和错误信息，保持日志干净
static void TIFFErrorHandler(const char* module, const char* fmt, va_list ap) { }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *Data, size_t Size) {
    // 忽略太小的输入
    if (Size < 10) {
        return 0;
    }

    // 设置静默错误处理
    TIFFSetErrorHandler(TIFFErrorHandler);
    TIFFSetWarningHandler(TIFFErrorHandler);

    // 将随机数据(Data)包装成流，伪装成一个文件
    std::istringstream s(std::string(Data, Data + Size));
    
    // 调用 libtiff 接口打开这个“文件”
    TIFF *tif = TIFFStreamOpen("MemTIFF", &s);
    if (!tif) {
        return 0;
    }

    uint32 w, h;
    uint32 *raster;

    // 尝试读取 TIFF 头部信息
    if (TIFFGetField(tif, TIFFTAG_IMAGEWIDTH, &w) &&
        TIFFGetField(tif, TIFFTAG_IMAGELENGTH, &h)) {
        
        // 限制图片大小，防止内存耗尽 (OOM)
        if (w * h < 4096 * 4096) { 
            uint32 npixels = w * h;
            raster = (uint32 *) _TIFFmalloc(npixels * sizeof(uint32));
            if (raster != NULL) {
                // *** 关键点 ***
                // 这行代码会触发底层的解码逻辑，进而触发我们即将埋下的漏洞
                TIFFReadRGBAImage(tif, w, h, raster, 0);
                _TIFFfree(raster);
            }
        }
    }

    TIFFClose(tif);
    return 0;
}
