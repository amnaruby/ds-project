#ifndef LEVELSCREEN_H
#define LEVELSCREEN_H

#include <string>
#include "../model/BinaryTree.h"
#include "../model/BST.h"
#include "LevelManager.h"
#include "ScoreSystem.h"
#include "LayoutEngine.h"
#include "Renderer.h"
#include "AnimationController.h"
#include "EventLogPanel.h"
#include "UIWidgets.h"
#include "ResultScreen.h"
#include "Theme.h"

// Plays one campaign level. The level kind (from the JSON file) decides the rules:
//   traversal  - click the rooms in the order a patrol would walk them (4 rounds)
//   height     - enter the height of every room, then the diameter
//   lca        - click the room where two escape routes meet, then give the path length
//   search     - walk the BST search path
//   insert     - walk the path, the new room then grows in at the right leaf
//   delete     - walk to the room, choose the delete case, watch the real delete events
// The trees are the REAL BinaryTree / BST classes from model/.
class LevelScreen
{
private:
    static constexpr int ST_MAIN = 0;      // main task
    static constexpr int ST_INPUT2 = 1;    // second task (diameter / path length)
    static constexpr int ST_CASE = 2;      // delete: choose the case
    static constexpr int ST_ANIM = 3;      // watching the model's events
    static constexpr int ST_DONE = 4;

    LevelDef def;
    int levelIndex;
    bool hasNext;
    Settings* settings;

    BinaryTree bt;
    BST bst;
    bool useBst;

    ScoreSystem score;
    LayoutEngine layout;
    Renderer rend;
    AnimationController anim;
    EventLogPanel logPanel;
    EventLog playLog;                 // events caused by the player's own clicks
    DynArray<int> states;
    DynArray<int> marks;              // marks set by the level rules (per node id)
    DynArray<int> notes;              // heights shown above nodes (-1 = none)
    NumberInput input;

    int stage;
    int round;
    int pos;
    DynArray<int> expected;           // traversal: ids still to click
    int currentId;                    // BST path: the room the player must click next
    int selectedId;                   // height level: selected room
    int idA, idB, lcaId;              // lca level
    int labelled;                     // height level: rooms already answered
    int hintId;
    float hintTimer;
    int flashId;
    float flashTimer;
    std::string message;
    Color messageColor;
    float messageTimer;
    bool finished;
    bool finishSuccess;
    float endTimer;

    TreeNode* rootNode() const;
    void say(const std::string& text, Color c);
    void setMark(int id, int value);
    void buildLevel();
    void loadRound();
    void refreshLayout();
    void wrong(const std::string& why, int points = 0);
    void finish(bool success);
    void onNodeClick(int id);
    void onSubmit();
    void doInsert();
    void doDelete();
    int  deleteCaseOfTarget();
    std::string objective() const;
    std::string bannerText() const;
    std::string tooltipFor(int id) const;
    int  computeHint() const;

public:
    LevelScreen();

    void start(const LevelDef& level, int index, bool nextExists, Settings* s);

    // Returns Scr::CAMPAIGN (back), Scr::RESULT (finished, `out` filled) or Scr::NONE.
    int frame(float dt, LevelResult& out);
};

#endif
