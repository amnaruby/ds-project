#include "Sandbox.h"
#include "ScreenIds.h"

static void copyStr(char* dst, const char* src, int maxLen)
{
    int i = 0;
    while (src[i] != '\0' && i < maxLen - 1)
    {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void appendStr(char* dst, const char* src, int maxLen)
{
    int i = 0;
    while (dst[i] != '\0' && i < maxLen - 1) i++;
    int j = 0;
    while (src[j] != '\0' && i < maxLen - 1)
    {
        dst[i++] = src[j++];
    }
    dst[i] = '\0';
}

static void appendInt(char* dst, int val, int maxLen)
{
    char numBuf[32];
    if (val == 0)
    {
        appendStr(dst, "0", maxLen);
        return;
    }
    bool neg = false;
    unsigned int u = 0;
    if (val < 0)
    {
        neg = true;
        u = (unsigned int)(-(val + 1)) + 1u;
    }
    else
    {
        u = (unsigned int)val;
    }
    int pos = 0;
    while (u > 0 && pos < 30)
    {
        numBuf[pos++] = (char)('0' + (u % 10u));
        u /= 10u;
    }
    if (neg && pos < 30) numBuf[pos++] = '-';
    numBuf[pos] = '\0';

    char rev[32];
    for (int k = 0; k < pos; k++) rev[k] = numBuf[pos - 1 - k];
    rev[pos] = '\0';
    appendStr(dst, rev, maxLen);
}

static int heightOf(TreeNode* n)
{
    if (!n) return 0;
    int l = heightOf(n->left);
    int r = heightOf(n->right);
    return 1 + (l > r ? l : r);
}

static TreeNode* byValue(TreeNode* n, int v)
{
    if (!n) return NULL;
    if (n->value == v) return n;
    TreeNode* f = byValue(n->left, v);
    if (f) return f;
    return byValue(n->right, v);
}

Sandbox::Sandbox()
{
    mode = M_BST;
    settings = NULL;
    iterative = false;
    seed = 12345u;
    status[0] = '\0';
}

void Sandbox::setStatus(const char* text)
{
    copyStr(status, text, 256);
}

void Sandbox::setStatusNum(const char* prefix, int val)
{
    copyStr(status, prefix, 256);
    appendInt(status, val, 256);
}

void Sandbox::start(Settings* s)
{
    settings = s;
    bt.clear();
    bst.clear();
    avl.clear();
    heap.clear();
    for (int i = 0; i < 4; i++)
    {
        history[i].clear();
    }
    anim.clear();
    if (settings) anim.setSpeed(settings->animSpeed);
    setStatus("Pick a type, enter a number and press an operation.");
    mode = M_BST;
    setMode(M_BST);
}

TreeNode* Sandbox::rootNode() const
{
    if (mode == M_BINARY) return bt.getRoot();
    if (mode == M_BST) return (TreeNode*)bst.getRoot();
    if (mode == M_AVL) return (TreeNode*)avl.getRoot();
    return NULL;
}

void Sandbox::refreshLayout()
{
    if (mode == M_HEAP) layout.layoutHeap(heap.getTotalSize());
    else layout.layoutTree(rootNode());
}

void Sandbox::syncHeapSnapshot(const int* src, int total, int active)
{
    DynArray<int> snap;
    for (int i = 0; i < total; i++)
    {
        snap.push_back(src[i]);
    }
    heapView.setSnapshot(snap, active);
}

void Sandbox::setMode(int m)
{
    mode = m;
    anim.clear();
    rend.reset();
    if (mode == M_HEAP) syncHeapSnapshot(heap.getArray(), heap.getTotalSize(), heap.getSize());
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
    else if (m == M_AVL)
    {
        if (kind == UndoManager::OP_INSERT) avl.insert(value);
        else if (kind == UndoManager::OP_DELETE) avl.remove(value);
    }
    else
    {
        if (kind == UndoManager::OP_INSERT) heap.insert(value);
        else if (kind == UndoManager::OP_EXTRACT) heap.extractMax();
        else if (kind == UndoManager::OP_SORT) heap.heapSortInPlace();
    }
}

void Sandbox::rebuild(int m)
{
    if (m == M_BINARY) bt.clear();
    else if (m == M_BST) bst.clear();
    else if (m == M_AVL)
    {
        avl.clear();
        avl.resetRotationCount();
    }
    else
    {
        heap.clear();
        heap.resetStats();
    }

    for (int i = 0; i < history[m].count(); i++)
    {
        applySilently(m, history[m].kindAt(i), history[m].valueAt(i));
    }
}

void Sandbox::undo()
{
    if (!history[mode].undo())
    {
        setStatus("Nothing to undo.");
        return;
    }
    rebuild(mode);
    anim.clear();
    rend.reset();
    if (mode == M_HEAP) syncHeapSnapshot(heap.getArray(), heap.getTotalSize(), heap.getSize());
    refreshLayout();
    setStatus("Undone successfully.");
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
        else if (mode == M_AVL) ok = avl.insert(v);
        else if (mode == M_BINARY) bt.insertLevelOrder(v);
        else ok = heap.insert(v);

        if (ok)
        {
            history[mode].push(UndoManager::OP_INSERT, v, group);
            added++;
        }
        if (mode == M_HEAP && heap.getSize() != heap.getTotalSize()) break;
    }
    anim.clear();
    if (mode == M_HEAP) syncHeapSnapshot(heap.getArray(), heap.getTotalSize(), heap.getSize());
    refreshLayout();
    setStatusNum("Added random values: ", added);
}

void Sandbox::clearAll()
{
    if (mode == M_BINARY) bt.clear();
    else if (mode == M_BST) bst.clear();
    else if (mode == M_AVL)
    {
        avl.clear();
        avl.resetRotationCount();
    }
    else
    {
        heap.clear();
        heap.resetStats();
    }
    history[mode].clear();
    anim.clear();
    rend.reset();
    if (mode == M_HEAP) syncHeapSnapshot(heap.getArray(), heap.getTotalSize(), heap.getSize());
    refreshLayout();
    setStatus("Cleared.");
}

void Sandbox::binaryOp(int op)
{
    int a = inA.value(0);
    int cnt = 0;
    EventLog log;

    if (op == 0)
    {
        bt.insertLevelOrder(a);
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
            if (c->id == newId)
            {
                newNode = c;
                break;
            }
            if (c->left) q[r++] = c->left;
            if (c->right) q[r++] = c->right;
        }
        delete[] q;

        if (newNode)
        {
            int side = !newNode->parent ? -1 : (newNode->parent->left == newNode ? 0 : 1);
            log.add(Event::INSERT, newNode->id, newNode->parent ? newNode->parent->id : -1, side, 0, a);
        }
        log.add(Event::DONE);
        history[M_BINARY].push(UndoManager::OP_INSERT, a);
        setStatusNum("Inserted in level order: ", a);
        refreshLayout();
        showEvents(log);
        return;
    }

    if (op >= 1 && op <= 4)
    {
        int* ids = NULL;
        const char* names[4] = { "Preorder: ", "Inorder: ", "Postorder: ", "Level order: " };
        if (op == 1) ids = iterative ? bt.preorderIterative(cnt) : bt.preorder(cnt);
        else if (op == 2) ids = iterative ? bt.inorderIterative(cnt) : bt.inorder(cnt);
        else if (op == 3) ids = iterative ? bt.postorderIterative(cnt) : bt.postorder(cnt);
        else ids = iterative ? bt.levelOrderIterative(cnt) : bt.levelOrder(cnt);

        copyStr(status, names[op - 1], 256);
        for (int i = 0; i < cnt; i++)
        {
            log.add(Event::VISIT, ids[i]);
            const NodePos* p = layout.find(ids[i]);
            if (p && p->node)
            {
                appendInt(status, p->node->value, 256);
                appendStr(status, " ", 256);
            }
        }
        delete[] ids;
        log.add(Event::DONE);
        showEvents(log);
        return;
    }

    if (op == 5)
    {
        bt.mirror();
        history[M_BINARY].push(UndoManager::OP_MIRROR, 0);
        setStatus("Mirrored tree.");
        refreshLayout();
        return;
    }

    if (op == 6)
    {
        copyStr(status, "nodes=", 256);
        appendInt(status, bt.size(), 256);
        appendStr(status, " h=", 256);
        appendInt(status, bt.height(), 256);
        appendStr(status, " diam=", 256);
        appendInt(status, bt.diameter(), 256);
        return;
    }

    if (op == 7)
    {
        TreeNode* x = byValue(bt.getRoot(), a);
        TreeNode* y = byValue(bt.getRoot(), inB.value(0));
        if (!x || !y)
        {
            setStatus("Both values must exist.");
            return;
        }
        TreeNode* l = bt.lca(x->id, y->id);
        int c1 = 0, c2 = 0;
        int* p1 = bt.pathTo(x->id, c1);
        int* p2 = bt.pathTo(y->id, c2);
        for (int i = 0; i < c1; i++) log.add(Event::VISIT, p1[i]);
        for (int i = 0; i < c2; i++) log.add(Event::VISIT, p2[i]);
        delete[] p1;
        delete[] p2;
        if (l) log.add(Event::HIGHLIGHT_SUBTREE, l->id, Event::MODE_RESULT);
        log.add(Event::DONE);
        if (l) setStatusNum("LCA value = ", l->value);
        else setStatus("No LCA found.");
        showEvents(log);
    }
}

