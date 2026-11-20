#include "LevelScreen.h"
#include "ScreenIds.h"
#include "HUD.h"
#include "../model/Validator.h"
#include <cmath>

static int subtreeHeight(TreeNode* n)
{
    if (!n) return 0;
    int l = subtreeHeight(n->left);
    int r = subtreeHeight(n->right);
    return 1 + (l > r ? l : r);
}

static TreeNode* findByValue(TreeNode* n, int v)
{
    if (!n) return NULL;
    if (n->value == v) return n;
    TreeNode* f = findByValue(n->left, v);
    return f ? f : findByValue(n->right, v);
}

LevelScreen::LevelScreen()
    : levelIndex(0), hasNext(false), settings(NULL), treeMode(0), useHeap(false),
    stage(ST_MAIN), round(0), pos(0), currentId(-1), selectedId(-1), idA(-1), idB(-1),
    lcaId(-1), labelled(0), targetCount(0), expectedRotType(0), pendingWinAfterAnim(false),
    workActive(0), swapPickA(-1), hintId(-1), hintTimer(0), flashId(-1), flashTimer(0),
    messageColor(WHITE), messageTimer(0), finished(false), finishSuccess(false), endTimer(0)
{
}

TreeNode* LevelScreen::rootNode() const
{
    if (treeMode == 1) return (TreeNode*)bst.getRoot();
    if (treeMode == 2) return (TreeNode*)avl.getRoot();
    return bt.getRoot();
}

void LevelScreen::say(const std::string& text, Color c)
{
    message = text;
    messageColor = c;
    messageTimer = 3.5f;
}

void LevelScreen::setMark(int id, int value)
{
    if (id < 0) return;
    while (marks.size() <= id) marks.push_back(0);
    marks[id] = value;
}

void LevelScreen::refreshLayout()
{
    if (useHeap) layout.layoutHeap(workHeap.size());
    else layout.layoutTree(rootNode());
}

bool LevelScreen::isWorkMaxHeap() const
{
    for (int i = 0; i < workActive; i++)
    {
        int l = 2 * i + 1;
        int r = 2 * i + 2;
        if (l < workActive && workHeap[i] < workHeap[l]) return false;
        if (r < workActive && workHeap[i] < workHeap[r]) return false;
    }
    return true;
}

void LevelScreen::syncWorkHeapView()
{
    heapView.setSnapshot(workHeap, workActive);
}

int LevelScreen::predictRotationForInsert(int key) const
{
    AVL twin;
    int n = def.keys.size();
    for (int i = 0; i < n; i++) twin.insert(def.keys[i]);
    EventLog log;
    twin.insert(key, &log);
    for (int i = 0; i < log.size(); i++)
    {
        // A's AVL records every rotation as ONE event of type Event::ROTATE.
        // Its field "a" holds the case: ROT_LL = 0, ROT_RR = 1, ROT_LR = 2, ROT_RL = 3.
        if (log.get(i).type == Event::ROTATE)
            return log.get(i).a + 1;           // 1 = LL, 2 = RR, 3 = LR, 4 = RL (0 = no rotation)
    }
    return 0;
}

// ------------------------------------------------------------------ setup
void LevelScreen::loadRound()
{
    int order = def.orders.size() > 0 ? def.orders[round] : 0;
    int cnt = 0;
    int* ids = order == 0 ? bt.preorder(cnt) : order == 1 ? bt.inorder(cnt)
        : order == 2 ? bt.postorder(cnt) : bt.levelOrder(cnt);
    expected.clear();
    for (int i = 0; i < cnt; i++) expected.push_back(ids[i]);
    delete[] ids;
    pos = 0;
    marks.clear();
}

