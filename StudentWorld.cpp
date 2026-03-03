#include "StudentWorld.h"
#include "Actor.h"
#include "Level.h"
#include "GameConstants.h"

#include <string>
#include <cctype>
using namespace std;

GameWorld* createStudentWorld(string assetPath)
{
    return new StudentWorld(assetPath);
}

// Students:  Add code to this file, StudentWorld.h, Actor.h, and Actor.cpp
// Do not change or remove the createStudentWorld implementation above.

// Lifecycle:
StudentWorld::StudentWorld(string assetPath)
: GameWorld(assetPath)
{
}

StudentWorld::~StudentWorld()
{
	// Ensure all actors are deleted when the world is destroyed
    // Free any dynamically allocated memory that still exists when the StudentWorld object is
    // destroyed.
    cleanUp();
}

int StudentWorld::init()
{
    // Reads the current level file 
    Level lev(assetPath());
    Level::LoadResult result = lev.loadLevel(levelFileName(getLevel()));

    // If the level file cannot be found, the player wins (since there are no more levels to play).
    if (result == Level::load_fail_file_not_found)
        return GWSTATUS_PLAYER_WON;

    if (result == Level::load_fail_bad_format)
    {
        setErrorMessage(lev.getErrorMessage());
        return GWSTATUS_LEVEL_ERROR;
    }
    
    // Load actors in level grid from level data.
    for (int x = 0; x < VIEW_WIDTH; x++)
    {
        for (int y = 0; y < VIEW_HEIGHT; y++)
        {
            Coord c(x, y);
            Level::MazeEntry actor = lev.getContentsOf(c);

            // Implement other types later
            switch (actor)
            {
            case Level::floor:
                spawnActor(new FloorBrick(c, this));
                break;

            case Level::lemming_factory:
                spawnActor(new LemmingFactory(c, this));
                break;

            case Level::ice_monster:
                spawnActor(new IceMonster(c, this));
                break;

            case Level::bonfire:
               spawnActor(new Bonfire(c, this));
               break;

            case Level::trampoline:
                spawnActor(new Trampoline(c, this));
                break;

            case Level::net:
                spawnActor(new Net(c, this));
                break;

            case Level::left_one_way_door:
                spawnActor(new OneWayDoor(c, this, GraphObject::left));
                break;

            case Level::right_one_way_door:
                spawnActor(new OneWayDoor(c, this, GraphObject::right));
                break;

            case Level::pheromone:
                spawnActor(new Pheromone(c, this));
                break;

            case Level::spring:
                spawnActor(new Spring(c, this));
                break;

            case Level::lemming_exit:
               spawnActor(new Exit(c, this));
               break;

            default:
                break;
            }
        }
    }

    m_timeLeft = 2000;
    m_saved = 0;
    m_dead = 0;
    
    // Store the tools available for this level so we can display them in the status text and use them for tool placement logic.
    m_toolsString = lev.getTools();

    m_player = new Player(this);

    return GWSTATUS_CONTINUE_GAME;
}

// Private
string StudentWorld::levelFileName(int levelNum) const
{
    // Spec is 2 digits, zero-padded. Planning to allow more than 99
    string prefix = "level";
    if (levelNum < 10) prefix += "0";

    return prefix + to_string(levelNum) + ".txt";
}

int StudentWorld::move()
{
    // Zombie Code from template:
    // This code is here merely to allow the game to build, run, and terminate after you type q
    // setGameStatText("Game will end when you type q");

    m_timeLeft--; // Decrease time left each tick

    // Player acts
    if (m_player && m_player->isAlive())
        m_player->doSomething();

    // All actors act
    for (Actor* a : m_actors) {
        if (a && a->isAlive())
            a->doSomething();
    }

    // Delete dead actors
    removeDeadActors();

    updateHUD();

    return checkGameState();
}

int StudentWorld::checkGameState()
{
    if (m_dead > maxDead || m_timeLeft <= 0)
    {
        decLives();
        return GWSTATUS_PLAYER_DIED;
    }
    if (m_saved >= minSaved)
    {
        increaseScore(m_timeLeft); // time bonus: ticks remaining
        playSound(SOUND_FINISHED_LEVEL);
        return GWSTATUS_FINISHED_LEVEL;
    }
    return GWSTATUS_CONTINUE_GAME;
}

std::string StudentWorld::pad(int value, int width){
    std::string s = std::to_string(value);
    if (s.length() < width)
        s = std::string(width - s.length(), '0') + s;
    return s;
}

void StudentWorld::cleanUp()
{
    // Delete the player if it exists
    if (m_player)
    {
        delete m_player;
        m_player = nullptr;
    }

    // Delete all actors and clear the vector
    for (Actor* a : m_actors)
        delete a;
    m_actors.clear();

}