void Sandbox::bstOp(int op)
{
    int a = inA.value(0);
    int b = inB.value(0);
    EventLog log;

    if (op == 0)
    {
        bool ok = bst.insert(a, &log);
        log.add(Event::DONE);
        if (ok)
        {
            history[M_BST].push(UndoManager::OP_INSERT, a);
            setStatusNum("Inserted ", a);
        }
        else setStatusNum("Duplicate rejected: ", a);
    }
    else if (op == 1)
    {
        bool ok = bst.remove(a, &log);
        log.add(Event::DONE);
        if (ok)
        {
            history[M_BST].push(UndoManager::OP_DELETE, a);
            setStatusNum("Deleted ", a);
        }
        else setStatusNum("Key not found: ", a);
    }
    else if (op == 2)
    {
        BSTNode* n = bst.search(a, &log);
        log.add(Event::DONE);
        if (n) setStatusNum("Found ", a);
        else setStatusNum("Not found: ", a);
    }
    else if (op == 3)
    {
        int cnt = 0;
        int* keys = bst.rangeQuery(a, b, cnt, &log);
        log.add(Event::DONE);
        copyStr(status, "Range: ", 256);
        for (int i = 0; i < cnt; i++)
        {
            appendInt(status, keys[i], 256);
            appendStr(status, " ", 256);
        }
        delete[] keys;
    }
    else if (op == 4 || op == 5)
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
        if (last) setStatusNum(op == 4 ? "Min = " : "Max = ", last->key);
        else setStatus("Tree is empty.");
    }
    else if (op == 6 || op == 7)
    {
        BSTNode* n = bst.search(a, &log);
        BSTNode* r = n ? (op == 6 ? bst.successor(a) : bst.predecessor(a)) : NULL;
        if (r) log.add(Event::HIGHLIGHT_SUBTREE, r->id, Event::MODE_RESULT);
        log.add(Event::DONE);
        if (r) setStatusNum("Result = ", r->key);
        else setStatus("None.");
    }

    refreshLayout();
    showEvents(log);
}

