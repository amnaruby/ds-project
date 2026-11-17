#include "Sandbox.h"
#include "ScreenIds.h"

// ====================================================================================
//  TEMPORARY heap used only for the Sandbox heap tab / Act 4 demos.
//  It follows the event contract of Event.h exactly. When Person A's MaxHeap is ready,
//  replace the calls in Sandbox::heapOp / applySilently by MaxHeap calls that fill an
//  EventLog; nothing else in the GUI has to change.
// ====================================================================================
namespace
{
    void swapAt(DynArray<int>& a, int i, int j, int reason, EventLog* log)
    {
        if (log) log->add(Event::HEAP_SWAP, i, j, reason, a[i], a[j]);
        int t = a[i]; a[i] = a[j]; a[j] = t;
    }

    void siftUp(DynArray<int>& a, int i, EventLog* log)
    {
        while (i > 0)
        {
            int p = (i - 1) / 2;
            if (a[p] >= a[i]) break;
            swapAt(a, p, i, Event::REASON_SIFT_UP, log);
            i = p;
        }
    }

    void siftDown(DynArray<int>& a, int i, int size, int reason, EventLog* log)
    {
        while (true)
        {
            int l = 2 * i + 1, r = 2 * i + 2, big = i;
            if (l < size && a[l] > a[big]) big = l;
            if (r < size && a[r] > a[big]) big = r;
            if (big == i) break;
            swapAt(a, i, big, reason, log);
            i = big;
        }
    }

    // returns false if the heap is already sorted (no active-only insert possible)
    bool heapInsert(DynArray<int>& a, int& active, int v, EventLog* log, DynArray<int>* snapshotOut)
    {
        if (active != a.size()) return false;
        int n = a.size();
        a.push_back(v);
        if (snapshotOut) *snapshotOut = a;          // snapshot: new value sits just outside the heap
        if (log) log->add(Event::HEAP_SIZE_CHANGE, 0, 0, 0, n, n + 1);
        active = n + 1;
        siftUp(a, n, log);
        if (log) log->add(Event::DONE);
        return true;
    }

    void heapExtractStep(DynArray<int>& a, int& active, EventLog* log)
    {
        int size = active;
        int maxVal = a[0];
        if (log) log->add(Event::EXTRACT_MAX, 0, size, 0, maxVal, 0);
        if (size > 1) swapAt(a, 0, size - 1, Event::REASON_EXTRACT, log);
        if (log) log->add(Event::MARK_SORTED, size - 1, 0, 0, maxVal, 0);
        if (log) log->add(Event::HEAP_SIZE_CHANGE, 0, 0, 0, size, size - 1);
        active = size - 1;
        if (active > 1)
        {
            if (log) log->add(Event::HEAPIFY_START, 0, active);
            siftDown(a, 0, active, Event::REASON_SIFT_DOWN, log);
            if (log) log->add(Event::HEAPIFY_DONE, 0, active);
        }
    }

    bool heapExtract(DynArray<int>& a, int& active, EventLog* log)
    {
        if (active <= 0) return false;
        heapExtractStep(a, active, log);
        if (log) log->add(Event::DONE);
        return true;
    }

    bool heapSort(DynArray<int>& a, int& active, EventLog* log)
    {
        int n = a.size();
        if (n == 0 || active != n) return false;
        if (n > 1 && log) log->add(Event::HEAP_BUILD, n / 2 - 1, n);
        for (int i = n / 2 - 1; i >= 0; i--)
        {
            if (log) log->add(Event::HEAPIFY_START, i, n);
            siftDown(a, i, n, Event::REASON_BUILD, log);
            if (log) log->add(Event::HEAPIFY_DONE, i, n);
        }
        while (active > 0)
            heapExtractStep(a, active, log);
        if (log)
        {
            log->add(Event::HEAP_SORT_COMPLETE, n);
            log->add(Event::DONE);
        }
        return true;
    }
}

// ------------------------------------------------------------------ helpers
static int heightOf(TreeNode* n)
{
    if (!n) return 0;
    int l = heightOf(n->left), r = heightOf(n->right);
    return 1 + (l > r ? l : r);
}

