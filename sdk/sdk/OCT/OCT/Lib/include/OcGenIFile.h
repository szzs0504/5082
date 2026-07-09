#pragma once
#include "OcGenINodeMap.h"
#include "OcStringList.h"

namespace OcGenInternalApi
{
    class GenIFile;
}

class OC_GENICAMLIB_API OcGenIFile
{
public:
    virtual ~OcGenIFile();
    static OcGenIFile* CreateGenIFile(OcGenINodeMap* NodeMap);

    typedef enum
    {
        Close = 0,
        Open,
        Reading,
        Writing,
    }OperationState;
    OperationState GetOperationState() const;

    OcResult GetFileNameList(OcStringList & FileNameList) const;
    OcResult SetSelectedFile(const OcString & FileName);
    bool IsAvailable() const;
    bool IsReadable() const;
    bool IsWritable() const;

    typedef enum
    {
        Read = 0,
        Write,
    }OpenMode;

    OcResult OpenFile(OpenMode Mode);
    OcResult CloseFile();
    uint64_t GetFileSize() const;
    uint64_t GetTransferSize() const;
    OcResult WriteFromLocalFile(OcString &FileName);
    OcResult ReadToLocalFile(OcString &FileName);
    OcResult WriteMemory(const uint8_t* Buffer, uint64_t Size, uint64_t &WrittenSize);
    OcResult ReadMemory(uint8_t* Buffer, uint64_t Size, uint64_t &ReadSize);

private:
    OcGenIFile();
    OcGenInternalApi::GenIFile* mFile;
};