// Actor Management
void StudentWorld::spawnActor(Actor* a)
{
	if (a) { // Check for nullptr to avoid adding null actors
        m_actors.push_back(a);
    }
}
void StudentWorld::removeDeadActors()
{
    auto it = m_actors.begin();
    while (it != m_actors.end())
    {
        if (!(*it)->isAlive())
        {
            delete *it;
            it = m_actors.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

// World Queries (used by Actors)
bool StudentWorld::isBlockedAt(Coord c) const
{
    if (!inBounds(c.x, c.y))
        return true;

    for (Actor* a : m_actors)
    {
        if (a->getCoord() == c && a->blocksMovement())
            return true;
    }
    return false;
}
bool StudentWorld::hasSupportAt(Coord c) const
{
    if (!inBounds(c.x, c.y))
        return false;

    for (Actor* a : m_actors)
    {
        if (a->getCoord() == c && a->providesSupport())
            return true;
    }
    return false;
}
bool StudentWorld::isEmptyAt(Coord c) const
{
    if (!inBounds(c.x, c.y))
        return false;

    for (Actor* a : m_actors)
    {
        if (a->getCoord() == c)
            return false;
    }
    return true;
}
bool StudentWorld::findRedirect(Coord lemmingPos, int& outDir) const
{
    int bestDist = VIEW_WIDTH + 1;
    bool found = false;

    for (Actor* a : m_actors)
    {
        int dir;
        if (!a->wantsToRedirect(lemmingPos, dir))
            continue;

        int dist = abs(a->getCoord().x - lemmingPos.x);
        if (dist < bestDist)
        {
            bestDist = dist;
            outDir   = dir;
            found    = true;
        }
    }
    return found;
}
bool StudentWorld::saveOneLemmingAt(Coord c)
{
    for (Actor* a : m_actors)
        if (a->isAlive() && a->getCoord() == c && a->onExitContact())
            return true;
    return false;
}
bool StudentWorld::hasClimbableAt(Coord c) const
{
    if (!inBounds(c.x, c.y))
        return false;

    for (Actor* a : m_actors)
    {
        if (a->getCoord() == c && a->isClimbable())
            return true;
    }
    return false;
}
void StudentWorld::applyFireAt(Coord c, Actor* exclude)
{
    if (!inBounds(c.x, c.y)) return;
    for (Actor* a : m_actors)
    {
        if (!a->isAlive()) continue;
        if (a != exclude && a->getCoord() == c)
            a->onFireContact();
    }
}
void StudentWorld::applyIceAt(Coord c, Actor* exclude)
{
    if (!inBounds(c.x, c.y)) return;
    for (Actor* a : m_actors)
    {
        if (!a->isAlive()) continue;
        if (a != exclude && a->getCoord() == c)
            a->onIceContact();
    }
}
bool StudentWorld::findLauncherAt(Coord c, int& outHeight, Actor* exclude) const
{
    if (!inBounds(c.x, c.y))
        return false;

    for (Actor* a : m_actors)
    {
        if (a->getCoord() == c && a->getLaunchHeight() > 0 && a != exclude)
        {
            outHeight = a->getLaunchHeight();
            return true;
        }
    }
    return false;
}

void StudentWorld::lemmingDied()  { ++m_dead; }
void StudentWorld::lemmingSaved() { ++m_saved; increaseScore(SCORE_SAVED_LEMMING); }

// Player Interaction
bool StudentWorld::canHighlight(Coord c) const {
    return isInterior(c.x, c.y);
}
bool StudentWorld::tryPlaceTool(Coord c, char key)
{
    char upper = static_cast<char>(toupper(static_cast<unsigned char>(key)));

    // Must be available in level tool list
    if (getTools().find(upper) == string::npos)
        return false;

    // Must be interior and empty
    if (!isInterior(c.x, c.y) || !isEmptyAt(c))
        return false;

    return placeTool(upper, c.x, c.y);
}
bool StudentWorld::placeTool(char key, int x, int y)
{
    Coord c(x, y);
    removeTool(key);
    switch (key)
    {
    case 'T':
        spawnActor(new Trampoline(c, this));
        return true;

    case 'N':
        spawnActor(new Net(c, this));
        return true;

    case 'P':
        spawnActor(new Pheromone(c, this));
        return true;

    case 'S':
        spawnActor(new Spring(c, this));
        return true;

    case '<':
        spawnActor(new OneWayDoor(c, this, GraphObject::left));
        return true;

    case '>':
        spawnActor(new OneWayDoor(c, this, GraphObject::right));
        return true;

    default:
        return false;
    }
}

bool StudentWorld::removeTool(char tool)
{
    size_t pos = m_toolsString.find(tool);
    if (pos == string::npos)
        return false;
    m_toolsString.erase(pos, 1);
    return true;
}

bool StudentWorld::inBounds(int x, int y) const
{
    return (x >= 0 && x < VIEW_WIDTH &&
        y >= 0 && y < VIEW_HEIGHT);
}
// isInterior is padded
bool StudentWorld::isInterior(int x, int y) const
{
    return (x >= 1 && x < VIEW_WIDTH - 1 &&
        y >= 1 && y < VIEW_HEIGHT - 1);
}

void StudentWorld::updateHUD()
{
    const std::string& t = getTools();
    std::string tools = (t.empty() ? "None" : t);
    
    std::string text =
    "Score: " + pad(getScore(), 5) +
    "  Level: " + pad(getLevel(), 2) +
    "  Lives: " + pad(getLives(), 2) +
    "  Saved: " + pad(getNumSaved(), 2) +
    "  Tools: " + tools +
    "  Time left: " + pad(getTimeLeft(), 4);
    
    setGameStatText(text);
}
