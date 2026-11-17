#include "AnimationController.h"

AnimationController::AnimationController() : index(0), timer(0), speed(1.0f), isPlaying(false) {}

void AnimationController::load(const EventLog& newLog, bool autoPlay)
{
    log = newLog;
    index = 0;
    timer = 0;
    isPlaying = autoPlay && log.size() > 0;
}

void AnimationController::clear()
{
    log.clear();
    index = 0;
    timer = 0;
    isPlaying = false;
}

void AnimationController::setSpeed(float s)
{
    if (s < 0.25f) s = 0.25f;
    if (s > 4.0f) s = 4.0f;
    speed = s;
}

void AnimationController::update(float dt)
{
    if (!isPlaying) return;
    timer += dt;
    while (timer >= stepSeconds() && index < log.size())
    {
        timer -= stepSeconds();
        index++;
    }
    if (index >= log.size())
    {
        isPlaying = false;
        timer = 0;
    }
}

void AnimationController::stepForward()
{
    isPlaying = false;
    timer = 0;
    if (index < log.size()) index++;
}

void AnimationController::stepBack()
{
    isPlaying = false;
    timer = 0;
    if (index > 0) index--;
}

void AnimationController::restart()
{
    index = 0;
    timer = 0;
    isPlaying = log.size() > 0;
}

void AnimationController::finishAll()
{
    index = log.size();
    timer = 0;
    isPlaying = false;
}

float AnimationController::stepProgress() const
{
    if (!isPlaying) return 1.0f;
    float p = timer / stepSeconds();
    return p > 1.0f ? 1.0f : p;
}

const Event* AnimationController::current() const
{
    if (index <= 0 || index > log.size()) return NULL;
    return &log.get(index - 1);
}

int AnimationController::alarmSoFar() const
{
    int n = 0;
    for (int i = 0; i < index && i < log.size(); i++)
        if (log.get(i).costsAlarm()) n++;
    return n;
}

void AnimationController::setState(DynArray<int>& st, int id, int value)
{
    if (id >= 0 && id < st.size()) st[id] = value;
}

TreeNode* AnimationController::findNode(TreeNode* node, int id)
{
    if (!node) return NULL;
    if (node->id == id) return node;
    TreeNode* f = findNode(node->left, id);
    if (f) return f;
    return findNode(node->right, id);
}

void AnimationController::markSubtree(TreeNode* node, DynArray<int>& st, int value)
{
    if (!node) return;
    setState(st, node->id, value);
    markSubtree(node->left, st, value);
    markSubtree(node->right, st, value);
}

static int maxIdIn(TreeNode* node)
{
    if (!node) return 0;
    int m = node->id;
    int l = maxIdIn(node->left);
    int r = maxIdIn(node->right);
    if (l > m) m = l;
    if (r > m) m = r;
    return m;
}

void AnimationController::computeStates(TreeNode* root, DynArray<int>& st) const
{
    int maxId = maxIdIn(root);
    for (int i = 0; i < log.size(); i++)
    {
        if (log.get(i).a > maxId) maxId = log.get(i).a;
        if (log.get(i).b > maxId && log.get(i).type == Event::SWAP_VALUE) maxId = log.get(i).b;
    }
    st.clear();
    for (int i = 0; i <= maxId; i++) st.push_back(ST_NONE);

    for (int i = 0; i < index && i < log.size(); i++)
    {
        const Event& e = log.get(i);
        switch (e.type)
        {
        case Event::VISIT:
            setState(st, e.a, ST_VISITED);
            break;
        case Event::COMPARE:
            setState(st, e.a, e.c == 0 ? ST_FOUND : ST_VISITED);
            break;
        case Event::INSERT:
            setState(st, e.a, ST_RESULT);
            break;
        case Event::SWAP_VALUE:
            setState(st, e.a, ST_SWAP);
            setState(st, e.b, ST_SWAP);
            break;
        case Event::ROTATE:
            setState(st, e.b, ST_SWAP);
            break;
        case Event::BALANCE_ALERT:
            setState(st, e.a, ST_ALERT);
            break;
        case Event::HIGHLIGHT_SUBTREE:
            if (e.b == Event::MODE_SKIPPED)
                markSubtree(findNode(root, e.a), st, ST_SKIPPED);   // whole subtree is greyed out
            else if (e.b == Event::MODE_RESULT)
                setState(st, e.a, ST_RESULT);
            else
                setState(st, e.a, ST_VISITED);
            break;
        default:
            break;
        }
    }

    // The node touched by the event that just played pulses as "current".
    const Event* cur = current();
    if (cur && (cur->type == Event::VISIT || (cur->type == Event::COMPARE && cur->c != 0)))
        setState(st, cur->a, ST_CURRENT);
}

bool AnimationController::isRevealed(int id) const
{
    for (int i = index; i < log.size(); i++)
        if (log.get(i).type == Event::INSERT && log.get(i).a == id)
            return false;
    return true;
}

bool AnimationController::isUnlinkPending(int id) const
{
    for (int i = index; i < log.size(); i++)
        if (log.get(i).type == Event::UNLINK && log.get(i).a == id)
            return true;
    return false;
}

int AnimationController::displayValue(int id, int actual) const
{
    for (int i = index; i < log.size(); i++)
    {
        const Event& e = log.get(i);
        if (e.type == Event::SWAP_VALUE)
        {
            if (e.a == id) return e.oldVal;     // valueA before the swap
            if (e.b == id) return e.newVal;     // valueB before the swap
        }
    }
    return actual;
}

int AnimationController::unlinkValue(int id, int fallback) const
{
    for (int i = index; i < log.size(); i++)
        if (log.get(i).type == Event::UNLINK && log.get(i).a == id)
            return log.get(i).oldVal;
    return fallback;
}
