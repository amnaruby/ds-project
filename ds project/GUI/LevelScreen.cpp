#include "LevelScreen.h"
#include "ScreenIds.h"
#include "HUD.h"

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
    : levelIndex(0), hasNext(false), settings(NULL), useBst(false), stage(ST_MAIN), round(0), pos(0),
    currentId(-1), selectedId(-1), idA(-1), idB(-1), lcaId(-1), labelled(0), hintId(-1), hintTimer(0),
    flashId(-1), flashTimer(0), messageColor(WHITE), messageTimer(0), finished(false),
    finishSuccess(false), endTimer(0)
{
}

TreeNode* LevelScreen::rootNode() const
{
    return useBst ? (TreeNode*)bst.getRoot() : bt.getRoot();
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
    layout.layoutTree(rootNode());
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
    rend.reset();
    anim.clear();
    playLog.clear();
    states.clear();
    marks.clear();
    notes.clear();
    input.clear();
    input.setFocus(false);

    stage = ST_MAIN;
    round = 0;
    pos = 0;
    expected.clear();
    currentId = selectedId = idA = idB = lcaId = hintId = flashId = -1;
    labelled = 0;
    hintTimer = flashTimer = messageTimer = endTimer = 0;
    finished = false;
    finishSuccess = false;
    message.clear();
    if (settings) anim.setSpeed(settings->animSpeed);

    useBst = (def.kind == "search" || def.kind == "insert" || def.kind == "delete");
    int optimal = 1;

    if (!useBst)
    {
        // Tree shape comes from preorder + inorder, built by Person A's buildFromPreIn.
        int n = def.pre.size();
        int* pre = new int[n > 0 ? n : 1];
        int* in = new int[n > 0 ? n : 1];
        for (int i = 0; i < n && i < def.in.size(); i++) { pre[i] = def.pre[i]; in[i] = def.in[i]; }
        bool ok = n > 0 && def.in.size() == n && bt.buildFromPreIn(pre, in, n);
        delete[] pre;
        delete[] in;
        if (!ok) say("This level's tree data is invalid (check its JSON file).", Theme::Red());

        for (int i = 0; i < n; i++) notes.push_back(-1);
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
    else
    {
        for (int i = 0; i < def.keys.size(); i++) bst.insert(def.keys[i]);
        currentId = bst.getRoot() ? bst.getRoot()->id : -1;

        // The optimal number of steps is computed by the model on a twin tree, never typed in.
        BST twin;
        for (int i = 0; i < def.keys.size(); i++) twin.insert(def.keys[i]);
        EventLog t;
        if (def.kind == "insert") twin.insert(def.key, &t);
        else twin.search(def.target, &t);
        optimal = t.alarmSteps();
        if (optimal < 1) optimal = 1;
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
    bst.insert(def.key, &full);           // the real model operation
    EventLog shown;                       // keep only INSERT: the player already paid for the walk
    for (int i = 0; i < full.size(); i++)
        if (full.get(i).type == Event::INSERT) shown.add(full.get(i));
    shown.add(Event::DONE);
    anim.load(shown, true);
    stage = ST_ANIM;
    refreshLayout();
}

void LevelScreen::doDelete()
{
    EventLog full;
    bst.remove(def.target, &full);        // the real model operation
    EventLog shown;                       // SWAP_VALUE and UNLINK only (the walk was already played)
    for (int i = 0; i < full.size(); i++)
        if (full.get(i).type == Event::SWAP_VALUE || full.get(i).type == Event::UNLINK) shown.add(full.get(i));
    shown.add(Event::DONE);
    anim.load(shown, true);
    stage = ST_ANIM;
    refreshLayout();
}

void LevelScreen::onNodeClick(int id)
{
    if (finished) return;

    // ---------------- traversal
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

    // ---------------- height / lca: nodes are picked, the answer is typed
    if (def.kind == "height" && stage == ST_MAIN)
    {
        if (id < notes.size() && notes[id] >= 0) return;        // already answered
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

    // ---------------- BST path walking
    if (useBst && stage == ST_MAIN)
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

        BSTNode* n = (BSTNode*)p->node;
        int k = def.kind == "insert" ? def.key : def.target;
        int res = k < n->key ? -1 : k > n->key ? 1 : 0;
        playLog.add(Event::COMPARE, id, k, res);       // 1 alarm step: comparing with this room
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
        TreeNode* next = res < 0 ? n->left : n->right;
        if (next) currentId = next->id;
        else if (def.kind == "insert") doInsert();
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
        int correct = bt.height(p->node);               // Person A's height (leaf = 1)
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
        int length = (ca - cl) + (cb - cl);             // edges from A up to the LCA and down to B
        delete[] pa; delete[] pb; delete[] pl;
        if (v == length) { score.addSteps(1); finish(true); }
        else { wrong("Wrong path length (count edges)"); input.clear(); }
    }
}

int LevelScreen::computeHint() const
{
    if (finished) return -1;
    if (def.kind == "traversal" && pos < expected.size()) return expected[pos];
    if (useBst && stage == ST_MAIN) return currentId;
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
    return "";
}

std::string LevelScreen::objective() const
{
    // The task comes first so it is never cut off; the story text follows.
    std::string s = "TASK: " + bannerText() + "\n";
    if (def.kind == "traversal")
        s += "Done " + UI::Num(pos) + "/" + UI::Num(expected.size()) + " in this round.\n";
    else if (def.kind == "height" && stage == ST_MAIN)
        s += "Rooms answered: " + UI::Num(labelled) + "/" + UI::Num(bt.size()) + ". Press Enter to submit.\n";
    else if (def.kind == "search" || def.kind == "insert" || def.kind == "delete")
        s += "Click each room you compare with, starting at the root.\n";
    s += "\n" + def.brief;
    return s;
}

std::string LevelScreen::tooltipFor(int id) const
{
    const NodePos* p = layout.find(id);
    if (!p || !p->node) return "";
    std::string t = "Room " + UI::Num(id) + "\nvalue / key: " + UI::Num(p->node->value) +
        "\ndepth: " + UI::Num(p->depth) + "\nheight: " + UI::Num(subtreeHeight(p->node));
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

    if (stage == ST_ANIM && anim.finished() && !finished) finish(true);
    if (!finished && score.failed()) finish(false);

    // ---------- input
    Rectangle treeArea{ canvas.x, canvas.y + 52, canvas.width, canvas.height - 52 };   // below the banner
    rend.handleView(treeArea, layout);
    int hover = rend.nodeAt(mouse, treeArea, layout);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hover >= 0 && !finished)
    {
        onNodeClick(hover);
        refreshLayout();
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
    rend.sync(dt, treeArea, layout, NULL, &anim);

    anim.computeStates(rootNode(), states);
    for (int i = 0; i < marks.size() && i < states.size(); i++)
        if (marks[i] != 0) states[i] = marks[i];
    if (hintTimer > 0 && hintId >= 0 && hintId < states.size()) states[hintId] = AnimationController::ST_TARGET;
    if (flashTimer > 0 && flashId >= 0 && flashId < states.size()) states[flashId] = AnimationController::ST_ALERT;

    bool showTags = settings ? settings->showTags : true;
    rend.drawTree(treeArea, layout, &anim, states, def.kind == "height" ? &notes : NULL, showTags, hover);

    if (layout.count() == 0)
        UI::TextCentered("(empty tree)", canvas, 22, Theme::TextDim());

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
    bool needsInput = (def.kind == "height" && (stage == ST_INPUT2 || (stage == ST_MAIN && selectedId >= 0))) ||
        (def.kind == "lca" && stage == ST_INPUT2);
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
    if (UI::Button(Rectangle{ bx, tb.y + 6, 70, 36 }, "Fit (F)")) rend.refit();

    // ---------- message line
    if (messageTimer > 0 && !message.empty())
    {
        float a = messageTimer > 0.5f ? 1.0f : messageTimer / 0.5f;
        Rectangle mr{ canvas.x + 20, canvas.y + canvas.height - 44, canvas.width - 40, 34 };
        DrawRectangleRounded(mr, 0.3f, 6, Theme::Alpha(Color{ 8, 6, 16, 255 }, 0.85f * a));
        UI::TextCentered(message, mr, 18, Theme::Alpha(messageColor, a));
    }

    if (hover >= 0 && !finished) UI::Tooltip(mouse, tooltipFor(hover));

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
