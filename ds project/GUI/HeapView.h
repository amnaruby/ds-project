#ifndef HEAPVIEW_H
#define HEAPVIEW_H

#include "raylib.h"
#include "../model/DynArray.h"
#include "AnimationController.h"
#include "LayoutEngine.h"

                                                                  
                                                                                           
                                                                                       
class HeapView
{
private:
    DynArray<int> startValues;
    int startActive;

    DynArray<int> values;                                                        
    DynArray<bool> sorted;
    int active;                                            
    LayoutEngine layout;

    void replay(const AnimationController& anim);

public:
    HeapView() : startActive(0), active(0) {}

                                                                                 
    void setSnapshot(const DynArray<int>& arr, int activeSize);

    int activeSize() const { return active; }
    int arraySize() const { return values.size(); }

                                                                                       
    void draw(Rectangle canvas, const AnimationController& anim, bool showTags);
};

#endif