static TreeNode* byValue(TreeNode* n, int v)
{
    if (!n) return NULL;
    if (n->value == v) return n;
    TreeNode* f = byValue(n->left, v);
    return f ? f : byValue(n->right, v);
}

Sandbox::Sandbox() : mode(M_BST), settings(NULL), heapActive(0), iterative(false), seed(12345u) {}

void Sandbox::start(Settings* s)
{
    settings = s;
    bt.clear();
    bst.clear();
    heapArr.clear();
    heapActive = 0;
    for (int i = 0; i < 3; i++) history[i].clear();
    anim.clear();
    if (settings) anim.setSpeed(settings->animSpeed);
    status = "Pick a tree type, type a number and press an operation.";
    mode = M_BST;
    setMode(M_BST);
}

TreeNode* Sandbox::rootNode() const
{
    if (mode == M_BINARY) return bt.getRoot();
    if (mode == M_BST) return (TreeNode*)bst.getRoot();
    return NULL;
}

void Sandbox::refreshLayout()
{
    if (mode == M_HEAP) layout.layoutHeap(0);
    else layout.layoutTree(rootNode());
}

void Sandbox::setMode(int m)
{
    mode = m;
    anim.clear();
    rend.reset();
    if (mode == M_HEAP) heapView.setSnapshot(heapArr, heapActive);
    refreshLayout();
}

int Sandbox::nextRandom(int limit)
{
    seed = seed * 1103515245u + 12345u;
    return (int)((seed >> 16) & 0x7fff) % limit;
}

void Sandbox::showEvents(const EventLog& log)
{
    anim.load(log, true);
    if (settings) anim.setSpeed(settings->animSpeed > 0 ? anim.getSpeed() : 1.0f);
}

void Sandbox::heapSnapshotAndPlay(const DynArray<int>& before, int beforeActive, const EventLog& log)
{
    heapView.setSnapshot(before, beforeActive);
    anim.load(log, true);
}

// ------------------------------------------------------------------ undo by replay
void Sandbox::applySilently(int m, int kind, int value)
{
    if (m == M_BINARY)
    {
        if (kind == UndoManager::OP_INSERT) bt.insertLevelOrder(value);
        else if (kind == UndoManager::OP_MIRROR) bt.mirror();
    }
    else if (m == M_BST)
    {
        if (kind == UndoManager::OP_INSERT) bst.insert(value);
        else if (kind == UndoManager::OP_DELETE) bst.remove(value);
    }
    else
    {
        if (kind == UndoManager::OP_INSERT) heapInsert(heapArr, heapActive, value, NULL, NULL);
        else if (kind == UndoManager::OP_EXTRACT) heapExtract(heapArr, heapActive, NULL);
        else if (kind == UndoManager::OP_SORT) heapSort(heapArr, heapActive, NULL);
    }
}

void Sandbox::rebuild(int m)
{
    if (m == M_BINARY) bt.clear();
    else if (m == M_BST) bst.clear();
    else { heapArr.clear(); heapActive = 0; }

    for (int i = 0; i < history[m].count(); i++)
        applySilently(m, history[m].kindAt(i), history[m].valueAt(i));
}

void Sandbox::undo()
{
    if (!history[mode].undo())
    {
        status = "Nothing to undo.";
        return;
    }
    rebuild(mode);
    anim.clear();
    rend.reset();
    if (mode == M_HEAP) heapView.setSnapshot(heapArr, heapActive);
    refreshLayout();
    status = "Undone (the structure was rebuilt from the remaining operations).";
}

void Sandbox::randomFill()
{
    int group = history[mode].beginGroup();
    int added = 0;
    for (int tries = 0; tries < 200 && added < 10; tries++)
    {
        int v = 1 + nextRandom(99);
        bool ok = true;
        if (mode == M_BST) ok = bst.insert(v);
        else if (mode == M_BINARY) bt.insertLevelOrder(v);
        else ok = heapInsert(heapArr, heapActive, v, NULL, NULL);
        if (ok)
        {
            history[mode].push(UndoManager::OP_INSERT, v, group);
            added++;
        }
        if (mode == M_HEAP && heapActive != heapArr.size()) break;
    }
    anim.clear();
    if (mode == M_HEAP) heapView.setSnapshot(heapArr, heapActive);
    refreshLayout();
    status = "Added " + UI::Num(added) + " random values.";
}