void LevelScreen::start(const LevelDef& level, int index, bool nextExists, Settings* s)
{
    def = level;
    levelIndex = index;
    hasNext = nextExists;
    settings = s;

    bt.clear();
    bst.clear();
    avl.clear();
    avl.resetRotationCount();
    heap.clear();
    heap.resetStats();

    rend.reset();
    anim.clear();
    playLog.clear();
    states.clear();
    marks.clear();
    notes.clear();
    workHeap.clear();
    input.clear();
    input.setFocus(false);

    stage = ST_MAIN;
    round = 0;
    pos = 0;
    expected.clear();
    currentId = selectedId = idA = idB = lcaId = hintId = flashId = -1;
    labelled = 0;
    targetCount = 0;
    expectedRotType = 0;
    pendingWinAfterAnim = false;
    workActive = 0;
    swapPickA = -1;
    hintTimer = flashTimer = messageTimer = endTimer = 0;
    finished = false;
    finishSuccess = false;
    message.clear();
    if (settings) anim.setSpeed(settings->animSpeed);

    useHeap = (def.kind == "heap_build" || def.kind == "heap_repair" ||
        def.kind == "heap_extract" || def.kind == "heap_race" || def.kind == "heap_boss");
    bool isAvl = (def.kind == "avl_bf" || def.kind == "avl_single_rot" ||
        def.kind == "avl_double_rot" || def.kind == "avl_predict" || def.kind == "avl_boss");
    bool isBst = (def.kind == "search" || def.kind == "insert" || def.kind == "delete");
    treeMode = isAvl ? 2 : (isBst ? 1 : 0);

    int optimal = 1;

    if (useHeap)
    {
        for (int i = 0; i < def.keys.size(); i++) workHeap.push_back(def.keys[i]);
        workActive = workHeap.size();

        if (def.kind == "heap_extract" || def.kind == "heap_race" || def.kind == "heap_boss")
        {
            // Start from a valid Max Heap built by the model
            int n = workHeap.size();
            int* buf = new int[n > 0 ? n : 1];
            for (int i = 0; i < n; i++) buf[i] = workHeap[i];
            heap.buildMaxHeap(buf, n);
            delete[] buf;
            workHeap.clear();
            for (int i = 0; i < heap.getTotalSize(); i++) workHeap.push_back(heap.getArray()[i]);
            workActive = heap.getSize();
        }
        syncWorkHeapView();

        if (def.kind == "heap_extract" || def.kind == "heap_race")
        {
            targetCount = def.valA > 0 ? def.valA : 3;
            if (targetCount > workActive) targetCount = workActive;
            optimal = targetCount * 2;
        }
        else if (def.kind == "heap_boss")
        {
            targetCount = workActive;
            optimal = workActive * 2;
        }
        else
        {
            // Model computes optimal swaps to build/repair max-heap
            MaxHeap twin;
            int n = workHeap.size();
            int* buf = new int[n > 0 ? n : 1];
            for (int i = 0; i < n; i++) buf[i] = workHeap[i];
            twin.buildMaxHeap(buf, n);
            delete[] buf;
            optimal = (int)twin.getSwaps();
            if (optimal < 1) optimal = 1;
        }
    }
    else if (treeMode == 2)
    {
        for (int i = 0; i < def.keys.size(); i++) avl.insert(def.keys[i]);
        Validator::validateAVL(avl);
        currentId = avl.getRoot() ? avl.getRoot()->id : -1;

        if (def.kind == "avl_bf")
        {
            for (int i = 0; i < avl.size() + 4; i++) notes.push_back(-99);
            optimal = avl.size();
        }
        else if (def.kind == "avl_predict")
        {
            expectedRotType = predictRotationForInsert(def.key);
            stage = ST_CASE;
            optimal = 1;
        }
        else if (def.kind == "avl_boss")
        {
            int k = def.valA > 0 ? def.valA : 1;
            AVLNode* kn = avl.kth(k);
            idA = kn ? kn->id : -1;
            optimal = avl.getHeight(avl.getRoot()) + 1;
        }
        else
        {
            AVL twin;
            for (int i = 0; i < def.keys.size(); i++) twin.insert(def.keys[i]);
            EventLog t;
            if (def.kind == "avl_single_rot" || def.kind == "avl_double_rot")
            {
                expectedRotType = predictRotationForInsert(def.key);
                twin.insert(def.key, &t);
            }
            optimal = t.alarmSteps() + 1;
            if (optimal < 2) optimal = 2;
        }
    }
    else if (treeMode == 1)
    {
        for (int i = 0; i < def.keys.size(); i++) bst.insert(def.keys[i]);
        currentId = bst.getRoot() ? bst.getRoot()->id : -1;

        BST twin;
        for (int i = 0; i < def.keys.size(); i++) twin.insert(def.keys[i]);
        EventLog t;
        if (def.kind == "insert") twin.insert(def.key, &t);
        else twin.search(def.target, &t);
        optimal = t.alarmSteps();
        if (optimal < 1) optimal = 1;
    }
    else
    {
        int n = def.pre.size();
        int* pre = new int[n > 0 ? n : 1];
        int* in = new int[n > 0 ? n : 1];
        for (int i = 0; i < n && i < def.in.size(); i++) { pre[i] = def.pre[i]; in[i] = def.in[i]; }
        bool ok = n > 0 && def.in.size() == n && bt.buildFromPreIn(pre, in, n);
        delete[] pre;
        delete[] in;
        if (!ok) say("This level's tree data is invalid (check its JSON file).", Theme::Red());

        for (int i = 0; i < bt.size() + 2; i++) notes.push_back(-1);

        if (def.kind == "traversal")
        {
            if (def.orders.size() == 0)
                for (int k = 0; k < 4; k++) def.orders.push_back(k);
            loadRound();
            optimal = bt.size() * def.orders.size();
        }
        else if (def.kind == "height")
            optimal = bt.size() + 1;
        else if (def.kind == "lca")
        {
            TreeNode* a = findByValue(bt.getRoot(), def.valA);
            TreeNode* b = findByValue(bt.getRoot(), def.valB);
            if (a && b)
            {
                idA = a->id;
                idB = b->id;
                TreeNode* l = bt.lca(idA, idB);
                lcaId = l ? l->id : -1;
                setMark(idA, AnimationController::ST_TARGET);
                setMark(idB, AnimationController::ST_TARGET);
            }
            optimal = 2;
        }
    }

    score.start(optimal, def.capacity);
    refreshLayout();
}

// ------------------------------------------------------------------ rules
void LevelScreen::wrong(const std::string& why, int points)
{
    score.addPenalty(1, points);
    say(why + "  (+1 alarm)", Theme::Red());
}

