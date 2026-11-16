#include "BinaryTree.h"

BinaryTree::BinaryTree()
{
    root = NULL;
    nextId = 1;
    nodeCount = 0;
}

BinaryTree::~BinaryTree()
{
    clear();
}

void BinaryTree::deleteTree(TreeNode* node)
{
    if (node == NULL) return;
    deleteTree(node->left);
    deleteTree(node->right);
    delete node;
}

void BinaryTree::clear()
{
    deleteTree(root);
    root = NULL;
    nodeCount = 0;
    nextId = 1;
}

TreeNode* BinaryTree::getRoot() const { return root; }
int BinaryTree::size() const { return nodeCount; }
bool BinaryTree::empty() const { return root == NULL; }

void BinaryTree::insertLevelOrder(int value)
{
    TreeNode* newNode = new TreeNode(value, nextId);
    if (root == NULL)
        root = newNode;
    else
    {
        TreeNode** queue = new TreeNode * [nodeCount + 1];
        int front = 0, rear = 0;
        queue[rear++] = root;
        while (front < rear)
        {
            TreeNode* current = queue[front++];
            if (current->left == NULL)
            {
                current->left = newNode;
                newNode->parent = current;
                break;
            }
            queue[rear++] = current->left;
            if (current->right == NULL)
            {
                current->right = newNode;
                newNode->parent = current;
                break;
            }
            queue[rear++] = current->right;
        }
        delete[] queue;
    }
    nextId++;
    nodeCount++;
}

int BinaryTree::countNodes(TreeNode* node) const
{
    if (node == NULL) return 0;
    return 1 + countNodes(node->left) + countNodes(node->right);
}

void BinaryTree::fillPreorder(TreeNode* node, int* ids, int& index) const
{
    if (!node) return;
    ids[index++] = node->id;
    fillPreorder(node->left, ids, index);
    fillPreorder(node->right, ids, index);
}

void BinaryTree::fillInorder(TreeNode* node, int* ids, int& index) const
{
    if (!node) return;
    fillInorder(node->left, ids, index);
    ids[index++] = node->id;
    fillInorder(node->right, ids, index);
}

void BinaryTree::fillPostorder(TreeNode* node, int* ids, int& index) const
{
    if (!node) return;
    fillPostorder(node->left, ids, index);
    fillPostorder(node->right, ids, index);
    ids[index++] = node->id;
}

int* BinaryTree::preorder(int& count) const
{
    count = nodeCount;
    if (!count) return NULL;
    int* result = new int[count]; int i = 0;
    fillPreorder(root, result, i);
    return result;
}

int* BinaryTree::inorder(int& count) const
{
    count = nodeCount;
    if (!count) return NULL;
    int* result = new int[count]; int i = 0;
    fillInorder(root, result, i);
    return result;
}

int* BinaryTree::postorder(int& count) const
{
    count = nodeCount;
    if (!count) return NULL;
    int* result = new int[count]; int i = 0;
    fillPostorder(root, result, i);
    return result;
}

int* BinaryTree::levelOrder(int& count) const { return levelOrderIterative(count); }

int* BinaryTree::levelOrderIterative(int& count) const
{
    count = nodeCount;
    if (!count) return NULL;
    int* ids = new int[count];
    TreeNode** queue = new TreeNode * [count];
    int front = 0, rear = 0, i = 0;
    queue[rear++] = root;
    while (front < rear)
    {
        TreeNode* n = queue[front++];
        ids[i++] = n->id;
        if (n->left) queue[rear++] = n->left;
        if (n->right) queue[rear++] = n->right;
    }
    delete[] queue;
    return ids;
}

int* BinaryTree::preorderIterative(int& count) const
{
    count = nodeCount;
    if (!count) return NULL;
    int* ids = new int[count];
    TreeNode** stack = new TreeNode * [count];
    int top = 0, i = 0;
    stack[top++] = root;
    while (top)
    {
        TreeNode* n = stack[--top];
        ids[i++] = n->id;
        if (n->right) stack[top++] = n->right;
        if (n->left) stack[top++] = n->left;
    }
    delete[] stack;
    return ids;
}

