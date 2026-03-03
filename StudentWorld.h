#ifndef STUDENTWORLD_H_
#define STUDENTWORLD_H_

#include "GameWorld.h"
#include "Level.h"
#include <string>
#include <vector>
#include <cctype>

#include <sstream>
#include <iomanip>

// Students:  Add code to this file, StudentWorld.cpp, Actor.h, and Actor.cpp
class Actor;
class Player;

class StudentWorld : public GameWorld
{
public:
	explicit StudentWorld(std::string assetPath); // explicit to prevent implicit conversions from string literals. recc by GPT
    virtual ~StudentWorld();

    virtual int init() override;
    virtual int move() override;
    virtual void cleanUp() override;

    void lemmingDied();
    void lemmingSaved();
    int getNumSaved() const {return m_saved;}
    int getTimeLeft() const {return m_timeLeft;}
    std::string getTools() const {return m_toolsString;}

    // Actor-accessible world queries (Rule 7: no returning containers/pointers)
    bool isBlockedAt(Coord c) const;
    bool hasSupportAt(Coord c) const;
    bool findRedirect(Coord lemmingPos, int& outDir) const;
    bool hasClimbableAt(Coord c) const;
    bool findLauncherAt(Coord c, int& outHeight, Actor* exclude = nullptr) const;
    void applyFireAt(Coord c, Actor* exclude = nullptr);
    void applyIceAt(Coord c, Actor* exclude = nullptr);
    bool hasExitAt(Coord c) const;

    // Tool placement (called by Player)
    bool canHighlight(Coord c) const;
    bool tryPlaceTool(Coord c, char key);
    bool isEmptyAt(Coord c) const; // true if no actors at (x,y)

    // Allows actors to spawn new actors without exposing the container of actors. 
    // The world takes ownership of the new actor and will delete it in cleanUp().
    void spawnActor(Actor* a);


private:
    // Rule 5: data members must be private
    std::vector<Actor*> m_actors;
    Player* m_player = nullptr; // Keep track of the player separately for easy access

    // For HUD
    int m_saved = 0;
    int m_dead = 0;
    static constexpr int maxDead = 5;
    static constexpr int minSaved = 5;
    // Temp. Will move to player?
    std::string m_toolsString; // String of tool types currently available to the player
    int m_timeLeft = 2000; // Level time limit in ticks start at 2000 (decreases by 1 each tick)

    // Private tool placement
    bool removeTool(char tool);
    bool placeTool(char key, int x, int y);

    
    // Rule 6: helpers used only internally
    bool isInterior(int x, int y) const;
    bool inBounds(int x, int y) const; // different from interior
    std::string levelFileName(int levelNum) const;
    std::string pad(int value, int width);
    
    void updateHUD();
    void removeDeadActors();
    int checkGameState();
};

#endif // STUDENTWORLD_H_