void Sandbox::avlOp(int op)
{
    int a = inA.value(0);
    int b = inB.value(0);
    EventLog log;

    if (op == 0)
    {
        bool ok = avl.insert(a, &log);
        log.add(Event::DONE);
        if (ok)
        {
            history[M_AVL].push(UndoManager::OP_INSERT, a);
            copyStr(status, "AVL insert ok | rot=", 256);
            appendInt(status, (int)avl.getRotationCount(), 256);
            appendStr(status, Validator::validateAVL(avl) ? " | valid=YES" : " | valid=NO", 256);
        }
        else setStatusNum("Duplicate rejected: ", a);
    }
    else if (op == 1)
    {
        bool ok = avl.remove(a, &log);
        log.add(Event::DONE);
        if (ok)
        {
            history[M_AVL].push(UndoManager::OP_DELETE, a);
            copyStr(status, "AVL delete ok | rot=", 256);
            appendInt(status, (int)avl.getRotationCount(), 256);
            appendStr(status, Validator::validateAVL(avl) ? " | valid=YES" : " | valid=NO", 256);
        }
        else setStatusNum("Key not found: ", a);
    }
    else if (op == 2)
    {
        AVLNode* n = avl.search(a, &log);
        log.add(Event::DONE);
        if (n)
        {
            copyStr(status, "Found key=", 256);
            appendInt(status, a, 256);
            appendStr(status, " BF=", 256);
            appendInt(status, avl.balanceFactor(n), 256);
            appendStr(status, " H=", 256);
            appendInt(status, n->height, 256);
            appendStr(status, " S=", 256);
            appendInt(status, n->size, 256);
        }
        else setStatusNum("Not found: ", a);
    }
    else if (op == 3)
    {
        int cnt = avl.countInRange(a, b);
        log.add(Event::DONE);
        setStatusNum("Range count = ", cnt);
    }
    else if (op == 4 || op == 5)
    {
        AVLNode* ext = (op == 4) ? avl.findMin() : avl.findMax();
        if (ext) log.add(Event::HIGHLIGHT_SUBTREE, ext->id, Event::MODE_RESULT);
        log.add(Event::DONE);
        if (ext) setStatusNum(op == 4 ? "AVL Min = " : "AVL Max = ", ext->key);
        else setStatus("AVL empty.");
    }
    else if (op == 6)
    {
        int val = avl.kthSmallest(a);
        AVLNode* kn = avl.kth(a);
        if (kn) log.add(Event::HIGHLIGHT_SUBTREE, kn->id, Event::MODE_RESULT);
        log.add(Event::DONE);
        if (kn) setStatusNum("k-th value = ", val);
        else setStatus("k out of range.");
    }
    else if (op == 7)
    {
        int r = avl.rank(a);
        log.add(Event::DONE);
        setStatusNum("Rank = ", r);
    }

    refreshLayout();
    showEvents(log);
}

