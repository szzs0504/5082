#pragma once

#include "OcStream.h"
#include "DeviceCaptureDlg.h"

class StreamPipeLine
{
public:
    StreamPipeLine(OcStream* Stream, DeviceCaptureControl *CaptureControl);
    ~StreamPipeLine();

    bool Start();
    void Stop();
    OcStreamBuffer* RetrieveBuffer();

private:
    void SaveNewBuffer(OcStreamBuffer* Buffer);
    static DWORD WINAPI StreamPipelineThreadHandle(LPVOID lpParam);
    HANDLE mHandle;
    bool mStartThread;
    OcStream* mStream;
    OcStreamBuffer * mLastStream;
    std::mutex mBufferLock;
    DeviceCaptureControl *mCaptureControl;
};