void Sandbox::clearAll()
{
    if (mode == M_BINARY) bt.clear();
    else if (mode == M_BST) bst.clear();
    else { heapArr.clear(); heapActive = 0; }
    history[mode].clear();
    anim.clear();
    rend.reset();
    if (mode == M_HEAP) heapView.setSnapshot(heapArr, heapActive);
    refreshLayout();
    status = "Cleared (this cannot be undone).";
}

// ------------------------------------------------------------------ operations
void Sandbox::binaryOp(int op)
{
    int a = inA.value(0);
    int cnt = 0;
    EventLog log;

    if (op == 0)   // insert
    {
        bt.insertLevelOrder(a);
        // the new node is the last one in level order
        int* ids = bt.levelOrder(cnt);
        int newId = ids[cnt - 1];
        delete[] ids;
        TreeNode* newNode = NULL;
        TreeNode** q = new TreeNode * [bt.size() + 1];
        int f = 0, r = 0;
        q[r++] = bt.getRoot();
        while (f < r)
        {
            TreeNode* c = q[f++];
            if (c->id == newId) { newNode = c; break; }
            if (c->left) q[r++] = c->left;
            if (c->right) q[r++] = c->right;
        }
        delete[] q;
        if (newNode)
        {
            int side = !newNode->parent ? -1 : newNode->parent->left == newNode ? 0 : 1;
            log.add(Event::INSERT, newNode->id, newNode->parent ? newNode->parent->id : -1, side, 0, a);
        }
        log.add(Event::DONE);
        history[M_BINARY].push(UndoManager::OP_INSERT, a);
        status = "Inserted " + UI::Num(a) + " at the next free spot (level order).";
        refreshLayout();
        showEvents(log);
        return;
    }
    if (op >= 1 && op <= 4)   // traversals
    {
        int* ids = NULL;
        const char* names[4] = { "Preorder", "Inorder", "Postorder", "Level order" };
        if (op == 1) ids = iterative ? bt.preorderIterative(cnt) : bt.preorder(cnt);
        else if (op == 2) ids = iterative ? bt.inorderIterative(cnt) : bt.inorder(cnt);
        else if (op == 3) ids = iterative ? bt.postorderIterative(cnt) : bt.postorder(cnt);
        else ids = iterative ? bt.levelOrderIterative(cnt) : bt.levelOrder(cnt);

        std::string seq;
        for (int i = 0; i < cnt; i++)
        {
            log.add(Event::VISIT, ids[i]);
            const NodePos* p = layout.find(ids[i]);
            if (p && p->node) seq += UI::Num(p->node->value) + " ";
        }
        delete[] ids;
        log.add(Event::DONE);
        status = std::string(names[op - 1]) + (iterative ? " (iterative): " : " (recursive): ") + seq;
        showEvents(log);
        return;
    }
    if (op == 5)   // mirror
    {
        bt.mirror();
        history[M_BINARY].push(UndoManager::OP_MIRROR, 0);
        status = "Mirrored the tree (children swapped everywhere).";
        refreshLayout();
        return;
    }
    if (op == 6)   // info
    {
        status = "nodes = " + UI::Num(bt.size()) + ",  height = " + UI::Num(bt.height()) +
            " (nodes),  diameter = " + UI::Num(bt.diameter()) + " (edges),  symmetric: " +
            (bt.isSymmetric() ? "yes" : "no");
        return;
    }
    if (op == 7)   // LCA of two values
    {
        TreeNode* x = byValue(bt.getRoot(), a);
        TreeNode* y = byValue(bt.getRoot(), inB.value(0));
        if (!x || !y) { status = "Both values must exist in the tree."; return; }
        TreeNode* l = bt.lca(x->id, y->id);
        int c1 = 0, c2 = 0;
        int* p1 = bt.pathTo(x->id, c1);
        int* p2 = bt.pathTo(y->id, c2);
        for (int i = 0; i < c1; i++) log.add(Event::VISIT, p1[i]);
        for (int i = 0; i < c2; i++) log.add(Event::VISIT, p2[i]);
        delete[] p1; delete[] p2;
        if (l) log.add(Event::HIGHLIGHT_SUBTREE, l->id, Event::MODE_RESULT);
        log.add(Event::DONE);
        status = l ? "Lowest common ancestor of " + UI::Num(a) + " and " + UI::Num(inB.value(0)) + " is " + UI::Num(l->value)
            : "No common ancestor.";
        showEvents(log);
    }
}