void LevelScreen::finish(bool success)
{
    if (finished) return;
    finished = true;
    finishSuccess = success;
    endTimer = success ? 1.4f : 1.0f;
    stage = ST_DONE;
    if (success) say("Level complete!", Theme::Green());
    else say("The alarm is full!", Theme::Red());
}

int LevelScreen::deleteCaseOfTarget()
{
    BSTNode* n = bst.search(def.target);
    if (!n) return 0;
    if (n->left && n->right) return 2;
    if (n->left || n->right) return 1;
    return 0;
}

void LevelScreen::doInsert()
{
    EventLog full;
    bst.insert(def.key, &full);
    EventLog shown;
    for (int i = 0; i < full.size(); i++)
        if (full.get(i).type == Event::INSERT) shown.add(full.get(i));
    shown.add(Event::DONE);
    anim.load(shown, true);
    pendingWinAfterAnim = true;
    stage = ST_ANIM;
    refreshLayout();
}

void LevelScreen::doDelete()
{
    EventLog full;
    bst.remove(def.target, &full);
    EventLog shown;
    for (int i = 0; i < full.size(); i++)
        if (full.get(i).type == Event::SWAP_VALUE || full.get(i).type == Event::UNLINK) shown.add(full.get(i));
    shown.add(Event::DONE);
    anim.load(shown, true);
    pendingWinAfterAnim = true;
    stage = ST_ANIM;
    refreshLayout();
}

void LevelScreen::doAvlInsertWithAnim(bool winAfter)
{
    EventLog full;
    avl.insert(def.key, &full);
    Validator::validateAVL(avl);
    EventLog shown;
    for (int i = 0; i < full.size(); i++)
    {
        int t = full.get(i).type;               // event types are plain ints in Event.h
        if (t == Event::INSERT || t == Event::ROTATE || t == Event::BALANCE_ALERT ||
            t == Event::UPDATE_HEIGHT || t == Event::UPDATE_SIZE)
            shown.add(full.get(i));
    }
    shown.add(Event::DONE);
    anim.load(shown, true);
    pendingWinAfterAnim = winAfter;
    stage = ST_ANIM;
    refreshLayout();
}

void LevelScreen::runModelHeapBuild()
{
    int n = workHeap.size();
    if (n <= 0) return;
    DynArray<int> before = workHeap;
    int* buf = new int[n];
    for (int i = 0; i < n; i++) buf[i] = workHeap[i];
    EventLog log;
    heap.buildMaxHeap(buf, n, &log);
    delete[] buf;
    log.add(Event::DONE);

    workHeap.clear();
    for (int i = 0; i < heap.getTotalSize(); i++) workHeap.push_back(heap.getArray()[i]);
    workActive = heap.getSize();
    score.addSteps(1);
    heapView.setSnapshot(before, workActive);
    anim.load(log, true);
    pendingWinAfterAnim = true;
    stage = ST_ANIM;
    refreshLayout();
}

void LevelScreen::runModelHeapExtract()
{
    if (workActive <= 0) return;
    DynArray<int> before = workHeap;
    int beforeAct = workActive;

    // Sync model heap to current working array before calling model extractMax
    int n = workHeap.size();
    int* buf = new int[n > 0 ? n : 1];
    for (int i = 0; i < n; i++) buf[i] = workHeap[i];
    heap.buildMaxHeap(buf, beforeAct);
    delete[] buf;

    EventLog log;
    heap.extractMax(&log);
    log.add(Event::DONE);

    for (int i = 0; i < beforeAct; i++) workHeap[i] = heap.getArray()[i];
    workActive = beforeAct - 1;
    labelled++;
    score.addSteps(1);

    heapView.setSnapshot(before, beforeAct);
    anim.load(log, true);
    pendingWinAfterAnim = (labelled >= targetCount);
    stage = ST_ANIM;
    refreshLayout();
}

void LevelScreen::runModelHeapSort()
{
    int n = workHeap.size();
    if (n <= 0) return;
    DynArray<int> before = workHeap;
    int* buf = new int[n];
    for (int i = 0; i < n; i++) buf[i] = workHeap[i];
    EventLog log;
    heap.heapSort(buf, n, &log);
    for (int i = 0; i < n; i++) workHeap[i] = buf[i];
    delete[] buf;
    log.add(Event::DONE);

    workActive = 0;
    score.addSteps(1);
    heapView.setSnapshot(before, n);
    anim.load(log, true);
    pendingWinAfterAnim = true;
    stage = ST_ANIM;
    refreshLayout();
}