int* BinaryTree::inorderIterative(int& count) const
{
    count = nodeCount;
    if (!count) return NULL;
    int* ids = new int[count];
    TreeNode** stack = new TreeNode * [count];
    int top = 0, i = 0;
    TreeNode* current = root;
    while (current || top)
    {
        while (current) { stack[top++] = current; current = current->left; }
        current = stack[--top];
        ids[i++] = current->id;
        current = current->right;
    }
    delete[] stack;
    return ids;
}

int* BinaryTree::postorderIterative(int& count) const
{
    count = nodeCount;
    if (!count) return NULL;
    int* ids = new int[count];
    TreeNode** stack = new TreeNode * [count];
    int top = 0, i = 0;
    TreeNode* current = root;
    TreeNode* last = NULL;
    while (current || top)
    {
        if (current) { stack[top++] = current; current = current->left; }
        else
        {
            TreeNode* peek = stack[top - 1];
            if (peek->right && last != peek->right) current = peek->right;
            else { ids[i++] = peek->id; last = peek; top--; }
        }
    }
    delete[] stack;
    return ids;
}

int BinaryTree::getHeight(TreeNode* node) const
{
    if (!node) return 0;
    int l = getHeight(node->left), r = getHeight(node->right);
    return 1 + (l > r ? l : r);
}
int BinaryTree::height() const { return getHeight(root); }
int BinaryTree::height(TreeNode* node) const { return getHeight(node); }

int BinaryTree::getDiameter(TreeNode* node, int& best) const
{
    if (!node) return 0;
    int l = getDiameter(node->left, best);
    int r = getDiameter(node->right, best);
    if (l + r > best) best = l + r;
    return 1 + (l > r ? l : r);
}
int BinaryTree::diameter() const
{
    int best = 0;
    getDiameter(root, best);
    return best;
}

TreeNode* BinaryTree::findById(TreeNode* node, int id) const
{
    if (!node) return NULL;
    if (node->id == id) return node;
    TreeNode* found = findById(node->left, id);
    if (found) return found;
    return findById(node->right, id);
}

TreeNode* BinaryTree::lcaNode(TreeNode* node, int a, int b) const
{
    if (!node) return NULL;
    if (node->id == a || node->id == b) return node;
    TreeNode* left = lcaNode(node->left, a, b);
    TreeNode* right = lcaNode(node->right, a, b);
    if (left && right) return node;
    return left ? left : right;
}

TreeNode* BinaryTree::lca(int idA, int idB) const
{
    if (!findById(root, idA) || !findById(root, idB)) return NULL;
    return lcaNode(root, idA, idB);
}

int* BinaryTree::pathTo(int nodeId, int& count) const
{
    TreeNode* node = findById(root, nodeId);
    if (!node) { count = 0; return NULL; }
    count = 0;
    for (TreeNode* p = node; p; p = p->parent) count++;
    int* path = new int[count];
    TreeNode* p = node;
    for (int i = count - 1; i >= 0; i--) { path[i] = p->id; p = p->parent; }
    return path;
}

void BinaryTree::mirrorNodes(TreeNode* node)
{
    if (!node) return;
    TreeNode* temp = node->left;
    node->left = node->right;
    node->right = temp;
    mirrorNodes(node->left);
    mirrorNodes(node->right);
}
void BinaryTree::mirror() { mirrorNodes(root); }

