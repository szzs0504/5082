#include "stdafx.h"
#include "StreamPipeLine.h"


StreamPipeLine::StreamPipeLine(OcStream* Stream, DeviceCaptureControl *CaptureControl)
{
    mStream = Stream;
    mStartThread = false;
    mHandle = NULL;
    mCaptureControl = CaptureControl;
    mLastStream = NULL;
}


StreamPipeLine::~StreamPipeLine()
{
    Stop();
}

bool StreamPipeLine::Start()
{
    if (!mStream)
        return false;

    if (mHandle)
        return false;

    mStartThread = true;
    mHandle = CreateThread(NULL, 0, StreamPipelineThreadHandle, this, 0, NULL);
    return true;
}

void StreamPipeLine::Stop()
{
    if (!mStream)
        return;

    if (!mHandle)
        return;

    mStartThread = false;
    while (mHandle)
        Sleep(100);

    mBufferLock.lock();

    if (mLastStream)
    {
        mStream->QueueBuffer(mLastStream);
        mLastStream = NULL;
    }

    mBufferLock.unlock();
}

OcStreamBuffer * StreamPipeLine::RetrieveBuffer()
{
    mBufferLock.lock();

    OcStreamBuffer * NewBuffer = mLastStream;
    mLastStream = NULL;

    mBufferLock.unlock();
    
    return NewBuffer;
}

void StreamPipeLine::SaveNewBuffer(OcStreamBuffer * Buffer)
{
    mBufferLock.lock();

    if (mLastStream)
    {
        mStream->QueueBuffer(mLastStream);
        mLastStream = NULL;
    }
    mLastStream = Buffer;

    mBufferLock.unlock();
}

DWORD StreamPipeLine::StreamPipelineThreadHandle(LPVOID lpParam)
{
    //SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);

    StreamPipeLine* mThis = (StreamPipeLine*)lpParam;
    OcResult Result;
    OcStreamBuffer* Buffer = NULL;

    while (mThis->mStartThread)
    {
        if (!mThis->mStream->IsOpen())
        {
            Sleep(1);
            continue;
        }

        Result = mThis->mStream->RetrieveBuffer(&Buffer, 5);
        if (Result.IsOK())
        {
            OutputDebugString(_T("[CAPTURE] StreamPipeline: retrieved buffer, calling Capture()\n"));
            mThis->mCaptureControl->Capture(Buffer);
            mThis->SaveNewBuffer(Buffer);
        }
    }

    mThis->mHandle = NULL;
    return 0;
}
