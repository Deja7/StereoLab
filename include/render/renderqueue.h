#pragma once
#include <queue>

#define RQ RenderQueue

#include "utility/v2d.h"
#include "render/rendertask.h"
class RQ
{
public:
    static RQ& Get()
    {
        static RQ instance;
        return instance;
    }
    
    std::priority_queue<RenderTask*>queue;


private:
    RQ() = default;

    RQ(const RQ&) = delete;
    RQ& operator=(const RQ&) = delete;
};