// ------------------------------------------------------------------ clicks & input
int LevelScreen::heapIndexAt(Vector2 mouse, Rectangle treeArea) const
{
    int n = workHeap.size();
    if (n <= 0) return -1;

    float margin = Theme::NODE_R + 14.0f;
    float w = (layout.right() - layout.left()) + 2 * margin;
    float h = layout.bottom() + 2 * margin;
    float zoom = treeArea.width / w;
    float zy = treeArea.height / h;
    if (zy < zoom) zoom = zy;
    if (zoom > 1.2f) zoom = 1.2f;
    float cx = (layout.left() + layout.right()) / 2.0f;
    float ox = treeArea.x + treeArea.width / 2.0f - cx * zoom;
    float oy = treeArea.y + margin * zoom;
    float r = Theme::NODE_R * zoom;

    for (int i = 0; i < workActive && i < n; i++)
    {
        const NodePos* p = layout.find(i);
        if (!p) continue;
        float sx = ox + p->x * zoom;
        float sy = oy + p->y * zoom;
        float dx = mouse.x - sx, dy = mouse.y - sy;
        if (dx * dx + dy * dy <= r * r) return i;
    }

    float cell = (treeArea.width - 40) / (float)n;
    if (cell > 62.0f) cell = 62.0f;
    float arrW = cell * n;
    float ax = treeArea.x + (treeArea.width - arrW) / 2.0f;
    float ay = treeArea.y + treeArea.height + 120.0f - 74.0f;
    for (int i = 0; i < workActive && i < n; i++)
    {
        Rectangle c{ ax + i * cell, ay, cell - 3, 38 };
        if (CheckCollisionPointRec(mouse, c)) return i;
    }
    return -1;
}

void LevelScreen::onHeapClick(int idx)
{
    if (finished || stage != ST_MAIN || idx < 0 || idx >= workActive) return;

    if (swapPickA < 0)
    {
        swapPickA = idx;
        say("Selected index " + UI::Num(idx) + " (val " + UI::Num(workHeap[idx]) + "). Click another node/cell to swap.", Theme::Gold());
        return;
    }

    if (swapPickA == idx)
    {
        swapPickA = -1;
        say("Selection cleared.", Theme::TextDim());
        return;
    }

    int a = swapPickA;
    int b = idx;
    swapPickA = -1;

    // Check parent-child relationship for build/repair levels
    bool isParentChild = (a == (b - 1) / 2) || (b == (a - 1) / 2);
    if ((def.kind == "heap_build" || def.kind == "heap_repair") && !isParentChild)
    {
        wrong("Invalid swap - swap a parent with one of its children");
        return;
    }

    int parent = a < b ? a : b;
    int child = a < b ? b : a;
    if ((def.kind == "heap_build" || def.kind == "heap_repair") && workHeap[parent] >= workHeap[child])
    {
        wrong("Unnecessary swap - parent is already >= child");
        return;
    }

    DynArray<int> before = workHeap;
    int tmp = workHeap[a];
    workHeap[a] = workHeap[b];
    workHeap[b] = tmp;

    EventLog log;
    log.add(Event::HEAP_SWAP, a, b, 0);
    log.add(Event::DONE);
    playLog.add(Event::HEAP_SWAP, a, b, 0);
    score.addSteps(1);

    heapView.setSnapshot(before, workActive);
    anim.load(log, true);

    if ((def.kind == "heap_build" || def.kind == "heap_repair") && isWorkMaxHeap())
    {
        pendingWinAfterAnim = true;
        stage = ST_ANIM;
    }
    else
    {
        say("Swapped indices " + UI::Num(a) + " and " + UI::Num(b) + ".", Theme::Green());
    }
}

