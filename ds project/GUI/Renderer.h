#ifndef RENDERER_H
#define RENDERER_H

#include <string>
#include "raylib.h"
#include "../model/TreeNode.h"
#include "../model/DynArray.h"
#include "LayoutEngine.h"
#include "AnimationController.h"

                                                           
                                                                                     
                                                       
class Renderer
{
private:
    struct Drawn
    {
        int id;
        float x, y;
        float scale;
        float alpha;
        bool ghost;
        int value;
    };

    DynArray<Drawn> drawn;
    float zoom, offX, offY;                                               
    bool autoFit;
    bool dragging;

    int findDrawn(int id) const;
    Vector2 toScreen(Rectangle canvas, float x, float y) const;

public:
    Renderer();

    void reset();                                                          
    void refit() { autoFit = true; }

                                            
    void handleView(Rectangle canvas, const LayoutEngine& layout);

                                                                                      
    void sync(float dt, Rectangle canvas, const LayoutEngine& layout,
              const LayoutEngine* previous, const AnimationController* anim);

                                                                                           
    void drawTree(Rectangle canvas, const LayoutEngine& layout, const AnimationController* anim,
                  const DynArray<int>& states, const DynArray<int>* notes, bool showTags, int hoverId);

                                             
    int nodeAt(Vector2 mouse, Rectangle canvas, const LayoutEngine& layout) const;

    static const char* TagFor(int state);
    static Color ColorFor(int state);
};

#endif
