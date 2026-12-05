#include "LevelScreen.h"
#include "ScreenIds.h"
#include "HUD.h"
#include "../model/Validator.h"
#include <cmath>
#include <ctime>

static void copyStr(char* dst, const char* src, int maxLen)
{
    int i = 0;
    while (src && src[i] != '\0' && i < maxLen - 1)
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
    while (src && src[j] != '\0' && i < maxLen - 1)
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

static void appendIntList(char* dst, const DynArray<int>& arr, int maxLen)
{
    appendStr(dst, "[", maxLen);
    for (int i = 0; i < arr.size(); i++)
    {
        if (i > 0) appendStr(dst, ",", maxLen);
        appendInt(dst, arr[i], maxLen);
    }
    appendStr(dst, "]", maxLen);
}

static bool strEq(const std::string& a, const char* b)
{
    if (!b) return false;
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0')
    {
        if (a[i] != b[i]) return false;
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}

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
    levelBackground{}, levelBackgroundLoaded(false), loadedBackgroundLevel(),
    stage(ST_MAIN), round(0), pos(0), currentId(-1), selectedId(-1), rotationDragId(-1), idA(-1), idB(-1),
    lcaId(-1), labelled(0), targetCount(0), expectedRotType(0), expectedRotPivotId(-1), doubleRotStep(0), pendingWinAfterAnim(false),
    reconSelected(-1), reconDragging(-1), reconNextId(2), reconShowPost(false),
    mirrorAnimIdx(0), rangeTotalMatches(0), rangeFoundMatches(0), rangeRemainingFrontier(0),
    workActive(0), swapPickA(-1), heapBossPhase(0), heapExtractPhase(0), heapBossSeed(987654321u),
    raceTimeLeft(0.0f), raceMaxTime(0.0f),
    hintId(-1), hintTimer(0), flashId(-1), flashTimer(0),
    messageColor(WHITE), messageTimer(0), finished(false), finishSuccess(false), endTimer(0), objectiveScroll(0)
{
    message[0] = '\0';
}

void LevelScreen::unloadBackground()
{
    if (levelBackgroundLoaded)
        UnloadTexture(levelBackground);
    levelBackground = Texture2D{};
    levelBackgroundLoaded = false;
    loadedBackgroundLevel.clear();
}

void LevelScreen::loadLevelBackground()
{
    std::string requestedLevel;

    if (def.id == "1.1" || def.id == "1.2" || def.id == "1.3" ||
        def.id == "1.4" || def.id == "1.5" ||
        def.id == "2.1" || def.id == "2.2" || def.id == "2.3" ||
        def.id == "2.4" || def.id == "2.5" ||
        def.id == "3.1" || def.id == "3.2" || def.id == "3.3" ||
        def.id == "3.4" || def.id == "3.5" ||
        def.id == "4.1" || def.id == "4.2" || def.id == "4.3" ||
        def.id == "4.4" || def.id == "4.5")
    {
        requestedLevel = def.id;
    }

    if (requestedLevel == loadedBackgroundLevel && levelBackgroundLoaded)
        return;

    unloadBackground();

    if (requestedLevel.empty())
        return;

    std::string filename = requestedLevel + ".png";
    const std::string assetPath = "data/images/level-backgrounds/" + filename;

    std::string path = LevelManager::FindData(assetPath);

    const char* prefixes[] = {
        "ds project/",
        "../ds project/",
        "../../ds project/",
        "../../../ds project/"
    };

    for (int prefixIndex = 0; path.empty() && prefixIndex < 4; prefixIndex++)
    {
        std::string candidatePath = std::string(prefixes[prefixIndex]) + assetPath;

        if (FileExists(candidatePath.c_str()))
            path = candidatePath;
    }

    if (path.empty())
        return;

    levelBackground = LoadTexture(path.c_str());
    levelBackgroundLoaded = levelBackground.id > 0;

    if (levelBackgroundLoaded)
        loadedBackgroundLevel = requestedLevel;
}

void LevelScreen::drawLevelBackground(Rectangle treeArea) const
{
    if (!levelBackgroundLoaded || levelBackground.width <= 0 || levelBackground.height <= 0)
        return;

    Rectangle source{ 0.0f, 0.0f, (float)levelBackground.width, (float)levelBackground.height };
    if (loadedBackgroundLevel == "1.1")
    {
        float headerCrop = (float)levelBackground.height * 0.135f;
        source.y = headerCrop;
        source.height -= headerCrop;
    }

    float sourceAspect = source.width / source.height;
    float targetAspect = treeArea.width / treeArea.height;
    if (sourceAspect > targetAspect)
    {
        float width = source.height * targetAspect;
        source.x += (source.width - width) * 0.5f;
        source.width = width;
    }
    else if (sourceAspect < targetAspect)
    {
        float height = source.width / targetAspect;
        source.y += (source.height - height) * 0.5f;
        source.height = height;
    }

    DrawTexturePro(levelBackground, source, treeArea, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
    DrawRectangleRec(treeArea, Color{ 8, 8, 12, 158 });
}

TreeNode* LevelScreen::rootNode() const
{
    if (treeMode == 1) return (TreeNode*)bst.getRoot();
    if (treeMode == 2) return (TreeNode*)avl.getRoot();
    return bt.getRoot();
}

bool LevelScreen::isReconKind() const
{
    return strEq(def.kind, "reconstruction") || strEq(def.kind, "reconstruct");
}

TreeNode* LevelScreen::targetNodeForSlot(TreeNode* slot) const
{
    if (!slot || !bt.getRoot() || !targetBt.getRoot()) return NULL;
    int path[64];
    int len = 0;
    TreeNode* cur = slot;
    while (cur && cur->parent && len < 64)
    {
        path[len++] = (cur->parent->left == cur) ? 0 : 1;
        cur = cur->parent;
    }
    if (cur != bt.getRoot()) return NULL;

    TreeNode* t = targetBt.getRoot();
    for (int i = len - 1; i >= 0 && t; i--)
        t = (path[i] == 0) ? t->left : t->right;
    return t;
}

void LevelScreen::pruneEmptySlots(TreeNode* node)
{
    if (!node) return;
    if (node->left && node->left->value < 0)
    {
        delete node->left;
        node->left = NULL;
    }
    else
    {
        pruneEmptySlots(node->left);
    }

    if (node->right && node->right->value < 0)
    {
        delete node->right;
        node->right = NULL;
    }
    else
    {
        pruneEmptySlots(node->right);
    }
}

void LevelScreen::markSubtreeState(TreeNode* node, int state)
{
    if (!node) return;
    setMark(node->id, state);
    markSubtreeState(node->left, state);
    markSubtreeState(node->right, state);
}

void LevelScreen::highlightLcaPaths()
{
    int ca = 0, cb = 0, cl = 0;
    int* pa = bt.pathTo(idA, ca);
    int* pb = bt.pathTo(idB, cb);
    int* pl = bt.pathTo(lcaId, cl);

    for (int i = cl; i < ca; i++)
    {
        if (pa[i] != idA && pa[i] != lcaId)
            setMark(pa[i], AnimationController::ST_VISITED);
    }
    for (int i = cl; i < cb; i++)
    {
        if (pb[i] != idB && pb[i] != lcaId)
            setMark(pb[i], AnimationController::ST_VISITED);
    }

    setMark(idA, AnimationController::ST_TARGET);
    setMark(idB, AnimationController::ST_TARGET);
    setMark(lcaId, AnimationController::ST_CORRECT);

    delete[] pa;
    delete[] pb;
    delete[] pl;
}

void LevelScreen::say(const char* text, Color c)
{
    copyStr(message, text, 256);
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

int LevelScreen::countMaxHeapSwaps(const DynArray<int>& arr, int activeLen) const
{
    if (activeLen <= 1) return 0;
    MaxHeap twin;
    int* buf = new int[activeLen];
    for (int i = 0; i < activeLen; i++) buf[i] = arr[i];
    twin.buildMaxHeap(buf, activeLen);
    delete[] buf;
    return (int)twin.getSwaps();
}

int LevelScreen::countExtractMaxSwaps(const DynArray<int>& arr, int activeLen, int extracts) const
{
    if (activeLen <= 1 || extracts <= 0) return 0;
    MaxHeap twin;
    int* buf = new int[activeLen];
    for (int i = 0; i < activeLen; i++) buf[i] = arr[i];
    twin.buildMaxHeap(buf, activeLen);
    delete[] buf;
    twin.resetStats();

    int count = extracts < activeLen ? extracts : activeLen;
    for (int i = 0; i < count; i++)
        twin.extractMax();
    return (int)twin.getSwaps();
}

void LevelScreen::generateFreshBossHeap()
{
    int n = def.keys.size() > 0 ? def.keys.size() : 8;
    heapBossSeed = heapBossSeed * 1103515245u + 12345u + (unsigned int)time(NULL);
    workHeap.clear();

    for (int i = 0; i < n; i++)
    {
        int val = 10 + (int)((heapBossSeed >> 16) & 0x7fff) % 89;
        heapBossSeed = heapBossSeed * 1103515245u + 12345u;

        bool dup = true;
        int guard = 0;
        while (dup && guard < 100)
        {
            dup = false;
            for (int j = 0; j < workHeap.size(); j++)
            {
                if (workHeap[j] == val)
                {
                    dup = true;
                    val = 10 + ((val + 7) % 89);
                    break;
                }
            }
            guard++;
        }
        workHeap.push_back(val);
    }

    workActive = workHeap.size();
    if (isWorkMaxHeap() && workHeap.size() >= 2)
    {
        int tmp = workHeap[0];
        workHeap[0] = workHeap[workHeap.size() - 1];
        workHeap[workHeap.size() - 1] = tmp;
    }
}

void LevelScreen::syncWorkHeapView()
{
    heapView.setSnapshot(workHeap, workActive);
}

int LevelScreen::predictRotationForInsert(int key, int* pivotId) const
{
    if (pivotId) *pivotId = -1;
    AVL twin;
    int n = def.keys.size();
    for (int i = 0; i < n; i++) twin.insert(def.keys[i]);
    EventLog log;
    twin.insert(key, &log);
    for (int i = 0; i < log.size(); i++)
    {
        if (log.get(i).type == Event::ROTATE)
        {
            if (pivotId) *pivotId = log.get(i).b;
            return log.get(i).a + 1;
        }
    }
    return 0;
}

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
    loadLevelBackground();
    levelIndex = index;
    hasNext = nextExists;
    settings = s;
    objectiveScroll = 0.0f;

    bt.clear();
    targetBt.clear();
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
    currentId = selectedId = rotationDragId = idA = idB = lcaId = hintId = flashId = -1;
    labelled = 0;
    targetCount = 0;
    expectedRotType = 0;
    doubleRotStep = 0;
    expectedRotPivotId = -1;
    pendingWinAfterAnim = false;
    reconTokens.clear();
    reconUsed.clear();
    reconSelected = -1;
    reconDragging = -1;
    reconNextId = 2;
    reconShowPost = false;
    mirrorQueue.clear();
    mirrorAnimIdx = 0;
    rangeTotalMatches = 0;
    rangeFoundMatches = 0;
    rangeRemainingFrontier = 0;
    workActive = 0;
    swapPickA = -1;
    heapBossPhase = 0;
    heapExtractPhase = 0;
    raceTimeLeft = 0.0f;
    raceMaxTime = 0.0f;
    hintTimer = flashTimer = messageTimer = endTimer = 0;
    finished = false;
    finishSuccess = false;
    message[0] = '\0';
    if (settings) anim.setSpeed(settings->animSpeed);

    useHeap = (strEq(def.kind, "heap_build") || strEq(def.kind, "heap_repair") ||
        strEq(def.kind, "heap_extract") || strEq(def.kind, "heap_race") || strEq(def.kind, "heap_boss"));
    bool isAvl = (strEq(def.kind, "avl_bf") || strEq(def.kind, "avl_single_rot") ||
        strEq(def.kind, "avl_double_rot") || strEq(def.kind, "avl_predict") || strEq(def.kind, "avl_boss"));
    bool isBst = (strEq(def.kind, "search") || strEq(def.kind, "insert") ||
        strEq(def.kind, "delete") || strEq(def.kind, "range"));
    treeMode = isAvl ? 2 : (isBst ? 1 : 0);

    int optimal = 1;

    if (useHeap)
    {
        if (strEq(def.kind, "heap_boss"))
        {
            generateFreshBossHeap();
            heapBossPhase = 0;
            targetCount = workActive;
            syncWorkHeapView();

            MaxHeap twin;
            int n = workHeap.size();
            int* buf = new int[n > 0 ? n : 1];
            for (int i = 0; i < n; i++) buf[i] = workHeap[i];
            twin.heapSort(buf, n);
            delete[] buf;
            optimal = (int)twin.getSwaps();
            if (optimal < 2) optimal = 2;
        }
        else
        {
            for (int i = 0; i < def.keys.size(); i++) workHeap.push_back(def.keys[i]);
            workActive = workHeap.size();

            if (strEq(def.kind, "heap_repair") && isWorkMaxHeap() && workHeap.size() >= 2)
            {
                int last = workHeap[workHeap.size() - 1];
                for (int i = workHeap.size() - 1; i > 0; i--)
                    workHeap[i] = workHeap[i - 1];
                workHeap[0] = last;
            }

            if (strEq(def.kind, "heap_extract") || strEq(def.kind, "heap_race"))
            {
                int n = workHeap.size();
                int* buf = new int[n > 0 ? n : 1];
                for (int i = 0; i < n; i++) buf[i] = workHeap[i];
                heap.buildMaxHeap(buf, n);
                delete[] buf;
                workHeap.clear();
                for (int i = 0; i < heap.getTotalSize(); i++) workHeap.push_back(heap.getArray()[i]);
                workActive = heap.getSize();
                heapExtractPhase = 0;
            }
            syncWorkHeapView();

            if (strEq(def.kind, "heap_extract") || strEq(def.kind, "heap_race"))
            {
                targetCount = def.valA > 0 ? def.valA : 3;
                if (targetCount > workActive) targetCount = workActive;
                optimal = countExtractMaxSwaps(workHeap, workActive, targetCount);
                if (optimal < targetCount) optimal = targetCount;

                if (strEq(def.kind, "heap_race"))
                {
                    raceMaxTime = def.valB > 0 ? (float)def.valB : (float)(targetCount * 10 + 15);
                    raceTimeLeft = raceMaxTime;
                }
            }
            else
            {
                optimal = countMaxHeapSwaps(workHeap, workActive);
                if (optimal < 1) optimal = 1;
            }
        }
    }
    else if (treeMode == 2)
    {
        for (int i = 0; i < def.keys.size(); i++) avl.insert(def.keys[i]);
        Validator::validateAVL(avl);
        currentId = avl.getRoot() ? avl.getRoot()->id : -1;

        if (strEq(def.kind, "avl_bf"))
        {
            for (int i = 0; i < avl.size() + 4; i++) notes.push_back(-99);
            optimal = avl.size();
        }
        else if (strEq(def.kind, "avl_predict"))
        {
            expectedRotType = predictRotationForInsert(def.key);
            stage = ST_CASE;
            optimal = 1;
        }
        else if (strEq(def.kind, "avl_boss"))
        {
            int k = def.valA > 0 ? def.valA : 1;
            AVLNode* kn = avl.kth(k);
            idA = kn ? kn->id : -1;
            optimal = 2;
        }
        else
        {
            AVL twin;
            for (int i = 0; i < def.keys.size(); i++) twin.insert(def.keys[i]);
            EventLog t;
            if (strEq(def.kind, "avl_single_rot") || strEq(def.kind, "avl_double_rot"))
            {
                expectedRotType = predictRotationForInsert(def.key,
                    strEq(def.kind, "avl_single_rot") ? &expectedRotPivotId : NULL);
                twin.insert(def.key, &t);
            }
            int searchSteps = 0;
            for (int i = 0; i < t.size(); i++)
                if (t.get(i).type == Event::COMPARE) searchSteps++;
            int rotSteps = strEq(def.kind, "avl_double_rot") ? 2 : 1;
            optimal = searchSteps + rotSteps;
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
        if (strEq(def.kind, "insert")) twin.insert(def.key, &t);
        else if (strEq(def.kind, "range"))
        {
            int rCnt = 0;
            int* rKeys = twin.rangeQuery(def.valA, def.valB, rCnt, &t);
            rangeTotalMatches = rCnt;
            delete[] rKeys;
            if (bst.getRoot())
            {
                setMark(bst.getRoot()->id, AnimationController::ST_TARGET);
                rangeRemainingFrontier = 1;
            }
        }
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
        if (!ok) say("This level's tree data is invalid (check its JSON file).", Theme::Red());

        if (isReconKind())
        {
            targetBt.buildFromPreIn(pre, in, n);
            bt.clear();
            bt.insertLevelOrder(-1);
            reconNextId = 2;
            for (int i = 0; i < def.in.size(); i++)
            {
                reconTokens.push_back(def.in[i]);
                reconUsed.push_back(false);
            }
            pos = 0;
            optimal = targetBt.size() > 0 ? targetBt.size() : 1;
        }
        else if (strEq(def.kind, "traversal"))
        {
            for (int i = 0; i < bt.size() + 2; i++) notes.push_back(-1);
            if (def.orders.size() == 0)
                for (int k = 0; k < 4; k++) def.orders.push_back(k);
            loadRound();
            optimal = bt.size() * def.orders.size();
        }
        else if (strEq(def.kind, "height"))
        {
            for (int i = 0; i < bt.size() + 2; i++) notes.push_back(-1);
            optimal = bt.size() + 1;
        }
        else if (strEq(def.kind, "lca"))
        {
            for (int i = 0; i < bt.size() + 2; i++) notes.push_back(-1);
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
        else if (strEq(def.kind, "mirror"))
        {
            for (int i = 0; i < bt.size() + 2; i++) notes.push_back(-1);
            optimal = bt.size() > 0 ? bt.size() : 1;
        }

        delete[] pre;
        delete[] in;
    }

    score.start(optimal, def.capacity);
    if (def.avlChoices.size() > 0) stage = ST_CHOOSE_CASE;
    refreshLayout();
}

void LevelScreen::wrong(const char* why, int points)
{
    char buf[256];
    copyStr(buf, why, 256);
    appendStr(buf, "  (+1 alarm)", 256);
    score.addPenalty(1, points);
    say(buf, Theme::Red());
}

void LevelScreen::finish(bool success)
{
    if (finished) return;
    finished = true;
    finishSuccess = success;
    endTimer = success ? 1.4f : 1.0f;
    stage = ST_DONE;
    if (success) say("Level complete!", Theme::Green());
    else if (strEq(def.kind, "heap_race") && raceTimeLeft <= 0.0f) say("Time's up! The vault sealed.", Theme::Red());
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

bool LevelScreen::isMirroredComplete() const
{
    return labelled >= bt.size() && bt.size() > 0;
}

void LevelScreen::doMirrorAuto()
{
    mirrorQueue.clear();
    mirrorAnimIdx = 0;

    int cnt = 0;
    int* ids = bt.postorder(cnt);
    EventLog log;
    for (int i = 0; i < cnt; i++)
    {
        int id = ids[i];
        bool alreadyDone = (id < marks.size() && marks[id] == AnimationController::ST_CORRECT);
        if (!alreadyDone)
        {
            mirrorQueue.push_back(id);
            log.add(Event::VISIT, id);
        }
    }
    delete[] ids;

    if (mirrorQueue.empty())
    {
        finish(true);
        return;
    }

    log.add(Event::DONE);
    score.addSteps(1);
    anim.load(log, true);
    pendingWinAfterAnim = true;
    stage = ST_ANIM;
}

void LevelScreen::onMirrorNodeClick(int id)
{
    const NodePos* p = layout.find(id);
    if (!p || !p->node) return;
    TreeNode* n = p->node;

    if (id < marks.size() && marks[id] == AnimationController::ST_CORRECT)
    {
        say("This room is already mirrored.", Theme::TextDim());
        return;
    }

    bool leftOk = !n->left || (n->left->id < marks.size() && marks[n->left->id] == AnimationController::ST_CORRECT);
    bool rightOk = !n->right || (n->right->id < marks.size() && marks[n->right->id] == AnimationController::ST_CORRECT);
    if (!leftOk || !rightOk)
    {
        flashId = id;
        flashTimer = 0.6f;
        wrong("Swap bottom-up: mirror child rooms before their parent");
        return;
    }

    TreeNode* tmp = n->left;
    n->left = n->right;
    n->right = tmp;

    playLog.add(Event::VISIT, id);
    score.addSteps(1);
    setMark(id, AnimationController::ST_CORRECT);
    labelled++;
    refreshLayout();

    if (labelled >= bt.size())
    {
        finish(true);
    }
}

void LevelScreen::tryPlaceReconToken(int tokenIdx, int slotId)
{
    if (tokenIdx < 0 || tokenIdx >= reconTokens.size() || reconUsed[tokenIdx]) return;
    const NodePos* p = layout.find(slotId);
    if (!p || !p->node) return;
    TreeNode* slot = p->node;

    if (slot->value >= 0)
    {
        say("That room slot is already filled.", Theme::Yellow());
        return;
    }

    int val = reconTokens[tokenIdx];
    TreeNode* expectedNode = targetNodeForSlot(slot);
    if (!expectedNode || expectedNode->value != val)
    {
        flashId = slotId;
        flashTimer = 0.6f;
        wrong(expectedNode ? "Wrong room token for this position" : "No room exists at that branch");
        return;
    }

    slot->value = val;
    reconUsed[tokenIdx] = true;
    reconSelected = -1;
    pos++;
    score.addSteps(1);
    setMark(slot->id, AnimationController::ST_CORRECT);

    int side = !slot->parent ? -1 : (slot->parent->left == slot ? 0 : 1);
    playLog.add(Event::INSERT, slot->id, slot->parent ? slot->parent->id : -1, side, 0, val);

    if (pos >= targetBt.size())
    {
        pruneEmptySlots(bt.getRoot());
        refreshLayout();
        if (bt.isSameTree(targetBt))
        {
            finish(true);
            return;
        }
    }
    else
    {
        slot->left = new TreeNode(-1, reconNextId++);
        slot->left->parent = slot;
        slot->right = new TreeNode(-1, reconNextId++);
        slot->right->parent = slot;
    }
    refreshLayout();
}

void LevelScreen::drawReconTray(Rectangle treeArea)
{
    int n = reconTokens.size();
    if (n <= 0) return;

    float trayH = 66.0f;
    Rectangle tray{ treeArea.x + 14, treeArea.y + treeArea.height - trayH - 8, treeArea.width - 28, trayH };
    DrawRectangleRounded(tray, 0.2f, 6, Theme::Alpha(Theme::Panel(), 0.92f));
    DrawRectangleLinesEx(tray, 1.0f, Theme::PanelEdge());
    UI::Text("Drag or click a room token, then drop/click a '+' slot:", tray.x + 12, tray.y + 6, 13, Theme::TextDim());

    float chipW = 46.0f;
    float gap = 10.0f;
    float totalW = n * chipW + (n - 1) * gap;
    float startX = tray.x + (tray.width - totalW) / 2.0f;
    float chipY = tray.y + 26.0f;
    Vector2 mouse = GetMousePosition();

    for (int i = 0; i < n; i++)
    {
        Rectangle cr{ startX + i * (chipW + gap), chipY, chipW, 32.0f };
        bool used = reconUsed[i];
        bool sel = (reconSelected == i || reconDragging == i);
        bool hot = !used && CheckCollisionPointRec(mouse, cr);

        Color fill = used ? Theme::Alpha(Theme::Grey(), 0.35f)
            : sel ? Theme::Mix(Theme::Node(), Theme::Gold(), 0.65f)
            : hot ? Theme::ButtonHot() : Theme::Button();
        DrawRectangleRounded(cr, 0.3f, 6, fill);
        DrawRectangleLinesEx(cr, sel ? 2.0f : 1.0f, sel ? Theme::Gold() : Theme::PanelEdge());
        UI::TextCentered(UI::Num(reconTokens[i]), cr, 17, used ? Theme::TextDim() : Theme::Text());

        if (!used && !finished && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hot)
        {
            reconDragging = i;
            reconSelected = (reconSelected == i) ? -1 : i;
        }
    }

    if (reconDragging >= 0 && reconDragging < n)
    {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        {
            DrawCircleV(mouse, 20.0f, Theme::Mix(Theme::Node(), Theme::Gold(), 0.75f));
            DrawCircleLines((int)mouse.x, (int)mouse.y, 20.0f, Theme::Gold());
            UI::TextCentered(UI::Num(reconTokens[reconDragging]), Rectangle{ mouse.x - 20, mouse.y - 20, 40, 40 }, 18, Theme::Text());
        }
        else
        {
            Rectangle activeTree{ treeArea.x, treeArea.y, treeArea.width, treeArea.height - 78.0f };
            int dropSlot = rend.nodeAt(mouse, activeTree, layout);
            if (dropSlot >= 0)
                tryPlaceReconToken(reconDragging, dropSlot);
            reconDragging = -1;
        }
    }
}

void LevelScreen::onRangeNodeClick(int id)
{
    const NodePos* p = layout.find(id);
    if (!p || !p->node) return;
    BSTNode* node = (BSTNode*)p->node;
    int st = (id < marks.size()) ? marks[id] : 0;

    if (st == AnimationController::ST_SKIPPED)
    {
        flashId = id;
        flashTimer = 0.6f;
        wrong("Pruned subtree - all keys here are outside [lo, hi]");
        return;
    }

    if (st == AnimationController::ST_RESULT || st == AnimationController::ST_VISITED)
    {
        say("Already inspected this room.", Theme::TextDim());
        return;
    }

    if (st != AnimationController::ST_TARGET)
    {
        flashId = id;
        flashTimer = 0.6f;
        wrong("Explore from an unlocked parent room first");
        return;
    }

    rangeRemainingFrontier--;
    score.addSteps(1);
    playLog.add(Event::VISIT, id);

    int lo = def.valA;
    int hi = def.valB;
    bool inRange = (node->key >= lo && node->key <= hi);
    if (inRange)
    {
        setMark(id, AnimationController::ST_RESULT);
        playLog.add(Event::HIGHLIGHT_SUBTREE, id, Event::MODE_RESULT);
        rangeFoundMatches++;
    }
    else
    {
        setMark(id, AnimationController::ST_VISITED);
    }

    if (node->left)
    {
        if (node->key > lo)
        {
            setMark(node->left->id, AnimationController::ST_TARGET);
            rangeRemainingFrontier++;
        }
        else
        {
            markSubtreeState(node->left, AnimationController::ST_SKIPPED);
            playLog.add(Event::HIGHLIGHT_SUBTREE, node->left->id, Event::MODE_SKIPPED);
        }
    }

    if (node->right)
    {
        if (node->key < hi)
        {
            setMark(node->right->id, AnimationController::ST_TARGET);
            rangeRemainingFrontier++;
        }
        else
        {
            markSubtreeState(node->right, AnimationController::ST_SKIPPED);
            playLog.add(Event::HIGHLIGHT_SUBTREE, node->right->id, Event::MODE_SKIPPED);
        }
    }

    if (rangeRemainingFrontier <= 0 && rangeFoundMatches >= rangeTotalMatches)
    {
        finish(true);
    }
}

void LevelScreen::doRangeQuery()
{
    EventLog log;
    int cnt = 0;
    int* found = bst.rangeQuery(def.valA, def.valB, cnt, &log);
    delete[] found;
    log.add(Event::DONE);

    score.addSteps(log.alarmSteps() > 0 ? log.alarmSteps() : 1);
    anim.load(log, true);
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
        int t = full.get(i).type;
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

void LevelScreen::finishManualAvlRotation(int draggedId, int pivotId)
{
    const NodePos* draggedPos = layout.find(draggedId);
    const NodePos* pivotPos = layout.find(pivotId);
    if (!draggedPos || !pivotPos || !draggedPos->node || !pivotPos->node)
        return;

    AVLNode* dragged = (AVLNode*)draggedPos->node;
    AVLNode* pivot = (AVLNode*)pivotPos->node;
    bool rotateRight = pivot->left == dragged;
    bool rotateLeft = pivot->right == dragged;
    if (!rotateRight && !rotateLeft)
    {
        say("Drop a child room onto its parent pivot.", Theme::Gold());
        return;
    }

    if (strEq(def.kind, "avl_double_rot"))
    {
        bool isLR = (expectedRotType == Event::ROT_LR + 1);
        int expectedDir = (doubleRotStep == 0)
            ? (isLR ? Event::ROT_RR + 1 : Event::ROT_LL + 1)
            : (isLR ? Event::ROT_LL + 1 : Event::ROT_RR + 1);
        int chosenDir = rotateRight ? Event::ROT_LL + 1 : Event::ROT_RR + 1;

        if (chosenDir != expectedDir)
        {
            score.addPenalty(2, 50);
            say(doubleRotStep == 0
                ? (isLR ? "Step 1 needs a LEFT rotation on the left child! (+2 alarm)" : "Step 1 needs a RIGHT rotation on the right child! (+2 alarm)")
                : (isLR ? "Step 2 needs a RIGHT rotation on the unbalanced parent! (+2 alarm)" : "Step 2 needs a LEFT rotation on the unbalanced parent! (+2 alarm)"),
                Theme::Red());
            if (score.failed()) finish(false);
            return;
        }

        if (doubleRotStep == 0)
        {
            AVLNode* gp = (AVLNode*)pivot->parent;
            int gpBf = gp ? avl.balanceFactor(gp) : 0;
            if (!gp || (gpBf <= 1 && gpBf >= -1))
            {
                score.addPenalty(2, 50);
                say("Rotate the child of the unbalanced node first! (+2 alarm)", Theme::Red());
                if (score.failed()) finish(false);
                return;
            }
        }
        else
        {
            int pivotBf = avl.balanceFactor(pivot);
            if (pivotBf <= 1 && pivotBf >= -1)
            {
                score.addPenalty(2, 50);
                say("Drop onto the unbalanced node (|BF| > 1)! (+2 alarm)", Theme::Red());
                if (score.failed()) finish(false);
                return;
            }
        }

        EventLog rotationEvents;
        if (!avl.rotateAt(pivotId, rotateLeft, &rotationEvents))
        {
            say("That pivot cannot rotate in this direction.", Theme::Red());
            return;
        }

        score.addSteps(1);
        for (int i = 0; i < rotationEvents.size(); i++)
            playLog.add(rotationEvents.get(i));

        if (doubleRotStep == 0)
        {
            doubleRotStep = 1;
            rotationEvents.add(Event::DONE);
            anim.load(rotationEvents, true);
            refreshLayout();
            say(isLR
                ? "Step 1 complete! Now drag the promoted child onto the unbalanced root to rotate RIGHT."
                : "Step 1 complete! Now drag the promoted child onto the unbalanced root to rotate LEFT.",
                Theme::Green());
            return;
        }

        Validator::validateAVL(avl);
        rotationEvents.add(Event::DONE);
        anim.load(rotationEvents, true);
        pendingWinAfterAnim = true;
        stage = ST_ANIM;
        refreshLayout();
        return;
    }

    int chosenRotation = rotateRight ? Event::ROT_LL + 1 : Event::ROT_RR + 1;
    if (pivotId != expectedRotPivotId || chosenRotation != expectedRotType)
    {
        score.addPenalty(2, 50);
        say("Wrong pivot or rotation. Use the first unbalanced ancestor.", Theme::Red());
        if (score.failed()) finish(false);
        return;
    }

    std::string beforeRotation = avl.serialize();
    EventLog rotationEvents;
    if (!avl.rotateAt(pivotId, rotateLeft, &rotationEvents))
    {
        say("That pivot cannot rotate in this direction.", Theme::Red());
        return;
    }
    if (!avl.getRoot() || !avl.isBalanced())
    {
        avl.deserialize(beforeRotation);
        refreshLayout();
        say("That rotation would leave the tree unbalanced. Try the indicated pivot.", Theme::Red());
        return;
    }

    rotationEvents.add(Event::DONE);
    anim.load(rotationEvents, true);
    score.addSteps(1);
    pendingWinAfterAnim = true;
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
    heapExtractPhase = 0;
    swapPickA = -1;
    score.addSteps(1);

    heapView.setSnapshot(before, beforeAct);
    anim.load(log, true);
    bool willWin = (labelled >= targetCount);
    if (willWin && strEq(def.kind, "heap_race") && raceTimeLeft > 0.0f)
        score.addBonus((int)(raceTimeLeft * 100.0f));
    pendingWinAfterAnim = willWin;
    stage = ST_ANIM;
    refreshLayout();
}

void LevelScreen::runModelHeapSort()
{
    int n = workHeap.size();
    if (n <= 0) return;
    DynArray<int> before = workHeap;
    int beforeAct = workActive;
    int* buf = new int[n];
    for (int i = 0; i < n; i++) buf[i] = workHeap[i];
    EventLog log;
    heap.heapSort(buf, n, &log);
    for (int i = 0; i < n; i++) workHeap[i] = buf[i];
    delete[] buf;
    log.add(Event::DONE);

    workActive = 0;
    heapBossPhase = 2;
    heapView.setSnapshot(before, beforeAct);
    anim.load(log, true);
    pendingWinAfterAnim = true;
    stage = ST_ANIM;
    refreshLayout();
}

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

    char msg[256];
    if (swapPickA < 0)
    {
        swapPickA = idx;
        copyStr(msg, "Selected index ", 256);
        appendInt(msg, idx, 256);
        appendStr(msg, " (val ", 256);
        appendInt(msg, workHeap[idx], 256);
        appendStr(msg, "). Click another node/cell to swap.", 256);
        say(msg, Theme::Gold());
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

    if (strEq(def.kind, "heap_extract") || strEq(def.kind, "heap_race"))
    {
        if (heapExtractPhase == 0)
        {
            int lastActive = workActive - 1;
            bool isRootEndSwap = (a == 0 && b == lastActive) || (b == 0 && a == lastActive);
            if (!isRootEndSwap)
            {
                copyStr(msg, "Swap root (0) with last active index (", 256);
                appendInt(msg, lastActive, 256);
                appendStr(msg, ") to extract max", 256);
                wrong(msg);
                return;
            }

            DynArray<int> before = workHeap;
            int beforeAct = workActive;
            int extractedVal = workHeap[0];

            int tmp = workHeap[0];
            workHeap[0] = workHeap[lastActive];
            workHeap[lastActive] = tmp;
            workActive--;

            EventLog log;
            log.add(Event::EXTRACT_MAX, 0, extractedVal);
            log.add(Event::HEAP_SWAP, 0, lastActive, 0);
            log.add(Event::HEAP_SIZE_CHANGE, beforeAct, workActive);
            log.add(Event::MARK_SORTED, lastActive, extractedVal);
            log.add(Event::DONE);

            playLog.add(Event::EXTRACT_MAX, 0, extractedVal);
            playLog.add(Event::HEAP_SWAP, 0, lastActive, 0);
            playLog.add(Event::HEAP_SIZE_CHANGE, beforeAct, workActive);
            playLog.add(Event::MARK_SORTED, lastActive, extractedVal);
            score.addSteps(1);

            heapView.setSnapshot(before, beforeAct);
            anim.load(log, true);

            if (isWorkMaxHeap())
            {
                labelled++;
                heapExtractPhase = 0;
                if (labelled >= targetCount || workActive <= 0)
                {
                    if (strEq(def.kind, "heap_race") && raceTimeLeft > 0.0f)
                        score.addBonus((int)(raceTimeLeft * 100.0f));
                    pendingWinAfterAnim = true;
                    stage = ST_ANIM;
                }
                else
                {
                    copyStr(msg, "Extracted ", 256);
                    appendInt(msg, extractedVal, 256);
                    appendStr(msg, "! Heap is valid - extract the next max.", 256);
                    say(msg, Theme::Green());
                }
            }
            else
            {
                heapExtractPhase = 1;
                copyStr(msg, "Extracted ", 256);
                appendInt(msg, extractedVal, 256);
                appendStr(msg, "! Now sift down to restore Max Heap.", 256);
                say(msg, Theme::Yellow());
            }
            return;
        }
        else
        {
            bool isParentChild = (a == (b - 1) / 2) || (b == (a - 1) / 2);
            if (!isParentChild)
            {
                wrong("Restore heap: swap a parent with one of its children");
                return;
            }
            int parent = a < b ? a : b;
            int child = a < b ? b : a;
            if (workHeap[parent] >= workHeap[child])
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

            if (isWorkMaxHeap())
            {
                labelled++;
                heapExtractPhase = 0;
                if (labelled >= targetCount || workActive <= 0)
                {
                    if (strEq(def.kind, "heap_race") && raceTimeLeft > 0.0f)
                        score.addBonus((int)(raceTimeLeft * 100.0f));
                    pendingWinAfterAnim = true;
                    stage = ST_ANIM;
                }
                else
                {
                    say("Max Heap restored! Swap root (0) with last active index next.", Theme::Green());
                }
            }
            else
            {
                say("Keep sifting down until all '!' violations are fixed.", Theme::Green());
            }
            return;
        }
    }

    if (strEq(def.kind, "heap_boss"))
    {
        if (heapBossPhase == 0)
        {
            bool isParentChild = (a == (b - 1) / 2) || (b == (a - 1) / 2);
            if (!isParentChild)
            {
                wrong("Build Max Heap first: swap a parent with one of its children");
                return;
            }
            int parent = a < b ? a : b;
            int child = a < b ? b : a;
            if (workHeap[parent] >= workHeap[child])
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

            if (isWorkMaxHeap())
            {
                if (workActive <= 1)
                {
                    workActive = 0;
                    pendingWinAfterAnim = true;
                    stage = ST_ANIM;
                }
                else
                {
                    heapBossPhase = 1;
                    copyStr(msg, "Max Heap built! Now swap root (0) with last active index (", 256);
                    appendInt(msg, workActive - 1, 256);
                    appendStr(msg, ") to extract max.", 256);
                    say(msg, Theme::Green());
                }
            }
            else
            {
                copyStr(msg, "Swapped indices ", 256);
                appendInt(msg, a, 256);
                appendStr(msg, " and ", 256);
                appendInt(msg, b, 256);
                appendStr(msg, " (building heap).", 256);
                say(msg, Theme::Green());
            }
            return;
        }

        if (heapBossPhase == 1)
        {
            int lastActive = workActive - 1;
            bool isRootEndSwap = (a == 0 && b == lastActive) || (b == 0 && a == lastActive);
            if (!isRootEndSwap)
            {
                copyStr(msg, "Extract max by swapping root (0) with last active index (", 256);
                appendInt(msg, lastActive, 256);
                appendStr(msg, ")", 256);
                wrong(msg);
                return;
            }

            DynArray<int> before = workHeap;
            int beforeAct = workActive;
            int extractedVal = workHeap[0];

            int tmp = workHeap[0];
            workHeap[0] = workHeap[lastActive];
            workHeap[lastActive] = tmp;
            workActive--;
            labelled++;

            EventLog log;
            log.add(Event::EXTRACT_MAX, 0, extractedVal);
            log.add(Event::HEAP_SWAP, 0, lastActive, 0);
            log.add(Event::HEAP_SIZE_CHANGE, beforeAct, workActive);
            log.add(Event::MARK_SORTED, lastActive, extractedVal);
            log.add(Event::DONE);

            playLog.add(Event::EXTRACT_MAX, 0, extractedVal);
            playLog.add(Event::HEAP_SWAP, 0, lastActive, 0);
            playLog.add(Event::HEAP_SIZE_CHANGE, beforeAct, workActive);
            playLog.add(Event::MARK_SORTED, lastActive, extractedVal);
            score.addSteps(1);

            heapView.setSnapshot(before, beforeAct);
            anim.load(log, true);

            if (workActive <= 1)
            {
                if (workActive == 1)
                {
                    playLog.add(Event::MARK_SORTED, 0, workHeap[0]);
                    workActive = 0;
                }
                pendingWinAfterAnim = true;
                stage = ST_ANIM;
            }
            else if (isWorkMaxHeap())
            {
                heapBossPhase = 1;
                copyStr(msg, "Moved ", 256);
                appendInt(msg, extractedVal, 256);
                appendStr(msg, " to sorted! Swap root (0) with index ", 256);
                appendInt(msg, workActive - 1, 256);
                appendStr(msg, " next.", 256);
                say(msg, Theme::Green());
            }
            else
            {
                heapBossPhase = 2;
                copyStr(msg, "Moved ", 256);
                appendInt(msg, extractedVal, 256);
                appendStr(msg, " to sorted! Now restore the Max Heap.", 256);
                say(msg, Theme::Yellow());
            }
            return;
        }

        if (heapBossPhase == 2)
        {
            bool isParentChild = (a == (b - 1) / 2) || (b == (a - 1) / 2);
            if (!isParentChild)
            {
                wrong("Restore heap: swap a parent with one of its children");
                return;
            }
            int parent = a < b ? a : b;
            int child = a < b ? b : a;
            if (workHeap[parent] >= workHeap[child])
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

            if (isWorkMaxHeap())
            {
                heapBossPhase = 1;
                copyStr(msg, "Heap restored! Swap root (0) with last active index (", 256);
                appendInt(msg, workActive - 1, 256);
                appendStr(msg, ").", 256);
                say(msg, Theme::Green());
            }
            else
            {
                say("Keep sifting down until all '!' violations are fixed.", Theme::Green());
            }
            return;
        }
    }

    bool isParentChild = (a == (b - 1) / 2) || (b == (a - 1) / 2);
    if ((strEq(def.kind, "heap_build") || strEq(def.kind, "heap_repair")) && !isParentChild)
    {
        wrong("Invalid swap - swap a parent with one of its children");
        return;
    }

    int parent = a < b ? a : b;
    int child = a < b ? b : a;
    if ((strEq(def.kind, "heap_build") || strEq(def.kind, "heap_repair")) && workHeap[parent] >= workHeap[child])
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

    if ((strEq(def.kind, "heap_build") || strEq(def.kind, "heap_repair")) && isWorkMaxHeap())
    {
        pendingWinAfterAnim = true;
        stage = ST_ANIM;
    }
    else
    {
        copyStr(msg, "Swapped indices ", 256);
        appendInt(msg, a, 256);
        appendStr(msg, " and ", 256);
        appendInt(msg, b, 256);
        appendStr(msg, ".", 256);
        say(msg, Theme::Green());
    }
}

void LevelScreen::onNodeClick(int id)
{
    if (finished) return;

    char msg[256];

    if (strEq(def.kind, "traversal") && stage == ST_MAIN)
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

    if (isReconKind() && stage == ST_MAIN)
    {
        if (reconSelected >= 0)
            tryPlaceReconToken(reconSelected, id);
        else
            say("Select or drag a room token from the bottom tray first.", Theme::Gold());
        return;
    }

    if (strEq(def.kind, "mirror") && stage == ST_MAIN)
    {
        onMirrorNodeClick(id);
        return;
    }

    if (strEq(def.kind, "height") && stage == ST_MAIN)
    {
        if (id < notes.size() && notes[id] >= 0) return;
        if (selectedId >= 0) setMark(selectedId, 0);
        selectedId = id;
        setMark(id, AnimationController::ST_SELECTED);
        input.clear();
        input.setFocus(true);
        return;
    }

    if (strEq(def.kind, "lca") && stage == ST_MAIN)
    {
        if (id == lcaId)
        {
            playLog.add(Event::VISIT, id);
            score.addSteps(1);
            highlightLcaPaths();
            stage = ST_INPUT2;
            input.clear();
            input.setFocus(true);
            say("Correct meeting room! Highlighted the paths between A and B - count the edges.", Theme::Green());
        }
        else
        {
            flashId = id;
            flashTimer = 0.6f;
            wrong("That is not the lowest common ancestor");
        }
        return;
    }

    if (strEq(def.kind, "avl_bf") && stage == ST_MAIN)
    {
        if (id < notes.size() && notes[id] > -90) return;
        if (selectedId >= 0) setMark(selectedId, 0);
        selectedId = id;
        setMark(id, AnimationController::ST_SELECTED);
        input.clear();
        input.setFocus(true);

        const NodePos* p = layout.find(id);
        if (p && p->node)
        {
            AVLNode* an = (AVLNode*)p->node;
            int lh = avl.getHeight((AVLNode*)an->left);
            int rh = avl.getHeight((AVLNode*)an->right);
            copyStr(msg, "Selected key ", 256);
            appendInt(msg, an->key, 256);
            appendStr(msg, ": left height = ", 256);
            appendInt(msg, lh, 256);
            appendStr(msg, ", right height = ", 256);
            appendInt(msg, rh, 256);
            say(msg, Theme::Gold());
        }
        return;
    }

    if (strEq(def.kind, "avl_boss") && stage == ST_MAIN)
    {
        if (id == idA)
        {
            playLog.add(Event::VISIT, id);
            score.addSteps(1);
            setMark(id, AnimationController::ST_CORRECT);
            stage = ST_INPUT2;
            input.clear();
            input.setFocus(true);
            copyStr(msg, "Found the ", 256);
            appendInt(msg, def.valA, 256);
            appendStr(msg, "-th smallest room! Now enter the rank of key ", 256);
            appendInt(msg, def.valB, 256);
            appendStr(msg, ".", 256);
            say(msg, Theme::Green());
        }
        else
        {
            flashId = id;
            flashTimer = 0.6f;
            wrong("Wrong room - use subtreeSize to find the k-th smallest key");
        }
        return;
    }

    if ((treeMode == 1 || treeMode == 2) && stage == ST_MAIN)
    {
        if (strEq(def.kind, "range"))
        {
            onRangeNodeClick(id);
            return;
        }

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
        int k = (strEq(def.kind, "insert") || strEq(def.kind, "avl_single_rot") || strEq(def.kind, "avl_double_rot")) ? def.key : def.target;
        int res = k < nodeKey ? -1 : k > nodeKey ? 1 : 0;
        playLog.add(Event::COMPARE, id, k, res);
        score.addSteps(1);
        setMark(id, res == 0 ? AnimationController::ST_FOUND : AnimationController::ST_VISITED);

        if (res == 0)
        {
            if (strEq(def.kind, "search")) { finish(true); return; }
            if (strEq(def.kind, "delete"))
            {
                stage = ST_CASE;
                say("Found it! Which delete case applies?", Theme::Gold());
                return;
            }
        }
        TreeNode* next = res < 0 ? p->node->left : p->node->right;
        if (next) currentId = next->id;
        else if (strEq(def.kind, "insert")) doInsert();
        else if (strEq(def.kind, "avl_single_rot"))
        {
            if (avl.insertUnbalanced(def.key))
            {
                AVLNode* inserted = avl.search(def.key);
                int parentId = inserted && inserted->parent ? inserted->parent->id : -1;
                int side = inserted && inserted->parent && inserted->parent->right == inserted ? 1 : 0;
                playLog.add(Event::INSERT, inserted ? inserted->id : -1, parentId, side, 0, def.key);
                stage = ST_CASE;
                refreshLayout();
                say("Now drag the heavy-side child onto its pivot to rotate.", Theme::Gold());
            }
            else
            {
                wrong("That key already exists in the tree");
            }
        }
        else if (strEq(def.kind, "avl_double_rot"))
        {
            if (avl.insertUnbalanced(def.key))
            {
                AVLNode* inserted = avl.search(def.key);
                int parentId = inserted && inserted->parent ? inserted->parent->id : -1;
                int side = inserted && inserted->parent && inserted->parent->right == inserted ? 1 : 0;
                playLog.add(Event::INSERT, inserted ? inserted->id : -1, parentId, side, 0, def.key);
                doubleRotStep = 0;
                stage = ST_CASE;
                refreshLayout();
                bool isLR = (expectedRotType == Event::ROT_LR + 1);
                say(isLR
                    ? "LR case! Step 1: drag the bottom child onto the left child to rotate LEFT."
                    : "RL case! Step 1: drag the bottom child onto the right child to rotate RIGHT.",
                    Theme::Gold());
            }
            else
            {
                wrong("That key already exists in the tree");
            }
        }
        else wrong("The key is not in this tree");
    }
}

void LevelScreen::onSubmit()
{
    if (!input.hasValue()) return;
    int v = input.value();
    char msg[256];

    if (strEq(def.kind, "height") && stage == ST_MAIN && selectedId >= 0)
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

    if (strEq(def.kind, "height") && stage == ST_INPUT2)
    {
        if (v == bt.diameter()) { score.addSteps(1); finish(true); }
        else { wrong("Wrong diameter (count edges on the longest path)"); input.clear(); }
        return;
    }

    if (strEq(def.kind, "lca") && stage == ST_INPUT2)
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

    if (strEq(def.kind, "avl_bf") && stage == ST_MAIN && selectedId >= 0)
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

    if (strEq(def.kind, "avl_boss") && stage == ST_INPUT2)
    {
        int expectedRank = avl.rank(def.valB);
        if (v == expectedRank) { score.addSteps(1); finish(true); }
        else
        {
            copyStr(msg, "Wrong rank (count keys <= ", 256);
            appendInt(msg, def.valB, 256);
            appendStr(msg, ")", 256);
            wrong(msg);
            input.clear();
        }
    }
}

int LevelScreen::computeHint() const
{
    if (finished || useHeap) return -1;
    if (strEq(def.kind, "traversal") && pos < expected.size()) return expected[pos];
    if (isReconKind())
    {
        for (int i = 0; i < layout.count(); i++)
        {
            TreeNode* n = layout.at(i).node;
            if (n && n->value < 0 && targetNodeForSlot(n) != NULL)
                return n->id;
        }
    }
    if (strEq(def.kind, "mirror"))
    {
        for (int i = 0; i < layout.count(); i++)
        {
            TreeNode* n = layout.at(i).node;
            if (!n) continue;
            if (n->id < marks.size() && marks[n->id] == AnimationController::ST_CORRECT) continue;
            bool leftOk = !n->left || (n->left->id < marks.size() && marks[n->left->id] == AnimationController::ST_CORRECT);
            bool rightOk = !n->right || (n->right->id < marks.size() && marks[n->right->id] == AnimationController::ST_CORRECT);
            if (leftOk && rightOk) return n->id;
        }
    }
    if (strEq(def.kind, "range"))
    {
        for (int i = 0; i < layout.count(); i++)
        {
            int id = layout.at(i).id;
            if (id >= 0 && id < marks.size() && marks[id] == AnimationController::ST_TARGET)
                return id;
        }
    }
    if (strEq(def.kind, "avl_boss") && stage == ST_MAIN) return idA;
    if (strEq(def.kind, "avl_bf") && stage == ST_MAIN)
    {
        for (int i = 0; i < layout.count(); i++)
        {
            int id = layout.at(i).id;
            if (id >= notes.size() || notes[id] < -90) return id;
        }
    }
    if ((treeMode == 1 || treeMode == 2) && stage == ST_MAIN) return currentId;
    if (strEq(def.kind, "lca") && stage == ST_MAIN) return lcaId;
    if (strEq(def.kind, "height") && stage == ST_MAIN)
        for (int i = 0; i < layout.count(); i++)
        {
            int id = layout.at(i).id;
            if (id >= notes.size() || notes[id] < 0) return id;
        }
    return -1;
}

void LevelScreen::buildBanner(char* out, int maxLen) const
{
    out[0] = '\0';
    if (strEq(def.kind, "traversal"))
    {
        const char* names[4] = { "PREORDER", "INORDER", "POSTORDER", "LEVEL ORDER" };
        int order = def.orders.size() > 0 && round < def.orders.size() ? def.orders[round] : 0;
        copyStr(out, "Click the rooms in ", maxLen);
        appendStr(out, names[order], maxLen);
        appendStr(out, "   (round ", maxLen);
        appendInt(out, round + 1, maxLen);
        appendStr(out, "/", maxLen);
        appendInt(out, def.orders.size(), maxLen);
        appendStr(out, ")", maxLen);
        return;
    }
    if (isReconKind())
    {
        if (reconShowPost && def.post.size() > 0)
        {
            copyStr(out, "POST ", maxLen);
            appendIntList(out, def.post, maxLen);
        }
        else
        {
            copyStr(out, "PRE ", maxLen);
            appendIntList(out, def.pre, maxLen);
        }
        appendStr(out, "  |  IN ", maxLen);
        appendIntList(out, def.in, maxLen);
        return;
    }
    if (strEq(def.kind, "mirror"))
    {
        copyStr(out, "MIRROR THE VAULT - Swap children bottom-up (", maxLen);
        appendInt(out, labelled, maxLen);
        appendStr(out, "/", maxLen);
        appendInt(out, bt.size(), maxLen);
        appendStr(out, ")", maxLen);
        return;
    }
    if (strEq(def.kind, "range"))
    {
        copyStr(out, "RANGE RAID [", maxLen);
        appendInt(out, def.valA, maxLen);
        appendStr(out, ", ", maxLen);
        appendInt(out, def.valB, maxLen);
        appendStr(out, "] - Found ", maxLen);
        appendInt(out, rangeFoundMatches, maxLen);
        appendStr(out, "/", maxLen);
        appendInt(out, rangeTotalMatches, maxLen);
        return;
    }
    if (strEq(def.kind, "height"))
    {
        if (stage == ST_MAIN) copyStr(out, "Click a room, then type its HEIGHT", maxLen);
        else copyStr(out, "Type the DIAMETER of the tree", maxLen);
        return;
    }
    if (strEq(def.kind, "lca"))
    {
        if (stage == ST_MAIN)
        {
            copyStr(out, "Click the meeting room of A = ", maxLen);
            appendInt(out, def.valA, maxLen);
            appendStr(out, " and B = ", maxLen);
            appendInt(out, def.valB, maxLen);
        }
        else
        {
            copyStr(out, "Type the number of edges between A and B", maxLen);
        }
        return;
    }
    if (strEq(def.kind, "search"))
    {
        copyStr(out, "TARGET KEY: ", maxLen);
        appendInt(out, def.target, maxLen);
        return;
    }
    if (strEq(def.kind, "insert"))
    {
        copyStr(out, "KEY TO INSERT: ", maxLen);
        appendInt(out, def.key, maxLen);
        return;
    }
    if (strEq(def.kind, "delete"))
    {
        copyStr(out, "KEY TO DELETE: ", maxLen);
        appendInt(out, def.target, maxLen);
        if (stage == ST_MAIN) appendStr(out, "  (walk to it first)", maxLen);
        return;
    }
    if (strEq(def.kind, "avl_bf"))
    {
        if (selectedId >= 0)
        {
            const NodePos* p = layout.find(selectedId);
            if (p && p->node)
            {
                AVLNode* an = (AVLNode*)p->node;
                copyStr(out, "Key ", maxLen);
                appendInt(out, an->key, maxLen);
                appendStr(out, " | Left H: ", maxLen);
                appendInt(out, avl.getHeight((AVLNode*)an->left), maxLen);
                appendStr(out, "  Right H: ", maxLen);
                appendInt(out, avl.getHeight((AVLNode*)an->right), maxLen);
                appendStr(out, "  -> Type BF", maxLen);
                return;
            }
        }
        copyStr(out, "Click each room and type its BALANCE FACTOR", maxLen);
        return;
    }
    if (strEq(def.kind, "avl_single_rot"))
    {
        copyStr(out, "AVL INSERT ", maxLen);
        appendInt(out, def.key, maxLen);
        appendStr(out, " - Walk path & drag child onto pivot", maxLen);
        return;
    }
    if (strEq(def.kind, "avl_double_rot"))
    {
        if (stage == ST_CASE)
        {
            bool isLR = (expectedRotType == Event::ROT_LR + 1);
            if (doubleRotStep == 0)
                copyStr(out, isLR ? "DOUBLE ROTATION (1/2) - Rotate LEFT on left child" : "DOUBLE ROTATION (1/2) - Rotate RIGHT on right child", maxLen);
            else
                copyStr(out, isLR ? "DOUBLE ROTATION (2/2) - Rotate RIGHT on unbalanced node" : "DOUBLE ROTATION (2/2) - Rotate LEFT on unbalanced node", maxLen);
        }
        else
        {
            copyStr(out, "AVL INSERT ", maxLen);
            appendInt(out, def.key, maxLen);
            appendStr(out, " - Walk path, then perform double rotation", maxLen);
        }
        return;
    }
    if (strEq(def.kind, "avl_predict"))
    {
        copyStr(out, "AUTO INSERT ", maxLen);
        appendInt(out, def.key, maxLen);
        appendStr(out, " - Predict rotation", maxLen);
        return;
    }
    if (strEq(def.kind, "avl_boss"))
    {
        if (stage == ST_MAIN)
        {
            copyStr(out, "Click the ", maxLen);
            appendInt(out, def.valA, maxLen);
            appendStr(out, "-th smallest room", maxLen);
        }
        else
        {
            copyStr(out, "Type the RANK of key ", maxLen);
            appendInt(out, def.valB, maxLen);
        }
        return;
    }
    if (strEq(def.kind, "heap_build"))
    {
        copyStr(out, "BUILD MAX HEAP - Swap violating parent/child pairs", maxLen);
        return;
    }
    if (strEq(def.kind, "heap_repair"))
    {
        copyStr(out, "REPAIR MAX HEAP - Fix all '!' violations", maxLen);
        return;
    }
    if (strEq(def.kind, "heap_extract"))
    {
        if (heapExtractPhase == 0)
        {
            copyStr(out, "EXTRACT MAX (", maxLen);
            appendInt(out, labelled, maxLen);
            appendStr(out, "/", maxLen);
            appendInt(out, targetCount, maxLen);
            appendStr(out, ") - Swap root (0) with last active (", maxLen);
            appendInt(out, workActive > 0 ? workActive - 1 : 0, maxLen);
            appendStr(out, ")", maxLen);
        }
        else
        {
            copyStr(out, "EXTRACT MAX (", maxLen);
            appendInt(out, labelled, maxLen);
            appendStr(out, "/", maxLen);
            appendInt(out, targetCount, maxLen);
            appendStr(out, ") - Sift down to restore Max Heap", maxLen);
        }
        return;
    }
    if (strEq(def.kind, "heap_race"))
    {
        copyStr(out, "HEAP RACE (", maxLen);
        appendInt(out, labelled, maxLen);
        appendStr(out, "/", maxLen);
        appendInt(out, targetCount, maxLen);
        appendStr(out, ") | ", maxLen);
        appendInt(out, (int)ceilf(raceTimeLeft), maxLen);
        appendStr(out, "s - ", maxLen);
        appendStr(out, heapExtractPhase == 0 ? "Swap root & end" : "Sift down", maxLen);
        return;
    }
    if (strEq(def.kind, "heap_boss"))
    {
        if (heapBossPhase == 0)
            copyStr(out, "HEAP SORT (1/3): Build Max Heap (swap violating parent/child)", maxLen);
        else if (heapBossPhase == 1)
        {
            copyStr(out, "HEAP SORT (2/3): Swap root (0) with last active index (", maxLen);
            appendInt(out, workActive > 0 ? workActive - 1 : 0, maxLen);
            appendStr(out, ")", maxLen);
        }
        else
            copyStr(out, "HEAP SORT (3/3): Restore Max Heap on active region", maxLen);
        return;
    }
}

void LevelScreen::buildObjective(char* out, int maxLen) const
{
    char banner[256];
    buildBanner(banner, 256);

    copyStr(out, "TASK: ", maxLen);
    appendStr(out, banner, maxLen);
    appendStr(out, "\n", maxLen);

    if (strEq(def.kind, "traversal"))
    {
        appendStr(out, "Done ", maxLen);
        appendInt(out, pos, maxLen);
        appendStr(out, "/", maxLen);
        appendInt(out, expected.size(), maxLen);
        appendStr(out, " in this round.\n", maxLen);
    }
    else if (isReconKind())
    {
        appendStr(out, "Placed ", maxLen);
        appendInt(out, pos, maxLen);
        appendStr(out, "/", maxLen);
        appendInt(out, targetBt.size(), maxLen);
        appendStr(out, " rooms. Drag or click tokens into '+' slots.\n", maxLen);
    }
    else if (strEq(def.kind, "mirror"))
    {
        appendStr(out, "Click rooms bottom-up to swap left/right children, or press Auto Mirror.\n", maxLen);
    }
    else if (strEq(def.kind, "range"))
    {
        appendStr(out, "Click gold target rooms to inspect [", maxLen);
        appendInt(out, def.valA, maxLen);
        appendStr(out, ", ", maxLen);
        appendInt(out, def.valB, maxLen);
        appendStr(out, "]. Out-of-range subtrees prune automatically.\n", maxLen);
    }
    else if (strEq(def.kind, "height") && stage == ST_MAIN)
    {
        appendStr(out, "Rooms answered: ", maxLen);
        appendInt(out, labelled, maxLen);
        appendStr(out, "/", maxLen);
        appendInt(out, bt.size(), maxLen);
        appendStr(out, ". Press Enter to submit.\n", maxLen);
    }
    else if (strEq(def.kind, "avl_bf") && stage == ST_MAIN)
    {
        appendStr(out, "Badges verified: ", maxLen);
        appendInt(out, labelled, maxLen);
        appendStr(out, "/", maxLen);
        appendInt(out, avl.size(), maxLen);
        appendStr(out, ". Formula: BF = height(left) - height(right).\n", maxLen);
    }
    else if (strEq(def.kind, "search") || strEq(def.kind, "insert") || strEq(def.kind, "delete"))
    {
        appendStr(out, "Click each room you compare with, starting at the root.\n", maxLen);
    }
    else if (strEq(def.kind, "avl_single_rot"))
    {
        if (stage == ST_CASE)
            appendStr(out, "Drag the heavy-side child room onto its pivot to perform the rotation.\n", maxLen);
        else
            appendStr(out, "Walk the search path to the insertion slot.\n", maxLen);
    }
    else if (strEq(def.kind, "avl_double_rot"))
    {
        if (stage == ST_CASE)
        {
            bool isLR = (expectedRotType == Event::ROT_LR + 1);
            if (doubleRotStep == 0)
                appendStr(out, isLR
                    ? "Step 1/2: Drag the child onto the left child to rotate LEFT.\n"
                    : "Step 1/2: Drag the child onto the right child to rotate RIGHT.\n", maxLen);
            else
                appendStr(out, isLR
                    ? "Step 2/2: Drag the promoted child onto the unbalanced node to rotate RIGHT.\n"
                    : "Step 2/2: Drag the promoted child onto the unbalanced node to rotate LEFT.\n", maxLen);
        }
        else
            appendStr(out, "Walk from the root to the insertion slot, then perform both rotations manually.\n", maxLen);
    }
    else if (strEq(def.kind, "heap_extract"))
    {
        appendStr(out, "Swap root (0) with last active node, then sift down to repair the heap.\n", maxLen);
    }
    else if (strEq(def.kind, "heap_race"))
    {
        appendStr(out, "Extract ", maxLen);
        appendInt(out, targetCount, maxLen);
        appendStr(out, " max elements before time runs out! (+100 pts per sec remaining)\n", maxLen);
    }
    else if (strEq(def.kind, "heap_boss"))
    {
        appendStr(out, "Sorted ", maxLen);
        appendInt(out, workHeap.size() - workActive, maxLen);
        appendStr(out, "/", maxLen);
        appendInt(out, workHeap.size(), maxLen);
        appendStr(out, " elements. Build Max Heap, swap root with end, then restore heap.\n", maxLen);
    }

    appendStr(out, "\n", maxLen);
    appendStr(out, def.brief.c_str(), maxLen);
    appendStr(out, "\n\nReproducible level seed: ", maxLen);
    appendInt(out, static_cast<int>(def.seed), maxLen);
}

void LevelScreen::buildTooltip(int id, char* out, int maxLen) const
{
    out[0] = '\0';
    const NodePos* p = layout.find(id);
    if (!p || !p->node) return;

    if (p->node->value < 0)
    {
        copyStr(out, "Empty blueprint slot\nDrop or click a room token here", maxLen);
        return;
    }

    copyStr(out, "Room ", maxLen);
    appendInt(out, id, maxLen);
    appendStr(out, "\nvalue / key: ", maxLen);
    appendInt(out, p->node->value, maxLen);
    appendStr(out, "\ndepth: ", maxLen);
    appendInt(out, p->depth, maxLen);
    appendStr(out, "\nheight: ", maxLen);
    appendInt(out, subtreeHeight(p->node), maxLen);

    if (treeMode == 2)
    {
        AVLNode* an = (AVLNode*)p->node;
        if (strEq(def.kind, "avl_bf"))
        {
            appendStr(out, "\nleft height: ", maxLen);
            appendInt(out, avl.getHeight((AVLNode*)an->left), maxLen);
            appendStr(out, " | right height: ", maxLen);
            appendInt(out, avl.getHeight((AVLNode*)an->right), maxLen);
        }
        else
        {
            appendStr(out, "\nBF: ", maxLen);
            appendInt(out, avl.balanceFactor(an), maxLen);
        }
        appendStr(out, " | size: ", maxLen);
        appendInt(out, an->size, maxLen);
    }

    appendStr(out, "\nchildren: ", maxLen);
    appendStr(out, p->node->left ? "L " : "- ", maxLen);
    appendStr(out, p->node->right ? "R" : "-", maxLen);
}

int LevelScreen::frame(float dt, LevelResult& out)
{
    int next = Scr::NONE;
    Rectangle canvas = Theme::Canvas();
    Rectangle side = Theme::SidePanel();
    Vector2 mouse = GetMousePosition();

    refreshLayout();
    anim.update(dt);
    if (strEq(def.kind, "mirror") && stage == ST_ANIM)
    {
        while (mirrorAnimIdx < anim.position() && mirrorAnimIdx < mirrorQueue.size())
        {
            int mid = mirrorQueue[mirrorAnimIdx++];
            const NodePos* mp = layout.find(mid);
            if (mp && mp->node)
            {
                TreeNode* tmp = mp->node->left;
                mp->node->left = mp->node->right;
                mp->node->right = tmp;
                setMark(mid, AnimationController::ST_CORRECT);
                labelled++;
            }
        }
        refreshLayout();
    }
    if (messageTimer > 0) messageTimer -= dt;
    if (flashTimer > 0) flashTimer -= dt;
    if (hintTimer > 0) hintTimer -= dt;

    if (!finished && strEq(def.kind, "heap_race") && stage != ST_DONE)
    {
        raceTimeLeft -= dt;
        if (raceTimeLeft <= 0.0f)
        {
            raceTimeLeft = 0.0f;
            finish(false);
        }
    }

    if (stage == ST_ANIM && anim.finished() && !finished)
    {
        if (pendingWinAfterAnim) finish(true);
        else stage = ST_MAIN;
    }
    if (!finished && score.failed()) finish(false);

    Rectangle treeArea{ canvas.x, canvas.y + 52, canvas.width, canvas.height - 52 };
    Rectangle activeTreeArea = isReconKind()
        ? Rectangle{ treeArea.x, treeArea.y, treeArea.width, treeArea.height - 78.0f }
    : treeArea;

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
        bool manualRotation = (strEq(def.kind, "avl_single_rot") || strEq(def.kind, "avl_double_rot")) && stage == ST_CASE && !finished;
        if (manualRotation)
        {
            hover = rend.nodeAt(mouse, activeTreeArea, layout);
            if (rotationDragId < 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hover >= 0)
                rotationDragId = hover;

            if (rotationDragId >= 0 && IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
            {
                int draggedId = rotationDragId;
                rotationDragId = -1;
                if (hover >= 0)
                    finishManualAvlRotation(draggedId, hover);
                else
                    say("Drop the room onto the pivot room.", Theme::Gold());
            }
        }
        else if (reconDragging < 0)
            rend.handleView(activeTreeArea, layout);
        if (!manualRotation)
            hover = rend.nodeAt(mouse, activeTreeArea, layout);
        if (!manualRotation && stage != ST_CHOOSE_CASE && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hover >= 0 && !finished)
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

    DrawRectangleRec(canvas, Color{ 10, 8, 20, 255 });
    drawLevelBackground(treeArea);

    if (useHeap)
    {
        heapView.draw(treeArea, anim);
    }
    else
    {
        rend.sync(dt, activeTreeArea, layout, NULL, &anim);

        anim.computeStates(rootNode(), states);
        for (int i = 0; i < marks.size() && i < states.size(); i++)
            if (marks[i] != 0) states[i] = marks[i];
        if (hintTimer > 0 && hintId >= 0 && hintId < states.size()) states[hintId] = AnimationController::ST_TARGET;
        if (flashTimer > 0 && flashId >= 0 && flashId < states.size()) states[flashId] = AnimationController::ST_ALERT;

        const DynArray<int>* showNotes = (strEq(def.kind, "height") || strEq(def.kind, "avl_bf")) ? &notes : NULL;
        rend.drawTree(activeTreeArea, layout, &anim, states, showNotes, hover);

        if (rotationDragId >= 0)
        {
            const NodePos* draggedPos = layout.find(rotationDragId);
            if (draggedPos && draggedPos->node)
            {
                DrawCircleV(mouse, 27.0f, Theme::Alpha(Theme::Gold(), 0.88f));
                DrawCircleLines((int)mouse.x, (int)mouse.y, 27.0f, Theme::Text());
                UI::TextCentered(std::to_string(draggedPos->node->value).c_str(),
                    Rectangle{ mouse.x - 26.0f, mouse.y - 15.0f, 52.0f, 30.0f }, 20, Theme::Text());
            }
        }

        if (isReconKind())
            drawReconTray(treeArea);

        if (layout.count() == 0)
            UI::TextCentered("(empty tree)", canvas, 22, Theme::TextDim());
    }

    char bannerBuf[256];
    buildBanner(bannerBuf, 256);

    {
        Rectangle br{ canvas.x + 14, canvas.y + 8, canvas.width - 28, 40 };
        DrawRectangleRounded(br, 0.3f, 6, Theme::Alpha(Color{ 40, 32, 8, 255 }, 0.92f));
        DrawRectangleLinesEx(br, 2.0f, Theme::Gold());
        UI::TextCentered(bannerBuf, br, isReconKind() ? 18 : 24, Theme::Gold());
    }

    DrawRectangle(0, 0, Theme::SCREEN_W, Theme::TOP_H, Theme::Panel());
    DrawLine(0, Theme::TOP_H, Theme::SCREEN_W, Theme::TOP_H, Theme::PanelEdge());

    char titleBuf[256];
    copyStr(titleBuf, "Level ", 256);
    appendStr(titleBuf, def.id.c_str(), 256);
    appendStr(titleBuf, "  -  ", 256);
    appendStr(titleBuf, def.title.c_str(), 256);
    UI::Text(titleBuf, 16, 14, 28, Theme::Gold());

    const char* controlsText = (strEq(def.kind, "avl_single_rot") || strEq(def.kind, "avl_double_rot")) && stage == ST_CASE
        ? "Drag the child room onto its pivot to rotate"
        : "Esc: campaign map   Space: play/pause   Left/Right: step   H: hint   F: fit   wheel: zoom   drag: pan";
    UI::Text(controlsText, Theme::SCREEN_W - 700, 20, 14, Theme::TextDim());

    char objBuf[1024];
    buildObjective(objBuf, 1024);

    Rectangle hud{ side.x + 6, side.y + 6, side.width - 12, 232 };
    HUD::draw(hud, score, "Alarm & objective", objBuf, objectiveScroll);

    float cy = hud.y + hud.height + 8;
    if (stage == ST_CHOOSE_CASE)
    {
        UI::Text("Choose a seeded rotation case:", side.x + 12, cy + 2, 14, Theme::Gold());
        const float gap = 6.0f;
        const int columns = def.avlChoices.size() > 2 ? 2 : def.avlChoices.size();
        const float buttonW = (side.width - 24.0f - gap * (columns - 1)) / columns;
        for (int choiceIndex = 0; choiceIndex < def.avlChoices.size(); ++choiceIndex)
        {
            const int column = choiceIndex % columns;
            const int row = choiceIndex / columns;
            Rectangle button{ side.x + 12 + column * (buttonW + gap), cy + 26 + row * 42.0f, buttonW, 36 };
            if (UI::Button(button, def.avlChoices[choiceIndex].label.c_str()))
            {
                LevelDef selected = def;
                const AvlCaseChoice& choice = def.avlChoices[choiceIndex];
                selected.generation = choice.generation;
                selected.seed = choice.seed;
                selected.keys = choice.keys;
                selected.key = choice.key;
                selected.avlChoices.clear();
                start(selected, levelIndex, hasNext, settings);
                return Scr::NONE;
            }
        }
        const float noteY = cy + 26 + ((def.avlChoices.size() + columns - 1) / columns) * 42.0f + 4.0f;
        UI::Text("Each case has a fixed seed, so retries reproduce the same tree.",
            side.x + 12, noteY, 13, Theme::TextDim());
    }
    bool needsInput = ((strEq(def.kind, "height") || strEq(def.kind, "avl_bf")) &&
        (stage == ST_INPUT2 || (stage == ST_MAIN && selectedId >= 0))) ||
        ((strEq(def.kind, "lca") || strEq(def.kind, "avl_boss")) && stage == ST_INPUT2);
    if (needsInput)
    {
        input.frame(Rectangle{ side.x + 120, cy, 120, 34 }, "Answer:");
        bool submit = UI::Button(Rectangle{ side.x + 252, cy, 100, 34 }, "Submit");
        if (input.enterPressed() || submit) onSubmit();
    }
    else if (strEq(def.kind, "delete") && stage == ST_CASE)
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
    else if (strEq(def.kind, "avl_single_rot") && stage == ST_CASE)
    {
        UI::Text("Drag the heavy-side child onto its pivot.", side.x + 12, cy + 5, 14, Theme::Gold());
    }
    else if (strEq(def.kind, "avl_double_rot") && stage == ST_CASE)
    {
        bool isLR = (expectedRotType == Event::ROT_LR + 1);
        if (doubleRotStep == 0)
            UI::Text(isLR ? "Step 1/2: Drag child onto left child (Left Rot)."
                : "Step 1/2: Drag child onto right child (Right Rot).",
                side.x + 12, cy + 5, 14, Theme::Gold());
        else
            UI::Text(isLR ? "Step 2/2: Drag child onto root (Right Rot)."
                : "Step 2/2: Drag child onto root (Left Rot).",
                side.x + 12, cy + 5, 14, Theme::Gold());
    }
    else if (strEq(def.kind, "avl_predict") && stage == ST_CASE)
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
        if (strEq(def.kind, "heap_build") || strEq(def.kind, "heap_repair"))
        {
            if (UI::Button(Rectangle{ side.x + 10, cy + 12, 175, 34 }, "Build Max Heap"))
                runModelHeapBuild();
        }
        else if (strEq(def.kind, "heap_extract"))
        {
            if (UI::Button(Rectangle{ side.x + 10, cy + 12, 175, 34 }, "Auto Extract Max"))
                runModelHeapExtract();
        }
        else if (strEq(def.kind, "heap_race"))
        {
            if (UI::Button(Rectangle{ side.x + 10, cy + 12, 155, 34 }, "Extract Max"))
                runModelHeapExtract();

            float frac = raceMaxTime > 0.0f ? (raceTimeLeft / raceMaxTime) : 0.0f;
            if (frac < 0.0f) frac = 0.0f;
            if (frac > 1.0f) frac = 1.0f;
            Rectangle timerBar{ side.x + 174, cy + 12, side.width - 186, 34 };
            DrawRectangleRec(timerBar, Color{ 12, 10, 22, 255 });
            DrawRectangleRec(Rectangle{ timerBar.x, timerBar.y, timerBar.width * frac, timerBar.height },
                frac < 0.25f ? Theme::Red() : frac < 0.5f ? Theme::Yellow() : Theme::Green());
            DrawRectangleLinesEx(timerBar, 1.0f, Theme::PanelEdge());
            UI::TextCentered(UI::Num((int)ceilf(raceTimeLeft)) + "s", timerBar, 16, Theme::Text());
        }
        else if (strEq(def.kind, "heap_boss"))
        {
            UI::Text("", side.x + 12, cy + 16, 14, Theme::Gold());
        }
    }
    else if (isReconKind() && stage == ST_MAIN && def.post.size() > 0)
    {
        if (UI::Button(Rectangle{ side.x + 10, cy + 12, 195, 34 }, reconShowPost ? "Clue: Pre + In" : "Clue: Post + In"))
            reconShowPost = !reconShowPost;
    }
    else if (strEq(def.kind, "mirror") && stage == ST_MAIN)
    {
        if (UI::Button(Rectangle{ side.x + 10, cy + 12, 165, 34 }, "Auto Mirror"))
            doMirrorAuto();
    }

    Rectangle logR{ side.x + 6, cy + 58, side.width - 12, side.y + side.height - (cy + 58) - 6 };
    if (anim.hasLog()) logPanel.draw(logR, anim.getLog(), anim.position());
    else logPanel.draw(logR, playLog, playLog.size());

    Rectangle tb = Theme::Toolbar();
    DrawRectangleRec(tb, Theme::Panel());
    DrawLine(0, (int)tb.y, (int)tb.width, (int)tb.y, Theme::PanelEdge());
    float bx = 8;
    if (UI::Button(Rectangle{ bx, tb.y + 6, 80, 36 }, "Hint (H)") || wantHint)
    {
        hintId = computeHint();
        if (hintId >= 0)
        {
            hintTimer = 3.0f;
            score.useHint();
            say("Hint: Look at the highlighted room!", Theme::Yellow());
        }
        else
        {
            say("No hint available right now.", Theme::Yellow());
        }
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

    if (messageTimer > 0 && message[0] != '\0')
    {
        float a = messageTimer > 0.5f ? 1.0f : messageTimer / 0.5f;
        float msgY = isReconKind() ? (treeArea.y + treeArea.height - 118.0f) : (canvas.y + canvas.height - 44.0f);
        Rectangle mr{ canvas.x + 20, msgY, canvas.width - 40, 34 };
        DrawRectangleRounded(mr, 0.3f, 6, Theme::Alpha(Color{ 8, 6, 16, 255 }, 0.85f * a));
        UI::TextCentered(message, mr, 18, Theme::Alpha(messageColor, a));
    }

    if (hover >= 0 && !finished && !useHeap)
    {
        char tipBuf[256];
        buildTooltip(hover, tipBuf, 256);
        UI::Tooltip(mouse, tipBuf);
    }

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