bool BinaryTree::same(TreeNode* a, TreeNode* b) const
{
    if (!a || !b) return a == b;
    return a->value == b->value && same(a->left, b->left) && same(a->right, b->right);
}
bool BinaryTree::isSameTree(const BinaryTree& other) const { return same(root, other.root); }
bool BinaryTree::isSymmetric() const
{
    // Compare mirrored structure and values without changing the tree.
    TreeNode** leftStack = new TreeNode * [nodeCount + 1];
    TreeNode** rightStack = new TreeNode * [nodeCount + 1];
    int lt = 0, rt = 0;
    leftStack[lt++] = root;
    rightStack[rt++] = root;
    bool result = true;
    while (lt && rt && result)
    {
        TreeNode* a = leftStack[--lt];
        TreeNode* b = rightStack[--rt];
        if (!a || !b) { if (a != b) result = false; continue; }
        if (a->value != b->value) { result = false; break; }
        leftStack[lt++] = a->left; leftStack[lt++] = a->right;
        rightStack[rt++] = b->right; rightStack[rt++] = b->left;
    }
    if (lt != rt) result = false;
    delete[] leftStack; delete[] rightStack;
    return result;
}

TreeNode* BinaryTree::buildPreIn(int pre[], int in[], int start, int end, int& preIndex, TreeNode* parent)
{
    if (start > end) return NULL;
    if (preIndex >= buildLimit) { buildFailed = true; return NULL; }
    int value = pre[preIndex++];
    int pos = start;
    while (pos <= end && in[pos] != value) pos++;
    if (pos > end) { buildFailed = true; return NULL; }
    TreeNode* node = new TreeNode(value, nextId++);
    node->parent = parent; nodeCount++;
    node->left = buildPreIn(pre, in, start, pos - 1, preIndex, node);
    node->right = buildPreIn(pre, in, pos + 1, end, preIndex, node);
    return node;
}

TreeNode* BinaryTree::buildPostIn(int post[], int in[], int start, int end, int& postIndex, TreeNode* parent)
{
    if (start > end) return NULL;
    if (postIndex < 0) { buildFailed = true; return NULL; }
    int value = post[postIndex--];
    int pos = start;
    while (pos <= end && in[pos] != value) pos++;
    if (pos > end) { buildFailed = true; return NULL; }
    TreeNode* node = new TreeNode(value, nextId++);
    node->parent = parent; nodeCount++;
    node->right = buildPostIn(post, in, pos + 1, end, postIndex, node);
    node->left = buildPostIn(post, in, start, pos - 1, postIndex, node);
    return node;
}

bool BinaryTree::buildFromPreIn(int pre[], int in[], int count)
{
    clear();
    if (count < 0 || (count > 0 && (!pre || !in))) return false;
    for (int i = 0; i < count; i++)
        for (int j = i + 1; j < count; j++)
            if (in[i] == in[j]) return false;
    // Confirm both arrays contain the same distinct values.
    for (int i = 0; i < count; i++)
        for (int j = i + 1; j < count; j++)
            if (pre[i] == pre[j]) return false;
    for (int i = 0; i < count; i++)
    {
        bool found = false;
        for (int j = 0; j < count; j++) if (pre[i] == in[j]) found = true;
        if (!found) return false;
    }
    buildLimit = count; buildFailed = false;
    int index = 0;
    root = buildPreIn(pre, in, 0, count - 1, index, NULL);
    if (buildFailed || nodeCount != count || index != count) { clear(); return false; }
    return true;
}

bool BinaryTree::buildFromPostIn(int post[], int in[], int count)
{
    clear();
    if (count < 0 || (count > 0 && (!post || !in))) return false;
    for (int i = 0; i < count; i++)
        for (int j = i + 1; j < count; j++)
            if (in[i] == in[j]) return false;
    for (int i = 0; i < count; i++)
        for (int j = i + 1; j < count; j++)
            if (post[i] == post[j]) return false;
    for (int i = 0; i < count; i++)
    {
        bool found = false;
        for (int j = 0; j < count; j++) if (post[i] == in[j]) found = true;
        if (!found) return false;
    }
    buildLimit = count; buildFailed = false;
    int index = count - 1;
    root = buildPostIn(post, in, 0, count - 1, index, NULL);
    if (buildFailed || nodeCount != count || index != -1) { clear(); return false; }
    return true;
}
