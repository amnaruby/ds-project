#ifndef RENDERER_H
#define RENDERER_H

#include <string>
#include "raylib.h"
#include "../model/TreeNode.h"
#include "../model/DynArray.h"
#include "LayoutEngine.h"
#include "AnimationController.h"

// Draws trees (Binary / BST / AVL) and handles zoom + pan.
// Node positions are eased towards the layout every frame, so inserts, deletions and
// (later) rotations slide smoothly without extra code.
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
    float zoom, offX, offY;     // screen = canvas.xy + off + world * zoom
    bool autoFit;
    bool dragging;

    int findDrawn(int id) const;
    Vector2 toScreen(Rectangle canvas, float x, float y) const;

public:
    Renderer();

    void reset();               // forget all nodes (a new tree was loaded)
    void refit() { autoFit = true; }

    // Mouse wheel zoom and background drag.
    void handleView(Rectangle canvas, const LayoutEngine& layout);

    // Moves the drawn nodes towards the layout (call once per frame before drawTree).
    void sync(float dt, Rectangle canvas, const LayoutEngine& layout,
              const LayoutEngine* previous, const AnimationController* anim);

    // states: ST_* per node id.  notes: optional small number under each node (-1 = none).
    void drawTree(Rectangle canvas, const LayoutEngine& layout, const AnimationController* anim,
                  const DynArray<int>& states, const DynArray<int>* notes, bool showTags, int hoverId);

    // Id of the node under the mouse, or -1.
    int nodeAt(Vector2 mouse, Rectangle canvas, const LayoutEngine& layout) const;

    static const char* TagFor(int state);
    static Color ColorFor(int state);
};

#endif