void LevelScreen::onNodeClick(int id)
{
    if (finished) return;

    // ---------------- Act 1: traversal
    if (def.kind == "traversal" && stage == ST_MAIN)
    {
        if (pos < expected.size() && id == expected[pos])
        {
            playLog.add(Event::VISIT, id);
            score.addSteps(1);
            setMark(id, AnimationController::ST_CORRECT);
            pos++;
            if (pos >= expected.size())
            {
                round++;
                if (round >= def.orders.size()) { finish(true); return; }
                say("Round complete! Next traversal...", Theme::Green());
                loadRound();
            }
        }
        else
        {
            flashId = id;
            flashTimer = 0.6f;
            wrong("Wrong room - that is not the next stop of the patrol");
        }
        return;
    }

    // ---------------- Act 1: height / lca
    if (def.kind == "height" && stage == ST_MAIN)
    {
        if (id < notes.size() && notes[id] >= 0) return;
        if (selectedId >= 0) setMark(selectedId, 0);
        selectedId = id;
        setMark(id, AnimationController::ST_SELECTED);
        input.clear();
        input.setFocus(true);
        return;
    }
    if (def.kind == "lca" && stage == ST_MAIN)
    {
        if (id == lcaId)
        {
            playLog.add(Event::VISIT, id);
            score.addSteps(1);
            setMark(id, AnimationController::ST_CORRECT);
            stage = ST_INPUT2;
            input.clear();
            input.setFocus(true);
            say("Correct meeting room! Now count the path between the two rooms.", Theme::Green());
        }
        else
        {
            flashId = id;
            flashTimer = 0.6f;
            wrong("That is not the lowest common ancestor");
        }
        return;
    }

    // ---------------- Act 3: 3.1 Balance Factor badges
    if (def.kind == "avl_bf" && stage == ST_MAIN)
    {
        if (id < notes.size() && notes[id] > -90) return;
        if (selectedId >= 0) setMark(selectedId, 0);
        selectedId = id;
        setMark(id, AnimationController::ST_SELECTED);
        input.clear();
        input.setFocus(true);
        return;
    }

    // ---------------- Act 3: 3.5 Boss k-th smallest room
    if (def.kind == "avl_boss" && stage == ST_MAIN)
    {
        if (id == idA)
        {
            playLog.add(Event::VISIT, id);
            score.addSteps(1);
            setMark(id, AnimationController::ST_CORRECT);
            stage = ST_INPUT2;
            input.clear();
            input.setFocus(true);
            say("Found the " + UI::Num(def.valA) + "-th smallest room! Now enter the rank of key " + UI::Num(def.valB) + ".", Theme::Green());
        }
        else
        {
            flashId = id;
            flashTimer = 0.6f;
            wrong("Wrong room - use subtreeSize to find the k-th smallest key");
        }
        return;
    }

    // ---------------- Act 2 (BST) & Act 3 (3.2 / 3.3 AVL) path walking
    if ((treeMode == 1 || treeMode == 2) && stage == ST_MAIN)
    {
        const NodePos* p = layout.find(id);
        if (!p || !p->node) return;
        if (id != currentId)
        {
            flashId = id;
            flashTimer = 0.6f;
            wrong("Wrong room - follow the search path from the root");
            return;
        }

        int nodeKey = p->node->value;
        int k = (def.kind == "insert" || def.kind == "avl_single_rot" || def.kind == "avl_double_rot") ? def.key : def.target;
        int res = k < nodeKey ? -1 : k > nodeKey ? 1 : 0;
        playLog.add(Event::COMPARE, id, k, res);
        score.addSteps(1);
        setMark(id, res == 0 ? AnimationController::ST_FOUND : AnimationController::ST_VISITED);

        if (res == 0)
        {
            if (def.kind == "search") { finish(true); return; }
            if (def.kind == "delete")
            {
                stage = ST_CASE;
                say("Found it! Which delete case applies?", Theme::Gold());
                return;
            }
        }
        TreeNode* next = res < 0 ? p->node->left : p->node->right;
        if (next) currentId = next->id;
        else if (def.kind == "insert") doInsert();
        else if (def.kind == "avl_single_rot" || def.kind == "avl_double_rot")
        {
            stage = ST_CASE;
            say("Reached insertion slot! Choose the rotation that restores balance.", Theme::Gold());
        }
        else wrong("The key is not in this tree");
    }
}

void LevelScreen::onSubmit()
{
    if (!input.hasValue()) return;
    int v = input.value();

    if (def.kind == "height" && stage == ST_MAIN && selectedId >= 0)
    {
        const NodePos* p = layout.find(selectedId);
        if (!p) return;
        int correct = bt.height(p->node);
        if (v == correct)
        {
            score.addSteps(1);
            playLog.add(Event::VISIT, selectedId);
            while (notes.size() <= selectedId) notes.push_back(-1);
            notes[selectedId] = v;
            setMark(selectedId, AnimationController::ST_CORRECT);
            selectedId = -1;
            labelled++;
            input.clear();
            if (labelled >= bt.size())
            {
                stage = ST_INPUT2;
                say("All heights correct! Now report the diameter (longest path, in edges).", Theme::Green());
            }
        }
        else
        {
            setMark(selectedId, AnimationController::ST_ALERT);
            flashId = selectedId;
            flashTimer = 0.6f;
            wrong("Wrong height (leaf = 1, count nodes)");
            input.clear();
        }
        return;
    }

    if (def.kind == "height" && stage == ST_INPUT2)
    {
        if (v == bt.diameter()) { score.addSteps(1); finish(true); }
        else { wrong("Wrong diameter (count edges on the longest path)"); input.clear(); }
        return;
    }

    if (def.kind == "lca" && stage == ST_INPUT2)
    {
        int ca = 0, cb = 0, cl = 0;
        int* pa = bt.pathTo(idA, ca);
        int* pb = bt.pathTo(idB, cb);
        int* pl = bt.pathTo(lcaId, cl);
        int length = (ca - cl) + (cb - cl);
        delete[] pa; delete[] pb; delete[] pl;
        if (v == length) { score.addSteps(1); finish(true); }
        else { wrong("Wrong path length (count edges)"); input.clear(); }
        return;
    }

    if (def.kind == "avl_bf" && stage == ST_MAIN && selectedId >= 0)
    {
        const NodePos* p = layout.find(selectedId);
        if (!p || !p->node) return;
        int correct = avl.balanceFactor((AVLNode*)p->node);
        if (v == correct)
        {
            score.addSteps(1);
            playLog.add(Event::VISIT, selectedId);
            while (notes.size() <= selectedId) notes.push_back(-99);
            notes[selectedId] = v;
            setMark(selectedId, AnimationController::ST_CORRECT);
            selectedId = -1;
            labelled++;
            input.clear();
            if (labelled >= avl.size()) finish(true);
        }
        else
        {
            setMark(selectedId, AnimationController::ST_ALERT);
            flashId = selectedId;
            flashTimer = 0.6f;
            wrong("Wrong balance factor (height(left) - height(right))");
            input.clear();
        }
        return;
    }

    if (def.kind == "avl_boss" && stage == ST_INPUT2)
    {
        int expectedRank = avl.rank(def.valB);
        if (v == expectedRank) { score.addSteps(1); finish(true); }
        else { wrong("Wrong rank (count keys <= " + UI::Num(def.valB) + ")"); input.clear(); }
    }
}

