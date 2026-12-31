#pragma once
#include "ImportCore.h"
#include <set>

namespace amglb {
// The SDK marks the closing CP itself. Do not ask a marked tail for a
// successor. Also handle an unmarked wrap and an end with a backlink.
template<class CP,class Visit,class Segment>
void WalkSpline(CP* first,bool closed,Visit visit,Segment segment){
    if(!first)throw Error("A:M returned an empty spline.");
    std::set<CP*> seen;
    CP* cp=first;
    uint32_t start=0,previous=0;
    while(true){
        if(!seen.insert(cp).second)throw Error("Unexpected native CP loop.");
        const auto id=visit(cp);
        if(cp==first)start=id;
        else segment(previous,id);
        CP* next=cp->IsLoop()?first:cp->GetNext();
        if(!next&&closed&&first->GetPrev()==cp)next=first;
        if(!next||next==first){
            const bool loop=next==first;
            if(closed!=loop||seen.size()<(loop?3u:2u))throw Error("A:M spline closure differs from the plan.");
            if(loop)segment(id,start);
            return;
        }
        previous=id;cp=next;
    }
}
}