void Sandbox::bstOp(int op)
{
    int a = inA.value(0);
    int b = inB.value(0);
    EventLog log;

    if (op == 0)   // insert
    {
        bool ok = bst.insert(a, &log);
        log.add(Event::DONE);
        if (ok) { history[M_BST].push(UndoManager::OP_INSERT, a); status = "Inserted " + UI::Num(a) + "."; }
        else status = "Duplicate rejected: " + UI::Num(a) + " is already in the BST.";
    }
    else if (op == 1)   // delete
    {
        bool ok = bst.remove(a, &log);
        log.add(Event::DONE);
        if (ok) { history[M_BST].push(UndoManager::OP_DELETE, a); status = "Deleted " + UI::Num(a) + "."; }
        else status = "Key " + UI::Num(a) + " not found, nothing deleted.";
    }
    else if (op == 2)   // search
    {
        BSTNode* n = bst.search(a, &log);
        log.add(Event::DONE);
        status = n ? "Found " + UI::Num(a) + " after " + UI::Num(log.alarmSteps()) + " comparisons."
            : "Key " + UI::Num(a) + " not found (" + UI::Num(log.alarmSteps()) + " comparisons).";
    }
    else if (op == 3)   // range query
    {
        int cnt = 0;
        int* keys = bst.rangeQuery(a, b, cnt, &log);
        log.add(Event::DONE);
        status = "Keys in [" + UI::Num(a) + ", " + UI::Num(b) + "]: ";
        for (int i = 0; i < cnt; i++) status += UI::Num(keys[i]) + " ";
        if (cnt == 0) status += "(none)";
        status += "   visited " + UI::Num(log.alarmSteps()) + " rooms; grey = skipped subtrees.";
        delete[] keys;
    }
    else if (op == 4 || op == 5)   // min / max
    {
        BSTNode* cur = bst.getRoot();
        BSTNode* last = NULL;
        while (cur)
        {
            log.add(Event::VISIT, cur->id);
            last = cur;
            cur = (BSTNode*)(op == 4 ? cur->left : cur->right);
        }
        if (last) log.add(Event::HIGHLIGHT_SUBTREE, last->id, Event::MODE_RESULT);
        log.add(Event::DONE);
        status = last ? std::string(op == 4 ? "Minimum" : "Maximum") + " key is " + UI::Num(last->key) : "The tree is empty.";
    }
    else if (op == 6 || op == 7)   // successor / predecessor
    {
        BSTNode* n = bst.search(a, &log);
        BSTNode* r = n ? (op == 6 ? bst.successor(a) : bst.predecessor(a)) : NULL;
        if (r) log.add(Event::HIGHLIGHT_SUBTREE, r->id, Event::MODE_RESULT);
        log.add(Event::DONE);
        std::string w = op == 6 ? "successor" : "predecessor";
        status = !n ? "Key " + UI::Num(a) + " not found." : r ? "The " + w + " of " + UI::Num(a) + " is " + UI::Num(r->key) : UI::Num(a) + " has no " + w + ".";
    }
    refreshLayout();
    showEvents(log);
}

void Sandbox::heapOp(int op)
{
    int a = inA.value(0);
    EventLog log;
    DynArray<int> before;

    if (op == 0)   // insert
    {
        if (!heapInsert(heapArr, heapActive, a, &log, &before))
        {
            status = "The heap is already sorted. Use Clear or Undo first.";
            return;
        }
        history[M_HEAP].push(UndoManager::OP_INSERT, a);
        status = "Inserted " + UI::Num(a) + " at the end, then sifted up.";
        heapSnapshotAndPlay(before, heapActive - 1, log);
    }
    else if (op == 1)   // extract max
    {
        if (heapActive <= 0) { status = "Nothing left to extract."; return; }
        before = heapArr;
        int beforeActive = heapActive;
        int maxVal = heapArr[0];
        heapExtract(heapArr, heapActive, &log);
        history[M_HEAP].push(UndoManager::OP_EXTRACT, 0);
        status = "Extracted the maximum " + UI::Num(maxVal) + " into the sorted region.";
        heapSnapshotAndPlay(before, beforeActive, log);
    }
    else if (op == 2)   // heap sort
    {
        before = heapArr;
        int beforeActive = heapActive;
        if (!heapSort(heapArr, heapActive, &log))
        {
            status = heapArr.size() == 0 ? "The heap is empty - add some values first." : "Already sorted.";
            return;
        }
        history[M_HEAP].push(UndoManager::OP_SORT, 0);
        status = "Heap sort: build the max heap, then extract the maximum n times.";
        heapSnapshotAndPlay(before, beforeActive, log);
    }
}