int LevelScreen::computeHint() const
{
    if (finished || useHeap) return -1;
    if (def.kind == "traversal" && pos < expected.size()) return expected[pos];
    if (def.kind == "avl_boss" && stage == ST_MAIN) return idA;
    if (def.kind == "avl_bf" && stage == ST_MAIN)
    {
        for (int i = 0; i < layout.count(); i++)
        {
            int id = layout.at(i).id;
            if (id >= notes.size() || notes[id] < -90) return id;
        }
    }
    if ((treeMode == 1 || treeMode == 2) && stage == ST_MAIN) return currentId;
    if (def.kind == "lca" && stage == ST_MAIN) return lcaId;
    if (def.kind == "height" && stage == ST_MAIN)
        for (int i = 0; i < layout.count(); i++)
        {
            int id = layout.at(i).id;
            if (id >= notes.size() || notes[id] < 0) return id;
        }
    return -1;
}

std::string LevelScreen::bannerText() const
{
    if (def.kind == "traversal")
    {
        const char* names[4] = { "PREORDER", "INORDER", "POSTORDER", "LEVEL ORDER" };
        int order = def.orders.size() > 0 && round < def.orders.size() ? def.orders[round] : 0;
        return std::string("Click the rooms in ") + names[order] + "   (round " + UI::Num(round + 1) + "/" + UI::Num(def.orders.size()) + ")";
    }
    if (def.kind == "height")
        return stage == ST_MAIN ? "Click a room, then type its HEIGHT" : "Type the DIAMETER of the tree";
    if (def.kind == "lca")
        return stage == ST_MAIN ? "Click the meeting room of A = " + UI::Num(def.valA) + " and B = " + UI::Num(def.valB)
        : "Type the number of edges between A and B";
    if (def.kind == "search") return "TARGET KEY: " + UI::Num(def.target);
    if (def.kind == "insert") return "KEY TO INSERT: " + UI::Num(def.key);
    if (def.kind == "delete")
        return stage == ST_MAIN ? "KEY TO DELETE: " + UI::Num(def.target) + "  (walk to it first)" : "KEY TO DELETE: " + UI::Num(def.target);
    if (def.kind == "avl_bf") return "Click each room and type its BALANCE FACTOR";
    if (def.kind == "avl_single_rot") return "AVL INSERT " + UI::Num(def.key) + " — Walk path & pick LL or RR";
    if (def.kind == "avl_double_rot") return "AVL INSERT " + UI::Num(def.key) + " — Walk path & pick LR or RL";
    if (def.kind == "avl_predict") return "AUTO INSERT " + UI::Num(def.key) + " — Predict rotation";
    if (def.kind == "avl_boss")
        return stage == ST_MAIN ? "Click the " + UI::Num(def.valA) + "-th smallest room"
        : "Type the RANK of key " + UI::Num(def.valB);
    if (def.kind == "heap_build") return "BUILD MAX HEAP — Swap violating parent/child pairs";
    if (def.kind == "heap_repair") return "REPAIR MAX HEAP — Fix all '!' violations";
    if (def.kind == "heap_extract" || def.kind == "heap_race")
        return "EXTRACT MAX (" + UI::Num(labelled) + "/" + UI::Num(targetCount) + ")";
    if (def.kind == "heap_boss") return "HEAP SORT — Sort all treasures into ascending order";
    return "";
}

std::string LevelScreen::objective() const
{
    std::string s = "TASK: " + bannerText() + "\n";
    if (def.kind == "traversal")
        s += "Done " + UI::Num(pos) + "/" + UI::Num(expected.size()) + " in this round.\n";
    else if (def.kind == "height" && stage == ST_MAIN)
        s += "Rooms answered: " + UI::Num(labelled) + "/" + UI::Num(bt.size()) + ". Press Enter to submit.\n";
    else if (def.kind == "avl_bf" && stage == ST_MAIN)
        s += "Badges verified: " + UI::Num(labelled) + "/" + UI::Num(avl.size()) + ". Press Enter to submit.\n";
    else if (def.kind == "search" || def.kind == "insert" || def.kind == "delete")
        s += "Click each room you compare with, starting at the root.\n";
    else if (def.kind == "avl_single_rot" || def.kind == "avl_double_rot")
        s += "Walk from the root to the leaf slot, then select the rotation case.\n";
    s += "\n" + def.brief;
    return s;
}

std::string LevelScreen::tooltipFor(int id) const
{
    const NodePos* p = layout.find(id);
    if (!p || !p->node) return "";
    std::string t = "Room " + UI::Num(id) + "\nvalue / key: " + UI::Num(p->node->value) +
        "\ndepth: " + UI::Num(p->depth) + "\nheight: " + UI::Num(subtreeHeight(p->node));
    if (treeMode == 2)
    {
        AVLNode* an = (AVLNode*)p->node;
        t += "\nBF: " + UI::Num(avl.balanceFactor(an)) + " | size: " + UI::Num(an->size);
    }
    t += "\nchildren: " + std::string(p->node->left ? "L " : "- ") + std::string(p->node->right ? "R" : "-");
    return t;
}

