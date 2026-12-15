#pragma once
#include <queue>
#include <vector>

#define RQ RenderQueue

#include "utility/vec.h"
#include "render/rendertask.h"

struct RenderTaskCompare {
    bool operator()(const RenderTask* a, const RenderTask* b) const {
        if (!a || !b) return a == nullptr && b != nullptr;
        return a->priority > b->priority; // nizsze priority rysuje sie wczesniej, wyzsze (np. tooltip) na wierzchu
    }
};

class RQ
{
public:
    static RQ& Get()
    {
        static RQ instance;
        return instance;
    }
    
    std::priority_queue<RenderTask*, std::vector<RenderTask*>, RenderTaskCompare> queue;


private:
    RQ() = default;

    RQ(const RQ&) = delete;
    RQ& operator=(const RQ&) = delete;
};