// ------------------------------------------------------------------ frame
int Sandbox::frame(float dt)
{
    int next = Scr::NONE;
    Rectangle canvas = Theme::Canvas();
    Rectangle side = Theme::SidePanel();
    Vector2 mouse = GetMousePosition();

    anim.update(dt);
    refreshLayout();

    bool typing = inA.isFocused() || inB.isFocused();
    if (!typing)
    {
        if (IsKeyPressed(KEY_SPACE)) anim.toggle();
        if (IsKeyPressed(KEY_RIGHT)) anim.stepForward();
        if (IsKeyPressed(KEY_LEFT)) anim.stepBack();
    }
    bool zPressed = !typing && IsKeyPressed(KEY_Z);
    if (IsKeyPressed(KEY_ESCAPE)) next = Scr::MENU;

    // ---------- canvas
    DrawRectangleRec(canvas, Color{ 10, 8, 20, 255 });
    bool showTags = settings ? settings->showTags : true;
    int hover = -1;

    if (mode == M_HEAP)
        heapView.draw(canvas, anim, showTags);
    else
    {
        rend.handleView(canvas, layout);
        hover = rend.nodeAt(mouse, canvas, layout);
        rend.sync(dt, canvas, layout, NULL, &anim);
        anim.computeStates(rootNode(), states);
        rend.drawTree(canvas, layout, &anim, states, NULL, showTags, hover);
        if (layout.count() == 0)
            UI::TextCentered("Empty tree - type a number and press Insert, or Random", canvas, 20, Theme::TextDim());
    }

    // ---------- top bar
    DrawRectangle(0, 0, Theme::SCREEN_W, Theme::TOP_H, Theme::Panel());
    DrawLine(0, Theme::TOP_H, Theme::SCREEN_W, Theme::TOP_H, Theme::PanelEdge());
    UI::Text("SANDBOX", 16, 14, 28, Theme::Gold());
    UI::Text("Esc: menu   Space: play/pause   Left/Right: step   Z: undo   F: fit   wheel: zoom   drag: pan",
        Theme::SCREEN_W - 640, 20, 14, Theme::TextDim());

    // ---------- side panel
    UI::Panel(Rectangle{ side.x + 4, side.y + 4, side.width - 8, side.height - 8 });
    float y = side.y + 12;
    const char* tabs[4] = { "Binary", "BST", "AVL", "Heap" };
    for (int i = 0; i < 4; i++)
    {
        Rectangle r{ side.x + 10 + i * 88.0f, y, 84, 32 };
        bool avl = (i == 2);
        int tabMode = i == 3 ? M_HEAP : i;
        if (avl)
            UI::Button(r, "AVL (soon)", false, false, 14);
        else if (UI::Button(r, tabs[i], true, mode == tabMode))
            setMode(tabMode);
    }
    y += 44;

    inA.frame(Rectangle{ side.x + 50, y, 100, 30 }, "A:");
    bool needsB = (mode == M_BST) || (mode == M_BINARY);
    if (needsB) inB.frame(Rectangle{ side.x + 210, y, 100, 30 }, "B:");
    y += 40;

    // ---------- operation buttons (two columns)
    const char* binLabels[9] = { "Insert A", "Preorder", "Inorder", "Postorder", "Level order", "Mirror", "Height / diameter", "LCA of A, B", "" };
    const char* bstLabels[8] = { "Insert A", "Delete A", "Search A", "Range A..B", "Min", "Max", "Successor A", "Predecessor A" };
    const char* heapLabels[3] = { "Insert A", "Extract max", "Heap sort" };
    int opCount = mode == M_BINARY ? 8 : mode == M_BST ? 8 : 3;

    for (int i = 0; i < opCount; i++)
    {
        const char* label = mode == M_BINARY ? binLabels[i] : mode == M_BST ? bstLabels[i] : heapLabels[i];
        Rectangle r{ side.x + 10 + (i % 2) * 180.0f, y + (i / 2) * 36.0f, 172, 32 };
        if (UI::Button(r, label, true, false, 16))
        {
            if (mode == M_BINARY) binaryOp(i);
            else if (mode == M_BST) bstOp(i);
            else heapOp(i);
        }
    }
    y += ((opCount + 1) / 2) * 36.0f;

    float bx = side.x + 10;
    if (mode == M_BINARY)
    {
        if (UI::Button(Rectangle{ bx, y, 172, 32 }, iterative ? "Traversal: iterative" : "Traversal: recursive", true, false, 14))
            iterative = !iterative;
        bx += 180;
    }
    if (UI::Button(Rectangle{ bx, y, 82, 32 }, "Random", true, false, 16)) randomFill();
    if (UI::Button(Rectangle{ bx + 90, y, 82, 32 }, "Clear", true, false, 16)) clearAll();
    y += 42;

    float h = UI::WrappedText(status, Rectangle{ side.x + 12, y, side.width - 24, 70 }, 14, Theme::Text());
    (void)h;
    y += 74;

    Rectangle logR{ side.x + 8, y, side.width - 16, side.y + side.height - y - 10 };
    logPanel.draw(logR, anim.getLog(), anim.position());

    // ---------- toolbar
    Rectangle tb = Theme::Toolbar();
    DrawRectangleRec(tb, Theme::Panel());
    DrawLine(0, (int)tb.y, (int)tb.width, (int)tb.y, Theme::PanelEdge());
    float x = 8;
    if (UI::Button(Rectangle{ x, tb.y + 6, 80, 36 }, "Undo (Z)", history[mode].canUndo()) || (zPressed && history[mode].canUndo())) undo();
    x += 88;
    if (UI::Button(Rectangle{ x, tb.y + 6, 36, 36 }, "<", anim.hasLog())) anim.stepBack();
    x += 42;
    if (UI::Button(Rectangle{ x, tb.y + 6, 80, 36 }, anim.playing() ? "Pause" : "Play", anim.hasLog())) anim.toggle();
    x += 86;
    if (UI::Button(Rectangle{ x, tb.y + 6, 36, 36 }, ">", anim.hasLog())) anim.stepForward();
    x += 42;
    if (UI::Button(Rectangle{ x, tb.y + 6, 80, 36 }, "Replay", anim.hasLog())) anim.restart();
    x += 92;
    if (UI::Button(Rectangle{ x, tb.y + 6, 36, 36 }, "-")) anim.setSpeed(anim.getSpeed() / 1.5f);
    UI::TextCentered("speed " + UI::Num((int)(anim.getSpeed() * 100)) + "%", Rectangle{ x + 38, tb.y + 6, 90, 36 }, 14, Theme::Text());
    if (UI::Button(Rectangle{ x + 130, tb.y + 6, 36, 36 }, "+")) anim.setSpeed(anim.getSpeed() * 1.5f);
    x += 176;
    if (mode != M_HEAP && UI::Button(Rectangle{ x, tb.y + 6, 70, 36 }, "Fit (F)")) rend.refit();

    // scrubber text
    if (anim.hasLog())
        UI::Text("event " + UI::Num(anim.position()) + " / " + UI::Num(anim.size()) + "   alarm steps so far: " + UI::Num(anim.alarmSoFar()),
            canvas.x + canvas.width - 330, tb.y + 16, 14, Theme::TextDim());

    // ---------- tooltip for tree nodes
    if (hover >= 0)
    {
        const NodePos* p = layout.find(hover);
        if (p && p->node)
            UI::Tooltip(mouse, "Room " + UI::Num(hover) + "\nkey / value: " + UI::Num(p->node->value) +
                "\ndepth: " + UI::Num(p->depth) + "\nheight: " + UI::Num(heightOf(p->node)));
    }
    return next;
}