// ------------------------------------------------------------------ frame
int LevelScreen::frame(float dt, LevelResult& out)
{
    int next = Scr::NONE;
    Rectangle canvas = Theme::Canvas();
    Rectangle side = Theme::SidePanel();
    Vector2 mouse = GetMousePosition();

    refreshLayout();
    anim.update(dt);
    if (messageTimer > 0) messageTimer -= dt;
    if (flashTimer > 0) flashTimer -= dt;
    if (hintTimer > 0) hintTimer -= dt;

    if (stage == ST_ANIM && anim.finished() && !finished)
    {
        if (pendingWinAfterAnim) finish(true);
        else stage = ST_MAIN;
    }
    if (!finished && score.failed()) finish(false);

    // ---------- input
    Rectangle treeArea{ canvas.x, canvas.y + 52, canvas.width, canvas.height - 52 };
    int hover = -1;
    if (useHeap)
    {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !finished && stage == ST_MAIN)
        {
            int hIdx = heapIndexAt(mouse, Rectangle{ treeArea.x, treeArea.y + 24, treeArea.width, treeArea.height - 144.0f });
            if (hIdx >= 0) onHeapClick(hIdx);
        }
    }
    else
    {
        rend.handleView(treeArea, layout);
        hover = rend.nodeAt(mouse, treeArea, layout);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hover >= 0 && !finished)
        {
            onNodeClick(hover);
            refreshLayout();
        }
    }

    bool typing = input.isFocused();
    if (!typing)
    {
        if (IsKeyPressed(KEY_SPACE)) anim.toggle();
        if (IsKeyPressed(KEY_RIGHT)) anim.stepForward();
        if (IsKeyPressed(KEY_LEFT)) anim.stepBack();
    }
    bool wantHint = !typing && IsKeyPressed(KEY_H);
    if (IsKeyPressed(KEY_ESCAPE)) next = Scr::CAMPAIGN;

    // ---------- draw background and canvas
    DrawRectangleRec(canvas, Color{ 10, 8, 20, 255 });
    bool showTags = settings ? settings->showTags : true;

    if (useHeap)
    {
        heapView.draw(treeArea, anim, showTags);
    }
    else
    {
        rend.sync(dt, treeArea, layout, NULL, &anim);

        anim.computeStates(rootNode(), states);
        for (int i = 0; i < marks.size() && i < states.size(); i++)
            if (marks[i] != 0) states[i] = marks[i];
        if (hintTimer > 0 && hintId >= 0 && hintId < states.size()) states[hintId] = AnimationController::ST_TARGET;
        if (flashTimer > 0 && flashId >= 0 && flashId < states.size()) states[flashId] = AnimationController::ST_ALERT;

        const DynArray<int>* showNotes = (def.kind == "height" || def.kind == "avl_bf") ? &notes : NULL;
        rend.drawTree(treeArea, layout, &anim, states, showNotes, showTags, hover);

        if (layout.count() == 0)
            UI::TextCentered("(empty tree)", canvas, 22, Theme::TextDim());
    }

    // big banner with the target / task, always visible
    {
        Rectangle br{ canvas.x + 14, canvas.y + 8, canvas.width - 28, 40 };
        DrawRectangleRounded(br, 0.3f, 6, Theme::Alpha(Color{ 40, 32, 8, 255 }, 0.92f));
        DrawRectangleLinesEx(br, 2.0f, Theme::Gold());
        UI::TextCentered(bannerText(), br, 24, Theme::Gold());
    }

    // ---------- top bar
    DrawRectangle(0, 0, Theme::SCREEN_W, Theme::TOP_H, Theme::Panel());
    DrawLine(0, Theme::TOP_H, Theme::SCREEN_W, Theme::TOP_H, Theme::PanelEdge());
    UI::Text("Level " + def.id + "  -  " + def.title, 16, 14, 28, Theme::Gold());
    UI::Text("Esc: campaign map   Space: play/pause   Left/Right: step   H: hint   F: fit   wheel: zoom   drag: pan",
        Theme::SCREEN_W - 700, 20, 14, Theme::TextDim());

    // ---------- right side: HUD, controls, event log
    Rectangle hud{ side.x + 6, side.y + 6, side.width - 12, 232 };
    HUD::draw(hud, score, "Alarm & objective", objective());

    float cy = hud.y + hud.height + 8;
    bool needsInput = ((def.kind == "height" || def.kind == "avl_bf") &&
        (stage == ST_INPUT2 || (stage == ST_MAIN && selectedId >= 0))) ||
        ((def.kind == "lca" || def.kind == "avl_boss") && stage == ST_INPUT2);
    if (needsInput)
    {
        input.frame(Rectangle{ side.x + 120, cy, 120, 34 }, "Answer:");
        bool submit = UI::Button(Rectangle{ side.x + 252, cy, 100, 34 }, "Submit");
        if (input.enterPressed() || submit) onSubmit();
    }
    else if (def.kind == "delete" && stage == ST_CASE)
    {
        const char* labels[3] = { "Leaf", "One child", "Two children" };
        UI::Text("Which delete case?", side.x + 12, cy - 2, 14, Theme::TextDim());
        for (int i = 0; i < 3; i++)
            if (UI::Button(Rectangle{ side.x + 8 + i * 118.0f, cy + 16, 112, 34 }, labels[i]))
            {
                if (i == deleteCaseOfTarget()) { score.addSteps(1); doDelete(); refreshLayout(); }
                else wrong("Wrong delete case");
            }
    }
    else if ((def.kind == "avl_single_rot" || def.kind == "avl_double_rot" || def.kind == "avl_predict") && stage == ST_CASE)
    {
        const char* rotLabels[5] = { "None", "LL", "RR", "LR", "RL" };
        UI::Text("Which rotation repairs balance?", side.x + 12, cy - 2, 14, Theme::TextDim());
        for (int i = 0; i < 5; i++)
        {
            if (UI::Button(Rectangle{ side.x + 6 + i * 70.0f, cy + 16, 66, 34 }, rotLabels[i]))
            {
                if (i == expectedRotType)
                {
                    score.addSteps(1);
                    doAvlInsertWithAnim(true);
                }
                else
                {
                    score.addPenalty(2, 50);
                    say("Wrong rotation! (+2 alarm, -50 pts)", Theme::Red());
                }
            }
        }
    }
    else if (useHeap && stage == ST_MAIN)
    {
        if (def.kind == "heap_build" || def.kind == "heap_repair")
        {
            if (UI::Button(Rectangle{ side.x + 10, cy + 12, 175, 34 }, "Build Max Heap"))
                runModelHeapBuild();
        }
        else if (def.kind == "heap_extract" || def.kind == "heap_race")
        {
            if (UI::Button(Rectangle{ side.x + 10, cy + 12, 175, 34 }, "Extract Max"))
                runModelHeapExtract();
        }
        else if (def.kind == "heap_boss")
        {
            if (UI::Button(Rectangle{ side.x + 10, cy + 12, 175, 34 }, "Run Heap Sort"))
                runModelHeapSort();
        }
    }

    Rectangle logR{ side.x + 6, cy + 58, side.width - 12, side.y + side.height - (cy + 58) - 6 };
    if (anim.hasLog()) logPanel.draw(logR, anim.getLog(), anim.position());
    else logPanel.draw(logR, playLog, playLog.size());

    // ---------- toolbar under the canvas
    Rectangle tb = Theme::Toolbar();
    DrawRectangleRec(tb, Theme::Panel());
    DrawLine(0, (int)tb.y, (int)tb.width, (int)tb.y, Theme::PanelEdge());
    float bx = 8;
    if (UI::Button(Rectangle{ bx, tb.y + 6, 80, 36 }, "Hint (H)") || wantHint)
    {
        hintId = computeHint();
        if (hintId >= 0) { hintTimer = 3.0f; score.useHint(); say("Hint used: stars are capped at 2.", Theme::Yellow()); }
    }
    bx += 88;
    if (UI::Button(Rectangle{ bx, tb.y + 6, 80, 36 }, "Reset"))
    {
        start(def, levelIndex, hasNext, settings);
        return Scr::NONE;
    }
    bx += 88;
    if (UI::Button(Rectangle{ bx, tb.y + 6, 80, 36 }, "Replay", anim.hasLog())) anim.restart();
    bx += 88;
    if (UI::Button(Rectangle{ bx, tb.y + 6, 36, 36 }, "-")) anim.setSpeed(anim.getSpeed() / 1.5f);
    UI::TextCentered("speed " + UI::Num((int)(anim.getSpeed() * 100)) + "%", Rectangle{ bx + 38, tb.y + 6, 90, 36 }, 14, Theme::Text());
    if (UI::Button(Rectangle{ bx + 130, tb.y + 6, 36, 36 }, "+")) anim.setSpeed(anim.getSpeed() * 1.5f);
    bx += 176;
    if (!useHeap && UI::Button(Rectangle{ bx, tb.y + 6, 70, 36 }, "Fit (F)")) rend.refit();

    // ---------- message line
    if (messageTimer > 0 && !message.empty())
    {
        float a = messageTimer > 0.5f ? 1.0f : messageTimer / 0.5f;
        Rectangle mr{ canvas.x + 20, canvas.y + canvas.height - 44, canvas.width - 40, 34 };
        DrawRectangleRounded(mr, 0.3f, 6, Theme::Alpha(Color{ 8, 6, 16, 255 }, 0.85f * a));
        UI::TextCentered(message, mr, 18, Theme::Alpha(messageColor, a));
    }

    if (hover >= 0 && !finished && !useHeap) UI::Tooltip(mouse, tooltipFor(hover));

    // ---------- level over?
    if (finished)
    {
        endTimer -= dt;
        if (endTimer <= 0)
        {
            out.success = finishSuccess;
            out.levelIndex = levelIndex;
            out.levelId = def.id;
            out.title = def.title;
            out.outro = def.outro;
            out.stars = score.stars(finishSuccess);
            out.steps = score.getSteps();
            out.optimal = score.getOptimal();
            out.penalties = score.getPenaltyCount();
            out.score = finishSuccess ? score.score() : 0;
            out.hasNext = hasNext;
            return Scr::RESULT;
        }
    }
    return next;
}