void Sandbox::heapOp(int op)
{
    int a = inA.value(0);
    EventLog log;
    DynArray<int> before;
    for (int i = 0; i < heap.getTotalSize(); i++)
    {
        before.push_back(heap.getArray()[i]);
    }
    int beforeActive = heap.getSize();

    if (op == 0)
    {
        if (!heap.insert(a, &log))
        {
            setStatus("Heap already sorted. Clear or Undo first.");
            return;
        }
        log.add(Event::DONE);
        history[M_HEAP].push(UndoManager::OP_INSERT, a);
        copyStr(status, "Inserted into MaxHeap | valid=", 256);
        appendStr(status, Validator::validateMaxHeap(heap) ? "YES" : "NO", 256);
        heapSnapshotAndPlay(before, heap.getSize() - 1, log);
    }
    else if (op == 1)
    {
        if (heap.getSize() <= 0)
        {
            setStatus("Nothing left to extract.");
            return;
        }
        int maxVal = heap.peekMax();
        heap.extractMax(&log);
        log.add(Event::DONE);
        history[M_HEAP].push(UndoManager::OP_EXTRACT, 0);
        copyStr(status, "Extracted max ", 256);
        appendInt(status, maxVal, 256);
        appendStr(status, Validator::validateMaxHeap(heap) ? " | valid=YES" : " | valid=NO", 256);
        heapSnapshotAndPlay(before, beforeActive, log);
    }
    else if (op == 2)
    {
        if (!heap.heapSortInPlace(&log))
        {
            setStatus("Heap is empty or already sorted.");
            return;
        }
        history[M_HEAP].push(UndoManager::OP_SORT, 0);
        copyStr(status, "HeapSort done | swaps=", 256);
        appendInt(status, (int)heap.getSwaps(), 256);
        heapSnapshotAndPlay(before, beforeActive, log);
    }
}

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

    DrawRectangleRec(canvas, Color{ 10, 8, 20, 255 });
    int hover = -1;

    if (mode == M_HEAP)
    {
        heapView.draw(canvas, anim);
    }
    else
    {
        rend.handleView(canvas, layout);
        hover = rend.nodeAt(mouse, canvas, layout);
        rend.sync(dt, canvas, layout, NULL, &anim);
        anim.computeStates(rootNode(), states);
        rend.drawTree(canvas, layout, &anim, states, NULL, hover);
        if (layout.count() == 0)
        {
            UI::TextCentered("Empty tree - type a number and press Insert, or Random", canvas, 20, Theme::TextDim());
        }
    }

    DrawRectangle(0, 0, Theme::SCREEN_W, Theme::TOP_H, Theme::Panel());
    DrawLine(0, Theme::TOP_H, Theme::SCREEN_W, Theme::TOP_H, Theme::PanelEdge());
    UI::Text("SANDBOX", 16, 14, 28, Theme::Gold());
    UI::Text("Esc: menu   Space: play/pause   Left/Right: step   Z: undo   F: fit   wheel: zoom   drag: pan",
        Theme::SCREEN_W - 640, 20, 14, Theme::TextDim());

    UI::Panel(Rectangle{ side.x + 4, side.y + 4, side.width - 8, side.height - 8 });
    float y = side.y + 12;
    const char* tabs[4] = { "Binary", "BST", "AVL", "Heap" };
    int tabModes[4] = { M_BINARY, M_BST, M_AVL, M_HEAP };
    for (int i = 0; i < 4; i++)
    {
        Rectangle r{ side.x + 10 + i * 88.0f, y, 84, 32 };
        if (UI::Button(r, tabs[i], true, mode == tabModes[i]))
        {
            setMode(tabModes[i]);
        }
    }
    y += 44;

    inA.frame(Rectangle{ side.x + 50, y, 100, 30 }, "A:");
    if (mode != M_HEAP)
    {
        const char* bLabel = mode == M_BINARY ? "LCA B:" : "Range B:";
        inB.frame(Rectangle{ side.x + 260, y, 80, 30 }, bLabel);
    }
    y += 40;

    const char* binLabels[8] = { "Insert A", "Preorder", "Inorder", "Postorder", "Level order", "Mirror", "Height / diameter", "LCA of A, B" };
    const char* bstLabels[8] = { "Insert A", "Delete A", "Search A", "Range A..B", "Min", "Max", "Successor A", "Predecessor A" };
    const char* avlLabels[8] = { "Insert A", "Delete A", "Search A", "Count A..B", "Min", "Max", "k-th (A)", "Rank A" };
    const char* heapLabels[3] = { "Insert A", "Extract max", "Heap sort" };
    int opCount = (mode == M_HEAP) ? 3 : 8;

    for (int i = 0; i < opCount; i++)
    {
        const char* label = (mode == M_BINARY) ? binLabels[i]
            : (mode == M_BST) ? bstLabels[i]
            : (mode == M_AVL) ? avlLabels[i]
            : heapLabels[i];
        Rectangle r{ side.x + 10 + (i % 2) * 180.0f, y + (i / 2) * 36.0f, 172, 32 };
        if (UI::Button(r, label, true, false, 16))
        {
            if (mode == M_BINARY) binaryOp(i);
            else if (mode == M_BST) bstOp(i);
            else if (mode == M_AVL) avlOp(i);
            else heapOp(i);
        }
    }
    y += ((opCount + 1) / 2) * 36.0f;

    float bx = side.x + 10;
    if (mode == M_BINARY)
    {
        if (UI::Button(Rectangle{ bx, y, 172, 32 }, iterative ? "Traversal: iterative" : "Traversal: recursive", true, false, 14))
        {
            iterative = !iterative;
        }
        bx += 180;
    }
    if (UI::Button(Rectangle{ bx, y, 82, 32 }, "Random", true, false, 16)) randomFill();
    if (UI::Button(Rectangle{ bx + 90, y, 82, 32 }, "Clear", true, false, 16)) clearAll();
    y += 42;

    UI::WrappedText(status, Rectangle{ side.x + 12, y, side.width - 24, 70 }, 14, Theme::Text());
    y += 74;

    Rectangle logR{ side.x + 8, y, side.width - 16, side.y + side.height - y - 10 };
    logPanel.draw(logR, anim.getLog(), anim.position());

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

    if (anim.hasLog())
    {
        UI::Text("event " + UI::Num(anim.position()) + " / " + UI::Num(anim.size()) + "   alarm steps so far: " + UI::Num(anim.alarmSoFar()),
            canvas.x + canvas.width - 330, tb.y + 16, 14, Theme::TextDim());
    }

    if (hover >= 0)
    {
        const NodePos* p = layout.find(hover);
        if (p && p->node)
        {
            char tip[192];
            copyStr(tip, "Room ", 192);
            appendInt(tip, hover, 192);
            appendStr(tip, " | val=", 192);
            appendInt(tip, p->node->value, 192);
            appendStr(tip, " | depth=", 192);
            appendInt(tip, p->depth, 192);
            appendStr(tip, " | h=", 192);
            appendInt(tip, heightOf(p->node), 192);
            if (mode == M_AVL)
            {
                AVLNode* an = (AVLNode*)p->node;
                appendStr(tip, " | BF=", 192);
                appendInt(tip, avl.balanceFactor(an), 192);
                appendStr(tip, " | S=", 192);
                appendInt(tip, an->size, 192);
            }
            UI::Tooltip(mouse, tip);
        }
    }
    return next;
}
